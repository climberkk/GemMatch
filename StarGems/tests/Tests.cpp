#include "../mock/MockGame.h"
#include "../ui/GameWindow.h"
#include "../ui/Layout.h"
#include "../dialogs/Overlay.h"
#include <QApplication>
#include <QMouseEvent>
#include <QFile>
#include <QTemporaryDir>
#include <QKeyEvent>
#ifdef STAR_TEAM
#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QTabBar>
#include <QTableWidget>
#include "Ranking.h"
#endif
#include <QFontDatabase>
#include <QThread>
#include <QMediaDevices>
#include <QAudioDevice>
#include <cstdio>
#include <cstdlib>

#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::fprintf(stderr, "FAILED at line %d: %s\n", __LINE__, #x);                              \
            std::exit(1);                                                                               \
        }                                                                                               \
    } while (false)

namespace gems {
static void audioCheck() {
    if (QMediaDevices::defaultAudioOutput().isNull()) {
        std::puts("No default audio output. Audio playback unavailable.");
        return;
    }
    QSoundEffect fx;
    fx.setMuted(true);
    fx.setSource(QUrl("qrc:/art/lake.wav"));
    QElapsedTimer clock;
    clock.start();
    while (fx.status() != QSoundEffect::Ready && clock.elapsed() < 5000) {
        QApplication::processEvents();
        QThread::msleep(10);
    }
    CHECK(fx.status() == QSoundEffect::Ready);
    std::puts("Music decoded successfully.");
}
static void replay(State before, Pair move, const Turn &t) {
    Playback p;
    p.reset(before);
    p.play(move.first, move.second, t);
    int guard = 0;
    while (p.busy()) {
        CHECK(++guard < 5000);
        CHECK(p.shown.result == Result::Playing);
        if (p.phase == Playback::Clear) {
            CHECK(MockGame::matches(p.shown.board) == p.round().clear);
            int value = 0;
            for (auto c : p.round().clear)
                value += before.target == 630 ? 30 : baseScore[p.shown.board[c.r][c.c]];
            CHECK(p.round().points == value * int(p.index + 1));
        }
        if (p.phase == Playback::Rest && p.index + 1 == t.rounds.size() && !t.shuffled) {
            CHECK(p.shown.board == t.finalState.board);
            CHECK(p.shown.score == t.finalState.score);
        }
        p.advance(37);
    }
    CHECK(p.shown.board == t.finalState.board && p.shown.result == t.finalState.result);
}
static void games() {
    std::srand(48);
    auto game = makeGame();
    auto &g = *game;
    int total = 0, wins = 0, losses = 0;
    for (int i = 0; i < 100; ++i) {
        auto s = g.start(1 + i % 3);
        while (s.result == Result::Playing) {
            CHECK(MockGame::matches(s.board).empty());
            auto h = g.hint();
            CHECK(h.has_value());
            CHECK(g.swap({0, 0}, {7, 7}).finalState.board == s.board);
            auto t = g.swap(h->first, h->second);
            CHECK(t.finalState.steps == s.steps - 1);

            replay(s, *h, t);
            s = t.finalState;
            ++total;
        }
        if (s.result == Result::Win) {
            CHECK(s.score >= s.target);
            ++wins;
        } else {
            CHECK(s.steps == 0 && s.score < s.target);
            ++losses;
        }
    }
    CHECK(wins > 0 && losses > 0);
    std::printf("%d turns, %d wins, %d losses\n", total, wins, losses);
}
class WindowTest {
  public:
#ifdef STAR_TEAM
    // 三关榜单互不影响，失败局和演示不能提交，每局只能提交一次。
    static void ranking() {
        QTemporaryDir dir;
        CHECK(dir.isValid());
        qputenv("GEM_SCORE_DIR", dir.path().toUtf8());
        GameWindow w(makeGame(), false, true);
        w.timer.stop();
        auto open = [&](int level, Result result, int score, bool demo, auto inspect) {
            w.begin(1, demo);
            w.level = level;
            w.anim.shown.result = result;
            w.anim.shown.score = score;
            w.panel = Panel::Result;
            bool seen = false;
            QTimer::singleShot(0, [&]() {
                auto dlg = QApplication::activeModalWidget();
                CHECK(dlg);
                inspect(dlg);
                seen = true;
                dlg->close();
            });
            w.openRank();
            CHECK(seen);
        };
        auto rows = [](QWidget *d) { return d->findChild<QTableWidget *>("scores")->rowCount(); };
        auto form = [](QWidget *d) { return d->findChild<QLineEdit *>("nickname")->isVisible(); };
        auto tabs = [](QWidget *d) { return d->findChild<QTabBar *>("levels"); };
        open(3, Result::Lose, 1950, false, [&](QWidget *d) {
            CHECK(!form(d) && rows(d) == 0 && tabs(d)->currentIndex() == 2);
        });
        CHECK(!w.submitted);
        open(1, Result::Win, 630, true, [&](QWidget *d) { CHECK(!form(d)); });
        open(1, Result::Win, 1010, false, [&](QWidget *d) {
            auto submit = d->findChild<QPushButton *>("submit");
            CHECK(form(d));
            submit->click();
            CHECK(rows(d) == 0); // 空昵称
            tabs(d)->setCurrentIndex(1);
            CHECK(!form(d));
            tabs(d)->setCurrentIndex(0);
            CHECK(form(d));
            d->findChild<QLineEdit *>("nickname")->setText("甲");
            submit->click();
            submit->click();
            CHECK(rows(d) == 1 && !form(d));
        });
        CHECK(w.submitted);
        open(3, Result::Win, 2040, false, [&](QWidget *d) {
            CHECK(form(d) && rows(d) == 0);
            d->findChild<QPushButton *>("submit")->click();
            CHECK(rows(d) == 1);
            auto table = d->findChild<QTableWidget *>("scores");
            auto subtitle = d->findChild<QWidget *>("subtitle");
            CHECK(table->y() - subtitle->geometry().bottom() < 30); // 提交后不留空白
            CHECK(d->grab().save("ranking.png"));
            tabs(d)->setCurrentIndex(0);
            CHECK(rows(d) == 1 && d->findChild<QTableWidget *>("scores")->item(0, 2)->text() == "1010");
            tabs(d)->setCurrentIndex(1);
            CHECK(rows(d) == 0);
        });
        QFile bad(dir.filePath("scores-level2.json"));
        CHECK(bad.open(QIODevice::WriteOnly) && bad.write("[{}]") == 4);
        bad.close();
        open(2, Result::Win, 1600, false, [&](QWidget *d) { CHECK(!form(d)); });
        CHECK(!w.submitted && QFile(bad.fileName()).size() == 4);
        std::puts("Ranking checks passed.");
    }
#endif
    static void run() {
        using namespace layout;
        GameWindow w(makeGame(), false, true);
        w.timer.stop();
        w.setAttribute(Qt::WA_DontShowOnScreen);
        w.resize(1200, 800);
        w.show();
        QApplication::processEvents();
#ifdef Q_OS_WIN
        CHECK(QFontDatabase::families().size() > 1);
#endif
        auto press = [&](QPointF pt) {
            QPointF pos = w.view().map(pt);
            QMouseEvent ev(QEvent::MouseButtonPress, pos, pos, pos, Qt::LeftButton, Qt::LeftButton,
                           Qt::NoModifier);
            QApplication::sendEvent(&w, &ev);
        };
        auto cell = [&](int r, int c) { press(center({r, c})); };
        auto drain = [&]() {
            int n = 0;
            while (w.anim.busy()) {
                w.tick(16);
                CHECK(++n < 1000);
            }
        };
        auto capture = [&](QString name) { CHECK(w.grab().save(name + ".png")); };
        for (int i = 1; i <= 6; ++i)
            CHECK(!w.stones[i].isNull());
        CHECK(!w.sky.isNull());
        CHECK(w.sky.width() == 2560); // 验证 JPEG 插件实际解码了实景背景。
        for (auto name : {"tap", "swap", "back", "clear", "chain", "land", "win", "lose", "lake"})
            CHECK(QFile(QString(":/art/%1.wav").arg(name)).size() > 1000);
        CHECK(w.page == Page::Home);
        auto key = [&](int k) {
            QKeyEvent evt(QEvent::KeyPress, k, Qt::NoModifier);
            QApplication::sendEvent(&w, &evt);
        };
        w.tick(720);
        capture("home");
        press(nav::settings.center());
        press(nav::row(1).center());
        CHECK(!w.profile.shake);
        press(nav::row(2).center());
        CHECK(w.profile.showFps);
        capture("settings");
        key(Qt::Key_F3);
        press(nav::row(1).center());
        press(nav::accept.center());
        press(nav::map.center());
        CHECK(w.page == Page::Map);
        capture("map");
        press(nav::node(2).center());
        press(nav::begin.center());
        key(Qt::Key_Return);
        CHECK(w.page == Page::Map && w.preview == 3);
        press(nav::back.center());
        press(nav::demoButton.center());
        CHECK(w.demo && w.anim.shown.steps == 1);
        auto initial = w.anim.shown;
        cell(0, 0);
        cell(0, 0);
        CHECK(!w.selected.valid());
        cell(0, 0);
        cell(3, 3);
        CHECK((w.selected == Cell{3, 3}));
        cell(3, 4);
        drain();
        CHECK(w.anim.shown.board == initial.board && w.anim.shown.steps == 1 && w.score == 0);
        press(reset.center());
        cell(3, 3);
        capture("demo");
        cell(4, 3);
        CHECK(w.anim.phase == Playback::Exchange);
        press(reset.center());
        w.tick(80);
        press(mode.center());
        CHECK(w.panel == Panel::Pause);
        auto u = w.anim.progress();
        w.tick(500);
        CHECK(u == w.anim.progress());
        capture("pause");
        press(nav::row(0).center());
        cell(0, 0);
        cell(0, 1);
        CHECK(w.demo && w.anim.phase == Playback::Exchange && !w.selected.valid());
        bool hit[8]{};
        for (int n = 0; w.anim.busy(); ++n) {
            CHECK(n < 500 && w.panel != Panel::Result);
            hit[w.anim.phase] = true;
            if (w.anim.phase == Playback::Clear && w.anim.index == 2 && w.anim.progress() > .68 &&
                w.anim.progress() < .73)
                capture("combo");
            w.tick(16);
        }
        CHECK(hit[Playback::Clear] && hit[Playback::Spawn] && hit[Playback::Fall]);
        CHECK(w.panel == Panel::Result && w.score == 630 && w.anim.shown.steps == 0 &&
              w.anim.shown.result == Result::Win);
        capture("result");
        CHECK(w.profile.unlocked() == 1 && w.profile.best[0] == 0);
        press(nav::primary.center());
        CHECK(w.panel == Panel::None && w.anim.shown.board == initial.board);
        press(mode.center());
        press(nav::row(3).center());
        press(nav::start.center());
        CHECK(!w.demo && w.anim.shown.steps == 30);
        // 非相邻只切换选中。寻找一次不会三连的相邻交换，重复直到耗尽步数。
        cell(0,0); cell(7,7); cell(7,7);
        CHECK(!w.anim.busy() && w.anim.shown.steps==30);
        auto stable=w.anim.shown.board;
        int row=-1, col=-1;
        for(int i=0;i<N && row<0;i++) for(int j=0;j<N-1;j++){
            auto copy=stable;
            std::swap(copy[i][j],copy[i][j+1]);
            if (MockGame::matches(copy).empty() && copy!=stable) {row=i;col=j;break;}
        }
        CHECK(row>=0);
        for(int left=29;left>=0;--left){
            cell(row,col);cell(row,col+1);
            w.tick(235);
            CHECK(w.anim.phase==Playback::Return && w.anim.shown.steps==left && w.panel==Panel::None);
            drain();
            CHECK(w.anim.shown.steps==left && w.anim.shown.board==stable && w.anim.shown.score==0);
            if(left==29) capture("miss");
        }
        CHECK(w.panel==Panel::Result && w.anim.shown.result==Result::Lose);
        capture("miss_end");
        press(nav::primary.center());
        CHECK(w.panel==Panel::None && w.anim.shown.steps==30);
        press(help.center());
        cell(0, 0);
        CHECK(w.panel == Panel::Rules && !w.selected.valid());
        capture("rules");
        press(nav::accept.center());
        cell(3, 3);
        capture("play");
        w.resize(980, 560);
        press(hint.center());
        CHECK(w.suggestion);
        auto [a, b] = *w.suggestion;
        press(center(a));
        press(center(b));
        drain();
        CHECK(w.anim.shown.score > 0 && w.anim.shown.steps == 29);
#ifdef STAR_TEAM
        press(nav::items[ExtraSteps].center());
        press(nav::items[ExtraSteps].center());
        CHECK(w.anim.shown.steps == 32);
        press(nav::items[Refresh].center());
        drain();
        CHECK(w.spent[Refresh] && w.anim.shown.steps == 32);
        press(nav::items[Bomb].center());
        cell(0, 0);
        CHECK(w.anim.round().clear.size() == 4);
        drain();
        CHECK(w.spent[Bomb] && w.anim.shown.steps == 32);
        bool opened = false;
        QTimer::singleShot(100, [&]() {
            auto dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (dlg) {
                opened = true;
                dlg->reject();
            }
        });
        press(nav::rankHud.center());
        CHECK(opened);
#endif
        w.resize(1200, 800);
        key(Qt::Key_R);
        CHECK(!w.spent[Bomb] && w.anim.shown.steps == 30);
        bool sawLoss = false;
        for (int number = 1; number <= levelCount; ++number) {
            int attempts = 0;
            do {
                CHECK(++attempts < 40);
                CHECK(w.level == number && w.panel == Panel::None);
                CHECK(w.anim.shown.steps == levelInfo(number).steps &&
                      w.anim.shown.target == levelInfo(number).target);
                while (w.panel != Panel::Result) {
                    auto advice = w.engine().hint();
                    CHECK(advice);
                    press(center(advice->first));
                    press(center(advice->second));
                    drain();
                }
                if (w.anim.shown.result == Result::Win)
                    break;
                CHECK(w.profile.unlocked() == number);
                if (!sawLoss)
                    capture("lose");
                sawLoss = true;
                press(nav::primary.center());
            } while (true);
            CHECK(w.profile.unlocked() == std::min(3, number + 1));
            if (number == 1)
                capture("win");
            if (number == 3)
                capture("final");
            press(nav::primary.center());
        }
        CHECK(w.page == Page::Map);
        capture("completed");
        Profile restored;
        restored.load(w.prefs);
        CHECK(restored.stars == w.profile.stars && restored.best == w.profile.best &&
              restored.stars[2] > 0);
        auto before = restored;
        State low;
        low.result = Result::Lose;
        restored.record(1, low);
        CHECK(restored.best == before.best && restored.stars == before.stars);
        State star;
        star.result = Result::Win;
        star.steps = 2;
        CHECK(earnedStars(star, 1) == 1);
        star.steps = 3;
        CHECK(earnedStars(star, 1) == 2);
        star.steps = 9;
        CHECK(earnedStars(star, 1) == 3);
        std::puts("Menu, locks, pause, transitions and progress passed.");
    }
};
} // namespace gems
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QTemporaryDir temp;
    CHECK(temp.isValid());
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temp.path());
    gems::audioCheck();
    gems::games();
    gems::MockGame demo(true, 1);
    auto state = demo.start();
    auto pair = *demo.hint();
    auto turn = demo.swap(pair.first, pair.second);
    CHECK(turn.rounds.size() == 3);
    gems::replay(state, pair, turn);
#ifdef STAR_TEAM
    gems::WindowTest::ranking();
#endif
    gems::WindowTest::run();
    std::puts("All checks passed");
}
