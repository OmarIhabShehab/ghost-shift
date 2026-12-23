#include "GUI/Game/GameWindow.h"
#include <windowsx.h>
#include <cmath>
#include <filesystem>
#include <string>
#include "Files/ScenarioFile.h"
#include "GUI/Game/GameCanvas.h"
#include "GUI/Game/GameScreenRenderer.h"
#include "Scheduling/DispatchExplainer.h"

using namespace Gdiplus;

namespace gameui {

int GameWindow::run(HINSTANCE instance, int show) {
    instance_ = this;
    WNDCLASSW c{};
    c.hInstance = instance;
    c.lpfnWndProc = procedure;
    c.lpszClassName = L"ShiblangOSGame";
    c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    c.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    RegisterClassW(&c);   // fails harmlessly if the game was already opened once
    int width = std::min(1300, GetSystemMetrics(SM_CXSCREEN) - 45);
    int height = std::min(860, GetSystemMetrics(SM_CYSCREEN) - 70);
    HWND window = CreateWindowExW(0, c.lpszClassName, L"ShiblangOS | Night Service", WS_OVERLAPPEDWINDOW,
                                  (GetSystemMetrics(SM_CXSCREEN) - width) / 2, (GetSystemMetrics(SM_CYSCREEN) - height) / 2,
                                  width, height, nullptr, nullptr, instance, nullptr);
    if (!window) {
        instance_ = nullptr;
        return 1;
    }
    sound_.initialize();
    ShowWindow(window, show);
    UpdateWindow(window);
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    sound_.shutdown();
    instance_ = nullptr;
    return int(message.wParam);
}

int GameWindow::renderPreviews() {
    wchar_t module[MAX_PATH]{};
    GetModuleFileNameW(nullptr, module, MAX_PATH);
    auto directory = std::filesystem::path(module).parent_path() / L"screenshots";
    std::filesystem::create_directories(directory);
    UINT count = 0, size = 0;
    GetImageEncodersSize(&count, &size);
    std::vector<BYTE> encoders(size);
    auto info = reinterpret_cast<ImageCodecInfo*>(encoders.data());
    GetImageEncoders(count, size, info);
    CLSID png{};
    for (UINT i = 0; i < count; ++i)
        if (std::wstring(info[i].MimeType) == L"image/png") png = info[i].Clsid;

    auto& game = ui_.game;
    game.start(MissionCatalog::processes(0), ui_.algorithm);
    ui_.sceneryTime = 12;
    zoom_ = 1;
    offsetX_ = offsetY_ = 0;
    const Page pages[] = {Page::Title, Page::Briefing, Page::Playing, Page::Playing,
                          Page::Comparison, Page::Metrics, Page::End, Page::Playing};
    const wchar_t* names[] = {L"reception.png", L"night-register.png", L"dispatch.png", L"boiler-room.png",
                              L"comparison.png", L"process-ledger.png", L"shift-report.png", L"ballroom.png"};
    for (int shot = 0; shot < 8; ++shot) {
        ui_.page = pages[shot];
        ui_.nightNumber = shot == 3 ? 2 : 1;
        game.start(MissionCatalog::processes(ui_.nightNumber), ui_.algorithm, ui_.nightNumber);
        game.setCpuClock(shot >= 2 ? 2 : 0);
        game.setElapsed(12);
        game.setPlayerPosition({800, 415});
        ui_.presenter = shot == 3;
        if (shot == 6) {
            game.setState(GameState::Won);
            game.setCpuClock(game.schedule().finish());
            game.recountCaptured();
            game.setHealth(85);
        }
        if (shot == 7) {
            ui_.nightNumber = 3;
            game.start(MissionCatalog::processes(3), ui_.algorithm, 3);
            game.setCpuClock(8);
            game.setElapsed(20);
        }
        Bitmap bitmap(1280, 800, PixelFormat32bppPARGB);
        Graphics g(&bitmap);
        render(g);
        auto file = directory / names[shot];
        bitmap.Save(file.c_str(), &png, nullptr);
    }
    return 0;
}

LRESULT CALLBACK GameWindow::procedure(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    if (instance_) return instance_->handleMessage(window, msg, wp, lp);
    return DefWindowProcW(window, msg, wp, lp);
}

Vec2 GameWindow::toCanvas(LPARAM lp) const {
    return {(GET_X_LPARAM(lp) - offsetX_) / zoom_, (GET_Y_LPARAM(lp) - offsetY_) / zoom_};
}

LRESULT GameWindow::handleMessage(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE:
            hwnd_ = window;
            ui_.game.start(MissionCatalog::processes(0), ui_.algorithm);
            previousFrame_ = GetTickCount64();
            SetTimer(window, 1, 16, nullptr);
            return 0;
        case WM_GETMINMAXINFO: {
            auto info = reinterpret_cast<MINMAXINFO*>(lp);
            info->ptMinTrackSize = {960, 650};
            return 0;
        }
        case WM_SIZE: {
            float width = LOWORD(lp), height = HIWORD(lp);
            zoom_ = std::max(.1f, std::min(width / WIDTH, height / HEIGHT));
            offsetX_ = (width - WIDTH * zoom_) / 2;
            offsetY_ = (height - HEIGHT * zoom_) / 2;
            return 0;
        }
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            auto dc = BeginPaint(window, &ps);
            RECT r;
            GetClientRect(window, &r);
            paint(dc, r.right, r.bottom);
            EndPaint(window, &ps);
            return 0;
        }
        case WM_MOUSEMOVE: ui_.pointer = toCanvas(lp); return 0;
        case WM_LBUTTONDOWN: {
            ui_.pointer = toCanvas(lp);
            SetFocus(window);
            int hit = -1;
            for (const auto& b : buttons_)
                if (b.rect.Contains(float(ui_.pointer.x), float(ui_.pointer.y))) hit = b.id;
            if (hit >= 0) {
                action(hit);
            } else if (ui_.page == Page::Playing) {   // hold the left button to fire the beam
                mouseDown_ = true;
                SetCapture(window);
            }
            return 0;
        }
        case WM_LBUTTONUP: mouseDown_ = false; ReleaseCapture(); return 0;
        case WM_KEYDOWN: onKeyDown(wp, lp); return 0;
        case WM_KEYUP:
            if (wp < ui_.keys.size()) ui_.keys[wp] = false;
            return 0;
        case WM_KILLFOCUS:   // pause automatically when the window loses focus
            releaseInput();
            if (ui_.page == Page::Playing) ui_.page = Page::Paused;
            return 0;
        case WM_TIMER:
            if (!IsIconic(window)) {
                update();
                InvalidateRect(window, nullptr, FALSE);
            }
            return 0;
        case WM_DESTROY: KillTimer(window, 1); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(window, msg, wp, lp);
}

