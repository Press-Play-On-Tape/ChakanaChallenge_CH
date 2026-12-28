#!/usr/bin/env python3
"""Builds the game's data from art/, data/ and music/.

    python3 scripts/make_data.py            (from anywhere)

Run it after editing a PNG in art/, a table in data/ or a tune, then
scripts/build.sh. It only reads them: no PNG is ever changed. It writes:

- sdcard/CHAKANA.DAT, for the root of the SD card: the levels, the boat's
  routes and every picture but the background and the font;
- src/platform/Pictures.h, the pictures' numbers and sizes;
- src/platform/Tables.h and Tables.cpp, what the program needs every frame,
  in flash: colours, movement tables, ports, the background, font and sound;
- art/sheet.png, every picture's frames, to look at.

PNGs may be indexed in the game's palette (scripts/palette.py) or RGB(A):
those colours go to the nearest of the palette's 15. Magenta (255, 0, 255) or
transparent pixels are clear. A picture's frames run left to right, then down.

The card file (src/platform/Card.cpp reads it). Numbers are little-endian:

- block 0: "CHK1", a signature (u32: the game refuses another build's file),
  the size (u32);
- LEVELS: 1024 bytes each: 16 rows of 50 tiles, top row first; 14 items of 9
  bytes (type, x i16, y i8, frame, data i16, counter u16); 3 enemies of 17
  (type, x i16, y i8, stance u16, health, wound, an item);
- the boat's routes: (x, y, direction) until 0, 0; then where each starts, in
  that and on the map, the voyages' costs, and which way round they go;
- the pictures, each from a new block of 512 (Tables::PictureAt), its frames'
  records all in the same room (Tables::FrameRoom), as many to a block as fit
  whole (Water's three tiles are one picture, side by side: WITH): x, y (the first pixel that is not clear), w, h, format, two
  bytes of colours, bytes a row, then the rows. Format 0: empty; 2: 2 bits a
  pixel in up to 4 colours; 4: 4 bits a pixel, the left pixel low; 5: as 4,
  run-length coded, its length in the colours' place: n < 128: n + 1 bytes follow, else n - 126 of the next.
"""
import re
import struct
import sys
import zlib
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from palette import PAL, SPLASH_PAL, NAMES, CLEAR  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
ART, DATA, MUSIC = ROOT / "art", ROOT / "data", ROOT / "music"
OUT = ROOT / "src" / "platform"

