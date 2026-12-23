#pragma once
#include "GUI/Game/GameCanvas.h"
#include "GUI/Game/GameUiState.h"

namespace gameui {

// Draws the hotel map: floor, rooms, furniture, hazards, ghosts, hunter and effects.
class WorldRenderer {
public:
    WorldRenderer(const GameUiState& state, GameCanvas& canvas);
    // `live` adds the moving objects; the briefing screen shows only the empty floor.
    void draw(bool live);

private:
    const GameUiState& state_;
    GameCanvas& canvas_;

    void drawRoom(int room);
    void drawLiveObjects();
};

}  // namespace gameui
