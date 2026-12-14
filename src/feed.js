// FEED (error.blue/feed): a user name + PIN, and that user's taste profile, so the feed
// learns the same on the phone and the laptop.
//
//   POST /api/feed/login {name, pin}                  -> {name, new, updated, profile}
//        a name nobody has yet is claimed with that PIN; a known name needs its PIN
//   PUT  /api/feed/user  {name, pin, profile, updated} -> {ok, updated}  (newest wins)
//        when the server holds a newer profile: {ok: false, updated, profile}
//
//   POST /api/feed/stash {data}   -> {code}   a YouTube import waiting to be picked up (max 450 KB, kept 3 days)
//   GET  /api/feed/stash?c=CODE   -> {data}   (no name or PIN: the data only lands in a profile after
//        that user logs in on the page and says yes in IMPORT.EXE)
//
// The profile is whatever the page keeps (what was watched, for how long, likes, interests);
// the server only checks the PIN and the size. 8 wrong PINs lock a name for 15 minutes.

const NAME_RE = /^[A-Za-z0-9_.-]{2,20}$/;
const PIN_RE = /^[A-Za-z0-9]{4,12}$/;   // 4-12 letters or digits (letters count upper/lower case)
const MAX_BYTES = 400 * 1024;
const LOCK_TRIES = 8, LOCK_MS = 15 * 60 * 1000;

function json(data, status = 200) {
  return new Response(JSON.stringify(data), {
    status,
    headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" },
  });
}

let ready = null;
function db(env) {
  if (!ready) {
    ready = env.DB.prepare(
      `CREATE TABLE IF NOT EXISTS feed_users (
         name TEXT PRIMARY KEY, shown TEXT NOT NULL, pin TEXT NOT NULL, data TEXT NOT NULL DEFAULT '',
         updated INTEGER NOT NULL DEFAULT 0, created INTEGER NOT NULL, fails INTEGER NOT NULL DEFAULT 0, fail_at INTEGER NOT NULL DEFAULT 0
       )`
    ).run().catch((err) => { ready = null; throw err; });
  }
  return ready.then(() => env.DB);
}

async function hash(name, pin) {
  const b = await crypto.subtle.digest("SHA-256", new TextEncoder().encode("feed|" + name + "|" + pin));
  return [...new Uint8Array(b)].map((x) => x.toString(16).padStart(2, "0")).join("");
}

// the row for this name + PIN, or a Response saying why not
async function auth(env, body, create) {
  const shown = String((body && body.name) || "").trim(), pin = String((body && body.pin) || "").trim();
  if (!NAME_RE.test(shown)) return json({ error: "A name is 2-20 letters, digits, _ . or -" }, 400);
  if (!PIN_RE.test(pin)) return json({ error: "The PIN is 4 to 12 letters or digits" }, 400);
  const name = shown.toLowerCase(), d = await db(env), now = Date.now(), h = await hash(name, pin);
  let row = await d.prepare("SELECT * FROM feed_users WHERE name = ?").bind(name).first();
  if (!row) {
    if (!create) return json({ error: "No user with that name" }, 404);
    await d.prepare("INSERT OR IGNORE INTO feed_users (name, shown, pin, data, updated, created) VALUES (?, ?, ?, '', 0, ?)").bind(name, shown, h, now).run();
    row = await d.prepare("SELECT * FROM feed_users WHERE name = ?").bind(name).first();
    if (row && row.pin === h && !row.data) return { row, fresh: true, d };
  }
  if (row.fails >= LOCK_TRIES && now - row.fail_at < LOCK_MS) {
    return json({ error: "Too many wrong PINs for this name. Try again in 15 minutes." }, 429);
  }
  if (row.pin !== h) {
    const fails = now - row.fail_at < LOCK_MS ? row.fails + 1 : 1;
    await d.prepare("UPDATE feed_users SET fails = ?, fail_at = ? WHERE name = ?").bind(fails, now, name).run();
    return json({ error: "That name is taken, or the PIN is wrong." }, 403);
  }
  if (row.fails) await d.prepare("UPDATE feed_users SET fails = 0 WHERE name = ?").bind(name).run();
  return { row, fresh: false, d };
}

const parse = (s) => { try { return s ? JSON.parse(s) : null; } catch (e) { return null; } };

const STASH_MAX = 450 * 1024, STASH_MS = 3 * 24 * 3600 * 1000;
let stashReady = null;
function stashDb(env) {
  if (!stashReady) {
    stashReady = env.DB.prepare("CREATE TABLE IF NOT EXISTS feed_stash (code TEXT PRIMARY KEY, data TEXT NOT NULL, created INTEGER NOT NULL)")
      .run().catch((err) => { stashReady = null; throw err; });
  }
  return stashReady.then(() => env.DB);
}
async function stash(request, env, url) {
  const d = await stashDb(env), now = Date.now();
  if (request.method === "GET") {
    const code = String(url.searchParams.get("c") || "");
    if (!/^[a-z0-9]{8}$/.test(code)) return json({ error: "Bad code" }, 400);
    const row = await d.prepare("SELECT data, created FROM feed_stash WHERE code = ?").bind(code).first();
    if (!row || now - row.created > STASH_MS) return json({ error: "That import link has run out" }, 404);
    return json({ data: parse(row.data) });
  }
  let body = null;
  try { body = await request.json(); } catch (e) { return json({ error: "Send JSON" }, 400); }
  const data = JSON.stringify((body && body.data) || null);
  if (data.length > STASH_MAX) return json({ error: "Too big" }, 413);
  const b = crypto.getRandomValues(new Uint8Array(8)), abc = "abcdefghijkmnpqrstuvwxyz23456789";
  const code = [...b].map((x) => abc[x % abc.length]).join("");
  await d.prepare("DELETE FROM feed_stash WHERE created < ?").bind(now - STASH_MS).run();
  await d.prepare("INSERT INTO feed_stash (code, data, created) VALUES (?, ?, ?)").bind(code, data, now).run();
  return json({ code });
}

export async function handleFeed(request, env, url) {
  if (url.pathname === "/api/feed/stash" && (request.method === "GET" || request.method === "POST")) return stash(request, env, url);
  let body = null;
  try { body = await request.json(); } catch (e) { return json({ error: "Send JSON" }, 400); }

  if (url.pathname === "/api/feed/login" && request.method === "POST") {
    const a = await auth(env, body, true);
    if (a instanceof Response) return a;
    return json({ name: a.row.shown, new: a.fresh || !a.row.data, updated: a.row.updated, profile: parse(a.row.data) });
  }

  if (url.pathname === "/api/feed/user" && request.method === "PUT") {
    const a = await auth(env, body, false);
    if (a instanceof Response) return a;
    const data = JSON.stringify(body.profile || null);
    if (data.length > MAX_BYTES) return json({ error: "Profile too big" }, 413);
    const updated = Math.max(0, Number(body.updated) || 0);
    if (updated < a.row.updated) return json({ ok: false, updated: a.row.updated, profile: parse(a.row.data) });
    await a.d.prepare("UPDATE feed_users SET data = ?, updated = ? WHERE name = ?").bind(data, updated, a.row.name).run();
    return json({ ok: true, updated });
  }

  return json({ error: "not found" }, 404);
}
