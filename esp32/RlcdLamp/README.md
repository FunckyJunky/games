# LAMP.EXE (RLCD-LAMP)

A remote control for the RGB lamp on the Waveshare ESP32-S3-RLCD-4.2, with an IR LED on the back header.

- **The codes**: the lamp's 24-key remote, as in `public/lamp/lamp.js` (20 learned from the real remote by IR-LAMP,
  `esp32/IrLamp`; the 4 effect keys are that remote's standard codes). NEC, address 0x00F7.
- **Sending** (`irtx.cpp`): the ESP32-S3's RMT at 1 µs a tick with a 38 kHz, 33 % carrier: a 9 ms mark, 4.5 ms space,
  32 bits highest first (560 µs mark, 1690 / 560 µs space), a closing 560 µs mark — the same waveform IR-LAMP sends. A
  queue: copies 40 ms apart, keys 150 ms apart. Dim keys always go out once (each frame is a step).
  The carrier belongs on the marks: `rmtSetCarrier(pin, true, false, …)`. In this core `carrier_level = true` sets
  ESP-IDF's `polarity_active_low`, which puts the 38 kHz in the spaces and leaves the marks steady; LAMP.EXE 1.0 did that,
  and a red test LED blinks either way, but no lamp understands it. Fixed in 1.1.
- **Self-check** (`irtx::check`, at start, on `PIN`, and `IRTEST`): one frame with an address the lamp ignores
  (0x12ED34CB) while the pin is read back through the GPIO input (cycle-counted, interrupts held for 13 ms): the 9 ms
  mark must carry 34-42 kHz at 20-50 % high, the 4.5 ms space must stay quiet. Shown on the start screen and the INFO
  page: `IR SIGNAL 38.0 KHZ ... OK` or what is wrong.
- **PC test** (`sim/irtest.cpp`, run by `sim/build.sh`): every key's frame against IR-LAMP's `necRaw()` (timing, bit
  order, address, command/inverse), the carrier setting, the queue's gaps, and the self-check against a simulated good
  pin, 1.0's inverted carrier, no carrier and a dead pin.
- **The lamp's state** (`lamp.cpp`): rebuilt from what was sent, as lamp.js does (on/off, colour, 8 brightness steps,
  effect), kept in flash a few seconds after a change. SYNC LAMP: on, 8 x dimmer, 7 x brighter, the colour again.
- **Scenes**: RAINBOW (a colour every 3 s), CANDLE (warm colours and small dims, 0.5-1.4 s), PARTY (a colour every
  0.7 s), SLEEP (a step dimmer at a time so it is dimmest near the end, then off; 10 minutes, `SCENE SLEEP <min>`).

## Wiring (wiring.svg)

The header's pins pair up per row (1-2, 3-4 … 15-16), odd pins on the side of pin 1; in the case it stands upright.

| Header pin | Signal | Bare LED | Module | LED + transistor |
|---|---|---|---|---|
| 1 | 3.3 V | — | `+` | 22 Ω to the LED's long leg |
| 3 | GND | short leg | `−` | emitter |
| 13 | GPIO17 | 100 Ω to the long leg | `S` | 1 kΩ into the base |

A bare LED or a module reaches a few metres; for the whole room use a bare 940 nm IR LED driven by an NPN
transistor (2N2222, BC337, S8050): 3.3 V → 22 Ω → LED anode (long leg), LED cathode → collector, emitter → GND,
GPIO17 → 1 kΩ → base. GPIO1, 2 or 3 (pins 7, 9, 11) can be chosen instead (SETTINGS, or `PIN`).

Buttons, menu and USB commands: the top of `RlcdLamp.ino`. `sim/build.sh` draws its screens (`sim/out/preview.gif`).
