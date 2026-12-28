#include "Screen.h"
#include "Card.h"
#include "Rle.h"
#include "Tables.h"

#include <Arduino.h>
#include <CHGame.h>
#include <string.h>

namespace Screen {

    int16_t clipX0 = 0, clipY0 = 0, clipX1 = GFX_W, clipY1 = GFX_H;

    static bool splashColours = false;
    static uint32_t lastTick = 0;

    static void stagePalette() {

        gfx_setPalette(splashColours ? Tables::SplashPalette : Tables::Palette, 16);

    }

    void boot() {

        chgame.boot();                                  // buttons; START held 3 s goes back to the menu
        gfx_begin(GFX_DIV2, GFX_12BPP);
        stagePalette();
        clear(Colour::Ink);
        gfx_flush();
        chgame.setFrameRate(FrameRate);
        lastTick = micros();

    }

    uint8_t nextFrame() {

        while (!chgame.nextFrame()) { }

        Card::newFrame();                               // (the last frame is still being sent: see Screen.h)

        constexpr uint32_t Tick = 1000000u / FrameRate;
        const uint32_t now = micros();
        uint8_t ticks = 1;
        lastTick += Tick;

        while (ticks < MaxTicks && (int32_t)(now - lastTick) > (int32_t)Tick) {
            lastTick += Tick;
            ticks++;
        }

        if ((int32_t)(now - lastTick) > (int32_t)Tick || (int32_t)(now - lastTick) < 0) {
            lastTick = now;                             // too far behind (a level was read): go on from here
        }

        for (uint8_t i = 0; i < ticks; i++) {
            audio::update();
        }

        return ticks;

    }

    void display() {

        stagePalette();
        gfx_flushAsync();

    }

    void setClip(int16_t x0, int16_t y0, int16_t x1, int16_t y1) {

        clipX0 = x0 < 0 ? 0 : x0;
        clipY0 = y0 < 0 ? 0 : y0;
        clipX1 = x1 > GFX_W ? GFX_W : x1;
        clipY1 = y1 > GFX_H ? GFX_H : y1;

    }

    void noClip() {

        setClip(0, 0, GFX_W, GFX_H);

    }

    void useSplashPalette(bool on) {

        splashColours = on;

    }

    void clear(uint8_t c) {

        gfx_wait();
        memset(gfx_fb, c | (c << 4), GFX_FB_BYTES);

    }

    void pixel(int16_t x, int16_t y, uint8_t c) {

        if (x < clipX0 || y < clipY0 || x >= clipX1 || y >= clipY1) {
            return;
        }

        uint8_t *p = gfx_fb + y * GFX_FB_STRIDE + (x >> 1);
        *p = (x & 1) ? (*p & 0x0F) | (c << 4) : (*p & 0xF0) | c;

    }

    void fill(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c) {

        const int16_t x0 = x < clipX0 ? clipX0 : x, x1 = x + w > clipX1 ? clipX1 : x + w;
        const int16_t y1 = y + h > clipY1 ? clipY1 : y + h;

        if (x0 >= x1) {
            return;
        }

        gfx_waitRow(y1);

        for (int16_t j = y < clipY0 ? clipY0 : y; j < y1; j++) {
            pixel(x0, j, c);
            pixel(x1 - 1, j, c);
            memset(gfx_fb + j * GFX_FB_STRIDE + ((x0 + 1) >> 1), c | (c << 4), (x1 >> 1) - ((x0 + 1) >> 1));
        }

    }


    // -------------------------------------------------------------------------
    //  Text.

    static const uint8_t *glyph(char ch, uint8_t &w) {

        if (ch >= 'a' && ch <= 'z') {
            ch -= 32;
        }

        if (ch < ' ' || ch > '_') {
            ch = '?';
        }

        const uint8_t *g = Tables::Font + (ch - ' ') * 6;
        w = 6;

        while (w && !g[w - 1]) {
            w--;
        }

        if (w == 0) {
            w = 2;                                      // a space
        }

        return g;

    }

    uint8_t width(const char *s) {

        uint8_t total = 0;

        for (; *s; s++) {
            uint8_t w;
            glyph(*s, w);
            total += w + 1;
        }

        return total ? total - 1 : 0;

    }

    // The edge is every pixel next to a letter's, corners too. (A letter's own
    // pixels never meet the next one's edge: there is a column between them.)

