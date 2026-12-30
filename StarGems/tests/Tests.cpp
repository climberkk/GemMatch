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
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include "Ranking.h"
#include "../team-sources/final_pro.h"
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
                value += baseScore[p.shown.board[c.r][c.c]];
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
    size_t longest = 0;
    for (int i = 0; i < 100; ++i) {
        auto s = g.start(1 + i % 3);
        while (s.result == Result::Playing) {
            CHECK(MockGame::matches(s.board).empty());
            auto h = g.hint();
            CHECK(h.has_value());
            CHECK(g.swap({0, 0}, {7, 7}).finalState.board == s.board);
            auto t = g.swap(h->first, h->second);
            CHECK(t.finalState.steps == s.steps - 1);

            longest = std::max(longest, t.rounds.size());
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
    std::printf("Longest chain checked: %zu rounds\n", longest);
    std::printf("%d turns, %d wins, %d losses\n", total, wins, losses);
}
#ifdef STAR_TEAM
static void boardChecks() {
    std::srand(2026);
    Board board{};
    int *rows[N];
    for (int i = 0; i < N; ++i)
        rows[i] = board[i].data();
    for (int sample = 0; sample < 256; ++sample) {
        InitGraph(rows);
        Board original = board;
        CHECK(MockGame::matches(board).empty());
        int counts[Kind + 1]{};
        for (auto &line : board)
            for (int k : line) {
                CHECK(k >= 1 && k <= Kind);
                ++counts[k];
            }
        for (int k = 1; k <= Kind; ++k)
            CHECK(counts[k] >= 6 && counts[k] <= MaxPerKind);
        bool any = false;
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c)
                for (Cell v : {Cell{r+1,c}, Cell{r,c+1}}) {
                    if (!v.valid())
                        continue;
                    Board after = original;
                    std::swap(after[r][c], after[v.r][v.c]);
                    bool expected = !MockGame::matches(after).empty();
                    CHECK(Swap(rows, r, c, v.r, v.c) == expected);
                    CHECK(board == (expected ? after : original));
                    board = original;
                    any |= expected;
                }
        CHECK(any && HasMove(rows) && board == original);
    }
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            board[r][c] = 1 + (r + c) % Kind;
    auto dead = board;
    CHECK(!HasMove(rows) && board == dead);

    // 8 格列共 256 种空位分布。校验落位顺序、动画事件和补位上限。
    for (int bits = 0; bits < (1 << N); ++bits) {
        board = {};
        std::vector<int> sequence;
        for (int r = 0; r < N; ++r)
            if (bits & (1 << r)) {
                board[r][3] = 1 + r % Kind;
                sequence.push_back(board[r][3]);
            }
        Board replayed = board;
        RoundEvent e{};
        drop(rows, e);
        for (int j = 0; j < e.dropCount; ++j) {
            auto m = e.dropped[j];
            CHECK(m.fromCol == 3 && m.toCol == 3 && m.fromRow < m.toRow);
            CHECK(replayed[m.fromRow][3] == m.type && !replayed[m.toRow][3]);
            replayed[m.toRow][3] = m.type;
            replayed[m.fromRow][3] = 0;
        }
        CHECK(replayed == board);
        int first = N - int(sequence.size());
        for (int r = 0; r < N; ++r)
            CHECK(board[r][3] == (r < first ? 0 : sequence[r-first]));
        fill(rows, e);
        CHECK(e.spawnCount == N * N - int(sequence.size()));
        int counts[Kind + 1]{};
        for (auto &line : board)
            for (int k : line)
                CHECK(k >= 1 && k <= Kind && ++counts[k] <= MaxPerKind);
    }
    std::puts("28672 swap comparisons, dead board and 256 drop patterns passed.");
}

