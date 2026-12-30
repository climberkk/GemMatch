#include "Overlay.h"
#include "../ui/Art.h"

namespace gems::overlay {
// 使用主窗口的逻辑坐标绘制，缩放后按钮仍与点击区域一致。
void draw(QPainter &p, const State &s, bool rules, bool demo, QPointF mouse, bool submitted) {
    using namespace art;
    p.save();
    p.fillRect(QRectF(-3000, -3000, 6000, 6000), QColor(0, 3, 20, 180));
    p.setBrush(QColor("#0d1939"));
    p.setPen(QPen(metal(174, 626), 2));
    p.drawRoundedRect(QRectF(294, 174, 612, 452), 24, 24);
    star(p, {600, 210}, 18, gold);
    QString title = rules ? "游戏规则" : (s.result == Result::Win ? "挑战成功" : "挑战未达标");
    text(p, {305, 227, 590, 68}, title, 45, light, "STZhongsong");
    if (rules) {
        QStringList lines;
        if (demo) {
            lines = {"从左上角起，第 4 行第 4 列与正下方的宝石交换。",
                     "也可以按空格，一次播放三轮连锁。",
                     "三轮得分依次为 90、180、360，合计 630 分。",
                     "其他交换自动回退，演示禁用道具且不入榜。"};
        } else {
            lines = {QString("横竖相邻交换，连成至少三颗同色宝石。目标 %1 分。").arg(s.target),
                     "有效交换扣一步，每颗 30 分 × 本次连锁轮数。",
                     "最后一步先算完连锁，再判断是否达标。",
                     "炸弹清除 3 × 3 格，刷新重建棋盘，加步可多走 3 步。",
                     "每种道具每局可用一次，不扣步。Esc 取消选中。",
                     "H 提示    ·    R 重开    ·    L 排行榜    ·    M 静音"};
        }
        for (int i = 0; i < lines.size(); ++i)
            text(p, {308., 397. + (i - lines.size() * .5) * 36, 584., 36.}, lines[i], 18);
    } else {
        text(p, {310, 306, 580, 42}, demo ? "固定演示" : "自由挑战", 21, gold);
        text(p, {310, 354, 580, 72}, QString::number(s.score) + " 分", 52, light);
        QString detail = QString("目标 %1 分    ·    剩余 %2 步").arg(s.target).arg(s.steps);
        if (s.result == Result::Lose)
            detail += QString("    ·    还差 %1 分").arg(s.target - s.score);
        text(p, {310, 432, 580, 38}, detail, 21);
        QString note = demo ? "90 + 180 + 360    ·    演示不计入排行" :
                      (submitted ? "本局已提交" : "点击「提交成绩」填写昵称并查看本地前十");
        text(p, {310, 476, 580, 34}, note, 18, gold);
        button(p, rankBox(demo), demo || submitted ? "排行榜" : "提交成绩", rankBox(demo).contains(mouse));
        if (demo)
            button(p, back, "自由挑战", back.contains(mouse));
    }
    button(p, retryBox(rules, demo), rules ? "我知道了" : (demo ? "再次演示" : "再来一局"), retryBox(rules, demo).contains(mouse),
           true);
    p.restore();
}
} // namespace gems::overlay
