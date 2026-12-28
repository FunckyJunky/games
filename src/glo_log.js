// glo_log.js: the safe place of the journal (his wish, 28 December 2026). The working copy of Glovia's memory is one object per person (glo_user), that every app reads and writes. Here stands
// the journal itself, a row for every thing, apart from that copy and from any version of an app, and nothing in it is ever overwritten:
//   glo_item  what stands now, one row per thing (day, moment, visit, place, person, mood, talk, ...)
//   glo_hist  every earlier version of a thing, with when it was replaced and by whom. Also what was taken away
//   R2 log/<k>/<day>.json.gz   the whole memory, every night: the last 45 nights, and the first of every month for good
// error.blue/logbook (public/logbook) shows it. Everything only with the person's own code.
//   GET  /api/glo/log                       -> {ok, at, size, data: {lists}, changed: {"days:2026-12-27": n}, backs: [{day, size}]}
//   GET  /api/glo/log?hist=days:2026-12-27  -> {ok, items: [{at, saved, by, x}]}    newest first; the first is how it is now
//   GET  /api/glo/log?back=2026-12-27       -> the copy of that night, as a file (json)
//   POST /api/glo/log {op: "day", id, x, title}        he writes or changes a page himself
//   POST /api/glo/log {op: "back", list, id, saved}    an earlier version comes back (the present one stays in the history)
const LISTS = ["days", "sheets", "moments", "visits", "places", "people", "moods", "walks", "talks", "outfits", "facts", "goals"], DAY = 864e5, KEEP = 45;
const J = { "content-type": "application/json", "cache-control": "no-store" }, json = (o, status = 200) => new Response(JSON.stringify(o), { status, headers: J }), one = (x, n) => String(x ?? "").replace(/\s+/g, " ").trim().slice(0, n);
let ready = null; const table = (env) => (ready ||= env.DB.batch([
  env.DB.prepare(`CREATE TABLE IF NOT EXISTS glo_item (k TEXT NOT NULL, l TEXT NOT NULL, id TEXT NOT NULL, at INTEGER NOT NULL, by TEXT, saved INTEGER NOT NULL, x TEXT NOT NULL, PRIMARY KEY (k, l, id))`),
  env.DB.prepare(`CREATE TABLE IF NOT EXISTS glo_hist (k TEXT NOT NULL, l TEXT NOT NULL, id TEXT NOT NULL, saved INTEGER NOT NULL, at INTEGER NOT NULL, by TEXT, x TEXT NOT NULL, PRIMARY KEY (k, l, id, saved))`),
  env.DB.prepare(`CREATE TABLE IF NOT EXISTS glo_logat (k TEXT PRIMARY KEY, seen INTEGER NOT NULL, back TEXT)`)]).catch((e) => { ready = null; throw e; }));
