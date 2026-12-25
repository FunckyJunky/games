// glo_dav.js: their own Glovia music for other music players (jetAudio, VLC, foobar2000...): a WebDAV folder that can only be read.
//   https://error.blue/dav   user: anything   password: made on Glovia's Music page (POST /api/glo/music {door: 1}; {door: 0} takes it away)
// The password opens nothing but the songs: not the journal, not the private code, and nothing can be changed or removed with it. Only its hash is kept (D1 glo_dav).
//   OPTIONS PROPFIND GET HEAD   /dav/All songs/...  /dav/Artists/<name>/...  /dav/Moods/<mood>/...
import { songsOf, sendSong } from "./glo_music.js";
const A = "abcdefghjkmnpqrstuvwxyz23456789", H = { "cache-control": "private, no-store", "x-robots-tag": "noindex", "x-content-type-options": "nosniff" };
const hash = async (s) => [...new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode("glovia music door " + s)))].map((x) => x.toString(16).padStart(2, "0")).join("");
const plain = (s) => String(s || "").toLowerCase().replace(/[^a-z0-9]/g, "");
let ready = null; const table = (env) => (ready ||= env.DB.prepare(`CREATE TABLE IF NOT EXISTS glo_dav (h TEXT PRIMARY KEY, k TEXT NOT NULL, at INTEGER NOT NULL)`).run().catch((e) => { ready = null; throw e; }));

/** a new password (the old one stops at once), or none */
export async function door(env, k, open) {
  await table(env); let pass = ""; const drop = env.DB.prepare(`DELETE FROM glo_dav WHERE k = ?`).bind(k);
  if (!open) { await drop.run(); return { ok: true }; }
  while (pass.length < 15) { const x = crypto.getRandomValues(new Uint8Array(1))[0]; if (x < 248) pass += A[x % 31]; }
  await env.DB.batch([drop, env.DB.prepare(`INSERT INTO glo_dav (h, k, at) VALUES (?, ?, ?)`).bind(await hash(pass), k, Date.now())]);
  return { ok: true, pass: pass.replace(/(.{5})(?=.)/g, "$1-") };
}
export const hasDoor = async (env, k) => { await table(env); return !!(await env.DB.prepare(`SELECT 1 AS x FROM glo_dav WHERE k = ?`).bind(k).first()); };

