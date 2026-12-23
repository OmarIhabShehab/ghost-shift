#include "GUI/Lab/LabWindow.h"
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include "Files/ScenarioFile.h"
#include "GUI/Lab/LabCanvas.h"
#include "GUI/Lab/LabRenderer.h"
#include "Process/ProcessValidator.h"
#include "Process/WorkloadPresets.h"
#include "Scheduling/SchedulingManager.h"

using namespace Gdiplus;

namespace labui {

int LabWindow::run(HINSTANCE instance, int show) {
    instance_ = this;
    WNDCLASSW wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.lpszClassName = L"ShiblangOSWindow";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    RegisterClassW(&wc);   // fails harmlessly if the lab was already opened once
    int width = std::min(1280, GetSystemMetrics(SM_CXSCREEN) - 60);
    int height = std::min(880, GetSystemMetrics(SM_CYSCREEN) - 60);
    RECT rect{0, 0, width, height};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"ShiblangOS - Ghost Shift", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                (GetSystemMetrics(SM_CXSCREEN) - (rect.right - rect.left)) / 2,
                                (GetSystemMetrics(SM_CYSCREEN) - (rect.bottom - rect.top)) / 2,
                                rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr, instance, nullptr);
    if (!hwnd) {
        instance_ = nullptr;
        return 1;
    }
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    instance_ = nullptr;
    return int(msg.wParam);
}

LRESULT CALLBACK LabWindow::windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (instance_) return instance_->handleMessage(hwnd, msg, wp, lp);
    return DefWindowProcW(hwnd, msg, wp, lp);
}

PointF LabWindow::toCanvas(LPARAM lp) const {
    return PointF((GET_X_LPARAM(lp) - offsetX_) / scale_, (GET_Y_LPARAM(lp) - offsetY_) / scale_);
}

