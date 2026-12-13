# WORLD.EXE (RLCD-WORLD)

A planet that your songs build, for the Waveshare ESP32-S3-RLCD-4.2. Songs from the TF card on the board's speaker.

How it works:

1. **Scan** (`score.cpp`, `scanner.cpp`): a task on core 0, below the player, decodes the song with a second Helix
   decoder far faster than it plays (about 340x on a PC) and runs its own copy of the analysis (`analysis_scan.cpp`,
   the same code as `analysis.cpp` with its own buffers). It writes a **score**: the exact length, 16 bands and the
   loudness 20 times a second, every beat (put on a steady grid at the end), every note with its start and end.
   Scores are kept on the card as `/WORLD/xxxxxxxx.WSC` (key = hash of the path and size), so a song is scanned once.
   The song playing comes first (a new song is scanned from its start while it plays; the scan is soon far ahead),
   then the next song (the player chooses it ahead, also when shuffling), then with SCAN CARD every song.
2. **Plan** (`world.cpp`): one turn of the planet is the whole song; its 36 streets are 36 slices of it. Each street's
   buildings are planned from its slice (rows along the equator from the bass, towards the poles from the treble),
   streets with a character get a machine (pump = bass, wind turbine = middle, radar = treble, radio mast = beats).
   Every note gets a satellite (orbit height from the octave, orbit plane from the note's name), launched 1.5 s before
   the note. The camera's path is planned from the song's loudness (it rises before a loud part).
3. **Build**: the street of this moment stands 40 degrees right of the middle and rises beat by beat; the next four
   streets show as blueprints, later ones as plots; while a scan is still running, a survey line shows how far it got.
   The 3D is built ahead too: the continents on a cube map, the sphere's normals per pixel, every plot's footprint.
4. **Live**: the player's analysis of what plays now moves what is built (pumps, turbines, radars, mast lights, the
   windows at night).

5. **Moments** (1.2): the score also keeps the true loudness and the bass (the analysis' own levels are gained to
   fill their scale). From their mix the planner finds the DROPS (it gets much louder at once), the BREAKS and the
   CLIMAX (the drop with the loudest seconds after it), snapped to the beat, and plans the camera's shots round them:
   FAR at the start and end, ORBIT, a dive (shaking more and more) during the 6 s before a drop into a low FLY over the
   most city it can find (west over what is built, east over the plan, or north over the streets being built), RUN
   down the equator's street between the buildings on the climax, WIDE on a break, a SWEEP in long quiet stretches.
   The camera is free (where it is over the planet, how high, which way it looks, its roll); low shots look at the
   horizon, which on a planet this small is far down. On a drop: a flash, a shockwave over the ground, every window
   lit. Low down it bobs and sways on the beat; notes are beams of light from the roofs.
6. **Live textures** (1.2): the live spectrum is filtered (smoothed: fast up, slow down; peaks held, then falling; a
   spectrogram of the last 6 s) and painted on the world: the seas, the LED walls of a third of the tall buildings,
   the auroras (north: the peaks, south: mirrored and smoothed).

The screen is only the world (no text); the menu's INFO has the details.

Songs over USB (1.1): error.blue/rlcd sends MP3s over the cable with `UPLOAD <bytes> <crc32> <name>`; the board says
`READY`, takes the raw bytes (the page keeps at most 8 KB on the way, the board acknowledges every 4 KB with `A <bytes>`,
its USB receive buffer is 16 KB), writes them to `/MUSIC` with the player's upload code (a `.part` file, renamed when it
is all in) and answers `OK UPLOAD /MUSIC/name.mp3` if the CRC-32 matches, else deletes it (`ERR UPLOAD ...`).

Buttons, menu and USB commands: see the top of `RlcdWorld.ino`. `sim/build.sh` makes a test song, scans it, checks the
score file reads back the same, and draws the world (`sim/out/preview.gif`).
