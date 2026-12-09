# EINK-CLOCK (CLOCK.EXE)

A clock with 22 faces for the **Elecrow CrowPanel ESP32 2.13" E-Paper HMI** (DIE01021S: ESP32-S3, 8 MB flash, 250 x 122
black-and-white e-paper, a dial, MENU and EXIT buttons, USB-C through a CH340K).

**Putting it on:** Chrome or Edge on a computer, **error.blue/eink**: BACK UP THE BOARD once (Elecrow's demo, 8 MB),
then FLASH CLOCK.EXE. The page sets the time from the computer right after, and can give the clock your WiFi.

## The faces

01 BIG · 02 ERROR-DOS · 03 CLASSIC · 04 ANALOG · 05 BAUHAUS · 06 FLIP · 07 SEGMENT · 08 DOT MATRIX · 09 NIXIE ·
10 WORDS · 11 LETTER GRID · 12 BINARY · 13 ROMAN · 14 SERIF · 15 POSTER · 16 CALENDAR · 17 PROGRESS · 18 RINGS ·
19 24 HOUR (sunrise/sunset, moon) · 20 WORLD (four cities) · 21 GEEK · 22 DOTS

Day and month names, WORDS and LETTER GRID come in English, Nederlands and Deutsch. 12/24 hour, paper (black on white) or
ink (white on black), upside down. AUTO CHANGE goes to the next face every 1/5/15/60 minutes or every day.

## On the board

| | in the clock | in the menu |
|---|---|---|
| dial up / down | previous / next face (its name shows at the bottom until the next minute) | move; while changing: the value |
| press the dial, MENU | the menu | change (press again = done; SET TIME: hours, then minutes) |
| EXIT | a clean refresh | back / close |
| hold EXIT | paper / ink | |
| hold BOOT | fetch the time now (WiFi) | |

Menu: FACE, AUTO CHANGE, HOURS, COLOURS, LANGUAGE, SCREEN (upside down), CLEAN EVERY, SET TIME, SET DATE, WIFI TIME,
SCREEN CHIP, INFO, EXIT. It closes by itself after 90 seconds.

## Time

The ESP32 keeps the time while it has power; there is no clock chip on this board. Three ways to set it:
SET TIME on error.blue/eink (over the cable), WiFi (it fetches the time from pool.ntp.org at start-up and every 6 hours,
WiFi off in between), or SET TIME / SET DATE in the menu. Opening the USB port can restart the board (the CH340's DTR/RTS
lines drive RESET and BOOT): the page then sees `valid=0` in HELLO's answer and sends the time again by itself.

## The screen: two chips

CrowPanels are made with either an **SSD1680** or a **JD79661** screen chip (Elecrow lists both). epd.cpp does both:
after a reset an idle SSD1680 holds BUSY low and an idle JD79661 holds it high, so begin() tells them apart; if an update
times out it switches to the other one. SCREEN CHIP in the menu (or `CHIP` over USB) fixes it by hand.

- SSD1680: Elecrow's init (their demo, factory_soucecode/2.1.3_tow), quick partial updates (0x22 0xFC, the old picture in
  RAM 0x26, the new one in 0x24) every minute, a full refresh (0x22 0xF7) every CLEAN EVERY minutes, deep sleep between.
- JD79661: the sequence and waveform tables of the House Cat firmware for this board (MIT), which come from Elecrow's
  JD79661 code: a quick full refresh (about 0.7 s) every time, deep sleep between.

Orientation: drawing x/y map onto the panel's 122 x 250 memory as panel x = y, panel row = 249 - x (Elecrow's
USE_HORIZONTIAL 2); the JD79661 gets the rows the other way round. Pins: power 7, BUSY 9, RST 10, MOSI 11, SCK 12, DC 13,
CS 14; MENU 2, EXIT 1, dial up 6, down 4, press 5, BOOT 0.

## USB commands

115200 baud, one per line: `HELLO` (→ `EINK-CLOCK 1.0 chip=SSD1680 valid=1`), `TIME <unix>`, `TZ <POSIX rule>`,
`WIFI <name><TAB><password>` / `WIFI OFF`, `SYNC`, `SCAN` (`NET rssi|channel|open|name` ... `END SCAN`), `STYLE 1-22`,
`STYLES`, `NEXT`, `PREV`, `AUTO 0|1|5|15|60|1440`, `MODE 12|24`, `DARK 0|1`, `LANG EN|NL|DE`, `FLIP 0|1`,
`CLEAN 10|30|60`, `CHIP AUTO|SSD1680|JD79661`, `LOC <lat> <lon>`, `CITY <1-4> <NAME>|<POSIX rule>` (or `-`),
`REFRESH`, `SHOT` (the last drawing as hex, 32 bytes x 122 rows, bit 1 = black), `INFO`.

## Files

```
EinkClock.ino   buttons, menu, WiFi time, USB commands, when to refresh
epd.cpp/.h      the screen (both chips)
gfx.cpp/.h      the 250x122 drawing surface: shapes, patterns ("grey"), GFX fonts with UTF-8, the 8x8 PC font
faces.cpp/.h    the 22 faces, the menu, boot and info screens (no Arduino: sim/ builds them on a PC)
fonts.h         made by tools/mkfonts.py from Anton, Archivo Black, Inter, Lora (OFL) and DejaVu Sans Mono
sim/            sim/build.sh [hour min lang h12] draws every screen into sim/out/*.png and sheet.png
```

## Build and publish

Arduino IDE: ESP32S3 Dev Module, USB CDC On Boot **Disabled**, Flash Size 8MB, Partition Scheme
"8M with spiffs (3MB APP/1.5MB SPIFFS)", PSRAM disabled. No libraries needed. arduino-cli:

```
esp32/EinkClock/sim/build.sh
arduino-cli compile --fqbn "espressif:esp32:esp32s3:CDCOnBoot=default,FlashSize=8M,PartitionScheme=default_8MB" \
  --build-path /tmp/eink-build esp32/EinkClock
tools/eink-fwpub.sh esp32/EinkClock /tmp/eink-build
```

eink-fwpub.sh copies the .bins, the face pictures (programs/clock/faces/NN.png) and an animated screen.gif to
public/eink/programs/clock/ and writes public/eink/programs.json.
