#include "GUI/Lab/LabRenderer.h"
#include <algorithm>
#include <array>
#include <cmath>
#include "Process/WorkloadPresets.h"
#include "Scheduling/SchedulingManager.h"

using namespace Gdiplus;

namespace labui {

LabRenderer::LabRenderer(const LabState& state, LabCanvas& canvas) : state_(state), canvas_(canvas) {}

void LabRenderer::draw() {
    drawHeader();
    switch (state_.screen) {
        case Screen::Hotel: drawHotel(); break;
        case Screen::Editor: drawEditor(); break;
        case Screen::Results: drawResults(); break;
        case Screen::Compare: drawCompare(); break;
        case Screen::Guide: drawGuide(); break;
    }
}

std::wstring LabRenderer::idLabel(int i) const { return L"G" + std::to_wstring(state_.processes[i].id); }

void LabRenderer::drawHeader() {
    canvas_.ghost(48, 43, 35, green);
    canvas_.text(L"ShiblangOS", 77, 20, 220, 38, 25, ink, true);
    canvas_.text(L"GHOST SHIFT / CPU SCHEDULING LAB", 79, 56, 300, 18, 10, muted, true);
    const wchar_t* labels[] = {L"Hotel", L"Ghost editor", L"Results", L"Compare", L"How it works"};
    for (int i = 0; i < 5; ++i)
        canvas_.button(RectF(610 + i * 117.0f, 30, 109, 39), labels[i], 100 + i, false, int(state_.screen) == i);
    canvas_.fill(RectF(30, 92, 1180, 1), line);
}

void LabRenderer::algorithmTabs(float y) {
    for (int i = 0; i < 4; ++i) {
        Algorithm a = static_cast<Algorithm>(i);
        canvas_.button(RectF(30 + i * 132.0f, y, 122, 39), widen(SchedulingManager::name(a)), 200 + i,
                       a == state_.selected, a == state_.selected);
    }
    canvas_.text(widen(SchedulingManager::rule(state_.selected)), 575, y, 635, 39, 13, muted);
}

void LabRenderer::drawGantt(const Schedule& s, RectF r, bool progress, bool interactive) {
    if (s.finish() <= 0) {
        canvas_.text(L"Add ghosts in the editor to create a timeline.", r.X, r.Y, r.Width, r.Height, 13, muted);
        return;
    }
    canvas_.rounded(r, Color(255, 228, 232, 223), 6);
    int previousBoundary = -100;
    std::wstring hovered;
    for (const auto& seg : s.timeline()) {
        float x = r.X + r.Width * seg.start / s.finish(), width = r.Width * (seg.end - seg.start) / s.finish();
        Color c = seg.process < 0 ? Color(255, 198, 205, 196) : palette[seg.process % palette.size()];
        if (progress && seg.start >= state_.cursor) c = withAlpha(c, 85);
        canvas_.fill(RectF(x + 0.5f, r.Y + 1, std::max(0.4f, width - 1), r.Height - 2), c);
        if (width > 29)
            canvas_.text(seg.process < 0 ? L"IDLE" : idLabel(seg.process), x, r.Y, width, r.Height, 11, ink, true,
                         StringAlignmentCenter);
        if (x - previousBoundary > 30) {
            canvas_.text(std::to_wstring(seg.start), x - 3, r.GetBottom() + 3, 35, 18, 10, muted);
            previousBoundary = int(x);
        }
        if (canvas_.isHovered(RectF(x, r.Y, width, r.Height)))
            hovered = (seg.process < 0 ? L"IDLE" : idLabel(seg.process)) + L"   [" + std::to_wstring(seg.start) + L", " +
                      std::to_wstring(seg.end) + L")";
    }
    canvas_.text(std::to_wstring(s.finish()), r.GetRight() - 35, r.GetBottom() + 3, 35, 18, 10, muted, false,
                 StringAlignmentFar);
    if (progress) {
        float x = r.X + r.Width * static_cast<float>(state_.cursor / s.finish());
        Pen p(green, 2);
        canvas_.graphics().DrawLine(&p, x, r.Y - 6, x, r.GetBottom() + 2);
    }
    if (interactive) {
        canvas_.text(hovered.empty() ? L"Click the timeline to inspect a moment. Hover a block for its exact interval." : hovered,
                     r.X, r.GetBottom() + 24, r.Width, 20, 11, hovered.empty() ? muted : green, false);
        canvas_.addHit(r, 700);
    }
}

// Animated hotel: one card per ghost, plus the simulation clock panel.
void LabRenderer::drawHotel() {
    const auto& tasks = state_.processes;
    const auto& schedule = state_.schedule;
    const double cursor = state_.cursor;
    algorithmTabs();
    canvas_.text(L"THE NIGHT SHIFT", 31, 167, 400, 23, 12, muted, true);
    canvas_.text(L"One hunter. Every decision changes the wait.", 400, 167, 390, 23, 12, muted, false, StringAlignmentFar);
    canvas_.rounded(RectF(30, 202, 760, 405), night, 18);
    canvas_.text(L"THE SHIBLANG HOTEL", 52, 213, 410, 31, 13, mint, true);
    canvas_.text(L"Movement is visual only / zero switching cost", 430, 213, 335, 31, 10, Color(255, 166, 186, 179), false,
                 StringAlignmentFar);

    int columns = tasks.size() > 6 ? 4 : 3, rows = std::max(2, int((tasks.size() + columns - 1) / columns));
    float cellW = (716 - (columns - 1) * 12.0f) / columns, cellH = (334 - (rows - 1) * 12.0f) / rows;
    int active = schedule.activeAt(cursor), done = 0, waitingCount = 0;
    double totalFear = 0, totalWait = 0;
    for (int i = 0; i < int(tasks.size()); ++i) {
        float x = 52 + (i % columns) * (cellW + 12), y = 255 + (i / columns) * (cellH + 12);
        bool arrived = cursor >= tasks[i].arrival, complete = cursor >= schedule.metrics(i).completion;
        if (complete) ++done;
        if (arrived && !complete && active != i) ++waitingCount;
        double wait = schedule.waitingAt(i, tasks[i], cursor), fear = std::min(100.0, wait * 6);
        totalFear += fear;
        totalWait += wait;
        Color c = palette[i % palette.size()];
        canvas_.rounded(RectF(x, y, cellW, cellH), active == i ? Color(255, 48, 74, 72) : Color(255, 34, 56, 59), 12,
                        active == i ? c : Color(255, 60, 81, 79));
        canvas_.text(idLabel(i), x + 12, y + 7, 80, 23, 13, arrived ? c : Color(255, 125, 147, 141), true);
        canvas_.text(L"P" + std::to_wstring(tasks[i].priority), x + cellW - 57, y + 7, 43, 23, 11, Color(255, 172, 191, 181),
                     false, StringAlignmentFar);
        float ghostSize = std::min(52.0f, cellH * .36f);
        if (arrived && !complete) {
            float bob = state_.playing ? static_cast<float>(std::sin(GetTickCount64() / 350.0 + i) * 3) : 0;
            canvas_.ghost(x + cellW / 2, y + cellH * .45f + bob, ghostSize, c);
            if (active == i) {
                SolidBrush hunter(orange);
                canvas_.graphics().FillEllipse(&hunter, x + cellW / 2 + ghostSize * .6f, y + cellH * .47f, 13.0f, 13.0f);
                canvas_.rounded(RectF(x + cellW / 2 + ghostSize * .6f - 3, y + cellH * .47f + 14, 19, 15), orange, 4);
            }
        } else {
            canvas_.text(complete ? L"CLEARED" : L"ARRIVES AT " + std::to_wstring(tasks[i].arrival), x, y + cellH * .32f,
                         cellW, 32, complete ? 15.0f : 11.0f, complete ? mint : Color(255, 143, 164, 155), true,
                         StringAlignmentCenter);
        }
        double executed = schedule.executedAt(i, cursor);
        std::wstring status = complete ? L"Done" : (!arrived ? L"Not arrived" : (active == i ? L"Hunting" : L"Waiting"));
        status += L"  /  " + number(std::max(0.0, tasks[i].burst - executed), 1) + L" left";
        canvas_.text(status, x + 12, y + cellH - 49, cellW - 24, 21, 10, Color(255, 190, 207, 198));
        canvas_.bar(RectF(x + 12, y + cellH - 24, cellW - 24, 5), fear / 100, Color(255, 62, 79, 76), Color(255, 241, 153, 135));
        canvas_.text(L"FEAR " + number(fear, 0) + L"%", x + 12, y + cellH - 18, cellW - 24, 14, 8, Color(255, 172, 191, 181));
    }
    if (tasks.empty())
        canvas_.paragraph(L"Your hotel is empty. Open Ghost editor to add a scenario.", RectF(90, 330, 620, 80), 20, mint);

    double reputation = tasks.empty() ? 100 : 100 - totalFear / tasks.size();
    int score = std::max(0, int(done * 100 + reputation * 10 - totalWait * 5));
    canvas_.rounded(RectF(815, 202, 395, 415), white, 18, line);
    canvas_.text(L"SIMULATION CLOCK", 837, 219, 200, 24, 11, muted, true);
    canvas_.text(number(cursor, 1), 834, 244, 210, 65, 50, ink, true);
    canvas_.text(L"/ " + std::to_wstring(schedule.finish()) + L" time units", 1048, 270, 140, 25, 12, muted);
    std::wstring shiftState = cursor >= schedule.finish() && !tasks.empty()
                                  ? L"SHIFT COMPLETE"
                                  : (active >= 0 ? L"HUNTING " + idLabel(active) : L"HUNTER IDLE");
    canvas_.rounded(RectF(838, 320, 347, 33), Color(255, 231, 240, 227), 8);
    canvas_.text(shiftState, 850, 320, 322, 33, 12, green, true);
    canvas_.text(L"Cleared", 838, 371, 100, 22, 12, muted);
    canvas_.text(std::to_wstring(done) + L" / " + std::to_wstring(tasks.size()), 1040, 366, 145, 30, 22, ink, true, StringAlignmentFar);
    canvas_.text(L"Waiting now", 838, 408, 150, 22, 12, muted);
    canvas_.text(std::to_wstring(waitingCount), 1060, 404, 125, 30, 22, ink, true, StringAlignmentFar);
    canvas_.text(L"Hotel reputation", 838, 448, 160, 20, 12, muted);
    canvas_.text(number(reputation, 0) + L"%", 1070, 448, 115, 20, 12, green, true, StringAlignmentFar);
    canvas_.bar(RectF(838, 477, 347, 7), reputation / 100, Color(255, 230, 233, 223), green);
    canvas_.text(L"SCORE  " + std::to_wstring(score), 838, 494, 230, 23, 12, muted, true);
    canvas_.button(RectF(838, 536, 120, 40),
                   state_.playing ? L"Pause" : (cursor >= schedule.finish() && !tasks.empty() ? L"Replay" : L"Start"), 300, true);
    canvas_.button(RectF(968, 536, 100, 40), L"Step +1", 302);
    canvas_.button(RectF(1078, 536, 107, 40), L"Speed " + number(state_.speed, 0) + L"x", 303);
    canvas_.button(RectF(838, 583, 165, 32), L"Reset", 301);
    canvas_.button(RectF(1013, 583, 172, 32), L"Finish / results", 304);
    canvas_.text(L"EXECUTION TIMELINE", 31, 629, 300, 23, 12, muted, true);
    drawGantt(schedule, RectF(31, 663, 1178, 42), true, true);
    canvas_.text(L"Fear = waiting x 6 (capped at 100%). Fear and score never change the schedule.", 31, 766, 1000, 20, 11, muted);
}

void LabRenderer::drawEditor() {
    const auto& tasks = state_.processes;
    canvas_.text(L"Build your ghost queue", 30, 112, 700, 46, 30, ink, true);
    canvas_.text(L"Whole-number time units. Same inputs, four fair comparisons. Up to 12 ghosts.", 32, 158, 760, 25, 13, muted);
    for (int i = 0; i < WorkloadPresets::count; ++i)
        canvas_.button(RectF(30 + i * 193.0f, 200, 181, 35), widen(WorkloadPresets::name(i)), 450 + i);

    canvas_.rounded(RectF(30, 251, 765, 432), white, 14, line);
    const float columns[] = {50, 164, 307, 450, 594};
    const wchar_t* labels[] = {L"GHOST", L"ARRIVAL", L"BURST", L"PRIORITY", L"ROOM"};
    for (int c = 0; c < 5; ++c) canvas_.text(labels[c], columns[c], 260, 120, 30, 11, muted, true);
    for (int i = 0; i < int(tasks.size()); ++i) {
        float y = 299 + i * 30.0f;
        RectF row(40, y, 745, 29);
        if (i == state_.selectedRow) canvas_.rounded(row, Color(255, 229, 239, 223), 5);
        SolidBrush b(palette[i % palette.size()]);
        canvas_.graphics().FillEllipse(&b, columns[0], y + 10, 9.0f, 9.0f);
        canvas_.text(idLabel(i), columns[0] + 18, y, 90, 29, 13, ink, true);
        int values[] = {tasks[i].arrival, tasks[i].burst, tasks[i].priority, i + 1};
        for (int c = 0; c < 4; ++c) canvas_.text(std::to_wstring(values[c]), columns[c + 1], y, 110, 29, 13, ink);
        canvas_.addHit(row, 500 + i);
    }
    if (tasks.empty()) canvas_.text(L"No ghosts yet. Add your first ghost on the right.", 50, 320, 700, 40, 16, muted);
    canvas_.text(L"Select a row to edit it. IDs are unique; priority 1 is the highest.", 46, 645, 730, 26, 11, muted);

    canvas_.rounded(RectF(817, 200, 393, 483), white, 14, line);
    canvas_.text(state_.selectedRow < 0 ? L"Add a ghost" : L"Edit " + idLabel(state_.selectedRow), 839, 203, 345, 27, 19, ink, true);
    const wchar_t* editLabels[] = {L"GHOST ID", L"ARRIVAL TIME", L"BURST TIME", L"PRIORITY"};
    for (int i = 0; i < 4; ++i) canvas_.text(editLabels[i], 846 + (i % 2) * 170.0f, 230 + (i / 2) * 86.0f, 150, 20, 10, muted, true);
    canvas_.button(RectF(846, 414, 318, 43), state_.selectedRow < 0 ? L"Add ghost" : L"Save changes", 400, true);
    canvas_.button(RectF(846, 469, 153, 37), L"New ghost", 401);
    canvas_.button(RectF(1011, 469, 153, 37), L"Delete selected", 402);
    canvas_.paragraph(L"Arrival: 0-2000\nBurst: 1-500\nPriority / ID: 1-9999\nTotal burst: up to 3000 units",
                      RectF(846, 531, 320, 111), 13, muted);
    canvas_.button(RectF(30, 703, 168, 40), L"Load CSV", 403);
    canvas_.button(RectF(211, 703, 168, 40), L"Save CSV", 404);
    canvas_.button(RectF(610, 703, 185, 40), L"Run this scenario", 405, true);
    if (!state_.message.empty())
        canvas_.paragraph(state_.message, RectF(818, 704, 392, 65), 13, state_.messageError ? errorRed : green);
}

// Per-process results table for the selected algorithm.
void LabRenderer::drawResults() {
    const auto& tasks = state_.processes;
    const auto& schedule = state_.schedule;
    algorithmTabs();
    canvas_.text(L"Shift report", 30, 164, 500, 48, 29, ink, true);
    if (tasks.empty()) {
        canvas_.text(L"Add ghosts in the editor first.", 30, 230, 1000, 50, 20, muted);
        return;
    }
    const wchar_t* labels[] = {L"AVG WAITING", L"AVG TURNAROUND", L"FINISH TIME", L"GHOSTS CLEARED"};
    std::wstring values[] = {number(schedule.averageWaiting()), number(schedule.averageTurnaround()),
                             std::to_wstring(schedule.finish()), std::to_wstring(tasks.size())};
    for (int i = 0; i < 4; ++i) {
        canvas_.rounded(RectF(30 + i * 300.0f, 221, 280, 89), i == 0 ? green : white, 12, i == 0 ? green : line);
        canvas_.text(labels[i], 49 + i * 300.0f, 231, 242, 22, 10, i == 0 ? mint : muted, true);
        canvas_.text(values[i], 49 + i * 300.0f, 254, 242, 45, 31, i == 0 ? white : ink, true);
    }
    canvas_.rounded(RectF(30, 329, 1180, 413), white, 14, line);
    const wchar_t* headings[] = {L"GHOST", L"AT", L"BT", L"PRIORITY", L"FIRST START", L"CT", L"TAT", L"WT", L"RT"};
    for (int c = 0; c < 9; ++c) canvas_.text(headings[c], 48 + c * 129.0f, 340, 119, 25, 10, muted, true);
    for (int i = 0; i < int(tasks.size()); ++i) {
        float y = 376 + i * 29.0f;
        if (i % 2 == 0) canvas_.fill(RectF(40, y, 1160, 28), Color(255, 247, 248, 241));
        const auto& t = tasks[i];
        const auto& m = schedule.metrics(i);
        canvas_.text(idLabel(i), 48, y, 119, 28, 12, green, true);
        int v[] = {t.arrival, t.burst, t.priority, m.firstStart, m.completion, m.turnaround, m.waiting, m.response};
        for (int c = 0; c < 8; ++c) canvas_.text(std::to_wstring(v[c]), 177 + c * 129.0f, y, 119, 28, 13, ink);
    }
    canvas_.button(RectF(30, 755, 202, 32), L"Export all results (CSV)", 600);
    canvas_.text(state_.message.empty() ? L"CT = finish | TAT = CT - AT | WT = TAT - BT | RT = first start - AT" : state_.message,
                 250, 754, 960, 33, 11, state_.messageError ? errorRed : muted);
}

// The four algorithms side by side on the same input.
void LabRenderer::drawCompare() {
    canvas_.text(L"Same ghosts. Different decisions.", 30, 111, 1000, 47, 30, ink, true);
    canvas_.text(L"Lower averages mean less waiting. Priority serves importance; no algorithm wins every objective.", 32,
                 160, 1160, 27, 13, muted);
    if (state_.processes.empty()) {
        canvas_.text(L"Add ghosts in the editor first.", 30, 230, 1000, 50, 20, muted);
        return;
    }
    std::array<Schedule, 4> all;
    double maxWait = 1, minWait = 1e9;
    for (int i = 0; i < 4; ++i) {
        all[i] = SchedulingManager::simulate(state_.processes, static_cast<Algorithm>(i));
        maxWait = std::max(maxWait, all[i].averageWaiting());
        minWait = std::min(minWait, all[i].averageWaiting());
    }
    for (int i = 0; i < 4; ++i) {
        float y = 207 + i * 131.0f;
        const auto& s = all[i];
        canvas_.rounded(RectF(30, y, 1180, 119), white, 14, line);
        canvas_.text(widen(SchedulingManager::name(s.algorithm())), 50, y + 13, 150, 31, 22, ink, true);
        canvas_.text(i == 2 ? L"PREEMPTIVE" : L"NON-PREEMPTIVE", 50, y + 50, 165, 20, 9, muted, true);
        if (std::abs(s.averageWaiting() - minWait) < 1e-8) canvas_.text(L"LOWEST AVG WAIT", 50, y + 79, 175, 20, 9, green, true);
        canvas_.text(L"AVG WT", 239, y + 15, 110, 20, 10, muted, true);
        canvas_.text(number(s.averageWaiting()), 239, y + 37, 110, 38, 27, ink, true);
        canvas_.bar(RectF(239, y + 87, 110, 6), s.averageWaiting() / maxWait, Color(255, 231, 236, 225), green);
        canvas_.text(L"AVG TAT", 385, y + 15, 110, 20, 10, muted, true);
        canvas_.text(number(s.averageTurnaround()), 385, y + 37, 110, 38, 27, ink, true);
        drawGantt(s, RectF(534, y + 28, 650, 39));
    }
    canvas_.button(RectF(30, 753, 217, 33), L"Export comparison (CSV)", 600);
    canvas_.text(state_.message.empty() ? L"All four runs use exactly the same arrivals, bursts, priorities and tie rules." : state_.message,
                 268, 752, 942, 35, 12, muted);
}

void LabRenderer::drawGuide() {
    canvas_.text(L"A scheduling lab, wearing a ghost costume.", 30, 110, 1180, 48, 30, ink, true);
    canvas_.text(L"Understand the model before you compare the numbers.", 32, 161, 1160, 27, 14, muted);
    struct Card { const wchar_t* title; const wchar_t* body; };
    const Card cards[] = {
        {L"01 / The model", L"Hunter = one CPU. Ghost = one process. Arrival is when it appears; burst is the total work it needs. Only ghosts that have arrived can be selected."},
        {L"02 / The four rules", L"FCFS: arrival order. SJF: shortest available burst, without interruption. SRTF: shortest remaining time, with interruption. Priority: smallest priority number, without interruption."},
        {L"03 / The measurements", L"CT: final completion timestamp. TAT = CT - arrival. WT = TAT - burst. RT = first start - arrival. Waiting includes time spent paused after preemption."},
        {L"04 / Deterministic decisions", L"Equal rule values: earlier arrival wins, then smaller ghost ID. The hunter is idle if nothing is ready. Interrupted work is preserved. Movement adds no scheduling time."},
        {L"05 / Fear and score", L"Fear = min(100, waiting x 6). Reputation = 100 - average room fear. Score = max(0, cleared x 100 + reputation x 10 - total waiting x 5), rounded down. These never change scheduling."},
        {L"06 / Make a fair comparison", L"Run the same inputs under every algorithm. Presets cover preemption, simultaneous arrivals, idle gaps and ties. Click the hotel timeline to inspect any moment. Save scenarios or export all metrics as CSV."}};
    for (int i = 0; i < 6; ++i) {
        float x = 30 + (i % 2) * 602.0f, y = 211 + (i / 2) * 175.0f;
        canvas_.rounded(RectF(x, y, 578, 159), white, 13, line);
        canvas_.text(cards[i].title, x + 20, y + 12, 538, 31, 18, green, true);
        canvas_.paragraph(cards[i].body, RectF(x + 20, y + 51, 538, 96), 14, muted);
    }
    canvas_.text(L"ShiblangOS / C++17 / Windows desktop / deterministic single-CPU simulation", 32, 762, 1175, 23, 12, muted);
}

}  // namespace labui
