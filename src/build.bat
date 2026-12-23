@echo off
rem Builds ShiblangOS.exe with MinGW-w64 g++ and runs the test suite.
rem Usage:  build.bat          optimized build
rem         build.bat debug    debug build (-O0 -g)
setlocal
cd /d "%~dp0"

if exist "C:\msys64\ucrt64\bin\g++.exe" (
    set "PATH=C:\msys64\ucrt64\bin;%PATH%"
) else if exist "C:\msys64\mingw64\bin\g++.exe" (
    set "PATH=C:\msys64\mingw64\bin;%PATH%"
) else (
    where g++ >nul 2>nul
    if errorlevel 1 (
        echo C++ compiler not found. Install MinGW-w64 GCC from MSYS2, or use CMake.
        exit /b 1
    )
)

set "FLAGS=-std=c++17 -O2 -Wall -Wextra"
if /i "%~1"=="debug" set "FLAGS=-std=c++17 -O0 -g -Wall -Wextra"

set SOURCES=main.cpp ^
 Process\ProcessValidator.cpp Process\WorkloadPresets.cpp ^
 Scheduling\Schedule.cpp Scheduling\Scheduler.cpp ^
 Scheduling\FCFSScheduler.cpp Scheduling\SJFScheduler.cpp Scheduling\SRTFScheduler.cpp Scheduling\PriorityScheduler.cpp ^
 Scheduling\SchedulingManager.cpp Scheduling\DispatchExplainer.cpp ^
 Game\MissionCatalog.cpp Game\GhostHuntGame.cpp ^
 Files\ScenarioFile.cpp ^
 Display\ConsoleInput.cpp Display\ResultDisplay.cpp ^
 GUI\Common\GuiCommon.cpp ^
 GUI\Lab\LabCanvas.cpp GUI\Lab\LabRenderer.cpp GUI\Lab\LabWindow.cpp ^
 GUI\Game\GameCanvas.cpp GUI\Game\SpriteArt.cpp GUI\Game\WorldRenderer.cpp GUI\Game\GameScreenRenderer.cpp ^
 GUI\Game\SoundSystem.cpp GUI\Game\GameWindow.cpp ^
 Tests\SelfTest.cpp

echo Building ShiblangOS...
g++ %FLAGS% -I. -DUNICODE -D_UNICODE -DNOMINMAX %SOURCES% -static -lgdiplus -lcomdlg32 -lgdi32 -luser32 -lwinmm -o ShiblangOS.exe
if errorlevel 1 exit /b 1

echo Running tests...
"%~dp0ShiblangOS.exe" --self-test
if errorlevel 1 exit /b 1
echo Ready: ShiblangOS.exe
