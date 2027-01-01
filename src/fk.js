// fk.js: every FunKey S with error.dos HOME has its own page (error.blue/my/#id, public/my). The FunKey makes a code of 8 letters by itself
// (tools/myfunkey/link.h). key = PBKDF2(code): 32 bytes, only who typed the code has it. id = the first 80 bits of SHA-256(key), in the QR.
// So the QR shows which page it is, and only the code opens it. Nothing else about its owner is kept: no name, no address, no account.
//   POST /api/fk {key}            -> {id, set, seen, by}
//   POST /api/fk {key, set}       -> the same, after keeping the choices
//   GET  /api/fk/done/<id>?by=dock -> {ok}: that sync is done. "by" is "dock" or "web" while it goes on and "dock ok" or "web ok" after it
//   GET  /api/fk/cat/<id>?by=dock -> the catalog of error.blue/funkey with this FunKey's choices done: the dock (esp32/DockInstaller/main/sync.c)
//                                    and the page's SYNC NOW read it. "my" holds news, fw, and the start screen with the time it was chosen.
const AL = "0123456789abcdefghjkmnpqrstvwxyz", ID = /^[0-9a-hjkmnp-tv-z]{16}$/, FRONTS = ["errordos", "pocketdos", "pocketdos2", "skullray"];
// not for everybody: the owner's own Glovia
export const OWN = new Set(["erroroffline"]);
const out = (o, s = 200) => new Response(JSON.stringify(o), { status: s, headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" } });
const ids = (a) => [...new Set(Array.isArray(a) ? a.filter((x) => typeof x === "string" && /^[a-z0-9._-]{1,48}$/.test(x)) : [])].slice(0, 300);

/** what a page may send -> what is kept */
export function clean(s, old = {}, now = Date.now()) {
  s = s && typeof s === "object" ? s : {};
  const sec = Math.floor(now / 1000), off = ids(s.off), again = {};
  for (const [k, v] of Object.entries(old.again || {})) if (/^[a-z0-9._-]{1,48}$/.test(k) && v > 0 && !off.includes(k)) again[k] = v;
  for (const k of ids(old.off)) if (!off.includes(k)) again[k] = sec;   // turned on again: put it back, even if it was taken off the FunKey
  const front = FRONTS.includes(s.front) ? s.front : "";
  return { off, again, auto: s.auto !== false, known: s.auto === false ? ids(s.known) : [], news: s.news !== false, fw: s.fw !== false, front, frontAt: !front ? 0 : front === old.front ? old.frontAt || sec : sec };
}
/** the catalog for one FunKey */
export function pick(cat, home, set) {
  const s = clean(set, set), off = new Set(s.off), known = new Set(s.known);
  return { device: cat.device, updated: cat.updated, programs: (cat.programs || []).filter((p) => !OWN.has(p.id) && !off.has(p.id) && (s.auto || known.has(p.id))).map((p) => (s.again[p.id] ? { ...p, again: s.again[p.id] } : p)), firmware: home?.firmware || [], my: { news: s.news ? 1 : 0, fw: s.fw ? 1 : 0, front: s.front, frontAt: s.frontAt } };
}
export async function idOf(hex) {
  if (!/^[0-9a-f]{64}$/.test(String(hex))) return "";
  const h = new Uint8Array(await crypto.subtle.digest("SHA-256", Uint8Array.from(hex.match(/../g), (x) => parseInt(x, 16))));
  let n = 0n; for (let i = 0; i < 10; i++) n = (n << 8n) | BigInt(h[i]);
  return Array.from({ length: 16 }, (_, i) => AL[Number((n >> BigInt(75 - 5 * i)) & 31n)]).join("");
}
let made;
const table = (env) => (made ||= env.DB.prepare("CREATE TABLE IF NOT EXISTS fk_my (id TEXT PRIMARY KEY, at INTEGER NOT NULL, data TEXT NOT NULL, seen INTEGER NOT NULL DEFAULT 0, seenby TEXT NOT NULL DEFAULT '')").run().catch((e) => { made = null; throw e; }));
const asset = async (env, request, p) => { const r = await env.ASSETS.fetch(new Request(new URL(p, request.url))); return r.ok ? r.json() : null; };

export async function handleFk(request, env, url) {
  const d = /^\/api\/fk\/done\/([^/]+)$/.exec(url.pathname);
  if (d) {
    const by = url.searchParams.get("by"); if (!ID.test(d[1]) || (by !== "dock" && by !== "web")) return out({ error: "bad id" }, 400);
    await table(env); await env.DB.prepare("UPDATE fk_my SET seen = ?, seenby = ? WHERE id = ?").bind(Date.now(), by + " ok", d[1]).run(); return out({ ok: true });
  }
  const m = /^\/api\/fk\/cat\/([^/]+)$/.exec(url.pathname);
  if (m) {
    if (request.method !== "GET" && request.method !== "HEAD") return out({ error: "use GET" }, 405);
    if (!ID.test(m[1])) return out({ error: "bad id" }, 400);
    await table(env);
    const [row, cat, home] = await Promise.all([env.DB.prepare("SELECT data FROM fk_my WHERE id = ?").bind(m[1]).first(), asset(env, request, "/funkey/catalog.json"), asset(env, request, "/funkey/home.json")]);
    if (!cat) return out({ error: "no catalog" }, 503);
    const by = url.searchParams.get("by");
    if (row && (by === "dock" || by === "web")) await env.DB.prepare("UPDATE fk_my SET seen = ?, seenby = ? WHERE id = ?").bind(Date.now(), by, m[1]).run();
    return out(pick(cat, home, row ? JSON.parse(row.data) : {}));
  }
  if (url.pathname !== "/api/fk") return out({ error: "not found" }, 404);
  if (request.method !== "POST") return out({ error: "use POST" }, 405);
  const text = await request.text(); if (text.length > 20000) return out({ error: "too big" }, 413);
  let b; try { b = JSON.parse(text); } catch { return out({ error: "send JSON" }, 400); }
  const id = await idOf(b?.key); if (!id) return out({ error: "bad key" }, 400);
  await table(env);
  const row = await env.DB.prepare("SELECT data, seen, seenby FROM fk_my WHERE id = ?").bind(id).first();
  let set = row ? JSON.parse(row.data) : clean({});
  if (b.ask) return out({ id, known: !!row });   // typed without the QR: is there a page with this code, or is it new (or a slip)?
  if (b.set || !row) {   // a page that was opened exists, so it can say when it was synced
    if (!row && (await env.DB.prepare("SELECT COUNT(*) AS n FROM fk_my WHERE at > ?").bind(Date.now() - 864e5).first()).n > 2000) return out({ error: "Too busy today. Try again tomorrow." }, 429);
    if (b.set) set = clean(b.set, set);
    await env.DB.prepare("INSERT INTO fk_my (id, at, data) VALUES (?, ?, ?) ON CONFLICT (id) DO UPDATE SET at = excluded.at, data = excluded.data").bind(id, Date.now(), JSON.stringify(set)).run();
  }
  return out({ id, set, seen: row?.seen || 0, by: row?.seenby || "" });
}
