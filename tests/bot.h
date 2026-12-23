#pragma once
#include <cmath>
#include "Game/GhostHuntGame.h"

// A simple scripted player. It walks to the scheduled ghost through the doors, holds the beam on it,
// dashes along the corridor and uses the pulse when curses get close.
inline PlayerInput botInput(const GhostHuntGame& game) {
    PlayerInput input;
    const int target = game.target();
    if (target < 0) return input;
    const Vec2 p = game.player(), ghost = game.ghostPosition(target);
    const int room = target % 6;
    auto doorX = [&](int r) { return 70 + (r % 3) * 410.0 + (game.level() == 1 ? ((r % 2) ? 125 : 195) : 160); };

    Vec2 goal = p;
    const bool corridor = p.y > 372 && p.y < 456;
    const int here = corridor ? -1 : (p.y < 400 ? 0 : 3) + (p.x < 480 ? 0 : (p.x < 890 ? 1 : 2));
    if (here == room) {
        goal = {ghost.x, GhostHuntGame::roomCenter(room).y + (room < 3 ? 66 : -66)};
    } else if (here >= 0) {                                        // leave this room
        goal = std::abs(p.x - doorX(here)) > 30 ? Vec2{doorX(here), p.y} : Vec2{doorX(here), 414};
    } else {                                                       // walk along the corridor, then enter
        goal = std::abs(p.x - doorX(room)) > 30 ? Vec2{doorX(room), 414} : Vec2{doorX(room), room < 3 ? 320.0 : 505.0};
    }
    input.left = goal.x < p.x - 4;
    input.right = goal.x > p.x + 4;
    input.up = goal.y < p.y - 4;
    input.down = goal.y > p.y + 4;
    input.dash = corridor && std::abs(goal.x - p.x) > 150;
    for (const auto& b : game.bullets())
        if ((b.position - p).length() < 90 && game.battery() > 55) input.pulse = true;
    input.channel = input.autoAim = (ghost - p).length() < 215 && game.lineOfSight(p, ghost);
    return input;
}
