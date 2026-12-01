#!/bin/sh
# Builds the PC simulator for MUSIC-CUBE (sim/musicsim): all of ERROR-CUBE + esp32/MusicCube/src/music (it starts in
# the player). The songs: /tmp/cubesim/sd (MP3s at the top move into MUSIC). Keys: btn 0|1 1|0 (- / +), pwr 0.
#   sh sim/build-music.sh
#   printf 'wait 3000\nshot player\n' | ./sim/musicsim --out /tmp/m
cd "$(dirname "$0")/.."
M=../MusicCube/src/music
g++ -O2 -std=c++17 -Wno-unused-result -DMUSIC_SIM -include $M/music_config.h -o sim/musicsim sim/sim.cpp sim/simsys.cpp \
  src/core/gfx.cpp src/core/g3d.cpp src/core/fx.cpp src/core/holo.cpp src/core/img.cpp src/core/media.cpp src/ui/ui.cpp src/ui/buttons.cpp src/apps/*.cpp src/js/jsapp.cpp \
  $M/music.cpp $M/vis.cpp $M/mgfx.cpp -x c src/js/duktape.c src/lib/cubeqr.c -x none -lm -lz
