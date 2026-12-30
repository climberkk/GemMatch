#include "MockGame.h"
#include "../common/Campaign.h"
#include <algorithm>
#include <cmath>
#ifdef STAR_TEAM
#include "A.h"
#endif

namespace gems {
namespace {
constexpr Pair demoMove{{3, 3}, {4, 3}};
constexpr Board demoBoard{{{1, 3, 5, 2, 1, 3, 4, 5},
                           {5, 2, 6, 3, 5, 1, 6, 2},
                           {1, 1, 3, 2, 6, 3, 3, 1},
                           {6, 4, 3, 1, 3, 4, 6, 4},
                           {1, 3, 1, 4, 1, 3, 5, 6},
                           {6, 6, 3, 6, 2, 1, 5, 2},
                           {3, 3, 5, 2, 2, 3, 4, 1},
                           {6, 2, 2, 3, 3, 1, 2, 4}}};

// 固定补位顺序便于复现。每轮消除位置与分数由棋盘实时计算。
const std::array<std::vector<int>, 3> fills{{{2, 3, 4}, {4, 6, 2}, {1, 1, 6, 5}}};
} // namespace

std::vector<Cell> MockGame::matches(const Board &b) {
    bool hit[N][N]{};
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c) {
            int k = b[r][c];
            if (!k)
                continue;
            if (c + 2 < N && k == b[r][c + 1] && k == b[r][c + 2])
                hit[r][c] = hit[r][c + 1] = hit[r][c + 2] = true;
            if (r + 2 < N && k == b[r + 1][c] && k == b[r + 2][c])
                hit[r][c] = hit[r + 1][c] = hit[r + 2][c] = true;
        }
    std::vector<Cell> out;
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (hit[r][c])
                out.push_back({r, c});
    return out;
}

std::optional<Pair> MockGame::hint() const {
    if (s.result != Result::Playing)
        return {};
    if (fixed)
        return demoMove;
    Board b = s.board;
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c) {
            for (Cell v : {Cell{r + 1, c}, Cell{r, c + 1}}) {
                if (!v.valid())
                    continue;
                std::swap(b[r][c], b[v.r][v.c]);
                if (!matches(b).empty())
                    return Pair{{r, c}, v};
                std::swap(b[r][c], b[v.r][v.c]);
            }
        }
    return {};
}

void MockGame::newBoard() {
    auto &b = s.board;
    do {
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c) {
                int &k = b[r][c];
                do
                    k = gem();
                while ((r > 1 && b[r - 1][c] == k && b[r - 2][c] == k) ||
                       (c > 1 && b[r][c - 1] == k && b[r][c - 2] == k));
            }
    } while (!hint());
}

State MockGame::start(int level) {
    s = State{};
    if (fixed) {
        s.board = demoBoard;
        s.steps = 1;
        s.target = 3 * baseScore[1] + 2 * 3 * baseScore[3] + 3 * 4 * baseScore[6];
    } else {
        const auto spec = levelInfo(level);
        s.steps = spec.steps;
        s.target = spec.target;
        newBoard();
    }
    return s;
}

Turn MockGame::swap(Cell a, Cell b) {
    Turn t{{}, s};
    if (s.result != Result::Playing || !a.valid() || !b.valid() ||
        std::abs(a.r - b.r) + std::abs(a.c - b.c) != 1)
        return t;
    if (fixed && Pair{a, b} != demoMove && Pair{b, a} != demoMove)
        return t;
    auto &board = s.board;
    std::swap(board[a.r][a.c], board[b.r][b.c]);
    for (int i = 0;; ++i) {
        Round round;
#ifdef STAR_TEAM
        if (fixed) {
            int *rows[N];
            bool marked[N][N]{}, *mask[N];
            for (int r = 0; r < N; ++r) {
                rows[r] = board[r].data();
                mask[r] = marked[r];
            }
            round.groups = FindGroups(rows, mask);
            for (int r = 0; r < N; ++r)
                for (int c = 0; c < N; ++c)
                    if (marked[r][c])
                        round.clear.push_back({r, c});
        } else
#endif
            round.clear = matches(board);
        if (round.clear.empty())
            break;
        for (auto p : round.clear)
            round.points += baseScore[board[p.r][p.c]] * (i + 1);
        s.score += round.points;
        for (auto p : round.clear)
            board[p.r][p.c] = 0;
        int next = 0;
        for (int c = 0; c < N; ++c) {
            int dest = N - 1;
            for (int r = N - 1; r >= 0; --r) {
                if (board[r][c] == 0)
                    continue;
                if (r != dest) {
                    round.fall.push_back({{r, c}, {dest, c}, board[r][c]});
                    board[dest][c] = board[r][c];
                    board[r][c] = 0;
                }
                --dest;
            }
            for (int r = dest; r >= 0; --r) {
                int k = fixed && i < int(fills.size()) ? fills[i].at(next++) : gem();
                board[r][c] = k;
                round.spawn.push_back({{r - dest - 1, c}, {r, c}, k});
            }
        }
        t.rounds.push_back(std::move(round));
    }
    if (t.rounds.empty()) {
        s = t.finalState;
        if (!fixed && --s.steps == 0) s.result = Result::Lose;
        t.finalState = s;
        return t;
    }
    --s.steps;
    if (s.score >= s.target)
        s.result = Result::Win;
    else if (!s.steps)
        s.result = Result::Lose;
    else if (!hint()) {
        newBoard();
        t.shuffled = true;
    }
    t.finalState = s;
    return t;
}
} // namespace gems
