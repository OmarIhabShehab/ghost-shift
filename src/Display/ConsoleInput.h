#pragma once
#include <stdexcept>
#include <string>
#include <vector>
#include "Process/Process.h"

// Thrown when the console input ends (Ctrl+Z, or the end of a piped input file).
class InputClosed : public std::runtime_error {
public:
    InputClosed() : std::runtime_error("Console input closed") {}
};

// Reads menu choices and process data from the console. Every method asks again until the input is valid.
class ConsoleInput {
public:
    std::string readLine(const std::string& prompt) const;
    int readInt(const std::string& prompt, int minValue, int maxValue) const;
    bool askYesNo(const std::string& prompt) const;

    // Lets the user type processes, load a CSV file or pick a built-in example.
    std::vector<Process> readProcesses() const;

private:
    std::vector<Process> typeProcesses() const;
    std::vector<Process> loadCsv() const;   // empty when loading failed or was cancelled
    std::vector<Process> chooseExample() const;
    static bool parseInts(const std::string& line, std::vector<int>& values);
};
