// glo_said.js: every talk with Glovia word for word (his wish, 29 December 2026). Before this only a line of summary was kept of a talk. One row per talk, never overwritten by a shorter one.
// What somebody else in the room said is not kept (app.js leaves it out). sec: "this stays between us": only the one of the house it was told to ever gets it, and Claude never.
//   GET  /api/glo/said?who=glovia                          -> {ok, l: [{id, t, m, who, sec, x}]}   the newest talks, as much as fits
//   GET  /api/glo/said?who=glovia&q=words&from=ms&to=ms    -> {ok, l: [{id, t, m, who, l: ["Them: ..", ..]}]}   searched, or a day
//   GET  /api/glo/said?me=1&from=ms&to=ms                 -> {ok, l}   a day whole, for his own logbook
//   POST /api/glo/said {l: [{id, t, m, who, sec, x}]}      -> {ok, ids}   keeps them
//   POST /api/glo/said {op: "forget", q}                   -> {ok, n}     takes the lines with all these words out of every talk
const J = { "content-type": "application/json", "cache-control": "no-store" }, json = (o, status = 200) => new Response(JSON.stringify(o), { status, headers: J }), WHO = ["glovia", "sailor", "fisher", "ship"], NEWEST = 40000, BIG = 200000;
let ready = null; const table = (env) => (ready ||= env.DB.batch([
  env.DB.prepare(`CREATE TABLE IF NOT EXISTS glo_said (k TEXT NOT NULL, id TEXT NOT NULL, t INTEGER NOT NULL, m INTEGER NOT NULL, who TEXT NOT NULL, sec INTEGER NOT NULL DEFAULT 0, x TEXT NOT NULL, n TEXT NOT NULL, PRIMARY KEY (k, id))`),
  env.DB.prepare(`CREATE INDEX IF NOT EXISTS glo_said_t ON glo_said (k, t)`)]).catch((e) => { ready = null; throw e; }));
