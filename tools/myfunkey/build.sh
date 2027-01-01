#!/bin/bash
# build.sh: MY FUNKEY for the PC (tst) and the FunKey S (myfunkey.funkey, myfunkey.opk). Needs what tools/funkey-daily/setup-env.sh installs.
set -e; cd "$(dirname "$0")"; O=${OUT:-/tmp/myfunkey-build}; mkdir -p "$O"; export PATH=/opt/sdl12/bin:$PATH; F="-std=gnu99 -O2 -Wall -Wno-format-truncation -Wno-misleading-indentation"
gcc $F $(sdl-config --cflags) -I/opt/sdl12/include -DTEST main.c -o $O/tst $(sdl-config --libs)
CC=/opt/FunKey-sdk-2.3.0/bin/arm-funkey-linux-musleabihf-gcc; A="-march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -DFUNKEY -I$($CC -print-sysroot)/usr/include -s"
$CC $A $F main.c -o $O/myfunkey.funkey -lSDL -lpthread -lm; $CC $A $F -DTEST main.c -o $O/tst.funkey -lSDL -lpthread -lm
D=$(mktemp -d); cp $O/myfunkey.funkey $D/myfunkey; cp opk/* $D/; rm -f $O/myfunkey.opk; (cd $D && mksquashfs * $O/myfunkey.opk -all-root -no-xattrs -noappend -no-exports >/dev/null); ls -l $O
