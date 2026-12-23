#include "Display/ResultDisplay.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include "Scheduling/SchedulingManager.h"

void ResultDisplay::showProcesses(const std::vector<Process>& processes) {
    std::cout << "\nProcesses:\n  " << std::left << std::setw(8) << "Ghost" << std::right << std::setw(8) << "Arrival"
              << std::setw(7) << "Burst" << std::setw(10) << "Priority" << "\n";
    for (std::size_t i = 0; i < processes.size(); ++i) {
        const auto& p = processes[i];
        std::cout << "  " << std::left << std::setw(8) << label(processes, int(i)) << std::right << std::setw(8) << p.arrival
                  << std::setw(7) << p.burst << std::setw(10) << p.priority << "\n";
    }
}

void ResultDisplay::showSchedule(const std::vector<Process>& processes, const Schedule& schedule) {
    Algorithm algorithm = schedule.algorithm();
    heading(std::string(SchedulingManager::name(algorithm)) + ": " + SchedulingManager::rule(algorithm));
    std::cout << "Gantt chart:\n";
    showGantt(processes, schedule);

    const char* columns[] = {"AT", "BT", "P", "Start", "CT", "TAT", "WT", "RT"};
    std::cout << "\n  " << std::left << std::setw(7) << "Ghost" << std::right;
    for (const char* column : columns) std::cout << std::setw(7) << column;
    std::cout << "\n";
    for (std::size_t i = 0; i < processes.size(); ++i) {
        const auto& p = processes[i];
        const auto& m = schedule.metrics(i);
        int values[] = {p.arrival, p.burst, p.priority, m.firstStart, m.completion, m.turnaround, m.waiting, m.response};
        std::cout << "  " << std::left << std::setw(7) << label(processes, int(i)) << std::right;
        for (int value : values) std::cout << std::setw(7) << value;
        std::cout << "\n";
    }
    std::cout << "\n  Average waiting time    : " << twoDecimals(schedule.averageWaiting()) << "\n"
              << "  Average turnaround time : " << twoDecimals(schedule.averageTurnaround()) << "\n"
              << "  Finish time             : " << schedule.finish() << "\n"
              << "  (CT = completion, TAT = CT - AT, WT = TAT - BT, RT = first start - AT)\n";
}

void ResultDisplay::showComparison(const std::vector<Process>& processes) {
    heading("Comparison of all four algorithms on the same processes");
    std::vector<Schedule> schedules;
    double lowestWait = 1e9;
    for (auto algorithm : SchedulingManager::algorithms()) {
        schedules.push_back(SchedulingManager::simulate(processes, algorithm));
        lowestWait = std::min(lowestWait, schedules.back().averageWaiting());
    }
    std::cout << "  " << std::left << std::setw(11) << "Algorithm" << std::setw(12) << "Preemptive" << std::right
              << std::setw(8) << "Avg WT" << std::setw(10) << "Avg TAT" << std::setw(8) << "Finish" << "\n";
    std::string winners;
    for (const auto& s : schedules) {
        Algorithm a = s.algorithm();
        std::cout << "  " << std::left << std::setw(11) << SchedulingManager::name(a) << std::setw(12)
                  << (SchedulingManager::isPreemptive(a) ? "Yes" : "No") << std::right << std::setw(8)
                  << twoDecimals(s.averageWaiting()) << std::setw(10) << twoDecimals(s.averageTurnaround()) << std::setw(8)
                  << s.finish() << "\n";
        if (std::abs(s.averageWaiting() - lowestWait) < 1e-8) winners += (winners.empty() ? "" : ", ") + std::string(SchedulingManager::name(a));
    }
    std::cout << "\n  Lowest average waiting time: " << winners << "\n";
    for (const auto& s : schedules) {
        std::cout << "\n" << SchedulingManager::name(s.algorithm()) << ":\n";
        showGantt(processes, s);
    }
}

void ResultDisplay::heading(const std::string& title) {
    std::string rule(title.size() + 4, '=');
    std::cout << "\n" << rule << "\n  " << title << "\n" << rule << "\n";
}

// Draws the timeline as boxes; very long schedules are listed as intervals instead.
void ResultDisplay::showGantt(const std::vector<Process>& processes, const Schedule& schedule) {
    const auto& timeline = schedule.timeline();
    const int finish = schedule.finish();
    const int scale = finish <= 20 ? 4 : (finish <= 40 ? 2 : 1);
    std::vector<int> widths;
    int total = 1;
    for (const auto& seg : timeline) {
        int width = std::max(int(label(processes, seg.process).size()) + 2, (seg.end - seg.start) * scale);
        widths.push_back(width);
        total += width + 1;
    }
    if (total > 110) {
        for (const auto& seg : timeline)
            std::cout << "  [" << seg.start << ", " << seg.end << ")  " << label(processes, seg.process) << "\n";
        return;
    }

    std::string border = "+", middle = "|", times(total + 8, ' ');
    int position = 0, lastEnd = -1;
    auto placeTime = [&](int at, int value) {
        std::string text = std::to_string(value);
        if (at <= lastEnd) return;
        times.replace(at, text.size(), text);
        lastEnd = at + int(text.size());
    };
    placeTime(0, 0);
    for (std::size_t i = 0; i < timeline.size(); ++i) {
        std::string name = label(processes, timeline[i].process);
        int width = widths[i], left = (width - int(name.size())) / 2;
        border += std::string(width, '-') + "+";
        middle += std::string(left, ' ') + name + std::string(width - left - int(name.size()), ' ') + "|";
        position += width + 1;
        placeTime(position, timeline[i].end);
    }
    times.erase(times.find_last_not_of(' ') + 1);
    std::cout << "  " << border << "\n  " << middle << "\n  " << border << "\n  " << times << "\n";
}

std::string ResultDisplay::label(const std::vector<Process>& processes, int index) {
    return index < 0 ? "IDLE" : "G" + std::to_string(processes[index].id);
}

std::string ResultDisplay::twoDecimals(double value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << value;
    return out.str();
}
