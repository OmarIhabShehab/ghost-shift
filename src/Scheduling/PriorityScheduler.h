#pragma once
#include "Scheduling/Scheduler.h"

// Priority scheduling: smallest priority number first (1 = highest), non-preemptive.
class PriorityScheduler : public Scheduler {
public:
    Algorithm algorithm() const override;
    const char* name() const override;
    const char* rule() const override;
    double selectionValue(const Process& process, double remaining) const override;
};
