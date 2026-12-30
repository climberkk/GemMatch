#include "GameWindow.h"
#include "Layout.h"
#include "Art.h"
#include "../dialogs/Overlay.h"
#include "../mock/MockGame.h"
#include <QKeyEvent>
#include <QMouseEvent>
#include <algorithm>

namespace gems {
using namespace layout;
GameWindow::GameWindow(std::unique_ptr<Game> game, bool isDemo, bool silent)
    : normal(std::move(game)), script(std::make_unique<MockGame>(true)), demo(isDemo) {
    setWindowTitle("山野伙伴 · Alpine Pals");
    setMouseTracking(true);
    setMinimumSize(750, 500);
    setAttribute(Qt::WA_OpaquePaintEvent);
    resize(1080, 720);
    loadArt();
    setWindowIcon(QIcon(stones[4]));
    profile.load(prefs);
    level = preview = profile.unlocked();
    sound.muted = silent || profile.mute;
    if (!sound.muted)
        sound.start();
    if (demo)
        begin(1, true);
    timer.setTimerType(Qt::PreciseTimer);
    connect(&timer, &QTimer::timeout, this, [this]() {
        int ms = int(std::clamp<qint64>(clock.restart(), 1, 64));
        if (!isMinimized())
            tick(ms);
    });
    clock.start();
    timer.start(16);
}

void GameWindow::restart() {
    panel = Panel::None;
    armed = submitted = manualShuffle = false;
    spent = {};
    selected = hover = {};
    effects = {};
    shake = messageTime = hintTime = 0;
    anim.reset(engine().start(level));
    score = anim.shown.score;
    suggestion = demo ? engine().hint() : std::nullopt;
    update();
}
void GameWindow::changeMode() {
    if (demo && page == Page::Play)
        begin(level);
    else
        begin(level, true);
}
void GameWindow::showHint() {
    armed = false;
    selected = {};
    suggestion = engine().hint();
    hintTime = 3.5;
    if (!suggestion)
        toast("当前没有提示");
}
void GameWindow::toast(QString s) {
    message = s;
    messageTime = 1.45;
}

void GameWindow::click(Cell cell) {
    if (anim.busy() || page != Page::Play || panel != Panel::None)
        return;
    if (armed) {
        if (cell.valid())
            useItem(Bomb, cell);
        return;
    }
    if (!cell.valid() || selected == cell) {
        selected = {};
        return;
    }
    if (!demo)
        suggestion.reset();
    if (!selected.valid() || std::abs(selected.r - cell.r) + std::abs(selected.c - cell.c) != 1) {
        selected = cell;
        sound.play(Sound::Tap);
        return;
    }
    Cell a = selected;
    selected = {};
    messageTime = 0;
    anim.play(a, cell, engine().swap(a, cell));
    sound.play(Sound::Swap);
}

// 每次进入新阶段只触发一次音效和粒子。结算必须等待最后一轮动画。
void GameWindow::transition(Playback::Phase previous) {
    using P = Playback;
    if (anim.phase == P::Return)
        sound.play(Sound::Back);
    if (anim.phase == P::Clear) {
        auto &round = anim.round();
        QPointF pos;
        for (Cell c : round.clear)
            pos += center(c);
        effects.score(pos / round.clear.size(), round.points, int(anim.index) + 1);
        sound.play(anim.index ? Sound::Chain : Sound::Clear);
    }
    if (previous == P::Clear || anim.phase == P::Rest)
        sound.play(Sound::Land);
    if (anim.phase == P::Idle) {
        if (previous == P::Return)
            toast(demo ? "请交换标记的两只小动物" : "未形成三连，步数不变");
        if (previous == P::Shuffle)
            toast(manualShuffle ? "棋盘已刷新" : "无可用交换，已重新排布");
        manualShuffle = false;
        if (anim.shown.result != Result::Playing) {
            score = anim.shown.score;
            panel = Panel::Result;
            if (!demo) {
                profile.record(level, anim.shown);
                save();
            }
            sound.play(anim.shown.result == Result::Win ? Sound::Win : Sound::Lose);
        }
    }
}
void GameWindow::tick(int ms) {
    double dt = ms * .001;
    entrance += dt;
    if (panel != Panel::Pause)
        seconds += dt;
    if (page != Page::Play || panel != Panel::None) {
        update();
        return;
    }
    effects.update(dt);
    shake = std::max(0., shake - dt);
    messageTime -= dt;
    if (!demo && (hintTime -= dt) <= 0)
        suggestion.reset();
    auto previous = anim.phase;
    double old = anim.progress();
    if (anim.advance(ms))
        transition(previous);
    if (previous == Playback::Clear && old < .42 && anim.progress() >= .42) {
        for (auto c : anim.round().clear)
            effects.burst(center(c), anim.shown.board[c.r][c.c]);
        if (profile.shake && (anim.round().clear.size() >= 4 || anim.index >= 2))
            shake = .2;
    }
    score += (anim.shown.score - score) * (1 - std::exp(-dt * 11));
    if (!anim.busy() || std::abs(score - anim.shown.score) < .5)
        score = anim.shown.score;
    update();
}

QTransform GameWindow::view() const {
    double k = std::min(width() / W, height() / H);
    QTransform m;
    m.translate((width() - W * k) * .5, (height() - H * k) * .5);
    m.scale(k, k);
    return m;
}

void GameWindow::drawBackdrop(QPainter &p) {
    // 缓存当前页面的实景与遮光层，逐帧只需绘制动画。
    const qreal dpr = devicePixelRatioF();
    const QSize pixels = size() * dpr;
    if (backdrop.size() != pixels || backdrop.devicePixelRatio() != dpr || backdropPage != page) {
        backdrop = QPixmap(pixels);
        backdrop.setDevicePixelRatio(dpr);
        backdropPage = page;
        backdrop.fill(QColor("#03091e"));
        QPainter bg(&backdrop);
        bg.setRenderHint(QPainter::SmoothPixmapTransform);
        const QSizeF cover = QSizeF(sky.size()).scaled(size(), Qt::KeepAspectRatioByExpanding);
        QRectF target(QPointF(), cover);
        target.moveCenter(QRectF(rect()).center());
        bg.drawPixmap(target, sky, QRectF(sky.rect()));
        // 菜单的标题在右侧，游戏的信息栏在左侧，尽量保留山峰和倒影。
        const QTransform layout = view();
        QLinearGradient shade(layout.map(QPointF(0, 0)), layout.map(QPointF(W, 0)));
        if (page == Page::Home) {
            shade.setColorAt(0, QColor(3, 10, 39, 65));
            shade.setColorAt(.37, QColor(3, 10, 39, 12));
            shade.setColorAt(.57, QColor(40, 26, 49, 62));
            shade.setColorAt(1, QColor(23, 24, 44, 99));
            QLinearGradient footer(layout.map(QPointF(0, 500)), layout.map(QPointF(0, H)));
            footer.setColorAt(0, Qt::transparent);
            footer.setColorAt(1, QColor(15, 19, 36, 164));
            bg.fillRect(rect(), footer);
        } else if (page == Page::Play) {
            shade.setColorAt(0, QColor(3, 10, 39, 125));
            shade.setColorAt(.28, QColor(3, 10, 39, 144));
            shade.setColorAt(.4, QColor(3, 10, 39, 54));
        } else {
            shade.setFinalStop(layout.map(QPointF(0, H)));
            shade.setColorAt(0, QColor(3, 10, 39, 166));
            shade.setColorAt(.16, QColor(3, 10, 39, 147));
            shade.setColorAt(.32, QColor(3, 10, 39, 52));
            shade.setColorAt(.75, QColor(3, 10, 39, 145));
        }
        bg.fillRect(rect(), shade);
    }
    p.drawPixmap(0, 0, backdrop);
}

void GameWindow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    drawBackdrop(p);
    p.setTransform(view());
    if (page == Page::Play)
        Effects::sky(p, seconds);
    if (page == Page::Home)
        drawMenu(p);
    else if (page == Page::Map)
        drawMap(p);
    else {
        drawHud(p);
        p.save();
        p.translate(shake * 19 * std::sin(seconds * 141), shake * 12 * std::cos(seconds * 167));
        drawBoard(p);
        effects.draw(p);
        p.restore();
    }
    if (panel != Panel::None)
        drawPanel(p);
    if (profile.showFps) {
        p.fillRect(QRectF(1075, 0, 125, 24), QColor(0, 5, 20, 220));
        art::text(p, {1075, 0, 125, 24}, QString("%1 FPS").arg(meter.fps, 0, 'f', 1), 16, art::white,
                  "Consolas", true);
    }
    p.end();
    meter.painted();
}
} // namespace gems
