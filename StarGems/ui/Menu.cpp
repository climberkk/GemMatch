#include "GameWindow.h"
#include "Art.h"
#include "../dialogs/Overlay.h"
#include <algorithm>
namespace gems {
using namespace art;
namespace {
void divider(QPainter &p, QPointF c, double width) {
    QLinearGradient line(c.x() - width / 2, 0, c.x() + width / 2, 0);
    line.setColorAt(0, Qt::transparent);
    line.setColorAt(.5, gold);
    line.setColorAt(1, Qt::transparent);
    p.save();
    p.setPen(QPen(line, 1.6));
    p.drawLine(c - QPointF(width / 2, 0), c + QPointF(width / 2, 0));
    star(p, c, 11);
    star(p, c + QPointF(21, 0), 4);
    star(p, c - QPointF(21, 0), 4);
    p.restore();
}
void orbit(QPainter &p, QPointF c, int rad, double time) {
    p.save();
    p.translate(c);
    p.setPen(QPen(QColor(255, 213, 137, 164), 1.25));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QPointF(), rad, rad);
    p.rotate(-24 + std::sin(time) * 4);
    p.drawEllipse(QPointF(), rad * 1.59, rad * .39);
    p.rotate(56);
    p.setPen(QColor(253, 223, 155, 116));
    p.drawEllipse(QPointF(), rad * 1.39, rad * .49);
    p.restore();
}
} // namespace
void GameWindow::drawMenu(QPainter &p) {
    p.save();
    p.save();
    p.translate(268, 313);
    p.scale(.81, .81);
    p.translate(-320, -350);
    glow(p, {320, 350}, 295, QColor(6, 10, 52, 205));
    glow(p, {322, 352}, 176, QColor(84, 164, 255, 140));
    orbit(p, {320, 350}, 163, seconds * .42);
    p.save();
    p.translate(320, 350);
    for (int i = 0; i < 72; i++) {
        p.rotate(5);
        p.setPen(QPen(QColor(248, 214, 145, i % 6 ? 116 : 224), i % 6 ? 1 : 2));
        p.drawLine(0, 167, 0, i % 6 ? 171 : 181);
    }
    p.restore();
    int icons[] = {1, 2, 5, 6, 4};
    for (int i = 0; i < 5; ++i) {
        double a = seconds * .058 + i * 1.25663706 - .46;
        QPointF c(320 + std::cos(a) * 163, 350 + std::sin(a) * 163);
        glow(p, c, 45, QColor(13, 17, 54, 240));
        drawGem(p, icons[i], c, .69);
    }
    double bob = std::sin(seconds * 1.65) * 7;
    drawGem(p, 3, {320, 350 + bob}, 2.66, std::fmod(seconds, 4.) / .95);
    star(p, {416, 295 + bob}, 16 + std::sin(seconds * 2) * 7);
    star(p, {224, 405 + bob}, 10);
    for (int i = 0; i < 26; i++) {
        double a = i * 2.39, r = 206 + 28 * std::sin(i * 3.71);
        star(p, {320 + r * std::cos(a), 350 + r * std::sin(a)}, 3 + 2 * std::sin(2 * seconds + i), gold);
    }
    p.restore();
    double fade = std::min(1., entrance / .65);
    p.save();
    p.setOpacity(.3 + .7 * fade);
    p.translate(0, 22 * std::pow(1 - fade, 2));
    divider(p, {857, 106}, 316);
    text(p, {575, 132, 564, 115}, "星夜鎏金", 112, metal(-92, 0), "STKaiti", true, 5);
    text(p, {640, 257, 434, 37}, "萌 兽 消 除", 22, gold, "STZhongsong", false, 5);
    p.restore();
    auto btn = [&](QRectF r, QString label, bool accent = false) {
        bool hot = r.contains(mouse);
        if (hot)
            glow(p, r.center(), r.width() * .65, QColor(74, 133, 250, 72));
        button(p, r, label, hot, accent);
        if (accent)
            for (int d : {-1, 1})
                star(p, r.center() + QPointF(d * 145, 0), hot ? 12 : 8, QColor("#6c4116"));
    };
    btn(nav::start,
        profile.unlocked() == 1 ? "开始游戏" : QString("继续挑战  第 %1 关").arg(profile.unlocked()),
        true);
    btn(nav::map, "关卡选择");
    btn(nav::demoButton, "固定演示");
    btn(nav::rules, "游戏规则");
    btn(nav::settings, "游戏设置");
#ifdef STAR_TEAM
    text(p, nav::ranking, "本地排行榜", 20, nav::ranking.contains(mouse) ? white : gold);
#endif
    divider(p, {857, 697}, 281);
    text(p, nav::quit, "退出游戏", 18, nav::quit.contains(mouse) ? light : QColor("#b8c7df"));
    p.restore();
}
void GameWindow::drawMap(QPainter &p) {
    p.save();
    button(p, nav::back, "返回主菜单", nav::back.contains(mouse));
    text(p, {351, 37, 498, 77}, "关卡选择", 57, light, "STZhongsong", false, 6);
    divider(p, {600, 142}, 391);
    int unlocked = profile.unlocked();
    for (int i = 1; i < levelCount; ++i) {
        auto a = nav::nodes[i - 1], b = nav::nodes[i];
        QColor color = i < unlocked ? gold : QColor("#8495b5");
        p.setPen(QPen(color, 1.6, i < unlocked ? Qt::SolidLine : Qt::DashLine));
        p.drawLine(a, b);
        for (double k : {.33, .5, .67})
            star(p, a + (b - a) * k, k == .5 ? 10 : 5, color);
    }
    const char *names[] = {"月湖初光", "穹顶星轨", "极夜之巅"};
    int icons[] = {4, 5, 3};
    for (int i = 0; i < levelCount; ++i) {
        bool locked = i + 1 > unlocked, active = i + 1 == preview;
        const auto c = nav::nodes[i];
        glow(p, c + QPointF(0, 128), 188, QColor(1, 5, 27, 244));
        glow(p, c, 132, active ? QColor(255, 191, 74, 125) : QColor(30, 50, 118, 138));
        p.setBrush(QColor("#0f1b3e"));
        p.setPen(QPen(active ? gold : QColor("#899abe"), active ? 3 : 1));
        p.drawEllipse(c, 78, 78);
        if (active)
            orbit(p, c, 85, seconds);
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
             26, active ? light : white, "STZhongsong");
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
        overlay::frame(p, "游戏设置");
        btn(nav::row(0), sound.muted ? "音乐与音效      关" : "音乐与音效      开");
        btn(nav::row(1), profile.shake ? "连锁震屏         开" : "连锁震屏         关");
        btn(nav::row(2), profile.showFps ? "显示帧率         开" : "显示帧率         关");
        btn(nav::accept, "完成", true);
    } else if (panel == Panel::Pause) {
        overlay::frame(p, "游戏暂停");
        btn(nav::row(0), "继续游戏", true);
        btn(nav::row(1), "重新开始");
        btn(nav::row(2), "关卡选择");
        btn(nav::row(3), "返回主菜单");
    } else {
        const auto &s = anim.shown;
        bool win = s.result == Result::Win;
        overlay::frame(p, demo                  ? "演示完成"
                          : !win                ? "步数用尽"
                          : level == levelCount ? "全关通关"
                                                : "挑战成功");
        if (!demo && win)
            overlay::stars(p, {600, 311}, earnedStars(s, level), 23);
        else
            text(p, {310, 283, 580, 45}, demo ? "最后一步完成三轮连锁" : "本次挑战未达到目标分数", 22,
                 gold);
        text(p, {310, 347, 580, 56},
             QString("得分  %1 / %2       剩余  %3 步").arg(s.score).arg(s.target).arg(s.steps), 24);
        btn(nav::primary,
            demo                  ? "再次演示"
            : !win                ? "再试一次"
            : level == levelCount ? "回到关卡选择"
                                  : "下一关",
            true);
        btn(nav::retry, demo || !win ? "关卡选择" : "重玩本关");
        btn(nav::home, "主菜单");
#ifdef STAR_TEAM
        if (!demo)
            btn(nav::submit, (!win || submitted) ? "查看排行榜" : "提交成绩");
#endif
    }
}
} // namespace gems