const name = (s) => String(s || "").replace(/[\\/:*?"<>|\u0000-\u001f]+/g, " ").replace(/\s+/g, " ").replace(/^[. ]+|[. ]+$/g, "").slice(0, 110).trim() || "Unknown";
/** the folders: {path: {dir}} or {path: song}. A name that is there already gets a number */
function tree(songs) {
  const T = new Map(), low = new Set(), kids = new Map(), put = (dir, n, v, ext = "") => { let p = `${dir}/${n}${ext}`; for (let i = 2; low.has(p.toLowerCase()); i++) p = `${dir}/${n} (${i})${ext}`; low.add(p.toLowerCase()); T.set(p, v); (kids.get(dir) || kids.set(dir, []).get(dir)).push(p); return p; };
  T.set("", { dir: 1 }); const all = put("", "All songs", { dir: 1 }), art = put("", "Artists", { dir: 1 }), moo = put("", "Moods", { dir: 1 }), F = new Map();
  const into = (root, n) => { const q = `${root}/${n.toLowerCase()}`; if (!F.has(q)) F.set(q, put(root, n, { dir: 1 })); return F.get(q); };
  for (const s of songs) { const file = name(s.a ? `${s.a} - ${s.t}` : s.t).normalize("NFC"); put(all, file, s, ".mp3"); put(into(art, name(s.a || "Unknown").normalize("NFC")), name(s.t).normalize("NFC"), s, ".mp3"); if (s.m) put(into(moo, s.m[0].toUpperCase() + s.m.slice(1)), file, s, ".mp3"); }
  return { T, kids };
}
const seen = new Map();   // a player asks for a song in many pieces: the list is kept for a minute
async function listOf(env, k, fresh, life = 60e3) { const c = seen.get(k); if (c && !fresh && Date.now() - c.at < life) return c; const x = { at: Date.now(), ...tree(await songsOf(env, k)) }; if (seen.size > 30) seen.clear(); seen.set(k, x); return x; }
const esc = (s) => s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;"), href = (p, dir) => "/dav" + p.split("/").map(encodeURIComponent).join("/") + (dir ? "/" : "");
const entry = (p, v) => `<D:response><D:href>${esc(href(p, v.dir))}</D:href><D:propstat><D:prop><D:displayname>${esc(p.split("/").pop() || "Glovia music")}</D:displayname>${v.dir ? "<D:resourcetype><D:collection/></D:resourcetype>" : `<D:resourcetype/><D:getcontentlength>${v.n}</D:getcontentlength><D:getcontenttype>audio/mpeg</D:getcontenttype><D:getetag>"${v.id.slice(0, 32)}${v.v ? "-" + v.v.toString(36) : ""}"</D:getetag><D:creationdate>${new Date(v.at).toISOString()}</D:creationdate><D:getlastmodified>${new Date(Math.max(v.at, v.v || 0)).toUTCString()}</D:getlastmodified>`}</D:prop><D:status>HTTP/1.1 200 OK</D:status></D:propstat></D:response>`;

export async function handleDav(request, env, url) {
  const m = request.method, say = (s, t, h) => new Response(m === "HEAD" ? null : t, { status: s, headers: { "content-type": "text/plain; charset=utf-8", ...H, ...h } });
  if (m === "OPTIONS") return new Response(null, { status: 200, headers: { ...H, DAV: "1", Allow: "OPTIONS, PROPFIND, GET, HEAD", "MS-Author-Via": "DAV" } });
  let pass = ""; try { const a = /^Basic\s+(.+)$/i.exec(request.headers.get("authorization") || ""); if (a) { const t = new TextDecoder().decode(Uint8Array.from(atob(a[1].trim()), (c) => c.charCodeAt(0))); pass = plain(t.slice(t.indexOf(":") + 1)); } } catch (e) { pass = ""; }
  await table(env); const w = pass.length === 15 ? await env.DB.prepare(`SELECT k FROM glo_dav WHERE h = ?`).bind(await hash(pass)).first() : null;
  if (!w) return say(401, "Glovia's music asks for the password from her Music page.", { "WWW-Authenticate": 'Basic realm="Glovia music", charset="UTF-8"' });
  if (!["PROPFIND", "GET", "HEAD"].includes(m)) return say(403, "This music can only be played here, not changed.");
  if (!env.MUSIC) return say(503, "The music storage is not switched on yet.");
  let p; try { p = decodeURIComponent(url.pathname.slice(4)).normalize("NFC").replace(/\/+$/, ""); } catch (e) { return say(400, "That address is not right."); }
  let L = await listOf(env, w.k, m === "PROPFIND" && !p, m === "PROPFIND" ? 4e3 : 60e3), v = L.T.get(p); if (!v) { L = await listOf(env, w.k, true); v = L.T.get(p); } if (!v) return say(404, "There is nothing with that name.");
  if (m === "PROPFIND") { const kids = v.dir && request.headers.get("depth") !== "0" ? (L.kids.get(p) || []) : []; return new Response(`<?xml version="1.0" encoding="utf-8"?>\n<D:multistatus xmlns:D="DAV:">${[p, ...kids].map((x) => entry(x, L.T.get(x))).join("")}</D:multistatus>`, { status: 207, headers: { ...H, DAV: "1", "content-type": "application/xml; charset=utf-8" } }); }
  return v.dir ? say(200, (L.kids.get(p) || []).map((x) => x.split("/").pop()).join("\n")) : sendSong(request, env, w.k, v.id, true);
}
export async function burnDoor(env, k) { await table(env); await env.DB.prepare(`DELETE FROM glo_dav WHERE k = ?`).bind(k).run(); seen.delete(k); }
