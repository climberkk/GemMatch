#include "ui/GameWindow.h"
#include "common/Campaign.h"
#include <ctime>
#include <cstdlib>
#include <QApplication>
#include <QScreen>
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    const auto args = app.arguments();
    std::srand(unsigned(std::time(nullptr)));
    auto normal = gems::makeGame();
    gems::GameWindow window(std::move(normal), args.contains("--demo"), args.contains("--mute"));
    QSize size = QGuiApplication::primaryScreen()->availableGeometry().size() - QSize(32, 68);
    window.resize(QSize(1200, 800).scaled(size.boundedTo({1200, 800}), Qt::KeepAspectRatio));
    window.show();
    return app.exec();
}
