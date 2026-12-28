#include "Game.h"

// The Press Play On Tape splash, as Regicide has it on CHGame: its pictures
// (art/splash) in their own colours, until a button is pressed.

static uint8_t shown = 0;
static uint8_t cycle = 0;

void splash_Tick() {

    cycle = (cycle + 1) % 48;

    // A short wait first, so a held button does not skip straight over it.

    if (shown < 16) {
        shown++;
        getJustPressedButtons();
    }
    else if (getJustPressedButtons() & (A_BUTTON | B_BUTTON | START_BUTTON)) {
        world.setGameState(GameState::Title_Init);
    }

}

void splash_Render() {

    constexpr int16_t Top = 32;

    Screen::clear(0);
    Card::draw(32, Top + 17, Picture::Splash_PPOT);

    if (cycle < 24) {
        Card::draw(91, Top + 25, Picture::Splash_Arrow);
    }

    // The dot on the tape goes round (for a quarter it is behind the edge).

    const uint8_t y = cycle < 12 ? 17 : 29 + cycle / 12;

    if (y != 17) {
        Screen::pixel(52, Top + y, 1);
    }

    if (y % 2 == 0) {
        Card::draw(45, Top + 28, Picture::Splash_Spindle);
    }

}
