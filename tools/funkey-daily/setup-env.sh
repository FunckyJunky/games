#!/bin/bash
# FunKey S build environment on a fresh Linux machine (root). About 1-5 minutes. Ends with ALLDONE.
mkdir -p /opt/dl
cd /opt/dl
(curl -fsSL --retry 3 -o sdk.tgz https://github.com/FunKey-Project/FunKey-OS/releases/download/FunKey-OS-2.3.0/FunKey-sdk-2.3.0.tar.gz && tar xzf sdk.tgz -C /opt && /opt/FunKey-sdk-2.3.0/relocate-sdk.sh >/dev/null; echo sdk $?) &
(curl -fsSL --retry 3 -o /usr/local/bin/qemu-arm-static https://github.com/multiarch/qemu-user-static/releases/download/v7.2.0-1/qemu-arm-static && chmod +x /usr/local/bin/qemu-arm-static; echo qemu $?) &
wait
git clone -q https://github.com/libsdl-org/SDL-1.2.git sdl12 && cd sdl12 && git checkout -q 81490298a02fe6806c05ac7b5afde7d88fcc7bf9
./configure -q --prefix=/opt/sdl12 --disable-video-x11 --disable-video-fbcon --disable-video-directfb --disable-pulseaudio --disable-alsa --disable-esd --disable-arts --disable-nas --disable-oss --disable-video-opengl --disable-joystick --disable-cdrom >/dev/null
make -s -j2 >/dev/null 2>&1; make -s install >/dev/null 2>&1; echo sdl $?
cd /opt/dl; git clone -q https://github.com/plougher/squashfs-tools.git sq && cd sq && git checkout -q db038ef265ed00bb17aaf695a72f9b0c3489eb20; cd squashfs-tools
sed -i 's/COMPRESSOR_DEF(XZ_COMPRESSION, xz)/COMPRESSOR_DEF(xz, XZ_COMPRESSION)/' compressor.c
F="XZ_SUPPORT= LZO_SUPPORT= LZ4_SUPPORT= ZSTD_SUPPORT="
make -s -j2 $F >/dev/null 2>&1; make -s install INSTALL_DIR=/usr/local/bin $F >/dev/null 2>&1; echo sq $?
S=/opt/FunKey-sdk-2.3.0/arm-funkey-linux-musleabihf/sysroot
mkdir -p /opt/armroot/lib /opt/armroot/usr; cp $S/lib/libc.so /opt/armroot/lib/ 2>/dev/null || cp $S/usr/lib/libc.so /opt/armroot/lib/
ln -sf libc.so /opt/armroot/lib/ld-musl-armhf.so.1; ln -sfn $S/usr/lib /opt/armroot/usr/lib
ls -la /opt/sdl12/bin/sdl-config /usr/local/bin/mksquashfs /usr/local/bin/qemu-arm-static /opt/armroot/lib /opt/FunKey-sdk-2.3.0/bin/*gcc
echo ALLDONE
