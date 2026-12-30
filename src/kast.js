// kast.js: notifications of the owner's WORKSHOP (error.blue/kast). Every project_update that a chat gives to Glovia
// (src/glo_claude.js) goes to the owner's phones within seconds, and into a short list that the web app shows.
//   POST   /api/kast/phone {endpoint, keys}   this phone wants them      DELETE /api/kast/phone {endpoint}   not any more
//   GET    /api/kast/news                     the newest lines           POST   /api/kast/try                a test message
// Every call has x-kast: SHA-256 of "kast-meldingen:" + the key behind the # of the link. Only the hash of that hash is here.
// Whose updates: settings "kast.owner" in D1 = SHA-256 of the owner's Glovia id. Without it nothing is sent.
const TOKEN = "5c9aa4b9a07af71ef3440c510c83d2b7d441a0c04b5d98c25224af901ba76629", PHONES = 6, KEEP = 60;
let PUSH = null; export function setKastPush(p) { PUSH = p; }
const json = (o, status = 200) => new Response(JSON.stringify(o), { status, headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" } });
const sha = async (s) => [...new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(s)))].map((b) => b.toString(16).padStart(2, "0")).join("");
let ready = null;
const tables = (env) => (ready ||= env.DB.batch([
  env.DB.prepare("CREATE TABLE IF NOT EXISTS settings (k TEXT PRIMARY KEY, v TEXT NOT NULL)"),
  env.DB.prepare("CREATE TABLE IF NOT EXISTS kast_phone (endpoint TEXT PRIMARY KEY, p256dh TEXT NOT NULL, auth TEXT NOT NULL, at INTEGER NOT NULL)"),
  env.DB.prepare("CREATE TABLE IF NOT EXISTS kast_news (id INTEGER PRIMARY KEY AUTOINCREMENT, at INTEGER NOT NULL, p TEXT NOT NULL, x TEXT NOT NULL)"),
]).catch((e) => { ready = null; throw e; }));
const line = (s, n) => String(s || "").replace(/\s+/g, " ").trim().slice(0, n);

async function ring(env, msg) {
  const { results } = await env.DB.prepare("SELECT endpoint, p256dh, auth FROM kast_phone").all();
  const got = await Promise.allSettled((results || []).map(async (s) => {
    const st = await PUSH.send(env, s, msg);
    if (st === 404 || st === 410) await env.DB.prepare("DELETE FROM kast_phone WHERE endpoint = ?").bind(s.endpoint).run();
    return st;
  }));
  return got.filter((g) => g.status === "fulfilled" && g.value >= 200 && g.value < 300).length;
}
/** a chat told Glovia about a project; k = the Glovia id it belongs to */
export async function kastTell(env, k, project, status) {
  const p = line(project, 60), x = line(status, 400); if (!p || !x) return 0;
  await tables(env);
  const own = await env.DB.prepare("SELECT v FROM settings WHERE k = 'kast.owner'").first(); if (!own || own.v !== await sha(k)) return 0;
  await env.DB.prepare("INSERT INTO kast_news (at, p, x) VALUES (?, ?, ?)").bind(Date.now(), p, x).run();
  await env.DB.prepare("DELETE FROM kast_news WHERE id <= (SELECT MAX(id) FROM kast_news) - ?").bind(KEEP).run();
  return PUSH ? ring(env, { title: p, body: x.length > 180 ? x.slice(0, 177) + "..." : x, url: "/kast/" }) : 0;
}
export async function handleKast(request, env, url) {
  if (await sha(request.headers.get("x-kast") || "") !== TOKEN) return json({ error: "not found" }, 404);
  await tables(env);
  const what = url.pathname.slice("/api/kast/".length), m = request.method;
  if (what === "news" && m === "GET") return json({ news: (await env.DB.prepare("SELECT at, p, x FROM kast_news ORDER BY id DESC LIMIT 20").all()).results });
  if (what === "try" && m === "POST") return json({ ok: true, phones: PUSH ? await ring(env, { title: "Workshop", body: "Meldingen staan aan.", url: "/kast/" }) : 0 });
  if (what !== "phone") return json({ error: "not found" }, 404);
  let b; try { b = await request.json(); } catch { return json({ error: "bad request" }, 400); }
  const e = String(b.endpoint || ""), k = b.keys || {};
  if (m === "DELETE") { await env.DB.prepare("DELETE FROM kast_phone WHERE endpoint = ?").bind(e).run(); return json({ ok: true }); }
  if (m !== "POST") return json({ error: "use POST or DELETE" }, 405);
  if (!PUSH || !PUSH.ok(env, e) || !/^[A-Za-z0-9_-]{80,100}$/.test(k.p256dh || "") || !/^[A-Za-z0-9_-]{16,32}$/.test(k.auth || "")) return json({ error: "sub" }, 400);
  await env.DB.prepare("INSERT OR REPLACE INTO kast_phone (endpoint, p256dh, auth, at) VALUES (?, ?, ?, ?)").bind(e, k.p256dh, k.auth, Date.now()).run();
  await env.DB.prepare("DELETE FROM kast_phone WHERE endpoint NOT IN (SELECT endpoint FROM kast_phone ORDER BY at DESC LIMIT ?)").bind(PHONES).run();
  return json({ ok: true });
}
