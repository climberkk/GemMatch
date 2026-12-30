#pragma once
#include <QPainter>
#include <QPainterPath>
#include <cmath>
namespace art {
inline const QColor blush("#ffd5cc"), light("#fff6ee"), white("#fffdf9");
inline void glass(QPainter &p, QRectF r, double radius, int opacity = 188) {
    p.save();
    QLinearGradient tint(r.topLeft(), r.bottomRight());
    tint.setColorAt(0, QColor(57, 56, 78, opacity));
    tint.setColorAt(1, QColor(24, 35, 55, opacity));
    p.setBrush(tint);
    p.setPen(QPen(QColor(255, 248, 243, 68), 1));
    p.drawRoundedRect(r, radius, radius);
    p.restore();
}
inline void text(QPainter &p, QRectF box, const QString &s, int size, QBrush color = white,
                 QString face = "Microsoft YaHei", bool bold = false, double spacing = 0, bool italic = false) {
    QFont f(face);
    f.setPixelSize(size);
    f.setBold(bold);
    f.setItalic(italic);
    f.setLetterSpacing(QFont::AbsoluteSpacing, spacing);
    QPainterPath path;
    path.addText(0, 0, f, s);
    p.save();
    p.translate(box.center() - path.boundingRect().center());
    p.fillPath(path, color);
    p.restore();
}
inline void star(QPainter &p, QPointF c, double radius, QColor color = light) {
    QPolygonF v;
    for (int i = 0; i < 8; ++i) {
        double a = i * .7853981634, l = (i % 2 ? .22 : 1) * radius;
        v << c + QPointF(l * std::cos(a), l * std::sin(a));
    }
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPolygon(v);
    p.restore();
}
inline void glow(QPainter &p, QPointF c, double radius, QColor col) {
    QRadialGradient g(c, radius);
    g.setColorAt(0, col);
    col.setAlpha(0);
    g.setColorAt(1, col);
    p.save();
    p.setBrush(g);
    p.setPen(Qt::NoPen);
    p.drawEllipse(c, radius, radius);
    p.restore();
}
inline void button(QPainter &p, QRectF rect, const QString &label, bool hover, bool accent = false) {
    p.save();
    const double corner = rect.height() / 2;
    p.setPen(accent ? QPen(Qt::NoPen) : QPen(QColor(255, 255, 255, hover ? 165 : 65), 1));
    p.setBrush(accent ? (hover ? white : blush) : QColor(225, 228, 250, hover ? 72 : 27));
    p.drawRoundedRect(rect, corner, corner);
    text(p, rect, label, rect.height() >= 60 ? 21 : 17, accent ? QColor("#352f42") : white,
         "Microsoft YaHei", accent, 1);
    p.restore();
}
} // namespace art
