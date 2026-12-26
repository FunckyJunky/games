# SJAAK-1990 (FunKey S, id `sjaak1990`)

A sarcastic old computer that does nothing except react to every button, in Dutch street language. Oleksiy's design (picture of the panel, 26 Dec 2026).

- `lines.txt` all lines: id | pool | gag | text. Tags in [] go to ElevenLabs (voice "Sjaak 9000", mLrQsiYxYhb4uLl0xucR, eleven_v4), {} is the crude 1961 voice.
- `mkvoice.py status.json` cuts the takes by word times and adds the robot sound of the approved preview -> `voices.bin`, `voices.h`. `voices.bin` holds two tracks per line on one clock: the robot (with the 1961 parts, no glitches) and his plain voice. `audio.h` mixes them and makes the glitches live. Effect 7 and glitches 5 are the sound of the approved preview: keep that.
- `opt.h`: FN + MENU, the real settings (effect 0-10, how often glitches 0-10), game paused, kept in save.txt.
- `face.h` panel, lens, knob, switch, scope. `gags.h` a fake interface per line. `ui.h` settings and filters. `upd.h` the update. `main.c` brain, rewired buttons, device.
- MENU never quits, on purpose; the only polite way out is APP AFSLUITEN in the real settings (FN + MENU). MENU held (or the lid) gives SIGUSR1: he screams, saves, powers off, no Instant Play.
- `build.sh`; tests (`-DTEST`): `sheet DIR`, `uishots DIR`, `fuzz SEED N`, `rules`, `ui`, `movie DIR`, `bench`.
- Not tested: a real FunKey (speed, speaker, whether 1.9 s is enough for the scream).

## Eras, chores, his own system, games (3.0)
- `SCRIPT.md`: every line he says, per era (`mkscript.py` makes it from `lines.txt`).
- `era.h`, `era_t.h`: six seasons (DOS, 3.1, 95, XP, Vista, Mac), then the finale and back to DOS. Points (`ep`, goal `EG`) come from chores and games, not from pressing. The base character and the old pranks always stay; an era adds window style (`win()` in `gags.h` asks `wstyle()`), scope colour, lines, screensavers, a desktop, chores and games. L and R in the real settings pick an era.
- `quest.h`: the chores (`QS`, ten kinds), Carla the calculator, the clock (`klok()`, `toff` is the test time from the settings) and the finale (`fin`). He tells how far he is himself; there is no number on the screen.
- A button is not always a reaction: while he talks and just after it, he saves his jokes (`press()`).
- START: his system, then the joke settings, then only a joke. In the system START always goes back to his face. `cam()` in `desk.h` is the zoom.
- `extras()` in `main.c`: fly, one pixel, degauss, tattoo, christmas lights.
- `saver.h`: fifteen screensavers. Two in five times he has to be shaken awake.
- `games.h`: twenty-nine games (the card, chess and Mahjong ones in `games2.h`), `GE` says which era has which. `vloek()` is called whenever a ball touches something.
- `voices.bin`: the plain voice is stored at half the rate, to stay under 25 MB for the site. There is about 2 MB left.
- Tests: `tst saver|desk|eras|games|quests DIR`, `tst speed`.
