# LAMP.EXE (RLCD-LAMP)

A remote control for the RGB lamp on the Waveshare ESP32-S3-RLCD-4.2, with an IR LED on the back header.

- **The codes**: the lamp's 24-key remote, as in `public/lamp/lamp.js` (20 learned from the real remote by IR-LAMP,
  `esp32/IrLamp`; the 4 effect keys are that remote's standard codes). NEC, address 0x00F7.
- **Sending** (`irtx.cpp`): the ESP32-S3's RMT at 1 µs a tick with a 38 kHz, 33 % carrier: a 9 ms mark, 4.5 ms space,
  32 bits highest first (560 µs mark, 1690 / 560 µs space), a closing 560 µs mark — the same waveform IR-LAMP sends. A
  queue: copies 40 ms apart, keys 150 ms apart. Dim keys always go out once (each frame is a step).
- **The lamp's state** (`lamp.cpp`): rebuilt from what was sent, as lamp.js does (on/off, colour, 8 brightness steps,
  effect), kept in flash a few seconds after a change. SYNC LAMP: on, 8 x dimmer, 7 x brighter, the colour again.
- **Scenes**: RAINBOW (a colour every 3 s), CANDLE (warm colours and small dims, 0.5-1.4 s), PARTY (a colour every
  0.7 s), SLEEP (a step dimmer at a time so it is dimmest near the end, then off; 10 minutes, `SCENE SLEEP <min>`).

## Wiring (wiring.svg)

| Header pin | Signal | To |
|---|---|---|
| 1 | 3.3 V | module `+` (or the LED's 22 Ω resistor) |
| 3 | GND | module `−` (or the transistor's emitter) |
| 13 | GPIO17 | module `S` (or 1 kΩ into the transistor's base) |

A module without a transistor reaches a few metres; for the whole room use a bare 940 nm IR LED driven by an NPN
transistor (2N2222, BC337, S8050): 3.3 V → 22 Ω → LED anode (long leg), LED cathode → collector, emitter → GND,
GPIO17 → 1 kΩ → base. GPIO1, 2 or 3 (pins 7, 9, 11) can be chosen instead (SETTINGS, or `PIN`).

Buttons, menu and USB commands: the top of `RlcdLamp.ino`. `sim/build.sh` draws its screens (`sim/out/preview.gif`).
