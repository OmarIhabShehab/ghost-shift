#include "Process/ProcessValidator.h"
#include <set>

std::string ProcessValidator::validate(const std::vector<Process>& processes) {
    if (processes.empty()) return "Add at least one ghost before running.";
    if (processes.size() > 12) return "The hotel supports up to 12 ghosts per scenario.";
    std::set<int> ids;
    int total = 0;
    for (const auto& p : processes) {
        if (p.id < 1 || p.id > 9999) return "Ghost IDs must be whole numbers from 1 to 9999.";
        if (!ids.insert(p.id).second) return "Each ghost needs a unique ID.";
        if (p.arrival < 0 || p.arrival > 2000) return "Arrival must be a whole number from 0 to 2000.";
        if (p.burst < 1 || p.burst > 500) return "Burst must be a whole number from 1 to 500.";
        if (p.priority < 1 || p.priority > 9999) return "Priority must be a whole number from 1 to 9999.";
        total += p.burst;
    }
    if (total > 3000) return "Total burst time must not exceed 3000 units.";
    return {};
}
