#include "Overlay.h"
#include "../ui/Art.h"
namespace gems::overlay {
using namespace art;
void stars(QPainter &p, QPointF center, int count, double size) {
    p.save();
    for (int i = 0; i < 3; ++i) {
        auto c = center + QPointF((i - 1) * size * 2.7, i == 1 ? -size * .27 : 0);
        if (i < count)
            glow(p, c, size * 1.9, QColor(255, 187, 38, 125));
        QPolygonF poly;
        for (int j = 0; j < 10; ++j) {
            double a = j * .62831853, rad = size * (j % 2 ? .44 : 1.);
            poly << c + QPointF(std::sin(a) * rad, -std::cos(a) * rad);
        }
        p.setPen(QPen(i < count ? light : QColor("#999fb8"), 1.4));
        p.setBrush(i < count ? QBrush(metal(c.y() - size, c.y() + size)) : QBrush(QColor("#202b45")));
        p.drawPolygon(poly);
    }
    p.restore();
}
void frame(QPainter &p, const QString &title) {
    p.save();
    p.fillRect(QRectF(-3000, -3000, 6000, 6000), QColor(0, 3, 20, 184));
    QLinearGradient g(0, 148, 0, 652);
    g.setColorAt(0, QColor("#192858"));
    g.setColorAt(1, QColor("#080f29"));
    p.setBrush(g);
    p.setPen(QPen(metal(148, 652), 2));
    p.drawRoundedRect(QRectF(279, 145, 642, 510), 24, 24);
    p.setPen(QColor(230, 191, 118, 90));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(287, 153, 626, 494), 18, 18);
    star(p, {600, 145}, 22, gold);
    text(p, {303, 188, 594, 55}, title, 42, light, "STZhongsong");
    p.drawLine(395, 265, 805, 265);
    star(p, {600, 265}, 9);
    p.restore();
}
void rules(QPainter &p, bool demo, QPointF mouse) {
    frame(p, demo ? "固定演示" : "游戏规则");
    QStringList rows;
    if (demo)
        rows = {"点击第 4 行第 4 列的小熊猫，再点它下方的蓝海豹。", "按空格也能触发同一个交换。",
                "三轮连锁按正式规则依次获得 30、60 和 240 分。", "演示不会改变闯关进度或写入排行榜。"};
    else {
        rows = {"点击相邻动物交换，横竖连成至少三只同类即可消除。", "每次交换扣 1 步。未消除会回退，已扣步数不返还。",
                "小熊猫、青蛙、小鸡各 10 分，海豹、猫咪 15 分，老虎 20 分。",
                "每轮基础分乘连锁轮数，结束后按目标分结算。",
                "过关得一星，剩余步数达 10% 和 30% 各加一星。"};
#ifdef STAR_TEAM
        rows << "炸弹清除周围九格，刷新换盘，加步增加 3 步。";
#endif
    }
    for (int i = 0; i < rows.size(); ++i)
        text(p, {293., 412. + (i - (rows.size() - 1) * .5) * 42, 614, 34}, rows[i], 20);
    button(p, nav::accept, "我知道了", nav::accept.contains(mouse), true);
}
} // namespace gems::overlay
