# DOOMSDAY.EXE

A strategy game for the ELECROW CrowPanel 2.1" rotary display (ESP32-S3, 480 x 480 round touch screen + knob).
You are the end of the world: wipe out humanity before it finishes the ARK and escapes.

Flash it from Chrome at **error.blue/knob**. It uses EARTH.EXE's map data (tex.bin at 0x310000): when EARTH.EXE was on
the board before, that part is skipped and flashing takes seconds.

| Control | |
|---|---|
| Drag / tap | aim (the crosshair is the middle; a tap turns that spot to it) |
| Turn the knob | pick a disaster on the dial |
| Press the knob | unleash it, or unlock it with DOOM |
| Hold the knob | world report (pause); hold + turn: brightness |

Disasters: METEOR (10 energy, shields shoot them down), QUAKE (22, cracks the ground, knocks a region's shield out),
VOLCANO (30, lava and ash; ash winter starves the world and slows the ARK), TSUNAMI (28, floods every coast it reaches),
SOLAR FLARE (55, scorches the day side and drops its shields), CRACKER (95, splits the crust), CHARGE+ (faster energy).
Each 8 million people gone earns 1 DOOM. The ARK is built in the busiest region (cyan ring): hitting the site sets it
back, and when that region falls the ARK has to move. Win: fewer than 1% left. Lose: the ARK reaches 100%.

## Files

- `KnobDoom.ino`: the board: input task (touch, knob, push), both cores drawing the globe, screen shake, best time.
- `game.cpp`, `game.h`: the whole game, plain C++ (no board code): world map of regions and people, damage, humanity,
  effects, HUD and screens, plus a robot player for testing.
- The globe renderer and board code are in `../libraries/KnobGlobe` (shared with EARTH.EXE).
- `sim/`: PC simulator. `sim.cpp` lets the robot play whole games (balance), `demo.cpp` plays scripts (screenshots),
  `preview.py` makes the animated picture for the flasher page.

```
g++ -O2 -std=c++17 -I ../libraries/KnobGlobe/src -I . -o doomsim sim/sim.cpp game.cpp ../libraries/KnobGlobe/src/globe.cpp
./doomsim tex.bin out 900 10          # stats every 10 s, a frame every 10 s
```

Serial (115200): `INFO`, `LIGHT <0-100>`, `FPS ON|OFF`, `BOT ON|OFF` (the computer plays).
