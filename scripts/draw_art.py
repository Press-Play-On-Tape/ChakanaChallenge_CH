#!/usr/bin/env python3
"""Drew the first coloured PNGs in art/, from the Arduboy's four greys.

    python3 scripts/draw_art.py                     only pictures that are missing
    python3 scripts/draw_art.py --force Crate_01    redraw the ones named

It NEVER replaces a PNG that exists unless it is named after --force: the
PNGs are the originals now, to be edited by hand. (`--force all` really does
redraw everything.) After editing a PNG, run make_data.py, not this.

original/images/ has the greys: 0 black, ~67 dark, ~154 light, 255 white,
and pink or transparent for see-through. Most pictures map each grey to a
colour; people, flames and the map are worked out from what each part is.
"""
import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageFilter

sys.path.insert(0, str(Path(__file__).resolve().parent))
from palette import PAL, CLEAR  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "original" / "images"
ART = ROOT / "art"

INK, WHITE, CREAM, GOLD, ORANGE, RED, DBROWN, BROWN, SAND, DGREEN, GREEN, LGREEN, DBLUE, BLUE, PBLUE = range(15)
B4 = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


# -----------------------------------------------------------------------------
#  Canvas helpers: a picture is a list of rows of palette numbers.

def blank(w, h, c=CLEAR):
    return [[c] * w for _ in range(h)]


def greys(rel):
    """original/images/<rel> as 0 black, 1 dark, 2 light, 3 white, None clear."""
    im = Image.open(SRC / rel).convert("RGBA")

    def level(p):
        r, g, b, a = p
        if a < 128 or (r > 200 and b > 150 and g < 160):
            return None
        v = (r + g + b) // 3
        return 0 if v < 35 else 1 if v < 110 else 2 if v < 215 else 3
    return [[level(im.getpixel((x, y))) for x in range(im.width)] for y in range(im.height)]


def tone(rel, dark, light, white, black=INK):
    m = {None: CLEAR, 0: black, 1: dark, 2: light, 3: white}
    return [[m[v] for v in row] for row in greys(rel)]


def crop(px, x, y, w, h):
    return [row[x:x + w] for row in px[y:y + h]]


def paste(dst, src, x, y):
    for j, row in enumerate(src):
        for i, c in enumerate(row):
            if c != CLEAR and 0 <= y + j < len(dst) and 0 <= x + i < len(dst[0]):
                dst[y + j][x + i] = c


def at(px, x, y, other=None):
    return px[y][x] if 0 <= y < len(px) and 0 <= x < len(px[0]) else other


def frames(px, w, h):
    return [(x, y) for y in range(0, len(px), h) for x in range(0, len(px[0]), w)]


# -----------------------------------------------------------------------------
#  Temple stone, wood and plants

def stone(rel, fw=16, fh=16):
    """Sandstone: the two greys are lit and shaded faces; then lit upper
    edges, dark lower ones and a little grain, frame by frame."""
    g = greys(rel)
    out = tone(rel, BROWN, SAND, CREAM)
    for fx, fy in frames(g, fw, fh):
        def v(x, y):
            return g[fy + y][fx + x] if 0 <= x < fw and 0 <= y < fh else 0
        for y in range(fh):
            for x in range(fw):
                c = v(x, y)
                if c == 2 and v(x, y - 1) in (0, None):
                    out[fy + y][fx + x] = CREAM
                elif c == 2 and v(x + 1, y) in (0, None):
                    out[fy + y][fx + x] = CREAM
                elif c == 1 and (v(x, y + 1) in (0, None) or v(x - 1, y) in (0, None)):
                    out[fy + y][fx + x] = DBROWN
                elif c == 1 and (x * 7 + y * 13) % 37 == 0:
                    out[fy + y][fx + x] = DBROWN
                elif c == 2 and (x * 11 + y * 5) % 41 == 0:
                    out[fy + y][fx + x] = BROWN
    return out


def stone_with_weed(rel):
    """Stone with a weed in front: the weed is the light grey outlined in
    black in the lower half that plain stone doesn't have."""
    plain, g = greys("Crates/Crate_01.png"), greys(rel)
    out = stone("Crates/Crate_01.png")
    for y in range(16):
        for x in range(16):
            if g[y][x] != plain[y][x]:
                out[y][x] = {0: INK, 1: GREEN, 2: LGREEN, 3: LGREEN}[g[y][x]]
    return out


def rollers(rel):
    out = stone(rel)
    g = greys(rel)
    for y in range(5):
        for x in range(len(out[0])):
            out[y][x] = {0: INK, 1: DBLUE, 2: PBLUE, 3: WHITE}[g[y][x]]
    return out


def ladder(rel):
    return tone(rel, BROWN, SAND, CREAM, DBROWN if False else INK)


def spring(rel):
    out, g = stone(rel), greys(rel)
    for y in range(8):
        for x in range(16):
            if g[y][x] is not None:
                out[y][x] = {0: INK, 1: RED, 2: RED, 3: CREAM}[g[y][x]]
    return out


def water(rel):
    """Water tiles: the surface's foam, then the sea; bubbles above it."""
    g = greys(rel)
    out = tone(rel, BLUE, PBLUE, WHITE, BLUE)
    for fx, fy in frames(g, 16, 16):
        for y in range(16):
            for x in range(16):
                v = g[fy + y][fx + x]
                if v == 0:
                    out[fy + y][fx + x] = INK if y < 8 else (WHITE if y < 12 else DBLUE)
                elif v == 1 and y >= 13 and (x + y) % 2:
                    out[fy + y][fx + x] = DBLUE
    return out


