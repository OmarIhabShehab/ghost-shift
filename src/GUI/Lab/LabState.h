#pragma once
#include <string>
#include <vector>
#include "GUI/Lab/LabTheme.h"
#include "Process/Process.h"
#include "Scheduling/Algorithm.h"
#include "Scheduling/Schedule.h"

namespace labui {

// Everything the lab screens need to know.
struct LabState {
    Screen screen = Screen::Hotel;
    Algorithm selected = Algorithm::SRTF;
    std::vector<Process> processes;
    Schedule schedule;
    double cursor = 0, speed = 1;   // animation time and speed on the hotel screen
    bool playing = false;
    int selectedRow = -1;
    std::wstring message;
    bool messageError = false;
};

}  // namespace labui
