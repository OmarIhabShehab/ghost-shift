#include "Scheduling/Scheduler.h"
#include <utility>

bool Scheduler::isPreemptive() const { return false; }

Scheduler::SelectionKey Scheduler::selectionKey(const Process& process, double remaining) const {
    return std::make_tuple(selectionValue(process, remaining), process.arrival, process.id);
}

Schedule Scheduler::run(const std::vector<Process>& processes) const {
    const int count = static_cast<int>(processes.size());
    std::vector<GanttSegment> timeline;
    std::vector<ProcessMetrics> metrics(processes.size());
    std::vector<int> remaining;
    for (const auto& p : processes) remaining.push_back(p.burst);

    int time = 0, current = -1, finished = 0;
    while (finished < count) {
        // Non-preemptive algorithms only choose when the CPU is free.
        if (current < 0 || isPreemptive()) current = pickNext(processes, remaining, time);

        if (timeline.empty() || timeline.back().process != current)
            timeline.push_back({current, time, time + 1});
        else
            timeline.back().end = time + 1;

        if (current >= 0) {
            auto& m = metrics[current];
            if (m.firstStart < 0) m.firstStart = time;
            if (--remaining[current] == 0) {
                m.completion = time + 1;
                ++finished;
                current = -1;
            }
        }
        ++time;
    }

    double totalWaiting = 0, totalTurnaround = 0;
    for (std::size_t i = 0; i < processes.size(); ++i) {
        auto& m = metrics[i];
        m.turnaround = m.completion - processes[i].arrival;
        m.waiting = m.turnaround - processes[i].burst;
        m.response = m.firstStart - processes[i].arrival;
        totalWaiting += m.waiting;
        totalTurnaround += m.turnaround;
    }
    totalWaiting /= processes.size();
    totalTurnaround /= processes.size();
    return Schedule(algorithm(), std::move(timeline), std::move(metrics), totalWaiting, totalTurnaround, time);
}

int Scheduler::pickNext(const std::vector<Process>& processes, const std::vector<int>& remaining, int time) const {
    int chosen = -1;
    for (int i = 0; i < static_cast<int>(processes.size()); ++i) {
        if (processes[i].arrival > time || remaining[i] == 0) continue;
        if (chosen < 0 || selectionKey(processes[i], remaining[i]) < selectionKey(processes[chosen], remaining[chosen]))
            chosen = i;
    }
    return chosen;
}
