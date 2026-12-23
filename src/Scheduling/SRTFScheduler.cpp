#include "Scheduling/SRTFScheduler.h"

Algorithm SRTFScheduler::algorithm() const { return Algorithm::SRTF; }

const char* SRTFScheduler::name() const { return "SRTF"; }

const char* SRTFScheduler::rule() const { return "Shortest remaining time. A shorter arrival can interrupt."; }

bool SRTFScheduler::isPreemptive() const { return true; }

double SRTFScheduler::selectionValue(const Process&, double remaining) const { return remaining; }
