#!/bin/sh
# Builds the PC simulator for TOLK-CUBE (sim/tolksim): all of ERROR-CUBE + esp32/TolkCube/src/tolk (it starts in the
# search). The dictionary: /tmp/cubesim/sd/TOLK (copy public/tolk/data there, or let it "download" from SIM_WEB).
#   sh sim/build-tolk.sh
#   printf 'wait 2000\nshot home\n' | ./sim/tolksim --out /tmp/t
cd "$(dirname "$0")/.."
T=../TolkCube/src/tolk
g++ -O2 -std=c++17 -Wno-unused-result -DTOLK_SIM -include $T/tolk_config.h -o sim/tolksim sim/sim.cpp sim/simsys.cpp \
  src/core/gfx.cpp src/core/g3d.cpp src/core/fx.cpp src/core/holo.cpp src/core/img.cpp src/core/media.cpp src/ui/ui.cpp src/ui/buttons.cpp src/apps/*.cpp src/js/jsapp.cpp \
  $T/tolk.cpp $T/tolkdb.cpp $T/tgfx.cpp -x c src/js/duktape.c src/lib/cubeqr.c -x none -lm -lz
