# The morning paper: how today's NEWS is made

A scheduled Claude task runs this every morning at about 05:00 (Europe/Berlin) so the new paper is live on error.blue
before **06:00**. The cube (NEWS-CUBE, or ERROR-CUBE's WEB > NEWS) downloads it by itself. Follow these steps in order.
Everything happens in the games repo (github.com/FunckyJunky/games, error.blue deploys from `main` via Cloudflare).

## Settings (change these to change the paper)

- **Language:** English. Plain, friendly, clear sentences for an adult who likes games. No jargon.
- **News mix:** 18 stories, in this order of topics (the first story is the lead: the most important one of the day):
  - **2 about the war in Ukraine** (`"cat": "UKRAINE"`): the most important development of the last day first
    (diplomacy, the front, attacks, aid), then a second, different one (e.g. talks or aid when the first is an
    attack). Factual and neutral, no graphic detail; their games are about facts (places, who said what, dates),
    never about casualties.
  - **5 world** (`WORLD`), **8 Netherlands** (`NETHERLANDS`: news, society, culture, weather, money, transport).
  - **3 tech** (`TECH`): technology, AI, internet, phones, chips (ASML!), space tech, gadgets; Dutch or world.
  - **No sport.** Never a sport story (the checker refuses `SPORT`).
  At least three stories that are light or good news. Only things that happened or were reported in the **last
  24-36 hours**. Every story is its own news item: don't split one event into several stories.
  **18 is the most the cube can hold:** NEWS-CUBE saves every story's voice (mp3) and picture on its drive C: (9.9 MB),
  and during the morning download yesterday's files are still there. Don't go above 18 (the checker refuses more)
  unless the firmware first deletes yesterday's files before downloading.
- **Weather place:** Mühlenfließ, Brandenburg, Germany: `"place": {"name": "Mühlenfließ", "lat": 52.149, "lon": 12.846}`
  (the cube gets the weather itself from /api/news/weather; you only write the place).
- **Things to learn:** 3 surprising, true, checkable facts (science, nature, space, history, the human body, Dutch or
  German curiosities, how everyday things work). One may connect to a story or to today's weather.
- **Game of the day:** a brand-new little game every day (see below).

## 1. Get the repo and the tools (5 min)

```
add_repo FunckyJunky/games (access: push), then: git clone --depth 1 https://github.com/FunckyJunky/games /home/claude/games
register_repo_root (owner funckyjunky, repo games, directory /home/claude/games)
cd /home/claude/games
sh esp32/ErrorCube/sim/build-news.sh            # the cube simulator (about 30 s; needs g++ and zlib)
python3 -c "import PIL" || pip install --break-system-packages pillow
DATE=$(TZ=Europe/Berlin date +%F)                 # today's paper
```

Read the last 14 papers' names and game names so you don't repeat them:
`python3 -c "import json;[print(x['date'],x['game'],'|',x['hello']) for x in json.load(open('public/news/days/index.json'))[:14]]"`

## 2. Find today's news (15-20 min)

18 stories is a lot to find before 06:00: search and fetch in parallel (several searches at once, or helpers for
Ukraine, world, the Netherlands and tech at the same time), and start writing while the last checks come in.

- Netherlands: WebFetch `https://nltimes.nl/` (it lists headlines with times) and `https://www.dutchnews.nl/`; search
  for details of the stories you pick.
- World: WebFetch `https://www.aljazeera.com/news/`, WebSearch (Reuters, BBC, RTÉ, AP, Euronews...). Some sites are
  blocked (apnews.com, theguardian.com): use search results instead.
- Ukraine: WebSearch "Ukraine war news <date>" (Kyiv Independent, Kyiv Post, Al Jazeera, Reuters, BBC); numbers (drones,
  attacks) only when two sources agree.
- Tech: nltimes.nl (Tech / Business tags), tweakers.net, The Verge, Ars Technica, Techmeme, WebSearch "tech news <date>".
- For each story get at least the basic facts from one solid source; check numbers you use in a game against a
  second source when you can. If sources disagree on a number, don't build a game on it.
- Pick a good mix: not 6 heavy stories. Avoid gore and graphic detail; be neutral on politics (what happened, who
  said what; no opinions).

## 3. Write the paper: `public/news/days/DATE.json`

Write everything in your own words (never copy sentences from articles). Use `public/news/days/2026-11-30.json` as the
example. The fields:

```json
{
  "v": 1, "date": "DATE", "made": "DATET05:40+01:00", "lang": "en",
  "place": {"name": "Mühlenfließ", "lat": 52.149, "lon": 12.846},
  "hello": "one line about today, at most 2 lines of 28 letters",
  "news": [ {
      "id": "short-id", "cat": "UKRAINE | WORLD | NETHERLANDS | TECH (exactly the mix above; never SPORT)",
      "icon": "see the list below",
      "teaser": "makes you want to play, without giving the answer away (max 3 lines of 28)",
      "headline": "max 3 lines of 21 letters, plain letters",
      "summary": "3-5 sentences: what happened, why it matters (max 16 lines of 27 letters). The first 2 sentences are typed out in the newsreel: make them the key facts, short. The cube reads headline + summary aloud: write it to be spoken (no abbreviations it can't say)",
      "source": "NL Times, Reuters (max 28 letters)",
      "game": { ... one of the 6 kinds below ... }
  } ],
  "learn": [ { "id": "...", "cat": "LEARN", "icon": "...", "title": "...", "teaser": "...", "fact": "...", "game": {...} } ],
  "game": { "name": "Fog Landing", "icon": "plane", "how": "max 3 lines of 28", "file": "/news/days/DATE.js" }
}
```

**Icons** (drawn by the app): globe flag nl money chart vote science space rocket health sport climate leaf tech chip
train car house building people music food animal book energy bolt law ship plane fire water peace ice snow game question.
`nl` is a waving Dutch flag.

**The 6 kinds of story game** (use at least 5 different kinds for the 18 stories, no kind more than 5 times; the answer
must come from the story):

| type | data | the player |
|---|---|---|
| `quiz` | `q`, `options` (2-4, each max 25 letters), `answer` (index) | taps the right answer |
| `truefalse` | `statements`: 2-5 of `{s, t: true/false, why?}` (s max 6 lines of 22; why max 3 lines of 28) | swipes / tilts / - + |
| `guess` | `q`, `min`, `max`, `answer`, `unit`, `step`? `decimals`? `log`? (for huge ranges, min > 0) | slides to a number |
| `order` | `q`, `items` 3-5 in the RIGHT order (each max 22 letters) | taps them in order (shown shuffled) |
| `scramble` | `q` (the hint), `word` (4-10 letters A-Z) | spells the word from shuffled tiles |
| `catch` | `q` (max 2 lines), `good` 4-10 words, `bad` 3-10 words (each max 14 letters), `secs` 15-30 | tilts a basket to catch the good words |

Then also:
- copy it: `cp public/news/days/DATE.json public/news/today.json`
- add today at the top of `public/news/days/index.json`: `{"date", "hello", "game", "news": [headlines]}`

## 3b. Pictures for the headlines (newspaper halftone): `python3 tools/news-pics.py DATE`

Every story (and the game) gets a 440 x 150 picture, printed as a halftone like an old paper. For each one, either:
- a **map**: add `"map": {"focus": ["ESP"], "mark": [[40.42, -3.70, "Madrid"]]}` to the story (ISO-3 country codes to
  shade, places to mark; Natural Earth, public domain). Best for anything that happens in a place.
- or a **drawing**: `public/news/days/DATE/art/<id>.svg` (viewBox `0 0 440 150`, black outlines, grey fills for tones,
  white = paper; `art/game.svg` for the game). Simple and bold: things, places, symbols, a scene.

**Never** use photos or images from the news or the web, and **never draw real people** (no faces, no politicians,
no athletes): draw places, buildings, objects, symbols, animals, maps. Then run the tool: it writes
`public/news/days/DATE/<id>.pic` (+ a .png to look at) and adds `"pic"` to the stories in DATE.json and today.json.
Look at the PNGs (Read them); a story without a picture still works (the app draws its icon).

**The front page** shows the first news story big (with its picture), then all the others in two columns, and a bar
of topics (each story's `cat`; LEARN for the things to learn). So: put the most important story first, and use the
same `cat` for stories of the same topic.

## 4. Make today's game: `public/news/days/DATE.js`

A new, fun, *finished-feeling* mini game for the cube's 480 x 480 touch screen, different from the last 14 days
(different idea, not just new colours). Nice when it fits today's news, weather or season. 1-4 minutes per round,
getting harder, with an end (lives or a timer). The cube can tilt (best controls: tilt to steer) and be tapped.

Rules (the checker tests them):
- **ES5 only** (Duktape): `var` and `function`, no let/const/arrow functions/template strings/classes/for-of/`**`.
- One object: `var GAME = (function () { ...; return { name, how, over: false, score: 0, init, update, draw, touch?, swipe?, key? }; })();`
  - `init()` starts a round (reset everything, also `this.over = false; this.score = 0`), `update(dt)` (dt in ms),
    `draw()` draws the whole screen every frame, `touch(type, x, y)` ('down' 'move' 'up' 'tap'), `swipe(dir)`,
    `key(k)` ('prev' = -, 'next' = +, 'ok' = hold +).
  - When the round ends: `this.over = true; this.score = <points>`. The paper shows GAME OVER and the best score.
- The drawing API is in `public/cube/apps/README.md`: `cls rect frame line thick circ ring pset fade text textw box
  button bar`, 3D lines `cam3 xf3 line3 proj3`, `tilt()` ([x right, y down, z] in g; standing upright ~[0, 1, 0]),
  `gyro() tone(hz, ms, vol) beep(name) ms() clock()`. Colours are numbers `0xRRGGBB`. Text: size 1 (15 x 32 per letter,
  all letters), 2 (20 x 42, plain A-Z/digits), 3 (60 x 96, digits only).
- Never call `exit fps save load stayAwake` (they belong to the paper). Keep the **top-left corner (0-76 px)** free: the
  paper's quit button is there. Keep drawing under ~300 calls a frame (Duktape is small). The screen has round corners
  (radius ~56 px): keep important things 30 px from the edges, and out of the corners (the check's screenshots
  show them black).
- Example: `public/news/days/2026-11-30.js` (Fog Landing).

## 5. Check it: `python3 tools/news-check.py DATE`

It checks every field and text length, the game's ES5, then runs the real NEWS app in the cube simulator on your paper
(every story's game, today's game played for a minute) and fails on any JavaScript error. **It must say OK.**
It also tests the cube's morning download (everything must end up on the cube, so it works all day without WiFi)
and then the same day without WiFi.
Then **look at `/tmp/news-check/sheet.png`** (Read it): the front page (also scrolled and per topic), the weather,
each story with its picture, the game, and the pages without WiFi. Fix anything that
looks wrong (overlaps, an empty or broken-looking game, text cut off) and run the check again.

## 6. Publish (before 06:00)

```
git add public/news && git commit -m "NEWS DATE: <hello>"     (end with the attribution lines you were given)
git fetch --depth=50 origin main && git rebase origin/main    (others push to this repo too; only public/news is yours)
git -c push.negotiate=true push origin HEAD:main
gh api repos/FunckyJunky/games/commits/$(git rev-parse HEAD)/check-runs --jq '.check_runs[] | [.name, .status, .conclusion] | @tsv'
```

Wait for the Cloudflare check to be `completed success` (poll every 30 s, up to 10 min). Then WebFetch
`https://error.blue/news/today.json?t=<anything new>` and confirm it shows today's date.

## If something goes wrong

- **Never leave the cube without a paper.** A smaller paper (4 stories, 1 thing to learn) is better than none.
- The game won't pass the check after 3 tries: copy the newest earlier game file to `DATE.js`, use its name and how,
  and say so in your final message.
- The repo can't be reached or the push fails: try again once; then report exactly what failed.
- Only change files in `public/news/`. Never change the app (public/cube/apps/news.js), the firmware or anything else
  unless the person asked for it.

## At the end

Finish with a short message: the date, the 18 headlines, the 3 things to learn, the game's name, whether it's live on
error.blue (and the Cloudflare result).
