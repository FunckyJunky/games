// sleeve.js: SLEEVE (error.blue/sleeve), a YouTube link -> an MP3 with its album art and tags inside.
//
// The work itself (yt-dlp, ffmpeg, the cover art) runs on the owner's own computer, the "station" (the SLEEVE app,
// source in sleeve/ at the top of this repo). Workers can't run yt-dlp or ffmpeg, and YouTube blocks downloads from
// data centres. The station opens a Cloudflare quick tunnel, tells this Worker its address every minute, and this
// Worker passes the page's calls through to it.
//
//   POST /api/sleeve/register {key, url}   the station: "I'm at this address" (every minute; url null = going away)
//   POST /api/sleeve/unlock   {key}        the page: unlock with the station key (an HttpOnly cookie for a year)
//   POST /api/sleeve/lock                  the page: forget the key on this device
//   GET  /api/sleeve/status                {locked:true} | {online:false} | {online:true, ytdlp, ffmpeg, deno}
//   POST /api/sleeve/info {url}            -> the station's /api/info     (title, artist, album, year guesses)
//   GET  /api/sleeve/thumb/<id>            -> the station's /api/thumb    (the thumbnail, black bars trimmed)
//   POST /api/sleeve/convert (form)        -> the station's /api/convert  (starts a job)
//   GET  /api/sleeve/job/<job>             -> the station's /api/job      (stage + progress)
//   GET  /api/sleeve/file/<job>            -> the station's /api/file     (the finished MP3)
//
// The key is only in the station's config.json and in the owner's cookie. This public repo holds its SHA-256.
// New key: put it in the station's config.json and its SHA-256 here.

const KEY_HASH = "b4190f008defe280588699b0bf0d0fb030d7b3a73e960dc282f874af616abf47";
const COOKIE = "sleeve_key";
const ONLINE_MS = 150 * 1000;           // the station says hello every 60 s
const PASS = /^(info|convert|thumb\/[A-Za-z0-9_-]{1,100}|job\/[a-f0-9]{12}|file\/[a-f0-9]{12})$/;
const STATION_URL = /^(https:\/\/[a-z0-9.-]+|http:\/\/(127\.0\.0\.1|localhost):\d{2,5})$/i;

function json(data, status = 200, extra = {}) {
  return new Response(JSON.stringify(data), {
    status, headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store", ...extra },
  });
}
async function sha256hex(text) {
  const buf = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(text));
  return [...new Uint8Array(buf)].map((b) => b.toString(16).padStart(2, "0")).join("");
}
const keyOk = async (k) => typeof k === "string" && k.length >= 20 && k.length <= 100 && (await sha256hex(k)) === KEY_HASH;
function readCookie(request, name) {
  const m = (request.headers.get("Cookie") || "").match(new RegExp("(?:^|;\\s*)" + name + "=([^;]*)"));
  return m ? decodeURIComponent(m[1]) : "";
}

let tableReady = false;
async function db(env) {
  if (!tableReady) {
    await env.DB.prepare("CREATE TABLE IF NOT EXISTS sleeve_station (id TEXT PRIMARY KEY, url TEXT, at INTEGER NOT NULL)").run();
    tableReady = true;
  }
  return env.DB;
}

// where the station is now (cached for 15 s per Worker instance)
let cached = null;
async function station(env) {
  if (cached && Date.now() - cached.read < 15000) return cached.st;
  const row = await (await db(env)).prepare("SELECT url, at FROM sleeve_station WHERE id = 'main'").first();
  const st = row && row.url && Date.now() - row.at < ONLINE_MS ? { url: row.url } : null;
  cached = { st, read: Date.now() };
  return st;
}

const OFFLINE = { online: false, error: "Your SLEEVE station is offline. Start SLEEVE on your laptop (start.bat) and try again." };

export async function handleSleeve(request, env, url) {
  const rest = url.pathname.slice("/api/sleeve/".length);

  if (rest === "register") {
    if (request.method !== "POST") return json({ error: "use POST" }, 405);
    let b; try { b = await request.json(); } catch { return json({ error: "bad request" }, 400); }
    if (!(await keyOk(b.key))) return json({ error: "wrong station key" }, 403);
    const u = b.url == null ? null : String(b.url).replace(/\/+$/, "");
    if (u !== null && !STATION_URL.test(u)) return json({ error: "bad station address" }, 400);
    await (await db(env)).prepare("INSERT INTO sleeve_station (id, url, at) VALUES ('main', ?, ?) ON CONFLICT(id) DO UPDATE SET url = excluded.url, at = excluded.at")
      .bind(u, Date.now()).run();
    cached = null;
    return json({ ok: true });
  }

  if (rest === "unlock") {
    if (request.method !== "POST") return json({ error: "use POST" }, 405);
    let b; try { b = await request.json(); } catch { return json({ error: "bad request" }, 400); }
    const k = String(b.key || "").trim();
    if (!(await keyOk(k))) return json({ ok: false, error: "That key doesn't fit." }, 403);
    return json({ ok: true }, 200, {
      "set-cookie": `${COOKIE}=${encodeURIComponent(k)}; Path=/api/sleeve; Max-Age=31536000; HttpOnly; Secure; SameSite=Lax`,
    });
  }

  if (rest === "lock") {
    return json({ ok: true }, 200, { "set-cookie": `${COOKIE}=; Path=/api/sleeve; Max-Age=0; HttpOnly; Secure; SameSite=Lax` });
  }

  const key = readCookie(request, COOKIE);
  if (!(await keyOk(key))) return json({ locked: true, error: "SLEEVE is locked on this device." }, 401);

  const st = await station(env);
  if (rest === "status") {
    if (!st) return json({ online: false });
    try {
      const r = await fetch(st.url + "/api/status", { headers: { "x-sleeve-key": key } });
      if (!r.ok) throw new Error("status " + r.status);
      return json({ online: true, ...(await r.json()) });
    } catch {
      return json({ online: false });
    }
  }
  if (!PASS.test(rest)) return json({ error: "not found" }, 404);
  if (!st) return json(OFFLINE, 503);

  const headers = new Headers({ "x-sleeve-key": key });
  const ct = request.headers.get("content-type");
  if (ct) headers.set("content-type", ct);
  const hasBody = request.method === "POST" || request.method === "PUT";
  let res;
  try {
    res = await fetch(st.url + "/api/" + rest + url.search, {
      method: request.method, headers, redirect: "manual",
      body: hasBody ? await request.arrayBuffer() : undefined,
    });
  } catch {
    return json(OFFLINE, 503);
  }
  // the tunnel itself answering (station closed): not JSON, a 5xx
  const isJson = (res.headers.get("content-type") || "").includes("json");
  if (res.status >= 502 && !isJson) return json(OFFLINE, 503);

  const out = new Response(res.body, res);
  out.headers.set("cache-control", rest.startsWith("thumb/") && res.ok ? "private, max-age=3600" : "no-store");
  for (const h of ["set-cookie", "server", "cf-ray", "report-to", "nel"]) out.headers.delete(h);
  return out;
}
