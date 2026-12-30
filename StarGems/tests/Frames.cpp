#include "../ui/GameWindow.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QTextStream>
#include <cstdio>
namespace gems {
// 通过原生事件循环统计相邻两次 paintEvent 完成的时间差，独立于动画计时。
class FrameTest : public GameWindow {
    QElapsedTimer elapsed;
    qint64 previous = 0;
    int pass = 0;
    QString rows;
    void paintEvent(QPaintEvent *event) override {
        auto start = elapsed.nsecsElapsed();
        GameWindow::paintEvent(event);
        auto now = elapsed.nsecsElapsed();
        if (pass > 0 && previous > 0) {
            rows += QString("%1,%2,%3,%4\n")
                        .arg(pass)
                        .arg(int(anim.phase))
                        .arg(now - previous)
                        .arg(now - start);
        }
        previous = now;
        if (pass && panel == Panel::Result) {
            previous = 0;
            if (pass >= 5) {
                QFile f("frames.csv");
                if (!f.open(QIODevice::WriteOnly)) {
                    QCoreApplication::exit(2);
                    return;
                }
                f.write("run,phase,interval_ns,paint_ns\n");
                f.write(rows.toUtf8());
                f.close();
                QTimer::singleShot(0, [] { QApplication::quit(); });
            } else {
                pass = 0;
                QTimer::singleShot(180, this, [this]() { launch(); });
            }
        }
    }
    int runs = 0;
    void launch() {
        restart();
        previous = 0;
        pass = ++runs;
        auto pair = engine().hint().value();
        click(pair.first);
        click(pair.second);
    }

  public:
    FrameTest() : GameWindow(makeGame(), true, true) {
        setAttribute(Qt::WA_DontShowOnScreen);
        resize(1200, 800);
        elapsed.start();
        std::printf("Logical 1200x800, DPR %.2f\n", devicePixelRatioF());
        QTimer::singleShot(1000, this, [this]() { launch(); });
        QTimer::singleShot(80000, [] { QCoreApplication::exit(3); });
    }
};
} // namespace gems
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QTemporaryDir temp;
    if (!temp.isValid())
        return 1;
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temp.path());
    gems::FrameTest w;
    w.show();
    return app.exec();
}