void GameWindow::onKeyDown(WPARAM wp, LPARAM lp) {
    bool repeat = (lp & (1L << 30)) != 0;
    if (wp < ui_.keys.size()) ui_.keys[wp] = true;
    if (repeat) return;
    const bool demo = ui_.presenter && ui_.page == Page::Playing;
    if (wp == 'M') sound_.toggleMute();
    else if (wp == VK_F11) toggleFullScreen();
    else if (wp == VK_TAB && ui_.page == Page::Playing) action(70);
    else if (demo && (wp == VK_SPACE || wp == VK_RIGHT)) action(71);
    else if (demo && wp == VK_LEFT) lessonStep(-1);
    else if (demo && wp >= '1' && wp <= '4') action(40 + int(wp - '1'));
    else if (wp == VK_RETURN) {
        if (ui_.page == Page::Title) action(1);
        else if (ui_.page == Page::Briefing) action(3);
        else if (ui_.page == Page::Paused) action(22);
    } else if (wp == VK_ESCAPE) {
        if (ui_.page == Page::Playing) action(20);
        else if (ui_.page == Page::Paused) action(22);
        else action(2);
    } else if (wp == 'R' && ui_.page == Page::End) action(23);
    else if (wp == VK_F1) openLab();
    else if (ui_.page == Page::Briefing && wp >= '1' && wp <= '4') action(40 + int(wp - '1'));
}

void GameWindow::render(Graphics& g) {
    g.Clear(background);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.TranslateTransform(offsetX_, offsetY_);
    g.ScaleTransform(zoom_, zoom_);
    buttons_.clear();
    GameCanvas canvas(g, buttons_, ui_.pointer);
    GameScreenRenderer renderer(ui_, canvas);
    renderer.draw();
}

void GameWindow::paint(HDC dc, int width, int height) {
    Bitmap canvas(std::max(1, width), std::max(1, height), PixelFormat32bppPARGB);
    Graphics g(&canvas);
    render(g);
    Graphics target(dc);
    target.DrawImage(&canvas, 0, 0);
}

