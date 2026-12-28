#!/bin/bash
# build.sh: WINDOW SEAT for the PC (tst = test build, windowseat) and the FunKey S (windowseat.opk).
# Needs SDL 1.2, squashfs-tools and the FunKey SDK 2.3.0 in /opt (../funkey-daily/setup-env.sh). Voices: mkvoice.py (only when lines.txt changes).
set -e; cd "$(dirname "$0")"; O=${OUT:-/tmp/windowseat-build}; mkdir -p "$O"
F="-std=gnu99 -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-stringop-overflow -Wno-format-truncation -ffp-contract=off"
export PATH=/opt/sdl12/bin:$PATH; P="$(sdl-config --cflags) -I/opt/sdl12/include"; L="$(sdl-config --libs) -lm"
gcc -O3 $F $P -DTEST main.c -o $O/tst $L; [ "$1" = quick ] && exit 0
gcc -O3 $F $P main.c -o $O/windowseat $L
CC=/opt/FunKey-sdk-2.3.0/bin/arm-funkey-linux-musleabihf-gcc; SR=$($CC -print-sysroot)
A="-O3 -march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -fno-math-errno -DFUNKEY -I$SR/usr/include -s"
$CC $A $F main.c -o $O/windowseat.funkey -lSDL -lpthread -lm; $CC $A $F -DTEST main.c -o $O/tst.funkey -lSDL -lpthread -lm
D=$(mktemp -d); cp $O/windowseat.funkey $D/windowseat; cp opk/windowseat.funkey-s.desktop opk/windowseat.png $D/; (cd $D && mksquashfs * $O/windowseat.opk -all-root -no-xattrs -noappend -no-exports >/dev/null); ls -l $O/windowseat.opk
