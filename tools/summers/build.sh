#!/bin/bash
# build.sh: PC test build (tst), PC game (summers), FunKey build and summers.opk
set -e; cd "$(dirname "$0")"; export PATH=/opt/sdl12/bin:$PATH
F="-std=gnu99 -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-stringop-overflow -ffp-contract=off"
P="-I/opt/sdl12/include $(sdl-config --cflags)"; L="$(sdl-config --libs) -lm"
gcc -O3 $F $P -DTEST main.c -o tst $L; gcc -O3 $F $P main.c -o summers $L
CC=/opt/FunKey-sdk-2.3.0/bin/arm-funkey-linux-musleabihf-gcc; SR=$($CC -print-sysroot)
A="-O3 -march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -fno-math-errno -DFUNKEY -I$SR/usr/include -s"
$CC $A $F main.c -o summers.funkey -lSDL -lpthread -lm; $CC $A $F -DTEST main.c -o tst.funkey -lSDL -lpthread -lm
D=$(mktemp -d); cp summers.funkey $D/summers; cp opk/summers.funkey-s.desktop opk/summers.png $D/; (cd $D && mksquashfs * $OLDPWD/summers.opk -all-root -no-xattrs -noappend -no-exports >/dev/null); ls -l summers.opk
