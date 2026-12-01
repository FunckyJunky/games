# MUSIC-CUBE

An MP3 player firmware for the Waveshare ESP32-S3-Touch-AMOLED-2.16 cube. ERROR-BIOS lists it (id `music`).
ERROR-BIOS only: at 3.2 MB it doesn't fit the 3 MB slots of the plain USB layout, it goes into ERROR-BIOS's 4 MB
slot. (No ERROR-BIOS yet: error.blue/cube/bios/ERROR-BIOS-flash.zip, once, by USB.)

- **Library:** every MP3 / WAV in `A:\MUSIC` and its folders (3 deep). MP3s at the top of the card move into
  `A:\MUSIC` by themselves at the start (a name that's taken gets " (2)"). Titles from ID3, else the file name
  ("03 - Artist - Title.mp3"). It starts where it was (song and place, `C:\music.cfg`).
- **Buttons:** - / + previous / next; held: volume (repeats). PWR: play / pause (screen off: wakes); twice:
  settings; held: off (the power chip). They work with the screen off too.
- **Touch:** tap the picture = next visualizer, hold = full screen; swipe left / right = next / previous,
  up = library, down = settings; drag the progress line to seek.
- **12 visualizers** (`src/music/vis.cpp`): Spectrum, Mirror, Halo, Scope, Orbit, Waterfall, Sparks, Warp,
  Tunnel, Horizon, Plasma, Meters. A 512-point FFT of what the speaker plays (32 log bands, a beat finder, L/R VU).
  Some draw straight onto the screen, some into a 240 x 240 glow buffer shown 2x through a colour theme.
- **5 screensavers:** Clock, Stars, Lava, Drift, Aurora (all keep moving: AMOLED), or screen off.
- **Tilt volume:** off / always / while touching; side to side (like a dial) or forward and back; speed 1-5;
  dead zone 5-30°; direction; SET LEVEL. Further past the dead zone = faster.

```
MusicCube.ino            setup / loop (as NewsCube.ino: ERROR-BIOS hook, watchdog; full speed while playing)
src/music/music_config.h name, version, FW_ID
src/music/music.cpp      the library, the player, buttons, tilt, the pages (player, library, settings, WiFi)
src/music/vis.cpp        listening (FFT, bands, beat, VU), the visualizers, the screensavers
src/music/mgfx.cpp/.h    the drawing kit: Inter letters, rounded shapes, icons, colour themes, the glow buffer
src/music/musicfont.h    made by tools/mkmusicfont.py (Inter, SIL OFL: tools/fonts/Inter-OFL.txt)
src/* (others)           symlinks to ../ErrorCube/src (board, sound, MP3 decoding, WiFi, updates)
```
Simulator: `sh esp32/ErrorCube/sim/build-music.sh` (songs: /tmp/cubesim/sd). Build + publish: `tools/music-fwpub.sh "notes"`.