const stamp = (x) => Number(x.at) || Number(x.s) || Number(x.t) || Number(x.a) || 0;
/** who made it so: he himself, the FunKey, the hut, Claude, or Glovia */
export const maker = (l, x, by) => by || (x.own ? "jij" : l === "moments" ? (x.fk ? (/^On their phone/.test(x.x || "") ? "hutje" : "funkey") : x.cl ? "claude" : x.mi ? "telefoon" : "glovia") : "glovia");
/** a little change that is no new version: a visit that goes on, a person who came up on another day */
const quiet = (l, a, b) => l === "visits" ? a.p === b.p && !a.del === !b.del : l === "walks" || (l === "people" && ["name", "rel", "bond"].every((q) => (a[q] || "") === (b[q] || "")) && JSON.stringify(a.notes) === JSON.stringify(b.notes) && !a.del === !b.del);
const flat = (o) => Array.isArray(o) ? o.map(flat) : o && typeof o === "object" ? Object.keys(o).sort().map((q) => [q, flat(o[q])]) : o, same = (a, b) => JSON.stringify(flat({ ...a, at: 0 })) === JSON.stringify(flat({ ...b, at: 0 }));
/** puts what is new or changed in the safe place. all: look at everything, not only at what is newer than the last time */
export async function record(env, k, data, by = "", all = false) {
  if (!data || typeof data !== "object") return 0; await table(env); const mark = await env.DB.prepare(`SELECT seen FROM glo_logat WHERE k = ?`).bind(k).first(), since = all || !mark ? 0 : mark.seen - 10 * 60e3, now = Date.now(), L = []; let top = mark?.seen || 0;
  for (const l of LISTS) for (const x of Array.isArray(data[l]) ? data[l] : []) { if (!x || !x.id) continue; const at = Math.min(stamp(x), now); if (at >= since) L.push([l, String(x.id).slice(0, 80), at, x]); if (at > top) top = at; }
  if (!L.length) return 0; const old = new Map();
  if (L.length > 60) for (const r of (await env.DB.prepare(`SELECT l, id, at, by, saved, x FROM glo_item WHERE k = ?`).bind(k).all()).results || []) old.set(r.l + ":" + r.id, r);
  else for (const r of (await env.DB.batch(L.map(([l, id]) => env.DB.prepare(`SELECT l, id, at, by, saved, x FROM glo_item WHERE k = ? AND l = ? AND id = ?`).bind(k, l, id)))).flatMap((r) => r.results || [])) old.set(r.l + ":" + r.id, r);
  const W = []; let n = 0; for (const [l, id, at, x] of L) { const o = old.get(l + ":" + id); let y = null; if (o) { if (at < o.at) continue; try { y = JSON.parse(o.x); } catch {} if (y && same(y, x)) continue; }
    if (o && y && !quiet(l, y, x)) W.push(env.DB.prepare(`INSERT OR IGNORE INTO glo_hist (k, l, id, saved, at, by, x) VALUES (?, ?, ?, ?, ?, ?, ?)`).bind(k, l, id, o.saved, o.at, o.by, o.x));
    n++; W.push(env.DB.prepare(`INSERT INTO glo_item (k, l, id, at, by, saved, x) VALUES (?, ?, ?, ?, ?, ?, ?) ON CONFLICT(k, l, id) DO UPDATE SET at = excluded.at, by = excluded.by, saved = excluded.saved, x = excluded.x`).bind(k, l, id, at, maker(l, x, mark ? by : ""), now, JSON.stringify(x))); }
  W.push(env.DB.prepare(`INSERT INTO glo_logat (k, seen) VALUES (?, ?) ON CONFLICT(k) DO UPDATE SET seen = MAX(seen, excluded.seen)`).bind(k, top)); for (let i = 0; i < W.length; i += 80) await env.DB.batch(W.slice(i, i + 80)); return n;
}
const row = async (env, k) => { const r = await env.DB.prepare(`SELECT at, data FROM glo_user WHERE k = ?`).bind(k).first(); if (!r) return { at: 0, data: null, size: 0 }; try { return { at: r.at, data: JSON.parse(r.data), size: r.data.length, raw: r.data }; } catch { return { at: r.at, data: null, size: r.data.length, raw: r.data }; } };
const place = (k, d) => `log/${k}/${d}.json.gz`;
/** one copy of everything, once a night */
export async function backup(env, k, day) {
  await table(env); if (!env.MUSIC) return false; const r = await row(env, k); if (!r.raw) return false; await record(env, k, r.data, "", true);
  const z = await new Response(new Response(r.raw).body.pipeThrough(new CompressionStream("gzip"))).arrayBuffer(); await env.MUSIC.put(place(k, day), z, { httpMetadata: { contentType: "application/gzip" }, customMetadata: { size: String(r.size) } });
  await env.DB.prepare(`INSERT INTO glo_logat (k, seen, back) VALUES (?, 0, ?) ON CONFLICT(k) DO UPDATE SET back = excluded.back`).bind(k, day).run();
  const old = (await backs(env, k)).filter((b) => !b.day.endsWith("-01") && Date.parse(b.day) < Date.parse(day) - KEEP * DAY); if (old.length) await env.MUSIC.delete(old.map((b) => place(k, b.day))); return true;
}
async function backs(env, k) { if (!env.MUSIC) return []; const o = []; let c; do { const l = await env.MUSIC.list({ prefix: `log/${k}/`, cursor: c, include: ["customMetadata"] }); for (const q of l.objects) o.push({ day: q.key.slice(-18, -8), size: Number(q.customMetadata?.size) || q.size }); c = l.truncated ? l.cursor : null; } while (c); return o.sort((a, b) => (a.day < b.day ? 1 : -1)); }
/** from the clock of the site (every half hour): after three at night, everybody whose memory changed since the last copy */
export async function backupAll(env, now = Date.now()) {
  if (!env.DB || !env.MUSIC) return; try { const p = new Intl.DateTimeFormat("en-CA", { timeZone: "Europe/Amsterdam", year: "numeric", month: "2-digit", day: "2-digit", hour: "2-digit", hourCycle: "h23" }).formatToParts(new Date(now)), g = (t) => p.find((q) => q.type === t).value, day = `${g("year")}-${g("month")}-${g("day")}`; if (+g("hour") < 3) return; await table(env);
    const l = (await env.DB.prepare(`SELECT u.k AS k FROM glo_user u LEFT JOIN glo_logat a ON a.k = u.k WHERE u.at > ? AND (a.back IS NULL OR a.back < ?) LIMIT 4`).bind(now - 3 * DAY, day).all()).results || []; for (const { k } of l) await backup(env, k, day).catch((e) => console.log("glo backup", one(e && e.message, 100))); } catch (e) { console.log("glo backups", one(e && e.message, 100)); }
}
/** everything gone, only when he wipes his whole memory himself */
export async function burnLog(env, k) { await table(env); await env.DB.batch(["glo_item", "glo_hist", "glo_logat"].map((t) => env.DB.prepare(`DELETE FROM ${t} WHERE k = ?`).bind(k))); await env.DB.prepare(`DELETE FROM glo_start WHERE k = ?`).bind(k).run().catch(() => {}); const b = await backs(env, k); if (b.length) await env.MUSIC.delete(b.map((q) => place(k, q.day))); }
// a change from the logbook goes into the working copy, so that every Glovia knows it
async function change(env, k, f) { for (let i = 0; i < 4; i++) { const r = await row(env, k); if (!r.data) return null; await record(env, k, r.data); const at = Math.max(Date.now(), r.at + 1); if (f(r.data, at) === false) return null; const w = await env.DB.prepare(`UPDATE glo_user SET at = ?, data = ? WHERE k = ? AND at = ?`).bind(at, JSON.stringify(r.data), k, r.at).run(); if (w.meta.changes) { await record(env, k, r.data, "jij"); return true; } } return null; }
const swap = (L, x) => { const i = L.findIndex((q) => q.id === x.id); if (i < 0) L.push(x); else L[i] = x; };
export async function gloLog(env, k, method, url, b) {
  await table(env); const q = url.searchParams;
  if (method === "GET" && q.get("back")) { const d = q.get("back"); if (!/^\d{4}-\d\d-\d\d$/.test(d) || !env.MUSIC) return json({ error: "no such copy" }, 404); const o = await env.MUSIC.get(place(k, d)); if (!o) return json({ error: "no such copy" }, 404); return new Response(o.body.pipeThrough(new DecompressionStream("gzip")), { headers: { ...J, "content-disposition": `attachment; filename="logbook-${d}.json"` } }); }
  if (method === "GET" && q.get("hist")) { const [, l, id] = /^([a-z]+):(.{1,80})$/.exec(q.get("hist")) || []; if (!LISTS.includes(l)) return json({ error: "no such thing" }, 400);
    const now = await env.DB.prepare(`SELECT at, by, saved, x FROM glo_item WHERE k = ? AND l = ? AND id = ?`).bind(k, l, id).first(), L = (await env.DB.prepare(`SELECT at, by, saved, x FROM glo_hist WHERE k = ? AND l = ? AND id = ? ORDER BY saved DESC LIMIT 200`).bind(k, l, id).all()).results || []; return json({ ok: true, items: [now, ...L].filter(Boolean).map((r) => ({ ...r, x: JSON.parse(r.x) })) }); }
  if (method === "GET") { const r = await row(env, k); if (!r.data) return json({ ok: true, at: 0, data: null }); await record(env, k, r.data, "", !(await env.DB.prepare(`SELECT 1 AS x FROM glo_logat WHERE k = ? AND seen > 0`).bind(k).first()));
    const [I, H, B] = await Promise.all([env.DB.prepare(`SELECT l, x FROM glo_item WHERE k = ?`).bind(k).all(), env.DB.prepare(`SELECT l, id, COUNT(*) AS n FROM glo_hist WHERE k = ? GROUP BY l, id`).bind(k).all(), backs(env, k).catch(() => [])]), data = {}; for (const l of LISTS) data[l] = []; for (const q of I.results || []) data[q.l]?.push(JSON.parse(q.x)); data.name = r.data.name; data.mind = r.data.mind;
    return json({ ok: true, at: r.at, size: r.size, data, changed: Object.fromEntries((H.results || []).map((h) => [h.l + ":" + h.id, h.n])), backs: B }); }
  // how her voice began on his phone: only the steps and the seconds, no words of a talk. To find out why she does not start. A week
  if (method === "POST" && b.op === "start") { await env.DB.prepare(`CREATE TABLE IF NOT EXISTS glo_start (k TEXT NOT NULL, at INTEGER NOT NULL, x TEXT NOT NULL, PRIMARY KEY (k, at))`).run(); const at = Number(b.at) || Date.now(); await env.DB.prepare(`INSERT OR REPLACE INTO glo_start (k, at, x) VALUES (?, ?, ?)`).bind(k, at, JSON.stringify((Array.isArray(b.l) ? b.l : []).slice(0, 12).map((q) => one(q, 120)))).run(); await env.DB.prepare(`DELETE FROM glo_start WHERE k = ? AND at < ?`).bind(k, at - 7 * DAY).run(); return json({ ok: true }); }
  if (method === "POST" && b.op === "day") { const id = String(b.id || ""), x = String(b.x ?? "").replace(/[ \t]+/g, " ").replace(/\n{3,}/g, "\n\n").trim().slice(0, 8000), title = one(b.title, 80); if (!/^\d{4}-\d\d-\d\d$/.test(id) || !x) return json({ error: "send a day and words" }, 400);
    const ok = await change(env, k, (S, at) => { swap(S.days ||= [], { id, x, at, own: 1 }); if (b.title !== undefined) { const s = (S.sheets ||= []).find((q) => q.id === id); swap(S.sheets, { ...(s || { id }), title, at }); } }); return ok ? json({ ok: true }) : json({ error: "busy" }, 409); }
  if (method === "POST" && b.op === "back") { const l = String(b.list || ""), id = String(b.id || ""); if (!LISTS.includes(l)) return json({ error: "no such thing" }, 400); const h = await env.DB.prepare(`SELECT x FROM glo_hist WHERE k = ? AND l = ? AND id = ? AND saved = ?`).bind(k, l, id, Number(b.saved) || 0).first(); if (!h) return json({ error: "no such version" }, 404);
    const ok = await change(env, k, (S, at) => { swap(S[l] ||= [], { ...JSON.parse(h.x), at }); }); return ok ? json({ ok: true }) : json({ error: "busy" }, 409); }
  return json({ error: "GET or POST" }, 405);
}
