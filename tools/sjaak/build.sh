#!/bin/bash
# build.sh: SJAAK 1990 for the PC (tst = test build, sjaak1990) and the FunKey S (sjaak1990.opk).
# Needs SDL 1.2, squashfs-tools and the FunKey SDK 2.3.0 in /opt (../funkey-daily/setup-env.sh). Voices: python3 mkvoice.py status.json (only when lines.txt changes).
set -e; cd "$(dirname "$0")"; O=${OUT:-/tmp/sjaak-build}; mkdir -p "$O"
F="-std=gnu99 -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-stringop-overflow -Wno-format-truncation -Wno-unused-variable -ffp-contract=off"
export PATH=/opt/sdl12/bin:$PATH; P="$(sdl-config --cflags) -I$(sdl-config --prefix)/include"; L="$(sdl-config --libs) -lm"
gcc -O3 $F $P -DTEST main.c -o $O/tst $L; gcc -O3 $F $P main.c -o $O/sjaak1990 $L
CC=/opt/FunKey-sdk-2.3.0/bin/arm-funkey-linux-musleabihf-gcc; SR=$($CC -print-sysroot)
A="-O3 -march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -fno-math-errno -DFUNKEY -I$SR/usr/include -s"
$CC $A $F main.c -o $O/sjaak1990.funkey -lSDL -lpthread -lm; $CC $A $F -DTEST main.c -o $O/tst.funkey -lSDL -lpthread -lm
D=$(mktemp -d); cp $O/sjaak1990.funkey $D/sjaak1990; cp opk/sjaak1990.funkey-s.desktop opk/sjaak1990.png $D/; (cd $D && mksquashfs * $O/sjaak1990.opk -all-root -no-xattrs -noappend -no-exports >/dev/null); ls -l $O/sjaak1990.opk
