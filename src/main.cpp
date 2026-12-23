#include <iostream>
#include <string>
#include <vector>
#include "Display/ConsoleInput.h"
#include "Display/ResultDisplay.h"
#include "GUI/Common/GuiCommon.h"
#include "GUI/Game/GameWindow.h"
#include "GUI/Lab/LabWindow.h"
#include "Scheduling/SchedulingManager.h"
#include "Tests/SelfTest.h"

namespace {

enum MenuOption { Exit = 0, CompareAll = 5, PlayGame = 6, OpenLab = 7, RunTests = 8 };

void showMainMenu() {
    std::cout << "\n==============================================================\n"
              << "   ShiblangOS - CPU Scheduling\n"
              << "==============================================================\n"
              << "  1. FCFS      First Come First Served\n"
              << "  2. SJF       Shortest Job First (non-preemptive)\n"
              << "  3. SRTF      Shortest Remaining Time First (preemptive)\n"
              << "  4. Priority  Smallest number first, 1 = highest (non-preemptive)\n"
              << "  5. Compare all four algorithms\n"
              << "  6. Play the game (Night Service)\n"
              << "  7. Open the scheduling lab (editor, charts, CSV)\n"
              << "  8. Run the self-test\n"
              << "  0. Exit\n";
}

// Offers to reuse the previous processes; otherwise asks for new ones.
std::vector<Process> getProcesses(const ConsoleInput& input, const std::vector<Process>& previous) {
    if (!previous.empty()) {
        ResultDisplay::showProcesses(previous);
        if (input.askYesNo("Use these processes again? (y/n): ")) return previous;
    }
    std::vector<Process> processes = input.readProcesses();
    ResultDisplay::showProcesses(processes);
    return processes;
}

int openGame() {
    gameui::GameWindow window;
    return window.run(GetModuleHandleW(nullptr), SW_SHOWNORMAL);
}

int openLab() {
    labui::LabWindow window;
    return window.run(GetModuleHandleW(nullptr), SW_SHOWNORMAL);
}

int renderPreviews() {
    gameui::GameWindow window;
    return window.renderPreviews();
}

int runCommandLine(const std::string& option) {
    if (option == "--self-test") return SelfTest::run();
    if (option == "--game") return openGame();
    if (option == "--lab") return openLab();
    if (option == "--render-previews") return renderPreviews();
    std::cerr << "Unknown option: " << option << "\nUse --game, --lab, --render-previews or --self-test.\n";
    return 1;
}

void runMenu(const ConsoleInput& input) {
    std::vector<Process> processes;
    while (true) {
        showMainMenu();
        int option = input.readInt("Choose an option (0-8): ", 0, 8);
        if (option == Exit) return;

        if (option <= 4) {
            processes = getProcesses(input, processes);
            auto algorithm = static_cast<Algorithm>(option - 1);
            ResultDisplay::showSchedule(processes, SchedulingManager::simulate(processes, algorithm));
        } else if (option == CompareAll) {
            processes = getProcesses(input, processes);
            ResultDisplay::showComparison(processes);
        } else if (option == PlayGame) {
            std::cout << "Opening the game. Close its window to come back here.\n";
            openGame();
        } else if (option == OpenLab) {
            std::cout << "Opening the lab. Close its window to come back here.\n";
            openLab();
        } else if (option == RunTests) {
            SelfTest::run();
        }

        if (!input.askYesNo("\nRun another algorithm or option? (y/n): ")) return;
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    SetProcessDPIAware();
    GdiplusSession gdiplus;
    if (!gdiplus.ok()) {
        std::cerr << "Could not start GDI+.\n";
        return 1;
    }
    if (argc > 1) return runCommandLine(argv[1]);

    ConsoleInput input;
    try {
        runMenu(input);
    } catch (const InputClosed&) {
        std::cout << "\n";
    }
    std::cout << "Goodbye.\n";
    return 0;
}
