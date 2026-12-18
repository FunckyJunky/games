# fkp8 - PICO-8 carts as FunKey S OPKs, played by fake-08 (MIT) with a FunKey host.
#   make            PC build (SDL 1.2: export PATH=/opt/sdl12/bin:$PATH) -> fkp8
#   make funkey     FunKey build (source /opt/FunKey-sdk-2.3.0/environment-setup) -> fkp8.funkey
#   make opks       every game in games.txt -> opk/<id>.opk
#   make clean
F8      = fake08
LIBSRC  = $(wildcard $(F8)/libs/z8lua/*.c) $(F8)/libs/lodepng/lodepng.cpp $(F8)/libs/simpleini/ConvertUTF.c
APPSRC  = $(filter-out $(F8)/source/main.cpp,$(wildcard $(F8)/source/*.cpp)) host/fk_host.cpp host/fk_main.cpp
INC     = -I$(F8)/source -I$(F8)/libs/z8lua -I$(F8)/libs/lodepng -I$(F8)/libs/simpleini -I$(F8)/libs/miniz -Ihost
DEFS    = -DVER_STR=\"fkp8\" -D_DESKTOP=1
WARN    = -Wno-unused-variable -Wno-unused-but-set-variable -Wno-sign-compare -Wno-unused-result

# --- PC --------------------------------------------------------------------------------------
PCXX    ?= g++
PCFLAGS = -O2 -g -std=gnu++17 -fno-rtti $(DEFS) $(INC) $(WARN) $(shell sdl-config --cflags) -I$(shell sdl-config --prefix)/include
PCOBJ   = $(patsubst %,build/pc/%.o,$(APPSRC) $(LIBSRC)) build/pc/miniz.o

fkp8: $(PCOBJ)
	$(PCXX) -o $@ $^ $(shell sdl-config --libs) -lm -lpthread

build/pc/%.o: %
	@mkdir -p $(dir $@)
	$(PCXX) $(PCFLAGS) -x c++ -c $< -o $@

build/pc/miniz.o: $(F8)/libs/miniz/miniz.c
	@mkdir -p $(dir $@)
	gcc -O2 -c $< -o $@

# --- FunKey ----------------------------------------------------------------------------------
FKXX    ?= arm-funkey-linux-musleabihf-g++
FKCC    ?= arm-funkey-linux-musleabihf-gcc
FKSYS   := $(shell $(FKXX) -print-sysroot 2>/dev/null)
FKARCH  = -march=armv7-a -mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard
FKFLAGS = -O2 -std=gnu++17 -fno-rtti -fno-math-errno -ffp-contract=off $(FKARCH) -DFUNKEY $(DEFS) $(INC) \
          -I$(FKSYS)/usr/include -I$(FKSYS)/usr/include/SDL $(WARN)
# the FunKey's libm gets floor/ceil/sin/cos/exp2/pow wrong: send those calls to host/fkmathwrap.c
WRAP    = floor ceil sin cos tan sinf cosf tanf sincosf exp exp2 expf exp2f pow powf log logf log2 log2f
FKLD    = $(foreach f,$(WRAP),-Wl,--wrap=$(f))
FKOBJ   = $(patsubst %,build/fk/%.o,$(APPSRC) $(LIBSRC)) build/fk/miniz.o build/fk/fkmathwrap.o

fkp8.funkey: $(FKOBJ)
	$(FKXX) -o $@ $^ $(FKLD) -static-libstdc++ -static-libgcc -lSDL -lm -lpthread -s

build/fk/%.o: %
	@mkdir -p $(dir $@)
	$(FKXX) $(FKFLAGS) -x c++ -c $< -o $@

build/fk/miniz.o: $(F8)/libs/miniz/miniz.c
	@mkdir -p $(dir $@)
	$(FKCC) -O2 $(FKARCH) -c $< -o $@

build/fk/fkmathwrap.o: host/fkmathwrap.c
	@mkdir -p $(dir $@)
	$(FKCC) -O2 -std=gnu99 -fno-math-errno -ffp-contract=off $(FKARCH) -c $< -o $@

funkey: fkp8.funkey

# --- OPKs ------------------------------------------------------------------------------------
opks: fkp8.funkey
	tools/mkopk.sh

clean:
	rm -rf build fkp8 fkp8.funkey opk/*.opk

.PHONY: funkey opks clean
