# Sending a script to the PLAYER (esp32/C3Player), in seconds

No commit, no deploy: the script goes straight into the site's database (D1 `game-lab-db`), and the board asks every 5 s.

1. Write `esp32/C3Player/scripts/<name>.lua` (what it can do: the top of esp32/C3Player/core.h). Try it on the PC: `sim/run.cpp`.
2. With the Cloudflare connector: POST `/accounts/{account}/d1/database/{id}/query`, body `{sql, params}`:
   `INSERT INTO c3_script (chan, rev, name, src) VALUES ('launch', unixepoch(), ?1, ?2) ON CONFLICT(chan) DO UPDATE SET rev = max(rev + 1, unixepoch()), name = ?1, src = ?2`
3. `/api/c3/status` says how it went ("diag": the name, OK or the error), within half a minute.

Another app on the board? Send the PLAYER first, also without a deploy (a built app of the launcher's list):
   `INSERT INTO c3_select (chan, app, at) VALUES ('launch', 'player', unixepoch() * 1000) ON CONFLICT(chan) DO UPDATE SET app = excluded.app, at = excluded.at`
The same line switches to any other built app (`pet`, `fire`, `clock`, ...). Commit the script afterwards.
