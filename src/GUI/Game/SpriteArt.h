#pragma once
#include "GUI/Game/GameCanvas.h"

namespace gameui {

// Procedurally drawn characters and furniture.
class SpriteArt {
public:
    static void ghost(GameCanvas& canvas, Vec2 position, float pixel, Gdiplus::Color color, bool target = false);
    static void hunter(GameCanvas& canvas, Vec2 position, float pixel, bool flash, bool walking, double time);
    static void furniture(GameCanvas& canvas, const Furniture& object);
};

}  // namespace gameui
