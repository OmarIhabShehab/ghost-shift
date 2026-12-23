#include "Files/ScenarioFile.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include "Process/ProcessValidator.h"
#include "Scheduling/SchedulingManager.h"

namespace {
const char* const csvHeader = "id,arrival,burst,priority";
}

CsvLoadResult ScenarioFile::load(const std::wstring& path) {
    CsvLoadResult result;
    std::ifstream file{std::filesystem::path(path)};
    if (!file) {
        result.status = CsvStatus::OpenFailed;
        return result;
    }
    std::string row;
    std::getline(file, row);
    stripCarriageReturn(row);
    if (row != csvHeader) {
        result.status = CsvStatus::BadHeader;
        return result;
    }
    std::vector<Process> loaded;
    while (std::getline(file, row)) {
        stripCarriageReturn(row);
        if (row.empty()) continue;
        if (loaded.size() >= 12) {
            result.status = CsvStatus::TooManyRows;
            return result;
        }
        Process process{};
        if (!parseRow(row, process)) {
            result.status = CsvStatus::BadRow;
            return result;
        }
        loaded.push_back(process);
    }
    auto error = ProcessValidator::validate(loaded);
    if (!error.empty()) {
        result.status = CsvStatus::InvalidData;
        result.validationError = error;
        return result;
    }
    result.processes = loaded;
    return result;
}

bool ScenarioFile::save(const std::wstring& path, const std::vector<Process>& processes) {
    std::ofstream file{std::filesystem::path(path)};
    file << csvHeader << '\n';
    for (const auto& p : processes) file << p.id << ',' << p.arrival << ',' << p.burst << ',' << p.priority << '\n';
    return static_cast<bool>(file);
}

bool ScenarioFile::exportResults(const std::wstring& path, const std::vector<Process>& processes, bool includeFirstStart) {
    std::ofstream file{std::filesystem::path(path)};
    file << "algorithm,id,arrival,burst,priority," << (includeFirstStart ? "first_start," : "")
         << "completion,turnaround,waiting,response,average_waiting,average_turnaround\n";
    for (auto algorithm : SchedulingManager::algorithms()) {
        auto s = SchedulingManager::simulate(processes, algorithm);
        for (std::size_t i = 0; i < processes.size(); ++i) {
            const auto& t = processes[i];
            const auto& m = s.metrics(i);
            file << SchedulingManager::name(algorithm) << ',' << t.id << ',' << t.arrival << ',' << t.burst << ','
                 << t.priority << ',';
            if (includeFirstStart) file << m.firstStart << ',';
            file << m.completion << ',' << m.turnaround << ',' << m.waiting << ',' << m.response << ','
                 << s.averageWaiting() << ',' << s.averageTurnaround() << '\n';
        }
    }
    return static_cast<bool>(file);
}

void ScenarioFile::stripCarriageReturn(std::string& row) {
    if (!row.empty() && row.back() == '\r') row.pop_back();
}

// A row must hold exactly four whole numbers (up to 8 digits each).
bool ScenarioFile::parseRow(const std::string& row, Process& out) {
    std::istringstream parser(row);
    std::string cell;
    int v[4]{};
    for (int i = 0; i < 4; ++i) {
        if (!std::getline(parser, cell, ',')) return false;
        if (cell.empty() || cell.size() > 8 || cell.find_first_not_of("0123456789") != std::string::npos) return false;
        v[i] = std::stoi(cell);
    }
    if (std::getline(parser, cell, ',') || row.back() == ',') return false;
    out = {v[0], v[1], v[2], v[3]};
    return true;
}
