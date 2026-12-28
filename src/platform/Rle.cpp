#include "Rle.h"

#include <CHGame.h>

RAMFUNC(rle) const uint8_t *decode(Rle &rle, const uint8_t *src, uint8_t *dst, uint8_t n) {

    while (n) {

        uint8_t k;

        if (rle.run) {

            const uint8_t value = rle.value;
            k = rle.run < n ? rle.run : n;
            rle.run -= k;
            n -= k;

            for (; k && ((uintptr_t)dst & 3); k--) {
                *dst++ = value;
            }

            for (; k >= 4; k -= 4, dst += 4) {
                *(uint32_t *)dst = value * 0x01010101u;
            }

            while (k--) {
                *dst++ = value;
            }

        }
        else if (rle.literal) {

            k = rle.literal < n ? rle.literal : n;
            rle.literal -= k;
            n -= k;

            while (k--) {
                *dst++ = *src++;
            }

        }
        else {

            k = *src++;

            if (k < 128) {
                rle.literal = k + 1;
            }
            else {
                rle.run = k - 126;
                rle.value = *src++;
            }

        }

    }

    return src;

}
