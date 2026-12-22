# BRICKS for the FunKey S
#   make          PC build (export PATH=/opt/sdl12/bin:$PATH)
#   make test     headless PC run with the autopilot
#   make funkey   FunKey build + bricks.opk (source /opt/FunKey-sdk-2.3.0/environment-setup first)
#   make armtest  the FunKey binary under qemu, headless
TARGET = bricks
SRC = main.c
HOST_CC ?= gcc
FK_CC ?= arm-funkey-linux-musleabihf-gcc
FK_SYSROOT := $(shell $(FK_CC) -print-sysroot 2>/dev/null)
FK_CFLAGS = -O2 -std=gnu99 -Wall -march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -s -fno-math-errno -ffp-contract=off -DFUNKEY

all: $(TARGET)
$(TARGET): $(SRC) fkmath.h
	$(HOST_CC) -O2 -Wall -std=gnu99 -I$(shell sdl-config --prefix)/include $(SRC) -o $@ $(shell sdl-config --cflags --libs) -lm
funkey: $(TARGET).opk
$(TARGET).funkey: $(SRC) fkmath.h
	$(FK_CC) $(FK_CFLAGS) -I$(FK_SYSROOT)/usr/include $(SRC) -o $@ -lSDL -lpthread -lm
$(TARGET).opk: $(TARGET).funkey opk/$(TARGET).funkey-s.desktop opk/$(TARGET).png
	rm -rf opkdata && mkdir -p opkdata
	cp $(TARGET).funkey opkdata/$(TARGET)
	cp opk/$(TARGET).funkey-s.desktop opk/$(TARGET).png opkdata/
	cd opkdata && mksquashfs * ../$(TARGET).opk -all-root -no-xattrs -noappend -no-exports
	rm -rf opkdata
test: $(TARGET)
	HOME=/tmp SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy GAME_FRAMES=900 BRICKS_AUTO=1 BRICKS_SHOT=/tmp/bricks_pc.ppm ./$(TARGET)
armtest: $(TARGET).funkey
	HOME=/tmp SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy GAME_FRAMES=900 BRICKS_AUTO=1 BRICKS_SHOT=/tmp/bricks_arm.ppm qemu-arm-static -L /opt/armroot ./$(TARGET).funkey
clean:
	rm -rf $(TARGET) $(TARGET).funkey $(TARGET).opk opkdata
.PHONY: all funkey test armtest clean
