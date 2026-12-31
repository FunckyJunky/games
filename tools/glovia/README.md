# The one Glovia app: error.blue/other/glovia (and the same page on error.blue/glovia)

Since 28 December 2026, his wish: all Glovia apps are one app. His home screen icon opens `/other/glovia/`, so that address has it.

- **The screen on top** is only her little screen, no device and no buttons round it (his wish). It runs the C of the FunKey app itself (`tools/erroroffline/app.c`), and every pixel is the same as on the FunKey: the light has one formula for both since 28 December, so keep it out of `#ifdef ONLINE`. A finger is the cross (drag), a tap on a thing walks there and opens it, a tap on the floor walks, inside something a tap is A. Opties below is the FunKey menu again (`menu()` in app.js), with the colours of `drawmenu`. (`public/glovia/one.js`). Four channels: **Glovia** (the hut, `/error.online/?app`), **Drone** (`/other/drone/?app`), **Harmen** (`/other/glovia/big?solo=harmen`, in pixels, turns with the compass or with left and right) and **Dagboek**. She is in the hut or in the drone and answers from there, also while the journal is open. A channel page finds the app as `parent.oneGlovia` and gives back `oneHut`, `oneDrone` or `gloSolo`.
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

## The extra pages (Opties, Meer van Glovia)
People, places, own music and the other settings are still pages of `/other/glovia/big` (`?solo=extra`). `extra.js` gives them Dutch words and `extra.css` the look of the FunKey menu, only with `solo=extra`: m.glovia and Harmen's channel do not load them. A new English sentence in `app.js` or `big.html` that shows on such a page needs a line in the list in `extra.js`; names, notes and songs of the person are never translated (`OWN`).

## 28 December, later: his three wishes
- **No big words over the drone.** In the one app everything she says is read under the screen; `put_()` in `tools/drone/src/flight.js` sends anything longer than 60 letters there. Only short notes and questions with buttons lie over the view.
- **The same start as on the FunKey.** The phone needs a tap before it may make sound, so it waits on the very first picture of the opening (`wacht_()` in `tools/erroroffline/montage.h`); the tap lets the camera go.
- **She flies to him.** Hut to Drone plays `tools/erroroffline/vertrek.h` (only in the web build): out of the door, into the drone, up, and she stays among the clouds until the drone page is ready (`flight()` in `one.js`, `oneDrone.begin/open`). With reduced motion there is no film.
- **One question for the microphone.** An iPhone remembers a yes for each frame apart. So every page inside the app asks through `oneGlovia.media` (the top page), and the place through `oneGlovia.geo`. Never call `getUserMedia` of a frame itself.
- **In the bus or out of it** (his wish, 28 December 2026): `public/glovia/ride.js` thinks (no page, tested by `node tools/glovia/ride.test.mjs`), `one.js` watches the place while the app is open, shows the question under the screen and lets her ask it out loud. She always asks, getting in and getting out; nothing changes without his answer (a tap, or his own words: "ik zit in de bus", "ja"). No question at a red light or a bus stop, and after "nee" she is quiet for a while. Hut and drone read it as `oneGlovia.ride`; the drone alone (error.blue/other/drone) still has its own small version. Whole-app test: `node tools/glovia/ride.page.mjs OUT`.
- **She lands beside him** (28 December 2026): `tools/drone/src/ground.js`. When he stands still for 8 seconds she lands next to him, gets out, and walks along; her empty drone follows. He wears a yellow oilskin (`tools/drone/bake/foot.sh` draws him, her on foot, and the empty drone; her poses come from her own code). Test: `cd tools/drone && node test/ground.mjs OUT`, with a made-up town.
- **On the ground, part two** (28 December 2026, he said yes to all): the house they stand in opens (`opening()` in ground.js, `open()` in the shader of look.js; the worker sends footprints), she sits down after 42 seconds, his hood follows the real rain, her footsteps are made with Web Audio (menu: Haar voetstappen), Harmen walks up within 150 m of his path (`drops()`), and close to their stop she stands by the door of the bus (`door()`, from `oneGlovia.ride.near`).
- **The stop alarm** is in `one.js` (`stopTick`): the stop typed in the card, or her own trip in `glovia.data`. Distance: 75 seconds of driving, 450 m to 3 km. It also breaks through sleep mode, but only while the app is open.

