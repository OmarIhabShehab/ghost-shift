# Ghost Shift

A CPU scheduler you can play. The hotel is haunted, every ghost is a process, and you are the CPU. The scheduling policy decides which ghost you capture next, so you feel what waiting, idle time and preemption cost.

<p align="center"><img src="docs/shift.gif" width="880" alt="A shift on the Archive floor under SRTF. The hunter captures G1, is sent to G2 at time 1 and to G3 at time 2 because each has less work left, while the Gantt chart fills below."></p>

<p align="center"><sub>The Windows game, played by a small script under SRTF. G2 and G3 interrupt the running ghost because each has less work left.</sub></p>

**[Play it in the browser](https://omarihabshehab.github.io/ghost-shift/)** &nbsp;·&nbsp; **[Download for Windows](https://github.com/OmarIhabShehab/ghost-shift/releases/latest)** &nbsp;·&nbsp; **[Report](Report.pdf)** &nbsp;·&nbsp; **[Demo video](site/demo.mp4)**

## What is in it

- **The game.** Five floors, from the Lobby to the Landlord. You run between rooms, dodge curses and hold a beam on the scheduled ghost. The clock on the wall runs all the time, but CPU time moves only while you capture or while no ghost is ready.
- **Step-through mode.** Freezes the shift and explains every decision: who runs, why, who is waiting, and what just happened.
- **The scheduling lab.** A second window with an editor for your own processes, playback, per-process results, a comparison of all four policies, and CSV files in and out.
- **A console menu** for the same algorithms, with text Gantt charts.

| Operating systems | In the hotel |
|---|---|
| Process | A ghost in a room |
| Arrival time | When the ghost appears |
| CPU burst | How long the capture takes |
| Priority | How urgent the ghost is, 1 is the most urgent |
| CPU | You |
| Waiting time | Fear, which lowers the reputation of the hotel |

## Same ghosts, four policies

<p align="center"><img src="docs/compare.png" width="840" alt="The comparison screen of the scheduling lab: Gantt charts and averages of FCFS, SJF, SRTF and Priority for the same six ghosts."></p>

| Policy | Preemptive | Average waiting | Average turnaround |
|---|---|---|---|
| FCFS | no | 6.83 | 10.17 |
| SJF | no | 5.33 | 8.67 |
| **SRTF** | yes | **2.67** | **6.00** |
| Priority | no | 6.17 | 9.50 |

These are CPU time units for the six ghosts of the Archive floor. All four policies finish at time 20 and do the same work. SRTF only changes the order: the first ghost needs 8 units, and it steps aside for the short ones.

## How the scheduler is built

`Scheduler` holds one simulation loop that every policy shares. A policy only says which number to compare, where the smaller one wins, and whether a running process can be interrupted. Apart from its name and description, this is all of SRTF:

```cpp
bool SRTFScheduler::isPreemptive() const { return true; }
double SRTFScheduler::selectionValue(const Process&, double remaining) const { return remaining; }
```

Ties go to the earlier arrival, then to the smaller ID, so every run gives the same result. The game, the lab and the console all read the same `Schedule` object, and the explanations sort the ready queue with the same key as the scheduler.

## Tests

`ShiblangOS.exe --self-test` takes less than a second:

- 68,100 scheduling checks, on cases worked out by hand and on 800 schedules of random workloads with a fixed seed
- game rules: walls, line of sight, hazards, both clocks, winning and losing
- all 20 combinations of floor and policy, played until every ghost is captured

The browser version is a JavaScript port of the scheduler and the game rules, added after the course submission. It is checked against the C++ program: 436 schedules, 836 explained decisions, and 20 full shifts replayed key by key and compared once per second.

## Run it

Download the ZIP from the [latest release](https://github.com/OmarIhabShehab/ghost-shift/releases/latest), extract it and open `ShiblangOS.exe`. Windows may warn that the program is not signed: choose **More info**, then **Run anyway**.

To build it on Windows, use one of these:

- `src\build.bat`, with MinGW-w64 g++. It also runs the tests.
- `cmake -S src -B build` and then `cmake --build build --config Release`.
- Visual Studio 2022, with `src/ShiblangOS.sln`.

The program also starts directly in one mode with `--game`, `--lab` or `--self-test`.

To run the browser version on your own machine, use `python -m http.server -d site 8000` and open `http://localhost:8000`. Its checks run with `node --test tests/engine.test.mjs`.

## Files

| Path | Contents |
|---|---|
| `src/Scheduling/` | The four policies, the shared loop, results and decision explanations |
| `src/Game/` | Game rules and the five floors, without any drawing |
| `src/GUI/` | The game and lab windows, sprites and sound, with Win32 and GDI+ |
| `src/Process/`, `src/Files/`, `src/Display/` | Input checks, CSV files, console menu and tables |
| `src/Tests/` | The self-test |
| `site/` | The browser version |
| `tests/` | The checks of the browser version, and the C++ program that writes the expected results |
| `Report.pdf` | The project report |

## Team

Omar Ihab, Mohamed Tamer, Mazen Mohamed and Mahmoud Ahmed (team sheblagOS). Final project of the Operating Systems course at Zewail City, Fall 2026.
