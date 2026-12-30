#include "../common/Campaign.h"
#include "../mock/MockGame.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <stdexcept>
using namespace gems;
// 仅使用当前棋盘信息，不预知补位。贪心策略按首轮可见分数择优。
static Pair choose(Board board, bool greedy, std::mt19937 &gen) {
    int best = -1;
    std::vector<Pair> candidates;
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
            for (Cell to : {Cell{r + 1, c}, Cell{r, c + 1}}) {
                if (!to.valid())
                    continue;
                std::swap(board[r][c], board[to.r][to.c]);
                int value = 0;
                for (auto x : MockGame::matches(board))
                    value += baseScore[board[x.r][x.c]];
                std::swap(board[r][c], board[to.r][to.c]);
                if (!value)
                    continue;
                if (!greedy)
                    value = 1;
                if (value > best) {
                    best = value;
                    candidates.clear();
                }
                if (best == value)
                    candidates.push_back({{r, c}, to});
            }
    if (candidates.empty())
        throw std::logic_error("dead board");
    return candidates[std::uniform_int_distribution<int>(0, int(candidates.size()) - 1)(gen)];
}
int main() {
#ifndef STAR_TEAM
    std::fprintf(stderr, "Use -DSTAR_TEAM=ON to measure the team's backend.\n");
    return 2;
#else
    std::puts("level,strategy,seed,win,score,moves,chains");
    for (int level = 1; level <= levelCount; level++)
        for (bool greedy : {false, true})
            for (unsigned i = 1; i <= 500; i++) {
                unsigned seed = 10000 * level + i;
                std::srand(seed);
                std::mt19937 gen(seed);
                auto g = makeGame();
                State s = g->start(level);
                int moves = 0, chains = 0;
                while (s.result == Result::Playing) {
                    auto [a, b] = choose(s.board, greedy, gen);
                    auto t = g->swap(a, b);
                    if (t.rounds.empty() || t.finalState.steps != s.steps - 1)
                        return 3;
                    moves++;
                    chains += t.rounds.size() > 1;
                    s = t.finalState;
                }
                std::printf("%d,%s,%u,%d,%d,%d,%d\n", level, greedy ? "greedy" : "random", seed,
                            s.result == Result::Win, s.score, moves, chains);
            }
#endif
}
