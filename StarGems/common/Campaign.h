#pragma once
#include "Game.h"
#include <memory>

namespace gems {
constexpr int levelCount = 3;
struct Level {
    int steps, target;
};
Level levelInfo(int level);
std::unique_ptr<Game> makeGame();
inline int earnedStars(const State &s, int level) {
    if (s.result != Result::Win)
        return 0;
    int left = s.steps * 100, total = levelInfo(level).steps;
    return 1 + (left >= total * 10) + (left >= total * 30);
}
} // namespace gems
