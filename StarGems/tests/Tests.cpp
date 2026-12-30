#include "../mock/MockGame.h"
#include "../ui/GameWindow.h"
#include "../ui/Layout.h"
#include "../dialogs/Overlay.h"
#include <QApplication>
#include "../dialogs/Ranking.h"
#include <QTemporaryDir>
#include <QPushButton>
#include <QLineEdit>
#include <QTableWidget>
#include <QStandardPaths>

#include <QMouseEvent>
#include <QFile>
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
        if (p.phase == Playback::Clear)
            CHECK(MockGame::matches(p.shown.board) == p.round().clear);
        if (p.phase == Playback::Rest && p.index + 1 == t.rounds.size() && !t.shuffled) {
            CHECK(p.shown.board == t.finalState.board);
            CHECK(p.shown.score == t.finalState.score);
        }
        p.advance(37);
    }
    CHECK(p.shown.board == t.finalState.board && p.shown.result == t.finalState.result);
}
static void games() {
    MockGame g(false, 48);
    int total = 0, wins = 0, losses = 0;
    for (int i = 0; i < 100; ++i) {
        auto s = g.start();
        while (s.result == Result::Playing) {
            CHECK(MockGame::matches(s.board).empty());
            auto h = g.hint();
            CHECK(h.has_value());
            CHECK(g.swap({0, 0}, {7, 7}).finalState.board == s.board);
            auto t = g.swap(h->first, h->second);
            CHECK(t.finalState.steps == s.steps - 1);
            int points = s.score, n = 0;
            for (auto &r : t.rounds)
                points += int(r.clear.size()) * 30 * (++n);
            CHECK(t.finalState.score == points);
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
static void rankingChecks() {
    QTemporaryDir temp;
    CHECK(temp.isValid());
    QString path = temp.filePath("scores.json");
    Ranking list;
    CHECK(list.load(path) && list.count == 0);
    CHECK(list.insert("   ", 8) == -1 && list.insert("A", -1) == -1);
    CHECK(list.insert("  甲  ", 90) == 1 && list.insert("乙", 90) == 2);
    for (int i = 0; i < 8; ++i)
        CHECK(list.insert("C", i) == 3);
    CHECK(list.count == 10 && list.insert("D", 0) == 0);
    CHECK(list.insert("E", 800) == 1 && list.count == 10);
    CHECK(list.save(path));
    Ranking copy;
    CHECK(copy.load(path) && copy.count == 10);
    CHECK(copy.rows[1].name == "甲" && copy.rows[2].name == "乙");
    QFile bad(path);
    CHECK(bad.open(QIODevice::WriteOnly));
    bad.write("[{}]");
    bad.close();
    CHECK(!copy.load(path) && copy.count == 10);
    CHECK(!copy.save(path + "/blocked.json"));
}

static void itemChecks() {
    MockGame game(false, 19);
    Turn t;
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c) {
            State start = game.start();
            CHECK(!game.useItem(Bomb, {-1, 0}, t));
            CHECK(game.useItem(Bomb, {r,c}, t));
            int height = (r == 0 || r == N-1) ? 2 : 3;
            int width = (c == 0 || c == N-1) ? 2 : 3;
            CHECK(int(t.rounds[0].clear.size()) == height * width);
            CHECK(t.rounds[0].points == 30 * height * width);
            CHECK(!game.useItem(Bomb, {r,c}, t));
            Playback p;
            p.reset(start);
            p.playItem(t);
            int guard = 0;
            while (p.busy()) {
                CHECK(++guard < 5000);
                if (p.phase == Playback::Rest && p.index + 1 == t.rounds.size() && !t.shuffled)
                    CHECK(p.shown.board == t.finalState.board);
                p.advance(37);
            }
            CHECK(p.shown.score == t.finalState.score && p.shown.steps == start.steps);
            CHECK(MockGame::matches(p.shown.board).empty());
        }
    MockGame fixed(true);
    fixed.start();
    for (int i = 0; i < ItemCount; ++i)
        CHECK(!fixed.useItem(Item(i), {0,0}, t));
}

class WindowTest {
  public:
    static void run() {
        using namespace layout;
        GameWindow w(std::make_unique<MockGame>(false, 133), true, true);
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
        for (auto name : {"tap", "swap", "back", "clear", "chain", "land", "win", "lose", "lake"})
            CHECK(QFile(QString(":/art/%1.wav").arg(name)).size() > 1000);
        CHECK(w.anim.shown.steps == 1);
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
        press(mode.center());
        cell(0, 0);
        cell(0, 1);
        CHECK(w.demo && w.anim.phase == Playback::Exchange && !w.selected.valid());
        bool hit[8]{};
        for (int n = 0; w.anim.busy(); ++n) {
            CHECK(n < 500 && !w.finished);
            hit[w.anim.phase] = true;
            if (w.anim.phase == Playback::Clear && w.anim.index == 2 && w.anim.progress() > .68 &&
                w.anim.progress() < .73)
                capture("combo");
            w.tick(16);
        }
        CHECK(hit[Playback::Clear] && hit[Playback::Spawn] && hit[Playback::Fall]);
        CHECK(w.finished && w.score == 630 && w.anim.shown.steps == 0 &&
              w.anim.shown.result == Result::Win);
        capture("result");
        press(overlay::accept.center());
        CHECK(!w.finished && w.anim.shown.board == initial.board);
        press(mode.center());
        CHECK(!w.demo && w.anim.shown.steps == 18);
        press(help.center());
        cell(0, 0);
        CHECK(w.rules && !w.selected.valid());
        capture("rules");
        press(overlay::accept.center());
        CHECK(!w.rules);
        cell(3, 3);
        capture("play");
        w.resize(980, 560);
        press(hint.center());
        CHECK(w.suggestion);
        auto [a, b] = *w.suggestion;
        press(center(a));
        press(center(b));
        drain();
        CHECK(w.anim.shown.score > 0 && w.anim.shown.steps == 17);
        press(mode.center());
        cell(4, 3);
        cell(3, 3);
        drain();
        CHECK(w.finished);
        // 演示只能查看榜单，不能提交。
        QTimer::singleShot(0, []() {
            QWidget *dlg = QApplication::activeModalWidget();
            CHECK(dlg && !dlg->findChild<QLineEdit *>("nickname"));
            dlg->close();
        });
        press(overlay::rank.center());
        CHECK(!w.submitted);
        press(overlay::back.center());
        CHECK(!w.demo);
        press(items[ExtraSteps].center());
        press(items[ExtraSteps].center());
        CHECK(w.anim.shown.steps == 21);
        press(items[Refresh].center());
        CHECK(w.anim.busy());
        press(items[Bomb].center());
        CHECK(!w.armed);
        drain();
        CHECK(w.anim.shown.steps == 21 && w.engine().hint());
        press(items[Bomb].center());
        press(items[Bomb].center());
        CHECK(!w.spent[Bomb] && !w.armed);
        press(items[Bomb].center());
        cell(0,0);
        drain();
        CHECK(w.spent[Bomb] && w.score >= 120 && w.anim.shown.steps == 21);
        w.restart();
        CHECK(!w.spent[Bomb] && !w.spent[Refresh] && !w.spent[ExtraSteps]);
        // 用正常交换走完胜负两种结局，所有成绩写入隔离的测试目录。
        bool win = false, lose = false;
        for (int n = 0; n < 100 && !(win && lose); ++n) {
            w.restart();
            for (int i = 0; !w.finished; ++i) {
                CHECK(i < 18);
                w.showHint();
                CHECK(w.suggestion);
                Pair move = *w.suggestion;
                w.click(move.first);
                w.click(move.second);
                drain();
            }
            if (w.anim.shown.result == Result::Win) {
                win = true;
                capture("win");
            } else {
                lose = true;
                capture("lose");
            }
        }
        CHECK(win && lose);
        QTimer::singleShot(0, []() {
            QWidget *dlg = QApplication::activeModalWidget();
            CHECK(dlg && dlg->findChild<QLineEdit *>("nickname"));
            dlg->close();
        });
        press(overlay::rankBox(false).center());
        CHECK(!w.submitted);
        QTimer::singleShot(0, []() {
            QWidget *dlg = QApplication::activeModalWidget();
            CHECK(dlg);
            QLineEdit *name = dlg->findChild<QLineEdit *>("nickname");
            QPushButton *submit = dlg->findChild<QPushButton *>("submit");
            QTableWidget *table = dlg->findChild<QTableWidget *>();
            CHECK(name && submit && table);
            submit->click();
            CHECK(table->rowCount() == 0);
            name->setText("测试玩家");
            CHECK(dlg->grab().save("submit.png"));
            submit->click();
            submit->click();
            CHECK(table->rowCount() == 1);
            dlg->close();
        });
        press(overlay::rankBox(false).center());
        CHECK(w.submitted);
        QTimer::singleShot(0, []() {
            QWidget *dlg = QApplication::activeModalWidget();
            CHECK(dlg && !dlg->findChild<QLineEdit *>("nickname"));
            CHECK(dlg->findChild<QTableWidget *>()->rowCount() == 1);
            CHECK(dlg->grab().save("rank.png"));
            dlg->close();
        });
        press(overlay::rankBox(false).center());
        press(overlay::retryBox(false,false).center());
        CHECK(!w.finished && !w.submitted && w.score == 0);
    }
};
} // namespace gems
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    QTemporaryDir isolated;
    CHECK(isolated.isValid());
    qputenv("GEM_SCORE_DIR", isolated.path().toUtf8());
    gems::rankingChecks();
    gems::itemChecks();
    gems::audioCheck();
    gems::games();
    gems::MockGame demo(true, 1);
    auto state = demo.start();
    auto pair = *demo.hint();
    auto turn = demo.swap(pair.first, pair.second);
    CHECK(turn.rounds.size() == 3);
    gems::replay(state, pair, turn);
    gems::WindowTest::run();
    std::puts("All checks passed");
}
