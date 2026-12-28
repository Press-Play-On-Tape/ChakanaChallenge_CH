#!/bin/sh
# Plays Chakana Challenge on this computer (not the board): an autopilot from
# the splash, through the title and the map, and into every port's level,
# saving frames to scripts/host_test/shots/*.png (3x, if python3 has Pillow).
# It reads sdcard/CHAKANA.DAT as the card.
#
#     sh scripts/host_test/run.sh [ticks in each level]        (from anywhere)
#
# inc/ and host.cpp stand in for CHGame, CHGfx and CHSd. (UBSan only:
# AddressSanitizer does not run on every Mac.)
set -e
cd "$(dirname "$0")"
ROOT=../..
rm -rf shots build; mkdir -p shots build/card_empty build/card_folder/SDCARD
ln -s "$(cd ../../sdcard && pwd)/CHAKANA.DAT" build/card_folder/SDCARD/CHAKANA.DAT
# What the board's core defines, that a game might test for.
CORE="-DDEBUG=0 -DARDUINO=10607 -DARDUINO_ARCH_CH32 -DCH32X035"
clang++ -std=c++17 -O1 -g -fsanitize=undefined,bounds -fno-sanitize=shift-base -fno-sanitize-recover=undefined -Wno-everything -DHOST_TEST $CORE $HOSTFLAGS \
    -Iinc -I$ROOT main.cpp host.cpp $(find $ROOT/src -name '*.cpp') -o build/host
./build/host "${1:-4000}"
python3 -c "
import glob
from PIL import Image
for p in glob.glob('shots/*.ppm'): Image.open(p).resize((384, 384), Image.NEAREST).save(p[:-4] + '.png')
" 2>/dev/null && rm -f shots/*.ppm || true
