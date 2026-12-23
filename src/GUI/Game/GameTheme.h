#pragma once
#include <algorithm>
#include <array>
#include <string>
#include "GUI/Common/GuiCommon.h"

// Colours, sizes and small helpers of the game screens.
namespace gameui {

constexpr double PI = 3.141592653589793;
constexpr float WIDTH = 1280, HEIGHT = 800;                         // logical canvas size
constexpr float MAP_SCALE = .75f, MAP_X = -4.5f, MAP_Y = 38.25f;    // hotel map inside the HUD

inline const Gdiplus::Color background(255, 15, 26, 25), panel(255, 24, 39, 34), border(255, 73, 85, 68);
inline const Gdiplus::Color foreground(255, 234, 223, 195), quiet(255, 160, 171, 151), gold(255, 216, 175, 102);
inline const Gdiplus::Color cyan(255, 145, 199, 168), pink(255, 208, 116, 94);
inline const std::array<Gdiplus::Color, 6> ghostColors = {cyan, Gdiplus::Color(255, 215, 179, 112),
                                                          Gdiplus::Color(255, 175, 186, 211), pink,
                                                          Gdiplus::Color(255, 137, 184, 190), Gdiplus::Color(255, 202, 194, 144)};

enum class Page { Title, Briefing, Playing, Paused, End, Comparison, Metrics };

inline std::wstring fixed(double n, int decimals = 1) { return formatFixed(n, decimals); }

inline Gdiplus::Color alpha(Gdiplus::Color c, int a) {
    return Gdiplus::Color(static_cast<BYTE>(std::clamp(a, 0, 255)), c.GetR(), c.GetG(), c.GetB());
}

}  // namespace gameui
