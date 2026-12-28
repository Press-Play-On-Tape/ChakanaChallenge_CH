#include "Card.h"
#include "Rle.h"
#include "Screen.h"
#include "Tables.h"

#include <CHGame.h>
#include <Fat.h>
#include <SdSpi.h>
#include <string.h>

// The RAM given to the arena (scripts/build.sh reports what is left).
#ifndef ARENA_SIZE
#define ARENA_SIZE 4416
#endif

namespace Card {

    constexpr uint16_t BLOCK = 512;
    constexpr uint32_t NONE = 0xFFFFFFFFu;
    constexpr uint8_t RUNS = 8;
    constexpr uint8_t ENTRIES = 72;

    static fat::Run runs[RUNS];
    static uint8_t nRuns = 0;
    static Status state = Status::NoCard;
    static int8_t why = 0;
    static uint8_t frameNo = 0;

    static bool readBlock(uint32_t k, uint8_t *dst) {

        if (state == Status::OK) {

            if (fat::read(runs, nRuns, k, dst)) {
                return true;
            }

            // The card may have been knocked: start it again and try once more.
            if (sd::init() && fat::read(runs, nRuns, k, dst)) {
                return true;
            }

            why = fat::E_READ;
            state = Status::ReadError;

        }

        memset(dst, 0, BLOCK);
        return false;

    }


    // -------------------------------------------------------------------------
    //  Two blocks in CHGfx's flush buffer, for this frame only.

    static uint32_t blockTag[2] = { NONE, NONE };
    static uint8_t blockNext = 0;

    static const uint8_t *block(uint32_t k) {

        gfx_wait();                                     // the panel has the bus and the buffer until then

        uint8_t *buf = gfx_chunkScratch();

        for (uint8_t i = 0; i < 2; i++) {
            if (blockTag[i] == k) {
                blockNext = i ^ 1;                      // (the other is the older)
                return buf + i * BLOCK;
            }
        }

        const uint8_t s = blockNext;
        blockNext ^= 1;
        blockTag[s] = readBlock(k, buf + s * BLOCK) ? k : NONE;
        return buf + s * BLOCK;

    }

    void read(uint32_t address, void *to, uint16_t n) {

        uint8_t *dst = (uint8_t *)to;

        while (n) {
            const uint8_t *b = block(address / BLOCK);
            const uint16_t o = address % BLOCK;
            const uint16_t k = BLOCK - o < n ? BLOCK - o : n;
            memcpy(dst, b + o, k);
            dst += k;
            address += k;
            n -= k;
        }

    }


    // -------------------------------------------------------------------------
    //  The arena: whole frame records, in the order they were added.

    alignas(4) static uint8_t arena[ARENA_SIZE];
    static uint16_t entryKey[ENTRIES];                      // its place in the file, in sixteens
    static uint16_t entryAt[ENTRIES];
    static uint16_t entryLen[ENTRIES];
    static uint8_t entryFrame[ENTRIES];                     // the screen frame it was last drawn in
    static uint8_t entries = 0;
    static uint16_t top = 0;

    // Keeps what was drawn in the last `frames` screen frames, moved down.

    static void keepRecent(uint8_t frames) {

        uint8_t n = 0;
        uint16_t at = 0;

        for (uint8_t i = 0; i < entries; i++) {

            if ((uint8_t)(frameNo - entryFrame[i]) >= frames) {
                continue;
            }

            if (entryAt[i] != at) {
                memmove(arena + at, arena + entryAt[i], entryLen[i]);
            }

            entryKey[n] = entryKey[i];
            entryAt[n] = at;
            entryLen[n] = entryLen[i];
            entryFrame[n] = entryFrame[i];
            at += entryLen[i];
            n++;

        }

        entries = n;
        top = at;

    }

    static uint8_t *allocate(uint16_t key, uint16_t len) {

        len = (len + 3) & ~3u;

        // Full: let go of the oldest first, and only as many as it takes. If
        // what this frame and the last drew fills it, the newest goes: the
        // rest are still there for the next frame. (All fit: make_data.py.)

        for (uint8_t keep = 64; entries == ENTRIES || top + len > ARENA_SIZE; keep >>= 1) {
            if (keep >= 2) {
                keepRecent(keep);
            }
            else {
                top = entryAt[--entries];
            }
        }

        entryKey[entries] = key;
        entryAt[entries] = top;
        entryLen[entries] = len;
        entryFrame[entries] = frameNo;
        entries++;

        uint8_t *p = arena + top;
        top += len;
        return p;

    }


    // -------------------------------------------------------------------------
    //  Drawing a record.

    enum : uint8_t { RX, RY, RW, RH, RFMT, RPAL01, RPAL23, RROW, RHEAD };

    static inline void plot(uint8_t *row, int16_t x, uint8_t c) {

        uint8_t *p = row + (x >> 1);
        *p = (x & 1) ? (uint8_t)((*p & 0x0F) | (c << 4)) : (uint8_t)((*p & 0xF0) | c);

    }

