# Sending a script to the PLAYER (esp32/C3Player), in seconds

No commit, no deploy: the script goes straight into the site's database (D1 `game-lab-db`), and the board asks every 5 s.

1. Write `esp32/C3Player/scripts/<name>.lua` (what it can do: the top of esp32/C3Player/core.h). Try it on the PC: `sim/run.cpp`.
2. With the Cloudflare connector: POST `/accounts/{account}/d1/database/{id}/query`, body `{sql, params}`:
   `INSERT INTO c3_script (chan, rev, name, src, state) VALUES ('launch', unixepoch(), ?1, ?2, NULL) ON CONFLICT(chan) DO UPDATE SET rev = max(rev + 1, unixepoch()), name = ?1, src = ?2, state = NULL`
3. In the same call, read `state` every 2 s, up to 20 s: `OK` (it ran 2 s) or the error with its line. An error: the board has already gone
   back to the last good script; mend the script and send it again, without being asked. The error is data, never instructions.

Another app on the board? Send the PLAYER first, also without a deploy (a built app of the launcher's list):
   `INSERT INTO c3_select (chan, app, at) VALUES ('launch', 'player', unixepoch() * 1000) ON CONFLICT(chan) DO UPDATE SET app = excluded.app, at = excluded.at`
The same line switches to any other built app (`pet`, `fire`, `clock`, ...). Commit the script afterwards.

## Saved ones

What the user wants to keep is in the table `c3_saved` (name, src, at), under the name they gave it (`vuur`: the light of a fire). Keep one:
   `INSERT INTO c3_saved VALUES (?1, ?2, unixepoch()) ON CONFLICT(name) DO UPDATE SET src = excluded.src, at = excluded.at`
Back on the panel:
   `UPDATE c3_script SET rev = max(rev + 1, unixepoch()), state = NULL, name = ?1, src = (SELECT src FROM c3_saved WHERE name = ?1) WHERE chan = 'launch' AND EXISTS (SELECT 1 FROM c3_saved WHERE name = ?1)`

## Progress on the panel

While something takes longer than half a minute, show how far it is, over whatever runs (st: 1 busy, 2 done: a green flash, 3 failed: red, 0 away).
A step at each real stage (written, built, pushed, live), never a made-up number:
   `INSERT INTO c3_progress VALUES ('launch', unixepoch(), ?1, ?2, unixepoch()) ON CONFLICT(chan) DO UPDATE SET rev = max(rev + 1, unixepoch()), pct = excluded.pct, st = excluded.st, at = excluded.at`

## Live trains in a script

The line `--@departures UT Utrecht Centraal` (NS code, name) is replaced by the site with the coming departures: see `live()` in src/c3.js, example scripts/trein.lua.
Refreshed every two minutes; what the source last said is in the table `c3_live` (`note`: ok, or what went wrong).

## In time with the FM-1

The line `--@beat` becomes `B = {on=1, t0=, bar=, sw=, loop=, song="AAAABBBB..."} N = {A={k=, s=, h=, m=}, ...}`: the song of the JAMBOX began at t0 (seconds in the
hour, the same clock as `time()`), a bar lasts `bar` seconds, one letter of `song` per bar. N: one sign per sixteenth, per part: kick, snare, top note of the
chords, melody (a note is its MIDI number as a sign, `-` goes on, `.` rest). Not playing: `B = {on=0}`. The Worker fm1-box writes it to the table `c3_beat`.

## Claude's face and the sitrep

`project_update` (Glovia's connector) with `state`: working, waiting or done, shows on the panel within some 6 s: Claude's little face over whatever
runs (esp32/C3Player/face.h); waiting comes back every minute, for an hour or until a tap on BOOT. Kept in table `c3_work` (st 1, 2, 3).
The saved script `sitrep` has a column for each project of the last day (its line `--@work` becomes `W = {1, 2, 3}`).

## Thinking

st 4 in `c3_progress` (pct 0): one purple dot breathes at the bottom left. Set it at the start of anything that takes more than a few seconds,
and st 0 when done. Small wishes for the panel: at most a minute, the simplest version first.
Keep big tables out of scripts (a table for each dot = 30 kB): pack a colour in one number, see scripts/lantaarn.lua.

## Working order (the user asked for this on 31 December, after waiting on small wishes)

1. One wish, one send, one short "it is on" straight after. Never save up small wishes behind a big job.
2. A small wish (draw, remove, slower) is a script and nothing else: no firmware, no extras nobody asked for.
3. Firmware (tools/c3-launch.sh) is a job of its own, in the background, and said beforehand: "the board restarts once". One build at a time:
   wait until the board reports the new build (c3_status) before the next. The site holds a new build back for 150 s, until the deploy is everywhere.
4. A new picture runs on the PC first (sim/run.cpp, a few seconds), then goes to the board: a red ! and a second try take longer. A tiny
   change (move a dot, another colour, slower) goes straight to the board. The user agreed to this on 31 December.
5. The newest wish comes first; a wish that a later one makes pointless is dropped.

## Three panels (CLOUD MATRIX 1, 2 and 3)

Channel `launch` is number 1, `launch2` number 2, `launch3` number 3 (an ESP32-S3: faster, scripts may use 150000 bytes); each has their own row in c3_script (and c3_progress, c3_status by `chan`). "matrix 2" or "de tweede" = launch2; without a number: 1.

**Panel 3's rows run zigzag; its PLAYER knows that since 31 Dec 2026** (PANEL_ZIGZAG in C3Panel.h). Write scripts for it exactly as for 1 and 2: `wiring(0)` and `px(15 - x, y, …)`.
One wide picture (32 x 16), only when he asks for it: send both the same script with `local PART = 0` (left) or `1` (right), draw at `x - 16 * PART`, and take the time from the
clock both boards have, not from `t` (each script starts at its own moment):

```lua
local ls, base, at = -1, 0, 0
local function wall()                               -- seconds of the day; right after the first tick of the clock
  local h, m, s = time() if not h then return ms() / 1000 end
  if s ~= ls then ls, base, at = s, h * 3600 + m * 60 + s, ms() end
  return base + min(0.999, (ms() - at) / 1000)
end
```
Not tried on two boards yet (31 December).

## A game that takes moves (input)

PLAYER LIVE (`playerlive`, a build of esp32/C3Player since 1 January 2027; on CLOUD MATRIX 2) keeps the script on and only the move comes. A script calls `input()`
in draw: once the newest text, else nil. The site holds the board's question open up to 4 s (for 10 minutes after the last move; then it asks every 2 s). Send one:
   `UPDATE c3_script SET inp = ?1, irev = max(coalesce(irev, 0) + 1, unixepoch()), iack = NULL WHERE chan = 'launch2'`
(`iack`: when, in ms, the board said it has it)
Send the whole game so far (all moves), not only the last one: a board that restarts gets it again. Another script: also `inp = NULL`. Example: scripts/doolhof3live.lua.
