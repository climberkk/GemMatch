#pragma once
#include <array>
#include <optional>
#include <utility>
#include <vector>

// 共享协议草案。行列从 0 开始，左上角为 (0,0)，向下为正。
// 0 空格，1 红圆，2 绿方，3 黄菱，4 蓝水滴，5 紫三角，6 橙六边。
namespace gems {
constexpr int N = 8;
using Board = std::array<std::array<int, N>, N>;
struct Cell {
    int r = -1, c = -1;
    bool valid() const { return r >= 0 && r < N && c >= 0 && c < N; }
    bool operator==(Cell b) const { return r == b.r && c == b.c; }
};
using Pair = std::pair<Cell, Cell>;
enum class Result {
    Playing,
    Win,
    Lose
};
struct State {
    Board board{};
    int score = 0, steps = 18, target = 2000;
    Result result = Result::Playing;
};
struct Motion {
    Cell from, to; // 新宝石从棋盘上方出发，起始行号为负
    int gem;
};
struct Round {
    std::vector<Cell> clear;
    std::vector<Motion> fall, spawn;
    int points = 0;
};
struct Turn {
    std::vector<Round> rounds; // 空表示无效交换，UI 播放原路返回
    State finalState;          // 所有连锁结束后的状态
    bool shuffled = false;
};
enum Item { Bomb, Refresh, ExtraSteps, ItemCount };
class Game {
  public:
    virtual ~Game() = default;
    // 旧后端可以继续编译。实现道具时，成功才写入 turn 并返回 true。
    virtual bool useItem(Item, Cell, Turn &) { return false; }
    virtual State start() = 0;
    virtual Turn swap(Cell a, Cell b) = 0;
    virtual std::optional<Pair> hint() const { return {}; }
};
} // namespace gems
