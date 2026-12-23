#pragma once
#include <tuple>
#include <vector>
#include "Process/Process.h"
#include "Scheduling/Algorithm.h"
#include "Scheduling/Schedule.h"

// Base class of every scheduling algorithm.
// The simulation loop is shared (run). Each derived algorithm only decides which value is
// compared when the CPU picks the next process, and whether a running process can be preempted.
class Scheduler {
public:
    using SelectionKey = std::tuple<double, int, int>;

    virtual ~Scheduler() = default;

    virtual Algorithm algorithm() const = 0;
    virtual const char* name() const = 0;
    virtual const char* rule() const = 0;
    virtual bool isPreemptive() const;

    // Smaller value wins. `remaining` is the work the process still needs.
    virtual double selectionValue(const Process& process, double remaining) const = 0;

    // Full comparison key: algorithm value, then earlier arrival, then smaller ID.
    SelectionKey selectionKey(const Process& process, double remaining) const;

    // Simulates the workload one time unit at a time.
    Schedule run(const std::vector<Process>& processes) const;

private:
    // Index of the best ready process at `time`, or -1 if none is ready.
    int pickNext(const std::vector<Process>& processes, const std::vector<int>& remaining, int time) const;
};
