#include "Display/ConsoleInput.h"
#include <algorithm>
#include <cctype>
#include <climits>
#include <filesystem>
#include <iostream>
#include <sstream>
#include "Files/ScenarioFile.h"
#include "Game/MissionCatalog.h"
#include "Process/ProcessValidator.h"
#include "Process/WorkloadPresets.h"

namespace {

std::string trim(const std::string& text) {
    std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    std::size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

}  // namespace

std::string ConsoleInput::readLine(const std::string& prompt) const {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw InputClosed();
    if (line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3);   // UTF-8 byte-order mark from some editors and pipes
    return trim(line);
}

int ConsoleInput::readInt(const std::string& prompt, int minValue, int maxValue) const {
    while (true) {
        std::vector<int> values;
        if (parseInts(readLine(prompt), values) && values.size() == 1 && values[0] >= minValue && values[0] <= maxValue)
            return values[0];
        std::cout << "  Please enter a whole number from " << minValue << " to " << maxValue << ".\n";
    }
}

bool ConsoleInput::askYesNo(const std::string& prompt) const {
    while (true) {
        std::string answer = readLine(prompt);
        if (!answer.empty()) {
            char first = char(std::tolower(static_cast<unsigned char>(answer[0])));
            if (first == 'y') return true;
            if (first == 'n') return false;
        }
        std::cout << "  Please answer y or n.\n";
    }
}

std::vector<Process> ConsoleInput::readProcesses() const {
    while (true) {
        std::cout << "\nHow do you want to enter the processes?\n"
                  << "  1. Type them in\n"
                  << "  2. Load a CSV file (id,arrival,burst,priority)\n"
                  << "  3. Use a built-in example\n";
        int source = readInt("Choose 1-3: ", 1, 3);
        std::vector<Process> processes = source == 1 ? typeProcesses() : (source == 2 ? loadCsv() : chooseExample());
        if (!processes.empty()) return processes;
    }
}

std::vector<Process> ConsoleInput::typeProcesses() const {
    int count = readInt("Number of processes (1-12): ", 1, 12);
    std::cout << "Enter each process as: ID Arrival Burst Priority   (example: 1 0 8 3)\n";
    std::vector<Process> processes;
    while (int(processes.size()) < count) {
        std::string line = readLine("  Process " + std::to_string(processes.size() + 1) + ": ");
        std::vector<int> v;
        if (!parseInts(line, v) || v.size() != 4) {
            std::cout << "  Please type exactly four whole numbers.\n";
            continue;
        }
        auto candidate = processes;
        candidate.push_back({v[0], v[1], v[2], v[3]});
        std::string error = ProcessValidator::validate(candidate);
        if (!error.empty()) {
            std::cout << "  " << error << "\n";
            continue;
        }
        processes = candidate;
    }
    return processes;
}

std::vector<Process> ConsoleInput::loadCsv() const {
    std::string path = readLine("CSV file path (leave empty to go back): ");
    if (path.size() >= 2 && path.front() == '"' && path.back() == '"') path = path.substr(1, path.size() - 2);
    if (path.empty()) return {};
    auto result = ScenarioFile::load(std::filesystem::path(path).wstring());
    switch (result.status) {
        case CsvStatus::Loaded:
            std::cout << "Loaded " << result.processes.size() << " processes.\n";
            return result.processes;
        case CsvStatus::OpenFailed: std::cout << "  Could not open this file.\n"; break;
        case CsvStatus::BadHeader: std::cout << "  Expected CSV header: id,arrival,burst,priority\n"; break;
        case CsvStatus::TooManyRows: std::cout << "  The hotel supports up to 12 ghosts.\n"; break;
        case CsvStatus::BadRow: std::cout << "  Invalid CSV row. Use four whole numbers separated by commas.\n"; break;
        case CsvStatus::InvalidData: std::cout << "  " << result.validationError << "\n"; break;
    }
    return {};
}

std::vector<Process> ConsoleInput::chooseExample() const {
    std::cout << "\nBuilt-in examples:\n";
    int number = 1;
    for (int i = 0; i < WorkloadPresets::count; ++i)
        std::cout << "  " << number++ << ". Lab preset: " << WorkloadPresets::name(i) << "\n";
    for (int i = 0; i < MissionCatalog::count; ++i)
        std::cout << "  " << number++ << ". Game floor " << i + 1 << ": " << MissionCatalog::name(i) << " ("
                  << MissionCatalog::lesson(i) << ")\n";
    const int total = WorkloadPresets::count + MissionCatalog::count;
    int choice = readInt("Choose 1-" + std::to_string(total) + ": ", 1, total) - 1;
    if (choice < WorkloadPresets::count) return WorkloadPresets::processes(choice);
    return MissionCatalog::processes(choice - WorkloadPresets::count);
}

// Accepts numbers separated by spaces or commas. Returns false for anything that is not a whole number.
bool ConsoleInput::parseInts(const std::string& line, std::vector<int>& values) {
    std::string cleaned = line;
    std::replace(cleaned.begin(), cleaned.end(), ',', ' ');
    std::istringstream stream(cleaned);
    std::string token;
    while (stream >> token) {
        std::size_t used = 0;
        long long number = 0;
        try {
            number = std::stoll(token, &used);
        } catch (...) {
            return false;
        }
        if (used != token.size() || number < INT_MIN || number > INT_MAX) return false;
        values.push_back(int(number));
    }
    return !values.empty();
}
