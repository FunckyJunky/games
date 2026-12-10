#!/bin/bash
# build.sh: draws every EinkClock screen on this PC into sim/out/*.png (and sheet.png with all faces).
#   sim/build.sh [hour min lang h12 bat charging]     lang: 0 EN, 1 NL, 2 DE; env DATE=1 (date on), SAVE=0 (no moon), NOWX=1
set -e
cd "$(dirname "$0")"
mkdir -p out
g++ -O2 -std=c++17 -o out/sim sim.cpp ../gfx.cpp ../faces.cpp -lm
rm -f out/*.pbm out/face*.png
./out/sim out "$@"
python3 topng.py out
