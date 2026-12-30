#include "Sound.h"

void Sound::start() {
    if (ready)
        return;
    ready = true;
    const char *names[] = {"tap", "swap", "back", "clear", "chain", "land", "win", "lose", "lake"};
    for (int i = 0; i <= Music; ++i) {
        tracks[i].setVolume(i == Music ? .22f : (i == Land ? .15f : .5f));
        tracks[i].setSource(QUrl(QString("qrc:/art/%1.wav").arg(names[i])));
    }
    tracks[Music].setLoopCount(QSoundEffect::Infinite);
    play(Music);
}
void Sound::play(Cue cue) {
    if (!muted && ready)
        tracks[cue].play();
}
void Sound::toggle() {
    muted = !muted;
    if (muted)
        for (auto &track : tracks)
            track.stop();
    else
        play(Music);
}
