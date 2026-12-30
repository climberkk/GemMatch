#include "GameWindow.h"
#include "Layout.h"
#include "Art.h"
#include <algorithm>
namespace gems {
using namespace art;
using namespace layout;

void GameWindow::drawHud(QPainter &p) {
    p.save();
    glow(p, {210, 381}, 219, QColor(0, 7, 28, 210));
    glow(p, {210, 146}, 132, QColor(5, 5, 42, 165));
    // 星轨徽记
    p.save();
    p.translate(210, 69);
    p.setPen(QPen(gold, 1.3));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QPointF(), 32, 32);
    p.rotate(-18);
    p.drawEllipse(QPointF(), 75, 15);
    p.setBrush(gold);
    p.drawEllipse(QPointF(70, -5), 4, 4);
    p.rotate(18);
    star(p, {0, 0}, 44);
    p.rotate(45);
    star(p, {0, 0}, 21, gold);
    p.restore();
    text(p, {10, 113, 400, 83}, "星夜鎏金", 78, metal(-70, 0), "STKaiti", true, 2);
    text(p, {10, 203, 400, 41}, demo ? "固 定 演 示" : "第 1 关", 25, light, "STZhongsong");
    QLinearGradient line(49, 0, 371, 0);
    line.setColorAt(0, Qt::transparent);
    line.setColorAt(.5, gold);
    line.setColorAt(1, Qt::transparent);
    p.setPen(QPen(line, 1.6));
    p.drawLine(49, 260, 371, 260);
    star(p, {210, 260}, 11);
    auto caption = [&](int y, QString s) {
        text(p, {30., double(y - 18), 360., 36.}, s, 25, gold, "STZhongsong", false, 3);
        int offset = 18 + 14 * int(s.size());
        star(p, {210. - offset, double(y)}, 5);
        star(p, {210. + offset, double(y)}, 5);
    };
    caption(296, "得分");
    text(p, {15, 315, 390, 85}, QString::number(qRound(score)), 72, white, "Cambria", true);
    QRectF bar(63, 417, 294, 16);
    p.setPen(QPen(gold, 1.6));
    p.setBrush(QColor(7, 14, 45));
    p.drawRoundedRect(bar, 8, 8);
    double len = 286 * std::clamp(score / std::max(1, anim.shown.target), 0., 1.);
    if (len > 0) {
        p.setPen(Qt::NoPen);
        p.setBrush(metal(420, 431));
        p.drawRoundedRect(QRectF(67, 420, len, 10), 5, 5);
    }
    glow(p, {348, 425}, 23, QColor(255, 188, 53, 180));
    star(p, {348, 425}, 18, gold);
    text(p, {35, 442, 350, 38}, QString("目标  %1").arg(anim.shown.target), 22, light, "STZhongsong");
    button(p, rankButton, "排行榜", rankButton.contains(mouse));
    text(p, {30, 487, 200, 58}, "剩余步数", 25, gold);
    text(p, {220, 487, 145, 58}, QString::number(anim.shown.steps), 48, white, "Cambria", true);
    if (demo) {
        text(p, {50, 566, 320, 46}, "演示模式  ·  道具停用", 19, light);
    } else {
        QString labels[ItemCount] = {armed ? "取消" : "炸弹", "刷新", "+3 步"};
        for (int i = 0; i < ItemCount; ++i) {
            p.setOpacity(spent[i] ? .45 : 1);
            button(p, items[i], spent[i] ? "已用" : labels[i], items[i].contains(mouse), i == Bomb && armed);
        }
        p.setOpacity(1);
    }
    button(p, help, "规则", help.contains(mouse));
    button(p, hint, "提示", hint.contains(mouse));
    button(p, reset, "重开", reset.contains(mouse));
    button(p, mode, demo ? "返回自由挑战" : "固定演示", mode.contains(mouse));
    p.setPen(QPen(light, 2, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(QColor(4, 13, 45, 150));
    if (speaker.contains(mouse))
        p.drawEllipse(speaker);
    p.drawPolygon(QPolygonF{{27, 37}, {32, 37}, {40, 30}, {40, 52}, {32, 45}, {27, 45}});
    if (sound.muted) {
        p.drawLine(46, 36, 55, 46);
        p.drawLine(46, 46, 55, 36);
    } else
        for (int r : {8, 13})
            p.drawArc(41 - r, 41 - r, r * 2, r * 2, -55 * 16, 110 * 16);
    p.restore();
}
} // namespace gems