    // One row, 4 bits a pixel: the source's pixels i to end - 1, pixel 0 at sx.

    RAMFUNC(row4) static void row4(const uint8_t *src, uint8_t *fb, int16_t sx, int16_t i, int16_t end) {

        src += i >> 1;

        if ((i & 1) && i < end) {
            const uint8_t c = *src++ >> 4;
            if (c != 15) {
                plot(fb, sx + i, c);
            }
            i++;
        }

        uint8_t *d = fb + ((sx + i) >> 1);
        int16_t n = (end - i) >> 1;

        if (!(sx & 1)) {

            // Pixels land on the same half of a byte as they come from.

            for (; n > 0; n--, d++) {

                const uint8_t two = *src++;

                if ((two & 0x0F) == 0x0F) {
                    if (two != 0xFF) {
                        *d = (*d & 0x0F) | (two & 0xF0);
                    }
                }
                else if (two >= 0xF0) {
                    *d = (*d & 0xF0) | (two & 0x0F);
                }
                else {
                    *d = two;
                }

            }

        }
        else if (n > 0) {

            // Or on the other: each byte gets the last one's right pixel and
            // this one's left.

            uint8_t right = *d & 0x0F;

            do {

                const uint8_t two = *src++;

                if ((two & 0x0F) == 0x0F) {
                    *d = (*d & 0xF0) | right;
                }
                else {
                    *d = (uint8_t)(two << 4) | right;
                }

                d++;
                right = two >= 0xF0 ? *d & 0x0F : two >> 4;

            } while (--n);

            *d = (*d & 0xF0) | right;

        }

        if ((end - i) & 1 && i < end) {
            const uint8_t c = *src & 0x0F;
            if (c != 15) {
                plot(fb, sx + end - 1, c);
            }
        }

    }

    // One row, 2 bits a pixel, to 4: `two` has each pair of pixels' byte.

    RAMFUNC(expand) static void expand(const uint8_t *src, uint8_t *dst, uint8_t n, const uint8_t *two) {

        while (n--) {
            const uint8_t four = *src++;
            *dst++ = two[four & 15];
            *dst++ = two[four >> 4];
        }

    }

    // The parchment scroll, any size (art/ui/Scroll.png is 56 x 64): its top and
    // bottom 18 rows, the rollers and the shaded paper by them, are drawn once;
    // the plain paper between them (rows 18 to 45) is repeated. So are the
    // columns between its edges. A scroll still opening shows less of each end.
    // Each row of the picture goes to all its places at once: it is decoded once.

    static int16_t scrollW = 0, scrollH;                    // while it is drawn

    static void scrollRow(const uint8_t *src, const uint8_t *rec, int16_t r, int16_t x, int16_t y) {

        constexpr int16_t W = 56, H = 64, End = 18, Body = H - 2 * End, Edge = 20, Middle = W - 2 * Edge;

        const int16_t end = scrollH / 2 < End ? scrollH / 2 : End;
        int16_t to = r + rec[RY], step = scrollH;

        if (to >= H - end) {
            to += scrollH - H;
        }
        else if (to >= end) {
            if (to >= end + Body || to >= scrollH - end) {
                return;
            }
            step = Body;
        }

        do {

            for (int16_t left = 0; left < scrollW;) {

                // The left edge, a piece of the middle, or the right edge.

                const int16_t right = scrollW - Edge;
                const int16_t from = (left == 0 ? 0 : left >= right ? W - Edge : Edge) - rec[RX];
                int16_t wide = (left == 0 || left >= right) ? Edge : Middle;

                if (left < right && left + wide > right) {
                    wide = right - left;
                }

                row4(src, gfx_fb + (y + to) * GFX_FB_STRIDE, x + left - from, from < 0 ? 0 : from, from + wide < rec[RW] ? from + wide : rec[RW]);
                left += wide;

            }

            to += step;

        } while (to < scrollH - end);

    }

