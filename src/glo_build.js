// glo_build.js: they said yes to an idea for Glovia's app, so the building starts by itself. An idea is approved in the app and saved with the
// rest of her memory (PUT /api/glo/data); this file then calls one scheduled task of the owner in Claude, which reads the ideas through her
// connector and builds them. The call carries no text at all: it only says "come and look".
//   secret GLO_BUILD_TOKEN    the token of that task (claude.ai/code/routines, API). It can start this one task and nothing else. Without it nothing happens
//   D1 glo_key n='buildfor'   whose ideas count: the first one who read the ideas through the connector, for good. Anybody can use the app, not everybody may start work
const TASK = "trig_01XPmoW6W7Kcn6VeUKLytXen", DAY_MAX = 12, AGAIN = 15 * 6e4, TRIES = 6;
let ready = null; const tables = (env) => (ready ||= env.DB.batch([
  env.DB.prepare(`CREATE TABLE IF NOT EXISTS glo_build (id TEXT PRIMARY KEY, k TEXT NOT NULL, at INTEGER NOT NULL, n INTEGER NOT NULL DEFAULT 0, ok INTEGER NOT NULL DEFAULT 0)`),
  env.DB.prepare(`CREATE TABLE IF NOT EXISTS glo_key (n TEXT PRIMARY KEY, v TEXT NOT NULL)`)]).catch((e) => { ready = null; throw e; }));
const mine = async (env, k) => (await env.DB.prepare(`SELECT v FROM glo_key WHERE n = 'buildfor'`).first())?.v === k;
/** read through the connector: whoever does that first is the one whose ideas are built */
export async function claim(env, k) { await tables(env); await env.DB.prepare(`INSERT INTO glo_key (n, v) VALUES ('buildfor', ?) ON CONFLICT(n) DO NOTHING`).bind(k).run(); }
/** is this the owner of the app? Only the owner spends the owner's credits (src/online.js) */
export async function owner(env, k) { await tables(env); return mine(env, k); }
/** -> true when approved ideas of this person are built by themselves */
export async function build(env, k, data, take) {
  if (!env.GLO_BUILD_TOKEN) return false; await tables(env); if (!(await mine(env, k))) return false;
  const now = Date.now(), yes = (Array.isArray(data.ideas) ? data.ideas : []).filter((q) => q && !q.del && q.s === "yes" && /^[\w-]{3,60}$/.test(q.id)).slice(0, 20); if (!yes.length) return true;
  // each idea calls once. A call that failed is tried again, not at every save
  const r = await env.DB.batch(yes.flatMap((q) => [env.DB.prepare(`INSERT INTO glo_build (id, k, at) VALUES (?, ?, 0) ON CONFLICT(id) DO NOTHING`).bind(q.id, k),
    env.DB.prepare(`UPDATE glo_build SET at = ?, n = n + 1 WHERE id = ? AND k = ? AND ok = 0 AND at < ? AND n < ?`).bind(now, q.id, k, now - AGAIN, TRIES)]));
  const go = yes.filter((q, i) => r[i * 2 + 1].meta.changes); if (!go.length || !(await take(env, k, "i", DAY_MAX, DAY_MAX))) return true;
  try {
    const a = await fetch((env.GLO_BUILD_URL || "https://api.anthropic.com") + `/v1/claude_code/routines/${TASK}/fire`, { method: "POST", headers: { authorization: "Bearer " + env.GLO_BUILD_TOKEN, "anthropic-version": "2023-06-01", "anthropic-beta": "experimental-cc-routine-2026-04-01", "content-type": "application/json" }, body: "{}", signal: AbortSignal.timeout(9000) });
    if (!a.ok) { console.log("glo build", a.status, (await a.text()).slice(0, 160)); return true; }
    await a.body?.cancel(); await env.DB.batch(go.map((q) => env.DB.prepare(`UPDATE glo_build SET ok = 1 WHERE id = ?`).bind(q.id)));
  } catch (e) { console.log("glo build", String(e && e.message).slice(0, 120)); }
  return true;
}
