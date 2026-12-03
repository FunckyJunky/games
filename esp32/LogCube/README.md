# LOG-CUBE

The cube (Waveshare ESP32-S3-Touch-AMOLED-2.16) as a piece of wood for the LED matrix's fireplace
(the matrix's FIREPLACE app). It reaches the matrix through **Home Front** (error.blue/thuisfront, the way the
FIREPLACE page there does: SETTINGS > Fireplace via), or straight on the same WiFi (`matrix3d.local`). ERROR-BIOS lists it (id `log`); at 3.2 MB it
goes into ERROR-BIOS's 4 MB slot. USB: `LOG-CUBE-flash.zip` (flash.bat writes ERROR-BIOS + LOG-CUBE, keeps WiFi and C:).

- **The screen** is off most of the time (the battery). **Double tap** wakes it (SETTINGS: or one tap).
- **Hold** a finger on the screen: a ring burns down round it (5 s, SETTINGS 2-10 s), then the wood flies off the
  cube and falls into the fire on the LEDs (`GET /fw?w=K`; it lights the fire if it was out).
- **The woodpile:** swipe left / right or - / +: KINDLING, LOG, BIG LOG, PINE CONE, BIRCH, DRIFTWOOD, PAPER, XMAS TREE
  (the matrix's 8 kinds; each burns its own way).
- **Shake** = POKE (`/fx?poke=1`): two jolts within 0.7 s (QMI8658), SHAKE 1-5. Also with the screen off.
- **Matches** (1.5): the **left button** strikes a match on the matchbox (also with the screen off). It takes the
  matrix's STRIKES (its FIREPLACE page > MATCHES, 1-6) before one can catch; from then on each strike catches with
  its CATCHES chance. Lit, it flies to the fire: `/fx?light=1` (a cold fire starts small and grows; a burning one
  flares). With ONLY A MATCH LIGHTS IT, wood on a cold fire just lies there until then. The right button: the next
  piece of wood (swipe: either way).
- **BLOW** (1.5, named so from 1.6): a gauge under the fireplace line: how hard you blow now and which way the flames
  lean; red text when it does not reach the fire (the matrix offline, no WiFi).
- **Blow** into the microphones (`/fx?blow=1&s=S&d=D` every 0.25 s): the ES7210's two mics, deep wind rumble
  (under ~250 Hz) for half of 160 ms, over the background it learns (not while blowing: a long breath keeps
  counting); BLOW 1-5 sets where a soft breath starts. Wind is turbulence at each mic's own hole, so the two mics
  don't hear the same thing: then less of it has to be deep. One sound wave at both (music, a voice, the cube's
  speaker) has to be deeper. Blowing for a moment (two breaths in a row) brings the fireplace up on the LEDs when
  they show something else (MUSIC, a clock); so does a shake. `http://<cube>/mic`: what the mics hear now (dB,
  floor, gate, deep, need, coh, blowing) and the link to the matrix (sent, failed); the matrix's `/fs` counts the
  breaths that came in (`blows`, `from`).
  `s` 1-100 = how hard (24 dB over that = 100): softly the embers glow, harder the flames rise, brighten and
  flicker. `d` -100..100 = blown at from the left .. right; the matrix bends its flames away from that side. By default the
  cube sends the other side, so the flames bend toward the mic you blow into (SETTINGS > Flames bend: away from it).
  The cube's own low sounds are ignored for a moment; its crackles are high, so they don't count. Screen off too.
- **Fire sounds** on the cube's speaker: the wood landing (whoosh, thud), pokes, and a crackling fire while it burns
  on the matrix (screen on, or all the time; livelier with more fuel). SETTINGS > Fire sounds, Volume.
- **PWR:** screen on / off; twice: SETTINGS; held: off. **SETTINGS** (swipe down / the gear): the matrix's address
  (`matrix3d.local` by mDNS, or an IP), hold time, shake / blow sensitivity with live meters, wake with one or two
  taps, screen-off time, light up when used, sounds, brightness, WiFi (picked on the cube), ERROR-BIOS, off.
- While the screen is on it asks the matrix how the fire is (`/fs`, every 2 s): degrees, minutes left, pieces.
- **Home Front** (1.4, the default): a WebSocket to `wss://error.blue/api/hf/ws?id=HF-XXXXXX&home=CODE&lite=1&who=LOG-CUBE`
  (a "lite" controller: no photos or states, only the device and the answers; src/homefront.js). The matrix is the
  first LED MATRIX on Home Front with SETTINGS > Home Front code (none by default). A matrix with a password: the
  cube waits, and Home Front (on a phone that is in) shows LET LOG-CUBE IN on the matrix's pages; tap it. Or type
  the password once in SETTINGS > Home Front password. The cube keeps the key Home Front gives it, not the password.
  Every poke, breath and piece of wood goes as `{t:"req", p:"/fx?blow=1..."}` and the matrix answers through Home
  Front. Home Front's FIREPLACE page shows LOG-CUBE in its bar while one is linked. Until Home Front is there (no
  internet, no password yet) the WiFi at home does it. A poke, or the second breath in a row, while the LEDs show
  something else (MUSIC, a clock) puts the fireplace on first (`/a?app=5`). LOG-CUBE turns the error.blue/cube
  control-page link and "I'm online" off: Home Front's link is its one TLS connection (RAM, battery).

```
LogCube.ino            setup / loop (as MusicCube.ino: ERROR-BIOS hook, watchdog, low power with the screen off)
src/log/log_config.h   name, version, FW_ID
src/log/log.cpp        the screens (the wood, the countdown ring, SETTINGS, WiFi), the buttons, the dark screen's taps
src/log/sense.cpp      shake (motion sensor) and blow (microphones, its own task)
src/log/fire_link.cpp  the matrix: Home Front (WebSocket) or mDNS / IP, a queue of requests in a task of its own, /fs
src/log/mgfx.*, musicfont.h   symlinks to MUSIC-CUBE's drawing kit (Inter)
src/log/es7210.*       symlinks to EAR-CUBE's microphone chip driver (Apache-2.0)
src/* (others)         symlinks to ../ErrorCube/src
```
Simulator: `sh esp32/ErrorCube/sim/build-log.sh` (extra commands: `mic DB DEEP`, `fire lit|out`, `touch X Y 1|0`,
`sent`, `awake`; a shake: two `accel` jolts). Build + publish: `tools/log-fwpub.sh "notes"`.
