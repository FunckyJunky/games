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
- `voices.bin`: the plain voice is stored at half the rate, to keep it small. The OPK is above 25 MB since 4.0; `funkey-opkpub.sh` cuts it and `funkeyOpk()` in `src/index.js` joins it.
- Tests: `tst saver|desk|eras|games|quests DIR`, `tst speed`.

## 4.0: a system per system, the room, less repeating
- `shell.h`: everything that differs per system: boot screen, own chime (`chime()`), wallpaper, bar, menu, icon layout, pointer, busy pointer, fonts (`fnt_`, from `mkfont2.py`), crash screen, and one toy each (95 falling cd, XP cow and balloons, Vista gadgets and fogged glass, Mac menu bar, dock and adapters, 3.1 double click and window in window, DOS BEL, KLEUR, SCHIJF).
- `stage.h`: the camera. `S_ROOM` walks back until the whole room is seen (his case differs per era, Carla on the second screen, the window follows the real hour), lamp, note, blown fuse, sulking, secret (close to his eye), and the slow walk back before the screensaver. In a desktop `cpull` does it now and then.
- `life.h`: `react()` (a face instead of a line), `stick()` (another swear word behind a joke), questions with A and B (`yns[]`, saved), volume, brightness and battery (`hw_loop`, a thread, every 3 s; from `volume get`, `brightness get` and sysfs), notes.
- `pick()`: a line returns only when its whole pool was used, never twice in a row, sometimes he says so himself (`NOREP`).
- Save marker is now -5; -3 and -4 still load.
- Tests: `tst shell DIR`, `tst life DIR`.
- Not tested on a FunKey: whether `volume get` in the thread hitches the sound.

## 5.0: no face, only a system with a helper in it
- The lens, knob, switch and scope are gone from the screen (`face.h` still holds the lens for the finale and two screensavers). `home.h`: the system itself is the main screen, and Sjaak is its helper (`helper()`: brackets in DOS, a question mark in 3.1, a screw in 95 and XP, a drop of glass in Vista, a ball of light on the Mac; `gezicht()` takes over the eyes of the lens).
- Start: `d0()`, a bare command prompt. Seventeen lines in the crude 1961 voice with heavy glitches (`DOZ`, in order) and one per button (`DON`). Every press goes one step on; after about two minutes he is awake (`awake`, saved) and DOS 6.66 begins. Then he has his crisis in every system (`CR0`..`CR5`, `crisis_draw()`), begs you to go on (`PLEA`, also when you close the app: APP AFSLUITEN asks once), and tells you that it is all useless (`NUT`).
- Home and pointer are one picture: the pad and A take the pointer (`desk_on()`), the other buttons are for him (`press()`), and after seven quiet seconds the pointer lets go again. START: menu, joke settings, joke.
- A system lasts about seven minutes (`EG` 125: one point per press in the prompt, one per five seconds of play, ten per chore). Pestering him until he blows up throws him a whole system back (`era_down()`), half full.
- `chord()`: three or more buttons within 0.17 s is one finger on everything; own lines and window per system.
- Swearing: `HRD` (fuck, shit, kanker, godverdomme and so on) most, `SCH` (about 120 from Dutch lists, no words against groups of people). `stick()` puts them behind lines.
- `streek()`: his own pranks, two per system. `filterprank()`: he turns on one of fourteen filters himself.
- `toys.h`: extra things to click per system and more DOS commands. Chess in `games2.h` is nonsense on purpose: any piece goes three squares, and `sregel()` invents a rule every other turn.
- Save marker -6. Tests: `tst story DIR`, `tst toys DIR`.
