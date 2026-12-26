# error.offline

A morning in a little hut by the sea near Den Helder, for the FunKey S: new every day, no internet needed. Glovia runs after the yellow marker; fifteen things in the hut open:
paper, stars, letter, podcasts from the card, song, radio play, the morning talk (seven questions, a card of your day), diary, time machine, documentary, puzzles, secret
cabinet, sound walk, radio show with Harmen, pin board. Made in the chat "FunKey daily" (26 December 2026); Oleksiy's wishes are in this file and in DAILY.md.

- Engine: `app.c` (hut, chase, things), `vraag.h` + `vraag_words.h` (morning talk), `montage.h` (camera into and out of the hut, ten gags, ten goodbyes, sky by hour and weather), `kit.h` `base.h` (paint box), `fm.h` (maths, the device's own is broken), `audio.h` (mp3 mixer on minimp3, CC0), `main.c` (SDL, buttons, card, lid, podcasts).
- The day: `day/`, `art/diary.h`, `art/treasure.h`; made with `pipe/`; recipe and rules in **DAILY.md**; earlier days in `art/old/`, subjects in `art/days.md`.
- Sound is not in the repository: it is inside the OPK (public/funkey/opk/erroroffline.opk: day.bin, tracks.json and mp3 files).
- Buttons: D-pad marker, A open, B back, MENU options, START song on/off, X a trick, Y wave. Card: `/mnt/FunKey/.erroroffline/save.txt` and `glovia.tsv` (what he told her: day and time, question, answer; error.sync brings it to big Glovia).
- Wishes to keep: A only works when she is there; she reads aloud and comments; in the time machine A stops the voice while music and picture go on, right = next part; the odd way into the show is seen once a day, after that the show goes on where it was;
  the song plays on in the hut, and while somebody talks its singing fades and its music stays; she knows the hour, the weather and how long you were away.
- One thing plays on in the hut at a time (`prog.h`): the morning song (goes round until he switches it off), a podcast or the radio (after the show an endless mix). START pauses. It waits or gets softer while somebody talks. Sliders: Opties > Geluid > Volume, and in the podcast and the song themselves.
- A hundred questions (`assets/vragen.json`, `vraag2.h`), picked by the time of day; X shows a QR (`qr.h`) with today's answers, public/funkey/a/ reads it and puts them in his own Glovia through the same door as error.sync (only when he taps, answers only after the # of the link).
- The paper: sometimes she reads it on the sofa or by the fire (`hut2.h`). Radio play: down = zoom out to the fire, down again = the room, and she stays there. Documentary: starts by itself, she turns the pages, closes the book and puts it back.
- `pipe/vq.py` makes the voices of the questions and the radio talk again, only after a change in their words.
- Tests: `build/tst checks|bench|play N|shots DIR` with `EO_DATA=build/data`. `EO_TIME=0:21:30` sets day offset and time, `EO_KEYS="3:A 5:B"` presses buttons (PC build).
- Font: Jersey 10 (OFL). minimp3 (CC0). Vocal splitter UVR MDX-Net Voc FT is downloaded by `pipe/stems.py`.
- **His answers go to Glovia** (error.blue/other/glovia) by themselves: error.sync 2.1 reads `glovia.tsv` on the card after every sync and sends it to `/api/glo/funkey` (`src/glo_funkey.js`), which puts it in her log and journal. Everything of a day has to be in that one file (day and time, TAB, question, TAB, answer): moments are numbered per app and day, so a second file would write over the first. Until version 2026.12.26.3 it was `antwoorden.csv`; the app renames that one to `.oud`.
- **error.online** (error.blue/error.online, not in any list): the same hut on his iPhone, a FunKey S with buttons on the screen. `live.h` (only with -DONLINE), `state.h` (what is kept, shared with main.c), `pipe/online.sh`, page in `public/error.online/`
  (`app.js` the machine, `opk.js` reads the sound out of the OPK, `stand.js` puts FunKey and phone together), server `src/online.js`. The real Glovia talks from a hidden m.glovia page (`window.gloHut`, `MINI.hut` in her app.js) with her own voice, memory, camera and journal.
  Wishes: a fresh radio show, documentary or story only when he opens it and the last one is an hour old; Harmen comes by now and then (also as a message on the phone); camera, microphone and place only when used; no mailbox.
- The FunKey writes how the hut stands as a `#stand` line in `glovia.tsv` when you leave; error.sync brings it, `/api/glo/hut` merges it. Taking the merged save back to the card (`{by: "funkey"}` -> `save` -> `.erroroffline/save.txt`) needs error.sync 2.2.
