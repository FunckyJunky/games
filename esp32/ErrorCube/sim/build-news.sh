#!/bin/sh
# Builds the PC simulator for NEWS-CUBE (sim/newssim): all of ERROR-CUBE + esp32/NewsCube/src/news (it starts in the
# NEWS web app). The app's get() reads files: SIM_WEB = the site's public/ folder, SIM_WX = a saved weather answer.
#   sh sim/build-news.sh
#   printf 'wait 9000\nshot cover\n' | SIM_WEB=../../public SIM_WX=wx.json ./sim/newssim --out /tmp/n --apps ../../public/cube/apps
# SIM_NOWIFI=1: starts with no WiFi (the WiFi screen); SIM_EPOCH=seconds: the clock; SIM_FETCHLOG=1: prints each get().
cd "$(dirname "$0")/.."
N=../NewsCube/src/news
g++ -O2 -std=c++17 -Wno-unused-result -DNEWS_SIM -include $N/news_config.h -o sim/newssim sim/sim.cpp sim/simsys.cpp \
  src/core/gfx.cpp src/core/g3d.cpp src/core/fx.cpp src/core/holo.cpp src/core/img.cpp src/core/media.cpp src/ui/ui.cpp src/ui/buttons.cpp src/apps/*.cpp src/js/jsapp.cpp \
  $N/news.cpp -x c src/js/duktape.c src/lib/cubeqr.c -x none -lm -lz
