#pragma once
#include "../common/Campaign.h"
#include <QSettings>
#include <QRectF>
#include <array>
namespace gems {
enum class Page {
    Home,
    Map,
    Play
};
enum class Panel {
    None,
    Rules,
    Settings,
    Pause,
    Result
};
struct Profile {
    std::array<int, levelCount> stars{}, best{};
    bool mute = false, shake = true, showFps = false;
    int unlocked() const;
    void load(QSettings &s);
    void save(QSettings &s) const;
    void record(int level, const State &s);
};
namespace nav {
inline const QRectF start{666, 325, 382, 68}, map{666, 411, 382, 60}, demoButton{666, 488, 382, 60};
inline const QRectF rules{666, 566, 181, 52}, settings{867, 566, 181, 52}, quit{764, 698, 186, 48};
inline const QRectF ranking{750, 632, 214, 48}, back{54, 49, 148, 50}, begin{454, 646, 292, 64};
inline const QRectF pause{76, 20, 42, 42}, rankHud{288, 22, 111, 40};
inline const QRectF items[ItemCount] = {{47, 561, 102, 45}, {159, 561, 102, 45}, {271, 561, 102, 45}};
inline const QPointF nodes[levelCount] = {{220, 355}, {600, 267}, {980, 355}};
inline QRectF node(int i) {
    return QRectF(nodes[i].x() - 142, nodes[i].y() - 88, 284, 317);
}
inline QRectF row(int i) {
    return {418., 294. + i * 72, 364, 56};
}
inline const QRectF accept{478, 575, 244, 54}, primary{419, 438, 362, 56}, retry{419, 511, 174, 49},
    home{607, 511, 174, 49}, submit{458, 570, 284, 44};
} // namespace nav
} // namespace gems
