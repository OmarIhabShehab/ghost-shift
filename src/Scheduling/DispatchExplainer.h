#pragma once
#include <string>
#include <vector>
#include "Process/Process.h"
#include "Scheduling/Schedule.h"

struct DispatchDecision {
    int current = -1, nextArrival = -1;
    std::vector<int> ready;             // ready processes, in the order the policy ranks them
    std::string reason, policy;
    std::vector<std::string> history;   // last three events (arrive / run / preempt / idle / done)
};

// Explains the CPU decision at one moment of a finished schedule (used by the game HUD).
class DispatchExplainer {
public:
    static DispatchDecision explain(const std::vector<Process>& processes, const Schedule& schedule, double time);

private:
    static std::string number(double n);
    static std::string ghost(const std::vector<Process>& processes, int index);
    static void describeChoice(const std::vector<Process>& processes, const Schedule& schedule, double time,
                               DispatchDecision& decision);
    static std::vector<std::string> recentEvents(const std::vector<Process>& processes, const Schedule& schedule,
                                                 double time);
};
