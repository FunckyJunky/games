#!/bin/bash
# build.sh: draws every EinkClock screen on this PC into sim/out/*.png.
#   sim/build.sh [hour min h12 bat charging usb saving]     bat: 0 low, 1 medium, 2 full
set -e
cd "$(dirname "$0")"
mkdir -p out
g++ -O2 -std=c++17 -o out/sim sim.cpp ../gfx.cpp ../faces.cpp -lm
rm -f out/*.pbm out/face*.png
./out/sim out "$@"
python3 topng.py out