    static void blit(const uint8_t *rec, int16_t x, int16_t y) {

        if (rec[RFMT] == 0) {
            return;
        }

        const int16_t sx = x + rec[RX], sy = y + rec[RY];
        int16_t r0 = Screen::clipY0 > sy ? Screen::clipY0 - sy : 0;
        int16_t r1 = Screen::clipY1 < sy + rec[RH] ? Screen::clipY1 - sy : rec[RH];
        const int16_t i0 = Screen::clipX0 > sx ? Screen::clipX0 - sx : 0;
        const int16_t i1 = Screen::clipX1 < sx + rec[RW] ? Screen::clipX1 - sx : rec[RW];

        if (scrollW) {
            r0 = 0;
            r1 = rec[RH];
        }

        if (i0 >= i1 || r0 >= r1) {
            return;
        }

        gfx_waitRow(scrollW ? GFX_H : sy + r1);

        const uint8_t stride = rec[RROW];
        const uint8_t fmt = rec[RFMT];
        const uint8_t *src = rec + RHEAD;
        uint8_t *fb = gfx_fb + (sy + r0) * GFX_FB_STRIDE;
        uint8_t row[GFX_FB_STRIDE], two[16];
        Rle rle;

        if (fmt == 2) {

            const uint16_t pal = rec[RPAL01] | rec[RPAL23] << 8;

            for (uint8_t i = 0; i < 16; i++) {
                two[i] = (pal >> (i & 3) * 4 & 15) | (pal >> (i >> 2) * 4 & 15) << 4;
            }

        }

        // (Run-length coded: the rows above the clip are decoded too, and dropped.)

        for (int16_t r = fmt == 5 ? 0 : r0; r < r1; r++) {

            const uint8_t *line = row;

            if (fmt == 5) {
                src = decode(rle, src, row, stride);
                if (r < r0) {
                    continue;
                }
            }
            else {
                line = src + r * stride;
                if (fmt == 2) {
                    expand(line, row, stride, two);
                    line = row;
                }
            }

            if (scrollW) {
                scrollRow(line, rec, r, x, y);
            }
            else {
                row4(line, fb, sx, i0, i1);
                fb += GFX_FB_STRIDE;
            }

        }

    }

    void draw(int16_t x, int16_t y, Picture picture, uint8_t frame) {

        if (state != Status::OK || picture >= Picture::None) {
            return;
        }

        // Its place in the file, in sixteens of bytes (scripts/make_data.py).

        const uint16_t *place = Tables::PictureAt + (uint8_t)picture;
        const uint8_t room = Tables::FrameRoom[(uint8_t)picture];
        const uint8_t each = room <= 32 ? 32 / room : 1;
        const uint16_t first = (*place & 2047) + (room <= 32 ? frame / each : frame * ((room + 31) / 32));

        // (Off the screen, or no such frame.)
        if (x >= Screen::clipX1 || y >= Screen::clipY1 || x + (*place >> 11) * 8 <= Screen::clipX0 || first >= (place[1] & 2047)) {
            return;
        }

        const uint16_t key = first * 32 + frame % each * room;

        for (uint8_t i = 0; i < entries; i++) {
            if (entryKey[i] == key) {
                entryFrame[i] = frameNo;
                blit(arena + entryAt[i], x, y);
                return;
            }
        }

        const uint32_t at = key * 16u;
        uint8_t head[RHEAD];
        read(at, head, RHEAD);

        const uint16_t len = head[RFMT] == 5 ? head[RPAL01] | head[RPAL23] << 8 : head[RH] * head[RROW];
        uint8_t *dst = allocate(key, RHEAD + len);

        memcpy(dst, head, RHEAD);
        read(at + RHEAD, dst + RHEAD, len);
        blit(dst, x, y);

    }


    void drawScroll(int16_t x, int16_t y, int16_t w, int16_t h) {

        scrollW = w;
        scrollH = h;
        draw(x, y, Picture::Scroll);
        scrollW = 0;

    }


    // -------------------------------------------------------------------------

    void newFrame() {

        blockTag[0] = blockTag[1] = NONE;
        frameNo++;

    }

    Status begin() {

        entries = 0;
        top = 0;
        blockTag[0] = blockTag[1] = NONE;

        gfx_wait();
        uint8_t *buf = gfx_chunkScratch();

        why = sd::init() ? fat::mount(buf) : fat::E_READ;

        if (why != fat::OK) {
            state = Status::NoCard;
            return state;
        }

        // In the top folder; or, if the game's sdcard folder was copied whole, in that.

        fat::File dir, f;
        int8_t n = fat::find("CHAKANA DAT", f, buf);

        if (n == fat::E_NOTFOUND && fat::folder("SDCARD     ", dir, buf) == fat::OK) {
            n = fat::match(dir, "CHAKANA DAT", 0, f, nullptr, buf);
        }

        if (n == fat::OK) {
            n = fat::runs(f, runs, RUNS, buf);
        }

        if (n <= 0) {
            why = (n == 0 ? fat::E_CHAIN : n);              // (0 runs: an empty file)
            nRuns = 0;
            state = Status::NoFile;
            return state;
        }

        nRuns = n;

        // Block 0: "CHK1", then the signature scripts/make_data.py gave this build.

        if (!fat::read(runs, nRuns, 0, buf)) {
            why = fat::E_READ;
            state = Status::ReadError;
            return state;
        }

        uint32_t sig;
        memcpy(&sig, buf + 4, 4);

        why = memcmp(buf, "CHK1", 4) != 0 ? 1 : (sig != Tables::Signature ? 2 : 0);
        state = why ? Status::WrongFile : Status::OK;
        return state;

    }

    Status status() {

        return state;

    }

    int8_t detail() {

        return why;

    }

}
