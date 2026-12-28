#!/usr/bin/env python3
"""Makes docs/cart.png, the game's picture in CHGame's visual menu (128 x 128):
the title screen without its menu, from the PNGs in art/.

    python3 scripts/make_cart.py

The menu allows 11 colours besides its own four (#FFF4D6, #808080, #000000,
#D62020: the SDK's spec/card.md), so the game's ink, cream and red become
those; if there are still more than 11, the least used become the nearest of
the rest. Run it again after changing the art, or paint docs/cart.png by hand
instead (and stop running this).
"""
import sys
from collections import Counter
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
from make_data import pixels  # noqa: E402
from palette import PAL, CLEAR  # noqa: E402

INK, CREAM, RED = 0, 2, 5
MENU_CREAM, MENU_GREY, MENU_BLACK, MENU_RED = (255, 244, 214), (128, 128, 128), (0, 0, 0), (214, 32, 32)
TO_MENU = {INK: MENU_BLACK, CREAM: MENU_CREAM, RED: MENU_RED}
MENU = {MENU_CREAM, MENU_GREY, MENU_BLACK, MENU_RED}

# As title_Render() (src/Title.cpp) places them: picture, x, y, height of a frame (0: all).
SCENE = [("scenery/Background", 0, -5, 0, 0), ("scenery/Palm1", 8, 78, 0, 0), ("scenery/Palm2", 84, 78, 0, 0),
         ("ui/Logo", 1, 5, 0, 0), ("ui/Chakana", 48, 58, 32, 32)]


def nearest(p, colours):
    return min(colours, key=lambda c: sum((a - b) ** 2 for a, b in zip(p, c)))


def main():
    cart = Image.new("RGB", (128, 128), MENU_BLACK)

    for name, x0, y0, fw, fh in SCENE:
        w, h, px = pixels(ROOT / "art" / f"{name}.png")
        for y in range(fh or h):
            for x in range(fw or w):
                c = px[y * w + x]
                if c != CLEAR and 0 <= x0 + x < 128 and 0 <= y0 + y < 128:
                    cart.putpixel((x0 + x, y0 + y), TO_MENU.get(c, PAL[c]))

    # Too many colours: the least used become the nearest of the rest, until 11 are left.
    while True:
        counts = Counter(p for p in cart.getdata() if p not in MENU)
        if len(counts) <= 11:
            break
        rare = min(counts, key=counts.get)
        into = nearest(rare, [c for c in set(cart.getdata()) if c != rare])
        print(f"  merged {rare} ({counts[rare]} px) into {into}")
        cart.putdata([into if p == rare else p for p in cart.getdata()])

    (ROOT / "docs").mkdir(exist_ok=True)
    cart.save(ROOT / "docs" / "cart.png")
    print(f"docs/cart.png: {len(set(cart.getdata()) - MENU)} colours of its own")


if __name__ == "__main__":
    main()
