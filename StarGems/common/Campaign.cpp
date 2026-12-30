#include "Campaign.h"
#include "../mock/MockGame.h"
#include <stdexcept>
#ifdef STAR_TEAM
#include "final_pro.h"
#endif

namespace gems {
Level levelInfo(int level) {
    if (level < 1 || level > levelCount)
        throw std::out_of_range("level");
#ifdef STAR_TEAM
    GameData d;
    if (!loadLevel(level, d))
        throw std::logic_error("loadLevel failed");
    return {d.steps, d.targetScore};
#else
    static constexpr Level fallback[] = {{30, 1000}, {25, 1500}, {20, 2000}};
    return fallback[level - 1];
#endif
}

#ifdef STAR_TEAM
static_assert(Max == N && Kind == 6);
namespace {
class TeamGame final : public Game {
    State s;
    GameData data;
    int *rows[N]{};
    std::array<bool, ItemCount> used{};
    void synchronize() {
        s.steps = data.steps;
        s.score = data.score;
        s.target = data.targetScore;
        s.result = data.state == Win ? Result::Win : data.state == Lose ? Result::Lose : Result::Playing;
    }
    Turn collect() {
        synchronize();
        Turn turn;
        for (const auto &e : data.rounds) {
            Round r;
            r.points = e.scoreAdded;
            r.groups = e.groups;
            for (int i = 0; i < e.eliminateCount; ++i)
                r.clear.push_back({e.eliminated[i].row, e.eliminated[i].col});
            auto motion = [](const MoveEvent &m) {
                return Motion{{m.fromRow, m.fromCol}, {m.toRow, m.toCol}, m.type};
            };
            for (int i = 0; i < e.dropCount; ++i)
                r.fall.push_back(motion(e.dropped[i]));
            for (int i = 0; i < e.spawnCount; ++i)
                r.spawn.push_back(motion(e.spawned[i]));
            turn.rounds.push_back(std::move(r));
        }
        if (data.state == Playing && !HasMove(rows)) {
            InitGraph(rows);
            turn.shuffled = true;
        }
        turn.finalState = s;
        return turn;
    }

  public:
    State start(int level = 1) override {
        for (int i = 0; i < N; ++i)
            rows[i] = s.board[i].data();
        if (!resetGame(rows, level, data))
            throw std::out_of_range("resetGame");
        used = {};
        synchronize();
        return s;
    }
    Turn swap(Cell a, Cell b) override {
        if (!processMove(rows, a.r, a.c, b.r, b.c, data)) {
            synchronize();
            return {{}, s};
        }
        return collect();
    }
    std::optional<Pair> hint() const override {
        if (s.result != Result::Playing)
            return {};
        Board copy = s.board;
        int *test[N];
        for (int i = 0; i < N; ++i)
            test[i] = copy[i].data();
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c)
                for (Cell v : {Cell{r + 1, c}, Cell{r, c + 1}})
                    if (v.valid() && Swap(test, r, c, v.r, v.c))
                        return Pair{{r, c}, v};
        return {};
    }
    // D 的三个道具使用 B 的消除、补位和计分函数，保持关卡分值一致。
    bool useItem(Item item, Cell at, Turn &out) override {
        if (item < 0 || item >= ItemCount || used[item] || data.state != Playing)
            return false;
        data.rounds.clear();
        if (item == Bomb) {
            if (!at.valid())
                return false;
            bool mark[N][N]{};
            bool *ptr[N];
            for (int r = 0; r < N; ++r) {
                ptr[r] = mark[r];
                for (int c = 0; c < N; ++c)
                    mark[r][c] = std::abs(r - at.r) <= 1 && std::abs(c - at.c) <= 1;
            }
            int multiplier = 1, groups = 0;
            do {
                RoundEvent event{};
                event.groups = groups;
                event.combo = multiplier++;
                event.scoreAdded = calculate(rows, mark, event.combo);
                data.score += event.scoreAdded;
                eliminate(rows, mark, event);
                drop(rows, event);
                fill(rows, event);
                data.rounds.push_back(event);
            } while ((groups = FindGroups(rows, ptr)) > 0);
        } else if (item == ExtraSteps)
            data.steps += 3;
        else
            InitGraph(rows);
        used[item] = true;
        checkState(data);
        out = collect();
        out.shuffled = out.shuffled || item == Refresh;
        return true;
    }
};
} // namespace
#endif

std::unique_ptr<Game> makeGame() {
#ifdef STAR_TEAM
    return std::make_unique<TeamGame>();
#else
    return std::make_unique<MockGame>();
#endif
}
} // namespace gems
