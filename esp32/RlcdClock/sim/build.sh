#!/usr/bin/env bash
# Draws the clock's screens on a PC (see sim.cpp). Output in sim/out/.
set -e
cd "$(dirname "$0")"
mkdir -p out
g++ -O1 -Wall -std=c++17 -o out/sim sim.cpp ../gfx.cpp ../screen.cpp ../battery.cpp
./out/sim
python3 - <<'EOF' || true
import glob
from PIL import Image
for p in glob.glob('out/*.ppm'):
    Image.open(p).resize((800, 600), Image.NEAREST).save(p[:-4] + '.png')
EOF
