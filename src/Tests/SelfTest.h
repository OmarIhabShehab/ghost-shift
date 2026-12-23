#pragma once
#include <vector>
#include "Scheduling/Schedule.h"

// The scheduling and gameplay test suites (run with --self-test or from the menu).
class SelfTest {
public:
    // Prints PASS/FAIL lines and returns 0 when every check passes.
    static int run();

private:
    inline static int checks_ = 0;

    static void check(bool ok, const char* message);
    static void require(bool ok, const char* message);
    static void expectTimeline(const Schedule& s, const std::vector<GanttSegment>& expected);
    static void schedulingTests();
    static void gameplayTests();
};
