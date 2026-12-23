#pragma once
#include <array>
#include <vector>
#include "Process/Process.h"
#include "Scheduling/Algorithm.h"
#include "Scheduling/Schedule.h"

class Scheduler;

// Owns one object of each algorithm and runs the selected one through the Scheduler interface.
class SchedulingManager {
public:
    static const std::array<Algorithm, 4>& algorithms();
    static const Scheduler& scheduler(Algorithm algorithm);
    static const char* name(Algorithm algorithm);
    static const char* rule(Algorithm algorithm);
    static bool isPreemptive(Algorithm algorithm);

    // Throws std::invalid_argument if the workload is not valid.
    static Schedule simulate(const std::vector<Process>& processes, Algorithm algorithm);
};
