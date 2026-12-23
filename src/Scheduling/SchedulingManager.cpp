#include "Scheduling/SchedulingManager.h"
#include <memory>
#include <stdexcept>
#include <string>
#include "Process/ProcessValidator.h"
#include "Scheduling/FCFSScheduler.h"
#include "Scheduling/PriorityScheduler.h"
#include "Scheduling/SJFScheduler.h"
#include "Scheduling/SRTFScheduler.h"

namespace {

using SchedulerList = std::array<std::unique_ptr<Scheduler>, 4>;

const SchedulerList& allSchedulers() {
    static const SchedulerList list = {std::make_unique<FCFSScheduler>(), std::make_unique<SJFScheduler>(),
                                       std::make_unique<SRTFScheduler>(), std::make_unique<PriorityScheduler>()};
    return list;
}

}  // namespace

const std::array<Algorithm, 4>& SchedulingManager::algorithms() {
    static const std::array<Algorithm, 4> all = {Algorithm::FCFS, Algorithm::SJF, Algorithm::SRTF, Algorithm::Priority};
    return all;
}

const Scheduler& SchedulingManager::scheduler(Algorithm algorithm) {
    for (const auto& candidate : allSchedulers())
        if (candidate->algorithm() == algorithm) return *candidate;
    throw std::invalid_argument("Unknown algorithm");
}

const char* SchedulingManager::name(Algorithm algorithm) { return scheduler(algorithm).name(); }

const char* SchedulingManager::rule(Algorithm algorithm) { return scheduler(algorithm).rule(); }

bool SchedulingManager::isPreemptive(Algorithm algorithm) { return scheduler(algorithm).isPreemptive(); }

Schedule SchedulingManager::simulate(const std::vector<Process>& processes, Algorithm algorithm) {
    std::string error = ProcessValidator::validate(processes);
    if (!error.empty()) throw std::invalid_argument(error);
    return scheduler(algorithm).run(processes);
}
