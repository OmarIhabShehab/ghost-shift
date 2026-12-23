#include "GUI/Game/GameScreenRenderer.h"
#include <cmath>
#include <iomanip>
#include <sstream>
#include "GUI/Game/SpriteArt.h"
#include "GUI/Game/WorldRenderer.h"
#include "Scheduling/DispatchExplainer.h"
#include "Scheduling/SchedulingManager.h"

using namespace Gdiplus;

namespace gameui {

GameScreenRenderer::GameScreenRenderer(const GameUiState& state, GameCanvas& canvas) : state_(state), canvas_(canvas) {}

void GameScreenRenderer::draw() {
    switch (state_.page) {
        case Page::Title: drawTitle(); break;
        case Page::Briefing: drawBriefing(); break;
        case Page::Comparison: drawComparison(); break;
        case Page::Metrics: drawMetrics(); break;
        default: drawShift(); break;
    }
}

std::wstring GameScreenRenderer::timeLeft() const {
    int n = std::max(0, int(std::ceil(game().deadline() - game().elapsed())));
    std::wostringstream s;
    s << std::setfill(L'0') << std::setw(2) << n / 60 << L":" << std::setw(2) << n % 60;
    return s.str();
}

void GameScreenRenderer::drawShift() {
    Graphics& g = canvas_.graphics();
    GraphicsState saved = g.Save();
    if (game().shake() > 0 && state_.page == Page::Playing)
        g.TranslateTransform(float(std::sin(state_.sceneryTime * 81) * game().shake()),
                             float(std::cos(state_.sceneryTime * 67) * game().shake() * .6));
    g.SetClip(RectF(24, 130, 905, 435));
    g.TranslateTransform(MAP_X, MAP_Y);
    g.ScaleTransform(MAP_SCALE, MAP_SCALE);
    WorldRenderer world(state_, canvas_);
    world.draw(true);
    g.Restore(saved);
    drawHUD();
    if (state_.page == Page::Paused) drawPause();
    else if (state_.page == Page::End) drawEnd();
}

// Right-hand panel: the current decision, the ready queue and the event log.
void GameScreenRenderer::drawDispatch() {
    const auto& tasks = game().processes();
    canvas_.rect(948, 88, 308, 558, panel);
    canvas_.brassFrame(RectF(948, 88, 308, 558));
    canvas_.label(L"DISPATCH DESK", 964, 99, 272, 22, 12, gold, true);
    canvas_.label(widen(SchedulingManager::name(state_.algorithm)), 963, 123, 178, 43, 31, foreground, true);
    canvas_.label(L"CPU " + fixed(game().clock()), 1130, 127, 108, 29, 14, gold, true, StringAlignmentFar);
    auto d = DispatchExplainer::explain(tasks, game().schedule(), game().clock());
    canvas_.label(state_.algorithm == Algorithm::SRTF ? L"PREEMPTIVE" : L"NON-PREEMPTIVE", 965, 167, 270, 19, 11, quiet);
    canvas_.rect(962, 193, 279, 36, Color(255, 48, 63, 44));
    canvas_.label(d.current >= 0 ? L"RUNNING  G" + std::to_wstring(tasks[d.current].id) : L"CPU IDLE", 972, 193, 260, 36, 18, cyan, true);
    canvas_.wrap(widen(d.reason), RectF(965, 238, 274, 54), 14, foreground);
    canvas_.label(L"READY PROCESSES", 965, 296, 260, 21, 12, gold, true);
    const wchar_t* heads[] = {L"ID", L"AT", L"BT", L"LEFT", L"P", L"STATE"};
    float xs[] = {965, 1005, 1040, 1078, 1135, 1172};
    float widths[] = {38, 33, 34, 54, 33, 69};
    for (int c = 0; c < 6; ++c) canvas_.label(heads[c], xs[c], 319, widths[c], 19, 11, quiet, true);
    for (int row = 0; row < int(d.ready.size()); ++row) {
        int i = d.ready[row];
        float y = 340 + row * 17.5f;
        if (i == d.current) canvas_.rect(961, y, 280, 17, Color(255, 53, 66, 45));
        std::wstring values[] = {L"G" + std::to_wstring(tasks[i].id), std::to_wstring(tasks[i].arrival), std::to_wstring(tasks[i].burst),
                                 fixed(tasks[i].burst - game().schedule().executedAt(i, game().clock())),
                                 std::to_wstring(tasks[i].priority), i == d.current ? L"CPU" : L"WAIT"};
        for (int c = 0; c < 6; ++c) canvas_.label(values[c], xs[c], y, widths[c], 17, 12, i == d.current ? cyan : foreground, c == 0);
    }
    if (d.ready.empty()) canvas_.label(L"No arrived process waiting.", 965, 343, 275, 25, 12, quiet);
    int lineY = std::max(390, 340 + int(d.ready.size()) * 18 + 10);
    if (lineY < 548)
        canvas_.label(d.nextArrival >= 0 ? L"NEXT: G" + std::to_wstring(tasks[d.nextArrival].id) + L" at t=" +
                                               std::to_wstring(tasks[d.nextArrival].arrival)
                                         : L"NO MORE ARRIVALS",
                      965, float(lineY), 275, 22, 11, quiet);
    if (lineY < 517) canvas_.label(L"Ties: earlier arrival, then ID.", 965, float(lineY + 24), 275, 21, 11, quiet);
    canvas_.line({963, 558}, {1240, 558}, border);
    canvas_.label(L"DECISION LOG", 965, 565, 275, 18, 11, gold, true);
    for (int i = 0; i < int(d.history.size()); ++i)
        canvas_.label(widen(d.history[i]), 965, 585 + i * 17.0f, 275, 17, 11,
                      d.history[i].find("PREEMPT") != std::string::npos ? gold : quiet);
}

// Gantt chart under the map, with the CPU clock marker.
void GameScreenRenderer::drawLiveTimeline() {
    const auto& s = game().schedule();
    const auto& tasks = game().processes();
    canvas_.label(L"CPU EXECUTION / GANTT", 25, 659, 380, 28, 13, gold, true);
    canvas_.label(L"Movement uses real time. This clock counts CPU work.", 511, 659, 744, 28, 12, quiet, false, StringAlignmentFar);
    float x0 = 25, w = 1229, y = 702, h = 32;
    for (const auto& seg : s.timeline()) {
        float x = x0 + w * seg.start / s.finish(), width = w * (seg.end - seg.start) / s.finish();
        Color c = seg.process < 0 ? quiet : ghostColors[seg.process % 6];
        canvas_.rect(x, y, width - 1, h, alpha(c, seg.start < game().clock() ? 220 : 30));
        canvas_.outline(RectF(x, y, width - 1, h), alpha(c, 95));
        if (width > 35)
            canvas_.label(seg.process < 0 ? L"IDLE" : L"G" + std::to_wstring(tasks[seg.process].id), x, y, width, h, 12,
                          seg.start < game().clock() ? background : c, true, StringAlignmentCenter);
    }
    int last = -100;
    for (const auto& seg : s.timeline()) {
        int x = int(x0 + w * seg.start / s.finish());
        if (x - last > 29) {
            canvas_.label(std::to_wstring(seg.start), float(x - 3), 740, 38, 19, 11, quiet);
            last = x;
        }
    }
    canvas_.label(std::to_wstring(s.finish()), 1212, 740, 44, 19, 11, quiet, false, StringAlignmentFar);
    float tick = x0 + w * float(game().clock() / s.finish());
    canvas_.line({tick, y - 7}, {tick, y + h + 4}, gold, 2);
    canvas_.label(L"Ghost = process     Hunter = CPU     AT = arrival     BT = burst     LEFT = remaining     P = priority (1 highest)",
                  25, 774, 1229, 18, 11, quiet);
}

void GameScreenRenderer::drawHUD() {
    const bool presenter = state_.presenter;
    const auto& tasks = game().processes();
    canvas_.rect(0, 0, WIDTH, 80, background);
    canvas_.line({24, 78}, {1256, 78}, border);
    canvas_.label(L"ShiblangOS", 25, 12, 190, 35, 25, foreground, true);
    canvas_.label(L"THE SHIBLANG / NIGHT SERVICE", 27, 46, 220, 19, 10, gold, true);
    canvas_.label(L"HEALTH " + fixed(game().health(), 0), 258, 14, 142, 21, 12, quiet, true);
    canvas_.meter(RectF(258, 45, 142, 7), game().health() / 100, pink);
    canvas_.label(L"BATTERY " + fixed(game().battery(), 0), 430, 14, 142, 21, 12, quiet, true);
    canvas_.meter(RectF(430, 45, 142, 7), game().battery() / 100, cyan);
    canvas_.label(presenter ? L"DEMONSTRATION" : L"SHIFT REMAINING", 606, 12, 168, 21, 11, quiet, true);
    canvas_.label(presenter ? L"TIME FROZEN" : timeLeft(), 604, 35, 175, 33, 22, presenter ? cyan : foreground, true);
    canvas_.label(L"CLEARED", 807, 13, 140, 20, 11, quiet, true);
    canvas_.label(std::to_wstring(game().captured()) + L" / " + std::to_wstring(tasks.size()), 805, 36, 140, 30, 24, gold, true);
    canvas_.button(RectF(979, 20, 162, 38), presenter ? L"Return to game" : L"Explain [TAB]", 70);
    canvas_.button(RectF(1153, 20, 103, 38), presenter ? L"Compare" : L"Pause", presenter ? 75 : 20);
    canvas_.label(presenter ? L"DISPATCH DEMONSTRATION" : widen(MissionCatalog::name(state_.nightNumber)), 25, 87, 550, 35, 23, foreground, true);
    if (presenter) {
        canvas_.button(RectF(575, 90, 101, 29), L"Step +1", 71);
        canvas_.button(RectF(687, 90, 101, 29), state_.lessonPlaying ? L"Stop" : L"Auto play", 72);
        canvas_.button(RectF(800, 90, 128, 29), L"Reset", 73);
    } else {
        canvas_.label(state_.challenge ? L"CHALLENGE SHIFT" : L"STANDARD SHIFT", 600, 91, 328, 27, 12, quiet, false, StringAlignmentFar);
    }
    canvas_.brassFrame(RectF(24, 130, 905, 435));
    int t = game().target();
    canvas_.label(t >= 0 ? L"ASSIGNMENT / ROOM " + std::to_wstring(101 + t % 6) + L" / G" + std::to_wstring(tasks[t].id)
                         : L"WAITING FOR THE NEXT ARRIVAL",
                  25, 582, 902, 28, 17, gold, true);
    if (!presenter)
        canvas_.label(game().pulseCooldown() <= 0 ? L"Q / PULSE READY" : L"Q / " + fixed(game().pulseCooldown()) + L"s", 697, 584,
                      231, 25, 12, game().pulseCooldown() <= 0 ? cyan : quiet, true, StringAlignmentFar);
    canvas_.label(presenter ? widen(DispatchExplainer::explain(tasks, game().schedule(), game().clock()).policy) : widen(game().hint()),
                  25, 612, 903, 24, 12, quiet);
    if (presenter) {
        for (int i = 0; i < 4; ++i)
            canvas_.button(RectF(25 + i * 119.0f, 640, 108, 24), widen(SchedulingManager::name(static_cast<Algorithm>(i))), 40 + i,
                           false, state_.algorithm == static_cast<Algorithm>(i));
        canvas_.label(L"1-4 policy / SPACE step / TAB return", 520, 642, 408, 19, 11, quiet, false, StringAlignmentFar);
    } else {
        canvas_.label(L"WASD move  /  E capture  /  SPACE dash  /  Q pulse  /  TAB explain", 25, 642, 902, 19, 12, quiet);
    }
    if (state_.dispatchFlash > 0 && !presenter) {   // preemption banner
        canvas_.rect(200, 529, 600, 31, Color(240, 34, 43, 29));
        canvas_.outline(RectF(200, 529, 600, 31), gold);
        canvas_.label(state_.dispatchNotice, 208, 529, 584, 31, 15, gold, true, StringAlignmentCenter);
    }
    drawDispatch();
    drawLiveTimeline();
}

// A small Art Deco hotel elevation for the title screen.
void GameScreenRenderer::drawFacade() {
    Graphics& g = canvas_.graphics();
    const double time = state_.sceneryTime;
    canvas_.glow({1000, 270}, 250, Color(255, 151, 175, 150), 29);
    SolidBrush moon(Color(255, 192, 194, 154));
    g.FillEllipse(&moon, 1055.0f, 125.0f, 87.0f, 87.0f);
    canvas_.rect(740, 257, 411, 391, Color(255, 57, 67, 51));
    canvas_.rect(727, 247, 437, 15, Color(255, 131, 117, 74));
    canvas_.rect(753, 231, 385, 14, Color(255, 87, 88, 61));
    canvas_.rect(779, 214, 333, 14, Color(255, 113, 104, 65));
    canvas_.rect(808, 197, 274, 14, Color(255, 66, 78, 57));
    for (int floor = 0; floor < 3; ++floor) {
        float y = 285 + floor * 104.0f;
        for (int col = 0; col < 6; ++col) {
            float x = 766 + col * 61.0f;
            canvas_.rect(x - 3, y - 5, 39, 65, Color(255, 32, 47, 38));
            canvas_.rect(x, y, 32, 55, (floor + col) % 4 == 0 ? Color(255, 196, 160, 91) : Color(255, 73, 97, 77));
            canvas_.rect(x + 14, y, 4, 55, Color(255, 35, 50, 40));
            canvas_.rect(x, y + 27, 32, 4, Color(255, 35, 50, 40));
            canvas_.rect(x - 5, y + 58, 43, 6, Color(255, 143, 128, 80));
            if ((col + floor) % 4 == 0) canvas_.glow({x + 15, y + 27}, 50, gold, 25);
        }
        canvas_.rect(742, y + 78, 406, 8, Color(255, 110, 106, 67));
    }
    for (int col = 0; col < 4; ++col) {
        float x = 744 + col * 132.0f;
        canvas_.rect(x, 263, 10, 386, Color(255, 132, 120, 79));
        canvas_.rect(x + 3, 263, 2, 386, gold);
    }
    canvas_.rect(879, 543, 137, 107, Color(255, 28, 43, 34));
    canvas_.rect(887, 548, 121, 97, Color(255, 116, 95, 54));
    canvas_.rect(895, 557, 105, 88, Color(255, 36, 58, 45));
    canvas_.rect(943, 557, 7, 88, Color(255, 175, 143, 78));
    canvas_.rect(936, 603, 4, 10, gold);
    canvas_.rect(952, 603, 4, 10, gold);
    canvas_.rect(856, 524, 184, 25, Color(255, 166, 140, 81));
    canvas_.label(L"THE SHIBLANG", 857, 524, 182, 25, 14, background, true, StringAlignmentCenter);
    canvas_.rect(718, 648, 455, 12, Color(255, 129, 120, 81));
    canvas_.rect(700, 661, 492, 11, Color(255, 74, 83, 62));
    for (int i = 0; i < 26; ++i) {
        float x = float(710 + i * 19);
        canvas_.rect(x, 687, 1, 28, Color(255, 61, 79, 64));
    }
    SpriteArt::hunter(canvas_, {940, 684}, 4.4f, false, state_.walking(), time);
    SpriteArt::ghost(canvas_, {1091, 350 + std::sin(time) * 5}, 2.7f, ghostColors[2]);
    for (int i = 0; i < 36; ++i) {   // rain
        float x = float(691 + (i * 47) % 510), y = float(110 + std::fmod(i * 91 + time * 70, 600));
        canvas_.line({x, y}, {x - 3, y + 14}, Color(35, 185, 202, 181));
    }
}

void GameScreenRenderer::drawTitle() {
    for (int y = 0; y < 800; y += 8) canvas_.line({0.0, double(y)}, {1280.0, double(y)}, Color(255, 17, 29 + y % 3, 26));
    canvas_.brassFrame(RectF(24, 24, 1232, 752));
    drawFacade();
    canvas_.label(L"THE SHIBLANG HOTEL", 66, 71, 620, 31, 17, gold, true);
    canvas_.label(L"ShiblangOS", 61, 118, 650, 80, 63, foreground, true);
    canvas_.line({68, 216}, {560, 216}, gold);
    canvas_.line({68, 223}, {530, 223}, alpha(gold, 80));
    canvas_.label(L"NIGHT", 63, 245, 600, 100, 81, foreground, true);
    canvas_.label(L"SERVICE", 63, 333, 600, 100, 81, foreground, true);
    canvas_.label(L"Five floors. One dispatcher. No quiet nights.", 70, 464, 580, 36, 19, quiet);
    canvas_.wrap(L"Clock in as the night keeper. Clear the rooms, survive the guests, and learn exactly why the CPU sends you there next.",
                 RectF(70, 516, 535, 73), 18, quiet);
    canvas_.button(RectF(70, 620, 345, 61), L"CLOCK IN    /    ENTER", 1, true);
    canvas_.button(RectF(70, 699, 217, 40), L"Scheduling laboratory", 4);
    canvas_.button(RectF(303, 699, 112, 40), L"Leave", 5);
    canvas_.label(L"NIGHT SERVICE   /   EST. 1931", 746, 724, 436, 27, 13, gold, true, StringAlignmentCenter);
    if (!state_.notice.empty()) canvas_.label(state_.notice, 69, 583, 570, 27, 13, pink);
}

// Floor and algorithm selection.
void GameScreenRenderer::drawBriefing() {
    Graphics& g = canvas_.graphics();
    const bool custom = !state_.custom.empty();
    canvas_.label(L"The night register", 38, 24, 900, 63, 43, foreground, true);
    canvas_.label(L"Select a floor, then select the CPU policy that assigns your targets.", 42, 88, 1170, 29, 16, quiet);
    canvas_.brassFrame(RectF(40, 137, 495, 389));
    for (int i = 0; i < MissionCatalog::count; ++i) {
        float y = 149 + i * 73.0f;
        bool active = state_.nightNumber == i && !custom;
        if (active) canvas_.rect(48, y, 479, 67, Color(255, 47, 63, 44));
        canvas_.label(L"0" + std::to_wstring(i + 1), 61, y + 3, 54, 52, 31, active ? gold : quiet, true);
        canvas_.label(widen(MissionCatalog::name(i)), 128, y + 4, 373, 29, 20, active ? gold : foreground, true);
        canvas_.label(widen(MissionCatalog::lesson(i)), 129, y + 35, 372, 24, 12, quiet);
        canvas_.line({61, y + 67}, {513, y + 67}, border);
        canvas_.addButton(RectF(48, y, 479, 67), 30 + i);
    }
    GraphicsState saved = g.Save();   // miniature map of the selected floor
    g.SetClip(RectF(571, 137, 660, 330));
    g.TranslateTransform(551, 72);
    g.ScaleTransform(.53f, .53f);
    WorldRenderer world(state_, canvas_);
    world.draw(false);
    g.Restore(saved);
    canvas_.brassFrame(RectF(570, 137, 661, 330));
    canvas_.label(!custom ? widen(MissionCatalog::name(state_.nightNumber)) : L"CUSTOM SHIFT", 580, 483, 640, 34, 26, gold, true);
    canvas_.wrap(MissionCatalog::briefing(state_.nightNumber), RectF(582, 530, 635, 56), 16, quiet);
    canvas_.button(RectF(40, 550, 224, 41), L"Load custom CSV", 6);
    canvas_.button(RectF(280, 550, 255, 41), L"Open input editor / lab", 4);
    canvas_.label(L"WASD move / E auto-aim / SPACE dash", 42, 613, 820, 24, 13, quiet);
    canvas_.label(L"Q clears nearby curses (25 energy) / TAB explains decisions", 42, 638, 820, 24, 12, quiet);
    canvas_.button(RectF(953, 599, 278, 34), state_.challenge ? L"CHALLENGE / ON" : L"STANDARD DIFFICULTY", 60);
    canvas_.button(RectF(953, 647, 278, 38), L"Explain this floor first", 61);
    for (int i = 0; i < 4; ++i)
        canvas_.button(RectF(40 + i * 219.0f, 696, 205, 49), widen(SchedulingManager::name(static_cast<Algorithm>(i))), 40 + i,
                       false, state_.algorithm == static_cast<Algorithm>(i));
    canvas_.button(RectF(953, 701, 278, 55), L"BEGIN SHIFT    >", 3, true);
    canvas_.button(RectF(40, 760, 126, 28), L"< Reception", 2);
    canvas_.label(!custom ? widen(SchedulingManager::rule(state_.algorithm))
                          : L"CUSTOM CSV / " + std::to_wstring(state_.custom.size()) + L" ghosts",
                  185, 756, 1047, 31, 12, quiet);
    if (!state_.notice.empty()) canvas_.label(state_.notice, 42, 583, 700, 24, 12, pink);
}

void GameScreenRenderer::drawPause() {
    canvas_.rect(0, 0, WIDTH, HEIGHT, Color(225, 11, 21, 18));
    canvas_.rect(377, 177, 526, 432, panel);
    canvas_.brassFrame(RectF(377, 177, 526, 432));
    canvas_.label(L"OFF DUTY", 408, 218, 464, 65, 41, gold, true, StringAlignmentCenter);
    canvas_.label(L"Both clocks are paused.", 408, 294, 464, 31, 18, quiet, false, StringAlignmentCenter);
    canvas_.button(RectF(444, 362, 392, 51), L"Resume shift", 22, true);
    canvas_.button(RectF(444, 434, 392, 42), L"Restart this floor", 23);
    canvas_.button(RectF(444, 493, 392, 42), L"Return to reception", 2);
    canvas_.label(L"ESC resume / M sound / F11 fullscreen", 408, 563, 464, 27, 13, quiet, false, StringAlignmentCenter);
}

// Shift report shown when the round is won or lost.
void GameScreenRenderer::drawEnd() {
    bool won = game().state() == GameState::Won;
    canvas_.rect(0, 0, WIDTH, HEIGHT, Color(225, 11, 21, 18));
    const Color ink(255, 38, 49, 35), paper(255, 219, 207, 171), faint(255, 107, 114, 89);
    canvas_.rect(174, 82, 932, 573, paper);
    canvas_.outline(RectF(183, 91, 914, 555), Color(255, 129, 111, 69));
    canvas_.label(L"THE SHIBLANG HOTEL / NIGHT REGISTER", 207, 109, 866, 29, 14, faint, true);
    canvas_.line({207, 151}, {1070, 151}, faint);
    canvas_.label(won ? L"FLOOR SECURED." : L"SHIFT INCOMPLETE.", 207, 171, 866, 70, 44, ink, true);
    canvas_.label(widen(MissionCatalog::name(state_.nightNumber)) + L" / " + widen(SchedulingManager::name(state_.algorithm)) +
                      L" / " + (state_.challenge ? L"CHALLENGE" : L"STANDARD"),
                  211, 250, 850, 27, 15, faint);
    canvas_.label(L"KEEPER'S SCORE", 211, 305, 440, 24, 13, faint, true);
    canvas_.label(std::to_wstring(game().score()), 206, 336, 440, 80, 65, ink, true);
    std::wstring grade = !won ? L"TRY AGAIN"
                       : (game().hitsTaken() == 0 ? L"FLAWLESS" : (game().health() >= 70 ? L"DISTINCTION" : L"SURVIVED"));
    canvas_.outline(RectF(760, 324, 277, 67), faint, 2);
    canvas_.label(grade, 766, 324, 265, 67, 22, ink, true, StringAlignmentCenter);
    const wchar_t* headings[] = {L"CAPTURED", L"HEALTH", L"REPUTATION", L"CPU AVG WAIT"};
    std::wstring values[] = {std::to_wstring(game().captured()) + L" / " + std::to_wstring(game().processes().size()),
                             fixed(game().health(), 0) + L"%", fixed(game().reputation(), 0) + L"%",
                             fixed(game().schedule().averageWaiting(), 2)};
    canvas_.line({209, 443}, {1069, 443}, faint);
    for (int i = 0; i < 4; ++i) {
        canvas_.label(headings[i], 211 + i * 219.0f, 459, 206, 25, 12, faint, true);
        canvas_.label(values[i], 211 + i * 219.0f, 491, 206, 45, 29, ink, true);
    }
    canvas_.wrap(won ? L"All processes completed. Your movement affected survival; the CPU results follow the selected scheduling policy."
                     : (game().health() <= 0
                            ? L"The curses caught up. Dash through attacks, use Q to clear nearby curses, and release the beam to recharge."
                            : L"Your shift ran out. Follow the assigned target and use clear doorways to keep your beam connected."),
                 RectF(211, 564, 848, 58), 16, faint);
    canvas_.button(RectF(175, 688, 279, 53), L"Retry floor", 23);
    canvas_.button(RectF(476, 688, 279, 53), L"Compare CPU policies", 24);
    canvas_.button(RectF(777, 688, 329, 53),
                   won && state_.nightNumber < 4 && state_.custom.empty() ? L"Next floor    >" : L"Choose a floor", 25, true);
    canvas_.button(RectF(510, 759, 260, 28), L"Return to reception", 2);
}

// All four algorithms on the current input; each row opens its process ledger.
void GameScreenRenderer::drawComparison() {
    const auto& tasks = game().processes();
    canvas_.label(L"What did your dispatcher change?", 46, 32, 1160, 59, 36, gold, true);
    canvas_.label(L"Same inputs. Complete theoretical schedules. Select a row to inspect CT, TAT, WT and RT for every ghost.", 49, 102,
                  1170, 29, 16, quiet);
    for (int i = 0; i < 4; ++i) {
        auto s = SchedulingManager::simulate(tasks, static_cast<Algorithm>(i));
        float y = 168 + i * 126.0f;
        canvas_.rounded(RectF(48, y, 1180, 111), panel, 10, state_.algorithm == s.algorithm() ? gold : border);
        canvas_.addButton(RectF(48, y, 1180, 111), 90 + i);
        canvas_.label(widen(SchedulingManager::name(s.algorithm())), 69, y + 13, 170, 36, 26, i == 2 ? cyan : foreground, true);
        canvas_.label(i == 2 ? L"PREEMPTIVE" : L"NON-PREEMPTIVE", 70, y + 59, 180, 22, 11, quiet);
        canvas_.label(L"AVG WAIT", 265, y + 16, 130, 22, 11, quiet, true);
        canvas_.label(fixed(s.averageWaiting(), 2), 263, y + 43, 140, 41, 29, foreground, true);
        canvas_.label(L"AVG TURNAROUND", 422, y + 16, 160, 22, 11, quiet, true);
        canvas_.label(fixed(s.averageTurnaround(), 2), 421, y + 43, 155, 41, 29, foreground, true);
        for (const auto& segment : s.timeline()) {
            float x = 618 + 582.0f * segment.start / s.finish(), width = 582.0f * (segment.end - segment.start) / s.finish();
            Color c = segment.process < 0 ? quiet : ghostColors[segment.process % 6];
            canvas_.rect(x, y + 33, std::max(1.0f, width - 1), 35, c);
            if (width > 27)
                canvas_.label(segment.process < 0 ? L"-" : L"G" + std::to_wstring(tasks[segment.process].id), x, y + 33, width, 35, 11,
                              background, true, StringAlignmentCenter);
        }
        canvas_.label(L"0", 618, y + 72, 50, 20, 11, quiet);
        canvas_.label(std::to_wstring(s.finish()), 1140, y + 72, 60, 20, 11, quiet, false, StringAlignmentFar);
    }
    canvas_.button(RectF(48, 715, 245, 49),
                   state_.comparisonReturn == Page::Playing ? L"Back to demonstration" : L"Back to shift report", 26);
    canvas_.button(RectF(313, 715, 239, 49), L"Detailed lab / editor", 4);
    canvas_.button(RectF(572, 715, 210, 49), L"Export metrics CSV", 7);
    if (!state_.notice.empty()) canvas_.label(state_.notice, 800, 715, 425, 49, 13, cyan);
}

// CT / TAT / WT / RT table for one algorithm.
void GameScreenRenderer::drawMetrics() {
    const auto& tasks = game().processes();
    auto s = SchedulingManager::simulate(tasks, state_.reportAlgorithm);
    canvas_.label(widen(SchedulingManager::name(state_.reportAlgorithm)) + L" / process ledger", 39, 29, 1196, 62, 39, gold, true);
    canvas_.label(L"Exact academic results for this input set. Movement and combat do not enter these calculations.", 43, 104, 1187,
                  31, 16, quiet);
    float xs[] = {50, 170, 283, 396, 529, 685, 825, 963, 1099};
    const wchar_t* columns[] = {L"GHOST", L"AT", L"BT", L"PRIORITY", L"FIRST START", L"CT", L"TAT", L"WT", L"RT"};
    canvas_.rect(39, 156, 1193, 42, panel);
    for (int c = 0; c < 9; ++c) canvas_.label(columns[c], xs[c], 160, 126, 32, 13, gold, true);
    for (int i = 0; i < int(tasks.size()); ++i) {
        float y = 206 + i * 31.0f;
        if (i % 2 == 0) canvas_.rect(39, y, 1193, 30, panel);
        const auto& t = tasks[i];
        const auto& m = s.metrics(i);
        std::wstring values[] = {L"G" + std::to_wstring(t.id), std::to_wstring(t.arrival), std::to_wstring(t.burst),
                                 std::to_wstring(t.priority), std::to_wstring(m.firstStart), std::to_wstring(m.completion),
                                 std::to_wstring(m.turnaround), std::to_wstring(m.waiting), std::to_wstring(m.response)};
        for (int c = 0; c < 9; ++c) canvas_.label(values[c], xs[c], y, 126, 30, 16, c == 0 ? cyan : foreground, c == 0);
    }
    canvas_.line({39, 611}, {1231, 611}, border);
    canvas_.label(L"AVERAGE WAITING   " + fixed(s.averageWaiting(), 2), 43, 628, 570, 43, 23, foreground, true);
    canvas_.label(L"AVERAGE TURNAROUND   " + fixed(s.averageTurnaround(), 2), 640, 628, 592, 43, 23, foreground, true);
    canvas_.label(L"TAT = CT - AT   /   WT = TAT - BT   /   RT = first start - AT", 43, 691, 1188, 31, 15, quiet);
    canvas_.button(RectF(40, 746, 306, 40), L"< Back to policy comparison", 27);
    canvas_.button(RectF(367, 746, 211, 40), L"Export all metrics", 7);
}

}  // namespace gameui
