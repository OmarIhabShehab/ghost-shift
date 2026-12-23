#include "Process/WorkloadPresets.h"
#include <algorithm>

const char* WorkloadPresets::name(int index) {
    const char* names[] = {"Preemption", "All at zero", "Idle gaps", "Tie rules"};
    return names[std::clamp(index, 0, count - 1)];
}

std::vector<Process> WorkloadPresets::processes(int index) {
    switch (index) {
        case 0: return {{1, 0, 8, 3}, {2, 1, 4, 2}, {3, 2, 2, 4}, {4, 3, 1, 1}, {5, 8, 3, 2}, {6, 12, 2, 1}};
        case 1: return {{1, 0, 7, 3}, {2, 0, 2, 2}, {3, 0, 5, 1}, {4, 0, 1, 4}};
        case 2: return {{1, 3, 2, 2}, {2, 8, 3, 1}, {3, 9, 1, 3}, {4, 15, 2, 1}};
        default: return {{3, 0, 3, 2}, {1, 0, 3, 2}, {2, 0, 3, 2}, {4, 1, 2, 1}};
    }
}
