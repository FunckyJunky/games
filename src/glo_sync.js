// glo_sync.js: the log of every sync of the FunKey S, for error.blue/glovia: when, how (cable with error.sync, sound, or the settings in the app), what came home and what went along.
//   GET /api/glo/synclog -> {ok, items: [{at, how: "kabel"|"geluid"|"app"|"eerder", came: [words], days, gave: {film, replies, days}, set: [names]}]}   newest first
// One plug-in is a few calls (src/glo_funkey.js, src/online.js): calls of the same kind within four minutes are one line. Only in the database, under the person's own code.
let ready = null; const table = (env) => (ready ||= env.DB.prepare(`CREATE TABLE IF NOT EXISTS glo_sync (k TEXT NOT NULL, at INTEGER NOT NULL, how TEXT NOT NULL, x TEXT NOT NULL, PRIMARY KEY (k, at))`).run().catch((e) => { ready = null; throw e; }));
const uniq = (a, b, n) => [...new Set([...(a || []), ...(b || [])])].slice(0, n);
export async function noteSync(env, k, how, o = {}) {
  try { await table(env); const now = Date.now(), l = await env.DB.prepare(`SELECT at, how, x FROM glo_sync WHERE k = ? AND how = ? ORDER BY at DESC LIMIT 1`).bind(k, how).first(), old = l && now - l.at < 4 * 60e3 ? JSON.parse(l.x) : null;
    const x = { came: uniq(old?.came, (o.came || []).map((s) => String(s).slice(0, 240)), 120), days: uniq(old?.days, o.days, 60), gave: o.gave || old?.gave || null, set: uniq(old?.set, o.set, 40) }, s = JSON.stringify(x);
    if (old) await env.DB.prepare(`UPDATE glo_sync SET x = ? WHERE k = ? AND at = ?`).bind(s, k, l.at).run(); else await env.DB.prepare(`INSERT OR REPLACE INTO glo_sync (k, at, how, x) VALUES (?, ?, ?, ?)`).bind(k, now, how, s).run();
    if (!old) await env.DB.prepare(`DELETE FROM glo_sync WHERE k = ? AND at < (SELECT MIN(at) FROM (SELECT at FROM glo_sync WHERE k = ? ORDER BY at DESC LIMIT 400))`).bind(k, k).run(); } catch (e) { console.log("glo sync", String(e && e.message || e).slice(0, 120)); }
}
/** what a moment from the FunKey holds, piece by piece, without the words in front */
export const pieces = (x) => String(x || "").replace(/^On their [^:]*: /, "").split("; ").filter(Boolean);
export async function syncLog(env, k, data) {
  await table(env); const L = ((await env.DB.prepare(`SELECT at, how, x FROM glo_sync WHERE k = ? ORDER BY at DESC LIMIT 400`).bind(k).all()).results || []).map((r) => ({ at: r.at, how: r.how, ...JSON.parse(r.x) }));
  // from before there was a log: what came from the FunKey still carries the time it came in
  const first = Math.min(Infinity, ...L.filter((r) => r.how !== "app").map((r) => r.at)) - 1000, G = []; for (const m of ((data && data.moments) || []).filter((m) => m && m.fk && !m.del && /^On their FunKey/.test(m.x || "") && m.at < first).sort((a, b) => a.at - b.at)) { let g = G.at(-1); if (!g || m.at - g.last > 4 * 60e3) G.push(g = { at: m.at, how: "eerder", came: [], days: [] }); g.last = m.at; g.came.push(...pieces(m.x)); g.days = uniq(g.days, [new Date(m.t).toISOString().slice(0, 10)], 60); }
  return [...L, ...G.reverse().map(({ last, ...g }) => ({ ...g, came: g.came.slice(0, 120) }))].sort((a, b) => b.at - a.at);
}
