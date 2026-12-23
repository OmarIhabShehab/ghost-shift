#include "Scheduling/Schedule.h"
#include <algorithm>
#include <utility>

Schedule::Schedule(Algorithm algorithm, std::vector<GanttSegment> timeline, std::vector<ProcessMetrics> metrics,
                   double averageWaiting, double averageTurnaround, int finish)
    : algorithm_(algorithm), timeline_(std::move(timeline)), metrics_(std::move(metrics)),
      averageWaiting_(averageWaiting), averageTurnaround_(averageTurnaround), finish_(finish) {}

int Schedule::activeAt(double time) const {
    for (const auto& segment : timeline_)
        if (time >= segment.start && time < segment.end) return segment.process;
    return -1;
}

double Schedule::executedAt(int process, double time) const {
    double result = 0;
    for (const auto& segment : timeline_)
        if (segment.process == process)
            result += std::max(0.0, std::min(time, static_cast<double>(segment.end)) - segment.start);
    return result;
}

double Schedule::waitingAt(int process, const Process& data, double time) const {
    return std::max(0.0, std::min(time, static_cast<double>(metrics_[process].completion))
                             - data.arrival - executedAt(process, time));
}
