# VOYAGE.EXE (RLCD)

A screen at home for **Leviathan Voyage's Real World** (error.blue/voyage/realworld), on the **Waveshare ESP32-S3-RLCD-4.2**
(4.2" reflective LCD, 400x300, black and white). While you play, the game page streams the ship to it over error.blue:

- **the map round her**: the game's satellite photos, grey, stretched and dithered to black and white (Atkinson), north up,
  264x300 pixels, sent again when she has flown a quarter of it, when the zoom changes, and every 45 s;
- **where she is**, once a second: a dart pointing where she heads, her trail (the last 240 positions), the course as a
  dashed line to a ring at its end, the bases (squares; the one she is at filled; the harbor with an H), the anomalies
  (diamonds: found full, catalogued hollow with a tick, half-done half), GLOVIA's expedition (a dashed double ring), their
  names where there is room, N, a scale bar, the zoom;
- **her state** on the right: heading and speed, height over the ground (or LANDED / AT the base), cells, gas and hull as
  bars (+ = charging, HUL! = a leak), wind, weather, autopilot, the course and its ETA, the run and what it is at, GLOVIA (ON /
  OFF / HOLD) and what she is doing, and at the bottom what is yours to do (blinking), else what is under way with a bar
  (loading 2 of 3...), else the game's day and time and LIVE.

The game paused or closed: the last picture stays, with GAME OFF: LAST SEEN. No state yet: the link screen with the code.

## Linking

1. Flash it at **error.blue/rlcd** (Chrome or Edge on a computer): pick VOYAGE.EXE, fill in your WiFi (2.4 GHz) in its box,
   FLASH. The page sends the WiFi right after and shows the board's link code.
2. The board shows **SCREEN LINK CODE: K7Q4XM** (6 of `ABCDEFGHJKLMNPQRSTUVWXYZ23456789`, made at the first start, kept).
3. In the game: **SCREEN** at the top of the page, type the code, **LINK**. The page keeps it (localStorage) and links again by
   itself next time. It streams only while a screen listens; the button says Linked / Live.

## Buttons

- **KEY** click: zoom, 4 steps (4, 10, 25, 60 m a pixel: 1.1, 2.6, 6.6, 16 km across). The game sends the new map at once.
- **KEY** hold: dark (light on dark) or light (dark on light, the default).
- **BOOT** click: SYSTEM INFO (version, code, WiFi, IP, signal, error.blue, the game, the map, memory); closes by itself.
- **BOOT** hold 3 s: a new link code (the old one stops working; the game needs the new one).

## USB (115200 baud, one command a line)

`HELLO` · `WIFI <name><TAB><password>` (answers `WIFI: saved <name>`) · `WIFI OFF` · `CODE` (`CODE: K7Q4XM`) · `NEWCODE` ·
`ZOOM <0-3>` · `DARK <0|1>` · `INFO` (`INFO: ...`: link state, game, states and maps received, heap).

## How it talks

WebSocket `wss://error.blue/api/voyage/link/ws?role=dev&code=XXXXXX` (src/voyage_link.js: one Durable Object per code). It says
`{t:"hi", hw:"s3-rlcd-4.2", ver, w:264, h:300, zoom}`, `{t:"zoom", z}` on KEY, `ping` every 30 s (the object answers `pong`
without waking). It gets `{t:"game", on}`, the state `{t:"s", ...}` (JSON, about 0.5 KB) and the map (binary `LVM1`: 32 bytes
of head (size, seq, zoom, middle in the game's world metres, metres a pixel), then the rows, 1 = dark). The format is at the
top of src/voyage_link.js. The network runs on its own task (core 0); the screen never waits for it.

## Files

```
RlcdVoyage.ino  setup() / loop() -> app.cpp (no functions of its own: no Arduino prototype guessing)
app.cpp/.h      buttons, USB commands, the link code, drawing; the version (VOYAGE_VERSION in app.h)
link.cpp/.h     WiFi, the TLS WebSocket to error.blue, what the screen side and the network share (LinkShared L)
parse.cpp/.h    the game's messages into Ship / MapFrame (ArduinoJson 7; no Arduino code)
ship.h          Ship, MapFrame, Trail, View: what is drawn
screen.cpp      the screens (no Arduino code): map, panel, link screen, info box
gfx.cpp/.h      1-bit framebuffer + ERROR-DOS text grid, rlcd.cpp/.h the ST7305 (both from RlcdClock), font8x8.h
certs.h         root certificates for error.blue (from HomeFront)
sim/            the screens on a PC from a recorded stream (sim/data: one from the game): ./build.sh data -> sim/out/*.png
voyage-shot.png its picture on error.blue/rlcd
```

## Building

Arduino IDE: board **ESP32S3 Dev Module**, USB CDC On Boot **Enabled**, Flash Size **16MB**, PSRAM **OPI PSRAM**, Partition
Scheme **16M Flash (3MB APP/9.9MB FATFS)**, library **ArduinoJson 7**. arduino-cli:

```
arduino-cli compile --fqbn "espressif:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" \
  --build-path /tmp/voyagebuild esp32/RlcdVoyage
tools/rlcd-fwpub.sh esp32/RlcdVoyage /tmp/voyagebuild
```

The picture on error.blue/rlcd is voyage-shot.png (program.json `shot`): sim/build.sh draws sim/out/live.png, copy it there.
