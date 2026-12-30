#pragma once
#include "../common/Game.h"

namespace gems {
// 只管理画面上的状态，不计算匹配或分数规则。由窗口每帧传入经过的毫秒数。
class Playback {
  public:
    enum Phase {
        Idle,
        Exchange,
        Return,
        Clear,
        Fall,
        Spawn,
        Rest,
        Shuffle
    };
    State shown;
    Pair pair;
    Phase phase = Idle;
    std::size_t index = 0;
    void reset(State state);
    void play(Cell a, Cell b, Turn turn);
    void playItem(const Turn &data);
    bool advance(int ms); // true 表示切换到新阶段，供音效、粒子等使用
    bool busy() const { return phase != Idle; }
    double progress() const { return double(elapsed) / duration; }
    const Round &round() const { return turn.rounds.at(index); }
    const std::vector<Motion> &motions() const;
    bool scored() const { return !turn.rounds.empty(); }
    bool reshuffled() const { return turn.shuffled; }

  private:
    int elapsed = 0, duration = 1;
    Turn turn;
    void enter(Phase p, int milliseconds);
    void startDrop(Phase p);
};
} // namespace gems