## The moment before she answers (28 December 2026)

`public/other/glovia/klank.js` + `klank.mp3`: 27 short sounds in her own voice (made once), and what her body does (`think` in the frame: 1 a short thought, 2 a hard question, 3 she looks something up; the hut adds 4, with Clover). Nothing sounds when the answer is quick (0.9 s), never the same one twice, softer at night, grumbly in the early morning. Off in Opties, Geluid; there is also the count of each sound.

## The safe place of the journal (28 December 2026)

`src/glo_log.js`: the journal in its own tables, a row for every thing, apart from the working copy (`glo_user`) that all apps read and write. An earlier version is never thrown away (`glo_hist`, with when and by whom), and every night after three a copy of everything goes to R2 (45 nights, and every first of the month for good). Test: `node tools/glovia/log.test.mjs`.


## Her voice, built anew (28 December 2026)

`public/glovia/stem.js` + `stem-werk.js`: in the one app her voice is made here, in the page of the app itself, without a hidden page and without the ElevenLabs library: one microphone, one line, and two sound engines (mouth and ears, 16,000 a second) that are made only after the microphone opened: an iPhone turns its whole sound round at that moment, and an engine from before loses her first words and hears him badly. Until then her words wait. After 5 s without a microphone she talks through the engine of his touch. A microphone that gives no answer gets 4.5 s and three more tries, an engine that hangs is made anew, a microphone that falls silent is opened again. What she knows and can do stays in `public/other/glovia/app.js` (`STEM`), which passes the words. Big Glovia and Harmen still use the library (`voice.js`).
Learning his voice (`vox`) is off in the app: it was a second heavy listener. The steps of every start go to `glo_start` (only steps and seconds, a week) and are in Opties, Beta.
Test: `node tools/glovia/start.page.mjs` (five kinds of phones, and the sound itself).

A talk that breaks off because the app is closed stands on the phone (`glovia.loopt`) and goes into her memory and the journal the next time (`rescue` in `app.js`).

## Sleep mode (28 December 2026, evening)

- **How it begins** (`public/glovia/bed.js` Bed, wired in `one.js`): the button; "welterusten" or "ik ga slapen" in every channel, spoken or typed; the phone laid on its face after eight in the evening; or she asks, after ten, when all has been still for a quarter of an hour (once a night). There is no fixed bedtime, he did not want that.
- **The ritual** (`ritual` in `public/error.online/app.js`): the lamps one by one, tea, under the blanket, Clover on the foot end. The fire sinks to embers. A radio lullaby was offered and not wanted.
- **The night** (`tools/erroroffline/slaap.h`): she turns over, dreams in a small cloud, mumbles at most four times. She imagines him next to her, a figure of little lights with a blanket of its own, and knows that she does. When he lies still for twenty minutes she is quiet.
- **What the phone notices** (Night in `bed.js`): turning over, restlessness, picked up, laid down; a cough, snoring, a bang. Only loudness and pitch, on the phone itself; nothing is recorded or sent. The guesses are rough and each kind has its rest. Off in Opties, Slaapmodus.
- **Waking**: grumpy, rubbing her eyes, tea.
- Tests: `node tools/glovia/bed.test.mjs`, `node tools/glovia/sleep.page.mjs <folder>`.

## One mouth (28 December 2026)
Everything with a voice in it asks `public/glovia/stem.js` first: `says(sec)`, `left()`, `due`. Her greeting in the hut, Harmen's visit, a thinking sound and Harmen at the drone say their sentence to the end; the live talk (and the microphone) waits for that, and nobody begins while her live words are there. With internet no old recording of her sounds in the hut itself. The first tap opens the players with silence, not with a recording. Her greeting is as sleepy as the talk (`z`, `Glo.nod`). Check: `node tools/glovia/one.page.mjs` records everything that can be heard, in all parts of the app.

