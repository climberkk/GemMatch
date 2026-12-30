#include "GameWindow.h"
#include "Layout.h"
#include <QMouseEvent>
#include <QKeyEvent>
#ifdef STAR_TEAM
#include "Ranking.h"
#endif

namespace gems {
using namespace layout;
void GameWindow::save() {
    profile.save(prefs);
    if (prefs.status() != QSettings::NoError)
        toast("无法写入本地存档");
}

void GameWindow::enter(Page next) {
    page = next;
    panel = Panel::None;
    entrance = 0;
    selected = hover = {};
    suggestion.reset();
    armed = false;
    if (next != Page::Play) {
        demo = false;
        anim.reset({});
        effects = {};
        preview = profile.unlocked();
    }
    update();
}
void GameWindow::begin(int number, bool scripted) {
    if (number < 1 || number > profile.unlocked())
        return;
    demo = scripted;
    level = number;
    enter(Page::Play);
    restart();
}

void GameWindow::toggleSound() {
    sound.toggle();
    sound.start();
    profile.mute = sound.muted;
    save();
}
void GameWindow::openRank() {
#ifdef STAR_TEAM
    if (anim.busy() || (panel != Panel::None && panel != Panel::Result))
        return;
    armed = false;
    static_assert(Ranking::levels == levelCount);
    // 只有通关的正式对局可以提交，失败和演示只能查看。
    const bool eligible = panel == Panel::Result && !demo && !submitted && anim.shown.result == Result::Win;
    if (showRanking(this, level, eligible ? anim.shown.score : -1, player))
        submitted = true;
    clock.restart();
    update();
#endif
}
void GameWindow::useItem(Item item, Cell at) {
    if (demo || panel != Panel::None || anim.busy() || spent[item])
        return;
    selected = {};
    suggestion.reset();
    if (item == Bomb && !at.valid()) {
        armed = !armed;
        return;
    }
    armed = false;
    Turn t;
    if (!engine().useItem(item, at, t)) {
        toast("当前无法使用道具");
        return;
    }
    spent[item] = true;
    manualShuffle = item == Refresh;
    anim.playItem(std::move(t));
    if (anim.phase == Playback::Clear)
        transition(Playback::Idle);
    if (item == ExtraSteps)
        toast("剩余步数 +3");
}

void GameWindow::pressPanel() {
    if (panel == Panel::Rules || panel == Panel::Settings) {
        if (nav::accept.contains(mouse))
            panel = Panel::None;
        else if (panel == Panel::Settings) {
            if (nav::row(0).contains(mouse))
                toggleSound();
            if (nav::row(1).contains(mouse))
                profile.shake = !profile.shake;
            if (nav::row(2).contains(mouse))
                profile.showFps = !profile.showFps;
            save();
        }
    } else if (panel == Panel::Pause) {
        if (nav::row(0).contains(mouse))
            panel = Panel::None;
        else if (nav::row(1).contains(mouse))
            restart();
        else if (nav::row(2).contains(mouse))
            enter(Page::Map);
        else if (nav::row(3).contains(mouse))
            enter(Page::Home);
    } else if (panel == Panel::Result) {
        if (nav::primary.contains(mouse)) {
            if (demo || anim.shown.result == Result::Lose)
                restart();
            else if (level < levelCount)
                begin(level + 1);
            else
                enter(Page::Map);
        } else if (nav::retry.contains(mouse)) {
            if (demo || anim.shown.result == Result::Lose)
                enter(Page::Map);
            else
                restart();
        } else if (nav::home.contains(mouse))
            enter(Page::Home);
        else if (!demo && nav::submit.contains(mouse))
            openRank();
    }
}
void GameWindow::mousePressEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton)
        return;
    mouse = view().inverted().map(e->position());
    if (panel != Panel::None) {
        pressPanel();
        update();
        return;
    }
    if (page == Page::Home) {
        if (nav::start.contains(mouse))
            begin(profile.unlocked());
        else if (nav::map.contains(mouse))
            enter(Page::Map);
        else if (nav::demoButton.contains(mouse))
            begin(profile.unlocked(), true);
        else if (nav::rules.contains(mouse))
            panel = Panel::Rules;
        else if (nav::settings.contains(mouse))
            panel = Panel::Settings;
        else if (nav::quit.contains(mouse)) {
            close();
            return;
        }
#ifdef STAR_TEAM
        else if (nav::ranking.contains(mouse))
            openRank();
#endif
        else
            return;
        sound.play(Sound::Tap);
    } else if (page == Page::Map) {
        if (nav::back.contains(mouse))
            enter(Page::Home);
        else if (nav::begin.contains(mouse))
            begin(preview);
        else
            for (int i = 0; i < levelCount; ++i)
                if (nav::node(i).contains(mouse)) {
                    preview = i + 1;
                    sound.play(preview <= profile.unlocked() ? Sound::Tap : Sound::Back);
                }
    } else if (speaker.contains(mouse))
        toggleSound();
    else if (nav::pause.contains(mouse) || mode.contains(mouse))
        panel = Panel::Pause;
    else if (!anim.busy()) {
#ifdef STAR_TEAM
        if (!demo)
            for (int i = 0; i < ItemCount; ++i)
                if (nav::items[i].contains(mouse)) {
                    useItem(Item(i));
                    return;
                }
        if (nav::rankHud.contains(mouse)) {
            openRank();
            return;
        }
#endif
        if (help.contains(mouse)) {
            armed = false;
            panel = Panel::Rules;
        } else if (reset.contains(mouse))
            restart();
        else if (hint.contains(mouse))
            showHint();
        else
            click(cellAt(mouse));
    }
    update();
}
void GameWindow::mouseMoveEvent(QMouseEvent *e) {
    mouse = view().inverted().map(e->position());
    hover = cellAt(mouse);
    auto over = [&](const QRectF &r) { return r.contains(mouse); };
    bool hand = false;
    if (panel == Panel::Result) {
        hand = over(nav::primary) || over(nav::retry) || over(nav::home);
#ifdef STAR_TEAM
        hand = hand || (!demo && over(nav::submit));
#endif
    } else if (panel != Panel::None) {
        hand = panel != Panel::Pause && over(nav::accept);
        if (panel != Panel::Rules)
            for (int i = 0; i < (panel == Panel::Pause ? 4 : 3); ++i)
                hand = hand || over(nav::row(i));
    } else if (page == Page::Home) {
        hand = over(nav::start) || over(nav::map) || over(nav::demoButton) || over(nav::rules) ||
               over(nav::settings) || over(nav::quit);
#ifdef STAR_TEAM
        hand = hand || over(nav::ranking);
#endif
    } else if (page == Page::Map) {
        hand = over(nav::back) || (preview <= profile.unlocked() && over(nav::begin));
        for (int i = 0; i < levelCount; ++i)
            hand = hand || over(nav::node(i));
    } else {
        hand = over(speaker) || over(nav::pause) || over(mode) ||
               (!anim.busy() && (hover.valid() || over(help) || over(reset) || over(hint)));
#ifdef STAR_TEAM
        if (!anim.busy()) {
            hand = hand || over(nav::rankHud);
            for (int i = 0; i < ItemCount; ++i)
                hand = hand || (!demo && !spent[i] && over(nav::items[i]));
        }
#endif
    }
    setCursor(hand ? Qt::PointingHandCursor : Qt::ArrowCursor);
}
void GameWindow::leaveEvent(QEvent *) {
    mouse = {-1, -1};
    hover = {};
}
void GameWindow::keyPressEvent(QKeyEvent *e) {
    if (e->isAutoRepeat())
        return;
    int k = e->key();
    bool ok = k == Qt::Key_Return || k == Qt::Key_Enter, esc = k == Qt::Key_Escape;
    if (k == Qt::Key_M) {
        toggleSound();
        return;
    }
    if (k == Qt::Key_F3) {
        profile.showFps = !profile.showFps;
        save();
        return;
    }
    if (panel == Panel::Result) {
        if (ok) {
            mouse = nav::primary.center();
            pressPanel();
        } else if (esc)
            enter(Page::Map);
        else if (k == Qt::Key_R)
            restart();
        else if (k == Qt::Key_L)
            openRank();
        else if (k == Qt::Key_D)
            changeMode();
        return;
    }
    if (panel != Panel::None) {
        if (ok || esc || (k == Qt::Key_P && panel == Panel::Pause))
            panel = Panel::None;
        return;
    }
    if (page == Page::Play && (k == Qt::Key_P || esc)) {
        if (esc && (armed || selected.valid())) {
            armed = false;
            selected = {};
        } else
            panel = Panel::Pause;
        return;
    }
    if (anim.busy())
        return;
    if (k == Qt::Key_D) {
        if (page == Page::Play)
            changeMode();
        else
            begin(profile.unlocked(), true);
        return;
    }
    if (k == Qt::Key_L) {
        openRank();
        return;
    }
    if (k == Qt::Key_F1) {
        armed = false;
        panel = Panel::Rules;
        return;
    }
    if (page == Page::Home) {
        if (ok)
            begin(profile.unlocked());
        else if (k == Qt::Key_C)
            enter(Page::Map);
    } else if (page == Page::Map) {
        if (esc)
            enter(Page::Home);
        else if (ok)
            begin(preview);
        else if (k == Qt::Key_Left)
            preview = std::max(1, preview - 1);
        else if (k == Qt::Key_Right)
            preview = std::min(levelCount, preview + 1);
    } else if (k == Qt::Key_R)
        restart();
    else if (k == Qt::Key_H)
        showHint();
    else if (demo && k == Qt::Key_Space) {
        selected = {};
        if (auto p = engine().hint()) {
            click(p->first);
            click(p->second);
        }
    }
}
} // namespace gems
