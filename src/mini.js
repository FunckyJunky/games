// The mini board (Waveshare ESP32-C6-Touch-LCD-1.47, error.blue/mini): programs over WiFi, for boards that got a program
// WITH "wifi sync" (a build with MINI_WIFI, esp32/libraries/MiniBoard/src/MiniWifi.h).
// Every board makes a random 128-bit key; the page reads it once over the USB cable. Both send it as x-mini-key; only its
// SHA-256 is kept here. There is no list of boards: without the key you can't see or change one.
//   GET  /api/mini/next?app&v&id&rssi&done[&err]   the board, every 10 s: {n, app, ver, path, size, md5}, or {n: 0}
//   GET  /api/mini/board                           the page: {ago, app, ver, id, rssi, err, want, wantAt, done}
//   POST /api/mini/send {app}                      the page: put this program (public/mini/programs.json, "wifi") on it
let ready = null;
const tables = (env) => ready || (ready = env.DB.prepare(`CREATE TABLE IF NOT EXISTS mini_board (k TEXT PRIMARY KEY, at INTEGER NOT NULL, data TEXT NOT NULL, want TEXT NOT NULL DEFAULT '', n INTEGER NOT NULL DEFAULT 0)`)
  .run().catch((e) => { ready = null; throw e; }));
const json = (o, status = 200) => new Response(JSON.stringify(o), { status, headers: { "content-type": "application/json", "cache-control": "no-store" } });
const str = (v, n) => String(v ?? "").replace(/[^\x20-\x7e]/g, "").slice(0, n);

async function program(env, url, id) {
  const r = await env.ASSETS.fetch(new Request(new URL("/mini/programs.json", url)));
  const p = r.ok ? ((await r.json()).programs || []).find((x) => x.id === id) : null;
  return p && p.wifi ? { app: p.id, ver: p.version, path: "/mini/" + p.wifi.path, size: p.wifi.size, md5: p.wifi.md5 } : null;
}

export async function handleMini(request, env, url) {
  const key = request.headers.get("x-mini-key") || "";
  if (!/^[0-9a-f]{32}$/.test(key)) return json({ error: "no key" }, 401);
  const k = [...new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode("mini:" + key)))].map((b) => b.toString(16).padStart(2, "0")).join("");
  await tables(env);
  const row = await env.DB.prepare(`SELECT at, data, want, n FROM mini_board WHERE k = ?1`).bind(k).first();
  const now = Date.now(), q = url.searchParams;
  if (url.pathname === "/api/mini/next" && request.method === "GET") {
    const d = { app: str(q.get("app"), 24), ver: str(q.get("v"), 12), id: str(q.get("id"), 8), rssi: Math.max(-127, Math.min(0, Number(q.get("rssi")) | 0)), done: Math.max(0, Number(q.get("done")) | 0), err: str(q.get("err"), 48) };
    if (!row) {                                              // a new board; old ones that never came back make room
      await env.DB.prepare(`DELETE FROM mini_board WHERE at < ?1`).bind(now - 90 * 86400000).run();
      const c = await env.DB.prepare(`SELECT COUNT(*) AS c FROM mini_board`).first();
      if (c.c >= 500) return json({ error: "full" }, 503);
    }
    const old = row ? JSON.parse(row.data) : {}, same = row && ["app", "ver", "done", "err"].every((x) => old[x] === d[x]);
    if (!same || now - row.at > 25000) await env.DB.prepare(`INSERT INTO mini_board (k, at, data) VALUES (?1, ?2, ?3) ON CONFLICT(k) DO UPDATE SET at = ?2, data = ?3`).bind(k, now, JSON.stringify(d)).run();
    if (!row || !row.want || row.n <= d.done) return json({ n: 0 });
    const p = await program(env, url, row.want);
    return json(p ? { n: row.n, ...p } : { n: 0 });
  }
  if (!row) return json({ error: "this board hasn't been online yet" }, 404);
  if (url.pathname === "/api/mini/board" && request.method === "GET") return json({ ...JSON.parse(row.data), ago: Math.round((now - row.at) / 1000), want: row.want, n: row.n });
  if (url.pathname === "/api/mini/send" && request.method === "POST") {
    let b = {}; try { b = await request.json(); } catch { return json({ error: "bad json" }, 400); }
    const p = await program(env, url, str(b.app, 24));
    if (!p) return json({ error: "that program can't go over WiFi" }, 400);
    const n = Math.max(Math.floor(now / 1000), row.n + 1);
    await env.DB.prepare(`UPDATE mini_board SET want = ?2, n = ?3 WHERE k = ?1`).bind(k, p.app, n).run();
    return json({ ok: true, n, ...p });
  }
  return json({ error: "not found" }, 404);
}
