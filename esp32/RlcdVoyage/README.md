# VOYAGE.EXE (RLCD)

A screen at home for **Leviathan Voyage's Real World** (error.blue/voyage/realworld), on the **Waveshare ESP32-S3-RLCD-4.2**
(4.2" reflective LCD, 400x300, black and white). While you play, the game page streams the ship to it over error.blue:

- **the map round her**: the game's satellite photos, grey, stretched and dithered to black and white (Atkinson), north up,
  264x300 pixels, sent again when she has flown a quarter of it, when the zoom changes, and every 45 s. **AUTO zoom** (the
  default, since 1.5) goes by her height over the ground: on the ground 1 m a pixel (264 m across: her pad, her base), each
  14 m higher about one more metre a pixel, up to 60 (16 km across); the map changes in steps of √2, with a little slack so it
  does not flicker at a step;
- **her yard** when the map is close (8 m a pixel or less) and she is at or near her base: the pad (a square with a big H),
  the hangars, the stores and the main building (hatched roofs), the radio mast (a cross), the **gas tower** (G in a ring,
  filled while it fills her), the **charger** (C in a box, filled while it charges her) and the six **loaders** (small squares
  with a nose tick; filled: carrying a crate; blinking: at her hatch), with GAS TOWER / CHARGER written at 2.5 m a pixel or
  closer. They move as they do in the game, once a second;
- **where she is**, once a second: a dart pointing where she heads, her trail (the last 240 positions), the course as a
  dashed line to a ring at its end, the bases (squares; the one she is at filled; the harbor with an H), the anomalies
  (diamonds: found full, catalogued hollow with a tick, half-done half), GLOVIA's expedition (a dashed double ring), their
  names where there is room, N, a scale bar, the zoom;
- **her flight deck** on the right (since 1.5, laid out like an airliner's navigation display):
  - the title bar: AP-7, the game's time, LIVE or AWAY;
  - a **heading tape** (a number each 10°, N/E/S/W, her heading boxed, the course as a bug on the tape);
  - a **speed tape** (km/h) on the left and a **height tape** (m over the ground) on the right, each with its value boxed
    at the pointer; between them AP or HAND, NAV (a course set), what she is doing in one word (MOORED, LANDED, HOVER,
    CLIMB, DESCENT, CRUISE, NO POWER), the climb as a needle (±3 m/s) with its figure, the wind as an arrow turned to her
    heading and its knots;
  - **SYSTEMS**: CELL, GAS and HULL as three gauges (a bolt while charging, a flag on a leak), PWR, CHG and leaks as tags;
  - **the run**: EXPORT 1 / IMPORT 2 and its five steps as lights (done filled, now blinking, to come hollow); while loading
    or unloading LOAD 2/3 (UNLOAD) with a box per crate, filled when it is aboard (or off); else the step in words; under it
    the way from where the course began to its end: flown solid, to go dashed, her dart on it, a flag at the end, the
    distance left and the ETA;
  - **GLOVIA** (ON / OFF / HOLD, a blinking dot while she works): what is yours to do (blinking), else what she is doing.

**The game closed while she is on the autopilot** (a course, the autopilot's hold, or autoland), or with REAL TIME on (the
game's SETTINGS > WORLD AND SHIP): she flies on, and so does the screen. (Since the game of 9 December 2026 the autopilot
flies on with REAL TIME off too; the game, opened again, has her as far as the screen showed. REAL TIME on adds the rest: off
the autopilot the wind takes her, and the cells and gas go down as she stands.) The game
leaves error.blue its plan for the next 12 hours (the same sums it uses itself when it opens again) and two maps for it;
error.blue then sends her state by it every 3 s (20 s once she stands): GAME CLOSED: SHE FLIES ON (or SHE WAITS) over the
map, AWAY at the bottom, her place, heading, speed, height, cells and gas, the course's distance and ETA, the game's clock;
the map changes to the overview (THE WAY n KM) or where it ends (END Z2) as she flies off the one shown. Zoom waits for the
game. Off the autopilot with REAL TIME off: the last picture stays, with GAME OFF: LAST SEEN. No state yet: the link screen.

## The screens (KEY: the next one; on the map hold it)

- **MAP**: the map and the state panel, above.
- **SHIP**: a compass (north up) with her heading as a dart and the wind blowing in from its side; speed and height over the
  ground in big figures (or LANDED / MOORED AT), the climb, cells, gas and hull as wide bars, power, autopilot, charging, wind and
  weather, leaks, her position (latitude, longitude), the game's time.
- **VOYAGE**: the course in big letters, how far, ETA and its bearing; the run and what it is at; the **crates aboard** with
  their codes from the game's log book, what is in them and where they are for (SCH-0417 MACHINE PARTS > TESTVELD); GLOVIA
  (ON / OFF / HOLDING) and what she is doing; the to-do list with bars.
- **NEAR**: the bases, the harbor and the anomalies round her, nearest first: kind, name, distance, bearing (her base marked).
- **RADIO**: the speaker (volume bar, SAYS while it talks), how many lines came and how many with their voice, and what was
  heard on the radio, newest first: the time, who (a base's tower, GLOVIA), what they said. BOOT here: the volume (20, 40 ...
  100, off; a beep at the new volume).
- **SYSTEM**: version, link code (big), WiFi, IP, signal, error.blue, the game, the map, what came in, the speaker, memory, the
  buttons.

The words come to RADIO always; the voices when the speaker is on and the game's SCREEN panel sends them (Ground control
On/Off, GLOVIA On/Off, Radio sound or Clean, Here too or Screen only). The game renders each line at 16 kHz through the same
radio as its own (narrow, a little driven, static and squelch for ground control) and sends it as IMA ADPCM in half-second
pieces; the board plays them as they come (audio.cpp: a 40 s ring in PSRAM, the ES8311 through Waveshare's codec code in
src/ExternLib, the amplifier on GPIO 46). Since 1.4 it starts the codec exactly as Waveshare's 07_Audio_Test does
(playback and recording both opened at 16 kHz, 2 channels, 16 bits), keeps the codec at full volume and never mutes it
(the volume is in software: 100 full, each 20 less 6 dB less; full by default), and plays two notes when it starts, so
you know the speaker works. Before a line after a quiet spell it sends a little silence. Every line goes: the
game fetches a voice for the screen when it had none itself (its own sound off, the browser's voice). The radio sound is the
game's own transmission (key-up click, carrier hiss, the AGC, the squelch tail). No speaker on the SPK port: it still works,
silently.

## Linking

1. Flash it at **error.blue/rlcd** (Chrome or Edge on a computer): pick VOYAGE.EXE, fill in your WiFi (2.4 GHz) in its box,
   FLASH. The page sends the WiFi right after and shows the board's link code.
2. The board shows **SCREEN LINK CODE: K7Q4XM** (6 of `ABCDEFGHJKLMNPQRSTUVWXYZ23456789`, made at the first start, kept).
3. In the game: **SCREEN** at the top of the page, type the code, **LINK**. The page keeps it (localStorage) and links again by
   itself next time. It streams only while a screen listens; the button says Linked / Live.

## Buttons

KEY is the **right** button (the zoom on the map, the next screen) and BOOT the **left** one. If they are the other way round on your board (or as it
stands), hold both for 2 s to swap them (kept), or SWAP on error.blue/rlcd.

- **KEY** (right) click: on MAP the **zoom**: AUTO (by her height), then by hand 1, 2, 4, 10, 25, 60 m a pixel (264 m,
  528 m, 1.1, 2.6, 6.6, 16 km across), then AUTO again (the game sends the new map at once; kept). On the other screens: the
  next screen (after SYSTEM the map). Hold ¾ s: from the map to the next screen (SHIP), from the others back to the map.
- **BOOT** (left) click: on MAP the zoom too; on RADIO the volume; elsewhere back to the map.
- **BOOT** hold 1 s (let go before 2.5 s): dark (light on dark) or light (dark on light, the default).
- **BOOT** hold 3 s: a new link code (the old one stops working; the game needs the new one). It counts down from 1 s.

## USB (115200 baud, one command a line)

`HELLO` · `WIFI <name><TAB><password>` (answers `WIFI: saved <name>`) · `WIFI OFF` · `CODE` (`CODE: K7Q4XM`) · `NEWCODE` ·
`ZOOM AUTO|<10-15>` (10-15: 1, 2, 4, 10, 25, 60 m a pixel) · `DARK <0|1>` · `SCREEN <0-5>` · `VOL <0-100>` (`VOL: 100`; 0 = off) · `BEEP` (two notes; `BEEP: speaker READY, volume 100`) · `SWAP <0|1>` · `INFO` (`INFO: ...`: link
state, game, states, maps and sounds received, zoom, screen, speaker, volume, swap, heap).

## How it talks

WebSocket `wss://error.blue/api/voyage/link/ws?role=dev&code=XXXXXX` (src/voyage_link.js: one Durable Object per code). It says
`{t:"hi", hw:"s3-rlcd-4.2", ver, w:264, h:300, zoom}`, `{t:"zoom", z}` on a zoom (z: 8 AUTO, 10-15 by hand; 0-3 are
1.0-1.4's), `ping` every 30 s (the object answers `pong`
without waking). It also says `{t:"spk", spk, vol}` when the volume changes (and spk, vol in hi): the game sends voices only to a screen
whose speaker is on. It gets `{t:"game", on}`, `{t:"say", k, who, text, tm}` (a line heard on the radio), binary `LVA1` (its
voice), the state `{t:"s", ...}` (JSON, about 0.5 KB) and the map (binary `LVM1`: 32 bytes
of head (size, seq, zoom + 256 x kind, middle in the game's world metres, metres a pixel), then the rows, 1 = dark). States
with `aw:1` come from error.blue itself: the game is closed and it flies her on by the game's plan. The format is at the
top of src/voyage_link.js. The network runs on its own task (core 0); the screen never waits for it.

## Files

```
RlcdVoyage.ino  setup() / loop() -> app.cpp (no functions of its own: no Arduino prototype guessing)
app.cpp/.h      buttons, screens, USB commands, the link code, volume, drawing; the version (VOYAGE_VERSION in app.h)
audio.cpp/.h    the speaker: ADPCM in, a ring in PSRAM, a task feeding the codec (src/ExternLib: Waveshare's codec code)
link.cpp/.h     WiFi, the TLS WebSocket to error.blue, what the screen side and the network share (LinkShared L)
parse.cpp/.h    the game's messages into Ship / MapFrame (ArduinoJson 7; no Arduino code)
ship.h          Ship, MapFrame, Trail, View: what is drawn
screen.cpp      the screens (no Arduino code): map + panel, SHIP, VOYAGE, NEAR, RADIO, SYSTEM, the link screen
gfx.cpp/.h      1-bit framebuffer + ERROR-DOS text grid, rlcd.cpp/.h the ST7305 (both from RlcdClock), font8x8.h
certs.h         root certificates for error.blue (from HomeFront)
sim/            the screens on a PC from a recorded stream (sim/data: one from the game): ./build.sh data -> sim/out/*.png
                (live, ship, voyage, near, radio, system, away, game-off, link ...)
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
