#pragma once
#include "../common/Game.h"
#include <QRectF>
namespace gems::layout {
constexpr double W = 1200, H = 800, Pitch = 90;
inline const QRectF grid{450, 40, 720, 720};
inline const QRectF mode{50, 702, 320, 54}, help{50, 634, 92, 50}, hint{154, 634, 92, 50},
    reset{258, 634, 112, 50}, speaker{20, 20, 42, 42};
inline const QRectF rankButton{285, 20, 112, 42};
inline const QRectF items[ItemCount] = {{50, 566, 100, 46}, {160, 566, 100, 46}, {270, 566, 100, 46}};
inline QPointF center(Cell p) {
    return grid.topLeft() + QPointF((p.c + .5) * Pitch, (p.r + .5) * Pitch);
}
inline Cell cellAt(QPointF pos) {
    if (!grid.contains(pos))
        return {};
    QPointF d = pos - grid.topLeft();
    Cell a{int(d.y() / Pitch), int(d.x() / Pitch)};
    return a.valid() ? a : Cell{};
}
} // namespace gems::layout
