#pragma once
#include <string>
#include "GUI/Game/GameCanvas.h"
#include "GUI/Game/GameUiState.h"

namespace gameui {

// Draws every game page. Button ids: 1-7 menu, 20-27 navigation, 30+ floors, 40+ algorithms,
// 60-61 briefing options, 70-75 demonstration, 90+ comparison rows.
class GameScreenRenderer {
public:
    GameScreenRenderer(const GameUiState& state, GameCanvas& canvas);
    void draw();

private:
    const GameUiState& state_;
    GameCanvas& canvas_;

    const GhostHuntGame& game() const { return state_.game; }
    std::wstring timeLeft() const;

    void drawShift();          // Playing, Paused and End share the shift view
    void drawHUD();
    void drawDispatch();
    void drawLiveTimeline();
    void drawFacade();
    void drawTitle();
    void drawBriefing();
    void drawPause();
    void drawEnd();
    void drawComparison();
    void drawMetrics();
};

}  // namespace gameui
