# The Sand-Man (zandman) for the FunKey S

The whole story by E. T. A. Hoffmann (Bealby's English translation), narrated, in 23 chapters: about 85 minutes, 40 moments to play, free walking,
"real or imagined". It runs the same script as the browser game; everything is drawn by the processor.

- `main.c` screen, buttons, saves, lid, trailer, words on the picture. `menu.h` home screen, pause, save slots, chapters, settings.
- `r3d.h` the picture: rooms with baked light (3 lamps mixed per frame), people (11 bones, painted faces), halos, floor that mirrors, tone and palette.
- `book.h` the director: commands of the script, camera, people, waits. The clock is the voice. `poses.h`, `chalk.h`, `tcap.h` are generated tables.
- `audio.h` mixer: voice, two musics, four loops, seven effects, all mp3 (22050 Hz mono) read from the card while they play.
- `s4.txt` chapter 4 (written for this version), `home.txt` the living pictures behind the home screen.
- `test.h` test build only: `tst sheet <ch>`, `time <ch>`, `robot <a> <b> <-1|1>`, `ui '<keys>'`, `mix <ch> <seg> <t> <s> <file>`, `thumbs ..`.

`data/` is not in git (40 MB): it is inside the OPK (`unsquashfs zandman.opk`, folder data). It was made by `pack.py` (places, tiles, lighter
figures), `story.py` (chapters), `audio.py`, `fonts.py` from the browser game's sources (`BOOK=` folder: skill story-to-game, assets/example/book).

Build: `./build.sh pc` or `./build.sh` (needs the environment of ../funkey-daily/setup-env.sh). `ZDIR=` data folder, `ZSAVE=` save folder.
Saves: /mnt/FunKey/.zandman/ (auto.txt, save1-3.txt + .pic, set.txt). When a frame takes more than 58 ms the picture is drawn at 200 or 160 lines.

Test the real program too, not only `tst`: unpack the OPK and run `ZSAVE=/tmp/z ZSHOT=/tmp/z/s ZKEYS="10:P 90:P 95:q" qemu-arm-static -L /opt/armroot ./zandman` with an empty save folder (first start = film). 1.0 crashed there on the FunKey: GCC 10 wrote `vst1.64 {d22}, [r3], r3` in pl_mpeg.h; `-fno-auto-inc-dec` prevents it and build.sh checks for it.

Music: the theme is two files, `m_theme` (instruments) and `m_vox` (singing). `music_step` in menu.h opens the singing only when nobody speaks and the story waits (or on the home screen), at the start of a sung line (`SUNG`). After 18 s without buttons the theme comes by itself. `m_calm` plays in the pause menu and settings. `s_pen` gets no loudnorm and rests after 2.6 s. The stems are made from the song with two separation models (audio.py reads them from /tmp/calm; they are also in the OPK).

Cello versions: `music/notes.py` reads the notes from the theme, the walking piece and the doll piece (basic-pitch), `music/cello.py` plays them two or three octaves lower on real cello and double bass samples (VSCO 2 CE, CC0) with the same timing. `set_cel` (Settings, Played on) chooses; `alt()` in audio.h maps the names. The home screen and the end keep the music box.


Opening (`open_start`, `open_step` in menu.h), at every start: logo, through the hourglass into the silent film `data/open.mpg` (240x240, filmed from the website by `opening.py`, then mpeg1 900k), and back into the eye, which is the logo of the home screen. Any button skips it. If it ever goes wrong, the next start skips it (`seen` bit 4). Subtitles are at the top; START folds them into a sign in the upper left corner.
