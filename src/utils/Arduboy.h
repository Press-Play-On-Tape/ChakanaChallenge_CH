#pragma once

// The few things the game's logic used from the Arduboy's libraries.

#include <Arduino.h>
#include <CHGame.h>
#include "../platform/Tables.h"
#include "../platform/Pictures.h"
#include "../platform/Card.h"

struct Rect {
    int16_t x;
    int16_t y;
    uint8_t width;
    uint8_t height;
    Rect(int x, int y, int w, int h) : x(x), y(y), width(w), height(h) { }
};

struct Point {
    int16_t x;
    int16_t y;
    Point() : x(0), y(0) { }
    Point(int x, int y) : x(x), y(y) { }
};

// min to max - 1.
uint8_t randomLFSR(uint8_t min, uint8_t max);
