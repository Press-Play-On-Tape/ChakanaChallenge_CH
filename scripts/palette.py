"""Chakana Challenge's colours on CHGame, shared by the art scripts.

The game draws in 15 colours. Index 15 is the see-through one, shown as
magenta (255, 0, 255) in the PNGs and never drawn. scripts/make_data.py
writes src/platform/Tables.cpp from this list, so a colour changed here
changes everywhere (then run make_swatches.py too).
"""

PAL = [
    (24, 16, 32),       #  0 ink: outlines, text, hair
    (255, 255, 255),    #  1 white: snow, foam, sails, sparkles
    (255, 232, 180),    #  2 cream: parchment, skin, highlights
    (255, 204, 48),     #  3 gold: chakanas
    (240, 128, 32),     #  4 orange: flame, gold's shade
    (208, 40, 48),      #  5 red: the poncho, hearts
    (92, 48, 36),       #  6 dark brown: shadowed stone, wood
    (164, 100, 60),     #  7 brown: stone in shade, trunks
    (220, 164, 100),    #  8 sandstone: lit stone, sand
    (16, 84, 64),       #  9 deep green: jungle
    (56, 152, 64),      # 10 green: grass, leaves
    (164, 212, 72),     # 11 light green: lit leaves
    (36, 60, 136),      # 12 deep blue: deep sea, far mountains
    (56, 140, 220),     # 13 blue: sky, sea
    (164, 220, 248),    # 14 pale blue: haze, steel, shallows
    (255, 0, 255),      # 15 clear (never drawn)
]

NAMES = ["Ink", "White", "Cream", "Gold", "Orange", "Red", "DarkBrown", "Brown", "Sand",
         "DeepGreen", "Green", "LightGreen", "DeepBlue", "Blue", "PaleBlue", "Clear"]

CLEAR = 15

# The Press Play On Tape splash's own colours, from Regicide for CHGame.
# Only the pictures in art/splash use them.
SPLASH_PAL = [(0, 0, 0), (255, 255, 255), (0, 0, 255), (37, 155, 255), (251, 0, 61), (253, 146, 9),
              (255, 255, 10), (15, 119, 64)] + [(0, 0, 0)] * 7 + [(255, 0, 255)]
