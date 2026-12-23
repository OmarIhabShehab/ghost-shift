#include "Scheduling/DispatchExplainer.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <utility>
#include "Scheduling/Scheduler.h"
#include "Scheduling/SchedulingManager.h"

DispatchDecision DispatchExplainer::explain(const std::vector<Process>& processes, const Schedule& schedule, double time) {
    DispatchDecision d;
    d.current = schedule.activeAt(time);
    for (int i = 0; i < int(processes.size()); ++i) {
        const Process& p = processes[i];
        if (p.arrival <= time && schedule.metrics(i).completion > time) d.ready.push_back(i);
        if (p.arrival > time && (d.nextArrival < 0 || p.arrival < processes[d.nextArrival].arrival ||
                                 (p.arrival == processes[d.nextArrival].arrival && p.id < processes[d.nextArrival].id)))
            d.nextArrival = i;
    }

    // Rank the ready queue with the same key the scheduler uses.
    const Scheduler& policy = SchedulingManager::scheduler(schedule.algorithm());
    auto remaining = [&](int i) { return processes[i].burst - schedule.executedAt(i, time); };
    auto key = [&](int i) { return policy.selectionKey(processes[i], remaining(i)); };
    std::sort(d.ready.begin(), d.ready.end(), [&](int a, int b) { return key(a) < key(b); });
    if (d.current >= 0 && !policy.isPreemptive()) {
        // A non-preemptive running process stays first in the list.
        auto position = std::find(d.ready.begin(), d.ready.end(), d.current);
        if (position != d.ready.end()) std::rotate(d.ready.begin(), position, position + 1);
    }

    describeChoice(processes, schedule, time, d);
    d.history = recentEvents(processes, schedule, time);
    return d;
}

std::string DispatchExplainer::number(double n) {
    std::ostringstream s;
    s << std::fixed << std::setprecision(std::abs(n - std::round(n)) < 1e-7 ? 0 : 1) << n;
    return s.str();
}

std::string DispatchExplainer::ghost(const std::vector<Process>& processes, int index) {
    return "G" + std::to_string(processes[index].id);
}

void DispatchExplainer::describeChoice(const std::vector<Process>& processes, const Schedule& s, double time,
                                       DispatchDecision& d) {
    if (d.current < 0) {
        d.reason = time >= s.finish() ? "All processes completed." : "CPU idle: no arrived process is ready.";
        return;
    }
    const int i = d.current;
    const std::string g = ghost(processes, i);
    switch (s.algorithm()) {
        case Algorithm::FCFS:
            d.reason = g + " was first in arrival order (AT=" + number(processes[i].arrival) + "). It runs to completion.";
            d.policy = "FCFS / arrival order, then smaller ID.";
            break;
        case Algorithm::SJF:
            d.reason = g + " was selected with BT=" + number(processes[i].burst) + ". A running job cannot be interrupted.";
            d.policy = "SJF / shortest available burst when CPU becomes free.";
            break;
        case Algorithm::SRTF: {
            double remaining = processes[i].burst - s.executedAt(i, time);
            d.reason = g + " has the least remaining work: " + number(remaining) + " units.";
            if (d.ready.size() > 1) {
                int other = d.ready[1];
                double r = processes[other].burst - s.executedAt(other, time);
                if (std::abs(r - remaining) < 1e-7)
                    d.reason = "Equal remaining time: " + g + " wins by arrival, then ID.";
                else
                    d.reason = g + ": " + number(remaining) + " left < " + ghost(processes, other) + ": " + number(r) +
                               " left. Choose the shorter remainder.";
            }
            d.policy = "SRTF / compare remaining time at every arrival.";
            break;
        }
        case Algorithm::Priority: {
            bool urgent = false;
            for (auto j : d.ready)
                if (processes[j].priority < processes[i].priority) urgent = true;
            d.reason = urgent ? g + " keeps the CPU. Higher-priority arrivals must wait: no preemption."
                              : g + " selected with P=" + number(processes[i].priority) + ". The smallest priority number wins.";
            d.policy = "Priority / smallest P wins; 1 is highest.";
            break;
        }
    }
}

// The event log is built from the real schedule boundaries, not from gameplay guesses.
std::vector<std::string> DispatchExplainer::recentEvents(const std::vector<Process>& processes, const Schedule& s,
                                                         double time) {
    std::vector<std::pair<double, std::string>> events;
    for (int i = 0; i < int(processes.size()); ++i)
        if (processes[i].arrival <= time)
            events.push_back({double(processes[i].arrival), "t=" + number(processes[i].arrival) + "  ARRIVE " + ghost(processes, i)});

    int previous = -1;
    for (const auto& seg : s.timeline()) {
        if (seg.start > time) break;
        if (seg.process >= 0) {
            bool preempt = previous >= 0 && s.metrics(previous).completion > seg.start;
            std::string event = "t=" + number(seg.start) + (preempt ? "  PREEMPT " : "  RUN ");
            if (preempt)
                event += ghost(processes, previous) + " (" + number(processes[previous].burst - s.executedAt(previous, seg.start)) + ") -> ";
            event += ghost(processes, seg.process);
            if (preempt) event += " (" + number(processes[seg.process].burst - s.executedAt(seg.process, seg.start)) + ")";
            events.push_back({double(seg.start) + .01, event});
        } else {
            events.push_back({double(seg.start) + .01, "t=" + number(seg.start) + "  IDLE"});
        }
        previous = seg.process;
    }

    for (int i = 0; i < int(processes.size()); ++i)
        if (s.metrics(i).completion <= time)
            events.push_back({double(s.metrics(i).completion) - .01,
                              "t=" + number(s.metrics(i).completion) + "  DONE " + ghost(processes, i)});

    std::stable_sort(events.begin(), events.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<std::string> history;
    for (std::size_t i = events.size() > 3 ? events.size() - 3 : 0; i < events.size(); ++i) history.push_back(events[i].second);
    return history;
}
