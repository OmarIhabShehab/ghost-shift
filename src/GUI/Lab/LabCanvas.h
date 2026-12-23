#pragma once
#include <string>
#include <vector>
#include "GUI/Lab/LabTheme.h"

namespace labui {

// Drawing primitives in the lab's light visual style.
class LabCanvas {
public:
    LabCanvas(Gdiplus::Graphics& graphics, std::vector<ClickArea>& hits, Gdiplus::PointF mouse);

    Gdiplus::Graphics& graphics() { return g_; }
    bool isHovered(const Gdiplus::RectF& r) const;
    void addHit(Gdiplus::RectF r, int id);

    void fill(Gdiplus::RectF r, Gdiplus::Color color);
    void rounded(Gdiplus::RectF r, Gdiplus::Color color, float radius = 14, Gdiplus::Color border = Gdiplus::Color(0, 0, 0, 0));
    void text(const std::wstring& value, float x, float y, float width, float height, float size = 14,
              Gdiplus::Color color = ink, bool bold = false, Gdiplus::StringAlignment align = Gdiplus::StringAlignmentNear);
    void paragraph(const std::wstring& value, Gdiplus::RectF r, float size = 15, Gdiplus::Color color = muted);
    void button(Gdiplus::RectF r, const std::wstring& label, int id, bool primary = false, bool active = false);
    void bar(Gdiplus::RectF r, double fraction, Gdiplus::Color bg, Gdiplus::Color fg);
    void ghost(float x, float y, float size, Gdiplus::Color color, bool sleeping = false);

private:
    Gdiplus::Graphics& g_;
    std::vector<ClickArea>& hits_;
    Gdiplus::PointF mouse_;
};

}  // namespace labui
