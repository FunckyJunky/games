# EARTH.EXE

The first program for the ELECROW CrowPanel 2.1" rotary display (ESP32-S3R8, 16 MB flash, 480 x 480 round touch screen,
rotary knob with push). Flash it from Chrome at **error.blue/knob**.

- **Drag** spins the globe. Flick it and it keeps turning; left alone for 6 s it turns slowly by itself.
- **Turn the knob**: the sun goes round the globe. Day, a warm terminator, night with city lights, and a sunrise flare
  when the sun is just behind the edge. The atmosphere glows when the sun is behind.
- **Press the knob** (or double-tap the screen): Earth ⇄ Moon, with a ring sweeping across. The Moon has its real crater
  relief (NASA LOLA heights), so a low sun throws shadows.
- **Hold the knob and turn**: brightness (remembered).
- Serial, 115200: `INFO`, `EARTH`, `MOON`, `SUN <deg>`, `LIGHT <0-100>`, `SPIN ON|OFF`, `FPS ON|OFF`, `TEST` (colour
  bars). It prints its frame rate every 2 s; INFO also says whether the panel, expander and touch answered.

```
KnobEarth.ino   input, motion, the frame loop (both cores draw into a back buffer, then it's copied to the screen)
../libraries/KnobGlobe   shared with DOOMSDAY.EXE:
  board.*       the board, started like ELECROW's factory firmware: GFX library ST7701 + RGB panel, PCF8574, touch, knob
  globe.*       the renderer: plain C++, no board code (the simulator uses the same file)
  tex.h         layout of tex.bin, the map data in its own partition
partitions.csv  app 3 MB at 0x10000, tex 9 MB at 0x310000
tools/make_tex.py   builds tex.bin from the NASA pictures
sim/            PC simulator (sim.cpp) and the flasher page's picture (preview.py)
```

## Pictures (tex.bin, 8 MB)

Earth: Blue Marble colour 2048 x 1024 (565), and at 1024 x 512 clouds, city lights (Black Marble), and the relief's slopes
(topology). Moon: LRO colour and LOLA heights 1024 x 512 (NASA SVS CGI Moon Kit). All NASA, public domain.
The Earth files come from the npm package three-globe (`example/img`, `example/clouds`).

```
python3 -I tools/make_tex.py <folder with the 7 pictures> /tmp/tex.bin [preview folder]
```

## Build and publish

```
arduino-cli compile --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" \
  --library esp32/libraries/KnobGlobe --build-path /tmp/kebuild esp32/KnobEarth   # the sketch's partitions.csv is used
g++ -O2 -std=c++17 -I esp32/libraries/KnobGlobe/src -o /tmp/earthsim esp32/KnobEarth/sim/sim.cpp esp32/libraries/KnobGlobe/src/globe.cpp
python3 -I esp32/KnobEarth/sim/preview.py /tmp/earthsim /tmp/tex.bin esp32/KnobEarth/sim/out
tools/knob-fwpub.sh esp32/KnobEarth /tmp/kebuild /tmp/tex.bin    # tex.bin only when it changed
```

Core: esp32 3.3.13 (ESP-IDF 5.5). Libraries, the same versions ELECROW's factory firmware uses (their repo,
`example/Arduino/libraries`): **GFX Library for Arduino** 1.6.7 and **PCF8574 library** 2.3.7 (Renzo Mischianti).
With arduino-cli: `--library <path>/GFX_Library_for_Arduino --library <path>/PCF8574_library-master`.

The screen is started exactly like the factory firmware does it (board.cpp, same calls, same order): a home-made
version of the same sequence (own 9-bit SPI and three esp_lcd frame buffers, EARTH.EXE 1.0) left the screen black.

## The board

| what | where |
|---|---|
| ST7701 set-up SPI (9-bit) | CS 16, SCK 2, SDA 1 |
| RGB panel | DE 40, VSYNC 7, HSYNC 15, PCLK 41 (12 MHz); B 5 45 48 47 21, G 14 13 12 11 10 9, R 46 3 8 18 17 |
| I2C | SDA 38, SCL 39, 100 kHz: touch CST8xx 0x15, PCF8574 0x21 |
| PCF8574 | P0 touch reset, P2 touch INT, P3 backlight power (low = on), P4 LCD reset, P5 knob push (low = pressed) |
| knob | A 42, B 4 (A rising with B high = clockwise) |
| backlight | GPIO 6, PWM 5 kHz |

Pixels are 565 with blue in the top bits (the panel's wiring, as in ELECROW's code).

## Speed

The ESP32-S3 has no hardware divide or square root, so the renderer uses multiply-only estimates, works out the sphere
exactly only every 4th pixel where the globe is smooth (linear in between), and shades in integers with tables. While
the globe moves fast (and full quality takes more than 34 ms a frame), it shades every other pixel and blends the rest.
