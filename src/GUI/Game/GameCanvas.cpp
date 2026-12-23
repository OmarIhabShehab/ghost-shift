#include "GUI/Game/GameCanvas.h"

using namespace Gdiplus;

namespace gameui {

GameCanvas::GameCanvas(Graphics& graphics, std::vector<ClickArea>& buttons, Vec2 pointer)
    : g_(graphics), buttons_(buttons), pointer_(pointer) {}

void GameCanvas::addButton(RectF r, int id) { buttons_.push_back({r, id}); }

void GameCanvas::rect(float x, float y, float w, float h, Color color) {
    SolidBrush b(color);
    g_.FillRectangle(&b, RectF(x, y, w, h));
}

void GameCanvas::outline(RectF r, Color c, float width) {
    Pen p(c, width);
    g_.DrawRectangle(&p, r);
}

void GameCanvas::rounded(RectF r, Color c, float radius, Color edge) {
    radius = std::min(radius, 3.0f);
    GraphicsPath path;
    float d = radius * 2;
    path.AddArc(r.X, r.Y, d, d, 180, 90);
    path.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    path.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    path.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    path.CloseFigure();
    SolidBrush b(c);
    g_.FillPath(&b, &path);
    if (edge.GetA()) {
        Pen p(edge, 1);
        g_.DrawPath(&p, &path);
    }
}

void GameCanvas::label(const std::wstring& s, float x, float y, float w, float h, float size, Color color, bool bold,
                       StringAlignment align) {
    Font f(size >= 28 ? L"Georgia" : (size <= 14 ? L"Consolas" : L"Segoe UI"), size, bold ? FontStyleBold : FontStyleRegular,
           UnitPixel);
    SolidBrush b(color);
    StringFormat format;
    format.SetAlignment(align);
    format.SetLineAlignment(StringAlignmentCenter);
    format.SetTrimming(StringTrimmingEllipsisCharacter);
    g_.DrawString(s.c_str(), -1, &f, RectF(x, y, w, h), &format, &b);
}

void GameCanvas::wrap(const std::wstring& s, RectF r, float size, Color c) {
    Font f(L"Segoe UI", size, FontStyleRegular, UnitPixel);
    SolidBrush b(c);
    g_.DrawString(s.c_str(), -1, &f, r, nullptr, &b);
}

void GameCanvas::glow(Vec2 center, float radius, Color c, int strength) {
    GraphicsPath path;
    path.AddEllipse(float(center.x - radius), float(center.y - radius), radius * 2, radius * 2);
    PathGradientBrush b(&path);
    b.SetCenterColor(alpha(c, strength));
    Color edge = alpha(c, 0);
    int count = 1;
    b.SetSurroundColors(&edge, &count);
    g_.FillPath(&b, &path);
}

void GameCanvas::line(Vec2 a, Vec2 b, Color color, float width) {
    Pen p(color, width);
    g_.DrawLine(&p, float(a.x), float(a.y), float(b.x), float(b.y));
}

void GameCanvas::meter(RectF r, double fraction, Color color) {
    rounded(r, Color(255, 48, 42, 64), r.Height / 2);
    if (fraction > 0)
        rounded(RectF(r.X, r.Y, float(r.Width * std::clamp(fraction, 0.0, 1.0)), r.Height), color,
                std::min(r.Height / 2, float(r.Width * fraction / 2)));
}

void GameCanvas::button(RectF r, const std::wstring& title, int id, bool primary, bool selected) {
    bool hover = r.Contains(float(pointer_.x), float(pointer_.y));
    rect(r.X + 2, r.Y + 3, r.Width, r.Height, Color(110, 0, 0, 0));
    rect(r.X, r.Y, r.Width, r.Height,
         primary ? (hover ? Color(255, 231, 197, 135) : gold)
                 : (selected ? Color(255, 56, 75, 57) : (hover ? Color(255, 41, 57, 45) : panel)));
    outline(r, primary ? gold : (selected ? gold : border));
    line({r.X + 4, r.Y + 3}, {r.GetRight() - 4, r.Y + 3}, alpha(primary ? foreground : gold, 70));
    label(title, r.X + 9, r.Y, r.Width - 18, r.Height, r.Height < 35 ? 12.0f : 15.0f, primary ? background : foreground, true,
          StringAlignmentCenter);
    addButton(r, id);
}

void GameCanvas::brassFrame(RectF r) {
    outline(r, border);
    outline(RectF(r.X + 4, r.Y + 4, r.Width - 8, r.Height - 8), alpha(gold, 55));
    for (int corner = 0; corner < 4; ++corner) {
        float x = corner % 2 ? r.GetRight() : r.X, y = corner / 2 ? r.GetBottom() : r.Y;
        float dx = corner % 2 ? -1.0f : 1.0f, dy = corner / 2 ? -1.0f : 1.0f;
        line({x, y}, {x + dx * 22, y}, gold, 2);
        line({x, y}, {x, y + dy * 22}, gold, 2);
    }
}

}  // namespace gameui
