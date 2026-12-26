# error.offline

A morning in a little hut by the sea near Den Helder, for the FunKey S: new every day, no internet needed. Glovia runs after the yellow marker; fifteen things in the hut open:
paper, stars, letter, podcasts from the card, song, radio play, the morning talk (seven questions, a card of your day), diary, time machine, documentary, puzzles, secret
cabinet, sound walk, radio show with Harmen, pin board. Made in the chat "FunKey daily" (26 December 2026); Oleksiy's wishes are in this file and in DAILY.md.

- Engine: `app.c` (hut, chase, things), `vraag.h` + `vraag_words.h` (morning talk), `montage.h` (camera into and out of the hut, ten gags, ten goodbyes, sky by hour and weather), `kit.h` `base.h` (paint box), `fm.h` (maths, the device's own is broken), `audio.h` (mp3 mixer on minimp3, CC0), `main.c` (SDL, buttons, card, lid, podcasts).
- The day: `day/`, `art/diary.h`, `art/treasure.h`; made with `pipe/`; recipe and rules in **DAILY.md**; earlier days in `art/old/`, subjects in `art/days.md`.
- Sound is not in the repository: it is inside the OPK (public/funkey/opk/erroroffline.opk: day.bin, tracks.json and mp3 files).
- Buttons: D-pad marker, A open, B back, MENU options, START song on/off, X a trick, Y wave. Card: `/mnt/FunKey/.erroroffline/save.txt` and `antwoorden.csv` (his answers, one line a day).
- Wishes to keep: A only works when she is there; she reads aloud and comments; in the time machine A stops the voice while music and picture go on, right = next part; the odd way into the show is seen once a day, after that the show goes on where it was;
  the song plays on in the hut, and while somebody talks its singing fades and its music stays; she knows the hour, the weather and how long you were away.
- Tests: `build/tst checks|bench|play N|shots DIR` with `EO_DATA=build/data`. `EO_TIME=0:21:30` sets day offset and time, `EO_KEYS="3:A 5:B"` presses buttons (PC build).
- Font: Jersey 10 (OFL). minimp3 (CC0). Vocal splitter UVR MDX-Net Voc FT is downloaded by `pipe/stems.py`.
- **His answers go to Glovia** (error.blue/other/glovia) by themselves: error.sync 2.1 reads `antwoorden.csv` after every sync and sends it to `/api/glo/funkey` (`src/glo_funkey.js`), which puts it in her log and journal. Keep it readable for that: the first line has the names; `datum` (2026-12-26) first, `tijd` (09:05) if you have it, then either `vraag,antwoord` with one line for each answered question (best for many questions: whole question, whole answer, in quotes when there is a comma in it) or one column for each question. When the columns change, start a new file or write `FunKey/.erroroffline/glovia.tsv` instead: `2026-12-26 09:05` TAB question TAB answer. Any other FunKey app may write such a `glovia.tsv` in its own folder too. Add lines, never save files or personal codes.