static void teamChecks(const QString &dir) {
    boardChecks();
    Board board{};
    int *rows[N];
    bool mark[N][N]{};
    bool *mask[N];
    for (int i = 0; i < N; ++i) {
        rows[i] = board[i].data();
        mask[i] = mark[i];
    }
    // T、L、十字与相邻的异色三连应各自独立，交点只计一次。
    for (Cell p : {Cell{0,0}, {0,1}, {0,2}, {1,1}, {2,1},
                   {0,5}, {1,5}, {2,5}, {2,6}, {2,7},
                   {4,2}, {5,2}, {6,2}, {5,1}, {5,3}})
        board[p.r][p.c] = 1;
    for (int i = 0; i < 3; ++i)
        board[7][i] = 2;
    CHECK(FindGroups(rows, mask) == 4);
    int count = 0;
    for (auto &line : mark)
        for (bool hit : line)
            count += hit;
    CHECK(count == 18);
    board = {};
    CHECK(FindGroups(rows, mask) == 0 && !mask[0][0]);

    auto game = makeGame();
    State state;
    for (int i = 0; i < 10; ++i) {
        state = game->start(1);
        CHECK(state.score == 0 && state.steps == levels[0].steps && game->hint());
    }
    // 相同的无效交换可重复，直到仅剩最后一步。
    Pair miss{};
    bool found = false;
    for (int r = 0; r < N && !found; ++r)
        for (int c = 1; c < N; ++c) {
            auto copy = state.board;
            std::swap(copy[r][c-1], copy[r][c]);
            if (MockGame::matches(copy).empty()) {
                miss = {{r,c-1},{r,c}};
                found = true;
                break;
            }
        }
    CHECK(found);
    for (int n = state.steps - 1; n >= 1; --n) {
        state = game->swap(miss.first, miss.second).finalState;
        CHECK(state.steps == n && state.result == Result::Playing);
    }
    Turn item;
    CHECK(game->useItem(Bomb, {0,0}, item));
    CHECK(item.finalState.steps == 1 && !item.rounds.empty() && item.rounds.front().clear.size() == 4);
    CHECK(!game->useItem(Bomb, {0,0}, item));
    GameData data;
    data.steps = 0;
    data.score = data.targetScore;
    checkState(data);
    CHECK(data.state == Win);

    Ranking list;
    CHECK(list.insert("A", 1200, 3) == 1);
    CHECK(list.insert("B", 1200, 5) == 1);
    CHECK(list.insert("C", 1200, 5) == 2);
    CHECK(list.insert(" ", 1234, 1) == -1);
    for (int i = 0; i < 7; ++i)
        CHECK(list.insert("D", 1100, 2) == 4 + i);
    CHECK(list.insert("E", 1050, 20) == 0);
    CHECK(list.insert("F", 1250, 0) == 1 && list.count == 10);
    QString path = dir + "/test.json";
    CHECK(list.save(path));
    Ranking copy;
    CHECK(copy.load(path) && copy.count == 10 && copy.rows[1].name == "B" && copy.rows[1].steps == 5);
    QFile bad(path);
    CHECK(bad.open(QIODevice::WriteOnly));
    bad.write("[{");
    bad.close();
    CHECK(!copy.load(path) && copy.count == 10);
    QFile old(dir + "/scores.json");
    CHECK(old.open(QIODevice::WriteOnly));
    old.write(R"([{"name":"Old","score":900}])");
    old.close();
    CHECK(copy.load(old.fileName(), true) && copy.rows[0].score == 900);
    CHECK(old.copy(dir + "/scores-level1.json"));
}
#endif

class WindowTest {
  public:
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
        CHECK(w.panel == Panel::Result && w.score == 330 && w.anim.shown.steps == 0 &&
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
#ifdef STAR_TEAM
        auto checkBoard = [&](bool canSubmit) {
            bool visited = false;
            QTimer::singleShot(50, [&]() {
                auto dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                CHECK(dlg);
                auto submit = dlg->findChild<QPushButton *>("submit");
                CHECK(bool(submit) == canSubmit);
                auto boards = dlg->findChild<QComboBox *>();
                auto table = dlg->findChild<QTableWidget *>();
                CHECK(boards && table && boards->currentData().toInt() == 1);
                if (submit) {
                    dlg->findChild<QLineEdit *>("nickname")->setText("Test");
                    submit->click();
                    CHECK(table->rowCount() == 1);
                    CHECK(table->item(0, 3)->text().toInt() == w.anim.shown.steps);
                }
                boards->setCurrentIndex(1);
                CHECK(table->rowCount() == 0);
                boards->setCurrentIndex(levelCount);
                CHECK(table->rowCount() == 1 && table->item(0, 1)->text() == "Old");
                boards->setCurrentIndex(boards->findData(-1));
                CHECK(boards->currentData().toInt() == -1 && table->isColumnHidden(3));
                CHECK(table->rowCount() == 1 && table->item(0, 1)->text() == "Old");
                visited = true;
                dlg->reject();
            });
            press(nav::submit.center());
            CHECK(visited);
        };
        checkBoard(false);
#endif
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
#ifdef STAR_TEAM
            if (number == 1) {
                checkBoard(true);
                CHECK(w.submitted);
                checkBoard(false);
            }
#endif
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
#ifdef STAR_TEAM
    CHECK(qputenv("GEM_SCORE_DIR", temp.path().toUtf8()));
    gems::teamChecks(temp.path());
#endif
    gems::audioCheck();
    gems::games();
    gems::MockGame demo(true, 1);
    auto state = demo.start();
    auto pair = *demo.hint();
    auto turn = demo.swap(pair.first, pair.second);
    CHECK(turn.rounds.size() == 3);
    CHECK(turn.rounds[0].points == 30 && turn.rounds[1].points == 60 && turn.rounds[2].points == 240);
    CHECK(gems::MockGame::matches(turn.finalState.board).empty());
#ifdef STAR_TEAM
    for (const auto &round : turn.rounds)
        CHECK(round.groups == 1);
#endif
    gems::replay(state, pair, turn);
    gems::WindowTest::run();
    std::puts("All checks passed");
}
