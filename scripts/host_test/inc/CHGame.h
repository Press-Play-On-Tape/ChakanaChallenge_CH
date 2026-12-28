#pragma once
// Host stand-ins for the parts of CHGame and CHGfx Chakana Challenge uses
// (src/platform): enough to run it on a Mac and see its frames (run.sh).
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define A_BUTTON      (1u << 0)
#define B_BUTTON      (1u << 1)
#define UP_BUTTON     (1u << 2)
#define DOWN_BUTTON   (1u << 3)
#define LEFT_BUTTON   (1u << 4)
#define RIGHT_BUTTON  (1u << 5)
#define START_BUTTON  (1u << 6)
#define SELECT_BUTTON (1u << 7)

#define RAMFUNC(name)

struct HostChGame {
    uint32_t frameCount = 0;
    uint8_t now = 0;
    uint8_t fps = 60;
    void boot() {}
    bool nextFrame() { frameCount++; return true; }
    uint8_t polled = 0;                 // as the library: nothing is pressed until it is polled
    void pollButtons() { polled = now; }
    uint8_t buttons() const { return polled; }
    uint8_t injected = 0;
    void setFrameRate(uint8_t f) { fps = f; }
};
extern HostChGame chgame;

#define GFX_W 128
#define GFX_H 128
#define GFX_FB_STRIDE (GFX_W / 2)
#define GFX_FB_BYTES (GFX_FB_STRIDE * GFX_H)
enum : uint8_t { GFX_16BPP = 0, GFX_12BPP = 1 };
enum : uint8_t { GFX_DIV2 = 2 };
extern uint8_t gfx_fb[GFX_FB_BYTES];
inline void gfx_begin(uint8_t, uint8_t) {}
void gfx_setPalette(const uint16_t *rgb565, uint8_t count);
void gfx_clear(uint8_t c);
void gfx_resetClip();
void gfx_pixel(int x, int y, uint8_t c);
void gfx_hline(int x, int y, int w, uint8_t c);
void gfx_text(int x, int y, const char *s, uint8_t c);
uint8_t *gfx_chunkScratch();
void gfx_flushAsync();
void gfx_wait();
void gfx_waitRow(int y);
inline void gfx_flush() { gfx_flushAsync(); gfx_wait(); }       // blocking
extern uint16_t gfx_panel[GFX_W * GFX_H];        // what the panel shows (RGB565): only flushes change it

namespace audio {
    struct Step { uint8_t hz, endHz, ms; };
    struct Effect { const Step *steps; uint8_t n, flags; };
    enum MusicMode : uint8_t { MUSIC_OFF, ARPEGGIO, LEAD };
    extern int effects;
    extern const uint8_t *score;                 // what is playing
    extern bool isOn;
    inline uint8_t count = 0;
    inline void begin(const Effect *e, uint8_t n, bool o = true) { if (!e || !n) { fprintf(stderr, "no effects table\n"); abort(); } count = n; isOn = o; }
    inline void setOn(bool o) { isOn = o; }
    inline void setMusic(uint8_t) {}
    void sfx(uint8_t id);
    template <class E> inline void sfx(E e) { sfx((uint8_t)e); }
    void music(const uint8_t *m, bool loop = true);
    inline void stopMusic() { score = nullptr; }
    inline void update() {}
}
#define AUDIO_STEP(hz, end, ms) { (uint8_t)(((hz) + 10) / 20), (uint8_t)(((end) + 10) / 20), (uint8_t)(((ms) + 1) / 2) }
#define AUDIO_REST(ms) { 0, 0, (uint8_t)(((ms) + 1) / 2) }
#define AUDIO_STEPS(name) static const audio::Step name[]
#define AUDIO_EFFECT(steps, flags) { steps, (uint8_t)(sizeof(steps) / sizeof((steps)[0])), (uint8_t)(flags) }

namespace save {
    constexpr uint32_t magic(const char (&s)[5]) { return (uint32_t)(uint8_t)s[0] | (uint32_t)(uint8_t)s[1] << 8 | (uint32_t)(uint8_t)s[2] << 16 | (uint32_t)(uint8_t)s[3] << 24; }
    extern int stores;
    bool available();
    const void *read(uint32_t magic, uint8_t version, uint16_t size, uint8_t *flag = nullptr);
    void put(const void *p, int n);
    template <class T> bool load(uint32_t m, uint8_t v, T &d) { const void *p = read(m, v, sizeof(T)); if (!p) return false; memcpy(&d, p, sizeof(T)); return true; }
    template <class T> bool store(uint32_t, uint8_t, const T &d) { static_assert(sizeof(T) <= 244); put(&d, sizeof(T)); return true; }
}
