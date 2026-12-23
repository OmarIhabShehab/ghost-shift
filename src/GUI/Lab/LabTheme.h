#pragma once
#include <array>
#include <string>
#include "GUI/Common/GuiCommon.h"

// Colours, sizes and small helpers of the scheduling lab.
namespace labui {

constexpr float CW = 1240, CH = 800;   // logical canvas size

inline const Gdiplus::Color paper(255, 246, 245, 239), ink(255, 25, 49, 43), muted(255, 110, 124, 115);
inline const Gdiplus::Color line(255, 220, 224, 214), white(255, 255, 255, 251), green(255, 37, 105, 80);
inline const Gdiplus::Color night(255, 24, 43, 47), mint(255, 166, 230, 192), orange(255, 248, 187, 104);
inline const Gdiplus::Color errorRed(255, 164, 56, 48);
inline const std::array<Gdiplus::Color, 12> palette = {
    Gdiplus::Color(255, 169, 222, 199), Gdiplus::Color(255, 250, 189, 117), Gdiplus::Color(255, 189, 184, 240),
    Gdiplus::Color(255, 244, 163, 159), Gdiplus::Color(255, 137, 203, 229), Gdiplus::Color(255, 221, 207, 129),
    Gdiplus::Color(255, 204, 175, 217), Gdiplus::Color(255, 154, 208, 170), Gdiplus::Color(255, 239, 193, 164),
    Gdiplus::Color(255, 160, 185, 233), Gdiplus::Color(255, 215, 180, 165), Gdiplus::Color(255, 193, 213, 156)};

enum class Screen { Hotel, Editor, Results, Compare, Guide };

inline std::wstring number(double value, int decimals = 2) { return formatFixed(value, decimals); }

inline Gdiplus::Color withAlpha(Gdiplus::Color c, int alpha) {
    return Gdiplus::Color(static_cast<BYTE>(alpha), c.GetR(), c.GetG(), c.GetB());
}

}  // namespace labui
