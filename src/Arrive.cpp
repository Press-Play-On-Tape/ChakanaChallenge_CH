#include "Game.h"

// The boat comes in to the beach, and the player jumps ashore. (The Arduboy
// played this as 91 whole pictures; here it is drawn from its parts.)

static uint16_t tick = 0;

namespace Arrive {

    constexpr int16_t SeaY = 96;
    constexpr uint16_t Landed = 172, Jumped = 212, Ended = 340;
    constexpr int16_t DeckX = 38, DeckY = 70;               // the player's place in the boat's picture
    constexpr int16_t BoatX = -8, BoatY = 9;                // where the boat stops
    constexpr int16_t BeachX = 74, BeachY = 96;             // where the player lands

}

void arrive_Init() {

    tick = 0;
    getJustPressedButtons();
    world.setGameState(GameState::Play_BoatEnters);

}

void arrive_Tick() {

    tick++;
    world.incFrameCount();

    if (tick >= Arrive::Ended || (getJustPressedButtons() & (A_BUTTON | B_BUTTON))) {
        world.setGameState(GameState::Play_Game_Init);
    }

}

void arrive_Render() {

    using namespace Arrive;

    static const int8_t Bob[] = { 0, 1, 1, 1, 0, 0, -1, 0 };

    Screen::background(0, -5);

    // The beach, sloping into the sea.

    for (int16_t y = 100; y < GFX_H; y++) {
        const int16_t x = 52 + (y - 100) / 2 + ((y * 5) % 3);
        Screen::fill(50, y, x - 50, 1, Colour::Blue);          // (the waves stop a little short of the sand)
        Screen::fill(x, y, GFX_W - x, 1, y < 101 ? Colour::Cream : Colour::Sand);
        Screen::pixel(x + (y * 37) % 60 + 6, y, Colour::Brown);
    }

    Card::draw(96, 54, Picture::Palm2);
    Card::draw(78, 82, Picture::Palm5);

    // The boat slows as it comes in.

    int16_t x = BoatX;

    if (tick < Landed) {
        const int32_t left = Landed - tick;
        x -= left * left * 86 / ((int32_t)Landed * Landed);
    }

    const int16_t bob = Bob[(tick / 10) % 8];
    Card::draw(x, BoatY + bob, Picture::Boat);

    // The player: aboard, in the air, then off up the beach.

    if (tick < Landed) {
        Card::draw(x + DeckX, BoatY + bob + DeckY, Picture::Player, getStanceImg(Stance::Man_Walk_RH_00));
    }
    else if (tick < Jumped) {
        const int32_t t = tick - Landed, n = Jumped - Landed;
        const int16_t fromX = BoatX + DeckX, fromY = BoatY + DeckY;
        const int16_t up = 4 * 18 * t * (n - t) / (n * n);
        Card::draw(fromX + (BeachX - fromX) * t / n, fromY + (BeachY - fromY) * t / n - up, Picture::Player, getStanceImg(Stance::Man_Walk_RH_02));
    }
    else {
        const uint16_t t = tick - Jumped;
        Card::draw(BeachX + t / 2, BeachY, Picture::Player, getStanceImg(Stance::Man_Walk_RH_01 + (t / 5) % 4));
    }

    // The sea in front of the boat, up to the beach: rows of waves, with water
    // behind each but the first.

    const int16_t roll = (tick / 3) % 128;
    const uint8_t stage = (tick / 16) % 4;

    for (int16_t y = SeaY + 4, i = 0; y < GFX_H; y += 7, i++) {
        const int16_t at = (i & 1) ? -roll : roll - 128;
        Screen::setClip(0, 0, 55 + (y - 100) / 2, GFX_H);

        if (i) {
            Screen::fill(0, y, GFX_W, 8, Colour::Blue);
        }

        Card::draw(at, y, Picture::Waves, stage);
        Card::draw(at + 128, y, Picture::Waves, stage);
    }

    Screen::noClip();

}
