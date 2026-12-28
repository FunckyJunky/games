# error.blue/glovia

The main screen and the settings of Glovia on the FunKey S, for his phone (asked 28 December 2026). In Dutch, unlisted, private data only with the code of his own Glovia.

- `public/glovia/`: the page. **Nu** (is she up to date, last sync, the new day, the film, her answers, a clip in the making), **Uiterlijk** (hair and clothes, she tries them on), **Instellingen** (the same as Opties on the FunKey).
- `kijk.c` -> `kijk.wasm` (`build.sh`): her real hut, drawn by the same C as on the FunKey, from his own save; no font, sound or texts in it.
- `src/glo_app.js`: `/api/glo/app`. A setting goes into the hut's save with a mark `wo`; error.sync takes it to the FunKey at the next sync. The save with the highest mark has the settings (`public/error.online/stand.js`), the FunKey sends the mark back (`state.h`), after that the newest one counts.
- "Up to date" means: he synced after the newest version came out. The page cannot see which version is really on the card.
- "In de maak" shows what a chat told Glovia with `project_update`: project "error.offline" for the day, a project with "clip" in its name for a music clip (three days).
