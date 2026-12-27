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
