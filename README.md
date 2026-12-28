# Chakana Challenge for CHGame

Sail between the Incan ports, explore the temple at each and find its spinning Chakana. Find all 14 to win.

This is Press Play On Tape's Arduboy FX game *Chakana Challenge*, ported to CHGame. The Arduboy version used four shades of grey; this one has 15 colours. The Arduboy project is kept, untouched, in [original/](original/).

- Game: Press Play On Tape
- Splash screen: Press Play On Tape's, from Regicide for CHGame

## The SD card

The levels and pictures were on the Arduboy's FX flash chip. Here they are in one file on the SD card:

**Copy [sdcard/CHAKANA.DAT](sdcard/) to the top level (root) of the card.** The game also finds it in a folder called `SDCARD`, in case the whole folder was copied.

- The card must be FAT16 or FAT32. A 64 GB or larger card comes as exFAT and must be reformatted.
- The file goes with the game that was built with it. After changing the art or the data and rebuilding, copy the new file to the card too: one from another build is refused.

If something is wrong, the game says what and looks again every second: **NO SD CARD**, **FILE NOT FOUND**, **WRONG FILE** (from another build) or **CARD ERROR** (it stopped answering).

The `.chgame` cart carries this file too. Copy it by hand if you install the program any other way.

## Controls

| Button | Exploring | Sword fight | Map | Menus |
|---|---|---|---|---|
| D-pad | Walk; climb ladders and vines | LEFT / RIGHT: step. DOWN: put the sword away | Scroll | Choose |
| A | Jump; with LEFT / RIGHT, a running jump. Pull a lever, play the wheel | Jump | Choose the port in the ring, then sail | Choose |
| B | Inventory | Strike | Ports visited, and exit | Back |
| START | Hold for 3 s to go back to the CHGame menu | | | |

- To use a tool, stand right next to the obstacle and choose the tool in the inventory: the hammer for wooden barriers, the pinch bar for crates, the key for doors, the life saver at the water's edge.
- To fight, choose the sword in the inventory when a swordsman is near.
- To catch a swinging vine, run at it and hold A as it swings towards you.
- An amulet wards off one arrow, ball or sword.
- If you're stuck, open the inventory and choose MORE, then RESET, to start the level again.

## Art

Every picture is a PNG in [art/](art/), at the size it's drawn:

| Folder | Pictures |
|---|---|
| `art/tiles/` | The blocks, ladders, vines, stairs, slides and water |
| `art/items/` | Pick-ups, tools, traps, levers and doors |
| `art/players/` | The player and the enemies |
| `art/scenery/` | The background, palms, waves, boats and the map |
| `art/ui/` | The logo, font, scroll, inventory panel, hearts and cursors |
| `art/splash/` | The splash, in its own colours |

Frames run left to right, then down. Keep each PNG the same size; a picture's frame size is in `PICTURES` in [scripts/make_data.py](scripts/make_data.py).

After editing any of them, rebuild the data file, then the game:

```
python3 scripts/make_data.py
sh scripts/build.sh
```

`make_data.py` only reads the PNGs. It writes `sdcard/CHAKANA.DAT`, the tables in `src/platform/`, and `art/sheet.png`, every frame on one sheet to check the result.

- **Water:** `Crate_39`, `Crate_40` and `Crate_41` in `art/tiles/` move together, so keep all three the same size (16 frames of 16 × 16).
- **Transparency:** magenta (#FF00FF) is see-through. Fully transparent pixels work too.
- **Colours:** the game has 15 colours (`PAL` in [scripts/palette.py](scripts/palette.py)), and any other colour becomes the nearest of those. To pick them in an editor, use [art/palette/ChakanaChallenge.clr](art/palette/) (the Mac colour picker: Colour Palettes tab, menu > Open...), `.ase` (Photoshop, Aseprite, Affinity, Pixelmator) or `.gpl` (GIMP, Aseprite). `ChakanaChallenge_Splash.*` hold the splash's colours. If you change `PAL`, run `python3 scripts/make_swatches.py` to remake them.
- **Not on the card:** `art/scenery/Background.png` and `art/ui/Font.png` go into the program, because they're drawn every frame. A busier background takes more flash. The background is 128 wide and up to 133 high; if it's less, the sky above it is filled with the colour of its top left pixel.

`scripts/draw_art.py` drew the first coloured PNGs from the Arduboy's greys. It never replaces a PNG that exists unless you name it after `--force`, so your edits are safe.

## Levels and tables

[data/](data/) holds the Arduboy's tables: `Level_00.txt` to `Level_13.txt` (tiles, items, enemies), `Ports.txt`, `BoatCoords.txt`, `Stances.txt` (each pose's picture and movement) and `Tables.txt`. `make_data.py` reads them too.

The program keeps only the player's right-facing poses and mirrors them, so a change to one in `Stances.txt` must be made to its left-facing twin as well. `make_data.py` stops and names the pose if they differ.

## Sound

CHGame has one buzzer. It plays the first voice of the Arduboy's tunes, with the second voice in its rests, under the effects. Both are made from [music/](music/) by `make_data.py`. The title menu has all sound, effects only, or off.

## Changes from the Arduboy version

- **Colour**, with the pictures redrawn: sky, mountains and a temple behind, a coloured map.
- **The whole height of the level is on screen.** The Arduboy showed half of it and scrolled up and down.
- **Smoother movement.** The game still moves people every fourth tick, but the view slides between those steps.
- **Always on screen:** lives, health and chakanas. A swordsman's health shows over his head.
- **The whole inventory** is on the panel at once, and the port's name shows as a level starts.
- **The arrival at the beach** is drawn from its parts. It was 91 full-screen pictures.
- **Progress is saved** whenever you return to the map as well as at the start of a level, in the chip's own flash. Installing a new build may clear it.
- **Fixes:**
  - the standing jump facing forward uses the right poses;
  - the sixth thing picked up is no longer lost;
  - a swinging trap hits once, and the player falls properly;
  - chakanas stop at 255 instead of wrapping round to 0;
  - the player's sword lunges the right way facing left;
  - reading past the edge of the level's map no longer gives stray tiles.

RESET doesn't cost a life, although the Arduboy's instructions say it does: its program never took one.

## Building

Open `ChakanaChallenge_CH.ino` in the Arduino IDE with the CHGame board package, then choose board Rev0 or Rev1. Or, without the IDE:

```
sh scripts/build.sh            # both boards; or rev0 / rev1
```

It writes `build/rev0/ChakanaChallenge_CH.bin` and `build/rev1/ChakanaChallenge_CH.bin`. The game uses about 50.3 KB of flash and 18.4 KB of RAM (2 KB more is the stack). **Flash is nearly full:** the program must end by 50,432 bytes, where the saved game begins, and `build.sh` stops with an error if it doesn't. About 100 bytes are left.

To pack both into `build/ChakanaChallenge_CH.chgame` for the SD card menu:

```
python3 scripts/make_chgame.py
```

The menu picture is [docs/cart.png](docs/cart.png), made from the art by `python3 scripts/make_cart.py`. The Arduboy original has no licence file, so the package has none either.

## Testing on a computer

```
sh scripts/host_test/run.sh [ticks in each level]
```

This plays the game on a Mac with stand-ins for the CHGame libraries, reading `sdcard/CHAKANA.DAT` as the card. It stops on undefined behaviour, a bad sound, drawing while a frame is being sent, or a card error. It goes through the splash, title, map, a voyage, the inventory, losing a life and the endings, checks that a saved game comes back the same, and plays every level with random buttons (4,000 ticks each if not given). Frames are saved to `scripts/host_test/shots/`.
