#include "GUI/Game/WorldRenderer.h"
#include <cmath>
#include "GUI/Game/SpriteArt.h"

using namespace Gdiplus;

namespace gameui {

WorldRenderer::WorldRenderer(const GameUiState& state, GameCanvas& canvas) : state_(state), canvas_(canvas) {}

void WorldRenderer::draw(bool live) {
    const auto& game = state_.game;
    Graphics& g = canvas_.graphics();
    canvas_.rect(38, 125, 1204, 578, Color(255, 20, 30, 26));
    for (int row = 0; row < 15; ++row)
        for (int col = 0; col < 31; ++col) {
            float x = 42 + col * 39.0f, y = 132 + row * 38.0f;
            canvas_.rect(x, y, 37, 36, (row + col) % 2 ? Color(255, 51, 61, 49) : Color(255, 47, 57, 46));
            canvas_.line({x + 2, y + 2}, {x + 35, y + 2}, Color(255, 64, 71, 55));
        }
    // Corridor carpet.
    canvas_.rect(45, 379, 1189, 70, Color(255, 92, 52, 39));
    canvas_.rect(45, 385, 1189, 2, Color(255, 163, 123, 69));
    canvas_.rect(45, 441, 1189, 2, Color(255, 163, 123, 69));
    const Color pattern(255, 132, 85, 49);
    for (int x = 58; x < 1220; x += 38) {
        canvas_.line({double(x), 416}, {double(x + 9), 404}, pattern);
        canvas_.line({double(x + 9), 404}, {double(x + 18), 416}, pattern);
        canvas_.line({double(x + 18), 416}, {double(x + 9), 428}, pattern);
        canvas_.line({double(x + 9), 428}, {double(x), 416}, pattern);
    }
    for (int room = 0; room < 6; ++room) drawRoom(room);
    for (const auto& f : game.furniture()) SpriteArt::furniture(canvas_, f);
    for (const auto& b : game.architecture()) {
        float x = float(b.x), y = float(b.y), w = float(b.w), h = float(b.h);
        canvas_.rect(x + 5, y + 9, w, h + 2, Color(135, 0, 0, 0));
        canvas_.rect(x, y, w, h, Color(255, 54, 67, 51));
        canvas_.rect(x, y, w, 3, Color(255, 146, 127, 83));
        if (w > 20)
            for (int i = 14; i < w - 8; i += 20) canvas_.line({x + i, y + 4}, {x + i, y + h - 2}, Color(255, 76, 85, 61));
        else
            canvas_.rect(x + 2, y + 4, 2, h - 6, Color(255, 87, 99, 72));
    }
    for (int i = 0; i < int(game.hazards().size()); ++i) {
        auto h = game.hazards()[i];
        float x = float(h.position.x), y = float(h.position.y);
        int phase = game.hazardPhase(i);
        canvas_.rect(x - 21, y - 17, 42, 34, Color(255, 33, 39, 35));
        canvas_.outline(RectF(x - 22, y - 18, 44, 36), Color(255, 133, 118, 76), 2);
        for (int j = -2; j <= 2; ++j) canvas_.line({x - 16, y + j * 5}, {x + 16, y + j * 5}, Color(255, 98, 104, 81), 2);
        if (phase) {
            Pen warning(alpha(phase == 1 ? gold : pink, 180), 2);
            g.DrawEllipse(&warning, x - 31, y - 31, 62.0f, 62.0f);
        }
        if (phase == 2)
            for (int puff = 0; puff < 6; ++puff) {
                float yy = y - float(std::fmod(state_.sceneryTime * 40 + puff * 11, 65));
                float xx = x + float(std::sin(state_.sceneryTime * 3 + puff) * 17);
                SolidBrush steam(Color(80, 204, 204, 171));
                g.FillEllipse(&steam, xx - 12, yy - 12, 24.0f, 24.0f);
            }
    }
    canvas_.rect(571, 113, 138, 29, Color(255, 34, 44, 32));
    canvas_.outline(RectF(571, 113, 138, 29), gold);
    canvas_.label(L"NIGHT RECEPTION", 573, 113, 134, 29, 13, gold, true, StringAlignmentCenter);
    canvas_.rect(589, 688, 103, 25, Color(255, 29, 64, 45));
    canvas_.label(L"EXIT", 591, 688, 99, 25, 13, cyan, true, StringAlignmentCenter);
    for (int c = 0; c < 3; ++c) canvas_.glow({230 + c * 410.0, 405}, 77, gold, 20);
    if (live) drawLiveObjects();
}

void WorldRenderer::drawRoom(int room) {
    const auto& game = state_.game;
    Graphics& g = canvas_.graphics();
    float x = 70 + (room % 3) * 410.0f, y = room < 3 ? 155.0f : 465.0f;
    Color floor = game.level() == 2 ? Color(255, 58, 62, 55) : (game.level() == 3 ? Color(255, 88, 91, 77) : Color(255, 69, 58, 43));
    canvas_.rect(x + 8, y + 8, 304, 190, floor);
    if (game.level() == 3) {   // marble checkerboard
        for (int r = 0; r < 6; ++r)
            for (int c = 0; c < 10; ++c)
                canvas_.rect(x + 10 + c * 30, y + 10 + r * 30, 29, 29, (r + c) % 2 ? Color(255, 108, 113, 91) : Color(255, 58, 73, 62));
        canvas_.outline(RectF(x + 15, y + 15, 290, 175), gold, 1);
    } else {                   // wooden boards
        for (int i = 0; i < 15; ++i) {
            float xx = x + 11 + i * 20;
            canvas_.rect(xx, y + 11, 1, 181, Color(255, 43, 39, 30));
            for (int j = 0; j < 3; ++j) {
                float yy = y + 17 + j * 58 + (i % 3) * 5;
                canvas_.rect(xx + 2, yy, 17, 1, Color(255, 100, 80, 50));
                canvas_.rect(xx + 5, yy + 18, 1, 13, Color(255, 79, 66, 44));
            }
        }
    }
    if (game.level() != 2 && game.level() != 3) {   // rug
        canvas_.rect(x + 107, y + 51, 142, 108, Color(255, 33, 45, 37));
        canvas_.outline(RectF(x + 110, y + 54, 136, 102), Color(255, 143, 109, 61), 2);
        canvas_.outline(RectF(x + 116, y + 60, 124, 90), Color(255, 83, 104, 74));
        for (int j = 0; j < 4; ++j)
            for (int i = 0; i < 6; ++i) {
                float px = x + 126 + i * 19, py = y + 70 + j * 21;
                canvas_.line({px, py + 4}, {px + 4, py}, Color(255, 112, 106, 70));
                canvas_.line({px + 4, py}, {px + 8, py + 4}, Color(255, 112, 106, 70));
            }
        for (int i = 0; i < 15; ++i) {
            canvas_.line({x + 104, y + 54 + i * 7}, {x + 100, y + 54 + i * 7}, quiet);
            canvas_.line({x + 252, y + 54 + i * 7}, {x + 256, y + 54 + i * 7}, quiet);
        }
    }
    if (game.level() == 2) {   // steam pipe
        canvas_.line({x + 15, y + 160}, {x + 290, y + 160}, Color(255, 45, 49, 44), 10);
        canvas_.line({x + 15, y + 156}, {x + 290, y + 156}, Color(255, 115, 94, 57), 5);
        for (int i = 0; i < 4; ++i) canvas_.rect(x + 31 + i * 68, y + 151, 5, 14, Color(255, 162, 130, 74));
    }
    // Wall panels, engraved room plates, individual pictures and moonlit windows.
    canvas_.rect(x + 122, y + 12, 112, 22, Color(255, 36, 43, 34));
    canvas_.outline(RectF(x + 122, y + 12, 112, 22), Color(255, 150, 120, 69));
    canvas_.label(std::to_wstring(101 + room), x + 123, y + 12, 110, 22, 14, gold, true, StringAlignmentCenter);
    canvas_.rect(x + 292, y + 88, 10, 44, Color(255, 41, 56, 56));
    canvas_.rect(x + 295, y + 90, 4, 40, Color(255, 108, 139, 133));
    for (int r = 0; r < 4; ++r) canvas_.rect(x + 292, y + 89 + r * 11, 10, 2, background);
    PointF moonlight[] = {{x + 291, y + 90}, {x + 292, y + 128}, {x + 224, y + 148}, {x + 211, y + 112}};
    SolidBrush moon(Color(18, 151, 190, 177));
    g.FillPolygon(&moon, moonlight, 4);
    float picx = x + 87, picy = room % 2 ? y + 22 : y + 142;
    canvas_.rect(picx, picy, 22, 28, Color(255, 132, 102, 54));
    canvas_.rect(picx + 3, picy + 3, 16, 22, Color(255, 44, 52, 40));
    canvas_.line({picx + 5, picy + 21}, {picx + 11, picy + 9}, Color(255, 124, 139, 99), 3);
    canvas_.line({picx + 11, picy + 9}, {picx + 17, picy + 18}, Color(255, 124, 139, 99), 3);
    canvas_.rect(x + 273, y + 13, 8, 4, Color(255, 87, 73, 40));
    canvas_.rect(x + 276, y + 5, 3, 9, gold);
    canvas_.glow({x + 277, y + 6}, 53, gold, 52);
    for (int i = 0; i < 2; ++i) {
        float xx = x + 212 + i * 25, yy = y + 149 + ((room * 13 + i * 7) % 17);
        canvas_.rect(xx, yy, 13, 8, Color(255, 163, 155, 118));
        canvas_.line({xx + 2, yy + 3}, {xx + 10, yy + 3}, quiet);
    }
    if (!game.processes().empty()) {   // fear meter of the scariest ghost in this room
        double fear = 0;
        for (int i = room; i < int(game.processes().size()); i += 6) fear = std::max(fear, game.fear(i));
        canvas_.meter(RectF(x + 127, y + 178, 99, 3), fear / 100, pink);
    }
}

void WorldRenderer::drawLiveObjects() {
    const auto& game = state_.game;
    const auto& tasks = game.processes();
    Graphics& g = canvas_.graphics();
    // Ghosts that have not arrived yet are dotted outlines with their arrival time.
    for (int i = 0; i < int(tasks.size()); ++i)
        if (!game.arrived(i)) {
            Vec2 p = GhostHuntGame::roomCenter(i % 6) + Vec2{i >= 6 ? 65.0 : 0.0, i >= 6 ? 18.0 : -8.0};
            Pen pending(Color(100, 158, 170, 143), 1);
            pending.SetDashStyle(DashStyleDot);
            g.DrawEllipse(&pending, float(p.x) - 21, float(p.y) - 23, 42.0f, 45.0f);
            canvas_.label(L"G" + std::to_wstring(tasks[i].id) + L" / AT " + std::to_wstring(tasks[i].arrival), float(p.x) - 70,
                          float(p.y) + 29, 140, 22, 12, quiet, false, StringAlignmentCenter);
        }
    for (const auto& pickup : game.pickups()) {
        auto p = pickup.position;
        canvas_.glow(p, 35, pickup.kind ? pink : cyan, 65);
        canvas_.rect(float(p.x) - 8, float(p.y) - 9, 16, 19, pickup.kind ? pink : cyan);
        canvas_.label(pickup.kind ? L"+" : L"E", float(p.x) - 10, float(p.y) - 12, 20, 22, 14, background, true, StringAlignmentCenter);
    }
    int target = game.target();
    if (game.beamStrength() > .03) {
        Vec2 player = game.player(), facing = game.facing();
        Vec2 tip = player + facing * 225, side{-facing.y, facing.x};
        PointF cone[3] = {{float(player.x), float(player.y)},
                          {float(tip.x + side.x * 65), float(tip.y + side.y * 65)},
                          {float(tip.x - side.x * 65), float(tip.y - side.y * 65)}};
        SolidBrush b(alpha(gold, int(game.beamStrength() * 28)));
        g.FillPolygon(&b, cone, 3);
        if (game.onTarget() && target >= 0) {
            Vec2 end = game.ghostPosition(target);
            canvas_.line(player, end, alpha(cyan, 70), 15);
            canvas_.line(player, end, alpha(cyan, 190), 4);
            canvas_.line(player, end, foreground, 1);
            canvas_.glow(end, 72, cyan, 95);
        }
    }
    for (int i = 0; i < int(tasks.size()); ++i)
        if (game.arrived(i) && !game.cleared(i)) {
            bool landlord = game.level() == 4 && i == 5;
            Vec2 p = game.ghostPosition(i);
            SpriteArt::ghost(canvas_, p, landlord ? 4.3f : 3.0f, ghostColors[i % 6], i == target);
            canvas_.label(landlord ? L"THE LANDLORD" : L"G" + std::to_wstring(tasks[i].id), float(p.x) - 65, float(p.y) + 28, 130, 21,
                          12, i == target ? gold : quiet, true, StringAlignmentCenter);
            if (i == target) {   // gold marker and remaining-work meter
                double bob = std::sin(state_.sceneryTime * 5) * 3;
                PointF diamond[] = {{float(p.x), float(p.y - 55 + bob)}, {float(p.x + 7), float(p.y - 46 + bob)},
                                    {float(p.x), float(p.y - 37 + bob)}, {float(p.x - 7), float(p.y - 46 + bob)}};
                SolidBrush b(gold);
                g.FillPolygon(&b, diamond, 4);
                double left = tasks[i].burst - game.schedule().executedAt(i, game.clock());
                canvas_.meter(RectF(float(p.x) - 34, float(p.y) + 52, 68, 5), left / tasks[i].burst, gold);
            }
        }
    for (const auto& bullet : game.bullets()) {
        canvas_.glow(bullet.position, 24, pink, 100);
        canvas_.rect(float(bullet.position.x) - 4, float(bullet.position.y) - 4, 8, 8, pink);
    }
    for (const auto& p : game.particles()) {
        Color color = p.kind == 2 ? pink : (p.kind == 1 ? gold : cyan);
        float size = float(1 + 3 * p.life / p.maxLife);
        canvas_.rect(float(p.position.x), float(p.position.y), size, size, alpha(color, int(255 * p.life / p.maxLife)));
    }
    Vec2 player = game.player();
    if (game.invulnerable() <= 0 || int(game.elapsed() * 15) % 2)
        SpriteArt::hunter(canvas_, player, 2.7f, game.dashTime() > 0, state_.walking(), state_.sceneryTime);
    canvas_.glow(player, 105, gold, 24);
    if (game.dashTime() > 0) canvas_.glow(player, 65, cyan, 65);
    if (game.pulseFlash() > 0) {
        Pen pulse(alpha(gold, int(game.pulseFlash() * 400)), 3);
        float r = float((.5 - game.pulseFlash()) * 410);
        g.DrawEllipse(&pulse, float(player.x) - r, float(player.y) - r, r * 2, r * 2);
    }
    if (!state_.keys['E']) {   // mouse crosshair
        Pen p(alpha(gold, 180), 1.5f);
        float x = float((state_.pointer.x - MAP_X) / MAP_SCALE), y = float((state_.pointer.y - MAP_Y) / MAP_SCALE);
        g.DrawEllipse(&p, x - 8, y - 8, 16.0f, 16.0f);
        g.DrawLine(&p, x - 12, y, x - 5, y);
        g.DrawLine(&p, x + 5, y, x + 12, y);
    }
}

}  // namespace gameui
