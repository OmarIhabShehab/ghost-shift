// Writes tests/cases.json: results of the C++ program that the browser version must reproduce.
// Build it from the src folder with g++:
//   g++ -std=c++17 -O2 -I. ../tests/make_cases.cpp Process/ProcessValidator.cpp Process/WorkloadPresets.cpp Scheduling/Schedule.cpp Scheduling/Scheduler.cpp Scheduling/FCFSScheduler.cpp Scheduling/SJFScheduler.cpp Scheduling/SRTFScheduler.cpp Scheduling/PriorityScheduler.cpp Scheduling/SchedulingManager.cpp Scheduling/DispatchExplainer.cpp Game/MissionCatalog.cpp Game/GhostHuntGame.cpp -static -o make_cases.exe
//   make_cases.exe > ../tests/cases.json
#include <cstdio>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "Game/GhostHuntGame.h"
#include "Game/MissionCatalog.h"
#include "Process/WorkloadPresets.h"
#include "Scheduling/DispatchExplainer.h"
#include "Scheduling/SchedulingManager.h"
#include "bot.h"

static std::string number(double n) {
    char text[40];
    std::snprintf(text, sizeof text, "%.9g", n);
    return text;
}

template <class T, class F>
static std::string list(const T& items, F each) {
    std::string out = "[";
    for (const auto& item : items) out += (out.size() > 1 ? "," : "") + each(item);
    return out + "]";
}

static std::string workload(const std::vector<Process>& data) {
    return list(data, [](const Process& p) {
        return "[" + std::to_string(p.id) + "," + std::to_string(p.arrival) + "," + std::to_string(p.burst) + "," + std::to_string(p.priority) + "]";
    });
}

static std::string schedules(const std::vector<Process>& data) {
    return list(SchedulingManager::algorithms(), [&](Algorithm a) {
        auto s = SchedulingManager::simulate(data, a);
        std::vector<int> indices(data.size());
        for (std::size_t i = 0; i < data.size(); ++i) indices[i] = int(i);
        return "{\"timeline\":" + list(s.timeline(), [](const GanttSegment& g) {
                   return "[" + std::to_string(g.process) + "," + std::to_string(g.start) + "," + std::to_string(g.end) + "]";
               }) + ",\"response\":" + list(indices, [&](int i) { return std::to_string(s.metrics(i).response); }) +
               ",\"waiting\":" + list(indices, [&](int i) { return std::to_string(s.metrics(i).waiting); }) +
               ",\"average\":[" + number(s.averageWaiting()) + "," + number(s.averageTurnaround()) + "]}";
    });
}

// One line of text per time unit: ready queue, reason and event log.
static std::string decisions(const std::vector<Process>& data) {
    return list(SchedulingManager::algorithms(), [&](Algorithm a) {
        auto s = SchedulingManager::simulate(data, a);
        std::vector<int> times;
        for (int t = 0; t <= s.finish(); ++t) times.push_back(t);
        return list(times, [&](int t) {
            auto d = DispatchExplainer::explain(data, s, t);
            std::string line;
            for (int i : d.ready) line += std::to_string(i) + " ";
            line += "| " + d.reason;
            for (const auto& event : d.history) line += " | " + event;
            return "\"" + line + "\"";
        });
    });
}

// Plays a whole shift with the scripted player. The inputs are stored as [keys, frames] runs.
static std::string shift(int level, Algorithm algorithm, bool hard) {
    GhostHuntGame game;
    game.start(MissionCatalog::processes(level), algorithm, level, hard);
    std::string runs, points;
    int last = -1, length = 0, frame = 0;
    auto flush = [&] { if (length) runs += (runs.empty() ? "[" : ",[") + std::to_string(last) + "," + std::to_string(length) + "]"; };
    auto checkpoint = [&] {
        points += (points.empty() ? "[" : ",[") + std::to_string(frame);
        for (double v : {game.clock(), game.player().x, game.player().y, game.health(), game.battery(), double(game.bullets().size()),
                         double(game.particles().size()), double(game.captured()), double(game.preemptions()), double(game.hitsTaken()),
                         double(game.score())})
            points += "," + number(v);
        points += "]";
    };
    for (; frame < 60 * 90 && game.state() == GameState::Playing; ++frame) {
        if (frame % 60 == 0) checkpoint();
        auto in = botInput(game);
        int keys = in.up | in.down << 1 | in.left << 2 | in.right << 3 | in.dash << 4 | in.pulse << 5 | in.channel << 6;
        if (keys != last) { flush(); last = keys; length = 0; }
        ++length;
        game.update(in, 1.0 / 60);
    }
    flush();
    checkpoint();
    std::cerr << MissionCatalog::name(level) << (hard ? " hard " : " ") << SchedulingManager::name(algorithm) << ": "
              << (game.state() == GameState::Won ? "won" : game.state() == GameState::Lost ? "lost" : "still playing") << ", "
              << frame / 60.0 << " s, health " << game.health() << ", preemptions " << game.preemptions() << "\n";
    return "{\"level\":" + std::to_string(level) + ",\"policy\":" + std::to_string(int(algorithm)) + ",\"hard\":" + (hard ? "true" : "false") +
           ",\"won\":" + (game.state() == GameState::Won ? "true" : "false") + ",\"inputs\":[" + runs + "],\"checkpoints\":[" + points + "]}";
}

int main() {
    std::vector<std::vector<Process>> named, random;
    for (int i = 0; i < MissionCatalog::count; ++i) named.push_back(MissionCatalog::processes(i));
    for (int i = 0; i < WorkloadPresets::count; ++i) named.push_back(WorkloadPresets::processes(i));
    std::mt19937 rng(328);
    for (int run = 0; run < 100; ++run) {
        std::vector<Process> data;
        int n = 1 + rng() % 12;
        for (int i = 0; i < n; ++i) data.push_back({n - i, int(rng() % 25), 1 + int(rng() % 12), 1 + int(rng() % 5)});
        random.push_back(data);
    }
    auto named_case = [](const std::vector<Process>& d) { return "{\"processes\":" + workload(d) + ",\"schedules\":" + schedules(d) + ",\"decisions\":" + decisions(d) + "}"; };
    auto random_case = [](const std::vector<Process>& d) { return "{\"processes\":" + workload(d) + ",\"schedules\":" + schedules(d) + "}"; };
    std::cout << "{\"named\":" << list(named, named_case) << ",\n\"random\":" << list(random, random_case) << ",\n\"shifts\":[";
    bool first = true;
    for (int level = 0; level < 5; ++level)
        for (auto algorithm : SchedulingManager::algorithms()) {
            std::cout << (first ? "" : ",\n") << shift(level, algorithm, algorithm == Algorithm::SJF);
            first = false;
        }
    std::cout << "]}\n";
    return 0;
}
