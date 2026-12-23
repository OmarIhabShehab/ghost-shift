#include "Scheduling/PriorityScheduler.h"

Algorithm PriorityScheduler::algorithm() const { return Algorithm::Priority; }

const char* PriorityScheduler::name() const { return "Priority"; }

const char* PriorityScheduler::rule() const { return "Lowest priority number first (1 = highest). Non-preemptive."; }

double PriorityScheduler::selectionValue(const Process& process, double) const { return process.priority; }
