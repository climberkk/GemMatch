#pragma once
#include <QElapsedTimer>
namespace gems {
// 统计窗口完成实际绘制的次数，不能用定时器次数代替。
struct FrameMeter {
    QElapsedTimer clock;
    int frames = 0, total = 0;
    double fps = 0;
    void painted() {
        ++total;
        if (!clock.isValid()) {
            clock.start();
            return;
        }
        ++frames;
        if (clock.elapsed() >= 1000) {
            fps = frames * 1000.0 / clock.restart();
            frames = 0;
        }
    }
};
} // namespace gems
