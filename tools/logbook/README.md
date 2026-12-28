# Logbook (error.blue/logbook, unlisted)

The whole journal with Glovia as a ship's logbook. Not on the home menu; there is a link in Glovia, tab Data. It opens by itself when Glovia is on the same phone; from its own icon on the home screen it asks once for the number of Glovia (`/api/glo/pair`).

- `public/logbook`: one page, no build step. `app.js` has the pages (calendar, day, people, places, keeping), searching, the plain text, the differences between versions, and the leaf that turns. Days, places and people come from Glovia's own `brain.js` (raise its number here too).
- The data come from `/api/glo/log` (`src/glo_log.js`): the safe place, with every earlier version and the nightly copies.
- The calendar: how bright a light is = how much happened (`glow` in `day()`), its colour = the mood that weighed most, months further back are softer.
- Glovia is the real figure of the hut (`pop` in `tools/glovia/kijk.c`), in the clothes she wears now.
- The paper follows the hour of sunrise and sunset in Den Helder; drops on the edge when it rains there (open-meteo).
- `python3 icon.py` makes the icons, `node page.test.mjs <folder>` tries everything with a made-up life. Fonts: Bad Script and Commissioner (OFL, both with Cyrillic).
