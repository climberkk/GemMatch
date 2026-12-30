#pragma once
#include "../common/Game.h"
#include "../animation/Playback.h"
#include "../effects/Effects.h"
#include "../audio/Sound.h"
#include "FrameMeter.h"
#include "Navigation.h"
#include <QElapsedTimer>
#include <QWidget>
#include <QTimer>
#include <memory>

namespace gems {
class GameWindow : public QWidget {
  public:
    explicit GameWindow(std::unique_ptr<Game> game, bool demo = false, bool silent = false);

  protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void leaveEvent(QEvent *) override;
    void keyPressEvent(QKeyEvent *) override;

  private:
    friend class WindowTest;
    friend class FrameTest;
    std::unique_ptr<Game> normal, script;
    Game &engine() { return demo ? *script : *normal; }
    Playback anim;
    Effects effects;
    Sound sound;
    QSettings prefs{QSettings::IniFormat, QSettings::UserScope, "GemMatch", "StarGems"};
    Profile profile;
    FrameMeter meter;
    Page page = Page::Home;
    Panel panel = Panel::None;
    int level = 1, preview = 1;
    double entrance = 0;
    bool demo = false, armed = false, submitted = false, manualShuffle = false;
    std::array<bool, ItemCount> spent{};
    QString player;
    void enter(Page next);
    void begin(int number, bool scripted = false);
    void openRank();
    void pressPanel();
    void toggleSound();
    void save();
    void drawMenu(QPainter &);
    void drawMap(QPainter &);
    void drawPanel(QPainter &);
    void useItem(Item item, Cell at = {});
    Cell selected, hover;
    QPointF mouse{-1, -1};
    QPixmap sky, stones[7], shines[7];
    QPixmap backdrop;
    Page backdropPage = Page::Home;
    void drawBackdrop(QPainter &p);
    QTimer timer;
    QElapsedTimer clock;
    double seconds = 0, score = 0, shake = 0, hintTime = 0, messageTime = 0;
    std::optional<Pair> suggestion;
    QString message;
    void restart();
    void changeMode();
    void showHint();
    void click(Cell cell);
    void tick(int ms);
    void transition(Playback::Phase previous);
    void toast(QString s);
    void loadArt();
    QTransform view() const;
    void drawHud(QPainter &p);
    void drawBoard(QPainter &p);
    void drawGem(QPainter &p, int gem, QPointF c, double scale = 1, double shine = -1);
};
} // namespace gems
