#include "Tests/SelfTest.h"
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
#include <tuple>
#include "Game/GhostHuntGame.h"
#include "Game/MissionCatalog.h"
#include "Process/ProcessValidator.h"
#include "Scheduling/DispatchExplainer.h"
#include "Scheduling/SchedulingManager.h"

int SelfTest::run() {
    checks_ = 0;
    try {
        schedulingTests();
        std::cout << "PASS: " << checks_ << " checks; hand-worked cases and 800 seeded schedules.\n";
        gameplayTests();
        std::cout << "PASS: movement, collisions, two clocks, hazards, pulse, inspector explanations and all 20 "
                     "mission/algorithm combinations.\n";
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
    return 0;
}

void SelfTest::check(bool ok, const char* message) {
    ++checks_;
    if (!ok) throw std::runtime_error(message);
}

void SelfTest::require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void SelfTest::expectTimeline(const Schedule& s, const std::vector<GanttSegment>& expected) {
    check(s.timeline().size() == expected.size(), "Timeline segment count");
    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto& seg = s.timeline()[i];
        check(seg.process == expected[i].process && seg.start == expected[i].start && seg.end == expected[i].end,
              "Hand-calculated Gantt chart");
    }
}

void SelfTest::schedulingTests() {
    auto simulate = [](const std::vector<Process>& p, Algorithm a) { return SchedulingManager::simulate(p, a); };
    std::vector<Process> tasks{{1, 0, 8, 3}, {2, 1, 4, 1}, {3, 2, 2, 2}};
    auto fcfs = simulate(tasks, Algorithm::FCFS);
    expectTimeline(fcfs, {{0, 0, 8}, {1, 8, 12}, {2, 12, 14}});
    check(fcfs.metrics(2).waiting == 10, "FCFS waiting");
    check(std::abs(fcfs.averageWaiting() - 17.0 / 3) < 1e-9, "FCFS average");
    expectTimeline(simulate(tasks, Algorithm::SJF), {{0, 0, 8}, {2, 8, 10}, {1, 10, 14}});
    auto srtf = simulate(tasks, Algorithm::SRTF);
    expectTimeline(srtf, {{0, 0, 1}, {1, 1, 2}, {2, 2, 4}, {1, 4, 7}, {0, 7, 14}});
    check(srtf.metrics(0).waiting == 6 && srtf.metrics(0).response == 0, "Preemption waiting vs response");
    check(srtf.metrics(1).completion == 7 && srtf.metrics(1).turnaround == 6, "SRTF metrics");
    check(std::abs(srtf.averageWaiting() - 8.0 / 3) < 1e-9, "SRTF average");
    expectTimeline(simulate(tasks, Algorithm::Priority), {{0, 0, 8}, {1, 8, 12}, {2, 12, 14}});
    tasks = {{9, 0, 5, 9}, {3, 1, 2, 2}, {2, 1, 2, 1}};
    expectTimeline(simulate(tasks, Algorithm::Priority), {{0, 0, 5}, {2, 5, 7}, {1, 7, 9}});
    expectTimeline(simulate({{2, 3, 2, 1}, {1, 8, 1, 1}}, Algorithm::FCFS), {{-1, 0, 3}, {0, 3, 5}, {-1, 5, 8}, {1, 8, 9}});
    for (auto a : SchedulingManager::algorithms())
        expectTimeline(simulate({{3, 0, 2, 1}, {1, 0, 2, 1}, {2, 0, 2, 1}}, a), {{1, 0, 2}, {2, 2, 4}, {0, 4, 6}});
    // Equal remaining time: earlier arrival wins; no unnecessary interruption.
    expectTimeline(simulate({{1, 0, 3, 1}, {2, 1, 2, 1}}, Algorithm::SRTF), {{0, 0, 3}, {1, 3, 5}});
    check(!ProcessValidator::validate({}).empty(), "Reject empty scenario");
    for (const auto& bad : std::vector<std::vector<Process>>{{{1, -1, 2, 1}}, {{1, 0, 0, 1}}, {{1, 0, 1, 0}}, {{1, 0, 1, 1}, {1, 0, 2, 1}}}) {
        bool rejected = false;
        try {
            simulate(bad, Algorithm::FCFS);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        check(rejected, "Reject invalid data");
    }
    // Seeded workloads: conservation of work, legal execution, and consistent metrics.
    std::mt19937 rng(2026);
    for (int run = 0; run < 200; ++run) {
        tasks.clear();
        int n = 1 + rng() % 12;
        for (int i = 0; i < n; ++i) tasks.push_back({i + 1, int(rng() % 20), 1 + int(rng() % 12), 1 + int(rng() % 5)});
        for (auto a : SchedulingManager::algorithms()) {
            auto s = simulate(tasks, a);
            int end = 0;
            for (const auto& seg : s.timeline()) {
                check(seg.start == end && seg.end > seg.start, "Contiguous positive intervals");
                end = seg.end;
                if (seg.process >= 0) check(seg.start >= tasks[seg.process].arrival, "No execution before arrival");
                else
                    for (const auto& t : tasks)
                        check(!(t.arrival <= seg.start && s.metrics(&t - tasks.data()).completion > seg.start), "No idle while ready");
            }
            for (int i = 0; i < n; ++i) {
                auto m = s.metrics(i);
                check(s.executedAt(i, s.finish()) == tasks[i].burst, "Conservation of burst time");
                check(m.waiting >= 0 && m.response >= 0 && m.waiting >= m.response, "Valid waiting and response");
                check(s.waitingAt(i, tasks[i], s.finish()) == m.waiting, "Animation and final metrics agree");
                check(m.turnaround == m.completion - tasks[i].arrival, "Turnaround identity");
            }
            // Check every scheduling decision against the declared rule.
            for (int t = 0; t < s.finish(); ++t) {
                int active = s.activeAt(t), previous = t ? s.activeAt(t - 1) : -1;
                if (a != Algorithm::SRTF && active == previous && t) continue;
                if (active < 0) continue;
                for (int i = 0; i < n; ++i)
                    if (tasks[i].arrival <= t && s.executedAt(i, t) < tasks[i].burst) {
                        auto key = [&](int j) {
                            int value = tasks[j].arrival;
                            if (a == Algorithm::SJF) value = tasks[j].burst;
                            if (a == Algorithm::Priority) value = tasks[j].priority;
                            if (a == Algorithm::SRTF) value = tasks[j].burst - int(s.executedAt(j, t));
                            return std::make_tuple(value, tasks[j].arrival, tasks[j].id);
                        };
                        check(key(active) <= key(i), "Chosen task follows scheduling rule");
                    }
            }
        }
    }
}

void SelfTest::gameplayTests() {
    GhostHuntGame g;
    g.start(MissionCatalog::processes(0), Algorithm::SRTF);
    PlayerInput input;
    input.aim = {640, 0};
    input.right = true;
    for (int i = 0; i < 60; ++i) g.update(input, 1.0 / 60);
    require(g.player_.x > 800, "Player movement");
    require(g.clock_ == 0, "Travel does not execute CPU work");
    g.player_ = {640, 335};
    input = {};
    input.up = true;
    for (int i = 0; i < 240; ++i) {
        g.invulnerable_ = 10;
        g.update(input, 1.0 / 60);
    }
    require(g.player_.y >= 176, "Solid upper wall blocks player");
    require(!g.lineOfSight({100, 300}, {100, 410}), "Room wall blocks beam");
    require(g.lineOfSight({640, 300}, {640, 415}), "Doorway permits beam");
    for (int level = 0; level < 5; ++level)
        for (auto algorithm : SchedulingManager::algorithms()) {
            g.start(MissionCatalog::processes(level), algorithm, level);
            int frames = 0;
            while (g.state_ == GameState::Playing && frames++ < 20000) {
                int t = g.target();
                if (t >= 0) g.player_ = g.ghostPosition(t) + Vec2{0, 65};
                g.invulnerable_ = 10;
                g.battery_ = 100;
                input = {};
                input.channel = true;
                input.autoAim = true;
                double previous = g.clock_;
                g.update(input, 1.0 / 60);
                require(g.clock_ >= previous && g.clock_ <= g.schedule_.finish(), "Legal dispatch clock");
            }
            require(g.state_ == GameState::Won, "Every mission is completable under each algorithm");
            require(g.captured_ == int(g.processes_.size()), "Every ghost captured");
            require(std::abs(g.clock_ - g.schedule_.finish()) < 1e-6, "Gameplay finishes the exact academic schedule");
        }
    g.start(MissionCatalog::processes(0), Algorithm::FCFS);
    g.elapsed_ = g.deadline_;
    g.update({}, .01);
    require(g.state_ == GameState::Lost, "Deadline causes loss");
    g.start(MissionCatalog::processes(0), Algorithm::FCFS);
    g.health_ = 0;
    g.update({}, .01);
    require(g.state_ == GameState::Lost, "Zero health causes loss");
    g.start(MissionCatalog::processes(2), Algorithm::FCFS, 2);
    g.bullets_.push_back({g.player_ + Vec2{40, 0}, {0, 0}, 5});
    input = {};
    input.pulse = true;
    g.update(input, .01);
    require(g.bullets_.empty() && g.pulseCooldown_ > 7, "Pulse clears nearby projectiles and starts cooldown");
    require(g.battery_ < 76, "Pulse has an energy cost");
    require(g.hazardPhase(0) == 0, "Steam starts safe");
    g.elapsed_ = 4;
    require(g.hazardPhase(0) == 1, "Steam warns first");
    g.elapsed_ = 5;
    require(g.hazardPhase(0) == 2, "Steam becomes dangerous after warning");
    auto data = std::vector<Process>{{1, 0, 8, 3}, {2, 1, 4, 1}, {3, 2, 2, 2}};
    auto s = SchedulingManager::simulate(data, Algorithm::SRTF);
    auto decision = DispatchExplainer::explain(data, s, 2);
    require(decision.current == 2 && decision.ready.front() == 2, "Inspector uses actual running process");
    require(decision.reason.find("2 left < G2: 3 left") != std::string::npos, "Inspector compares actual remaining values");
    require(decision.history.back().find("PREEMPT G2 (3) -> G3 (2)") != std::string::npos, "Inspector shows correct preemption values");
    s = SchedulingManager::simulate(data, Algorithm::Priority);
    decision = DispatchExplainer::explain(data, s, 2);
    require(decision.current == 0 && decision.ready.front() == 0, "Non-preemptive inspector keeps current task first");
    g.start({{1, 1, 3, 1}}, Algorithm::FCFS);
    for (int i = 0; i < 100; ++i) g.update({}, .033);
    require(g.clock_ == 1, "Idle clock stops exactly at arrival and never executes uncaptured work");
}