def head_centre(g, fx, fy):
    """The middle of the hair (the biggest dark patch) in a 16 x 16 frame."""
    pts = [(x, y) for y in range(16) for x in range(16) if g[fy + y][fx + x] == 1]
    best, seen = [], set()
    for p in pts:
        if p in seen:
            continue
        todo, comp = [p], []
        seen.add(p)
        while todo:
            x, y = todo.pop()
            comp.append((x, y))
            for q in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if q not in seen and q in pts:
                    seen.add(q)
                    todo.append(q)
        if len(comp) > len(best):
            best = comp
    if len(best) < 8:
        return None
    return sum(x for x, _ in best) / len(best), sum(y for _, y in best) / len(best)


def player():
    """Dark hair, cream skin, a red poncho; flames are flames."""
    g = greys("Players/Player.png")
    out = blank(256, 144)
    base = {True: (4, 0), False: (12, 0)}
    for n, (fx, fy) in enumerate(frames(g, 16, 16)):
        burning = 64 <= n < 88
        sword = 120 <= n < 128
        hc = head_centre(g, fx, fy)
        bx = (4 if n < 76 else 12) * 16
        for y in range(16):
            for x in range(16):
                v = g[fy + y][fx + x]
                if v is None:
                    continue
                c = {0: INK, 1: DBROWN, 2: RED, 3: CREAM}[v]
                if v == 1 and hc and math.hypot(x - hc[0], y - hc[1]) > 7.2:
                    c = BROWN
                if sword and v in (1, 2) and y > 6 and (x >= 11 if n < 124 else x <= 4):
                    c = PBLUE if v == 2 else DBLUE
                hair = burning and (n - 64) % 12 < 4 and y < 8 and v in (0, 1)
                if burning and not hair and not (y < 9 and v == g[y][bx + x]):
                    c = {0: RED, 1: RED, 2: ORANGE, 3: GOLD}[v]
                    if v == 3 and y >= 13 and 5 <= x <= 10:
                        c = WHITE
                out[fy + y][fx + x] = c
    return out


def enemy():
    """Black hair, tan skin, blue cloth; steel and bow bright; stone crosses."""
    g = greys("Players/Enemy.png")
    out = blank(256, 96)
    for n, (fx, fy) in enumerate(frames(g, 16, 16)):
        col, row = n % 16, n // 16
        hc = head_centre(g, fx, fy)
        cross = row >= 2 and 8 <= col <= 12
        for y in range(16):
            for x in range(16):
                v = g[fy + y][fx + x]
                if v is None:
                    continue
                if v == 3:
                    c = WHITE
                elif v == 0:
                    c = INK
                elif cross:
                    c = PBLUE if v == 2 else DBLUE
                elif v == 1:
                    c = DGREEN if hc and math.hypot(x - hc[0], y - hc[1]) < 6.5 else DBLUE
                else:
                    c = SAND if hc and math.hypot(x - hc[0], y - hc[1]) < 5.6 else BLUE
                out[fy + y][fx + x] = c
    return out


# -----------------------------------------------------------------------------
#  Things

def flame(rel):
    return tone(rel, RED, ORANGE, GOLD, RED)


def gold(rel, white=CREAM):
    g = greys(rel)
    return [[{None: CLEAR, 0: INK, 1: ORANGE, 2: GOLD, 3: white}[v] for v in row] for row in g]


def steel_and_wood(rel, split):
    """Tools: a wooden handle (split says where) and a steel head."""
    g = greys(rel)
    out = blank(len(g[0]), len(g))
    for y, row in enumerate(g):
        for x, v in enumerate(row):
            if v is None:
                continue
            wood = split(x % 16, y % 16)
            out[y][x] = ({0: INK, 1: DBROWN, 2: BROWN, 3: SAND} if wood else {0: INK, 1: DBLUE, 2: PBLUE, 3: WHITE})[v]
    return out


def potion():
    g = greys("Items/Item_10.png")
    out = blank(144, 16)
    for y in range(16):
        for x in range(144):
            v = g[y][x]
            if v is not None:
                body = y % 16 >= 8 or x >= 128
                out[y][x] = ({0: INK, 1: RED, 2: ORANGE if y == 10 else RED, 3: WHITE} if body else {0: INK, 1: PBLUE, 2: PBLUE, 3: WHITE})[v]
    return out


def crate():
    """The mystery crate: planks, and a red Inca band across it."""
    return tone("Items/Item_07.png", BROWN, SAND, CREAM)


