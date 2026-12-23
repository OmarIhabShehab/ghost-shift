#include "GUI/Game/SpriteArt.h"
#include <cmath>

using namespace Gdiplus;

namespace gameui {

void SpriteArt::ghost(GameCanvas& c, Vec2 p, float pixel, Color color, bool target) {
    Graphics& g = c.graphics();
    GraphicsState saved = g.Save();
    g.TranslateTransform(float(p.x), float(p.y));
    g.ScaleTransform(pixel / 3, pixel / 3);
    SolidBrush shadow(Color(100, 0, 0, 0));
    g.FillEllipse(&shadow, -21.0f, 23.0f, 42.0f, 10.0f);
    if (target) c.glow({0, 0}, 59, gold, 40);
    GraphicsPath body;
    body.AddBezier(-21.0f, 23.0f, -25.0f, -40.0f, 25.0f, -40.0f, 21.0f, 23.0f);
    body.AddLine(21.0f, 23.0f, 13.0f, 17.0f);
    body.AddLine(13.0f, 17.0f, 8.0f, 29.0f);
    body.AddLine(8.0f, 29.0f, 1.0f, 20.0f);
    body.AddLine(1.0f, 20.0f, -7.0f, 28.0f);
    body.AddLine(-7.0f, 28.0f, -13.0f, 18.0f);
    body.CloseFigure();
    LinearGradientBrush brush(PointF(-24, -25), PointF(24, 27), color,
                              Color(200, BYTE(color.GetR() / 2), BYTE(color.GetG() / 2), BYTE(color.GetB() / 2)));
    g.FillPath(&brush, &body);
    Pen rim(alpha(foreground, 160), 1);
    g.DrawPath(&rim, &body);
    SolidBrush face(background);
    g.FillEllipse(&face, -11.0f, -10.0f, 8.0f, 11.0f);
    g.FillEllipse(&face, 4.0f, -10.0f, 8.0f, 11.0f);
    c.rect(-8, -8, 2, 4, foreground);
    c.rect(7, -8, 2, 4, foreground);
    Pen folds(alpha(background, 70), 1);
    g.DrawBezier(&folds, -16.0f, 5.0f, -9.0f, 12.0f, -14.0f, 20.0f, -9.0f, 22.0f);
    g.DrawBezier(&folds, 13.0f, 4.0f, 8.0f, 13.0f, 15.0f, 18.0f, 9.0f, 20.0f);
    if (color.GetR() > 190 && color.GetG() > 150) {   // top hat
        c.rect(-14, -27, 29, 4, background);
        c.rect(-10, -40, 21, 14, background);
        c.line({-10, -29}, {10, -29}, gold, 2);
    } else if (color.GetB() > 190) {                  // antennae
        c.line({-20, -18}, {-30, -28}, color, 3);
        c.line({20, -18}, {30, -28}, color, 3);
    }
    g.Restore(saved);
}

void SpriteArt::hunter(GameCanvas& c, Vec2 p, float pixel, bool flash, bool walking, double time) {
    Graphics& g = c.graphics();
    GraphicsState saved = g.Save();
    g.TranslateTransform(float(p.x), float(p.y));
    g.ScaleTransform(pixel / 2.7f, pixel / 2.7f);
    double step = walking ? std::sin(time * 17) * 3 : 0;
    SolidBrush shadow(Color(140, 0, 0, 0));
    g.FillEllipse(&shadow, -17.0f, 18.0f, 34.0f, 10.0f);
    c.rect(-9, 9, 7, 13 + float(step), background);
    c.rect(3, 9, 7, 13 - float(step), background);
    c.rect(-12, 20 + float(step), 10, 4, Color(255, 21, 20, 20));
    c.rect(3, 20 - float(step), 12, 4, Color(255, 21, 20, 20));
    PointF coat[] = {{-12, -9}, {11, -9}, {16, 16}, {-17, 16}};
    SolidBrush cloth(flash ? foreground : Color(255, 127, 115, 76));
    g.FillPolygon(&cloth, coat, 4);
    c.line({0, -7}, {0, 16}, Color(255, 71, 70, 48), 2);
    c.line({-9, -8}, {-2, 2}, gold, 2);
    c.line({9, -8}, {2, 2}, gold, 2);
    c.rect(-15, -5, 5, 15, Color(255, 102, 95, 64));
    c.rect(11, -5, 5, 15, Color(255, 102, 95, 64));
    c.rect(-8, -25, 17, 17, Color(255, 201, 160, 116));
    c.rect(-9, -20, 3, 9, Color(255, 84, 67, 51));
    c.rect(6, -18, 2, 2, background);
    c.rect(-18, -29, 37, 5, Color(255, 79, 79, 53));
    c.rect(-11, -40, 23, 13, Color(255, 112, 109, 68));
    c.rect(-11, -30, 23, 4, Color(255, 48, 55, 40));
    c.line({-9, -39}, {10, -39}, gold, 1);
    c.rect(14, 3, 8, 13, Color(255, 52, 60, 48));
    c.rect(16, 6, 4, 8, gold);
    c.glow({18, 11}, 29, gold, 95);
    for (int i = 0; i < 3; ++i) c.rect(3, float(3 + i * 4), 2, 2, gold);
    g.Restore(saved);
}

void SpriteArt::furniture(GameCanvas& c, const Furniture& object) {
    Graphics& g = c.graphics();
    auto b = object.box;
    float x = float(b.x), y = float(b.y), w = float(b.w), h = float(b.h);
    c.rect(x + 5, y + 7, w, h, Color(105, 0, 0, 0));
    switch (object.kind) {
        case Furnishing::Books:
            c.rect(x, y, w, h, Color(255, 65, 46, 33));
            c.outline(RectF(x, y, w, h), Color(255, 145, 108, 67), 2);
            for (int shelf = 0; shelf < 4; ++shelf) {
                float sy = y + 6 + shelf * (h - 8) / 4;
                for (int book = 0; book < int(w / 7); ++book) {
                    Color color = (book + shelf) % 3 == 0 ? Color(255, 135, 72, 52)
                                : ((book + shelf) % 3 == 1 ? Color(255, 80, 106, 78) : Color(255, 155, 133, 81));
                    c.rect(x + 5 + book * 6, sy, 4, float(15 + ((book * 7 + shelf) % 9)), color);
                    c.rect(x + 5 + book * 6, sy + 3, 4, 1, alpha(gold, 110));
                }
                c.rect(x + 3, sy + 24, w - 6, 3, Color(255, 125, 86, 49));
            }
            break;
        case Furnishing::Boiler: {
            LinearGradientBrush metal(PointF(x, y), PointF(x + w, y), Color(255, 91, 99, 91), Color(255, 44, 53, 49));
            g.FillRectangle(&metal, RectF(x, y, w, h));
            for (int i = 0; i < 5; ++i) c.rect(x + 5 + i * (w - 10) / 5, y + 9, 2, h - 18, Color(255, 117, 125, 107));
            c.outline(RectF(x, y + 7, w, h - 14), Color(255, 145, 133, 98), 2);
            c.glow({x + w / 2, y + h * .6}, 45, Color(255, 194, 91, 42), 35);
            SolidBrush dial(foreground);
            g.FillEllipse(&dial, x + w / 2 - 8, y + 13, 16.0f, 16.0f);
            c.line({x + w / 2, y + 21}, {x + w / 2 + 4, y + 16}, pink, 2);
            c.rect(x - 6, y + 32, 7, 10, Color(255, 120, 96, 64));
            break;
        }
        case Furnishing::Pillar: {
            c.rect(x - 4, y + h - 7, w + 8, 10, Color(255, 92, 92, 78));
            LinearGradientBrush marble(PointF(x, y), PointF(x + w, y), Color(255, 170, 164, 137), Color(255, 85, 98, 86));
            g.FillRectangle(&marble, RectF(x + 3, y + 3, w - 6, h - 4));
            c.rect(x - 3, y, w + 6, 7, Color(255, 179, 169, 132));
            for (int i = 0; i < 4; ++i) c.rect(x + 8 + i * 6, y + 9, 1, h - 13, Color(255, 112, 123, 101));
            break;
        }
        case Furnishing::Bed:
            c.rect(x, y, w, h, Color(255, 85, 57, 38));
            c.rect(x + 4, y + 4, w - 8, h - 8, Color(255, 192, 180, 148));
            c.rect(x + 8, y + 8, w - 16, 18, Color(255, 219, 209, 177));
            c.rect(x + 6, y + 33, w - 12, h - 39, Color(255, 77, 102, 87));
            for (int j = 0; j < 4; ++j) c.line({x + 9, y + 40 + j * 9}, {x + w - 9, y + 40 + j * 9}, Color(255, 96, 117, 94), 1);
            break;
        case Furnishing::Sofa:
            c.rect(x, y, w, h, Color(255, 85, 62, 40));
            c.rect(x + 4, y + 4, w - 8, h - 8, Color(255, 112, 75, 55));
            c.rect(x + 10, y + 11, w - 17, (h - 25) / 2, Color(255, 128, 86, 61));
            c.rect(x + 10, y + 16 + (h - 25) / 2, w - 17, (h - 25) / 2, Color(255, 128, 86, 61));
            c.rect(x + 1, y + 4, 7, h - 8, Color(255, 150, 105, 70));
            break;
        case Furnishing::Desk:
            c.rect(x, y, w, h, Color(255, 112, 78, 47));
            c.outline(RectF(x + 3, y + 3, w - 6, h - 6), Color(255, 163, 121, 72));
            c.rect(x + 9, y + 13, 15, 19, foreground);
            c.line({x + 12, y + 18}, {x + 20, y + 18}, quiet, 1);
            break;
    }
}

}  // namespace gameui
