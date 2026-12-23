#pragma once
#include "Scheduling/Scheduler.h"

// Shortest Job First: shortest burst among ready processes, non-preemptive.
class SJFScheduler : public Scheduler {
public:
    Algorithm algorithm() const override;
    const char* name() const override;
    const char* rule() const override;
    double selectionValue(const Process& process, double remaining) const override;
};
