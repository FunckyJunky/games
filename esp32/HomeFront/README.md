# HOME FRONT firmware

One sketch for three boards (the build picks by chip, config.h):
- the ESP32-S3 board with the 1.47" 172x320 screen (Waveshare / diymore ESP32-S3-LCD-1.47 or 1.47B, the same board
  as pocket.DOS);
- the **Waveshare ESP32-C6-Touch-AMOLED-1.8** (368x448 AMOLED with touch, motion sensor, no PSRAM). See "C6 AMOLED" below;
- the **Waveshare ESP32-S3-RLCD-4.2** (4.2" reflective LCD, 400x300 black and white), built with `-DHF_RLCD=1`.
  See "RLCD" below.

The board shows one web app from error.blue; you control it from your phone at error.blue/thuisfront. More in the main
README ("Home Front").

## What it does

1. Starts with a short BIOS screen.
2. Joins the strongest saved WiFi (up to 8). Each one at full power, then at low power (8.5 dBm); it remembers
   which one worked.
3. No WiFi saved, or none found: it makes the open WiFi **HOMEFRONT-XXXX**. Join it with your phone; the setup page
   opens by itself (or go to http://192.168.4.1). Pick your WiFi, type the password, JOIN. It tries the saved
   ones again every minute.
4. Connected: **CONNECTED** for 3 seconds, then it loads its web app from error.blue/thuisfront/dev
   (WebSocket `wss://error.blue/thuisfront/dev/ws?id=HF-XXXXXX`).
5. It saves the web app's state and text picture to flash, so after a restart it shows them again straight away,
   also without WiFi (a red dot in the corner = not connected to error.blue).

The setup page also works on your home WiFi at the board's IP or http://homefront-xxxx.local/ (press the button to
see the IP): WiFi, saved networks, the screen's name, HOME CODE, turn the picture round, restart.

BOOT button: press = info (name, id, WiFi, IP, version), hold 3 s = open the setup WiFi.
ALARM (firmware 1.19, alarm.cpp): the clock's alarms from the phone ring over whatever is on the screen. While one rings:
BOOT = snooze, hold BOOT 1.5 s = stop (RLCD: KEY = stop; C6: tap = snooze, hold = stop). The RLCD board plays the sound
on its speaker (built-in sounds, or your own song sent from the phone as HFS1); the others flash.
MP3 (firmware 1.21, RLCD only, src/mp3/ + hfmp3.cpp): MP3.EXE's player and its five views (cassette, tape deck,
turntable, DOS, dot matrix) as a Home Front web app. The phone uploads songs into /MUSIC on the TF card ("HFM1" pieces,
answered with {t:"mp3up"}), lists, plays, seeks and deletes them ({t:"mp3"} -> {t:"mp3r"}), and sees what plays
({t:"mp3now"}). BOOT = play / pause, KEY = next song. It resumes the last song (paused) after a restart.
ALARM SONG (1.22, RLCD): an alarm with sound 10 plays clock.amp, a song on the SD card picked on the phone's CLOCK
page (from the MP3 list). alarm.cpp starts it through the MP3 player (repeat one, the volume rising over the fade-in),
and when it stops or snoozes puts back the song the player had, where it was, paused. Not on the card: BEEP.
1.23: the MP3 app's cassette shows the song's cover (src/mp3/art.cpp, as MP3.EXE 1.4) and its reels no longer freeze.
1.24: its reels turn the same and smoothly (MP3.EXE 1.6's views).
LED: blue breathing = setup WiFi is on, green blink = new text.

## Putting it on the board

- **Easiest:** Chrome or Edge on a computer, open **error.blue/thuisfront/flash**, press INSTALL, pick the port.
- **Arduino IDE:** esp32 by Espressif 3.x, library ArduinoJson 7. Tools: Board **ESP32S3 Dev Module**,
  USB CDC On Boot **Enabled**, Partition Scheme **Huge APP (3MB No OTA/1MB SPIFFS)**, PSRAM **OPI PSRAM**.
  Open HomeFront.ino, Upload.
- New build for the web flasher: compile with those settings, then copy `HomeFront.ino.bin` to
  public/thuisfront/flash/homefront.bin (and bootloader/partitions if they changed) and bump the version in
  manifest.json and config.h.

## C6 AMOLED (Waveshare ESP32-C6-Touch-AMOLED-1.8)

- **Putting it on:** Chrome or Edge on a computer, **error.blue/thuisfront/amoled/flash**: ALLOW USB once (USB JTAG/serial),
  FLASH. The firmware comes from error.blue. Step 4 there sends your WiFi over the cable (the board takes a line
  `WIFI name<TAB>password` on USB; `INFO` prints its state), SERIAL LOG shows what it prints. After that it updates itself
  over WiFi (it says `hw:"c6-amoled-1.8"`, so error.blue only offers it src/hf_firmware_c6.js).
- **Build:** `arduino-cli compile --fqbn espressif:esp32:esp32c6:CDCOnBoot=cdc,PartitionScheme=min_spiffs,FlashSize=16M
  --build-path /tmp/hfbuild-c6 .` then `tools/hf-c6-fwpub.sh` (copies the .bins to public/thuisfront/amoled/flash and writes
  src/hf_firmware_c6.js). Arduino IDE: ESP32C6 Dev Module, USB CDC On Boot Enabled, Flash Size **16MB**, Partition Scheme
  Minimal SPIFFS. FlashSize 16M matters: photos and texts live in the flash after the 4 MB the partitions use.
- **Screen:** its own picture size, from the panel's specs: **224x184** (LCD_W x LCD_H in lcd.h), shown at 2x sideways,
  so it fills the whole 448x368 panel; upright it is 368x302 (1.64x) with black above and below. Turned any of 4 ways
  (`turn` in Preferences; setup page PICTURE, or tap twice). The board says `w`/`h` in its hello, the server keeps it
  (devInfo w, h, panel; SPECS in src/homefront.js), and the phone makes the preview, text, photos and video that size.
  Every 3 minutes the picture moves a few pixels (AMOLED burn-in): into the free space, or, filling the panel, sliding
  inside it. CO5300 over QSPI, 40 MHz, columns start at 16; the first board version (SH8601 + FT3168 touch at 0x38) is
  found by its touch chip. Screen and touch reset through the TCA9554 IO expander (0x20, pins 4 and 5).
- **Touch:** tap = info box (in FOX: the fox goes to the spot, foxFloorAt), tap twice = turn a quarter, hold 3 s = setup
  WiFi. A touch wakes a sleeping CLOCK / COMM. The BOOT button (GPIO 9) does what it does on the S3.
- **Memory (no PSRAM, ~290 KB heap):** one 224x184 byte buffer `G.big` does what PSRAM does on the S3, one at a time:
  COMM's photo / GIF frame / colour video in 8-bit (a 6x7x6 colour cube with 4x4 ordered dithering, or the photo
  filter's 256 steps: `G.planePal`), a grey video frame, or the FOX's triangle lists. Photos, GIFs and text pictures go
  from the connection straight into flash regions (media.h: PHOTO0/1 1 MB, TEXTIN 1 MB, PX0/1 1.6 MB, from 4 MB on),
  mapped into memory; the screen side decodes the photo / the GIF's frame for now when it needs it. Colour video is
  decoded by the network task straight from the WebSocket (no copy), with `bigBusy` set so the screen waits; "got" goes
  right after. Text pictures up to 8 KB of pixels stay in memory, bigger ones are unpacked into PX0/PX1. They are there
  again after a restart (/photo.slot, /text.slot). No mDNS on this board (memory): use its IP.
- **Buttons** (1.16): left = COMM CHAT, right = back to the photo / text from before (`{t:"mode"}` to error.blue). BOOT
  is left when the picture is sideways with the buttons on top (turn 0 / 1), else right; the setup page can swap them.
  PWR is read through the AXP2101 (I2C 0x34, IRQ status 2 bit 3 = a short press); holding it 6 s still switches off.
  A message that comes while the chat isn't on the screen shows the envelope (scrChatIcon) until the chat opens.
- **CHAT** (COMM, 1.15): the board keeps the newest 14 messages (G.chat, from `{t:"chatlog"}` / `{t:"chat"}`) and draws
  them with scrChat. On the C6 a tap opens the keyboard (G.kb, scrKeys); SEND puts the text in G.chatOut and the network
  task sends `{t:"chat", text}`; it comes back from error.blue like any other message. Drag the chat to scroll back.
- Pings report `heap` / `minheap` (free / lowest free, bytes): see them in /api/hf/list.

## RLCD (Waveshare ESP32-S3-RLCD-4.2)

- **Putting it on:** Chrome or Edge on a computer, **error.blue/rlcd**, pick **HOMEFRONT.EXE**, FLASH. Fill in the WiFi in
  its box first and the page sends it over the cable right after (`WIFI name<TAB>password`, as on the C6). After that it
  updates itself over WiFi (hw `"s3-rlcd-4.2"`: error.blue offers it src/hf_firmware_rlcd.js).
- **Build:** `arduino-cli compile --fqbn "espressif:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=min_spiffs"
  --build-property "compiler.cpp.extra_flags=-DHF_RLCD=1" --build-property "compiler.c.extra_flags=-DHF_RLCD=1"
  --build-path /tmp/hfrlcd .` then `tools/rlcd-fwpub.sh esp32/HomeFront /tmp/hfrlcd esp32/HomeFront/rlcd-program.json`
  (copies the .bins to public/rlcd/programs/homefront, its entry in the RLCD flasher's programs.json, and writes
  src/hf_firmware_rlcd.js). Arduino IDE: set `HF_RLCD` to 1 in config.h; ESP32S3 Dev Module, USB CDC On Boot Enabled,
  Flash Size 16MB, PSRAM OPI, Partition Scheme Minimal SPIFFS.
- **Screen:** 400x300 (LCD_W x LCD_H), the whole panel. Home Front draws in colour as everywhere; `lcd_rlcd.cpp` sends it
  black and white with an 8x8 ordered dither (`rlcd_mono.h`, the same in `monoOut` in render.js, so the phone's preview
  looks like the board: devInfo says `mono`). The DOS ramps (up to about 180) are solid white from 130, black under 20;
  photos and video use the whole range. No backlight: SCREEN OFF = black. No scanlines. ST7305 over SPI at 20 MHz.
- **Buttons:** KEY (GPIO 18) = COMM CHAT, and from the chat back to the photo or text. BOOT = what it does on the S3
  (info; hold 3 s = setup WiFi). No RGB LED, no motion sensor.
- **Memory:** the picture (FB, 120 KB) and the TLS buffers are in PSRAM (1.20, 1.21): with the speaker (I2S + codec),
  the SD card and the MP3 tasks in internal memory there was too little left for the TLS connection and the screen
  stayed OFFLINE. The serial log says `MEM: internal free ..., biggest ...` at start and the same on a TLS failure.
- **TF card:** SDMMC 1-bit (CLK 38, CMD 21, D0 39), FAT32; songs in any folder, uploads go to /MUSIC.

## Files

```
HomeFront.ino   start-up, which screen to show, button, LED, backlight
config.h        pins, version, error.blue address
lcd.*           ST7789 over SPI with DMA (esp_lcd), sideways 320x172; finds the backlight pin (46 on the 1.47B, 48 on the 1.47)
lcd_amoled.cpp  C6: the AMOLED (CO5300 / SH8601 over QSPI), scaling, turning, burn-in nudge
lcd_rlcd.cpp    RLCD: the 4.2" reflective LCD (ST7305 over SPI); rlcd_mono.h turns the colour picture into black and white
rlcd-program.json, rlcd-shot.gif   HOMEFRONT.EXE's entry and picture in the RLCD flasher (error.blue/rlcd)
touch.*         C6: CST820 / FT3168 touch
media.h, media_c6.cpp  C6: the flash regions for photos / texts, and text pictures with their pixels in the flash
mem.h           hfMalloc: PSRAM on the S3, internal memory on the C6
screen.*        all drawing: the same as public/thuisfront/dev/render.js (keep them in step)
network.cpp     saved WiFi, setup WiFi + page + captive DNS, the network task (core 0)
link.cpp        the WebSocket to error.blue, state, text pictures, video frames, saving to flash
hf.h            what the network task and the screen share
certs.h         root certificates for error.blue (Let's Encrypt, Google Trust Services)
font8x8.h       8x8 font (public domain)
alarm.*         the alarms: when they ring, snooze / stop, built-in sounds and your own (fed to the player's speaker)
src/mp3/        RLCD: MP3.EXE's player, views and drawing (copies from esp32/RlcdMp3, guarded by HF_RLCD); hfmp3.* joins them in
src/ExternLib/  RLCD: Waveshare's codec_board / esp_codec_dev for the ES8311 speaker
```
