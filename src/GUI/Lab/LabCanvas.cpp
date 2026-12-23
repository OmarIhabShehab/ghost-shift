#include "GUI/Lab/LabCanvas.h"
#include <algorithm>

using namespace Gdiplus;

namespace labui {

LabCanvas::LabCanvas(Graphics& graphics, std::vector<ClickArea>& hits, PointF mouse)
    : g_(graphics), hits_(hits), mouse_(mouse) {}

bool LabCanvas::isHovered(const RectF& r) const { return r.Contains(mouse_) != FALSE; }

void LabCanvas::addHit(RectF r, int id) { hits_.push_back({r, id}); }

void LabCanvas::fill(RectF r, Color color) {
    SolidBrush b(color);
    g_.FillRectangle(&b, r);
}

void LabCanvas::rounded(RectF r, Color color, float radius, Color border) {
    float d = std::min(radius * 2, std::min(r.Width, r.Height));
    GraphicsPath p;
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    p.CloseFigure();
    SolidBrush b(color);
    g_.FillPath(&b, &p);
    if (border.GetA()) {
        Pen pen(border, 1.3f);
        g_.DrawPath(&pen, &p);
    }
}

void LabCanvas::text(const std::wstring& value, float x, float y, float width, float height, float size, Color color,
                     bool bold, StringAlignment align) {
    Font font(L"Segoe UI", size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
    SolidBrush brush(color);
    StringFormat format;
    format.SetAlignment(align);
    format.SetLineAlignment(StringAlignmentCenter);
    format.SetTrimming(StringTrimmingEllipsisCharacter);
    g_.DrawString(value.c_str(), -1, &font, RectF(x, y, width, height), &format, &brush);
}

void LabCanvas::paragraph(const std::wstring& value, RectF r, float size, Color color) {
    Font font(L"Segoe UI", size, FontStyleRegular, UnitPixel);
    SolidBrush b(color);
    StringFormat format;
    format.SetTrimming(StringTrimmingWord);
    g_.DrawString(value.c_str(), -1, &font, r, &format, &b);
}

void LabCanvas::button(RectF r, const std::wstring& label, int id, bool primary, bool active) {
    bool hover = isHovered(r);
    Color bg = primary ? green : (active ? Color(255, 225, 236, 222) : white);
    if (hover) bg = primary ? Color(255, 29, 88, 66) : Color(255, 231, 236, 225);
    rounded(r, bg, 9, primary ? green : line);
    text(label, r.X + 6, r.Y, r.Width - 12, r.Height, 13, primary ? white : ink, true, StringAlignmentCenter);
    addHit(r, id);
}

void LabCanvas::bar(RectF r, double fraction, Color bg, Color fg) {
    rounded(r, bg, r.Height / 2);
    if (fraction > 0)
        rounded(RectF(r.X, r.Y, static_cast<float>(r.Width * std::clamp(fraction, 0.0, 1.0)), r.Height), fg, r.Height / 2);
}

void LabCanvas::ghost(float x, float y, float size, Color color, bool sleeping) {
    GraphicsPath p;
    float s = size;
    p.StartFigure();
    p.AddBezier(x - s * .38f, y + s * .42f, x - s * .38f, y - s * .55f, x + s * .38f, y - s * .55f, x + s * .38f, y + s * .42f);
    p.AddLine(x + s * .38f, y + s * .42f, x + s * .2f, y + s * .29f);
    p.AddLine(x + s * .2f, y + s * .29f, x, y + s * .43f);
    p.AddLine(x, y + s * .43f, x - s * .2f, y + s * .29f);
    p.AddLine(x - s * .2f, y + s * .29f, x - s * .38f, y + s * .42f);
    p.CloseFigure();
    SolidBrush b(color);
    g_.FillPath(&b, &p);
    SolidBrush eye(night);
    if (sleeping) {
        Pen pen(night, 2);
        g_.DrawLine(&pen, x - s * .16f, y, x - s * .06f, y);
        g_.DrawLine(&pen, x + s * .06f, y, x + s * .16f, y);
    } else {
        g_.FillEllipse(&eye, x - s * .15f, y - s * .06f, s * .08f, s * .12f);
        g_.FillEllipse(&eye, x + s * .07f, y - s * .06f, s * .08f, s * .12f);
    }
}

}  // namespace labui