def puffs():
    """Three rows: the pick-up puff, the +5 heart, the landing dust."""
    g = greys("Items/Item_02.png")
    maps = [{0: INK, 1: PBLUE, 2: WHITE, 3: WHITE}, {0: INK, 1: CREAM, 2: RED, 3: WHITE}, {0: DBROWN, 1: BROWN, 2: SAND, 3: CREAM}]
    return [[CLEAR if v is None else maps[y // 16][v] for v in row] for y, row in enumerate(g)]


def lifesaver(rel):
    """White and red quarters."""
    g = greys(rel)
    return [[{None: CLEAR, 0: INK, 1: RED, 2: RED, 3: WHITE}[v] for v in row] for row in g]


def ball():
    """A stone ball, then the dust where it lands."""
    g = greys("Trebochet_Ball.png")
    return [[{None: CLEAR, 0: INK, 1: BROWN, 2: SAND, 3: PBLUE}[v] for v in row] for row in g]


def portal():
    """Stone with a gold ring that opens on the dark."""
    g = greys("Items/Item_20.png")
    return [[{None: CLEAR, 0: INK, 1: BROWN, 2: SAND, 3: GOLD}[v] for v in row] for row in g]


def buzz():
    """The amulet's sparkle round the player."""
    return tone("Buzz.png", ORANGE, GOLD, WHITE, ORANGE)


# -----------------------------------------------------------------------------
#  Scenery

def palm(rel):
    """Green fronds and a brown trunk: the trunk is the white below the crown."""
    im = Image.open(SRC / rel).convert("RGBA")
    g = greys(rel)
    h, w = len(g), len(g[0])
    crown = {48: 26, 24: 11}[h]
    out = blank(w, h)
    for y in range(h):
        for x in range(w):
            v = g[y][x]
            if v is None:
                continue
            near = [at(g, x + i, y + j) for i in (-1, 0, 1) for j in (-1, 0, 1)]
            trunk = y >= crown or (v == 3 and y > crown * 0.5 and near.count(3) >= 5)
            if y >= h - 2 and v == 0:
                out[y][x] = DGREEN
            elif trunk and not (h == 48 and y < 36 and v in (1, 2) and near.count(3) < 2):
                out[y][x] = {0: INK, 1: DBROWN, 2: BROWN, 3: SAND}[v]
            else:
                out[y][x] = {0: INK, 1: GREEN, 2: LGREEN if near.count(3) or (x + y) % 3 else GREEN, 3: LGREEN}[v]
    return out


def wave_height(x, parts):
    return sum(a * math.sin(2 * math.pi * (k * x / 128 + p)) for a, k, p in parts)


def dither(x, y, v, ramp):
    """v in 0..1 along a ramp of colours, as a two-pixel checker between them
    (whole rows of it pack small)."""
    f = max(0.0, min(0.9999, v)) * (len(ramp) - 1)
    i = int(f)
    r = f - i
    return ramp[i + 1] if r > 0.66 or (r > 0.33 and (x + y) % 2) else ramp[i]


def fade(x, y, y0, y1, a, b, waves):
    """From a to b between about rows y0 and y1: a checker of the two, with a
    few thinner rows either side, that rises and falls like haze so that no
    edge runs straight across. (Pairs of pixels alike along a row pack small.)"""
    level = (y + wave_height(x // 4 * 4, waves) - y0) / (y1 - y0)
    if level < 0 or level >= 1:
        return a if level < 0 else b
    dots = (x + y) % 2 == 0
    if level < 0.3:
        return b if dots and y % 2 == 0 else a
    if level >= 0.7:
        return a if dots and y % 2 == 0 else b
    return b if dots else a


def background():
    """New: 128 x 133, repeating sideways. Sky, clouds, the Andes in snow,
    jungle hills with Inca terraces, and the grass the temples stand on."""
    rnd = random.Random(11)
    W, H = 128, 133
    px = blank(W, H, BLUE)
    for y in range(H):
        for x in range(W):
            px[y][x] = fade(x, y, 28, 48, BLUE, PBLUE, [(3.5, 1, 0.15), (2, 2, 0.6)])
            if y > 62:
                px[y][x] = dither(x, y, (y - 62) / 16, [PBLUE, CREAM])
    # Clouds: flat bottoms, round tops.
    for cx, cy, s in ((18, 17, 11), (58, 32, 8), (96, 12, 13), (118, 38, 7)):
        for bx, by, r in ((0, 0, s * 0.42), (-s * 0.6, 1, s * 0.28), (s * 0.6, 1, s * 0.3), (s * 1.05, 2, s * 0.18), (-s * 1.0, 2, s * 0.17)):
            for y in range(int(cy + by - r) - 1, cy + 3):
                for x in range(int(cx + bx - r) - 1, int(cx + bx + r) + 2):
                    if math.hypot(x - cx - bx, (y - cy - by) * 1.1) <= r and y <= cy + 2 and 0 <= y:
                        px[y][x % W] = PBLUE if y == cy + 2 and (px[y][x % W] != WHITE) else WHITE
    # The Andes, far ones first: light from the left, snow above the snow line.
    for cx, top, slope in ((40, 60, 0.75), (98, 58, 0.8), (124, 64, 0.8), (12, 48, 0.9), (68, 42, 0.95), (110, 68, 0.8), (38, 72, 0.7)):
        for x0 in range(cx - 64, cx + 64):
            d, x = x0 - cx, x0 % W
            t = top + abs(d) * slope + 1.2 * math.sin(d * 0.8 + cx) * min(1, abs(d) / 5)
            for y in range(max(0, int(t)), 100):
                lit = d < (y - top) * 0.22 + 1.6 * math.sin(y * 0.5 + top)
                if y < top + 9 + 2.4 * math.sin(d * 0.9 + top) + abs(d) * 0.35:
                    c = WHITE if lit else PBLUE
                else:
                    c = BLUE if lit or (y > 84 and (x + y) % 2) else DBLUE
                px[y][x] = c
    # Jungle hills: two rows of them, the near one darker, treetops lumpy.
    for x in range(W):
        far = 86 + wave_height(x, [(4, 1, 0.1), (2.5, 3, 0.4), (0.9, 13, 0.2)])
        near = 96 + wave_height(x, [(3, 2, 0.6), (1.5, 5, 0.1), (0.9, 16, 0.5)])
        for y in range(int(far), 112):
            c = GREEN if y < far + 1.5 else DGREEN if (x // 2 + y) % 5 else GREEN
            if y >= near:
                c = GREEN if y < near + 1 else DGREEN
            px[y][x] = c
    # Terraces on a hillside: stone steps with green between, and a small temple on top.
    for i in range(4):
        y = 85 + i * 4
        x0, x1 = 76 - i * 4, 96 + i * 4
        for x in range(x0, x1):
            px[y][x] = SAND
            px[y + 1][x] = BROWN
            px[y + 2][x] = px[y + 3][x] = LGREEN if i % 2 else GREEN
    for y, x0, x1 in ((82, 80, 92), (79, 82, 90)):
        for x in range(x0, x1):
            px[y][x] = CREAM
            px[y + 1][x] = SAND
            px[y + 2][x] = BROWN
    for y in (80, 81):
        px[y][85] = px[y][86] = INK
    # The grass: a lit edge, tufts and flowers, darker towards the front.
    for x in range(W):
        top = 105 + wave_height(x, [(1.8, 1, 0.3), (1.0, 2, 0.8)])
        for y in range(int(top), H):
            c = LGREEN if y < top + 1 else GREEN
            if y > 115:
                c = fade(x, y, 119, 134, GREEN, DGREEN, [(2, 1, 0.5), (0.8, 3, 0.2)])
            px[y][x] = c
    for _ in range(26):
        x, y = rnd.randrange(W), rnd.randrange(109, 122)
        for i, j in ((0, 0), (1, -1), (2, 0)):
            px[y + j][(x + i) % W] = LGREEN if rnd.random() < 0.5 else DGREEN
    for _ in range(7):
        x, y = rnd.randrange(W), rnd.randrange(110, 122)
        px[y][x] = rnd.choice([GOLD, RED, WHITE])
    return px


def waves():
    """The sea lapping at the front of the beach: 6 stages of 128 x 8."""
    out = blank(128, 48)
    for f in range(6):
        deep = [6, 7, 8, 7, 4, 2][f]
        for x in range(128):
            top = 8 - deep + wave_height(x, [(1.0, 2, f / 6), (0.7, 5, -f / 6)])
            for y in range(8):
                if y >= top:
                    out[f * 8 + y][x] = WHITE if y < top + 1 else PBLUE if y < top + 2 else BLUE if y < 6 or (x + y) % 2 else DBLUE
    return out


def boat():
    g = greys("BoatEnters/Boat.png")
    h, w = len(g), len(g[0])
    out = blank(w, h)
    for y in range(h):
        for x in range(w):
            v = g[y][x]
            if v is None:
                continue
            hull = y >= 43
            if hull:
                out[y][x] = {0: INK, 1: DBROWN, 2: BROWN, 3: SAND}[v]
                if v == 0 and at(g, x, y - 1) == 0 and at(g, x, y + 1) == 0:
                    out[y][x] = DBROWN
            else:
                mast = 14 <= x <= 23 and v in (1, 2) and y < 43
                out[y][x] = {0: INK, 1: BROWN if mast else SAND, 2: BROWN if mast else CREAM, 3: WHITE}[v]
    # The man in it is drawn by the game: take the painted one out.
    for y in range(28, 44):
        for x in range(0, 9):
            if y < 43:
                out[y][x] = CLEAR
    return sail_top(out)


def sail_top(low):
    """The Arduboy's screen cut the sails off flat: this carries them on, up
    their own curves, to the top of the mast, with a pennant."""
    more, top = 44, 37
    out = blank(len(low[0]), more) + low
    for n in range(1, top + 1):
        y = more - n
        left, right = round(6 + 0.3 * n), round(51 - 0.72 * n - 0.0025 * n * n)
        for x in range(left, right + 1):
            out[y][x] = INK if x == right or x == left else WHITE
        for x in range(right - 1, round(51 - 0.72 * (n + 1) - 0.0025 * (n + 1) ** 2), -1):
            out[y][x] = INK                             # (no gaps where the edge steps by two)
        # The sail's shade by the mast, narrower as it climbs.
        for x in range(max(left + 1, 14 + n // 4), min(right, 22 - n // 5)):
            out[y][x] = BROWN if n < 9 and x < 21 - n // 3 else CREAM
    for y in range(more):                               # the far sail's edge, lower down
        if low[y][0] == CLEAR and y < 15:
            x = next(x for x in range(20) if low[y][x] != CLEAR)
            out[more + y][x] = INK
    for y in range(more - top - 5, more):               # the mast
        for x, c in ((16, BROWN), (17, INK), (18, BROWN)):
            out[y][x] = c
    out[more - top - 6][17] = GOLD
    for j, w in enumerate((9, 7, 9)):                   # the pennant
        for x in range(19, 19 + w):
            out[more - top - 5 + j][x] = RED if j < 2 else ORANGE
    return out


def boat_small():
    g = greys("Boat_Small.png")
    return [[{None: CLEAR, 0: INK, 1: BROWN, 2: CREAM, 3: WHITE}[v] for v in row] for row in g]


def houses(p):
    """The map's ports: a white dot in 3 x 3 light, in 5 x 5 dark. Their top
    left corners (of 7 x 7, with the black round them). Some overlap: those are
    moved apart, up or to the left, so that each house shows."""
    found = []
    for y in range(len(p) - 6):
        for x in range(len(p[0]) - 6):
            core = [p[y + j][x + i] for j in (2, 3, 4) for i in (2, 3, 4)]
            edge = [p[y + j][x + i] for i in range(1, 6) for j in range(1, 6) if i in (1, 5) or j in (1, 5)]
            if core == [160] * 4 + [255] + [160] * 4 and edge.count(68) >= 13:
                found.append([x, y])
    at_first = [tuple(h) for h in found]
    for _ in range(4):
        for a in found:
            for b in found:
                dx, dy = b[0] - a[0], b[1] - a[1]
                if a is not b and abs(dx) < 6 and abs(dy) < 6:
                    if abs(dy) >= abs(dx) and dy > 0:
                        a[1] = b[1] - 6
                    elif abs(dx) > abs(dy) and dx > 0:
                        a[0] = b[0] - 6
    return at_first, sorted(found, key=lambda h: h[1])


def world_map():
    """The Arduboy's map in colour: heights from how dense its dots are."""
    im = Image.open(SRC / "Maps" / "Map.png").convert("L")
    W, H = im.size
    p = [[im.getpixel((x, y)) for x in range(W)] for y in range(H)]
    squares, homes = houses(p)
    # The sea: black reached from the corner, stepping over the chart's dotted grid.
    def lone(x, y):
        return p[y][x] >= 40 and all(p[(y + j)][(x + i)] < 40 for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))
                                     if 0 <= x + i < W and 0 <= y + j < H)
    solid = [[p[y][x] >= 40 for x in range(W)] for y in range(H)]
    sea = [[False] * W for _ in range(H)]

    def opened(x, y):       # part of an all-black 3 x 3
        for j in (-1, 0, 1):
            for i in (-1, 0, 1):
                if all(0 <= x + i + a < W and 0 <= y + j + b < H and not solid[y + j + b][x + i + a] for a in (-1, 0, 1) for b in (-1, 0, 1)):
                    return True
        return False
    black = [[not solid[y][x] and opened(x, y) for x in range(W)] for y in range(H)]
    seen = [[False] * W for _ in range(H)]
    for sy in range(H):
        for sx in range(W):
            if black[sy][sx] and not seen[sy][sx]:
                todo, comp = [(sx, sy)], []
                seen[sy][sx] = True
                while todo:
                    x, y = todo.pop()
                    comp.append((x, y))
                    for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        a, b = x + i, y + j
                        if 0 <= a < W and 0 <= b < H and not seen[b][a] and black[b][a]:
                            seen[b][a] = True
                            todo.append((a, b))
                if len(comp) >= 60:
                    for x, y in comp:
                        sea[y][x] = True
    # The grid's dots in the sea, and the last black pixels along the coast.
    for _ in range(3):
        add = []
        for y in range(H):
            for x in range(W):
                if sea[y][x]:
                    continue
                n = sum(1 for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)) if 0 <= x + i < W and 0 <= y + j < H and sea[y + j][x + i])
                if (lone(x, y) and n >= 1) or (not solid[y][x] and n >= 2):
                    add.append((x, y))
        for x, y in add:
            sea[y][x] = True
    # The compass rose is not land.
    rose = (300, 0, 384, 74)
    # Heights: the dots, blurred, with grass where the ports' squares are.
    for hx, hy in squares:
        for j in range(7):
            for i in range(7):
                p[hy + j][hx + i] = 85
                im.putpixel((hx + i, hy + j), 85)
    blur = im.filter(ImageFilter.GaussianBlur(2.6))
    land = [[not sea[y][x] and not (rose[0] <= x < rose[2] and rose[1] <= y < rose[3] and x + y > 322 and y < 60) for x in range(W)] for y in range(H)]
    # Specks left of the compass and the grid are sea.
    seen = set()
    for sy in range(H):
        for sx in range(W):
            if land[sy][sx] and (sx, sy) not in seen:
                todo, comp = [(sx, sy)], []
                seen.add((sx, sy))
                while todo:
                    x, y = todo.pop()
                    comp.append((x, y))
                    for i in (-1, 0, 1):
                        for j in (-1, 0, 1):
                            q = (x + i, y + j)
                            if 0 <= q[0] < W and 0 <= q[1] < H and land[q[1]][q[0]] and q not in seen:
                                seen.add(q)
                                todo.append(q)
                if len(comp) < 24:
                    for x, y in comp:
                        land[y][x] = False
    # Distance to the coast, a few pixels each way.
    INF = 99
    dist = [[0 if land[y][x] else INF for x in range(W)] for y in range(H)]
    inland = [[INF if land[y][x] else 0 for x in range(W)] for y in range(H)]
    for d in (dist, inland):
        for y in range(H):
            for x in range(W):
                for i, j, k in ((-1, 0, 1), (0, -1, 1), (-1, -1, 1.4), (1, -1, 1.4)):
                    if 0 <= x + i < W and 0 <= y + j:
                        d[y][x] = min(d[y][x], d[y + j][x + i] + k)
        for y in range(H - 1, -1, -1):
            for x in range(W - 1, -1, -1):
                for i, j, k in ((1, 0, 1), (0, 1, 1), (1, 1, 1.4), (-1, 1, 1.4)):
                    if 0 <= x + i < W and y + j < H:
                        d[y][x] = min(d[y][x], d[y + j][x + i] + k)
    out = blank(W, H, BLUE)
    for y in range(H):
        for x in range(W):
            if land[y][x]:
                v = blur.getpixel((x, y))
                if p[y][x] > 215 and inland[y][x] <= 4:
                    c = CREAM                                               # the beaches the map marks in white
                elif inland[y][x] <= 1.0:
                    c = SAND
                elif v < 52:
                    c = DGREEN
                elif v < 72:
                    c = GREEN if (x + y) % 2 else DGREEN
                elif v < 100:
                    c = GREEN
                elif v < 116:
                    c = LGREEN if (x + y) % 2 else GREEN
                elif v < 134:
                    c = LGREEN
                elif v < 150:
                    c = SAND
                elif v < 172:
                    c = BROWN
                elif v < 188:
                    c = SAND
                else:
                    c = WHITE
            else:
                d = dist[y][x]
                c = PBLUE if d <= 2.0 else BLUE if d <= 9 else (BLUE if (x + y) % 2 else DBLUE) if d <= 13 else DBLUE
                if d > 13 and (x % 32 == 0 and y % 4 == 0 or y % 32 == 0 and x % 4 == 0):
                    c = BLUE
            out[y][x] = c
    # A compass rose, in gold and cream, with its N.
    for y in range(0, 72):
        for x in range(312, 384):
            if land[y][x] or dist[y][x] < 6:
                continue
            dx, dy = x - 352, y - 36
            r, q = math.hypot(dx, dy), abs(dx) + abs(dy)
            if 19.4 < r < 20.6:
                out[y][x] = GOLD
            for u, v, n in ((abs(dx), abs(dy), 26), (abs(dy), abs(dx), 26)):
                if v <= n and u <= (n - v) * 0.17:
                    out[y][x] = CREAM if (dx > 0) == (dy > 0) else GOLD
    for j, row in enumerate(("#..#", "##.#", "#.##", "#..#", "#..#")):
        for i, ch in enumerate(row):
            if ch == "#":
                out[3 + j][350 + i] = CREAM
    # The ports' little squares: houses with red roofs.
    pic = [".00000.", "0555550", "5555555", "0222220", "0220220", "0220220", "0000000"]
    for hx, hy in homes:
        for j, row in enumerate(pic):
            for i, ch in enumerate(row):
                if ch != ".":
                    out[hy + j][hx + i] = {"0": INK, "5": RED, "2": CREAM}[ch]
    print(f"  Map: {len(homes)} houses")
    return out


# -----------------------------------------------------------------------------
#  Words and panels

FONT_ROWS = {
    "A": ".##. #..# #### #..# #..#", "B": "###. #..# ###. #..# ###.", "C": ".### #... #... #... .###",
    "D": "###. #..# #..# #..# ###.", "E": "### #.. ##. #.. ###", "F": "### #.. ##. #.. #..",
    "G": ".### #... #.## #..# .###", "H": "#..# #..# #### #..# #..#", "I": "# # # # #",
    "J": "..# ..# ..# #.# .#.", "K": "#..# #.#. ##.. #.#. #..#", "L": "#.. #.. #.. #.. ###",
    "M": "#...# ##.## #.#.# #...# #...#", "N": "#..# ##.# #.## #..# #..#", "O": ".##. #..# #..# #..# .##.",
    "P": "###. #..# ###. #... #...", "Q": ".##. #..# #..# #.## .###", "R": "###. #..# ###. #.#. #..#",
    "S": ".### #... .##. ...# ###.", "T": "### .#. .#. .#. .#.", "U": "#..# #..# #..# #..# .##.",
    "V": "#.# #.# #.# #.# .#.", "W": "#...# #...# #.#.# ##.## #...#", "X": "#.# #.# .#. #.# #.#",
    "Y": "#.# #.# .#. .#. .#.", "Z": "#### ...# .##. #... ####",
    "0": ".#. #.# #.# #.# .#.", "1": ".#. ##. .#. .#. ###", "2": "##. ..# .#. #.. ###", "3": "##. ..# .#. ..# ##.",
    "4": "#.# #.# ### ..# ..#", "5": "### #.. ##. ..# ##.", "6": ".## #.. ### #.# ###", "7": "### ..# ..# .#. .#.",
    "8": "### #.# ### #.# ###", "9": "### #.# ### ..# ##.",
    "!": "# # # . #", "?": "##. ..# .#. ... .#.", ".": ". . . . #", ",": ".. .. .. .# #.", "'": "# # . . .", "\"": "#.# #.# ... ... ...",
    ":": ". # . # .", "-": "... ... ### ... ...", "+": "... .#. ### .#. ...", "/": "..# ..# .#. #.. #..",
    "(": ".# #. #. #. .#", ")": "#. .# .# .# #.", ">": "#.. ##. ### ##. #..", "<": "..# .## ### .## ..#",
    "*": "..... .##.. #..#. .##.. .....", "#": ".#.#. ##### ##### .###. ..#..", "%": "#.# ..# .#. #.. #.#", "&": ".#. #.# .#. #.# .##",
}


def font():
    """Letters ' ' to 'Z' in 6 x 7 cells, 16 to a row: ink on clear. The game
    measures each letter's width, so they can be 1 to 6 wide."""
    out = blank(96, 28)
    for ch, rows in FONT_ROWS.items():
        k = ord(ch) - 32
        for j, row in enumerate(rows.split()):
            for i, c in enumerate(row):
                if c == "#":
                    out[(k // 16) * 7 + 1 + j][(k % 16) * 6 + i] = INK
    return out


BIG = {
    "C": [".####", "##..#", "##...", "##...", "##...", "##..#", ".####"], "H": ["##.##", "##.##", "##.##", "#####", "##.##", "##.##", "##.##"],
    "A": [".###.", "##.##", "##.##", "#####", "##.##", "##.##", "##.##"], "K": ["##.##", "##.##", "####.", "###..", "####.", "##.##", "##.##"],
    "N": ["##..#", "###.#", "#####", "#####", "##.##", "##..#", "##..#"], "L": ["##...", "##...", "##...", "##...", "##...", "##...", "#####"],
    "E": ["#####", "##...", "##...", "####.", "##...", "##...", "#####"], "G": [".####", "##...", "##...", "##.##", "##..#", "##..#", ".####"],
}


def logo():
    """CHAKANA in gold over CHALLENGE in cream and red, carved and outlined."""
    out = blank(126, 46)

    def word(text, y0, sx, sy, gap, ramp, top):
        w = len(text) * (5 * sx + gap) - gap
        x0 = (126 - w) // 2
        cells = set()
        for n, ch in enumerate(text):
            for j, row in enumerate(BIG[ch]):
                for i, c in enumerate(row):
                    if c == "#":
                        for a in range(sx):
                            for b in range(sy):
                                cells.add((x0 + n * (5 * sx + gap) + i * sx + a, y0 + j * sy + b))
        for x, y in cells:
            for i in (-1, 0, 1):
                for j in (-1, 0, 1, 2, 3):
                    if 0 <= x + i < 126 and 0 <= y + j < 46:
                        out[y + j][x + i] = INK
        for x, y in cells:
            if (x, y + 1) not in cells and y + 1 < 46:
                out[y + 1][x] = DBROWN
        for x, y in cells:
            v = (y - y0) / (7 * sy)
            c = ramp[min(len(ramp) - 1, int(v * len(ramp) + ((x + y) % 2) * 0.45))]
            if (x, y - 1) not in cells:
                c = top
            out[y][x] = c
    word("CHAKANA", 2, 3, 3, 2, [GOLD, GOLD, GOLD, ORANGE, ORANGE], WHITE)
    word("CHALLENGE", 28, 2, 2, 3, [CREAM, CREAM, SAND, SAND], WHITE)
    return out


def scroll_parts():
    g = greys("Scroll.png")
    px = [[{None: CLEAR, 0: INK, 1: BROWN, 2: SAND, 3: CREAM}[v] for v in row[280:336]] for row in g]
    # Take the words out of the parchment.
    for y in range(11, 53):
        for x in range(9, 47):
            if px[y][x] in (INK, BROWN):
                px[y][x] = CREAM
    return px


def panel():
    """The menu's parchment: 32 x 128, its left edge torn."""
    g = greys("InventoryPanel.png")
    px = [[{None: CLEAR, 0: INK, 1: BROWN, 2: SAND, 3: CREAM}[v] for v in row[96:128]] for row in g[:64]]
    for y in range(64):
        for x in range(8, 32):
            px[y][x] = CREAM
    return px + [list(r) for r in px]


def hearts():
    """A full heart and an empty one, 8 x 7."""
    pic = [".##.##..", "#######.", "#######.", "#######.", ".#####..", "..###...", "...#...."]
    out = blank(16, 7)
    for n, (body, shine) in enumerate(((RED, CREAM), (DBROWN, BROWN))):
        for y, row in enumerate(pic):
            for x, c in enumerate(row):
                if c == "#":
                    edge = any(at([list(r) for r in pic], x + i, y + j, ".") != "#" for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                    out[y][n * 8 + x] = INK if edge else body
        out[2][n * 8 + 2] = shine
    return out


def coin():
    """A chakana, 7 x 7, for the counters."""
    pic = ["..000..", ".03330.", "0333330", "0330430", "0333330", ".04440.", "..000.."]
    return [[{".": CLEAR, "0": INK, "3": GOLD, "4": ORANGE}[c] for c in row] for row in pic]


def corners(w, h, n, c=RED):
    """A picture frame's corners: the menu's cursor."""
    out = blank(w, h)
    for x in range(w):
        for y in range(h):
            if (x in (0, w - 1) and (y < n or y >= h - n)) or (y in (0, h - 1) and (x < n or x >= w - n)):
                out[y][x] = c
    return out


def port_marks():
    """The ports on the map, 7 x 7: to visit, and visited; then the ring of the one chosen (13 x 13)."""
    out = blank(14, 7)
    for n, (a, b) in enumerate(((GOLD, WHITE), (GREEN, LGREEN))):
        for y in range(7):
            for x in range(7):
                d = abs(x - 3) + abs(y - 3)
                if d <= 3:
                    out[y][n * 7 + x] = INK if d == 3 else b if (x, y) in ((3, 2), (2, 3)) else a
    return out


# -----------------------------------------------------------------------------

def simple(folder, *args):
    return lambda n: tone(f"{folder}{n}.png", *args)


JOBS = {}


def job(path, fn):
    JOBS[path] = fn


for n in ("01", "08", "10", "12", "22", "28", "29", "30", "31", "42", "43", "44", "45"):
    job(f"tiles/Crate_{n}", lambda n=n: stone(f"Crates/Crate_{n}.png"))
for n in ("14", "15", "16"):
    job(f"tiles/Crate_{n}", lambda n=n: ladder(f"Crates/Crate_{n}.png"))
for n in ("17", "18", "19"):
    job(f"tiles/Crate_{n}", lambda n=n: tone(f"Crates/Crate_{n}.png", DBROWN, SAND, CREAM))
for n in ("20", "21"):
    job(f"tiles/Crate_{n}", lambda n=n: spring(f"Crates/Crate_{n}.png"))
for n in ("34", "35"):
    job(f"tiles/Crate_{n}", lambda n=n: rollers(f"Crates/Crate_{n}.png"))
for n in ("36", "37", "38", "48"):
    job(f"tiles/Crate_{n}", lambda n=n: tone(f"Crates/Crate_{n}.png", GREEN, LGREEN, WHITE))
for n in ("39", "40", "41"):
    job(f"tiles/Crate_{n}", lambda n=n: water(f"Crates/Crate_{n}.png"))
for n in ("49", "50", "51"):
    job(f"tiles/Crate_{n}", lambda n=n: stone_with_weed(f"Crates/Crate_{n}.png"))
job("tiles/Crate_46", lambda: tone("Crates/Crate_46.png", BROWN, SAND, CREAM))
job("tiles/Spikes_Bottom", lambda: tone("Spikes_Bottom.png", DBLUE, PBLUE, WHITE))

job("items/Item_00", lambda: gold("Items/Item_00.png"))
job("items/Item_01", lambda: tone("Items/Item_01.png", DBROWN, BROWN, SAND))
job("items/Item_02", puffs)
job("items/Item_03", lambda: tone("Items/Item_03.png", BROWN, SAND, CREAM))
job("items/Item_04", lambda: tone("Items/Item_04.png", BROWN, SAND, CREAM))
job("items/Item_05", lambda: steel_and_wood("Items/Item_05.png", lambda x, y: x + (15 - y) < 14 and y > 6))
job("items/Item_06", lambda: tone("Items/Item_06.png", DGREEN, GREEN, GOLD))
job("items/Item_07", crate)
job("items/Item_08", lambda: tone("Items/Item_08.png", DBLUE, PBLUE, WHITE))
job("items/Item_09", lambda: tone("Items/Item_09.png", DBROWN, BROWN, SAND))
job("items/Item_09a", lambda: tone("Items/Item_09a.png", DBROWN, BROWN, SAND))
job("items/Item_10", potion)
job("items/Item_12", lambda: tone("Items/Item_12.png", GREEN, LGREEN, WHITE))
job("items/Item_13", lambda: flame("Items/Item_13.png"))
job("items/Item_14", lambda: tone("Items/Item_14.png", DBROWN, BROWN, SAND))
job("items/Item_16", lambda: tone("Items/Item_16.png", DBLUE, PBLUE, WHITE))
job("items/Item_17", lambda: steel_and_wood("Items/Item_17.png", lambda x, y: x < 5 and y > 10))
job("items/Item_18", lambda: gold("Items/Item_18.png"))
job("items/Item_19", lambda: tone("Items/Item_19.png", BROWN, RED, WHITE))
job("items/Item_20", portal)
job("items/Item_21", lambda: lifesaver("Items/Item_21.png"))
job("items/Item_21_Action_LH", lambda: lifesaver("Items/Item_21_Action_LH.png"))
job("items/Item_21_Action_RH", lambda: lifesaver("Items/Item_21_Action_RH.png"))
job("items/Item_22", lambda: gold("Items/Item_22.png"))
job("items/Item_23", lambda: tone("Items/Item_23.png", RED, SAND, CREAM))
job("items/Trebochet_Ball", ball)
job("items/Arrow", lambda: tone("Arrow.png", BROWN, CREAM, WHITE))
job("items/Glint", lambda: tone("Glint.png", ORANGE, GOLD, WHITE, GOLD))
job("items/Buzz", buzz)
job("items/Sword_Wound", lambda: tone("Sword_Wound.png", RED, RED, WHITE, RED))

job("players/Player", player)
job("players/Player_Bounce", lambda: tone("Players/Player_Bounce.png", DBROWN, RED, CREAM))
job("players/Enemy", enemy)

job("scenery/Background", background)
job("scenery/Waves", waves)
for n in (1, 2, 5, 6):
    job(f"scenery/Palm{n}", lambda n=n: palm(f"Palm{n}.png"))
job("scenery/Boat", boat)
job("scenery/Boat_Small", boat_small)
job("scenery/Map", world_map)
job("scenery/Port_Marks", port_marks)

job("ui/Font", font)
job("ui/Logo", logo)
job("ui/Chakana", lambda: gold("Chakana.png", CREAM))
job("ui/Scroll", scroll_parts)
job("ui/Panel", panel)
job("ui/Hearts", hearts)
job("ui/Coin", coin)
job("ui/Cursor", lambda: corners(18, 18, 4))
job("ui/Cursor_Words", lambda: corners(24, 9, 3))
job("ui/Map_Ring", lambda: corners(15, 15, 4, WHITE))


def save(path, px):
    im = Image.new("P", (len(px[0]), len(px)))
    im.putpalette([v for c in PAL for v in c])
    im.putdata([c for row in px for c in row])
    file = ART / f"{path}.png"
    file.parent.mkdir(parents=True, exist_ok=True)
    im.save(file, transparency=CLEAR)


def main():
    args = sys.argv[1:]
    force = args[1:] if args[:1] == ["--force"] else []
    if args and not force:
        sys.exit(__doc__)
    for path, fn in JOBS.items():
        name = path.split("/")[-1]
        exists = (ART / f"{path}.png").exists()
        if exists and name not in force and force != ["all"]:
            continue
        save(path, fn())
        print(("redrew " if exists else "drew ") + f"art/{path}.png")


if __name__ == "__main__":
    main()
