#pragma once
#include <QPainter>
#include <QPainterPath>
#include <cmath>
namespace art {
inline const QColor gold("#ffdb91"), light("#fff4c9"), white("#f6f7ff");
inline QLinearGradient metal(double top, double bottom) {
    QLinearGradient g(0, top, 0, bottom);
    g.setColorAt(0, "#fff9cf");
    g.setColorAt(.35, "#ffdb87");
    g.setColorAt(.60, "#d79140");
    g.setColorAt(.84, "#fff1aa");
    g.setColorAt(1, "#f9bf65");
    return g;
}
inline void text(QPainter &p, QRectF box, const QString &s, int size, QBrush color = white,
                 QString face = "Microsoft YaHei", bool bold = false, double spacing = 0) {
    QFont f(face);
    f.setPixelSize(size);
    f.setBold(bold);
    f.setLetterSpacing(QFont::AbsoluteSpacing, spacing);
    QPainterPath path;
    path.addText(0, 0, f, s);
    p.save();
    p.translate(box.center() - path.boundingRect().center());
    p.fillPath(path.translated(0, 2), QColor(0, 3, 24, 175));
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
    p.setPen(QPen(metal(rect.top(), rect.bottom()), 1.6));
    QLinearGradient g(0, rect.top(), 0, rect.bottom());
    g.setColorAt(0, hover ? "#394984" : "#1a2a55");
    g.setColorAt(1, "#08112b");
    p.setBrush(accent ? metal(rect.top(), rect.bottom()) : g);
    p.drawRoundedRect(rect, 11, 11);
    p.setPen(QColor(255, 231, 174, hover ? 210 : 65));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(rect.adjusted(4, 4, -4, -4), 8, 8);
    text(p, rect, label, 20, accent ? QColor("#172043") : light, "Microsoft YaHei", false, 1);
    p.restore();
}
} // namespace art
