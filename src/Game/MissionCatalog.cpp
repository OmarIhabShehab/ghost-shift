#include "Game/MissionCatalog.h"
#include <algorithm>

std::vector<Process> MissionCatalog::processes(int n) {
    if (n == 0) return {{1, 0, 7, 3}, {2, 1, 3, 2}, {3, 3, 2, 1}, {4, 5, 4, 4}};
    if (n == 1) return {{1, 0, 8, 3}, {2, 1, 4, 2}, {3, 2, 2, 4}, {4, 3, 1, 1}, {5, 8, 3, 2}, {6, 12, 2, 1}};
    if (n == 2) return {{1, 0, 9, 4}, {2, 2, 5, 3}, {3, 3, 3, 2}, {4, 4, 2, 1}, {5, 6, 4, 2}, {6, 9, 6, 1}};
    if (n == 3) return {{1, 0, 7, 3}, {2, 0, 7, 2}, {3, 2, 3, 2}, {4, 3, 3, 1}, {5, 5, 5, 4}, {6, 8, 2, 1}, {7, 11, 4, 2}, {8, 15, 2, 3}};
    return {{1, 0, 8, 4}, {2, 1, 4, 3}, {3, 2, 2, 2}, {4, 4, 5, 2}, {5, 7, 3, 3}, {6, 10, 12, 1}, {7, 12, 2, 2}, {8, 16, 3, 1}};
}

const char* MissionCatalog::name(int n) {
    const char* names[] = {"THE LOBBY", "THE ARCHIVE", "THE BOILER ROOM", "THE BALLROOM", "THE LANDLORD"};
    return names[std::clamp(n, 0, 4)];
}

const char* MissionCatalog::lesson(int n) {
    const char* lessons[] = {"Arrival order & the convoy effect", "Short bursts & preemption", "Urgent work & priority",
                             "Equal values & tie-breaking", "All four policies under pressure"};
    return lessons[std::clamp(n, 0, 4)];
}

const wchar_t* MissionCatalog::briefing(int n) {
    const wchar_t* details[] = {
        L"Start in the guest wing. Learn arrival order and watch a long job hold up short ones.",
        L"Narrow doorways and tall bookshelves. Some spirits fire a three-curse fan. Compare SJF with SRTF.",
        L"Steam vents warn before they erupt. Watch your route while urgent jobs enter the ready queue.",
        L"Marble pillars, crowded rooms and equal job values. Arrival time and ID decide every tie.",
        L"The landlord fires five curses at once. Use your pulse, save energy, and explain every target change."};
    return details[n];
}
