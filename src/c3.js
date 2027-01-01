// C3 boards (ERROR-LINK, esp32/C3Link): what each board says about itself, so it can be seen from afar (by Claude in
// a chat, which can't look at the boards): its app and build, WiFi, radio channel, signal, and a line of its own.
//   POST /api/c3/status  {id, name, app, build, chan, ssid, bssid, wch, rssi, ip, up, heap, diag,
//                         inst, pct, err, fail, bad, crash, rst}   every 30 s per board, and during an install
//   GET  /api/c3/status  the boards heard from in the last day, newest first
// The WiFi's name and the router's address are kept only as a short hash: enough to see whether two boards are on
// the same WiFi, nothing more.
//
// Sending an app to a board from the page (error.blue/c3/):
//   GET  /api/c3/select  {lock: true|false, chans: {main: {app, at}, ...}}
//   POST /api/c3/select  {chan, app, code}  that board (its update channel) gets that app (one of /c3/apps.json).
//        A lock code guards it: the first send chooses it (4+ characters), every send after needs it. Kept as a salted
//        hash. Wrong codes: 8 per 15 minutes per address. Claude resets a forgotten code by raising LOCK_EPOCH.
//   GET  /c3/ch/<chan>/firmware.json  what a board reads every 20 s: the app chosen last, from the page (D1) or from
//        the repo (public/c3/ch/<chan>/firmware.json, tools/c3-fwpub.sh --select), whichever is newer; always the
//        app's current build (public/c3/apps/<app>/firmware.json), so a rebuilt app reaches every board that runs it.
const LOCK_EPOCH = 1;
const FAIL_MAX = 8, FAIL_WINDOW = 15 * 60000;

let ready = null;
function tables(env) {
  if (!ready) {
    ready = env.DB.batch([
      env.DB.prepare(`CREATE TABLE IF NOT EXISTS c3_status (id TEXT PRIMARY KEY, at INTEGER NOT NULL, data TEXT NOT NULL)`),
      env.DB.prepare(`CREATE TABLE IF NOT EXISTS c3_select (chan TEXT PRIMARY KEY, app TEXT NOT NULL, at INTEGER NOT NULL)`),
      env.DB.prepare(`CREATE TABLE IF NOT EXISTS c3_lock (k TEXT PRIMARY KEY, salt TEXT NOT NULL, hash TEXT NOT NULL, epoch INTEGER NOT NULL, at INTEGER NOT NULL)`),
      env.DB.prepare(`CREATE TABLE IF NOT EXISTS c3_script (chan TEXT PRIMARY KEY, rev INTEGER NOT NULL, name TEXT NOT NULL, src TEXT NOT NULL, state TEXT, clk INTEGER, inp TEXT, irev INTEGER, iack INTEGER)`),
      env.DB.prepare(`CREATE TABLE IF NOT EXISTS c3_progress (chan TEXT PRIMARY KEY, rev INTEGER NOT NULL, pct INTEGER NOT NULL, st INTEGER NOT NULL, at INTEGER NOT NULL)`),
      env.DB.prepare(`CREATE TABLE IF NOT EXISTS c3_fail (ip TEXT PRIMARY KEY, n INTEGER NOT NULL, at INTEGER NOT NULL)`),
    ]).catch((e) => { ready = null; throw e; });
  }
  return ready;
}
const json = (o, status = 200) => new Response(JSON.stringify(o), { status, headers: { "content-type": "application/json", "cache-control": "no-store", "access-control-allow-origin": "*" } });
const str = (v, n) => String(v ?? "").replace(/[\u0000-\u001f]/g, "").slice(0, n);
const num = (v, lo, hi) => { const x = Math.round(Number(v)); return Number.isFinite(x) ? Math.max(lo, Math.min(hi, x)) : null; };
const hexOf = (buf) => [...new Uint8Array(buf)].map((b) => b.toString(16).padStart(2, "0")).join("");
const sha = async (s) => hexOf(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(s)));
async function short(s) { return s ? (await sha("c3:" + s)).slice(0, 6) : ""; }
const CHAN_RE = /^(main|board[2-9]|launch[2-9]?)$/;
// a LAUNCHER board (esp32/C3Launcher; channel "launch"): its apps are built for the launcher's slot and have their own
// list, /c3/launch/apps.json (tools/c3-launch.sh)
// CLOUD MATRIX 3 (launch3) is an ESP32-S3: its own builds, tools/c3-launch.sh with CHIP=s3
const base = (chan) => (chan === "launch3" ? "/c3/launch-s3" : chan.startsWith("launch") ? "/c3/launch" : "/c3");

