#!/bin/sh
# Builds the PC simulator for LOG-CUBE (sim/logsim): all of ERROR-CUBE + esp32/LogCube/src/log (it starts with the wood).
# Extra commands: mic DB DEEP [LR [COH]] (what the microphones hear: dBFS, how deep 0..1, left/right, how alike), fire lit|out, touch X Y 1|0, sent,
# accel X Y Z (a shake: two jolts). printf 'wait 1000\nshot log\n' | ./sim/logsim --out /tmp/l
cd "$(dirname "$0")/.."
L=../LogCube/src/log
g++ -O2 -std=c++17 -Wno-unused-result -DLOG_SIM -include $L/log_config.h -o sim/logsim sim/sim.cpp sim/simsys.cpp \
  src/core/gfx.cpp src/core/g3d.cpp src/core/fx.cpp src/core/holo.cpp src/core/img.cpp src/core/media.cpp src/ui/ui.cpp src/ui/buttons.cpp src/apps/*.cpp src/js/jsapp.cpp \
  $L/log.cpp $L/sense.cpp $L/fire_link.cpp $L/mgfx.cpp -x c src/js/duktape.c src/lib/cubeqr.c -x none -lm -lz
