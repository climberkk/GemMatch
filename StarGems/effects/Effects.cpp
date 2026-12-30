#include "Effects.h"
#include "../ui/Art.h"
#include <QRandomGenerator>
#include <algorithm>

void Effects::sky(QPainter &p, double t) {
    p.save();
    for (int i = 0; i < 62; ++i) {
        double k = .5 + .5 * std::sin(t * (1.2 + i % 3) + i * 5.2);
        QPointF c((i * 137 + 41) % 430, (i * 91 + 29) % 720);
        p.setOpacity(.25 + .7 * k);
        if (i % 5 == 0)
            art::glow(p, c, 10, QColor(130, 185, 255, 120));
        art::star(p, c, 1 + i % 3 + k * 2);
    }
    double u = std::fmod(t + 1.6, 7.5);
    if (u < 1.) {
        QPointF a(390 - 335 * u, 10 + 174 * u), z = a + QPointF(124, -65);
        QLinearGradient g(a, z);
        g.setColorAt(0, art::light);
        g.setColorAt(1, Qt::transparent);
        p.setPen(QPen(g, 1.8));
        p.setOpacity(std::sin(u * 3.14159));
        p.drawLine(a, z);
        art::star(p, a, 5);
    }
    p.restore();
}
void Effects::burst(QPointF center, int gem) {
    const QColor colors[] = {Qt::white, "#ff4566", "#5cff90", "#ffdf57",
                             "#409bff", "#d080ff", "#ff892d"};
    auto rnd = []() { return QRandomGenerator::global()->generateDouble(); };
    for (int i = 0; i < 22; ++i) {
        double a = rnd() * 6.28318, v = 70 + rnd() * 270;
        shards.push_back({center,
                          {v * std::cos(a), v * std::sin(a) - 76},
                          i % 4 ? colors[gem] : art::light,
                          0,
                          .32 + rnd() * .42,
                          2 + rnd() * 7,
                          rnd() * 720 - 360});
    }
}
void Effects::score(QPointF c, int points, int chain) {
    c.setX(std::clamp(c.x(), 560., 1060.));
    c.setY(std::max(c.y(), 186.));
    labels.push_back({c, points, chain, 0});
}
void Effects::update(double dt) {
    for (auto &v : shards) {
        v.age += dt;
        v.speed.ry() += 600 * dt;
        v.pos += v.speed * dt;
    }
    for (auto &v : labels)
        v.age += dt;
    shards.erase(std::remove_if(shards.begin(), shards.end(), [](auto &v) { return v.age >= v.life; }),
                 shards.end());
    labels.erase(std::remove_if(labels.begin(), labels.end(), [](auto &v) { return v.age >= .96; }),
                 labels.end());
}
void Effects::draw(QPainter &p) const {
    for (auto &v : shards) {
        p.save();
        p.translate(v.pos);
        p.rotate(v.spin * v.age);
        p.setOpacity(1 - v.age / v.life);
        p.setPen(Qt::NoPen);
        p.setBrush(v.color);
        double a = v.size;
        p.drawPolygon(QPolygonF{{-a, -a * .6}, {a * .7, -a}, {0, a}});
        p.restore();
    }
    for (auto &v : labels) {
        p.save();
        p.translate(v.pos - QPointF(0, v.age * 92));
        p.setOpacity(std::min(1., (.96 - v.age) * 3.5));
        art::glow(p, {0, -15}, 109, QColor(9, 8, 34, 245));
        art::text(p, {-110, -35, 220, 66}, QString("+%1").arg(v.points), 58, art::light, "Segoe UI",
                  true);
        if (v.chain > 1)
            art::text(p, {-120, -77, 240, 45}, QString("COMBO × %1").arg(v.chain), 32, art::blush,
                      "Segoe UI", true);
        p.restore();
    }
}
