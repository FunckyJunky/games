#!/bin/bash
# build.sh <MiniMouse|MiniBuddy>: both builds of a mini board program (error.blue/mini) and put them on the site.
#   the USB build has no WiFi code at all; the WiFi build (-DMINI_WIFI=1) also takes programs over WiFi.
# Needs arduino-cli and the espressif:esp32 core 3.3.x by hand (esp32/HomeFront/README.md), ArduinoJson 7.
# ARD = the sketchbook that holds hardware/ and libraries/ (default /home/claude/ard).
set -e
G=$(cd "$(dirname "$0")/../.." && pwd); S=$1; ARD=${ARD:-/home/claude/ard}; CLI=${CLI:-$(command -v arduino-cli || echo ~/bin/arduino-cli)}
export ARDUINO_DIRECTORIES_USER=$ARD
CT=$(ls -d $ARD/ctags $HOME/.arduino15/packages/builtin/tools/ctags/* 2>/dev/null | head -1)
for v in usb wifi; do
  X=(); [ $v = wifi ] && X=(--build-property "compiler.cpp.extra_flags=-DMINI_WIFI=1")
  $CLI compile --fqbn "espressif:esp32:esp32c6:CDCOnBoot=cdc,FlashSize=8M,PartitionScheme=default_8MB" --libraries "$G/esp32/libraries" \
    ${CT:+--build-property "runtime.tools.ctags.path=$CT"} "${X[@]}" --build-path /tmp/mini-$S-$v "$G/esp32/$S" 2>&1 | grep -v "^WARNING\|unspecified" | tail -${LINES_OUT:-25}
  [ "${PIPESTATUS[0]}" = 0 ]
done
[ -n "$NOPUB" ] || python3 "$G/tools/mini/publish.py" "$G" "$S"
