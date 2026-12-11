# NOTIFY MATRIX

Your iPhone's notifications as 3D word art on a 16x16 WS2812B LED panel, on the ESP32-C3 0.42" OLED board
(panel DIN on GPIO3). Bluetooth only (Apple Notification Center Service): no WiFi, no app.
Install and set it up in Chrome at **error.blue/c3/flash** (INSTALL NOTIFY MATRIX, then the settings box under it).

## Pairing (once)

iPhone: Settings > Bluetooth > **NOTIFY MATRIX** (under OTHER DEVICES) > Pair, then Allow notifications. If the OLED says
ALMOST THERE: (i) next to NOTIFY MATRIX > Share System Notifications. It has its own Bluetooth address (static random,
from the chip's MAC, different from MUSIC MATRIX's), so it shows up as a new device.

## What it shows

Each new notification: the app's icon (or its first letter) spins in as a solid 3D block with a shock ring and sparks,
then the app, who and the message (Unifont 16 px: Latin, Cyrillic, a few symbols; emoji become a smiley, hearts a heart)
in one of six styles, all rendered per pixel as rays into the scene (notify_art.h):

| style | |
|---|---|
| BLOCKS | extruded letters with lit sides scroll by while the camera sways |
| DRUM | the text runs round a turning drum, sharp in front |
| WAVE | a waving flag, lit by its slopes, with a block shadow |
| TWIST | a ribbon that twists as a wave runs along it |
| ZOOM | word by word: tumbles in from far away, lands, flies out past you |
| FLIP | word by word: solid cards that flip like a departure board |

AUTO picks one for each notification (from the ones ticked). Calls ring (a shaking handset, rings, the caller's name)
until answered or declined. In between: a clock (from the phone), the number of new ones as a 3D badge, stars, or
nothing. The OLED shows the notification as plain text, how to pair, the time.

BOOT: click = turn 90°, double-click = the last one again, triple-click = next style, hold 2 s = mute / unmute.
Once the fire is out: click = light it again.

## FIRE (between notifications: IN BETWEEN = FIRE)

fire.h: the campfire's simulation (C3Fire/fire_sim.h, the LED matrix's FIREPLACE) with a burn timer. Light it for a time
(ENDLESS, or minutes): it catches (10 s), burns at full, burns down as the time runs out (STEADY: full until near the
end; EVEN; LIKE A REAL FIRE: grows, peaks, dies down), the last flames die, only glowing coals for the last COALS % of
the time, they fade, then the panel is black. Candles burn shorter and smoke when they go out. Types: CAMPFIRE, TEEPEE,
LOG CABIN, STONE RING, FIRE BOWL, FIREPLACE, BONFIRE, CANDLE, 3 CANDLES, TORCH, GAS STOVE; 14 flame colours; flame
height, flicker, draught, sparks, crackle, smoke, firelight, brightness, the wood on or off. Throw on wood (it adds
time), poke it, blow on it, roast a marshmallow. It can light itself when the board starts, and notifications can
show over it or only on the OLED. `@FIRE LIGHT [min] | OUT | OFF | ADD min | WOOD 0-7 | POKE | BLOW ms | MM`; keys
fscene, fcolor, fheight, fsparks, fflicker, fwind, fglow, fbright, flogs, fmin, fcurve, fcoal, fauto, fnotes, fcrack,
fsmoke (saved as "fire"). @INFO has fire: state (OFF ENDLESS LIGHTING FLAMES COALS OUT WAITING GOING OUT), left, len,
type, fed, waiting.

FED BY NOTIFICATIONS (1.2): a notification (one that passes the categories, silent and muted apps) lights the fire for
FIRST minutes when it is out, or throws wood on (by its kind, or one kind, or none) and adds EACH NEXT minutes, at most
AT MOST minutes left. When the time is up but new notifications still wait on the phone (inbox fresh count), REMAINS keeps
glowing embers or a small fire (its size, growing with each waiting one) until they are read; then it fades out in 20 s.
Keys ffeed, ffirst, fadd, ffmax, ffwood (0 by kind, 1-8 a wood, 9 none), fremain (0 black, 1 embers, 2 small fire),
fsmall, fgrow. The saved block grew: an older one loads with these at their defaults.

THE iPHONE (1.3): fbtlight lights the fire (BURN TIME) when the iPhone connects over Bluetooth (it was going out: it
catches again from what is left); fbtout puts it out when the connection breaks: the flames die and the coals fade to
black over fbtsec seconds (5-600, default 20), and it stays out until lit again.

WEAK START (1.4): when the first notification lights the fire from cold (fweak, fweaksec 10-180 s, default 40): a match
and a puff of smoke, the kindling smoulders (a glow, smoke, a flicker now and then), small flames struggle and nearly
die, then it takes hold and grows to full. Wood landing on a weak fire throws fewer sparks and a smaller flare.

The settings page (1.2.1) compares the board's version with the installer's: an older board gets UPDATE THE BOARD
and the settings it doesn't know are marked (UPDATE); the board answers @ERR unknown setting for keys it doesn't know.

## Settings over USB (115200, a command a line)

`@GET` (`@CFG {...}` + `@INFO {...}`), `@SET key=value ...`, `@TEST cat|bundle|app|who|text`, `@CALL name`, `@REPLAY`,
`@STOP`, `@APPS`, `@MUTE bundle 0|1`, `@NAME text` (restarts), `@INFO`, `@LIVE 0|1` (`@F <768 bytes base64>` ten times a
second, stops 20 s after the last command), `@CORNERS`, `@FORGET`, `@DEFAULTS`, `@RESTART`, `@PING`.
Keys: style, amask, speed, rep, intro, colors, depth, motion, back, bold, glint, show, maxch, idle, ibright, bright,
maxma, rot, orient, quiet, qfrom, qto, qbright, cats, silent, calls, oled, oflip, led, h24 (ranges in C3NotifyMatrix.ino).
Saved in NVS ("c3notify"); the panel's wiring and turn start from MUSIC MATRIX's ("mmatrix").

## Files

```
C3NotifyMatrix.ino  settings, queue, calls, OLED, BOOT, USB commands, the LEDs
notify_art.h        the pictures: text strip, slab / drum / wave / twist renderers, intro, call, idle (no Arduino)
fire.h              the FIRE and its burn timer (no Arduino)
ancs.cpp/.h         Bluetooth LE (NimBLE): HID remote + ANCS client (from RlcdNotify, own name and address)
ancsproto.cpp/.h    ANCS requests and answers;  inbox.cpp/.h  the phone's notifications (24)
font.h              Unifont 16 px (as C3MusicMatrix)
sim/                sim.cpp draws it on a PC (fire=<type> burn=<seconds> for a whole burn): g++ -O2 -std=c++17 -o sim/nsim sim/sim.cpp, then sim/leds.py / sheet.py
```

Build: board ESP32C3 Dev Module, USB CDC On Boot Enabled, Partition Scheme Minimal SPIFFS; FastLED, U8g2,
NimBLE-Arduino 2.x. Built with esp32 3.3.13, FastLED 3.10.10, U8g2 2.36.19, NimBLE-Arduino 2.6.0. The binary goes to
public/c3/flash/notifymatrix.bin (manifest-notify.json; same bootloader and partitions as the other C3 installs).
