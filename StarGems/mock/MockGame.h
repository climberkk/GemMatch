#pragma once
#include "../common/Game.h"
#include <random>

namespace gems {
// 仅用于本地试玩。固定演示与随机试玩共用相同的播放协议。
class MockGame final : public Game {
  public:
    explicit MockGame(bool demo = false, unsigned seed = std::random_device{}())
        : fixed(demo), rng(seed) {}
    bool useItem(Item item, Cell at, Turn &turn) override;
    State start() override;
    Turn swap(Cell a, Cell b) override;
    std::optional<Pair> hint() const override;
    static std::vector<Cell> matches(const Board &b);

  private:
    bool used[ItemCount] = {};
    Turn resolve(Turn t, bool bomb, Cell at);
    bool fixed;
    std::mt19937 rng;
    State s;
    int gem() { return std::uniform_int_distribution<int>(1, 6)(rng); }
    void newBoard();
};
} // namespace gems
