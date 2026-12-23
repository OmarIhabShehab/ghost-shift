#pragma once
#include <vector>
#include "Process/Process.h"

// The four ready-made workloads offered by the lab editor and the console menu.
class WorkloadPresets {
public:
    static constexpr int count = 4;
    static const char* name(int index);
    static std::vector<Process> processes(int index);
};
