#pragma once
#include <vector>
#include "Process/Process.h"

// The five built-in floors and their process sets.
class MissionCatalog {
public:
    static constexpr int count = 5;
    static std::vector<Process> processes(int index);
    static const char* name(int index);
    static const char* lesson(int index);
    static const wchar_t* briefing(int index);
};