# Name, file in art/, frame width and height. Frames are the whole PNG's.
PICTURES = [
    ("Splash_PPOT", "splash/Splash_PPOT", 0, 0), ("Splash_Arrow", "splash/Splash_Arrow", 0, 0),
    ("Splash_Spindle", "splash/Splash_Spindle", 0, 0),
] + [(f"Crate_{n}", f"tiles/Crate_{n}", 16, 16) for n in (
    "01 08 10 12 14 15 16 17 18 19 20 21 22 28 29 30 31 34 35 36 37 38 42 43 44 45 46 48 49 50 51").split()] + [
    ("Water", "tiles/Crate_39", 16, 16), ("Spikes_Bottom", "tiles/Spikes_Bottom", 16, 16),
] + [(f"Item_{n}", f"items/Item_{n}", w, h) for n, w, h in (
    ("00", 16, 16), ("01", 16, 16), ("02", 16, 16), ("03", 16, 16), ("04", 16, 16), ("05", 16, 16), ("06", 16, 16),
    ("07", 16, 16), ("08", 16, 16), ("09", 16, 16), ("09a", 5, 16), ("10", 16, 16), ("12", 48, 32), ("13", 16, 16),
    ("14", 32, 32), ("16", 32, 16), ("17", 16, 16), ("18", 16, 16), ("19", 16, 16), ("20", 16, 16), ("21", 16, 16),
    ("21_Action_LH", 38, 32), ("21_Action_RH", 38, 32), ("22", 16, 16), ("23", 16, 16))] + [
    ("Trebochet_Ball", "items/Trebochet_Ball", 16, 16), ("Arrow", "items/Arrow", 11, 8), ("Glint", "items/Glint", 0, 0),
    ("Buzz", "items/Buzz", 0, 0), ("Sword_Wound", "items/Sword_Wound", 6, 16),
    ("Player", "players/Player", 16, 16), ("Player_Bounce", "players/Player_Bounce", 16, 24), ("Enemy", "players/Enemy", 16, 16),
    ("Waves", "scenery/Waves", 128, 8), ("Palm1", "scenery/Palm1", 0, 0), ("Palm2", "scenery/Palm2", 0, 0),
    ("Palm5", "scenery/Palm5", 0, 0), ("Palm6", "scenery/Palm6", 0, 0), ("Boat", "scenery/Boat", 0, 0),
    ("Boat_Small", "scenery/Boat_Small", 10, 16), ("Map", "scenery/Map", 32, 32), ("Port_Marks", "scenery/Port_Marks", 7, 7),
    ("Logo", "ui/Logo", 0, 0), ("Chakana", "ui/Chakana", 32, 32), ("Scroll", "ui/Scroll", 0, 0), ("Panel", "ui/Panel", 0, 0),
    ("Hearts", "ui/Hearts", 8, 7), ("Coin", "ui/Coin", 0, 0), ("Cursor", "ui/Cursor", 0, 0),
    ("Cursor_Words", "ui/Cursor_Words", 0, 0), ("Map_Ring", "ui/Map_Ring", 0, 0),
]
# Pictures that change together: each frame of the first is followed by the
# others' (and by an empty one, to make four), all in one block: one read.
WITH = {"Water": ("tiles/Crate_40", "tiles/Crate_41")}
# Frames of the PNG's that are one row of square-ish frames: (w, h) from the grid the Arduboy used.
GRID = {"Glint": (16, 16), "Buzz": (16, 16)}


def pixels(path, pal=PAL):
    im = Image.open(path)
    if im.mode == "P":
        raw = im.getpalette()[:48]
        if [tuple(raw[i:i + 3]) for i in range(0, 48, 3)][:16] == [tuple(c) for c in pal]:
            return im.width, im.height, bytes(im.getdata())
    im = im.convert("RGBA")
    seen = {}

    def index(p):
        if p not in seen:
            r, g, b, a = p
            if a < 128 or (r > 230 and g < 40 and b > 230):
                seen[p] = CLEAR
            else:
                seen[p] = min(range(15), key=lambda i: (pal[i][0] - r) ** 2 + (pal[i][1] - g) ** 2 + (pal[i][2] - b) ** 2)
        return seen[p]
    return im.width, im.height, bytes(index(p) for p in im.getdata())


def rle(data):
    out, i, lit = bytearray(), 0, bytearray()

    def flush():
        while lit:
            k = lit[:128]
            out.append(len(k) - 1)
            out.extend(k)
            del lit[:128]
    while i < len(data):
        n = 1
        while i + n < len(data) and data[i + n] == data[i] and n < 129:
            n += 1
        if n >= 3 or (n == 2 and not lit):
            flush()
            out += bytes((n + 126, data[i]))
        else:
            lit.extend(data[i:i + n])
        i += n
    flush()
    return bytes(out)


def pack4(rows):
    out = bytearray()
    for r in rows:
        r = list(r) + [CLEAR] * (len(r) % 2)
        out += bytes(r[i] | r[i + 1] << 4 for i in range(0, len(r), 2))
    return bytes(out)


