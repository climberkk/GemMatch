#include "GameWindow.h"
#include "Layout.h"
#include "Art.h"
#include <algorithm>
namespace gems {
using namespace art;
using namespace layout;

void GameWindow::drawHud(QPainter &p) {
    p.save();
    glass(p, {20, 85, 380, 690}, 35, 184);
    text(p, {25, 110, 370, 72}, "Alpine Pals", 51, white, "Georgia", false, -1, true);
    text(p, {25, 188, 370, 30}, demo ? "连消演示" : QString("第 %1 关").arg(level), 19, blush,
         "Microsoft YaHei", false, 3);
    p.setPen(QPen(QColor(255, 255, 255, 55), 1));
    p.drawLine(60, 244, 360, 244);
    text(p, {30, 267, 360, 30}, "当前得分", 17, light, "Microsoft YaHei", false, 2);
    text(p, {15, 308, 390, 75}, QString::number(qRound(score)), 72, white, "Segoe UI Light");
    QRectF bar(63, 404, 294, 8);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 48));
    p.drawRoundedRect(bar, 4, 4);
    double len = bar.width() * std::clamp(score / std::max(1, anim.shown.target), 0., 1.);
    if (len > 0) {
        p.setBrush(blush);
        p.drawRoundedRect(QRectF(bar.topLeft(), QSizeF(len, 8)), 4, 4);
    }
    text(p, {35, 426, 350, 34}, QString("目标  %1 分").arg(anim.shown.target), 18, blush);
    text(p, {35, 473, 350, 60}, QString("还剩  %1  步").arg(anim.shown.steps), 26, white);
    p.setPen(QPen(light, 4, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(91, 32, 91, 50);
    p.drawLine(102, 32, 102, 50);
#ifdef STAR_TEAM
    glass(p, nav::rankHud, 20, 128);
    button(p, nav::rankHud, "排行榜", nav::rankHud.contains(mouse));
    if (!demo) {
        const char *names[] = {"炸弹", "刷新", "加 3 步"};
        for (int i = 0; i < ItemCount; ++i) {
            p.setOpacity(spent[i] ? .43 : 1);
            button(p, nav::items[i], spent[i] ? "已用" : names[i], nav::items[i].contains(mouse),
                   armed && i == Bomb);
        }
        p.setOpacity(1);
    }
#endif
    button(p, help, "规则", help.contains(mouse));
    button(p, hint, "提示", hint.contains(mouse));
    button(p, reset, "重开", reset.contains(mouse));
    button(p, mode, "暂停游戏", mode.contains(mouse), true);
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
