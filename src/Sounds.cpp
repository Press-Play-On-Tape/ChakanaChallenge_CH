#include "Game.h"

// One buzzer, one note at a time: the tunes' first voice, with the second in
// its rests, under the effects. Both are made from the Arduboy's by
// scripts/make_data.py (music/).

static MusicSong current = MusicSong::MainTheme;

void audioInit() {

    audio::begin(Tables::Effects, sizeof(Tables::Effects) / sizeof(Tables::Effects[0]));
    audio::setMusic(audio::LEAD);

}

void applySound() {

    audio::setOn(cookie.sound != Sound::Off);
    playSong(current);

}

void playSong(MusicSong song) {

    current = song;

    if (cookie.sound == Sound::All) {
        audio::music(song == MusicSong::FastIntro ? Tables::FastIntro : Tables::MainTheme);
    }
    else {
        audio::stopMusic();
    }

}

void playSFX(MusicSFX sfx) {

    audio::sfx(sfx);

}
