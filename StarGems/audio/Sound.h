#pragma once
#include <QSoundEffect>
#include <array>

class Sound {
  public:
    enum Cue {
        Tap,
        Swap,
        Back,
        Clear,
        Chain,
        Land,
        Win,
        Lose,
        Music
    };
    void start();
    void play(Cue cue);
    void toggle();
    bool muted = false;

  private:
    std::array<QSoundEffect, 9> tracks;
    bool ready = false;
};