// One frame of the game loop (called by the 16 ms timer).
void GameWindow::update() {
    auto now = GetTickCount64();
    double dt = std::min(.05, double(now - previousFrame_) / 1000);
    previousFrame_ = now;
    ui_.sceneryTime += dt;
    ui_.dispatchFlash = std::max(0.0, ui_.dispatchFlash - dt);
    if (ui_.page != Page::Playing) return;
    auto& game = ui_.game;
    if (ui_.presenter) {
        if (ui_.lessonPlaying) game.setCpuClock(std::min(double(game.schedule().finish()), game.clock() + dt));
        game.followScheduleForDemo(ui_.sceneryTime);
        return;
    }
    const auto& keys = ui_.keys;
    PlayerInput input;
    input.up = keys['W'] || keys[VK_UP];
    input.down = keys['S'] || keys[VK_DOWN];
    input.left = keys['A'] || keys[VK_LEFT];
    input.right = keys['D'] || keys[VK_RIGHT];
    input.dash = keys[VK_SPACE];
    input.pulse = keys['Q'];
    input.channel = mouseDown_ || keys['E'];
    input.autoAim = keys['E'];
    input.aim = {(ui_.pointer.x - MAP_X) / MAP_SCALE, (ui_.pointer.y - MAP_Y) / MAP_SCALE};
    game.update(input, dt);
    handleFrameEvents();
    if (game.state() != GameState::Playing) {
        ui_.page = Page::End;
        releaseInput();
    }
}

// Plays the most important sound of the frame and shows the preemption banner.
void GameWindow::handleFrameEvents() {
    const auto& game = ui_.game;
    int effect = -1;
    for (auto event : game.events()) {
        switch (event) {
            case GameEvent::Capture: effect = 0; break;
            case GameEvent::Hurt: effect = 1; break;
            case GameEvent::Dash: if (effect < 0) effect = 2; break;
            case GameEvent::Pickup: effect = 4; break;
            case GameEvent::Win: effect = 4; break;
            case GameEvent::Lose: effect = 1; break;
            case GameEvent::Pulse: effect = 2; break;
            case GameEvent::Preempt: {
                auto d = DispatchExplainer::explain(game.processes(), game.schedule(), game.clock());
                if (!d.history.empty()) {
                    ui_.dispatchNotice = widen(d.history.back());
                    ui_.dispatchFlash = 3.5;
                }
                break;
            }
            default: break;
        }
    }
    if (effect >= 0) sound_.play(effect);
}

void GameWindow::action(int id) {
    sound_.play(3);
    if (id >= 90 && id < 94) {   // comparison row -> process ledger
        ui_.reportAlgorithm = static_cast<Algorithm>(id - 90);
        ui_.page = Page::Metrics;
        return;
    }
    if (id >= 30 && id < 35) {   // floor selection
        ui_.nightNumber = id - 30;
        ui_.custom.clear();
        ui_.notice.clear();
        restartSelection();
        return;
    }
    if (id >= 40 && id < 44) {   // algorithm selection
        ui_.algorithm = static_cast<Algorithm>(id - 40);
        restartSelection();
        ui_.lessonPlaying = false;
        return;
    }
    switch (id) {
        case 1: ui_.page = Page::Briefing; ui_.notice.clear(); break;
        case 2: ui_.page = Page::Title; releaseInput(); ui_.notice.clear(); break;
        case 3: startGame(); break;
        case 4: openLab(); break;
        case 5: DestroyWindow(hwnd_); break;
        case 6: loadScenario(); break;
        case 7: exportMetrics(); break;
        case 20: ui_.page = Page::Paused; releaseInput(); break;
        case 21: sound_.toggleMute(); break;
        case 22: ui_.page = Page::Playing; releaseInput(); break;
        case 23: startGame(); break;
        case 24: ui_.comparisonReturn = Page::End; ui_.page = Page::Comparison; ui_.notice.clear(); break;
        case 25:
            if (ui_.game.state() == GameState::Won && ui_.nightNumber < 4 && ui_.custom.empty()) {
                ++ui_.nightNumber;
                startGame();
            } else {
                ui_.page = Page::Briefing;
            }
            break;
        case 26: ui_.page = ui_.comparisonReturn; break;
        case 27: ui_.page = Page::Comparison; break;
        case 60: ui_.challenge = !ui_.challenge; restartSelection(); break;
        case 61: startGame(); togglePresenter(); break;
        case 70: togglePresenter(); break;
        case 71: lessonStep(1); break;
        case 72: ui_.lessonPlaying = !ui_.lessonPlaying; break;
        case 73: ui_.game.setCpuClock(0); ui_.lessonPlaying = false; break;
        case 75: ui_.comparisonReturn = Page::Playing; ui_.page = Page::Comparison; ui_.notice.clear(); break;
    }
}