async function asset(env, url, path) {
  const r = await env.ASSETS.fetch(new Request(new URL(path, url)));
  if (!r.ok) return null;
  try { return await r.json(); } catch { return null; }
}

// what a board's channel runs now: {fw, app, sel, from}
async function resolveChan(env, url, chan) {
  const repo = await asset(env, url, `/c3/ch/${chan}/firmware.json`);
  const row = await env.DB.prepare(`SELECT app, at FROM c3_select WHERE chan = ?1`).bind(chan).first();
  const repoAt = repo ? Date.parse(repo.sel || repo.date || "") || 0 : 0;
  let app = repo && repo.app, at = repoAt, from = "repo";
  if (row && row.at > repoAt) { app = row.app; at = row.at; from = "page"; }
  if (app && /^[a-z0-9_-]{1,24}$/.test(app)) {
    const fw = await asset(env, url, `${base(chan)}/apps/${app}/firmware.json`);
    if (fw && fw.elf) return { fw: { ...fw, app, sel: new Date(at).toISOString(), from }, app, at, from };
  }
  return repo ? { fw: repo, app: repo.app || null, at: repoAt, from: "repo" } : null;
}

const SETTLE = 150000;
export async function c3Channel(request, env, url, chan) {
  if (request.method !== "GET" && request.method !== "HEAD") return json({ error: "use GET" }, 405);
  if (!/^[a-z0-9_-]{1,16}$/.test(chan)) return json({ error: "bad channel" }, 400);
  await tables(env);
  const r = await resolveChan(env, url, chan);
  if (!r) return json({ error: "nothing on this channel" }, 404);
  // A build made less than SETTLE ago: the deploy may still be on its way round the world, one place handing out the new firmware.json and
  // another the old app.bin (31 December: "SIZE", a red cross and restarts). The board just asks again; of two builds in a row it only gets the last.
  if (chan.startsWith("launch") && Date.now() - Date.parse(r.fw.date || 0) < SETTLE) return json({ error: "new build on its way" }, 503);
  return json(r.fw);
}

async function lockRow(env) {
  const row = await env.DB.prepare(`SELECT salt, hash, epoch FROM c3_lock WHERE k = 'boards'`).first();
  return row && row.epoch === LOCK_EPOCH ? row : null;
}

async function select(request, env, url) {
  const now = Date.now();
  if (request.method === "GET") {
    const chans = {};
    for (const ch of ["main", "board2", "launch", "launch2", "launch3"]) {
      const r = await resolveChan(env, url, ch);
      if (r) chans[ch] = { app: r.app, name: r.fw.name, elf: r.fw.elf, size: r.fw.size, at: r.at, from: r.from };
    }
    return json({ lock: !!(await lockRow(env)), chans });
  }
  if (request.method !== "POST") return json({ error: "use GET or POST" }, 405);
  let b = {};
  try { b = await request.json(); } catch { return json({ error: "bad json" }, 400); }
  const chan = str(b.chan, 16), app = str(b.app, 24), code = String(b.code ?? "").slice(0, 64);
  if (!CHAN_RE.test(chan)) return json({ error: "no such board" }, 400);
  const cat = await asset(env, url, base(chan) + "/apps.json");
  const entry = cat && (cat.apps || []).find((a) => a.id === app);
  if (!entry) return json({ error: "no such app" }, 400);

  const ip = (await sha("c3ip:" + (request.headers.get("CF-Connecting-IP") || "local"))).slice(0, 24);
  const f = await env.DB.prepare(`SELECT n, at FROM c3_fail WHERE ip = ?1`).bind(ip).first();
  const fails = f && now - f.at < FAIL_WINDOW ? f.n : 0;
  if (fails >= FAIL_MAX) return json({ error: "too many wrong codes: try again in 15 minutes" }, 429);

  const lock = await lockRow(env);
  let newLock = false;
  if (!lock) {
    if (code.trim().length < 4) return json({ error: "choose a lock code of 4 or more characters", needCode: true }, 400);
    const salt = hexOf(crypto.getRandomValues(new Uint8Array(16)));
    await env.DB.prepare(`INSERT INTO c3_lock (k, salt, hash, epoch, at) VALUES ('boards', ?1, ?2, ?3, ?4)
                          ON CONFLICT(k) DO UPDATE SET salt = ?1, hash = ?2, epoch = ?3, at = ?4`)
      .bind(salt, await sha(salt + ":" + code), LOCK_EPOCH, now).run();
    newLock = true;
  } else if (!code || (await sha(lock.salt + ":" + code)) !== lock.hash) {
    await env.DB.prepare(`INSERT INTO c3_fail (ip, n, at) VALUES (?1, 1, ?2)
                          ON CONFLICT(ip) DO UPDATE SET n = CASE WHEN ?2 - at < ?3 THEN n + 1 ELSE 1 END, at = ?2`)
      .bind(ip, now, FAIL_WINDOW).run();
    return json({ error: code ? "wrong lock code" : "lock code needed", needCode: true }, 403);
  }
  if (fails) await env.DB.prepare(`DELETE FROM c3_fail WHERE ip = ?1`).bind(ip).run();
  await env.DB.prepare(`INSERT INTO c3_select (chan, app, at) VALUES (?1, ?2, ?3) ON CONFLICT(chan) DO UPDATE SET app = ?2, at = ?3`)
    .bind(chan, app, now).run();
  const r = await resolveChan(env, url, chan);
  return json({ ok: true, chan, app, name: entry.name, elf: r && r.fw.elf, size: r && r.fw.size, newLock });
}

