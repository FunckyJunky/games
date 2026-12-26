# SJAAK-1990 (FunKey S, id `sjaak1990`)

A sarcastic old computer that does nothing except react to every button, in Dutch street language. Oleksiy's design (picture of the panel, 26 Dec 2026).

- `lines.txt` all lines: id | pool | gag | text. Tags in [] go to ElevenLabs (voice "Sjaak 9000", mLrQsiYxYhb4uLl0xucR, eleven_v4), {} is the crude 1961 voice.
- `mkvoice.py status.json` cuts the takes by word times and adds the robot sound of the approved preview -> `voices.bin`, `voices.h`. `voices.bin` holds two tracks per line on one clock: the robot (with the 1961 parts, no glitches) and his plain voice. `audio.h` mixes them and makes the glitches live. Effect 7 and glitches 5 are the sound of the approved preview: keep that.
- `opt.h`: FN + MENU, the real settings (effect 0-10, how often glitches 0-10), game paused, kept in save.txt.
- `face.h` panel, lens, knob, switch, scope. `gags.h` a fake interface per line. `ui.h` settings and filters. `upd.h` the update. `main.c` brain, rewired buttons, device.
- MENU never quits, on purpose; the only polite way out is APP AFSLUITEN in the real settings (FN + MENU). MENU held (or the lid) gives SIGUSR1: he screams, saves, powers off, no Instant Play.
- `build.sh`; tests (`-DTEST`): `sheet DIR`, `uishots DIR`, `fuzz SEED N`, `rules`, `ui`, `movie DIR`, `bench`.
- Not tested: a real FunKey (speed, speaker, whether 1.9 s is enough for the scream).

## Eras, screensavers, his own system, games (2.0)
- `SCRIPT.md`: every line he says, written out per era (made from `lines.txt`).
- `era.h`, `era_t.h`: five seasons (DOS, 95, XP, Vista, 12). Every press counts; at `EGOAL` points he upgrades himself. The base character and the old pranks always stay, an era only adds: window style (`win()` in `gags.h` asks `wstyle()`), scope colour, four own lines, screensavers (`ESAV`), a desktop and three games. L and R in the real settings pick an era.
- `saver.h`: fifteen screensavers, the waiting time is in the real settings. Two in five times he sleeps deeply and has to be shaken awake with the buttons.
- `desk.h`: his own system with a mouse, or a prompt in the DOS era. B closes, the menu has the way out, and he crashes by himself after a while.
- `games.h`: fifteen games. `vloek()` is called whenever a ball touches something. High scores are at the end of the save file.
- `voices.bin`: the plain voice is stored at half the rate, to stay under 25 MB for the site.
- Tests: `tst saver|desk|eras|games DIR`, `tst speed`.

