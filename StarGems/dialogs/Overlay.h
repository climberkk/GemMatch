#pragma once
#include "../common/Game.h"
#include <QPainter>

namespace gems::overlay {
inline const QRectF accept{490, 534, 220, 56};
inline const QRectF rank{343, 534, 135, 56}, back{722, 534, 135, 56};
inline QRectF retryBox(bool rules, bool demo) {
    return rules || demo ? accept : QRectF(612, 534, 192, 56);
}
inline QRectF rankBox(bool demo) {
    return demo ? rank : QRectF(396, 534, 192, 56);
}
void draw(QPainter &p, const State &s, bool rules, bool demo, QPointF mouse, bool submitted);
} // namespace gems::overlay