LRESULT LabWindow::handleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE: onCreate(hwnd); return 0;
        case WM_GETMINMAXINFO: {
            auto info = reinterpret_cast<MINMAXINFO*>(lp);
            info->ptMinTrackSize = {1000, 710};
            return 0;
        }
        case WM_SIZE: {
            int width = LOWORD(lp), height = HIWORD(lp);
            scale_ = std::min(width / CW, height / CH);
            if (scale_ <= 0) scale_ = 1;
            offsetX_ = (width - CW * scale_) / 2;
            offsetY_ = (height - CH * scale_) / 2;
            layoutEdits();
            return 0;
        }
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            RECT r;
            GetClientRect(hwnd, &r);
            paint(dc, r.right, r.bottom);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_MOUSEMOVE: mouse_ = toCanvas(lp); return 0;
        case WM_LBUTTONDOWN: {
            mouse_ = toCanvas(lp);
            int clicked = -1;
            for (const auto& hit : hits_)
                if (hit.rect.Contains(mouse_)) clicked = hit.id;
            if (clicked >= 0) action(clicked);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_TIMER: {
            ULONGLONG now = GetTickCount64();
            double delta = std::min(0.2, double(now - lastTick_) / 1000);
            lastTick_ = now;
            if (state_.playing && state_.screen == Screen::Hotel) {
                state_.cursor = std::min(double(state_.schedule.finish()), state_.cursor + delta * state_.speed);
                if (state_.cursor >= state_.schedule.finish()) state_.playing = false;
            }
            if (!IsIconic(hwnd)) InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_KEYDOWN:
            if (wp == VK_SPACE && state_.screen == Screen::Hotel) action(300);
            if (wp == VK_ESCAPE) showScreen(Screen::Hotel);
            return 0;
        case WM_DESTROY:
            KillTimer(hwnd, 1);
            if (editFont_) DeleteObject(editFont_);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void LabWindow::onCreate(HWND hwnd) {
    window_ = hwnd;
    editFont_ = CreateFontW(-18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    for (int i = 0; i < 4; ++i) {
        fields_[i] = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 100, 30, hwnd,
                                     reinterpret_cast<HMENU>(static_cast<INT_PTR>(1000 + i)), nullptr, nullptr);
        SendMessageW(fields_[i], WM_SETFONT, reinterpret_cast<WPARAM>(editFont_), TRUE);
        SendMessageW(fields_[i], EM_SETLIMITTEXT, 8, 0);
    }
    state_.processes = WorkloadPresets::processes(0);
    recompute();
    newFields();
    lastTick_ = GetTickCount64();
    SetTimer(hwnd, 1, 33, nullptr);
}

void LabWindow::paint(HDC dc, int width, int height) {
    Bitmap bitmap(std::max(1, width), std::max(1, height), PixelFormat32bppPARGB);
    Graphics g(&bitmap);
    g.Clear(paper);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    g.TranslateTransform(offsetX_, offsetY_);
    g.ScaleTransform(scale_, scale_);
    hits_.clear();
    LabCanvas canvas(g, hits_, mouse_);
    LabRenderer renderer(state_, canvas);
    renderer.draw();
    Graphics destination(dc);
    destination.DrawImage(&bitmap, 0, 0);
}

void LabWindow::action(int id) {
    if (id >= 100 && id < 105) {
        showScreen(static_cast<Screen>(id - 100));
        return;
    }
    if (id >= 200 && id < 204) {
        state_.selected = static_cast<Algorithm>(id - 200);
        recompute();
        state_.message.clear();
        return;
    }
    if (id >= 450 && id < 450 + WorkloadPresets::count) {
        state_.processes = WorkloadPresets::processes(id - 450);
        recompute();
        newFields();
        notify(L"Preset loaded. Click a row to edit it.");
        return;
    }
    if (id >= 500 && id < 512 && id - 500 < int(state_.processes.size())) {
        state_.selectedRow = id - 500;
        setFields(state_.processes[state_.selectedRow]);
        return;
    }
    const double finish = state_.schedule.finish();
    switch (id) {
        case 300:   // start / pause / replay
            if (!state_.processes.empty()) {
                if (state_.cursor >= finish) state_.cursor = 0;
                state_.playing = !state_.playing;
                lastTick_ = GetTickCount64();
            }
            break;
        case 301: state_.playing = false; state_.cursor = 0; break;
        case 302: state_.playing = false; state_.cursor = std::min(finish, std::floor(state_.cursor) + 1); break;
        case 303: state_.speed = state_.speed == 1 ? 2 : (state_.speed == 2 ? 4 : (state_.speed == 4 ? 16 : 1)); break;
        case 304: state_.cursor = finish; showScreen(Screen::Results); break;
        case 400: saveEditedGhost(); break;
        case 401: newFields(); state_.message.clear(); break;
        case 402: deleteSelectedGhost(); break;
        case 403: scenarioFile(false); break;
        case 404: scenarioFile(true); break;
        case 405:
            if (state_.processes.empty()) notify(L"Add at least one ghost first.", true);
            else showScreen(Screen::Hotel);
            break;
        case 600: exportResults(); break;
        case 700:   // click on the hotel timeline
            state_.playing = false;
            state_.cursor = std::clamp(double((mouse_.X - 31) / 1178) * state_.schedule.finish(), 0.0, finish);
            break;
    }
}

void LabWindow::recompute() {
    state_.playing = false;
    state_.cursor = 0;
    if (!state_.processes.empty()) state_.schedule = SchedulingManager::simulate(state_.processes, state_.selected);
    else state_.schedule = Schedule{};
}

void LabWindow::notify(std::wstring value, bool error) {
    state_.message = std::move(value);
    state_.messageError = error;
}

void LabWindow::layoutEdits() {
    for (int i = 0; i < 4; ++i) {
        MoveWindow(fields_[i], int(offsetX_ + (846 + (i % 2) * 170) * scale_), int(offsetY_ + (251 + (i / 2) * 86) * scale_),
                   int(148 * scale_), int(39 * scale_), TRUE);
        ShowWindow(fields_[i], state_.screen == Screen::Editor ? SW_SHOW : SW_HIDE);
    }
}

void LabWindow::showScreen(Screen target) {
    state_.screen = target;
    state_.playing = false;
    state_.message.clear();
    layoutEdits();
    InvalidateRect(window_, nullptr, FALSE);
}

void LabWindow::setFields(const Process& p) {
    int values[] = {p.id, p.arrival, p.burst, p.priority};
    for (int i = 0; i < 4; ++i) SetWindowTextW(fields_[i], std::to_wstring(values[i]).c_str());
}

// Clears the editor and suggests the next free ID.
void LabWindow::newFields() {
    state_.selectedRow = -1;
    int next = 1;
    for (const auto& p : state_.processes) next = std::max(next, p.id + 1);
    setFields({next, 0, 3, 1});
}

bool LabWindow::readInt(HWND field, int& out) {
    wchar_t value[128]{};
    GetWindowTextW(field, value, 128);
    std::wstring s(value);
    if (s.empty() || s.size() > 8 || s.find_first_not_of(L"0123456789") != std::wstring::npos) return false;
    try {
        out = std::stoi(s);
        return true;
    } catch (...) {
        return false;
    }
}

void LabWindow::saveEditedGhost() {
    int v[4];
    for (int i = 0; i < 4; ++i)
        if (!readInt(fields_[i], v[i])) {
            notify(L"Enter whole numbers in all four fields (no signs, spaces or decimals).", true);
            return;
        }
    auto changed = state_.processes;
    Process edited{v[0], v[1], v[2], v[3]};
    if (state_.selectedRow >= 0) changed[state_.selectedRow] = edited;
    else changed.push_back(edited);
    auto error = ProcessValidator::validate(changed);
    if (!error.empty()) {
        notify(widen(error), true);
        return;
    }
    state_.processes = changed;
    recompute();
    newFields();
    notify(L"Ghost saved. The schedule has been recalculated.");
}

void LabWindow::deleteSelectedGhost() {
    if (state_.selectedRow >= 0) {
        state_.processes.erase(state_.processes.begin() + state_.selectedRow);
        recompute();
        newFields();
        notify(L"Ghost removed.");
    } else {
        notify(L"Select a row to delete a ghost.", true);
    }
}

void LabWindow::scenarioFile(bool save) {
    state_.playing = false;
    std::wstring path;
    if (!FileDialog::choose(window_, save, L"CSV scenario (*.csv)\0*.csv\0\0", path)) return;
    if (save) {
        bool ok = ScenarioFile::save(path, state_.processes);
        notify(ok ? L"Scenario saved." : L"Could not save this file.", !ok);
        return;
    }
    auto result = ScenarioFile::load(path);
    switch (result.status) {
        case CsvStatus::OpenFailed: notify(L"Could not open this file.", true); break;
        case CsvStatus::BadHeader: notify(L"Expected CSV header: id,arrival,burst,priority", true); break;
        case CsvStatus::TooManyRows: notify(L"The hotel supports up to 12 ghosts.", true); break;
        case CsvStatus::BadRow: notify(L"Invalid CSV row. Use four whole numbers separated by commas.", true); break;
        case CsvStatus::InvalidData: notify(widen(result.validationError), true); break;
        case CsvStatus::Loaded:
            state_.processes = result.processes;
            recompute();
            newFields();
            notify(L"Scenario loaded. All algorithms use these same ghosts.");
            break;
    }
}

void LabWindow::exportResults() {
    state_.playing = false;
    if (state_.processes.empty()) {
        notify(L"Add a ghost first.", true);
        return;
    }
    std::wstring path;
    if (!FileDialog::choose(window_, true, L"CSV results (*.csv)\0*.csv\0\0", path)) return;
    bool ok = ScenarioFile::exportResults(path, state_.processes, true);
    notify(ok ? L"Results for all four algorithms exported." : L"Could not save results.", !ok);
}

}  // namespace labui
