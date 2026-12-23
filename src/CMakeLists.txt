cmake_minimum_required(VERSION 3.16)
project(ShiblangOS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT WIN32)
    message(FATAL_ERROR "ShiblangOS uses Win32 and GDI+ and builds on Windows only.")
endif()

add_executable(ShiblangOS
    main.cpp
    Process/ProcessValidator.cpp
    Process/WorkloadPresets.cpp
    Scheduling/Schedule.cpp
    Scheduling/Scheduler.cpp
    Scheduling/FCFSScheduler.cpp
    Scheduling/SJFScheduler.cpp
    Scheduling/SRTFScheduler.cpp
    Scheduling/PriorityScheduler.cpp
    Scheduling/SchedulingManager.cpp
    Scheduling/DispatchExplainer.cpp
    Game/MissionCatalog.cpp
    Game/GhostHuntGame.cpp
    Files/ScenarioFile.cpp
    Display/ConsoleInput.cpp
    Display/ResultDisplay.cpp
    GUI/Common/GuiCommon.cpp
    GUI/Lab/LabCanvas.cpp
    GUI/Lab/LabRenderer.cpp
    GUI/Lab/LabWindow.cpp
    GUI/Game/GameCanvas.cpp
    GUI/Game/SpriteArt.cpp
    GUI/Game/WorldRenderer.cpp
    GUI/Game/GameScreenRenderer.cpp
    GUI/Game/SoundSystem.cpp
    GUI/Game/GameWindow.cpp
    Tests/SelfTest.cpp
)

target_include_directories(ShiblangOS PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(ShiblangOS PRIVATE UNICODE _UNICODE NOMINMAX)
target_link_libraries(ShiblangOS PRIVATE gdiplus comdlg32 gdi32 user32 winmm)

if(MINGW)
    target_compile_options(ShiblangOS PRIVATE -Wall -Wextra)
    target_link_options(ShiblangOS PRIVATE -static)
endif()
if(MSVC)
    target_compile_options(ShiblangOS PRIVATE /utf-8 /W4)
endif()

enable_testing()
add_test(NAME self_test COMMAND ShiblangOS --self-test)
