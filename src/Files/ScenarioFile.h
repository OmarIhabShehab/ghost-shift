#pragma once
#include <string>
#include <vector>
#include "Process/Process.h"

enum class CsvStatus { Loaded, OpenFailed, BadHeader, TooManyRows, BadRow, InvalidData };

struct CsvLoadResult {
    CsvStatus status = CsvStatus::Loaded;
    std::vector<Process> processes;
    std::string validationError;   // set when status is InvalidData
};

// Reads and writes scenario files (id,arrival,burst,priority) and exports metrics.
class ScenarioFile {
public:
    static CsvLoadResult load(const std::wstring& path);
    static bool save(const std::wstring& path, const std::vector<Process>& processes);
    // Writes the metrics of every process under all four algorithms.
    static bool exportResults(const std::wstring& path, const std::vector<Process>& processes, bool includeFirstStart);

private:
    static void stripCarriageReturn(std::string& row);
    static bool parseRow(const std::string& row, Process& out);
};
