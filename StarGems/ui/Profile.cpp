#include "Navigation.h"
#include <algorithm>
namespace gems {
int Profile::unlocked() const {
    int n = 1;
    while (n < levelCount && stars[n - 1])
        ++n;
    return n;
}
void Profile::load(QSettings &s) {
    mute = s.value("audio/muted", false).toBool();
    showFps = s.value("video/fps", false).toBool();
    shake = s.value("video/shake", true).toBool();
    for (int i = 0; i < levelCount; ++i) {
        stars[i] = std::clamp(s.value(QString("stars/%1").arg(i + 1), 0).toInt(), 0, 3);
        best[i] = std::max(0, s.value(QString("best/%1").arg(i + 1), 0).toInt());
    }
}
void Profile::save(QSettings &s) const {
    s.setValue("audio/muted", mute);
    s.setValue("video/fps", showFps);
    s.setValue("video/shake", shake);
    for (int i = 0; i < levelCount; ++i) {
        s.setValue(QString("stars/%1").arg(i + 1), stars[i]);
        s.setValue(QString("best/%1").arg(i + 1), best[i]);
    }
    s.sync();
}
void Profile::record(int level, const State &s) {
    if (level < 1 || level > unlocked() || s.result == Result::Playing)
        return;
    auto &star = stars.at(level - 1);
    star = std::max(star, earnedStars(s, level));
    auto &high = best.at(level - 1);
    high = std::max(high, s.score);
}
} // namespace gems
