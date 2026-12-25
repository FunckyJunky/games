#!/bin/bash
# build.sh: LAST LIGHT for the PC (tst = test build, lastlight) and the FunKey S (lastlight.opk).
# Needs SDL 1.2 (libsdl1.2-dev), squashfs-tools and the FunKey SDK 2.3.0 in /opt. Voices: python3 mkvoice.py (only when lines.txt changes).
set -e; cd "$(dirname "$0")"; O=${OUT:-/tmp/lastlight-build}; mkdir -p "$O"
F="-std=gnu99 -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-stringop-overflow -Wno-format-truncation -ffp-contract=off"
P="$(sdl-config --cflags)"; L="$(sdl-config --libs) -lm"
gcc -O3 $F $P -DTEST main.c -o $O/tst $L; gcc -O3 $F $P main.c -o $O/lastlight $L
CC=/opt/FunKey-sdk-2.3.0/bin/arm-funkey-linux-musleabihf-gcc; SR=$($CC -print-sysroot)
A="-O3 -march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -fno-math-errno -DFUNKEY -I$SR/usr/include -s"
$CC $A $F main.c -o $O/lastlight.funkey -lSDL -lpthread -lm; $CC $A $F -DTEST main.c -o $O/tst.funkey -lSDL -lpthread -lm
D=$(mktemp -d); cp $O/lastlight.funkey $D/lastlight; cp opk/lastlight.funkey-s.desktop opk/lastlight.png $D/; (cd $D && mksquashfs * $O/lastlight.opk -all-root -no-xattrs -noappend -no-exports >/dev/null); ls -l $O/lastlight.opk
