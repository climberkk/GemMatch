#pragma once
#include "../common/Game.h"
#include "../animation/Playback.h"
#include "../effects/Effects.h"
#include "../audio/Sound.h"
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
    std::unique_ptr<Game> normal, script;
    Game &engine() { return demo ? *script : *normal; }
    Playback anim;
    Effects effects;
    Sound sound;
    bool demo = false, rules = false, finished = false;
    bool armed = false, submitted = false, manualShuffle = false;
    bool spent[ItemCount] = {};
    QString player;
    void useItem(Item item, Cell at = {});
    void openRanking();
    Cell selected, hover;
    QPointF mouse{-1, -1};
    QPixmap sky, stones[7], shines[7];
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
