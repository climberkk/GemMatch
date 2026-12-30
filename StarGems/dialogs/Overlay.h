#pragma once
#include <QPainter>
#include "../ui/Navigation.h"
namespace gems::overlay {
void frame(QPainter &p, const QString &title);
void rules(QPainter &p, bool demo, QPointF mouse);
void stars(QPainter &p, QPointF center, int count, double size);
} // namespace gems::overlay
