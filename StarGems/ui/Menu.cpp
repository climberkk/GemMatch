#include "GameWindow.h"
#include "Art.h"
#include "../dialogs/Overlay.h"
#include <algorithm>
namespace gems {
using namespace art;
void GameWindow::drawMenu(QPainter &p) {
    p.save();
    glass(p, {610, 45, 494, 710}, 40, 198);
    // 保留左侧山景，在菜单顶端展示三位伙伴。
    const int animals[] = {4, 3, 1};
    for (int i = 0; i < 3; ++i) {
        double y = (i == 1 ? 119 : 132) + 4 * std::sin(seconds * 1.8 + i);
        drawGem(p, animals[i], {785. + i * 72, y}, i == 1 ? 1.05 : .78);
    }
    text(p, {625, 176, 464, 76}, "Alpine Pals", 67, light, "Georgia", false, -2, true);
    text(p, {620, 257, 474, 42}, "山野伙伴  ·  萌兽三消", 18, blush, "Microsoft YaHei", false, 3);
    auto btn = [&](QRectF r, QString label, bool accent = false) {
        button(p, r, label, r.contains(mouse), accent);
    };
    btn(nav::start, profile.unlocked() == 1 ? "开始游戏" : QString("继续第 %1 关").arg(profile.unlocked()), true);
    btn(nav::map, "选择关卡");
    btn(nav::demoButton, "连消演示");
    btn(nav::rules, "玩法说明");
    btn(nav::settings, "偏好设置");
#ifdef STAR_TEAM
    text(p, nav::ranking, "本地排行榜", 17, nav::ranking.contains(mouse) ? blush : white);
#endif
    text(p, nav::quit, "退出游戏", 16, nav::quit.contains(mouse) ? blush : QColor("#d5d6e3"));
    // 拍摄地与摄影署名
    p.setPen(QPen(light, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolyline(QPolygonF{{66, 666}, {86, 635}, {95, 649}, {105, 637}, {124, 666}});
    p.drawLine(66, 666, 124, 666);
    text(p, {66, 685, 210, 34}, "Matterhorn", 36, white, "Georgia", false, 0, true);
    text(p, {66, 731, 260, 20}, "SWISS ALPS   /   © MICHAEL KUHN", 13, light, "Segoe UI", false, 1.5);
    p.restore();
}
void GameWindow::drawMap(QPainter &p) {
    p.save();
    glass(p, nav::back, 25, 128);
    button(p, nav::back, "回到首页", nav::back.contains(mouse));
    text(p, {351, 39, 498, 68}, "Choose a trail", 54, white, "Georgia", false, -1, true);
    text(p, {351, 111, 498, 34}, "选择关卡", 19, white, "Microsoft YaHei", false, 4);
    int unlocked = profile.unlocked();
    for (int i = 1; i < levelCount; ++i) {
        auto a = nav::nodes[i - 1], b = nav::nodes[i];
        QColor color = i < unlocked ? blush : QColor("#8495b5");
        p.setPen(QPen(color, 1.6, i < unlocked ? Qt::SolidLine : Qt::DashLine));
        p.drawLine(a, b);
        for (double k : {.33, .5, .67})
            star(p, a + (b - a) * k, k == .5 ? 10 : 5, color);
    }
    const char *names[] = {"湖畔清晨", "松林薄雾", "雪峰暮色"};
    int icons[] = {4, 5, 3};
    for (int i = 0; i < levelCount; ++i) {
        bool locked = i + 1 > unlocked, active = i + 1 == preview;
        const auto c = nav::nodes[i];
        glow(p, c + QPointF(0, 128), 188, QColor(1, 5, 27, 244));
        glow(p, c, 132, active ? QColor(255, 201, 190, 96) : QColor(30, 50, 118, 138));
        p.setBrush(QColor("#34384f"));
        p.setPen(QPen(active ? blush : QColor("#899abe"), active ? 3 : 1));
        p.drawEllipse(c, 78, 78);

        p.setOpacity(locked ? .35 : 1);
        drawGem(p, icons[i], c, nav::node(i).contains(mouse) ? 1.46 : 1.31);
        p.setOpacity(1);
        if (locked) {
            p.setPen(QPen(light, 4));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(QRectF(c.x() - 12, c.y() - 23, 24, 30), 12, 12);
            p.setBrush(QColor("#1a2542"));
            p.drawRoundedRect(QRectF(c.x() - 20, c.y() - 6, 40, 32), 5, 5);
            star(p, c + QPointF(0, 9), 7);
        }
        text(p, {c.x() - 155, c.y() + 93, 310, 43}, QString("第 %1 关   %2").arg(i + 1).arg(names[i]),
             23, active ? blush : white, "Microsoft YaHei");
        overlay::stars(p, c + QPointF(0, 160), profile.stars[i], 15);
        const auto l = levelInfo(i + 1);
        text(p, {c.x() - 158, c.y() + 184, 316, 36},
             QString("%1 步    目标 %2 分").arg(l.steps).arg(l.target), 19, white);
    }
    const bool locked = preview > unlocked;
    text(p, {300, 585, 600, 44},
         locked ? QString("通过第 %1 关后解锁").arg(preview - 1)
                : QString("第 %1 关    最高分  %2").arg(preview).arg(profile.best[preview - 1]),
         23, light);
    p.setOpacity(locked ? .55 : 1);
    button(p, nav::begin, locked ? "尚未解锁" : QString("挑战第 %1 关").arg(preview),
           nav::begin.contains(mouse), !locked);
    p.setOpacity(1);
    text(p, {280, 729, 640, 38}, "左右键选关     回车进入     Esc 返回", 17, QColor("#c8d5f2"));
    p.restore();
}
void GameWindow::drawPanel(QPainter &p) {
    auto btn = [&](QRectF r, QString label, bool accent = false) {
        button(p, r, label, r.contains(mouse), accent);
    };
    if (panel == Panel::Rules) {
        overlay::rules(p, demo, mouse);
        return;
    }
    if (panel == Panel::Settings) {
        overlay::frame(p, "偏好设置");
        btn(nav::row(0), sound.muted ? "音乐与音效      关" : "音乐与音效      开");
        btn(nav::row(1), profile.shake ? "连锁震屏         开" : "连锁震屏         关");
        btn(nav::row(2), profile.showFps ? "显示帧率         开" : "显示帧率         关");
        btn(nav::accept, "完成", true);
    } else if (panel == Panel::Pause) {
        overlay::frame(p, "休息一下");
        btn(nav::row(0), "继续游戏", true);
        btn(nav::row(1), "重新开始");
        btn(nav::row(2), "选择关卡");
        btn(nav::row(3), "回到首页");
    } else {
        const auto &s = anim.shown;
        bool win = s.result == Result::Win;
        overlay::frame(p, demo                  ? "连消演示完成"
                          : !win                ? "步数已用完"
                          : level == levelCount ? "三关全部完成"
                                                : "顺利过关");
        if (!demo && win)
            overlay::stars(p, {600, 311}, earnedStars(s, level), 23);
        else
            text(p, {310, 283, 580, 45}, demo ? "最后一步，连消三轮" : "这次还差一点，再试一次吧", 22,
                 blush);
        text(p, {310, 347, 580, 56},
             QString("得分  %1 / %2       剩余  %3 步").arg(s.score).arg(s.target).arg(s.steps), 24);
        btn(nav::primary,
            demo                  ? "再次演示"
            : !win                ? "再试一次"
            : level == levelCount ? "回到选择关卡"
                                  : "下一关",
            true);
        btn(nav::retry, demo || !win ? "选择关卡" : "重玩本关");
        btn(nav::home, "首页");
#ifdef STAR_TEAM
        if (!demo)
            btn(nav::submit, submitted ? "查看排行榜" : "提交成绩");
#endif
    }
}
} // namespace gems
