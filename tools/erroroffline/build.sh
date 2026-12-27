#!/bin/bash
# build.sh: error.offline for the PC (tst, erroroffline) and the FunKey S (erroroffline.opk). First: python3 pipe/fetch.py + pipe/make.py (sound and day.gen.h).
# Needs SDL 1.2, squashfs-tools and the FunKey SDK 2.3.0 in /opt (../funkey-daily/setup-env.sh). "build.sh pc" = only the PC.
set -e; cd "$(dirname "$0")"; O=${OUT:-build}; mkdir -p "$O"
F="-std=gnu99 -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable -Wno-parentheses -Wno-format-truncation -Wno-stringop-overflow -Wno-array-bounds -Wno-maybe-uninitialized -Wno-char-subscripts -ffast-math"
export PATH=/opt/sdl12/bin:$PATH; P="$(sdl-config --cflags) -I/opt/sdl12/include"; L="$(sdl-config --libs) -lm"
gcc -O2 $F $P -DTEST main.c -o $O/tst $L; gcc -O3 $F $P main.c -o $O/erroroffline $L
[ "$1" = pc ] && exit 0
CC=/opt/FunKey-sdk-2.3.0/bin/arm-funkey-linux-musleabihf-gcc; SR=$($CC -print-sysroot)
A="-O3 -march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -DFUNKEY -I$SR/usr/include -s"
$CC $A $F main.c -o $O/erroroffline.funkey -lSDL -lpthread -lm; $CC $A $F -DTEST main.c -o $O/tst.funkey -lSDL -lpthread -lm
D=$(mktemp -d); cp $O/erroroffline.funkey $D/erroroffline; cp $O/data/* $D/; cp assets/clips/*.eoclip $D/ 2>/dev/null || true; cp opk/erroroffline.funkey-s.desktop opk/erroroffline.png $D/; rm -f $O/erroroffline.opk
(cd $D && mksquashfs * "$OLDPWD/$O/erroroffline.opk" -all-root -no-xattrs -noappend -no-exports >/dev/null); ls -l $O/erroroffline.opk
