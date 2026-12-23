#pragma once
#include <cstddef>
#include <vector>
#include "Process/Process.h"
#include "Scheduling/Algorithm.h"

// One block of the Gantt chart. `process` is an index into the input list; -1 means idle.
struct GanttSegment {
    int process;
    int start, end;
};

// The complete result of running one algorithm on one set of processes.
class Schedule {
public:
    Schedule() = default;
    Schedule(Algorithm algorithm, std::vector<GanttSegment> timeline, std::vector<ProcessMetrics> metrics,
             double averageWaiting, double averageTurnaround, int finish);

    Algorithm algorithm() const { return algorithm_; }
    const std::vector<GanttSegment>& timeline() const { return timeline_; }
    const ProcessMetrics& metrics(std::size_t index) const { return metrics_[index]; }
    double averageWaiting() const { return averageWaiting_; }
    double averageTurnaround() const { return averageTurnaround_; }
    int finish() const { return finish_; }

    // Index of the process running at `time`, or -1 when the CPU is idle.
    int activeAt(double time) const;
    // CPU time a process has received up to `time` (fractional times are allowed for animation).
    double executedAt(int process, double time) const;
    // Waiting time a process has accumulated up to `time`.
    double waitingAt(int process, const Process& data, double time) const;

private:
    Algorithm algorithm_ = Algorithm::FCFS;
    std::vector<GanttSegment> timeline_;
    std::vector<ProcessMetrics> metrics_;
    double averageWaiting_ = 0, averageTurnaround_ = 0;
    int finish_ = 0;
};
