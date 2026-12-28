# The one Glovia app: error.blue/other/glovia (and the same page on error.blue/glovia)

Since 28 December 2026, his wish: all Glovia apps are one app. His home screen icon opens `/other/glovia/`, so that address has it.

- **The screen on top** is the screen of the FunKey S, with its buttons (`public/glovia/one.js`). Four channels: **Glovia** (the hut, `/error.online/?app`), **Drone** (`/other/drone/?app`), **Harmen** (`/other/glovia/big?solo=harmen`, in pixels, turns with the compass or with left and right) and **Dagboek**. She is in the hut or in the drone and answers from there, also while the journal is open. A channel page finds the app as `parent.oneGlovia` and gives back `oneHut`, `oneDrone` or `gloSolo`.
- **Below it** everything else (`public/glovia/app.js`): writing and talking, Nu, Media, Data, Kleren, Opties. `public/other/glovia/index.html` is a copy of `public/glovia/index.html`: run `one.sh` after a change.
- **Only Glovia and Harmen are left**; Barnaby and HJ-3 are gone, and her body is the pixel one of the FunKey. The big page is `public/other/glovia/big.html` (address `/other/glovia/big`): still the engine of m.glovia (her voice, memory, tools), of Harmen's channel, and of the pages people, places, music and settings (`?solo=extra&v=setupv`). The bought dolls and the old cabin are not shown in the app any more, their files are still there.
- **Media**: one list by day. "Mee" off = `nie`, thrown away = `wis`, two lines in the hut's save with the hash of the name (`leven.h` `mhash`, `#13` = the radio show), marked with `wo` like the settings. The FunKey skips them from the first OPK that is built with this code; the sound itself is still inside the OPK. Songs of the afternoon, evening and night and podcasts are only on the phone.
- **Slaapmodus** (`public/error.online/slaap.js`, lines in `slaap.json`): the moon button, or "welterusten". She lies by the fire with her eyes closed and pretends that he is next to her; he does the same in his own bed, and both know it. No microphone, only her: more than three hundred small sentences, ten new ones a night out of the journal (`make` kind `slaap`), a few half-remembered words of their songs. She gets sleepier (`sleepy`, `silence`) but never falls asleep. One tap wakes. A line that was spoken once stays on the phone (cache `glovia.slaap`). Cosy as an old friend: no kissing, nothing physical but lying warm, never that he only needs her.
- `eo.wasm` needs `rkies` and `wegin` (live.h): build it from main.

## The older notes, still true for the parts below

The companion app of Glovia on the FunKey S (his words), and the place for the one journal of all Glovias.

The main screen and the settings of Glovia on the FunKey S, for his phone (asked 28 December 2026). In Dutch, unlisted, private data only with the code of his own Glovia.

- `public/glovia/`: the page. **Nu** (is she up to date, last sync, the new day, the film, her answers, a clip in the making), **Uiterlijk** (hair and clothes, she tries them on), **Instellingen** (the same as Opties on the FunKey).
- `kijk.c` -> `public/error.online/kijk.wasm` (`build.sh`, run every day by `pipe/online.sh`): the preview on top. His wish: identical to the OPK, but a preview, not the game: the screen of the FunKey letter for letter, from his last synced save, without sound or buttons. `font.h` are the first 4928 bytes of day.bin.
- `src/glo_app.js`: `/api/glo/app`. A setting goes into the hut's save with a mark `wo`; error.sync takes it to the FunKey at the next sync. The save with the highest mark has the settings (`public/error.online/stand.js`), the FunKey sends the mark back (`state.h`), after that the newest one counts.
- "Up to date" means: he synced after the newest version came out. The page cannot see which version is really on the card.
- "In de maak" shows what a chat told Glovia with `project_update`: project "error.offline" for the day, a project with "clip" in its name for a music clip (three days).
- **Dagboek**: Dagen = the one journal (`/api/glo/data`, read with `public/other/glovia/brain.js`), each line with where it came from (FunKey, hut on the phone, m.glovia, Claude, photo, place, big Glovia) and how it came in (`via` cable or sound). Syncs = `/api/glo/synclog` (`src/glo_sync.js`): every sync since 28 December 2026, older ones worked out from the moments.
- **Luister naar je FunKey**: `mic.js` -> `oor.js` (worker) -> `oor.wasm` (`oor.c`, `oor.sh`) hears the sound link of `tools/erroroffline/toon.h`; what was heard goes to `/api/glo/funkey` with `by: "geluid"`, the same door as error.sync, so nothing comes in twice. Without internet it waits on the phone.
- **Ontwikkelaar** (under Instellingen): the settings of the sound link (they travel to the FunKey by cable), how sensitive this phone listens, technical numbers, the save and the last packet as text.