def record(rows, packs=False):
    ys = [y for y, r in enumerate(rows) if any(c != CLEAR for c in r)]
    if not ys:
        return bytes(8)
    xs = [x for r in rows for x, c in enumerate(r) if c != CLEAR]
    x0, x1, y0, y1 = min(xs), max(xs) + 1, ys[0], ys[-1] + 1
    rows = [r[x0:x1] for r in rows[y0:y1]]
    w, h = x1 - x0, y1 - y0
    used = sorted({c for r in rows for c in r})
    raw = pack4(rows)
    best = (4, 0, 0, (w + 1) // 2, raw)
    packed = rle(raw)
    # (Not a tile, unless asked: it is drawn many times a frame, and plain draws faster.)
    if (packs or len(raw) > 128) and len(packed) < len(raw) * 0.8:
        best = (5, len(packed) & 255, len(packed) >> 8, (w + 1) // 2, packed)
    if len(used) <= 4:
        c = used + [CLEAR] * (4 - len(used))
        body = bytearray()
        for r in rows:
            k = [c.index(v) for v in r] + [0] * (-w % 4)
            body += bytes(k[i] | k[i + 1] << 2 | k[i + 2] << 4 | k[i + 3] << 6 for i in range(0, len(k), 4))
        if len(body) < len(best[4]):
            best = (2, c[0] | c[1] << 4, c[2] | c[3] << 4, (w + 3) // 4, bytes(body))
    fmt, p0, p1, stride, body = best
    return bytes((x0, y0, w, h, fmt, p0, p1, stride)) + body


# -----------------------------------------------------------------------------
#  data/*.txt: arrays as the Arduboy's fxdata.txt wrote them.

def arrays(text):
    text = re.sub(r"/\*.*?\*/", "", re.sub(r"//[^\n]*", "", text), flags=re.S)
    heads = list(re.finditer(r"\bu?int(\d+)_t\s+(\w+)\s*(?:\[\s*\])?\s*=", text))
    out = {}
    for h, nxt in zip(heads, heads[1:] + [None]):
        body = text[h.end():nxt.start() if nxt else len(text)]
        body = body[:body.rfind("}")]
        out[h.group(2)] = [int(v, 0) if re.match(r"-?\d", v) else v for v in re.findall(r"-?\b0x[0-9A-Fa-f]+|-?\d+\b|[A-Za-z_]\w*", body)]
    return out


def read_data():
    a = {}
    for f in sorted(DATA.glob("*.txt")):
        a.update(arrays(f.read_text()))
    return a


def s8(b):
    return b - 256 if b > 127 else b


def swap16(v):
    return (v & 255) << 8 | v >> 8


RIGHT, SIDE, SIDED = 127, 438, 418     # Man_RH_Start, from it to Man_LH_Start, and to Man_RH_End
PUFF = 63       # ItemType::Puff: a level's last item
LEVEL_BYTES = 1024


def level(a, n):
    name = f"Level_{n:02d}"
    tiles = a[name]
    assert len(tiles) == 800, f"{name} has {len(tiles)} tiles, not 16 x 50"
    items = a[name + "_Items"]
    assert len(items) % 9 == 0 and len(items) <= 14 * 9, f"{name}_Items: {len(items)} numbers"
    assert items[-9] == PUFF, f"{name}_Items must end with the Puff"
    foes = a[name + "_Enemies"]
    assert len(foes) == 3 * 46, f"{name}_Enemies: {len(foes)} numbers, not 3 x 46"
    body = bytes(v & 255 for v in tiles) + bytes(v & 255 for v in items) + bytes([64] + [0] * 8) * (14 - len(items) // 9)
    for i in range(3):
        body += bytes(v & 255 for v in foes[i * 46:i * 46 + 17])
    return body.ljust(LEVEL_BYTES, b"\0")


# -----------------------------------------------------------------------------
#  Sound: the Arduboy's SynthU files, a volume and timer period for each voice
#  and a count of 1/52 s ticks.

def synth(name, voices):
    raw = (MUSIC / f"{name}.bin").read_bytes()
    size = voices * 3 + 1
    out = []
    for i in range(0, len(raw) - size + 1, size):
        v = [struct.unpack_from("<BH", raw, i + 3 * k) for k in range(voices)]
        if any(p == 0 for _, p in v):
            break
        out.append((v, raw[i + size - 1]))
    return out


def midi(period):
    import math
    return round(69 + 12 * math.log2(16e6 / 4 / period / 440))


def score(name):
    """A Playtune score: note on 0x90 | voice, note; off 0x80 | voice; a wait
    in ms, high byte first; 0xE0: again."""
    out, held, due = bytearray(), [None, None], 0.0
    last = [0, 0]

    def wait():
        nonlocal due
        ms = int(round(due))
        due -= ms
        while ms > 0:
            k = min(ms, 0x7FFF)
            out.extend((k >> 8, k & 255))
            ms -= k
    for cmds, reps in synth(name, 2):
        events = []
        for v, (vol, period) in enumerate(cmds):
            note = midi(period) if vol else None
            if note != held[v] or vol > last[v]:
                events.append((v, note))
            held[v], last[v] = note, vol
        if events:
            wait()
            for v, note in events:
                out.extend((0x80 | v,) if note is None else (0x90 | v, note))
        due += reps * 1000 / 52
    wait()
    out += bytes((0x80, 0x81, 0xE0))
    return bytes(out)


SFX = [("Death", 3), ("Victory", 4), ("LandHard", 1), ("PlayerBlip", 2), ("EnemyBlip", 2), ("PickUpItem", 2), ("XPGain", 2), ("Glint", 1)]


def effect(name):
    steps = []
    for cmds, reps in synth("SFX_" + name, 1):
        vol, period = cmds[0]
        hz = int(16e6 / 4 / period) if vol > 8 else 0
        while hz and hz < 180:
            hz *= 2                                     # the buzzer cannot be heard this low
        if steps and steps[-1][0] == hz:
            steps[-1][1] += reps
        else:
            steps.append([hz, reps])
    out = []
    for hz, reps in steps:
        ms = round(reps * 1000 / 52)
        while ms > 0:
            out.append((hz, min(ms, 500)))
            ms -= 500
    return out


# -----------------------------------------------------------------------------

def rgb565(c):
    return (c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3


def table(kind, name, values, per=24):
    values = list(values)
    rows = [", ".join(str(v) for v in values[i:i + per]) for i in range(0, len(values), per)]
    return f"    const {kind} {name}[{len(values)}] = {{\n        " + ",\n        ".join(rows) + "\n    };\n"


def write(path, text):
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


def main():
    a = read_data()
    card = bytearray(512)
    addresses = {}

    # Levels and routes.
    levels = len(card)
    for n in range(14):
        card += level(a, n)
    routes = len(card)
    where, starts = [], []
    at = {}
    for name in a:
        if re.match(r"BoatCoords_\d\d_", name):
            assert a[name][-3:-1] == [0, 0] and len(a[name]) % 3 == 0, name
            at[name] = len(card) - routes
            card += bytes(v & 255 for v in a[name])
    where = [at[v] if isinstance(v, str) else 0xFFFF for v in a["BoatCoords"]]
    starts = a["BoatCoords_Start"]
    assert len(where) == 56 and len(starts) == 112

    # The ports: what a voyage costs, which way it goes, where it starts.
    costs, ways = a["PortCosts"], a["PortOffsets"]
    assert len(costs) == 29 * 29 and len(ways) == 14 * 14
    voyages = len(card)
    card += struct.pack("<56H112H", *where, *starts) + bytes(costs) + bytes(v & 255 for v in ways)

    # Pictures.
    records, first, sizes, sheet = [], [], [], []
    for name, file, fw, fh in PICTURES:
        w, h, px = pixels(ART / f"{file}.png", SPLASH_PAL if file.startswith("splash/") else PAL)
        fw, fh = GRID.get(name, (fw or w, fh or h))
        if w % fw or h % fh:
            sys.exit(f"art/{file}.png is {w} x {h}: not whole frames of {fw} x {fh}")
        rows = [px[y * w:(y + 1) * w] for y in range(h)]
        first.append(len(records))
        sizes.append((fw, fh))
        cells = [(fx, fy) for fy in range(0, h, fh) for fx in range(0, w, fw)]
        strips = [rows]
        for other in WITH.get(name, ()):
            w2, h2, px = pixels(ART / f"{other}.png")
            if (w2, h2) != (w, h):
                sys.exit(f"art/{other}.png must be {w} x {h}, as art/{file}.png is")
            strips.append([px[y * w:(y + 1) * w] for y in range(h)])
        for fx, fy in cells:
            for s in strips:
                frame = [r[fx:fx + fw] for r in s[fy:fy + fh]]
                records.append(record(frame, len(strips) > 1))
                sheet.append((frame, file.startswith("splash/")))
            if len(strips) > 1:
                records += [bytes(8)] * (4 - len(strips))
    first.append(len(records))
    card += bytes(-len(card) % 512)
    place, room = [], []
    for i in range(len(PICTURES)):
        frames = records[first[i]:first[i + 1]]
        longest = max(len(r) for r in frames)
        if longest > 255 * 16:
            sys.exit(f"a frame of art/{PICTURES[i][1]}.png takes {longest} bytes, over 4080")
        # Every frame has the longest one's room, and none that fits in a block crosses into another.
        n = (longest + 15) // 16
        if PICTURES[i][0] in WITH:
            if n > 8:
                sys.exit(f"a frame of {PICTURES[i][0]} takes {longest} bytes, over 128")
            n = 8
        place.append(len(card) // 512 | (sizes[i][0] + 7) // 8 << 11)
        room.append(n)
        each = 32 // n if n <= 32 else 1
        for k in range(0, len(frames), each):
            card += b"".join(r + bytes(n * 16 - len(r)) for r in frames[k:k + each])
            card += bytes(-len(card) % 512)
    place.append(len(card) // 512)
    if place[-1] >= 2048:
        sys.exit("the pictures end past 1 MB")
    signature = zlib.crc32(bytes(card[512:]))
    card[0:12] = b"CHK1" + struct.pack("<II", signature, len(card))
    (ROOT / "sdcard").mkdir(exist_ok=True)
    (ROOT / "sdcard" / "CHAKANA.DAT").write_bytes(card)

    # Pictures.h
    lines = ["#pragma once", "", "// Written by scripts/make_data.py from art/: do not edit.", "", "#include <stdint.h>", "",
             "enum class Picture : uint8_t {"]
    lines += [f"    {n},{' ' * (20 - len(n))}// {s[0]} x {s[1]}, {first[i + 1] - first[i]}" for i, ((n, *_), s) in enumerate(zip(PICTURES, sizes))]
    lines += ["    None,", "};", ""]
    write(OUT / "Pictures.h", "\n".join(lines))

    # The background: whole rows, two pixels a byte, run-length coded.
    bw, bh, bpx = pixels(ART / "scenery" / "Background.png")
    if bw != 128 or bh > 133:
        sys.exit("art/scenery/Background.png must be 128 wide and at most 133 high")
    if CLEAR in bpx:
        sys.exit("art/scenery/Background.png has clear pixels")
    back = b"".join(rle(pack4([bpx[y * bw:(y + 1) * bw]])) for y in range(bh))

    # The font: a byte a column, bit 0 the top; widths from the ink.
    ww, wh, fpx = pixels(ART / "ui" / "Font.png")
    if (ww, wh) != (96, 28):
        sys.exit("art/ui/Font.png must be 96 x 28")
    glyphs = []
    for k in range(64):
        ox, oy = k % 16 * 6, k // 16 * 7
        cols = [sum(1 << y for y in range(7) if fpx[(oy + y) * ww + ox + x] != CLEAR) for x in range(6)]
        glyphs += cols

    # Stances.
    img, sub, det = a["StanceImgIdx"], a["SubsititueStance"], a["StanceDetails"]
    assert len(img) == 1163 and len(sub) == 1163 and len(det) == 4 * 1163
    steps = [tuple(s8(v & 255) for v in det[i:i + 4]) for i in range(0, len(det), 4)]

    # The player's left-facing stances are the right-facing ones the other way
    # round, so only the latter are kept, and the picture of each one's mirror.
    # (The Arduboy's Man_Vine_Entry_LH_07 moved the background a pixel more.)
    mirror = {}
    odd = (0, 0)
    for r in range(RIGHT, RIGHT + SIDED):
        y, f, m, b = steps[r]
        if steps[r + SIDE][:3] != (y, -f, -m) or (steps[r + SIDE][3] != -b and r != 473):
            sys.exit(f"StanceDetails: stance {r + SIDE} is not the mirror of stance {r}")
        if mirror.setdefault(img[r], img[r + SIDE]) != img[r + SIDE]:
            if odd != (0, 0):
                sys.exit(f"StanceImgIdx: stances {odd[0]} and {r + SIDE} both have another picture than their mirrors use")
            odd = (r + SIDE, img[r + SIDE])
    steps = steps[:RIGHT + SIDE] + steps[RIGHT + SIDE + SIDED:]
    img = img[:RIGHT + SIDE] + img[RIGHT + SIDE + SIDED:]
    kinds = sorted(set(steps))
    assert len(kinds) < 256
    subs = [(i, v) for i, v in enumerate(sub) if v != 65535]

    def points(name, per, skip=0):
        v = [swap16(x & 0xFFFF) for x in a[name]]
        return [x - 65536 if x > 32767 else x for x in v]
    ports, names = points("Port_Coords", 2), points("PortNames_Coords", 2)
    beach = points("BeachDetails", 3)
    assert len(ports) == 28 and len(names) == 28 and len(beach) == 42

    head = f"""#pragma once

// Written by scripts/make_data.py from data/, music/ and art/: do not edit.

#include <stdint.h>
#include <CHGame.h>

namespace Colour {{
    enum : uint8_t {{ {", ".join(NAMES)} }};
}}

namespace Tables {{

    constexpr uint32_t Signature = 0x{signature:08X}u;      // sdcard/CHAKANA.DAT's
    constexpr uint32_t Levels = {levels};                    // addresses in it
    constexpr uint16_t LevelBytes = {LEVEL_BYTES};
    constexpr uint32_t Routes = {routes};
    constexpr uint32_t RouteAt = {voyages};                 // u16 x 4 ways x 14 ports, 0xFFFF: none
    constexpr uint32_t RouteStarts = RouteAt + 112;         // u16 x, y for each of those
    constexpr uint32_t PortCosts = RouteStarts + 224;       // u8, 29 x 29
    constexpr uint32_t PortWays = PortCosts + 841;          // u8, 14 x 14
    constexpr uint8_t SkyRows = {133 - bh}, SkyColour = {bpx[0]};       // plain sky above the background's picture

    constexpr uint16_t FirstLeft = {RIGHT + SIDE}, LeftCount = {SIDED}, Side = {SIDE};     // stances kept only as their mirrors
    constexpr uint16_t OddStance = {odd[0]};                // and the one with a picture of its own
    constexpr uint8_t OddImage = {odd[1]};

    struct Move {{ int8_t y, foreground, middleground, background; }};
    struct Swap {{ uint16_t from, to; }};
    struct Spot {{ int16_t x, y; }};
    struct Beach {{ int16_t right, x, y; }};                  // right 0: its scroll goes on the left

"""
    body = """// Written by scripts/make_data.py from data/, music/ and art/: do not edit.

#include "Tables.h"

namespace Tables {

"""
    decl = []

    def add(kind, name, values, per=24):
        nonlocal body
        values = list(values)
        body += table(kind, name, values, per) + "\n"
        decl.append(f"    extern const {kind} {name}[{len(values)}];")

    def pairs(v, n):
        return ["{ " + ", ".join(map(str, v[i:i + n])) + " }" for i in range(0, len(v), n)]
    add("uint16_t", "Palette", [f"0x{rgb565(c):04X}" for c in PAL], 8)
    add("uint16_t", "SplashPalette", [f"0x{rgb565(c):04X}" for c in SPLASH_PAL], 8)
    add("uint16_t", "PictureAt", place)              # its block in the file, and from bit 11 its width in eights
    add("uint8_t", "FrameRoom", room)                # in sixteens of bytes
    add("uint8_t", "StanceImage", img, 32)
    add("uint8_t", "MirrorImage", [mirror.get(i, i) for i in range(max(mirror) + 1)], 32)
    add("uint8_t", "StanceMove", [kinds.index(s) for s in steps], 32)
    add("Move", "Moves", pairs([v for k in kinds for v in k], 4), 8)
    add("Swap", "Swaps", pairs([v for s in subs for v in s], 2), 8)
    add("Spot", "Ports", pairs(ports, 2), 7)
    add("Spot", "PortNameSpots", pairs(names, 2), 7)
    add("Beach", "Beaches", pairs(beach, 3), 7)
    add("uint8_t", "GambleFrames", a["GambleFrames"])
    add("uint8_t", "TrebochetImgs", a["TrebochetImgs"])
    add("int8_t", "SwingyX", a["swingyThing_X"])
    add("int8_t", "SwingyY", a["swingyThing_Y"])
    # (A throw starts at 20, one past the table: on the Arduboy that read the -1 after it.)
    add("int8_t", "BallY", [s8(v & 255) for v in a["Ball_Y"]] + [-1])
    add("int16_t", "PalmX", a["Palm_X"])
    add("uint8_t", "SwordLungePlayer", a["SwordLunge_Player"])
    add("uint8_t", "SwordLungeEnemy", a["SwordLunge_Enemy"])
    add("uint16_t", "StartingPorts", a["Starting_Ports"], 3)
    add("uint8_t", "Background", back, 32)
    add("uint8_t", "Font", glyphs, 24)
    main_tune, sail = score("MainTheme"), score("FastIntro")
    add("uint8_t", "MainTheme", main_tune, 32)
    add("uint8_t", "FastIntro", sail, 32)
    for name, _ in SFX:
        s = ", ".join(f"AUDIO_STEP({hz}, 0, {ms})" if hz else f"AUDIO_REST({ms})" for hz, ms in effect(name))
        body += f"    AUDIO_STEPS({name}) = {{ {s} }};\n"
    body += "\n    const audio::Effect Effects[] = {\n" + "".join(f"        AUDIO_EFFECT({n}, {p}),\n" for n, p in SFX) + "    };\n\n}\n"
    head += "\n".join(decl) + "\n    extern const audio::Effect Effects[8];\n\n}\n"
    write(OUT / "Tables.h", head)
    write(OUT / "Tables.cpp", body)

    # The sheet.
    W, x, y, tall = 1024, 0, 0, 0
    im = Image.new("RGB", (W, 4096), (96, 96, 110))
    for frame, splash in sheet:
        fw, fh = len(frame[0]), len(frame)
        if x + fw > W:
            x, y, tall = 0, y + tall + 2, 0
        pal = SPLASH_PAL if splash else PAL
        for j, r in enumerate(frame):
            for i, c in enumerate(r):
                if c != CLEAR:
                    im.putpixel((x + i, y + j), pal[c])
        x += fw + 2
        tall = max(tall, fh)
    im.crop((0, 0, W, y + tall)).save(ART / "sheet.png")

    print(f"sdcard/CHAKANA.DAT  {len(card):,} bytes ({len(records)} frames of {len(PICTURES)} pictures)")
    print(f"in flash            background {len(back)}, stances {2 * len(img) + len(mirror) + 4 * len(kinds) + 4 * len(subs)}, "
          f"tunes {len(main_tune)} + {len(sail)}")


if __name__ == "__main__":
    main()
