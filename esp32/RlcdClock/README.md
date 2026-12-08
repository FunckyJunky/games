# RLCD-CLOCK (CLOCK.EXE)

An ERROR-DOS clock for the **Waveshare ESP32-S3-RLCD-4.2** (4.2" reflective LCD, 400x300, no backlight).
Flash it with Chrome at **error.blue/rlcd**; that page also sets the time over the cable.

- Big block digits with a DOS shadow, a seconds bar, the date, ISO week, time zone name (CET/CEST),
  room temperature and humidity (SHTC3) and the battery.
- Time is kept by the board's PCF85063A (in UTC); the zone is a POSIX rule kept in NVS (default Central Europe).
- Optional WiFi: fetches the time over NTP at start and every 6 hours, WiFi off in between.
- **KEY** click = 12/24 hour · **KEY** hold = PAPER (dark on light) / DOS (light on dark) · **BOOT** click = SYSTEM INFO ·
  **BOOT** hold = fetch the time now.

USB commands (115200, one per line): `HELLO`, `TIME <unix seconds>`, `TZ <posix rule>`, `WIFI <name><TAB><password>`,
`WIFI OFF`, `SYNC`, `MODE 12|24`, `PAPER 0|1`, `INFO`. Replies start with `OK` / `ERR` / `INFO` / `RLCD-CLOCK`.

```
RlcdClock.ino   setup/loop: clock chip, sensor, battery, buttons, USB commands, WiFi time
rlcd.cpp/.h     ST7305 screen (Waveshare's start-up sequence and landscape byte layout)
gfx.cpp/.h      1-bit framebuffer, 50x18 text grid of 8x16 cells, code page 437 boxes/blocks/shades, big digits
screen.cpp/.h   the screens (no Arduino code)
font8x8.h       public-domain 8x8 font, drawn double height
sim/            the same screens on a PC: ./build.sh -> sim/out/*.png
```

Arduino IDE: board **ESP32S3 Dev Module**, USB CDC On Boot **Enabled**, Flash Size **16MB**, PSRAM **OPI PSRAM**,
Partition Scheme **16M Flash (3MB APP/9.9MB FATFS)**. To publish a new build for the flasher: `tools/rlcd-fwpub.sh`.