    void text(int16_t x, int16_t y, const char *s, uint8_t c, uint8_t edge) {

        gfx_waitRow(y + 8 < GFX_H ? y + 8 : GFX_H);

        for (; *s; s++) {

            uint8_t w;
            const uint8_t *g = glyph(*s, w);
            uint8_t last = 0, here = 0;                 // the columns before this one and at it

            for (int8_t i = -1; i <= w; i++) {

                const uint8_t next = i + 1 < w ? g[i + 1] : 0;
                const uint8_t near = last | here | next;
                const uint16_t around = near | near << 1 | near << 2;       // (one row up)

                for (uint8_t r = 0; r < 9; r++) {
                    if (here << 1 >> r & 1) {
                        pixel(x + i, y + r - 2, c);     // (the font's rows start one above its capitals)
                    }
                    else if (edge != Colour::Clear && (around >> r & 1)) {
                        pixel(x + i, y + r - 2, edge);
                    }
                }

                last = here;
                here = next;

            }

            x += w + 1;

        }

    }

    void centred(int16_t x, int16_t y, const char *s, uint8_t c, uint8_t edge) {

        text(x - width(s) / 2, y, s, c, edge);

    }

    void number(int16_t x, int16_t y, uint8_t n, uint8_t c, uint8_t edge) {

        char s[4];
        char *p = s + 3;
        *p = 0;

        do {
            *--p = '0' + n % 10;
            n /= 10;
        } while (n);

        text(x, y, p, c, edge);

    }


    // -------------------------------------------------------------------------
    //  The background: rows of 64 bytes, run-length coded, turned to x.

    // One: from pixel `from`, round to its start again; eight pixels at a time.

    RAMFUNC(turn) static void turn(const uint32_t *src, uint32_t *fb, uint8_t from) {

        const uint8_t s = (from & 7) * 4;
        uint8_t k = from >> 3;
        uint32_t a = src[k];

        for (uint32_t *const end = fb + GFX_FB_STRIDE / 4; fb < end;) {
            k = (k + 1) & (GFX_FB_STRIDE / 4 - 1);
            const uint32_t b = src[k];
            *fb++ = a >> s | b << 1 << (31 - s);
            a = b;
        }

    }

    static struct {
        const uint8_t *src;
        Rle rle;
        int16_t row, y;
        uint8_t from;
    } back;

    void background(int16_t x, int16_t y, int16_t until) {

        back.src = Tables::Background;
        back.rle = Rle();
        back.row = back.y = y;
        back.from = (uint8_t)(-x) & (GFX_W - 1);
        moreBackground(until);

    }

    void moreBackground(int16_t until) {

        uint32_t row[GFX_FB_STRIDE / 4];

        for (; back.row < until && back.row < GFX_H; back.row++) {

            if (back.row - back.y < Tables::SkyRows) {
                memset(row, Tables::SkyColour * 17, GFX_FB_STRIDE);
            }
            else {
                back.src = decode(back.rle, back.src, (uint8_t *)row, GFX_FB_STRIDE);
            }

            if (back.row >= 0) {
                gfx_waitRow(back.row + 1);
                turn(row, (uint32_t *)(gfx_fb + back.row * GFX_FB_STRIDE), back.from);
            }

        }

    }

    void shift(int16_t dx, int16_t dy) {

        gfx_wait();

        for (uint8_t i = 0; i < GFX_H; i++) {

            const int16_t to = dy < 0 ? GFX_H - 1 - i : i, from = to + dy;
            uint32_t row[GFX_FB_STRIDE / 4];

            if (from >= 0 && from < GFX_H) {
                memcpy(row, gfx_fb + from * GFX_FB_STRIDE, GFX_FB_STRIDE);
                turn(row, (uint32_t *)(gfx_fb + to * GFX_FB_STRIDE), dx & (GFX_W - 1));
            }

        }

    }

    void message(const char *line1, const char *line2, const char *line3, const char *line4) {

        gfx_wait();
        noClip();
        clear(Colour::Ink);
        text(6, 40, line1, Colour::Gold);
        text(6, 56, line2, Colour::White);
        text(6, 65, line3, Colour::White);
        text(6, 82, line4, Colour::Sand);
        splashColours = false;
        stagePalette();
        gfx_flush();

    }

}
