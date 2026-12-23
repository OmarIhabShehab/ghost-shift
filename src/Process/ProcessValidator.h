#pragma once
#include <string>
#include <vector>
#include "Process/Process.h"

// Checks that a workload respects the limits of the simulator.
class ProcessValidator {
public:
    // Returns an empty string when the data is valid, otherwise a readable error.
    static std::string validate(const std::vector<Process>& processes);
};