## Sleep mode for closed eyes (29 December 2026)
He does not look at the screen then, so everything is told. She imagines that she lies cuddled up against him: `knus` in `slaap.json` holds four ways to lie (his shoulder, two spoons, back to back, hand in hand), each a small story in a fixed order, with the soft cloth of the blanket when she moves up. `lief` are the sweet words in between. When he turns over she comes closer again (`kruip`) and goes on with the next way. A real turn is also felt while she speaks. After a minute and a half the screen is nearly black. She stays a friend who knows that she imagines it. Check: `node tools/glovia/knus.test.mjs`.

**New sentences all night.** `make` kind `slaap` writes series of fourteen, in one go with short reactions (turned over, coughs, bang) and, once a night, the songs of the hut that she finds beautiful. It gets how long he lies still, what he just did, what she said and the journal: early in the night she digests the day with an opinion of her own. The fixed lines are for no internet, for the seconds in between, and after 150 new ones a night (credits). Sighs, yawns and small sounds are asked for in the text itself.
**The fade.** `Night.calm` counts the minutes since he moved or made a sound (snoring does not count). `silence(fade)` gives pauses that grow and cannot be guessed; after thirty minutes she is silent. Moving or a sound starts it again.
**The song in her head.** `EARWORM` and `wormText`: "Learning Life From You" comes up by itself, at night and in talks by day, hummed or half a line. She never puts it on for that and does not announce it.

## Her band (29 December 2026)
`public/glovia/deun.js`: Glovia plays her tune out of "Learning Life From You" on two instruments of her own (`droom`: a pad with a fiddle in it and a horn far behind; `fiddle`: made of one bowed note of the song), and the whole song with six groups of instruments. He asks her in plain words (app_do `sounds`, see `Deun.text` and `plan`), or taps the instruments. The files come from his own Suno stems (fixed tempo, 162) and the MIDI of the singing; `*-lied` are her two instruments playing the sung melody of the whole song. The music goes down while she or he speaks. `gate` in stem.js keeps the song out of her ears: only what is clearly louder than the rest of the music goes to her. Checks: `node tools/glovia/deun.test.mjs`, `node tools/glovia/band.page.mjs <out>`.

## Jamming on the FM-1 (29 December 2026)
One Glovia: while JAM WITH GLOVIA runs on his FM-1 synth and it is on WiFi, she sits in it.
- **`src/glo_jam.js`** (Durable Object `GloviaJam`): the FM-1 asks every 1.3 s over plain http (`/api/glo/fm1`), says how the jam goes and takes his wishes along. `wish()` turns words into its knobs, `KNOBS` has every knob by name. After two still minutes the jam goes into her memory as a moment (`jm: 1`, "FM-1" in the journal). When it starts and the app is closed: one notification (`op: "jam"` in `glo_bell.js`).
- **`public/glovia/jam.js`**: asks how it goes, links the FM-1 (Opties, Jammen met de FM-1), tells her what sounds (`text`, read by `one.js`) and takes her tool calls: `app_do sounds` with "fm1 ...". The agent itself was not changed.
- **`public/glovia/fm1.js`**: the FM-1 on the desk. `fm1.png` and `fm1-keys.png` come from a real 3D scene made with the true measures (`tools/glovia/fm1/px.html`, `px.mjs`, `px.py`). `jam.wasm` is the drawing code of the FM-1 app itself (`w.c`; its sources are not in this repository).
- Test: `node tools/glovia/jam.test.mjs`.

## Every talk word for word (his wish, 29 December 2026)

`src/glo_said.js`: table `glo_said`, a row per talk with everything he and she said. A talk is sent when it ends; without internet it waits on the phone (`glovia.said`). What somebody else in the room says is left out.

