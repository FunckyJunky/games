# All of Us (FunKey S)

You steer a whole flock of starlings as one body. C, SDL 1.2, 240x240, no GPU. `bash build.sh` (quick = PC test build only); needs `../funkey-daily/setup-env.sh`.

- `flock.h` the birds: a thin sheet that turns, twists and trails its own path; A ball, B wide, letters, lines, places to sit. `view.h` paper, sky, sea mirror, sun beams. `props.h` all things drawn by hand, 30 secrets. `game.h` the evenings (one `stepN` each) and the guide. `scene.h` how each evening looks, and the scenes between. `trailer.h`, `menus.h`, `audio.h`.
- Voices: `lines.txt` -> ElevenLabs v4 -> `mkvoice.py takes.json transcripts.json` -> `voices.bin`, `voices.h` (IMA ADPCM, 16 kHz).
- Tests (`/tmp/allofus-build/tst`, also `tst.funkey` under qemu): `bot [noise]` plays only by the guide on the screen, `resume` from every checkpoint, `mess`, `fuzz`, `secrets DIR`, `menus DIR`, `trailer`, `savetest`, `mix`, `bench`. TC_SHOTS + TC_EVERY write pictures, TC_DIR is the save folder.
