#pragma once
#include <string>
#include <vector>
#include "Process/Process.h"
#include "Scheduling/Schedule.h"

// Prints processes, Gantt charts and scheduling statistics to the console.
class ResultDisplay {
public:
    static void showProcesses(const std::vector<Process>& processes);
    static void showSchedule(const std::vector<Process>& processes, const Schedule& schedule);
    static void showComparison(const std::vector<Process>& processes);

private:
    static void heading(const std::string& title);
    static void showGantt(const std::vector<Process>& processes, const Schedule& schedule);
    static std::string label(const std::vector<Process>& processes, int index);
    static std::string twoDecimals(double value);
};
