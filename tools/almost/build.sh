#!/bin/bash
# build.sh: ALMOST for the PC (tst = test build, almost) and the FunKey S (almost.opk).
# Needs SDL 1.2, squashfs-tools and the FunKey SDK 2.3.0 in /opt (../funkey-daily/setup-env.sh). Voices: python3 mkvoice.py (only when lines.txt changes).
set -e; cd "$(dirname "$0")"; O=${OUT:-/tmp/almost-build}; mkdir -p "$O"
F="-std=gnu99 -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-stringop-overflow -Wno-format-truncation -ffp-contract=off"
export PATH=/opt/sdl12/bin:$PATH; P="$(sdl-config --cflags) -I/opt/sdl12/include"; L="$(sdl-config --libs) -lm"
gcc -O3 $F $P -DTEST main.c -o $O/tst $L; gcc -O3 $F $P main.c -o $O/almost $L
CC=/opt/FunKey-sdk-2.3.0/bin/arm-funkey-linux-musleabihf-gcc; SR=$($CC -print-sysroot)
A="-O3 -march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -fno-math-errno -DFUNKEY -I$SR/usr/include -s"
$CC $A $F main.c -o $O/almost.funkey -lSDL -lpthread -lm; $CC $A $F -DTEST main.c -o $O/tst.funkey -lSDL -lpthread -lm
D=$(mktemp -d); cp $O/almost.funkey $D/almost; cp opk/almost.funkey-s.desktop opk/almost.png $D/; (cd $D && mksquashfs * $O/almost.opk -all-root -no-xattrs -noappend -no-exports >/dev/null); ls -l $O/almost.opk
