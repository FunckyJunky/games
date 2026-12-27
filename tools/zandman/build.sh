#!/bin/bash
# build.sh: The Sand-Man for the PC (tst = test build, zandman) and the FunKey S (zandman.opk). Data first: see README.md
set -e; cd "$(dirname "$0")"; O=${OUT:-/tmp/zandman-build}; mkdir -p "$O"; export PATH=/opt/sdl12/bin:$PATH
F="-std=gnu99 -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-stringop-overflow -Wno-stringop-truncation -Wno-format-truncation -Wno-unused-variable -Wno-unused-but-set-variable -Wno-maybe-uninitialized -ffp-contract=off -fno-strict-aliasing"
P="-I/opt/sdl12/include $(sdl-config --cflags)"; L="$(sdl-config --libs) -lm"
gcc -O3 $F $P -DTEST main.c -o $O/tst $L
[ "$1" = pc ] && exit 0
gcc -O3 $F $P main.c -o $O/zandman $L
# -fno-auto-inc-dec: GCC 10 otherwise makes "vst1.64 {d22}, [r3], r3" in pl_mpeg.h, which writes outside the picture (crash in 1.0). The check below stops the build if it comes back.
CC=/opt/FunKey-sdk-2.3.0/bin/arm-funkey-linux-musleabihf-gcc; SR=$($CC -print-sysroot)
A="-O3 -march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -fno-math-errno -fno-trapping-math -fno-auto-inc-dec -DFUNKEY -I$SR/usr/include -s"
$CC $A $F main.c -o $O/zandman.funkey -lSDL -lpthread -lm; $CC $A $F -DTEST main.c -o $O/tst.funkey -lSDL -lpthread -lm
${CC%gcc}objdump -d --no-show-raw-insn $O/zandman.funkey | grep -E 'vst1|vld1' | grep -E '\[(r[0-9]+|ip|lr|fp|sl)[^]]*\], \1\b' && { echo "wrong instruction, see above"; exit 1; }
D=$(mktemp -d); cp $O/zandman.funkey $D/zandman; cp opk/zandman.funkey-s.desktop opk/zandman.png $D/; cp -r data $D/data
(cd $D && mksquashfs * $O/zandman.opk -all-root -no-xattrs -noappend -no-exports >/dev/null); rm -rf $D; ls -l $O/zandman.opk
