#pragma once
#include <string>
#include "GUI/Common/Win32Gdi.h"

// Helpers shared by the lab window and the game window.

std::wstring widen(const std::string& s);
std::wstring formatFixed(double value, int decimals);

// A clickable rectangle registered while a screen is drawn.
struct ClickArea {
    Gdiplus::RectF rect;
    int id;
};

class FileDialog {
public:
    static bool choose(HWND owner, bool save, const wchar_t* filter, std::wstring& path);
};

// Starts GDI+ when created and shuts it down when destroyed.
class GdiplusSession {
public:
    GdiplusSession();
    ~GdiplusSession();
    GdiplusSession(const GdiplusSession&) = delete;
    GdiplusSession& operator=(const GdiplusSession&) = delete;
    bool ok() const { return ok_; }

private:
    ULONG_PTR token_ = 0;
    bool ok_ = false;
};
