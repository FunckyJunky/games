# SJAAK-1990 (FunKey S, id `sjaak1990`)

A sarcastic old computer that does nothing except react to every button, in Dutch street language. Oleksiy's design (picture of the panel, 26 Dec 2026).

- `lines.txt` all lines: id | pool | gag | text. Tags in [] go to ElevenLabs (voice "Sjaak 9000", mLrQsiYxYhb4uLl0xucR, eleven_v4), {} is the crude 1961 voice.
- `mkvoice.py status.json` cuts the takes by word times and adds the robot sound of the approved preview -> `voices.bin`, `voices.h`. Keep the sound as it is.
- `face.h` panel, lens, knob, switch, scope. `gags.h` a fake interface per line. `ui.h` settings and filters. `upd.h` the update. `main.c` brain, rewired buttons, device.
- MENU never quits, on purpose. MENU held (or the lid) gives SIGUSR1: he screams, saves, powers off, no Instant Play.
- `build.sh`; tests (`-DTEST`): `sheet DIR`, `uishots DIR`, `fuzz SEED N`, `rules`, `ui`, `movie DIR`, `bench`.
- Not tested: a real FunKey (speed, speaker, whether 1.9 s is enough for the scream).
