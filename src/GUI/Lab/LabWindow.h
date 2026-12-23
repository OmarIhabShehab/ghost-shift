#pragma once
#include <string>
#include <vector>
#include "GUI/Common/GuiCommon.h"
#include "GUI/Lab/LabState.h"

namespace labui {

// The lab window: owns the state, the four edit boxes and handles user actions.
class LabWindow {
public:
    // Opens the window and returns when it is closed.
    int run(HINSTANCE instance, int show);

private:
    inline static LabWindow* instance_ = nullptr;

    LabState state_;
    HWND window_{};
    HWND fields_[4]{};   // ID, arrival, burst, priority
    HFONT editFont_{};
    std::vector<ClickArea> hits_;
    float scale_ = 1, offsetX_ = 0, offsetY_ = 0;
    Gdiplus::PointF mouse_{-1.0f, -1.0f};
    ULONGLONG lastTick_ = 0;

    static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT handleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    Gdiplus::PointF toCanvas(LPARAM lp) const;
    void onCreate(HWND hwnd);
    void paint(HDC dc, int width, int height);
    void action(int id);

    void recompute();
    void notify(std::wstring value, bool error = false);
    void layoutEdits();
    void showScreen(Screen target);
    void setFields(const Process& p);
    void newFields();
    static bool readInt(HWND field, int& out);
    void saveEditedGhost();
    void deleteSelectedGhost();
    void scenarioFile(bool save);
    void exportResults();
};

}  // namespace labui
