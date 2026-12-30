#include "Playback.h"
#include <algorithm>
namespace gems {
void Playback::enter(Phase p, int ms) {
    phase = p;
    duration = ms;
    elapsed = 0;
}
void Playback::reset(State state) {
    shown = state;
    turn = {};
    index = 0;
    enter(Idle, 1);
}
void Playback::play(Cell a, Cell b, Turn data) {
    if (busy())
        return;
    pair = {a, b};
    index = 0;
    turn = std::move(data);
    enter(Exchange, 235);
}

// 道具没有交换阶段。炸弹直接消除，刷新播放重排，加步立即更新。
void Playback::playItem(const Turn &data) {
    if (busy())
        return;
    turn = data;
    index = 0;
    if (!turn.rounds.empty())
        enter(Clear, 335);
    else if (turn.shuffled)
        enter(Shuffle, 380);
    else
        reset(data.finalState);
}

const std::vector<Motion> &Playback::motions() const {
    return phase == Fall ? round().fall : round().spawn;
}

void Playback::startDrop(Phase p) {
    enter(p, 1);
    int distance = 0;
    // 先清空所有移动起点，再统一落位，避免同列宝石重叠覆盖。
    for (const auto &m : motions()) {
        if (m.from.valid())
            shown.board[m.from.r][m.from.c] = 0;
        distance = std::max(distance, m.to.r - m.from.r);
    }
    if (distance)
        duration = 235 + distance * 55;
}

bool Playback::advance(int ms) {
    if (!busy())
        return false;
    elapsed += ms;
    if (elapsed < duration)
        return false;
    auto &b = shown.board;
    const auto [a, z] = pair;
    switch (phase) {
    case Exchange:
        std::swap(b[a.r][a.c], b[z.r][z.c]);
        if (!scored())
            enter(Return, 215);
        else {
            shown.steps = turn.finalState.steps;
            enter(Clear, 335);
        }
        break;
    case Clear:
        for (auto p : round().clear)
            b[p.r][p.c] = 0;
        shown.score += round().points;
        startDrop(Fall);
        break;
    case Fall:
    case Spawn:
        for (auto &m : motions())
            b[m.to.r][m.to.c] = m.gem;
        if (phase == Fall)
            startDrop(Spawn);
        else
            enter(Rest, 170);
        break;
    case Rest:
        if (++index < turn.rounds.size())
            enter(Clear, 335);
        else if (turn.shuffled)
            enter(Shuffle, 380);
        else
            reset(turn.finalState);
        break;
    case Shuffle:
    case Return:
        reset(turn.finalState);
        break;
    case Idle:
        break;
    }
    return true;
}
} // namespace gems