const word = (t, n) => String(t ?? "").normalize("NFD").replace(/[^A-Za-z0-9 .'-]/g, "").slice(0, n);      // it ends up in Lua: plain letters only
const AMS = new Intl.DateTimeFormat("en-GB", { timeZone: "Europe/Amsterdam", hour: "2-digit", minute: "2-digit", hourCycle: "h23" });
const minutes = (ms) => { const [h, m] = AMS.format(ms).split(":"); return h * 60 + +m; };
const train = (plan, real, live, off, to, track) => ({ at: minutes(real), late: live ? Math.max(0, Math.round((real - plan) / 60000)) : -1, off, to, track });
async function fromNs(env, code) {
  const r = await fetch("https://gateway.apiportal.ns.nl/reisinformatie-api/api/v2/departures?maxJourneys=15&station=" + code,
    { headers: { "Ocp-Apim-Subscription-Key": env.NS_API_KEY.trim(), Accept: "application/json" }, signal: AbortSignal.timeout(5000) });
  if (!r.ok) throw new Error("NS answered " + r.status);
  const iso = (t) => Date.parse(String(t).replace(/([+-]\d\d)(\d\d)$/, "$1:$2"));
  return ((await r.json()).payload?.departures || []).filter((d) => iso(d.plannedDateTime)).map((d) =>
    train(iso(d.plannedDateTime), iso(d.actualDateTime) || iso(d.plannedDateTime), true, !!d.cancelled, d.direction, d.actualTrack ?? d.plannedTrack));
}
const LIVE = `CREATE TABLE IF NOT EXISTS c3_live (chan TEXT PRIMARY KEY, what TEXT NOT NULL, at INTEGER NOT NULL, good INTEGER NOT NULL, data TEXT NOT NULL, note TEXT)`;

// What the chats are doing, for the panel: every project_update that a chat gives to Glovia (src/kast.js, only the owner's) comes here.
// st: 1 busy, 2 waits for the user, 3 done; without a state from the chat, "Klaar..." or "Done..." counts as done.
export async function c3Tell(env, project, status, state) {
  const st = { working: 1, waiting: 2, done: 3 }[state] || (/^\W*(klaar|af\b|done|finished|ready)/i.test(status) ? 3 : 1);
  await env.DB.prepare(`CREATE TABLE IF NOT EXISTS c3_work (p TEXT PRIMARY KEY, st INTEGER NOT NULL, at INTEGER NOT NULL, born INTEGER NOT NULL)`).run();
  await env.DB.prepare(`INSERT INTO c3_work VALUES (?1, ?2, ?3, ?3) ON CONFLICT(p) DO UPDATE SET st = ?2, at = ?3`).bind(str(project, 60).toLowerCase(), st, Date.now()).run();
}
async function work(env) {                                     // of the last day, in the order they came; busy for 6 hours without a word: 0, quiet
  const now = Date.now(), r = await env.DB.prepare(`SELECT p, st, at FROM (SELECT * FROM c3_work WHERE at > ?1 ORDER BY at DESC LIMIT 5) ORDER BY born, p`).bind(now - 86400000).all().catch(() => null);
  return (r?.results || []).map((w) => ({ ...w, st: w.st === 1 && now - w.at > 6 * 3600000 ? 0 : w.st }));
}
async function note(env, seen) {                                // the newest of it, for the little face: {rev, kind, wait}
  const all = await work(env);
  if (!all.length) return null;
  const top = all.reduce((a, b) => (b.at > a.at ? b : a)), rev = Math.floor(top.at / 1000), now = Date.now();
  if (String(rev) === seen) return null;
  return { rev, kind: now - top.at < 60000 || (top.st === 2 && now - top.at < 3600000) ? top.st : 0, wait: all.filter((w) => w.st === 2 && now - w.at < 3600000).length };
}
const stops = new Map();                                       // station name -> its id at Transitous
async function fromTransitous(name) {
  const ask = async (path) => {
    const r = await fetch("https://api.transitous.org/api/" + path, { headers: { "User-Agent": "error.blue-matrix/0.1 (+https://error.blue)", Accept: "application/json" }, signal: AbortSignal.timeout(8000) });
    if (!r.ok) throw new Error("Transitous " + path.split("?")[0] + " answered " + r.status + " " + (await r.text()).slice(0, 80));
    return r.json();
  };
  if (!stops.has(name)) {
    const found = (await ask("v1/geocode?type=STOP&text=" + encodeURIComponent(name))).filter((x) => x.type === "STOP" && x.id);
    const s = found.find((x) => (x.modes || []).some((q) => /RAIL|LONG_DISTANCE/.test(q))) || found[0];
    if (!s) throw new Error("Transitous does not know " + name);
    stops.set(name, s.id);
  }
  const j = await ask("v5/stoptimes?n=40&mode=RAIL&stopId=" + encodeURIComponent(stops.get(name)));
  return (j.stopTimes || []).filter((x) => x.place?.departure && /RAIL|LONG_DISTANCE|SUBURBAN/.test(x.mode || "")).map((x) => {
    const plan = Date.parse(x.place.scheduledDeparture || x.place.departure), real = Date.parse(x.place.departure);
    return train(plan, real, !!x.realTime, !!(x.cancelled || x.tripCancelled || x.place.cancelled), x.headsign, x.place.track ?? x.place.scheduledTrack);
  });
}

// Live trains in a script of the PLAYER: its line "--@departures UT Utrecht Centraal" (NS code, then the name) becomes
//   D = {{at, late, cancelled, "direction", "track"}, ...}   at: leaves then, delay included, in minutes of the day; late: minutes, -1: only the timetable is known
// From NS when the site has a key (NS_API_KEY), else from Transitous (transitous.org/api: open, no key, light non-commercial use, sources at
// transitous.org/sources). Asked at most once in two minutes, and only while a board runs such a script; when something changed the script gets a new rev, so the board fetches it again.
async function live(env, chan, row) {
  if (/^--@work$/m.test(row.src)) {                           // the projects the chats work on: W = {1, 2, 3, ...} (see c3Tell); no names, this address is open
    const data = `W = {${(await work(env)).slice(-5).map((w) => w.st).join(", ")}}`;
    const was = await env.DB.prepare(`SELECT data FROM c3_live WHERE chan = ?1 AND what = '@work'`).bind(chan).first().catch(() => null);
    if (!was || was.data !== data) {
      await env.DB.prepare(LIVE).run();
      await env.DB.prepare(`INSERT INTO c3_live VALUES (?1, '@work', ?2, ?2, ?3, 'ok') ON CONFLICT(chan) DO UPDATE SET what = '@work', at = ?2, good = ?2, data = ?3, note = 'ok'`).bind(chan, Date.now(), data).run();
      const u = await env.DB.prepare(`UPDATE c3_script SET rev = rev + 1 WHERE chan = ?1 AND rev = ?2`).bind(chan, row.rev).run();
      if (u.meta.changes) row.rev++;
    }
    row.src = row.src.replace(/^--@work$/m, () => data);
    return;
  }
  if (/^--@beat$/m.test(row.src)) {                           // where the song on the FM-1's JAMBOX is (fm1-box writes it): B = {on=, t0=, bar=, ...} N = {A = {...}, ...}
    const b = await env.DB.prepare(`SELECT data FROM c3_beat WHERE k = 'fm1'`).first().catch(() => null), data = b ? b.data : "B = {on=0} N = {}";
    const was = await env.DB.prepare(`SELECT what, data FROM c3_live WHERE chan = ?1`).bind(chan).first().catch(() => null);
    if (!was || was.what !== "@beat" || was.data !== data) {
      await env.DB.prepare(LIVE).run();
      await env.DB.prepare(`INSERT INTO c3_live VALUES (?1, '@beat', ?2, ?2, ?3, 'ok') ON CONFLICT(chan) DO UPDATE SET what = '@beat', at = ?2, good = ?2, data = ?3, note = 'ok'`).bind(chan, Date.now(), data).run();
      const u = await env.DB.prepare(`UPDATE c3_script SET rev = rev + 1 WHERE chan = ?1 AND rev = ?2`).bind(chan, row.rev).run();
      if (u.meta.changes) row.rev++;
    }
    row.src = row.src.replace(/^--@beat$/m, () => data);
    return;
  }
  const m = /^--@departures ([A-Z]{1,8}) ([A-Za-z .'-]{2,40})$/m.exec(row.src);
  if (!m) return;
  await env.DB.prepare(LIVE).run();
  const old = await env.DB.prepare(`SELECT what, at, good, data FROM c3_live WHERE chan = ?1`).bind(chan).first();
  const mine = old && old.what === m[1] ? old : null, now = Date.now();
  let data = mine ? mine.data : "D = {}";
  if (!mine || now - mine.at > 120000) {
    let good = mine ? mine.good : 0, note = "ok";
    try {
      const rows = (env.NS_API_KEY ? await fromNs(env, m[1]) : await fromTransitous(m[2])).slice(0, 15).map((d) =>
        `{${d.at}, ${d.late}, ${d.off ? "true" : "false"}, "${word(d.to, 24)}", "${word(d.track, 4)}"}`);
      if (!rows.length) note = "no trains in the answer";
      data = `D = {${rows.join(", ")}}`; good = now;
    } catch (e) { note = str(e.message, 80); if (now - good > 600000) data = "D = {}"; }   // old news is no news
    await env.DB.prepare(`INSERT INTO c3_live VALUES (?1, ?2, ?3, ?4, ?5, ?6) ON CONFLICT(chan) DO UPDATE SET what = ?2, at = ?3, good = ?4, data = ?5, note = ?6`).bind(chan, m[1], now, good, data, note).run();
    if (mine && data !== mine.data) {
      const u = await env.DB.prepare(`UPDATE c3_script SET rev = rev + 1 WHERE chan = ?1 AND rev = ?2`).bind(chan, row.rev).run();
      if (u.meta.changes) row.rev++;
    }
  }
  row.src = row.src.replace(m[0], () => data);
}

export async function handleC3(request, env, url) {
  await tables(env);
  if (url.pathname === "/api/c3/select") return select(request, env, url);
  // the PLAYER (esp32/C3Player): the Lua script of its channel, when it isn't the one it has. Written straight into the
  // table by Claude (tools/c3-script.md); the board only reads.
  if (url.pathname === "/api/c3/script" && request.method === "GET") {
    const chan = str(url.searchParams.get("chan"), 16);
    if (!CHAN_RE.test(chan)) return json({ error: "no such board" }, 400);
    const ROW = `SELECT rev, name, src, state, inp, irev, iack FROM c3_script WHERE chan = ?1`;
    let row = await env.DB.prepare(ROW).bind(chan).first();
    if (row) await live(env, chan, row);                      // a script with live trains in it: fill them in
    const st = str(url.searchParams.get("st"), 160);          // how that script went on the board: OK, or its error
    let same = row && String(row.rev) === url.searchParams.get("have");
    if (same && st && st !== row.state) await env.DB.prepare(`UPDATE c3_script SET state = ?2 WHERE chan = ?1 AND rev = ?3`).bind(chan, st, row.rev).run();
    const clk = Number(url.searchParams.get("clk"));          // the board's clock, sent with how a script went: how far it is off (ms, with the time the question took)
    if (same && st && clk > 1.7e12) await env.DB.prepare(`UPDATE c3_script SET clk = ?2 WHERE chan = ?1`).bind(chan, clk - Date.now()).run();
    const pr = await env.DB.prepare(`SELECT rev, pct, st, at FROM c3_progress WHERE chan = ?1`).bind(chan).first();
    const prog = pr && url.searchParams.has("p") && String(pr.rev) !== url.searchParams.get("p") && Date.now() - pr.at * 1000 < 900000 ? { rev: pr.rev, pct: pr.pct, st: pr.st } : null;
    const news = url.searchParams.has("n") ? await note(env, url.searchParams.get("n")) : null;
    // a script that takes input() (a game): &i= the input it has, &live=1: nothing new, then the answer waits up to 4 s for it, so a move is there at once
    const has = url.searchParams.get("i"), fresh = () => has !== null && row.irev && row.inp != null && String(row.irev) !== has;
    if (has !== null && row && row.irev && row.iack == null && String(row.irev) === has) await env.DB.prepare(`UPDATE c3_script SET iack = ?2 WHERE chan = ?1 AND irev = ?3`).bind(chan, Date.now(), row.irev).run();   // it has it, since then
    if (same && !prog && !news && has !== null && url.searchParams.get("live") === "1") {
      for (const end = Date.now() + 4000; !fresh() && Date.now() < end;) {
        await new Promise((r) => setTimeout(r, 300));
        const now = await env.DB.prepare(`SELECT rev, inp, irev FROM c3_script WHERE chan = ?1`).bind(chan).first();
        if (!now) break;
        if (now.rev !== row.rev) { row = await env.DB.prepare(ROW).bind(chan).first(); await live(env, chan, row); same = false; break; }
        row.inp = now.inp; row.irev = now.irev;
      }
    }
    const more = { ...(prog ? { prog } : {}), ...(news ? { note: news } : {}), ...(row && fresh() ? { inp: String(row.inp).slice(0, 700), irev: row.irev } : {}) };
    if ((!row || same) && (prog || news || more.irev)) return json(more);
    if (!row || same) return new Response(null, { status: 204, headers: { "cache-control": "no-store" } });
    if (url.searchParams.has("raw")) {                        // one line of json, then the script as it is: the board writes it straight into a file
      const body = new TextEncoder().encode(row.src);
      const head = new TextEncoder().encode(JSON.stringify({ rev: row.rev, name: row.name, len: body.length, ...more }) + "\n");
      const all = new Uint8Array(head.length + body.length); all.set(head); all.set(body, head.length);
      return new Response(all, { headers: { "content-type": "text/plain; charset=utf-8", "cache-control": "no-store" } });
    }
    return json({ rev: row.rev, name: row.name, src: row.src, ...more });
  }
  if (url.pathname !== "/api/c3/status") return json({ error: "not found" }, 404);
  const now = Date.now();
  if (request.method === "POST") {
    let b = {};
    try { b = await request.json(); } catch { return json({ error: "bad json" }, 400); }
    const id = str(b.id, 8).toUpperCase();
    if (!/^[0-9A-F]{4,8}$/.test(id)) return json({ error: "bad id" }, 400);
    const d = {
      id, name: str(b.name, 24), app: str(b.app, 32), build: str(b.build, 8), chan: str(b.chan, 16),
      wifi: await short(b.ssid), router: await short(b.bssid), wch: num(b.wch, 0, 14), rssi: num(b.rssi, -127, 0),
      ip: str(b.ip, 40), up: num(b.up, 0, 1e9), heap: num(b.heap, 0, 1e7), diag: str(b.diag, 240),
    };
    if (b.inst) { d.inst = str(b.inst, 32); d.pct = num(b.pct, -1, 100); }   // installing an app right now
    if (b.err) d.err = str(b.err, 48);                                        // ... and why it failed
    if (b.fail) d.fail = str(b.fail, 80);                                     // the last install that failed
    if (b.bad) d.bad = str(b.bad, 16);                                        // a build that was rolled back
    if (b.crash) d.crash = str(b.crash, 240);                                 // the last crash: app, why, where
    if (b.rst) d.rst = str(b.rst, 12);                                        // why this start happened
    await env.DB.prepare(`INSERT INTO c3_status (id, at, data) VALUES (?1, ?2, ?3) ON CONFLICT(id) DO UPDATE SET at = ?2, data = ?3`)
      .bind(id, now, JSON.stringify(d)).run();
    if (Math.random() < 0.01) await env.DB.prepare(`DELETE FROM c3_status WHERE at < ?1`).bind(now - 7 * 86400000).run();
    return json({ ok: true });
  }
  if (request.method === "GET") {
    const r = await env.DB.prepare(`SELECT at, data FROM c3_status WHERE at > ?1 ORDER BY at DESC LIMIT 20`).bind(now - 86400000).all();
    return json({ now, boards: (r.results || []).map((x) => ({ ago: Math.round((now - x.at) / 1000), ...JSON.parse(x.data) })) });
  }
  return json({ error: "use GET or POST" }, 405);
}
