#pragma once

// -----------------------------------------------------------------------------
//  sdcard/CHAKANA.DAT: the levels, the boat's routes and the pictures (what
//  the Arduboy kept on its FX chip). scripts/make_data.py builds it; its
//  docstring has the format.
//
//  The card shares the panel's SPI bus and the flush's buffer, so reading a
//  block first waits for the last picture to be sent (gfx_wait()). A block takes 1 - 1.5 ms to read, so each picture's
//  frame, once read, is kept whole in a RAM arena. When that is full, the
//  frames not drawn lately make room. One too big for it is drawn straight
//  from the card, through CHGfx's flush buffer (free until the flush).
// -----------------------------------------------------------------------------

#include <stdint.h>
#include "Pictures.h"

namespace Card {

    enum class Status : uint8_t {
        OK,
        NoCard,         // no card, or not one CHSd can read (FAT16 / FAT32)
        NoFile,         // no CHAKANA.DAT in the top folder or in SDCARD/ (or in too many pieces)
        WrongFile,      // a CHAKANA.DAT from another build of the game
        ReadError,      // the card stopped answering
    };

    // Finds the file and checks it is this build's; empties the arena.
    Status begin();
    Status status();
    int8_t detail();                    // CHSd's error behind the status (fat::Err), or 1 / 2 for WrongFile

    // Each frame: the flush has used the blocks' buffer.
    void newFrame();

    // Copies bytes from the file (all 0 if the card fails).
    void read(uint32_t address, void *dst, uint16_t n);

    // A picture's frame, its top left at (x, y), inside Screen's clip.
    void draw(int16_t x, int16_t y, Picture picture, uint8_t frame = 0);

    // The parchment scroll, w x h, wholly on the screen (it is not clipped).
    void drawScroll(int16_t x, int16_t y, int16_t w, int16_t h);

}
