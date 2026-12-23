#pragma once
#include <array>
#include <string>
#include <vector>
#include "Game/GameTypes.h"
#include "Game/GhostHuntGame.h"
#include "Game/MissionCatalog.h"
#include "GUI/Game/GameTheme.h"
#include "Scheduling/Algorithm.h"

namespace gameui {

// Everything the game screens need to know (owned by GameWindow, read by the renderers).
struct GameUiState {
    Page page = Page::Title;
    Page comparisonReturn = Page::End;
    Algorithm algorithm = Algorithm::SRTF;
    Algorithm reportAlgorithm = Algorithm::SRTF;
    GhostHuntGame game;
    int nightNumber = 0;
    std::vector<Process> custom;      // loaded CSV scenario (empty = built-in floor)
    bool presenter = false;           // explanation / demonstration mode
    bool lessonPlaying = false;
    bool challenge = false;
    double dispatchFlash = 0;
    std::wstring dispatchNotice;
    std::wstring notice;
    double sceneryTime = 0;
    Vec2 pointer{640, 400};
    std::array<bool, 256> keys{};

    bool walking() const { return keys['W'] || keys['A'] || keys['S'] || keys['D']; }
    std::vector<Process> selectedProcesses() const { return custom.empty() ? MissionCatalog::processes(nightNumber) : custom; }
};

}  // namespace gameui
