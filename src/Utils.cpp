#include "Game.h"

Cookie cookie;
World &world = cookie.world;
Menu &menu = cookie.menu;
uint8_t titleCounter = 0;


// -----------------------------------------------------------------------------
//  Buttons.

static uint8_t now = 0, seen = 0, polled = 0;

void readButtons() {

    chgame.pollButtons();                               // (it also watches for START held)
    now = chgame.buttons();
    seen |= now;

}

uint8_t getPressedButtons() {

    return now;

}

uint8_t getJustPressedButtons() {

    const uint8_t before = polled;
    polled = seen;
    seen = now;
    return polled & ~before;

}


// -----------------------------------------------------------------------------

static uint16_t rnd = 0xACE1;

uint8_t randomLFSR(uint8_t min, uint8_t max) {

    rnd ^= (uint8_t)micros();                           // the timing adds to the chance
    rnd = (rnd & 1) ? (rnd >> 1) ^ 0xB400 : rnd >> 1;

    if (rnd == 0) {
        rnd = 0xACE1;
    }

    return rnd % (max - min) + min;

}

bool collide(Rect rect1, Rect rect2) {

    return !(rect2.x                >= rect1.x + rect1.width  ||
             rect2.x + rect2.width  <= rect1.x                ||
             rect2.y                >= rect1.y + rect1.height ||
             rect2.y + rect2.height <= rect1.y);

}

bool collide(Point point, Rect rect) {

    return point.x >= rect.x && point.x < rect.x + rect.width &&
           point.y >= rect.y && point.y < rect.y + rect.height;

}

// The player's left-facing stances are kept only as their right-facing mirrors
// (Tables::FirstLeft on). This finds a stance's place in the tables.

static_assert(Tables::FirstLeft == Stance::Man_LH_Start && Tables::Side == Constants::Player_Stance_Offset &&
              Tables::LeftCount == Stance::Man_LH_End - Stance::Man_LH_Start + 1, "scripts/make_data.py has other stances");

static bool mirrored(uint16_t &stance) {

    if (stance < Tables::FirstLeft) {
        return false;
    }

    const bool left = stance < Tables::FirstLeft + Tables::LeftCount;
    stance -= left ? Tables::Side : Tables::LeftCount;
    return left;

}

Tables::Move stanceMove(uint16_t stance) {

    const bool left = mirrored(stance);
    Tables::Move move = Tables::Moves[Tables::StanceMove[stance]];

    if (left) {
        move.foreground = -move.foreground;
        move.middleground = -move.middleground;
        move.background = -move.background;
    }

    return move;

}

uint8_t getStanceImg(uint16_t stance) {

    if (stance == Tables::OddStance) {
        return Tables::OddImage;
    }

    const bool left = mirrored(stance);
    const uint8_t image = Tables::StanceImage[stance];
    return left ? Tables::MirrorImage[image] : image;

}

uint16_t substituteStance(uint16_t stance) {

    for (const Tables::Swap &s : Tables::Swaps) {
        if (s.from == stance) {
            return s.to;
        }
    }

    return 65535;

}

const char *portName(uint8_t port) {

    static const char *const Names[] = { "Bahario", "Portila", "Salvora", "Pukayna", "Isletza", "Qochaya", "Creston",
                                         "Tampiri", "Hatunka", "Amayllu", "Tinkaya", "Costara", "Chullka", "Torciva" };
    return port < Constants::NoOfPorts ? Names[port] : "";

}
