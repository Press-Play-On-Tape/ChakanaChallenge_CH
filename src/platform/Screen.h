#pragma once

// -----------------------------------------------------------------------------
//  The 128 x 128 screen: CHGfx's 16-colour framebuffer, a clip, the game's
//  font (art/ui/Font.png) and the background.
// -----------------------------------------------------------------------------

#include <stdint.h>

namespace Screen {

    constexpr uint8_t FrameRate = 52;           // the Arduboy's 156 Hz, three planes to a picture
    constexpr uint8_t MaxTicks = 4;             // the most game ticks run for one slow frame

    extern int16_t clipX0, clipY0, clipX1, clipY1;

    void boot();

    // Waits for the next frame's time. The last one is still being sent, from
    // the top down: all that draws first waits for its rows to have gone
    // (gfx_waitRow()), and all that reads the card for the whole of it. So the
    // logic and the background take no time of their own. Returns the game
    // ticks to run: 1, or more after a slow frame.
    uint8_t nextFrame();
    void display();

    void setClip(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
    void noClip();

    void useSplashPalette(bool on);

    void clear(uint8_t c);
    void pixel(int16_t x, int16_t y, uint8_t c);
    void fill(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c);

    // Text: capitals (small letters draw as capitals), 5 rows, 1 to 5 wide.
    // `edge`: an outline's colour, or Colour::Clear for none.
    uint8_t width(const char *s);
    void text(int16_t x, int16_t y, const char *s, uint8_t c, uint8_t edge = 15);
    void centred(int16_t x, int16_t y, const char *s, uint8_t c, uint8_t edge = 15);
    void number(int16_t x, int16_t y, uint8_t n, uint8_t c, uint8_t edge = 15);

    // The background (art/scenery/Background.png), its column 0 at x, its row
    // 0 at y (-5 to 0). It repeats across. The picture is the bottom of 133
    // rows; those above it are plain, in the colour of its top left pixel.
    // Down to row `until`; moreBackground() goes on from there.
    void background(int16_t x, int16_t y, int16_t until = 128);
    void moreBackground(int16_t until = 128);

    // Moves the picture dx pixels left and dy up. What comes in at the sides is
    // still to be drawn.
    void shift(int16_t dx, int16_t dy);

    // A message on a black screen (the SD card's problems).
    void message(const char *line1, const char *line2, const char *line3, const char *line4);

}
