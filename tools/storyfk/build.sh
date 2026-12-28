#!/bin/bash
# build.sh <sig|pri> [pc]: a story for the PC (tst = test build) and the FunKey S (.opk). Data first: see README.md
set -e; cd "$(dirname "$0")"; G=$1; A_=$(sed -n 's/^#define APP "\(.*\)"/\1/p' $G/cfg.h); O=${OUT:-/tmp/storyfk}/$G; mkdir -p "$O"; export PATH=/opt/sdl12/bin:$PATH
F="-std=gnu99 -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-stringop-overflow -Wno-stringop-truncation -Wno-format-truncation -Wno-unused-variable -Wno-unused-but-set-variable -Wno-maybe-uninitialized -ffp-contract=off -fno-strict-aliasing -I$G -I."
P="-I/opt/sdl12/include $(sdl-config --cflags)"; L="$(sdl-config --libs) -lm"
gcc -O3 $F $P $X -DTEST main.c -o $O/tst $L
[ "$2" = pc ] && exit 0
gcc -O3 $F $P main.c -o $O/$A_ $L
# -fno-auto-inc-dec: GCC 10 otherwise makes "vst1.64 {d22}, [r3], r3" in pl_mpeg.h, which writes outside the picture. The check below stops the build if it comes back.
CC=/opt/FunKey-sdk-2.3.0/bin/arm-funkey-linux-musleabihf-gcc; SR=$($CC -print-sysroot)
A="-O3 -march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -fno-math-errno -fno-trapping-math -fno-auto-inc-dec -DFUNKEY -I$SR/usr/include -s"
$CC $A $F main.c -o $O/$A_.funkey -lSDL -lpthread -lm; $CC $A $F -DTEST main.c -o $O/tst.funkey -lSDL -lpthread -lm
${CC%gcc}objdump -d --no-show-raw-insn $O/$A_.funkey | grep -E 'vst1|vld1' | grep -E '\[(r[0-9]+|ip|lr|fp|sl)[^]]*\], \1\b' && { echo "wrong instruction, see above"; exit 1; }
D=$(mktemp -d); cp $O/$A_.funkey $D/$A_; cp $G/$A_.funkey-s.desktop $G/$A_.png $D/; cp -r $G/data $D/data
(cd $D && mksquashfs * $O/$A_.opk -all-root -no-xattrs -noappend -no-exports >/dev/null); rm -rf $D; ls -l $O/$A_.opk
