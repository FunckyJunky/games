#!/bin/bash
# build.sh: ALL OF US for the PC (tst = test build, allofus) and the FunKey S (allofus.opk).
# Needs SDL 1.2, squashfs-tools and the FunKey SDK 2.3.0 in /opt (../funkey-daily/setup-env.sh). Voices: mkvoice.py (only when lines.txt changes).
set -e; cd "$(dirname "$0")"; O=${OUT:-/tmp/allofus-build}; mkdir -p "$O"
F="-std=gnu99 -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-stringop-overflow -Wno-format-truncation -ffast-math -fno-finite-math-only"
export PATH=/opt/sdl12/bin:$PATH; P="$(sdl-config --cflags) -I/opt/sdl12/include"; L="$(sdl-config --libs) -lm"
gcc -O3 $F $P -DTEST main.c -o $O/tst $L; [ "$1" = quick ] && exit 0
gcc -O3 $F $P main.c -o $O/allofus $L
CC=/opt/FunKey-sdk-2.3.0/bin/arm-funkey-linux-musleabihf-gcc; SR=$($CC -print-sysroot)
A="-O3 -march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -fno-auto-inc-dec -DFUNKEY -I$SR/usr/include -s"
$CC $A $F main.c -o $O/allofus.funkey -lSDL -lpthread -lm; $CC $A $F -DTEST main.c -o $O/tst.funkey -lSDL -lpthread -lm
D=$(mktemp -d); cp $O/allofus.funkey $D/allofus; cp opk/allofus.funkey-s.desktop opk/allofus.png $D/; (cd $D && mksquashfs * $O/allofus.opk -all-root -no-xattrs -noappend -no-exports >/dev/null); ls -l $O/allofus.opk
${CC%gcc}objdump -d --no-show-raw-insn $O/allofus.funkey | grep -E 'vst1|vld1' | grep -E '\[(r[0-9]+|ip|lr|fp|sl)[^]]*\], \1\b' && { echo "wrong instruction (GCC 10, see tools/zandman/build.sh)"; exit 1; } || true
