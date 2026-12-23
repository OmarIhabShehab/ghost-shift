# ShiblangOS – CPU Scheduling (C++ OOP project)

A CPU scheduling simulator with four algorithms (FCFS, SJF, SRTF, Priority), a console menu, a ghost-hunting
game that teaches the algorithms, and a scheduling lab with an editor and charts. Windows only (Win32 + GDI+).

## Project structure

```
ShiblangOS_Project/
├── main.cpp                  Console menu loop; connects the components below
├── Process/                  Process data, input validation, ready-made workloads
├── Scheduling/               Scheduler base class, the four algorithms, SchedulingManager,
│                             Schedule (results), DispatchExplainer (decision text for the game)
├── Display/                  ConsoleInput (reading menu choices and processes), ResultDisplay (tables, Gantt charts)
├── Files/                    ScenarioFile: CSV load/save and results export
├── Game/                     Game rules (GhostHuntGame), floors (MissionCatalog), small game types
├── GUI/Common/               Windows/GDI+ setup, file dialog, shared helpers
├── GUI/Lab/                  Scheduling lab window and its screens
├── GUI/Game/                 Game window, renderers, sprites and sound
├── Tests/                    SelfTest: scheduling and gameplay test suites
├── examples/                 Sample CSV inputs
├── ShiblangOS.sln, ShiblangOS.vcxproj   Visual Studio 2022 solution
├── build.bat, CMakeLists.txt, .vscode/
```

## How the scheduling classes work

`Scheduler` is an abstract base class. It holds the time-unit simulation loop (`run`) that every algorithm shares.
Each derived class overrides only what makes the algorithm different:

| Class               | `selectionValue()` (smaller wins) | `isPreemptive()` |
|---------------------|-----------------------------------|------------------|
| `FCFSScheduler`     | arrival time                      | no               |
| `SJFScheduler`      | burst time                        | no               |
| `SRTFScheduler`     | remaining time                    | yes              |
| `PriorityScheduler` | priority number (1 = highest)     | no               |

Ties always go to the earlier arrival, then the smaller ID. `SchedulingManager` owns one object of each algorithm
(`std::unique_ptr<Scheduler>`) and runs the selected one through the base-class interface.

## Build

**Visual Studio 2022:** open `ShiblangOS.sln`. All files appear in Solution Explorer under the same folders
(Process, Scheduling, Display, ...). Choose `Debug` or `Release`, then press `F5` to build and run, or `Ctrl+F5` to run
without the debugger. The program starts with the console menu. The exe is written to `bin\Debug` or `bin\Release`.
To open the game directly, add `--game` under Project > Properties > Debugging > Command Arguments.

**Option 1: build.bat** (MinGW-w64 g++, for example from MSYS2). It builds `ShiblangOS.exe` and runs the tests.

```
build.bat          optimized build
build.bat debug    debug build (-O0 -g)
```

**Option 2: one g++ command** from the project folder (every `.cpp` file is listed, because g++ on Windows does not expand `*.cpp`):

```
g++ -std=c++17 -O2 -Wall -Wextra -I. -DUNICODE -D_UNICODE -DNOMINMAX main.cpp Process/ProcessValidator.cpp Process/WorkloadPresets.cpp Scheduling/Schedule.cpp Scheduling/Scheduler.cpp Scheduling/FCFSScheduler.cpp Scheduling/SJFScheduler.cpp Scheduling/SRTFScheduler.cpp Scheduling/PriorityScheduler.cpp Scheduling/SchedulingManager.cpp Scheduling/DispatchExplainer.cpp Game/MissionCatalog.cpp Game/GhostHuntGame.cpp Files/ScenarioFile.cpp Display/ConsoleInput.cpp Display/ResultDisplay.cpp GUI/Common/GuiCommon.cpp GUI/Lab/LabCanvas.cpp GUI/Lab/LabRenderer.cpp GUI/Lab/LabWindow.cpp GUI/Game/GameCanvas.cpp GUI/Game/SpriteArt.cpp GUI/Game/WorldRenderer.cpp GUI/Game/GameScreenRenderer.cpp GUI/Game/SoundSystem.cpp GUI/Game/GameWindow.cpp Tests/SelfTest.cpp -static -lgdiplus -lcomdlg32 -lgdi32 -luser32 -lwinmm -o ShiblangOS.exe
```

**Option 3: CMake** (Visual Studio or MinGW):

```
cmake -S . -B build
cmake --build build --config Release
```

**VS Code:** open the folder and press `Ctrl+Shift+B` (runs `build.bat`). The tasks "Run ShiblangOS (menu)" and
"Run self-test" are under *Terminal > Run Task*.

## Run

| Command                            | What it does                                        |
|------------------------------------|-----------------------------------------------------|
| `ShiblangOS.exe`                   | Console menu (algorithms, comparison, game, lab, tests) |
| `ShiblangOS.exe --game`            | Opens the game directly                             |
| `ShiblangOS.exe --lab`             | Opens the scheduling lab directly                   |
| `ShiblangOS.exe --self-test`       | Runs all tests; exit code 0 means everything passed |
| `ShiblangOS.exe --render-previews` | Saves screenshots of the game screens to `screenshots/` |

In the menu, choose an algorithm (1–4) or the comparison (5), then enter the processes by typing them
(`ID Arrival Burst Priority`, for example `1 0 8 3`), loading a CSV file, or picking a built-in example.
After the results, answer `y` to return to the menu or `n` to exit.

CSV format:

```
id,arrival,burst,priority
1,0,8,3
2,1,4,1
3,2,2,2
```

Limits: up to 12 processes, ID 1–9999, arrival 0–2000, burst 1–500, priority 1–9999, total burst up to 3000.
