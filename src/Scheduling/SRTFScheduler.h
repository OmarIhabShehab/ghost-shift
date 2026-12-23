#pragma once
#include "Scheduling/Scheduler.h"

// Shortest Remaining Time First: shortest remaining work, preemptive.
class SRTFScheduler : public Scheduler {
public:
    Algorithm algorithm() const override;
    const char* name() const override;
    const char* rule() const override;
    bool isPreemptive() const override;
    double selectionValue(const Process& process, double remaining) const override;
};
