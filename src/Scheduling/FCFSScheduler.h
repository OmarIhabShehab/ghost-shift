#pragma once
#include "Scheduling/Scheduler.h"

// First Come First Served: earliest arrival first, non-preemptive.
class FCFSScheduler : public Scheduler {
public:
    Algorithm algorithm() const override;
    const char* name() const override;
    const char* rule() const override;
    double selectionValue(const Process& process, double remaining) const override;
};
