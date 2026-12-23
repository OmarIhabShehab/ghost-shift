#include "Scheduling/SJFScheduler.h"

Algorithm SJFScheduler::algorithm() const { return Algorithm::SJF; }

const char* SJFScheduler::name() const { return "SJF"; }

const char* SJFScheduler::rule() const { return "Shortest available burst. Non-preemptive."; }

double SJFScheduler::selectionValue(const Process& process, double) const { return process.burst; }
