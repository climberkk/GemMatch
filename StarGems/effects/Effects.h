#pragma once
#include <QPainter>
#include <vector>

class Effects {
    struct Shard {
        QPointF pos, speed;
        QColor color;
        double age, life, size, spin;
    };
    struct Label {
        QPointF pos;
        int points, chain;
        double age;
    };
    std::vector<Shard> shards;
    std::vector<Label> labels;

  public:
    void burst(QPointF center, int gem);
    void score(QPointF center, int points, int chain);
    void update(double dt);
    void draw(QPainter &p) const;
    static void sky(QPainter &p, double time);
};
