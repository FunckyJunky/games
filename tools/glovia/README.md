# error.blue/glovia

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