export const plain = (s) => String(s || "").toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "");
const STOP = new Set("the and for you that this with what was wat dat het een van met voor over zei did say said about when who hoe wie wanneer ging heb had they them talk talks talked gesprek gesprekken".split(" "));
/** the words to look for, each without its ending: gesprekken also finds gesprek */
export const words = (q) => [...new Set(plain(q).split(/[^\p{L}\p{N}]+/u).filter((w) => w.length > 2 && !STOP.has(w)).map((w) => (w.length > 5 ? w.slice(0, Math.max(5, w.length - 2)) : w)))].slice(0, 8);
export async function keepSaid(env, k, L) {
  await table(env); const ids = [], W = [];
  for (const q of (Array.isArray(L) ? L : []).slice(0, 60)) { const id = String(q?.id || "").slice(0, 40), t = Number(q?.t), x = String(q?.x || "").trim().slice(-BIG); if (!id) continue; ids.push(id); if (!(t > 1.7e12) || !x) continue;
    W.push(env.DB.prepare(`INSERT INTO glo_said (k, id, t, m, who, sec, x, n) VALUES (?, ?, ?, ?, ?, ?, ?, ?) ON CONFLICT(k, id) DO UPDATE SET m = excluded.m, sec = MAX(sec, excluded.sec), x = excluded.x, n = excluded.n WHERE length(excluded.x) >= length(x)`).bind(k, id, t, Math.max(1, Math.round(Number(q.m) || 1)), WHO.includes(q.who) ? q.who : "glovia", q.sec ? 1 : 0, x, plain(x))); }
  for (let i = 0; i < W.length; i += 20) await env.DB.batch(W.slice(i, i + 20)); return ids;
}
/** the newest talks as `who` may know them, whole, newest first, until `max` characters */
export async function lastSaid(env, k, who = "", max = NEWEST) {
  await table(env); const R = (await env.DB.prepare(`SELECT id, t, m, who, sec, x FROM glo_said WHERE k = ? AND x != '' AND (sec = 0 OR who = ?) ORDER BY t DESC LIMIT 40`).bind(k, who).all()).results || [], o = []; let n = 0;
  for (const r of R) { if (o.length && n + r.x.length > max) break; n += r.x.length; o.push(r.x.length > max ? { ...r, x: r.x.slice(-max) } : r); } return o;
}
/** looks in every talk there ever was: words, or a stretch of time, or both */
export async function findSaid(env, k, { who = "", q = "", from = 0, to = 0, max = 7000 } = {}) {
  await table(env); const W = words(q), has = from > 0 && to > from; if (!W.length && !has) return [];
  const hit = W.map(() => `(instr(n, ?) > 0)`), sql = `SELECT id, t, m, who, x${W.length ? `, ${hit.join(" + ")} AS s` : ""} FROM glo_said WHERE k = ? AND x != '' AND (sec = 0 OR who = ?)${has ? " AND t >= ? AND t < ?" : ""}${W.length ? ` AND (${hit.join(" OR ")})` : ""} ORDER BY ${W.length ? "s DESC, " : ""}t DESC LIMIT 12`;
  const R = (await env.DB.prepare(sql).bind(...W, k, who, ...(has ? [from, to] : []), ...W).all()).results || [], o = []; let left = max;
  for (const r of R) { if (left < 200) break; const L = r.x.split("\n"); let l = L;
    if (W.length) { const S = L.map((x) => { const p = plain(x); return W.filter((w) => p.includes(w)).length; }), top = Math.max(...S), keep = new Set(); S.map((s, i) => [s, i]).filter((z) => z[0] && z[0] >= top - 1).sort((a, b) => b[0] - a[0]).slice(0, 5).forEach(([, i]) => { for (let j = i - 2; j <= i + 2; j++) if (L[j] !== undefined) keep.add(j); }); l = [...keep].sort((a, b) => a - b).flatMap((j, i, A) => (i && A[i - 1] !== j - 1 ? ["(...)", L[j]] : [L[j]])); }
    const y = []; for (const x of l) { if (left - x.length < 0) { y.push("(...)"); left = 0; break; } y.push(x); left -= x.length; } o.push({ id: r.id, t: r.t, m: r.m, who: r.who, l: y }); }
  return o.sort((a, b) => a.t - b.t);
}
// The talks from before 29 December 2026 still stand with ElevenLabs. With the secret GLO_ELEVEN_KEY (it only has to read the agents there) the clock of the site brings them home by itself, fifteen every half hour:
// for every talk in the journal without words, the conversation that ended at that same moment. It also brings back a talk that a phone lost later on. One that is not there is not asked for again.
const AGENT = "agent_4701mapmymjbfda8gbejy671zdnv", NAMES = { glovia: "Glovia", sailor: "Barnaby", fisher: "Harmen", ship: "HJ-3" };
export function linesOf(transcript, who) { const L = []; for (const q of transcript || []) { const x = String(q?.message || "").trim(); if (!x || x.startsWith("(app:")) continue; const y = x.replace(/\[[^\]]{1,40}\]|<\/?\p{L}+>/gu, "").replace(/\s+/g, " ").trim(); if (y && y !== "...") L.push((q.role === "user" ? "Them: " : (NAMES[who] || "Glovia") + ": ") + y); } return L; }
export async function oldSaid(env, now = Date.now(), get = fetch) {
  if (!env.GLO_ELEVEN_KEY || !env.DB) return null; await table(env); await env.DB.prepare(`CREATE TABLE IF NOT EXISTS glo_said_no (k TEXT NOT NULL, id TEXT NOT NULL, PRIMARY KEY (k, id))`).run(); let n = 0, none = 0;
  const api = async (p) => { const r = await get("https://api.elevenlabs.io/v1/convai/conversations" + p, { headers: { "xi-api-key": env.GLO_ELEVEN_KEY } }); if (!r.ok) throw new Error("elevenlabs " + r.status); return r.json(); };
  try {
    const T = (await env.DB.prepare(`SELECT i.k AS k, i.id AS id, i.x AS x FROM glo_item i LEFT JOIN glo_said s ON s.k = i.k AND s.id = i.id LEFT JOIN glo_said_no q ON q.k = i.k AND q.id = i.id WHERE i.l = 'talks' AND s.id IS NULL AND q.id IS NULL AND i.at < ? ORDER BY i.at DESC LIMIT 15`).bind(now - 36e5).all()).results || [];
    for (const r of T) { let t = {}; try { t = JSON.parse(r.x); } catch {} const no = () => { none++; return env.DB.prepare(`INSERT OR IGNORE INTO glo_said_no (k, id) VALUES (?, ?)`).bind(r.k, r.id).run(); }; if (!t.t || t.cl || t.del) { await no(); continue; }
      const end = t.t / 1000, l = ((await api(`?agent_id=${AGENT}&page_size=60&call_start_after_unix=${Math.floor(end - (t.m || 1) * 60 - 150)}&call_start_before_unix=${Math.ceil(end + 5)}`)).conversations || []).filter((c) => c.user_message_count !== 0).map((c) => [Math.abs(c.start_time_unix_secs + c.call_duration_secs - end), c.conversation_id]).filter((c) => c[0] < 25).sort((a, b) => a[0] - b[0]);
      let L = []; for (const [, id] of l.slice(0, 1)) L = linesOf((await api("/" + encodeURIComponent(id))).transcript, t.who); if (!L.some((x) => x.startsWith("Them: "))) { await no(); continue; }
      await keepSaid(env, r.k, [{ id: r.id, t: t.t, m: t.m, who: t.who, sec: t.p ? 1 : 0, x: L.join("\n") }]); n++; }
  } catch (e) { console.log("glo old talks", String(e && e.message).slice(0, 100)); } if (n || none) console.log("glo old talks", n, "home,", none, "not there"); return { n, none };
}
/** he wants it gone: also the words themselves */
export async function forgetSaid(env, k, q) {
  await table(env); const W = words(q); if (!W.length) return 0; const R = (await env.DB.prepare(`SELECT id, x FROM glo_said WHERE k = ? AND ${W.map(() => `instr(n, ?) > 0`).join(" AND ")}`).bind(k, ...W).all()).results || []; let n = 0; const S = [];
  for (const r of R) { const L = r.x.split("\n"), l = L.filter((x) => { const p = plain(x); return !W.every((w) => p.includes(w)); }); if (l.length === L.length) continue; n += L.length - l.length; const x = l.join("\n"); S.push(x.trim() ? env.DB.prepare(`UPDATE glo_said SET x = ?, n = ? WHERE k = ? AND id = ?`).bind(x, plain(x), k, r.id) : env.DB.prepare(`UPDATE glo_said SET x = '', n = '' WHERE k = ? AND id = ?`).bind(k, r.id)); }
  for (let i = 0; i < S.length; i += 20) await env.DB.batch(S.slice(i, i + 20)); return n;
}
/** every talk of a stretch of time whole, for himself in his logbook: also what stays between him and one of them */
export async function mineSaid(env, k, from, to) { await table(env); return (await env.DB.prepare(`SELECT id, t, m, who, sec, x FROM glo_said WHERE k = ? AND x != '' AND t >= ? AND t < ? ORDER BY t LIMIT 200`).bind(k, from, to).all()).results || []; }
/** a talk that goes on in a chat in Claude: the new lines come behind the ones that are there. What is sent twice is kept once */
export async function addSaid(env, k, id, who, lines, now = Date.now()) {
  await table(env); const r = await env.DB.prepare(`SELECT t, m, x FROM glo_said WHERE k = ? AND id = ?`).bind(k, id).first(), old = r ? r.x.split("\n") : []; let same = 0;
  for (let n = Math.min(old.length, lines.length); n > 0; n--) if (old.slice(-n).every((x, i) => x === lines[i])) { same = n; break; }
  const L = lines.slice(same), t0 = r ? r.t - r.m * 6e4 : now - 6e4, m = Math.max(1, Math.round((now - t0) / 6e4)); if (!L.length) return { n: 0, t: r ? r.t : now, m: r ? r.m : 1 }; const x = [...old, ...L].join("\n").slice(-BIG);
  await env.DB.prepare(`INSERT INTO glo_said (k, id, t, m, who, sec, x, n) VALUES (?, ?, ?, ?, ?, 0, ?, ?) ON CONFLICT(k, id) DO UPDATE SET t = excluded.t, m = excluded.m, x = excluded.x, n = excluded.n`).bind(k, id, now, m, WHO.includes(who) ? who : "glovia", x, plain(x)).run(); return { n: L.length, t: now, m };
}
// the copy of the night, beside the one of the journal (glo_log.js): R2 said/<k>/<day>.json.gz, all talks whole. The last ten nights, and the first of every month for good
const files = async (env, k) => { const o = []; let c; do { const l = await env.MUSIC.list({ prefix: `said/${k}/`, cursor: c }); o.push(...l.objects.map((q) => q.key)); c = l.truncated ? l.cursor : null; } while (c); return o; };
export async function backupSaid(env, now = Date.now()) {
  if (!env.DB || !env.MUSIC) return 0; let n = 0; try { const p = new Intl.DateTimeFormat("en-CA", { timeZone: "Europe/Amsterdam", year: "numeric", month: "2-digit", day: "2-digit", hour: "2-digit", hourCycle: "h23" }).formatToParts(new Date(now)), g = (t) => p.find((q) => q.type === t).value, day = `${g("year")}-${g("month")}-${g("day")}`; if (+g("hour") < 3) return 0; await table(env);
    for (const { k } of (await env.DB.prepare(`SELECT k FROM glo_said GROUP BY k HAVING MAX(t) > ? LIMIT 20`).bind(now - 3 * 864e5).all()).results || []) { const have = await files(env, k), key = `said/${k}/${day}.json.gz`; if (have.includes(key)) continue; const l = []; let last = "";
      for (;;) { const R = (await env.DB.prepare(`SELECT id, t, m, who, sec, x FROM glo_said WHERE k = ? AND id > ? ORDER BY id LIMIT 200`).bind(k, last).all()).results || []; l.push(...R); if (R.length < 200) break; last = R.at(-1).id; }
      const z = await new Response(new Response(JSON.stringify({ day, l })).body.pipeThrough(new CompressionStream("gzip"))).arrayBuffer(); await env.MUSIC.put(key, z, { httpMetadata: { contentType: "application/gzip" }, customMetadata: { n: String(l.length) } }); n++;
      const old = have.filter((q) => !q.endsWith("-01.json.gz")).sort().slice(0, -9); if (old.length) await env.MUSIC.delete(old); } } catch (e) { console.log("glo said backup", String(e && e.message).slice(0, 100)); } return n;
}
export async function burnSaid(env, k) { await table(env); await env.DB.prepare(`DELETE FROM glo_said WHERE k = ?`).bind(k).run(); await env.DB.prepare(`DELETE FROM glo_said_no WHERE k = ?`).bind(k).run().catch(() => {}); if (env.MUSIC) { const F = await files(env, k); if (F.length) await env.MUSIC.delete(F); } }
export async function gloSaid(env, k, method, url, b) {
  const q = url.searchParams, who = WHO.includes(q.get("who")) ? q.get("who") : "";
  if (method === "GET" && q.get("me")) return json({ ok: true, l: await mineSaid(env, k, Number(q.get("from")) || 0, Number(q.get("to")) || 0) });
  if (method === "GET") return json({ ok: true, l: q.has("q") || q.has("from") ? await findSaid(env, k, { who, q: String(q.get("q") || "").slice(0, 200), from: Number(q.get("from")) || 0, to: Number(q.get("to")) || 0 }) : await lastSaid(env, k, who) });
  if (method === "POST" && b.op === "forget") return json({ ok: true, n: await forgetSaid(env, k, String(b.q || "").slice(0, 200)) });
  if (method === "POST" && Array.isArray(b.l)) return json({ ok: true, ids: await keepSaid(env, k, b.l) });
  return json({ error: "GET or POST" }, 405);
}
