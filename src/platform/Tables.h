#pragma once

// Written by scripts/make_data.py from data/, music/ and art/: do not edit.

#include <stdint.h>
#include <CHGame.h>

namespace Colour {
    enum : uint8_t { Ink, White, Cream, Gold, Orange, Red, DarkBrown, Brown, Sand, DeepGreen, Green, LightGreen, DeepBlue, Blue, PaleBlue, Clear };
}

namespace Tables {

    constexpr uint32_t Signature = 0xE5A5A073u;      // sdcard/CHAKANA.DAT's
    constexpr uint32_t Levels = 512;                    // addresses in it
    constexpr uint16_t LevelBytes = 1024;
    constexpr uint32_t Routes = 14848;
    constexpr uint32_t RouteAt = 18904;                 // u16 x 4 ways x 14 ports, 0xFFFF: none
    constexpr uint32_t RouteStarts = RouteAt + 112;         // u16 x, y for each of those
    constexpr uint32_t PortCosts = RouteStarts + 224;       // u8, 29 x 29
    constexpr uint32_t PortWays = PortCosts + 841;          // u8, 14 x 14
    constexpr uint8_t SkyRows = 26, SkyColour = 13;       // plain sky above the background's picture

    constexpr uint16_t FirstLeft = 565, LeftCount = 418, Side = 438;     // stances kept only as their mirrors
    constexpr uint16_t OddStance = 618;                // and the one with a picture of its own
    constexpr uint8_t OddImage = 13;

    struct Move { int8_t y, foreground, middleground, background; };
    struct Swap { uint16_t from, to; };
    struct Spot { int16_t x, y; };
    struct Beach { int16_t right, x, y; };                  // right 0: its scroll goes on the left

    extern const uint16_t Palette[16];
    extern const uint16_t SplashPalette[16];
    extern const uint16_t PictureAt[88];
    extern const uint8_t FrameRoom[87];
    extern const uint8_t StanceImage[745];
    extern const uint8_t MirrorImage[135];
    extern const uint8_t StanceMove[745];
    extern const Move Moves[61];
    extern const Swap Swaps[31];
    extern const Spot Ports[14];
    extern const Spot PortNameSpots[14];
    extern const Beach Beaches[14];
    extern const uint8_t GambleFrames[208];
    extern const uint8_t TrebochetImgs[14];
    extern const int8_t SwingyX[16];
    extern const int8_t SwingyY[16];
    extern const int8_t BallY[21];
    extern const int16_t PalmX[8];
    extern const uint8_t SwordLungePlayer[22];
    extern const uint8_t SwordLungeEnemy[22];
    extern const uint16_t StartingPorts[12];
    extern const uint8_t Background[2258];
    extern const uint8_t Font[384];
    extern const uint8_t MainTheme[540];
    extern const uint8_t FastIntro[365];
    extern const audio::Effect Effects[8];

}
