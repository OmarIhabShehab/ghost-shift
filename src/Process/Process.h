#pragma once

// Input data of one process (a "ghost" in the game).
struct Process {
    int id, arrival, burst, priority;
};

// Results calculated for one process after scheduling.
struct ProcessMetrics {
    int firstStart = -1, completion = 0, turnaround = 0, waiting = 0, response = 0;
};
