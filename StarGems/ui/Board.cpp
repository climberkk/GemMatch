#include "GameWindow.h"
#include "Art.h"
#include "Layout.h"
#include <QImageReader>
#include <algorithm>

namespace gems {
using namespace art;
using namespace layout;

void GameWindow::loadArt() {
    QImageReader photo(":/art/stellisee.jpg");
    photo.setScaledSize(photo.size().scaled(2560, 1600, Qt::KeepAspectRatio));
    sky = QPixmap::fromImage(photo.read());
    if (sky.isNull()) // 未部署 JPEG 插件时保留原有插画。
        sky.load(":/art/night.png");
    QImage atlas(":/art/animals.png");
    int w = atlas.width() / 3, h = atlas.height() / 2;
    for (int i = 0; i < 6; ++i) {
        // 一张透明纹理图含六个独立方格。载入时缓存，避免每帧解码。
        QImage tile = atlas.copy(i % 3 * w, i / 3 * h, w, h);
        stones[i + 1] =
            QPixmap::fromImage(tile.scaled(240, 240, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        shines[i + 1] = stones[i + 1];
        QPainter q(&shines[i + 1]);
        q.setCompositionMode(QPainter::CompositionMode_SourceIn);
        q.fillRect(shines[i + 1].rect(), Qt::white);
    }
}
void GameWindow::drawGem(QPainter &p, int gem, QPointF c, double scale, double shine) {
    if (!gem || scale < .01)
        return;
    // 每格 90，给选中时的放大、发光边框和消除弹跳留出空间。
    static constexpr double sizes[] = {0, 78, 80, 78, 76, 77, 77};
    const double d = sizes[gem] * scale;
    // 各头像在图集方格中的视觉中心有少许偏差，按原始 512 像素换算。
    static const QPointF offsets[] = {{}, {10, 23}, {0, 24}, {-11, 8}, {9, 8}, {-1, 0}, {-7, 1}};
    c -= offsets[gem] * (d / 512.);
    QRectF r(c.x() - d / 2, c.y() - d / 2, d, d);
    p.drawPixmap(r, stones[gem], stones[gem].rect());
    if (shine >= 0 && shine <= 1) {
        p.save();
        p.translate(c);
        p.rotate(28);
        p.setClipRect(QRectF((shine - .5) * d * 1.6 - 6, -d, 12, d));
        p.rotate(-28);
        p.setOpacity(.14);
        p.drawPixmap(r.translated(-c), shines[gem], shines[gem].rect());
        p.restore();
    }
}
static void frame(QPainter &p) {
    p.save();
    p.setBrush(QColor(9, 16, 45, 236));
    p.setPen(QPen(metal(25, 775), 2.7));
    p.drawRoundedRect(grid.adjusted(-16, -16, 16, 16), 26, 26);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#b78952"), 1));
    p.drawRoundedRect(grid.adjusted(-10, -10, 10, 10), 18, 18);
    for (int i = 0; i < 4; ++i) {
        p.save();
        p.translate(grid.center());
        p.rotate(i * 90);
        p.translate(-360, -360);
        p.setPen(QPen(gold, 1.7));
        p.setBrush(QColor("#101937"));
        QPainterPath corner;
        corner.moveTo(-16, 77);
        corner.cubicTo(-11, 15, 14, -10, 77, -16);
        corner.quadTo(-9, -9, -16, 77);
        p.drawPath(corner);
        p.drawEllipse(QPointF(-8, -8), 18, 18);
        star(p, {-8, -8}, 21, gold);
        star(p, {2, 2}, 5);
        p.restore();
    }
    p.restore();
}
static void focus(QPainter &p, QPointF c, bool selected, double t) {
    p.save();
    p.translate(c);
    QColor col = selected ? QColor("#ffce57") : QColor("#8deaff");
    p.setBrush(Qt::NoBrush);
    for (int i = 5; i >= 1; --i) {
        col.setAlpha(i == 1 ? 245 : 15 + int(10 * std::sin(t * 5)));
        p.setPen(QPen(col, 2.5 * i));
        p.drawRoundedRect(QRectF(-41, -41, 82, 82), 5, 5);
    }
    for (int x : {-40, 40})
        for (int y : {-40, 40})
            star(p, {double(x), double(y)}, 7 + 3 * std::sin(t * 5));
    p.restore();
}
void GameWindow::drawBoard(QPainter &p) {
    using P = Playback;
    frame(p);
    p.save();
    p.setClipRect(grid);
    p.fillRect(grid, QColor("#080f2b"));
    auto phase = anim.phase;
    const auto [a, b] = anim.pair;
    double u = anim.progress();
    if (phase == P::Shuffle)
        p.setOpacity(1. - u);
    const auto &board = anim.shown.board;
    bool swap = phase == P::Exchange || phase == P::Return;
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c) {
            Cell cell{r, c};
            QPointF pos = center(cell);
            QRectF box(pos.x() - 45, pos.y() - 45, 90, 90);
            p.fillRect(box, (r + c) % 2 ? QColor("#101a39") : QColor("#0b1330"));
            p.setPen(QColor(119, 148, 233, 36));
            p.setBrush(Qt::NoBrush);
            p.drawRect(box);
            bool hot = !anim.busy() && panel == Panel::None && hover == cell;
            bool marked =
                !anim.busy() && suggestion && (cell == suggestion->first || cell == suggestion->second);
            if (hot)
                p.fillRect(box, QColor(155, 200, 255, 35));
            if (armed && hover.valid() && std::abs(hover.r - r) <= 1 && std::abs(hover.c - c) <= 1)
                p.fillRect(box, QColor(255, 95, 35, 110));
            if (swap && (cell == a || cell == b))
                continue;
            double k = selected == cell ? 1.07 + .025 * std::sin(seconds * 6) : (hot ? 1.06 : 1);
            if (phase == P::Clear) {
                const auto &hit = anim.round().clear;
                if (std::find(hit.begin(), hit.end(), cell) != hit.end()) {
                    k = u < .42 ? 1 + .16 * std::sin(u * 3.74) : 1.16 * (1 - u) / .58;
                    glow(p, pos, 58, QColor(255, 225, 135, int(240 * std::sin(u * 3.14))));
                }
            }
            double shimmer = std::fmod(seconds + 10 - (c + r) * .14, 5.) / .43;
            drawGem(p, board[r][c], pos, k, shimmer);
            if (selected == cell || marked)
                focus(p, pos, selected == cell, seconds);
        }
    if (swap) {
        double f = u * u * (3 - 2 * u);
        QPointF v = center(b) - center(a);
        QPointF bend = QPointF(-v.y(), v.x()) * (.19 * std::sin(u * 3.141593));
        if (phase == P::Return)
            bend = -bend;
        drawGem(p, board[a.r][a.c], center(a) + v * f + bend);
        drawGem(p, board[b.r][b.c], center(b) - v * f - bend);
    } else if (phase == P::Fall || phase == P::Spawn) {
        // 先加速落下，最后 22% 的时间用于轻微回弹。
        double f = std::min(1., u / .78);
        double bounce = u < .78 ? 0 : 6 * std::sin((u - .78) / .22 * 3.141593);
        for (auto &m : anim.motions())
            drawGem(p, m.gem,
                    center(m.from) + (center(m.to) - center(m.from)) * f * f - QPointF(0, bounce));
    }
    p.restore();
    if (messageTime > 0 || armed || (demo && !anim.busy() && panel == Panel::None)) {
        p.save();
        QRectF box(24, 761, 372, 34);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(7, 14, 38, 172));
        p.drawRoundedRect(box, 12, 12);
        text(p, box,
             armed             ? "点击爆破中心，按 Esc 取消"
             : messageTime > 0 ? message
                               : QString("交换高亮的小动物，或按空格演示"),
             17, light);
        p.restore();
    }
}
} // namespace gems
