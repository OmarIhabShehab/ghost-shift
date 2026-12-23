#pragma once
#include <string>
#include <vector>
#include "Game/GameTypes.h"
#include "GUI/Game/GameTheme.h"

namespace gameui {

// Drawing primitives in the game's dark brass style.
class GameCanvas {
public:
    GameCanvas(Gdiplus::Graphics& graphics, std::vector<ClickArea>& buttons, Vec2 pointer);

    Gdiplus::Graphics& graphics() { return g_; }
    void addButton(Gdiplus::RectF r, int id);

    void rect(float x, float y, float w, float h, Gdiplus::Color color);
    void outline(Gdiplus::RectF r, Gdiplus::Color c, float width = 1);
    void rounded(Gdiplus::RectF r, Gdiplus::Color c, float radius = 10, Gdiplus::Color edge = Gdiplus::Color(0, 0, 0, 0));
    void label(const std::wstring& s, float x, float y, float w, float h, float size = 16, Gdiplus::Color color = foreground,
               bool bold = false, Gdiplus::StringAlignment align = Gdiplus::StringAlignmentNear);
    void wrap(const std::wstring& s, Gdiplus::RectF r, float size = 17, Gdiplus::Color c = quiet);
    void glow(Vec2 center, float radius, Gdiplus::Color c, int strength = 80);
    void line(Vec2 a, Vec2 b, Gdiplus::Color color, float width = 1);
    void meter(Gdiplus::RectF r, double fraction, Gdiplus::Color color);
    void button(Gdiplus::RectF r, const std::wstring& title, int id, bool primary = false, bool selected = false);
    void brassFrame(Gdiplus::RectF r);   // panel border with gold corner brackets

private:
    Gdiplus::Graphics& g_;
    std::vector<ClickArea>& buttons_;
    Vec2 pointer_;
};

}  // namespace gameui
