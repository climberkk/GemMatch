#pragma once
#include <iterator>

namespace gems {
struct Level {
    int steps, target;
};
inline constexpr Level levels[] = {{30, 1000}, {25, 1600}, {22, 2000}};
inline constexpr int levelCount = int(std::size(levels));
inline constexpr int baseScore[] = {0, 10, 10, 10, 15, 15, 20};
} // namespace gems
