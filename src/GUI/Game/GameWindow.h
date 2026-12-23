#pragma once
#include <vector>
#include "GUI/Common/GuiCommon.h"
#include "GUI/Game/GameUiState.h"
#include "GUI/Game/SoundSystem.h"

namespace gameui {

// The game window: owns all game state, turns input into actions and drives the frame loop.
class GameWindow {
public:
    // Opens the window and returns when it is closed.
    int run(HINSTANCE instance, int show);
    // Renders eight fixed scenes to PNG files using the real drawing code (--render-previews).
    int renderPreviews();

private:
    inline static GameWindow* instance_ = nullptr;

    GameUiState ui_;
    GhostHuntGame playBackup_;   // the real shift, saved while the demonstration runs
    SoundSystem sound_;
    std::vector<ClickArea> buttons_;
    HWND hwnd_{};
    float zoom_ = 1, offsetX_ = 0, offsetY_ = 0;
    bool mouseDown_ = false;
    bool fullScreen_ = false;
    WINDOWPLACEMENT restoredPlacement_{};
    ULONGLONG previousFrame_ = 0;

    static LRESULT CALLBACK procedure(HWND window, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT handleMessage(HWND window, UINT msg, WPARAM wp, LPARAM lp);
    Vec2 toCanvas(LPARAM lp) const;
    void onKeyDown(WPARAM wp, LPARAM lp);
    void render(Gdiplus::Graphics& g);
    void paint(HDC dc, int width, int height);
    void update();
    void handleFrameEvents();
    void action(int id);

    void releaseInput();
    void restartSelection();
    void startGame();
    void togglePresenter();
    void lessonStep(double amount);
    void openLab();
    void loadScenario();
    void exportMetrics();
    void toggleFullScreen();
};

}  // namespace gameui
