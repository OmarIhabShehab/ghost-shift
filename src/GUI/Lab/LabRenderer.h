#pragma once
#include <string>
#include "GUI/Lab/LabCanvas.h"
#include "GUI/Lab/LabState.h"

namespace labui {

// Draws one lab screen. Button ids: 100+ tabs, 200+ algorithms, 300+ playback,
// 400+ editor, 450+ presets, 500+ rows, 600 export, 700 timeline click.
class LabRenderer {
public:
    LabRenderer(const LabState& state, LabCanvas& canvas);
    void draw();

private:
    const LabState& state_;
    LabCanvas& canvas_;

    std::wstring idLabel(int index) const;
    void drawHeader();
    void algorithmTabs(float y = 112);
    void drawGantt(const Schedule& s, Gdiplus::RectF r, bool progress = false, bool interactive = false);
    void drawHotel();
    void drawEditor();
    void drawResults();
    void drawCompare();
    void drawGuide();
};

}  // namespace labui
