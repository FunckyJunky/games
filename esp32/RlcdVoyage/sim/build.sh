#!/usr/bin/env bash
# Draws VOYAGE.EXE's screens on a PC (see sim.cpp): ./build.sh [dir with state.json + map.bin] -> sim/out/.
# Needs ArduinoJson 7 (its src folder: ARDUINOJSON, default ~/Arduino/libraries/ArduinoJson/src).
set -e
cd "$(dirname "$0")"
mkdir -p out
AJ=${ARDUINOJSON:-$HOME/Arduino/libraries/ArduinoJson/src}
g++ -O1 -Wall -std=c++17 -I"$AJ" -o out/sim sim.cpp ../gfx.cpp ../screen.cpp ../parse.cpp ../battery.cpp
./out/sim "${1:-data}"
python3 - <<'PY' || true
import glob
from PIL import Image
for p in glob.glob('out/*.ppm'):
    Image.open(p).resize((800, 600), Image.NEAREST).save(p[:-4] + '.png')
PY
