#include "Scheduling/FCFSScheduler.h"

Algorithm FCFSScheduler::algorithm() const { return Algorithm::FCFS; }

const char* FCFSScheduler::name() const { return "FCFS"; }

const char* FCFSScheduler::rule() const { return "Arrival order. Finish the current ghost before switching."; }

double FCFSScheduler::selectionValue(const Process& process, double) const { return process.arrival; }
