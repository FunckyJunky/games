// C3 boards (ERROR-LINK, esp32/C3Link): what each board says about itself, so it can be seen from afar (by Claude in
// a chat, which can't look at the boards): its app and build, WiFi, radio channel, signal, and a line of its own.
//   POST /api/c3/status  {id, name, app, build, chan, ssid, bssid, wch, rssi, ip, up, heap, diag}   every 30 s per board
//   GET  /api/c3/status  the boards heard from in the last day, newest first
// The WiFi's name and the router's address are kept only as a short hash: enough to see whether two boards are on
// the same WiFi, nothing more.
let ready = null;
function tables(env) {
  if (!ready) {
    ready = env.DB.prepare(`CREATE TABLE IF NOT EXISTS c3_status (id TEXT PRIMARY KEY, at INTEGER NOT NULL, data TEXT NOT NULL)`).run()
      .catch((e) => { ready = null; throw e; });
  }
  return ready;
}
const json = (o, status = 200) => new Response(JSON.stringify(o), { status, headers: { "content-type": "application/json", "cache-control": "no-store", "access-control-allow-origin": "*" } });
const str = (v, n) => String(v ?? "").replace(/[\u0000-\u001f]/g, "").slice(0, n);
const num = (v, lo, hi) => { const x = Math.round(Number(v)); return Number.isFinite(x) ? Math.max(lo, Math.min(hi, x)) : null; };
async function short(s) {
  if (!s) return "";
  const h = new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode("c3:" + s)));
  return [...h.slice(0, 3)].map((b) => b.toString(16).padStart(2, "0")).join("");
}

export async function handleC3(request, env, url) {
  if (url.pathname !== "/api/c3/status") return json({ error: "not found" }, 404);
  await tables(env);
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
