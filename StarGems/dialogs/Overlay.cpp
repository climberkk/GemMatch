#include "Overlay.h"
#include "../ui/Art.h"
namespace gems::overlay {
using namespace art;
void stars(QPainter &p, QPointF center, int count, double size) {
    p.save();
    for (int i = 0; i < 3; ++i) {
        auto c = center + QPointF((i - 1) * size * 2.7, i == 1 ? -size * .27 : 0);
        if (i < count)
            glow(p, c, size * 1.9, QColor(255, 185, 166, 125));
        QPolygonF poly;
        for (int j = 0; j < 10; ++j) {
            double a = j * .62831853, rad = size * (j % 2 ? .44 : 1.);
            poly << c + QPointF(std::sin(a) * rad, -std::cos(a) * rad);
        }
        p.setPen(QPen(i < count ? light : QColor("#999fb8"), 1.4));
        p.setBrush(i < count ? QBrush(blush) : QBrush(QColor("#202b45")));
        p.drawPolygon(poly);
    }
    p.restore();
}
void frame(QPainter &p, const QString &title) {
    p.save();
    p.fillRect(QRectF(-3000, -3000, 6000, 6000), QColor(0, 3, 20, 184));
    glass(p, {279, 145, 642, 510}, 34, 246);
    text(p, {303, 188, 594, 55}, title, 34, light, "Microsoft YaHei", false, 3);
    p.setPen(QColor(255, 255, 255, 45));
    p.drawLine(345, 265, 855, 265);
    p.restore();
}
void rules(QPainter &p, bool demo, QPointF mouse) {
    frame(p, demo ? "连消演示" : "玩法说明");
    QStringList rows;
    if (demo)
        rows = {"点击第 4 行第 4 列的小熊猫，再点它下方的小蓝鲸。", "按空格也能触发同一个交换。",
                "三轮连锁依次获得 90、180 和 360 分。", "演示不会改变闯关进度或写入排行榜。"};
    else {
        rows = {"依次点击上下或左右相邻的小动物进行交换。", "横向或纵向连成三只同类即可消除，无效交换不扣步。",
                "小熊猫、青蛙、小鸡各 10 分，小蓝鲸、猫咪 15 分，老虎 20 分。",
                "每轮基础分乘连锁轮数，结束后按目标分结算。",
                "过关得一星，剩余步数达 10% 和 30% 各加一星。"};
#ifdef STAR_TEAM
        rows << "炸弹清除周围九格，刷新换盘，加步增加 3 步。";
#endif
    }
    for (int i = 0; i < rows.size(); ++i)
        text(p, {293., 412. + (i - (rows.size() - 1) * .5) * 42, 614, 34}, rows[i], 18);
    button(p, nav::accept, "知道了", nav::accept.contains(mouse), true);
}
} // namespace gems::overlay
