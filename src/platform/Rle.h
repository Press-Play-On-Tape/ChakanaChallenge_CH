#pragma once

#include <stdint.h>

// Run-length coded bytes (scripts/make_data.py's rle()): n < 128: n + 1 bytes
// follow as they are; else n - 126 of the next byte. It can stop and go on
// anywhere in the output.

struct Rle {

    uint8_t literal = 0;            // bytes still to copy
    uint8_t run = 0;                // bytes still to repeat (of `value`)
    uint8_t value = 0;

};

// Decodes n bytes to dst; returns where the source goes on. (In RAM: from
// flash it took half of a level's drawing time.)

const uint8_t *decode(Rle &rle, const uint8_t *src, uint8_t *dst, uint8_t n);