void GameWindow::releaseInput() {
    ui_.keys.fill(false);
    mouseDown_ = false;
}

// Rebuilds the shift for the selected floor / CSV, algorithm and difficulty.
void GameWindow::restartSelection() {
    ui_.game.start(ui_.selectedProcesses(), ui_.algorithm, ui_.nightNumber, ui_.challenge);
}

void GameWindow::startGame() {
    restartSelection();
    ui_.presenter = false;
    ui_.lessonPlaying = false;
    ui_.dispatchFlash = 0;
    ui_.page = Page::Playing;
    releaseInput();
    ui_.notice.clear();
    sound_.play(4);
}

// Switches between the live shift and the frozen-time demonstration of the same input.
void GameWindow::togglePresenter() {
    releaseInput();
    ui_.lessonPlaying = false;
    if (!ui_.presenter) {
        playBackup_ = ui_.game;
        auto data = ui_.game.processes();
        ui_.game.start(data, ui_.algorithm, ui_.nightNumber, ui_.challenge);
        ui_.presenter = true;
        ui_.game.setPlayerPosition({640, 415});
    } else {
        ui_.game = playBackup_;
        ui_.algorithm = ui_.game.schedule().algorithm();
        ui_.presenter = false;
    }
}

void GameWindow::lessonStep(double amount) {
    ui_.lessonPlaying = false;
    auto& game = ui_.game;
    game.setCpuClock(std::clamp(std::floor(game.clock() + 1e-7) + amount, 0.0, double(game.schedule().finish())));
}

// The lab is this same executable started with --lab, without a console window.
void GameWindow::openLab() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (ui_.page == Page::Playing) ui_.page = Page::Paused;
    std::wstring commandLine = L"\"" + std::wstring(path) + L"\" --lab";
    std::wstring folder = std::filesystem::path(path).parent_path().wstring();
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, folder.c_str(),
                        &startup, &process)) {
        ui_.notice = L"Could not open the lab.";
        return;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
}

void GameWindow::loadScenario() {
    std::wstring path;
    if (!FileDialog::choose(hwnd_, false, L"CSV files (*.csv)\0*.csv\0\0", path)) return;
    auto result = ScenarioFile::load(path);
    switch (result.status) {
        case CsvStatus::Loaded: ui_.custom = result.processes; ui_.notice.clear(); break;
        case CsvStatus::OpenFailed:
        case CsvStatus::BadHeader: ui_.notice = L"CSV header must be id,arrival,burst,priority"; break;
        case CsvStatus::TooManyRows: ui_.notice = L"At most 12 ghosts are supported."; break;
        case CsvStatus::BadRow: ui_.notice = L"Invalid CSV. Use four whole numbers per row."; break;
        case CsvStatus::InvalidData: ui_.notice = widen(result.validationError); break;
    }
}

void GameWindow::exportMetrics() {
    std::wstring path;
    if (!FileDialog::choose(hwnd_, true, L"CSV files (*.csv)\0*.csv\0\0", path)) return;
    bool ok = ScenarioFile::exportResults(path, ui_.game.processes(), false);
    ui_.notice = ok ? L"All four schedules exported." : L"Could not save this file.";
}

void GameWindow::toggleFullScreen() {
    if (!fullScreen_) {
        restoredPlacement_.length = sizeof(restoredPlacement_);
        GetWindowPlacement(hwnd_, &restoredPlacement_);
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST), &monitor);
        SetWindowLongPtrW(hwnd_, GWL_STYLE, GetWindowLongPtrW(hwnd_, GWL_STYLE) & ~WS_OVERLAPPEDWINDOW);
        SetWindowPos(hwnd_, HWND_TOP, monitor.rcMonitor.left, monitor.rcMonitor.top, monitor.rcMonitor.right - monitor.rcMonitor.left,
                     monitor.rcMonitor.bottom - monitor.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
    } else {
        SetWindowLongPtrW(hwnd_, GWL_STYLE, GetWindowLongPtrW(hwnd_, GWL_STYLE) | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(hwnd_, &restoredPlacement_);
        SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
    fullScreen_ = !fullScreen_;
}

}  // namespace gameui