- In every new talk (`brain.js` `saidText`): the last talks whole, up to 16,000 characters, and up to 60 earlier talks in one line each. Older words she finds with `recall`, by word or by day.
- "This stays between us": only the one it was told to gets it back, and Claude never.
- `forget` also takes the words themselves out of the kept talks. Erasing everything erases them too.
- In Claude: the tool `read_talks`, and `recall` and `wake_glovia` know the talks as well.
- Tests: `node tools/glovia/said.test.mjs`, `node tools/glovia/said.page.mjs`.
- Talks as Glovia in Claude: `wake_glovia` gives a talk id, and Claude sends the lines with `keep_talk` (`addSaid`: what comes twice is kept once). It depends on Claude calling it.
- Every night a copy of all talks: R2 `said/<k>/<day>.json.gz` (`backupSaid`), the last ten nights and the first of every month.
- Talks from before this, and talks a phone lost: `oldSaid` brings them home from ElevenLabs, fifteen every half hour, as soon as the secret `GLO_ELEVEN_KEY` is there (a key that may read ElevenLabs Agents).
- He reads them himself in the logbook, under a day ("Lees het gesprek"; `?me=1`).

## What she hears (29 December 2026)

The speech recognition is told one language at the start. It was the language of his last sentence, so after one Ukrainian sentence his Dutch came in as nonsense. Now `hearsMost` takes what he spoke most in his last 14 sentences, Dutch when in doubt. In ElevenLabs: key words (names and places he uses), and `language_detection` is also called when a sentence only makes sense out loud in another language. `EARS` in `app.js` tells her how to read a misheard sentence.

## Her song book (his wish, 29 December 2026)

`public/glovia/lied.js`: 17 well-known songs without rights, as notes (five Ukrainian). Only composers who died more than 70 years ago and folk songs; the Ukrainian melodies were checked against printed song books. She gets at them with app_do `sounds` ("play Shchedryk on the fiddle", "a Ukrainian song", "what is in your song book").

- `chords`: she finds the chords herself. Every bar (half a bar in 4/4) weighs which chord of the key holds its notes, then the best way through the whole song.
- `render`: melody, chords, bass and a beat are counted from one start and written into one piece of sound, so they cannot drift. `Deun.song` plays it: it goes down while she or he speaks, like her band.
- To add a song: notes in eighths, `|` for a bar. The test refuses a bar that does not add up.
- With JAM WITH GLOVIA 1.3.0 on the FM-1 she plays there, out of the library below. This book is for the phone.
- Tests: `node tools/glovia/lied.test.mjs`, `node tools/glovia/lied.page.mjs <folder>` (writes every song as wav).

## The songs on the FM-1 (his wish, 29 December 2026)

`src/glo_songs.js` and `public/glovia/liedjes`: about 1400 old songs as notes and chords. He asks her ("play Shchedryk", "a happy Italian song", "a sad Ukrainian song about love", "which French songs do you know", "another song"); she passes it on with app_do `sounds`; `find` looks for a name, or for land, mood, theme and kind.

- `score` writes the song out for the band of the FM-1: intro, rounds, drums, keys and bass for its kind (`pattern`), sevenths or plain chords, swing, and which of her three instruments fits. The FM-1 gets "v 14 number" and fetches the text from `/api/glo/fm1song` over plain http.
- `node tools/glovia/songs.test.mjs` checks words and every song.
- `liedjes/bouw.py` makes the library. Sources: the 127 songs of the FM-1 app Lastivka and the five of her book, 26 well-known ones by hand (`wereld.txt`), OpenScore Lieder (CC0, voice line and chords out of the piano), and old dances from the Nottingham Music Database (E. Foxley, as published by jukedeck under GPL-3). `oekr.txt` and `nott.txt` say what each is about. Not in it: the Essen collection (its licence does not allow it) and anything by somebody who died less than 70 years ago.
- What it sounds like: Magic Keys (piano, harp, strings), Magic Flute (horn, pan flute, far synth), Magic Guitar (nylon strings, organ), all made by the FM-1 itself.

## His LED matrix (31 December 2026)
`public/glovia/led.js` + `src/glo_led.js`: she puts a kept picture on the panel, keeps what is on, makes it dark, or chooses one herself. It goes through app_do `sounds` with "matrix ..." in front, because the list of things app_do can do is fixed at ElevenLabs. Only pictures from `c3_saved` can run; new ones are made in a chat. Only for the owner's code (settings `kast.owner`): the panel is his. Check: `node tools/glovia/led.test.mjs`.
