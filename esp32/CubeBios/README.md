# ERROR-BIOS

The cube's base system (Waveshare ESP32-S3-Touch-AMOLED-2.16). It stays on the cube and does only this: WiFi, the
list of firmwares on error.blue, downloading them onto the SD card and loading one. The cube then starts straight
in that firmware, which has the whole cube to itself. ERROR-DOS look (VT323, green on black).

- **Install once:** error.blue/cube/bios/ERROR-BIOS-flash.zip: unzip, plug the cube in, double-click `flash.bat`.
  It writes ERROR-BIOS and NEWS-CUBE; the cube's WiFi, settings and drive C: stay (same places in the flash).
- **The menu:** hold **+** while switching the cube on. (Not -: GPIO0 is the chip's BOOT pin; held at switch-on
  it starts the USB flasher.) A firmware that crashes before it's 30 s old comes back here by itself (rollback).
  Left alone for 3 minutes, the menu starts the loaded firmware again (so NEWS-CUBE still gets the morning paper).
- **The list:** `public/cube/bios/catalog.json` (id, name, about, info); each `info` is that firmware's own
  firmware.json (ver, path, size, md5, notes), the same file its own update check reads. Kept on the SD card
  (A:\FIRMWARE\catalog.json, <id>.json), with the downloads: A:\FIRMWARE\<id>.bin + <id>.sd ("ver md5").
- **LOAD+START:** onto the SD card (when there is one, checked with md5), then into the slot (Update, md5 again),
  then it starts. Without an SD card: straight from error.blue into the slot. Offline: from the SD card.
- **ALL TO SD (1.1):** the button at the bottom right (when there's WiFi and a card; otherwise WIFI). Every
  firmware on error.blue onto the SD card, the ones it doesn't have or has older; none is loaded. The WiFi page:
  tap the WIFI line at the top.
- **ERROR-BIOS's own update:** it can't write the factory part it runs from, so ERROR-CUBE 1.5.7+ and NEWS-CUBE
  1.3.4+ do (net/cloud.cpp `doBios()`): screen off, /cube/bios/firmware.json newer than NVS `bios`/`bver` (1.1+
  writes it at its start; none = 1.0) -> straight into the factory part, md5 checked twice. No USB needed.
- **Updates of a firmware:** it can't write itself (there's one slot), so it sets NVS `bios`/`do` = `update` and
  restarts into ERROR-BIOS, which loads the newer version (screen dim) and starts it again. A firmware tells
  ERROR-BIOS who it is at every start: NVS `bios`/`cur` (id), `ver`.
- **SD card:** FAT32 only (Arduino-ESP32's FatFs is built without exFAT, `FF_FS_EXFAT 0`); any size.
- **WiFi:** the same saved networks as ERROR-CUBE and its firmwares (NVS `wifi`: s0..s5 / p0..p5).

## Flash (partitions.csv)

| part | offset | size | |
|---|---|---|---|
| nvs | 0x9000 | 20 KB | WiFi, settings (as before) |
| otadata | 0xe000 | 8 KB | which one starts |
| factory | 0x10000 | 2 MB | ERROR-BIOS (1.6 MB) |
| app0 | 0x210000 | 4 MB | the loaded firmware |
| ffat | 0x610000 | 9.9 MB | drive C: (as before) |
| coredump | 0xFF0000 | 64 KB | |

## A firmware for ERROR-BIOS

Any firmware for the cube runs in the slot. To work well with ERROR-BIOS it needs (see esp32/NewsCube/NewsCube.ino
`biosStart()` and ErrorCube/src/net/cloud.cpp `biosUpdate()`):
1. at the start: + held -> `esp_ota_set_boot_partition(factory)` + restart; write NVS `bios`: `cur`, `ver`;
2. its update: NVS `bios`/`do` = `update`, then start factory (instead of writing itself);
3. mark itself valid only once it really runs (Arduino: `verifyRollbackLater()` -> true, then
   `esp_ota_mark_app_valid_cancel_rollback()`), so a broken one goes back to ERROR-BIOS;
4. fit in 4 MB, and be in catalog.json with its firmware.json (id = its FW_ID).
All cube firmwares do 1-3 in ErrorCube/src/board/bios_link.cpp (`biosStart()`, `biosUpdate()`, `biosMenu()`):
NEWS-CUBE 1.3.3, ERROR-CUBE 1.5.6, PICO-CUBE 1.1, EAR-CUBE 1.3, DREAM-CUBE 1.5. Installing another firmware from
inside one (ERROR-CUBE's FW Other, PICO-CUBE's back to ERROR-CUBE...) restarts into the ERROR-BIOS menu instead.
Each keeps its own settings (NVS "cube"/"cfg_<id>" + A:\ERRORCUBE\<id>.cfg; ERROR-CUBE: "cfg" + cube.cfg); the first
time it starts from ERROR-CUBE's. BEAT-CUBE is a web page (error.blue/beat), not a firmware.

## Files

```
CubeBios.ino      (empty: setup/loop are in bios_hw.cpp)
bios.h            what the screens and the hardware share
bios_ui.cpp       the screens: start, list, one firmware, WiFi, keyboard
bios_hw.cpp       screen, touch, buttons, power chip, SD card, WiFi, HTTPS, flash (as ErrorCube's board.cpp)
bios_font.h       VT323 (SIL OFL), from ErrorCube's fonts.h
certs.h           error.blue's root certificates (ErrorCube/src/net/certs.h)
partitions.csv    the flash layout above
flash/            flash.bat + README.txt (go into the zip)
sim/bios_sim.cpp  the screens on a PC: g++ -O2 -std=c++17 -I.. -o biossim bios_sim.cpp ../bios_ui.cpp
```
Build + publish: `tools/bios-pub.sh "notes"` (Arduino-ESP32 3.3.x, GFX Library for Arduino 1.6.5, XPowersLib, SensorLib).
