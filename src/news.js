// news.js: the NEWS app (public/cube/apps/news.js) and NEWS-CUBE (esp32/NewsCube) on error.blue.
// The daily paper itself is a plain file (public/news/today.json + public/news/days/), written each morning by a
// scheduled Claude task (esp32/NewsCube/DAILY.md). This file only adds what a cube can't get from a file: the weather.
//
//   GET /api/news/weather?lat=52.15&lon=12.85
//     -> {ok, at, tz, now: {t, f, c, w, d, p}, h0, t: [], p: [], r: [], c: [], w: [], d: [], days: [{d, hi, lo, c, p, r, w, sr, ss}]}
//        now: temperature, feels like, WMO weather code, wind km/h, day (1) or night (0), rain mm
//        h0: the first hour of the hourly arrays (local time, today 00:00), then one value an hour for 7 days:
//        t temperature, p chance of rain %, r rain in tenths of a mm, c weather code, w wind km/h, d day 1 / night 0
//        days: date, high, low, code, chance of rain %, rain mm, wind max km/h, sunrise, sunset (HH:MM)
//     From Open-Meteo (free, no key), kept 20 minutes per place (rounded to ~1 km) in Cloudflare's cache.
//
//   GET /api/news/funkey -> text/plain: the paper and the weather as the FunKey's News/edition.txt (error.sync's format),
//     for the error.sync dock (esp32/DockInstaller). ?lat=&lon=&place= for another place's weather.
//
//   GET /api/news/say?d=2026-11-30&id=spain-vote
//     -> audio/mpeg: that story read aloud (the headline, then the story; a thing to learn: its title, then the fact).
//        Only stories in that day's paper (public/news/days/DATE.json). A man's voice, sometimes a woman's (about 1 in
//        3, picked by the story, so it's always the same one; "voice": "m" / "f" in the story decides it), Deepgram
//        Aura on Workers AI (~$0.015 per 1000 letters: a paper is ~5000). Made once, then kept 30 days in the cache.
//        NEWS-CUBE downloads them every morning (C:\appdata\news\DATE_<id>.mp3) and the NEWS app plays them.

const OM = "https://api.open-meteo.com/v1/forecast";
const KEEP_S = 1200;

function json(data, status = 200, maxAge = 0) {
  return new Response(JSON.stringify(data), {
    status,
    headers: {
      "content-type": "application/json; charset=utf-8",
      "cache-control": maxAge ? `public, max-age=${maxAge}` : "no-store",
      "access-control-allow-origin": "*",
    },
  });
}

const r1 = (v) => (v == null || !Number.isFinite(+v) ? null : Math.round(v * 10) / 10);
const r0 = (v) => (v == null || !Number.isFinite(+v) ? null : Math.round(v));
const hm = (s) => (typeof s === "string" && s.length >= 16 ? s.slice(11, 16) : "");

// Open-Meteo's answer -> the small form the cube reads (about 6 KB for 7 days)
export function compactWeather(o) {
  const c = o.current || {}, h = o.hourly || {}, d = o.daily || {};
  const days = (d.time || []).map((day, i) => ({
    d: day,
    hi: r1(d.temperature_2m_max?.[i]), lo: r1(d.temperature_2m_min?.[i]),
    c: r0(d.weather_code?.[i]), p: r0(d.precipitation_probability_max?.[i]) ?? 0,
    r: r1(d.precipitation_sum?.[i]) ?? 0, w: r0(d.wind_speed_10m_max?.[i]),
    sr: hm(d.sunrise?.[i]), ss: hm(d.sunset?.[i]),
  }));
  return {
    ok: true,
    at: c.time || "",
    tz: o.timezone || "",
    now: { t: r1(c.temperature_2m), f: r1(c.apparent_temperature), c: r0(c.weather_code), w: r0(c.wind_speed_10m), d: c.is_day ?? 1, p: r1(c.precipitation) ?? 0 },
    h0: (h.time || [])[0] || "",
    t: (h.temperature_2m || []).map(r1),
    p: (h.precipitation_probability || []).map((v) => r0(v) ?? 0),
    r: (h.precipitation || []).map((v) => Math.round((+v || 0) * 10)),
    c: (h.weather_code || []).map(r0),
    w: (h.wind_speed_10m || []).map(r0),
    d: (h.is_day || []).map((v) => (v ? 1 : 0)),
    days,
  };
}

async function weather(url, ctx) {
  const lat = Number(url.searchParams.get("lat")), lon = Number(url.searchParams.get("lon"));
  if (!Number.isFinite(lat) || !Number.isFinite(lon) || Math.abs(lat) > 90 || Math.abs(lon) > 180) return json({ ok: false, error: "give lat and lon" }, 400);
  const la = lat.toFixed(2), lo = lon.toFixed(2);
  const key = new Request(`https://error.blue/api/news/weather?lat=${la}&lon=${lo}&v=1`);
  const cache = caches.default;
  const hit = await cache.match(key);
  if (hit) return hit;
  const q = new URLSearchParams({
    latitude: la, longitude: lo, timezone: "auto", forecast_days: "7", wind_speed_unit: "kmh",
    current: "temperature_2m,apparent_temperature,weather_code,wind_speed_10m,is_day,precipitation",
    hourly: "temperature_2m,precipitation_probability,precipitation,weather_code,wind_speed_10m,is_day",
    daily: "weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,precipitation_sum,sunrise,sunset,wind_speed_10m_max",
  });
  let o;
  try {
    const r = await fetch(`${OM}?${q}`, { headers: { "user-agent": "error.blue NEWS-CUBE" } });
    if (!r.ok) return json({ ok: false, error: `open-meteo ${r.status}` }, 502);
    o = await r.json();
  } catch (e) {
    return json({ ok: false, error: "open-meteo did not answer" }, 502);
  }
  const res = json(compactWeather(o), 200, KEEP_S);
  ctx?.waitUntil?.(cache.put(key, res.clone()));
  return res;
}

const MEN = ["angus", "orion", "arcas", "perseus"], WOMEN = ["asteria", "luna", "athena", "stella"];
function voiceFor(d, it) {
  let h = 2166136261;
  for (const ch of d + "/" + it.id) h = Math.imul(h ^ ch.charCodeAt(0), 16777619) >>> 0;
  const woman = it.voice === "f" || (it.voice !== "m" && h % 3 === 0);
  const list = woman ? WOMEN : MEN;
  return list[(h >>> 8) % list.length];
}
function speakable(it, kind) {
  const head = String(kind === "learn" ? it.title || it.headline || "" : it.headline || it.title || "").trim();
  const body = String(kind === "learn" ? it.fact || it.summary || "" : it.summary || "").trim();
  const t = (head && !/[.!?]$/.test(head) ? head + "." : head) + (body ? " " + body : "");
  return t.replace(/\s+/g, " ").slice(0, 1900);
}
async function say(env, url, ctx) {
  const d = url.searchParams.get("d") || "", id = url.searchParams.get("id") || "";
  if (!/^\d{4}-\d\d-\d\d$/.test(d) || !/^[A-Za-z0-9_-]{1,40}$/.test(id)) return json({ ok: false, error: "d=DATE&id=STORY" }, 400);
  const key = new Request(`https://error.blue/api/news/say?d=${d}&id=${id}&v=1`);
  const cache = caches.default;
  const hit = await cache.match(key);
  if (hit) return hit;
  let paper;
  try {
    const r = await env.ASSETS.fetch(new Request(new URL(`/news/days/${d}.json`, url)));
    if (!r.ok) throw new Error(String(r.status));
    paper = await r.json();
  } catch { return json({ ok: false, error: "no paper for " + d }, 404); }
  let it = (paper.news || []).find((x) => x && x.id === id), kind = "news";
  if (!it) { it = (paper.learn || []).find((x) => x && x.id === id); kind = "learn"; }
  if (!it) return json({ ok: false, error: "no story " + id }, 404);
  if (!env.AI) return json({ ok: false, error: "no voice here" }, 503);
  const text = speakable(it, kind), voice = voiceFor(d, it);
  let audio;
  try {
    const r = await env.AI.run("@cf/deepgram/aura-1", { text, speaker: voice, encoding: "mp3" }, { returnRawResponse: true });
    if (r instanceof Response) {
      if (!r.ok) return json({ ok: false, error: "voice: " + r.status + " " + (await r.text()).slice(0, 200) }, 502);
      audio = await r.arrayBuffer();
    } else if (r && typeof r.getReader === "function") audio = await new Response(r).arrayBuffer();
    else if (r && r.audio) audio = Uint8Array.from(atob(r.audio), (c) => c.charCodeAt(0)).buffer;
    else audio = r;
  } catch (e) { return json({ ok: false, error: "voice: " + String((e && e.message) || e).slice(0, 200) }, 502); }
  if (!audio || !audio.byteLength) return json({ ok: false, error: "voice: nothing came back" }, 502);
  const out = new Response(audio, { headers: { "content-type": "audio/mpeg", "content-length": String(audio.byteLength),
    "cache-control": "public, max-age=2592000", "access-control-allow-origin": "*", "x-voice": voice } });
  ctx.waitUntil(cache.put(key, out.clone()));
  return out;
}

// GET /api/news/funkey[?lat=..&lon=..&place=..] -> text/plain: today's paper and the weather as News/edition.txt, in
// error.sync's edition format (see the errorsync and NEWS readmes), so the FunKey's NEWS, PULSE SYNC and pocket.dos read
// it as if error.sync had made it. The error.sync dock (esp32/DockInstaller) puts it on the card. Extra header lines:
// by=error.blue (who made it), paper=<date>, fetched=<unix>; readers skip keys they don't know.
const DESK_RGB = { UKRAINE: "FFD500", WORLD: "4FA3FF", NETHERLANDS: "FF7A00", TECH: "39D98A", LEARN: "C58AFF" };
const WD = ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"];
const MON = ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"];
const one = (v) => String(v ?? "").replace(/\r?\n+/g, "\\n").replace(/[\u0000-\u001f]/g, " ").trim();
const deskId = (cat) => String(cat || "news").toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "") || "news";
const deskName = (cat) => String(cat || "News").toLowerCase().replace(/(^|[\s-])\S/g, (m) => m.toUpperCase());
function deskRgb(cat) {
  if (DESK_RGB[cat]) return DESK_RGB[cat];
  let h = 0;
  for (const ch of String(cat)) h = (h * 31 + ch.charCodeAt(0)) >>> 0;
  return ["FF5A5A", "5AD1FF", "FFB84F", "9DFF5A", "FF7AE0", "7A8CFF"][h % 6];
}

async function fkWeather(lat, lon, ctx) {
  const la = (+lat).toFixed(2), lo = (+lon).toFixed(2);
  const key = new Request(`https://error.blue/api/news/funkey-weather?lat=${la}&lon=${lo}&v=1`);
  const cache = typeof caches !== "undefined" ? caches.default : null;
  const hit = cache && (await cache.match(key));
  if (hit) return hit.json();
  const q = new URLSearchParams({
    latitude: la, longitude: lo, timezone: "auto", forecast_days: "7", wind_speed_unit: "kmh",
    current: "temperature_2m,apparent_temperature,weather_code,is_day,wind_speed_10m,wind_direction_10m,relative_humidity_2m,precipitation",
    hourly: "temperature_2m,weather_code,precipitation_probability,is_day",
    daily: "weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,sunrise,sunset",
  });
  const r = await fetch(`${OM}?${q}`, { headers: { "user-agent": "error.blue FunKey dock" } });
  if (!r.ok) throw new Error("open-meteo " + r.status);
  const o = await r.json();
  if (cache) ctx?.waitUntil?.(cache.put(key, new Response(JSON.stringify(o), { headers: { "cache-control": `public, max-age=${KEEP_S}` } })));
  return o;
}

// the weather block: now=temp|feels|code|isday|wind|winddir|humidity|precip, 24 x hour=h|temp|code|rain%|isday,
// 7 x day=Mon|18 Dec|min|max|code|rain%|sunrise|sunset
export function weatherBlock(o, place) {
  const c = o.current || {}, h = o.hourly || {}, d = o.daily || {};
  const L = ["weather", "place=" + one(place)];
  L.push(`now=${r1(c.temperature_2m) ?? 0}|${r1(c.apparent_temperature) ?? 0}|${r0(c.weather_code) ?? 0}|${c.is_day ? 1 : 0}|` +
    `${r0(c.wind_speed_10m) ?? 0}|${r0(c.wind_direction_10m) ?? 0}|${r0(c.relative_humidity_2m) ?? 0}|${r1(c.precipitation) ?? 0}`);
  const times = h.time || [];
  let i0 = times.findIndex((t) => String(c.time || "").slice(0, 13) === String(t).slice(0, 13));
  if (i0 < 0) i0 = 0;
  for (let i = i0; i < Math.min(times.length, i0 + 24); i++)
    L.push(`hour=${+String(times[i]).slice(11, 13)}|${r1(h.temperature_2m?.[i]) ?? 0}|${r0(h.weather_code?.[i]) ?? 0}|` +
      `${r0(h.precipitation_probability?.[i]) ?? 0}|${h.is_day?.[i] ? 1 : 0}`);
  (d.time || []).slice(0, 7).forEach((day, i) => {
    const [y, m, dd] = String(day).split("-").map(Number), wd = new Date(Date.UTC(y, m - 1, dd)).getUTCDay();
    L.push(`day=${WD[wd]}|${dd} ${MON[m - 1]}|${r1(d.temperature_2m_min?.[i]) ?? 0}|${r1(d.temperature_2m_max?.[i]) ?? 0}|` +
      `${r0(d.weather_code?.[i]) ?? 0}|${r0(d.precipitation_probability_max?.[i]) ?? 0}|${hm(d.sunrise?.[i])}|${hm(d.sunset?.[i])}`);
  });
  L.push("end");
  return L;
}

// the paper -> the header and the story blocks
export function editionFromPaper(paper, nowUnix) {
  const made = String(paper.made || paper.date || "");                    // 2026-12-06T05:40+01:00 (local time)
  let unix = Math.floor(Date.parse(made) / 1000);
  if (!Number.isFinite(unix)) unix = nowUnix;
  const local = made.length >= 16 ? made.slice(0, 10) + " " + made.slice(11, 16) : made;
  const clock = made.length >= 16 ? made.slice(11, 16) : "";
  const items = [];
  (paper.news || []).forEach((it) => it && it.headline && items.push({ ...it, kind: "news" }));
  (paper.learn || []).forEach((it) => it && (it.title || it.headline) && items.push({ ...it, cat: "LEARN", kind: "learn" }));
  const desks = [], seen = new Map();
  for (const it of items) {
    const id = deskId(it.cat);
    if (!seen.has(id)) { seen.set(id, { id, name: deskName(it.cat), rgb: deskRgb(it.cat), n: 0, src: new Set() }); desks.push(seen.get(id)); }
    const dk = seen.get(id);
    dk.n++;
    String(it.source || "").split(/\s*,\s*/).filter(Boolean).forEach((s) => dk.src.add(s));
  }
  const L = ["# today's error.blue paper for the FunKey, in error.sync's edition format", `made=${local}`, `unix=${unix}`,
    `title=error.blue ${one(paper.date)}`, "by=error.blue", `paper=${one(paper.date)}`, `fetched=${nowUnix}`];
  for (const dk of desks) L.push(`desk=${dk.id}|${dk.name}|${dk.rgb}`);
  for (const dk of desks) L.push(`stat=${dk.id}|${dk.n}|${dk.src.size}|0`);
  let n = 0;
  items.forEach((it, i) => {
    const src = String(it.source || "error.blue").split(/\s*,\s*/).filter(Boolean);
    const news = it.kind === "news";
    if (news) n++;
    L.push("story", `id=${one(it.id || "s" + i)}`, `desk=${deskId(it.cat)}`, `src=${one(src[0] || "error.blue")}`,
      `others=${one(src.slice(1).join(", "))}`, `time=${unix}`, `clock=${clock}`,
      `rank=${news ? (1 - (n - 1) / Math.max(1, items.length)).toFixed(2) : "0.20"}`, "tone=0", `cover=${src.length}`,
      `top=${news && n <= 8 ? 1 : 0}`, `head=${one(news ? it.headline : it.title || it.headline)}`,
      `body=${one(news ? it.summary || it.teaser : it.fact || it.teaser)}`, `url=https://error.blue/news/`, "end");
  });
  return L;
}

async function funkeyEdition(request, env, url, ctx) {
  let paper;
  try {
    const r = await env.ASSETS.fetch(new Request(new URL("/news/today.json", url)));
    if (!r.ok) throw new Error(String(r.status));
    paper = await r.json();
  } catch { return new Response("no paper today\n", { status: 503, headers: { "content-type": "text/plain; charset=utf-8", "cache-control": "no-store" } }); }
  const now = Math.floor(Date.now() / 1000);
  const L = editionFromPaper(paper, now);
  const pl = paper.place || {};
  const lat = Number(url.searchParams.get("lat") ?? pl.lat), lon = Number(url.searchParams.get("lon") ?? pl.lon);
  if (Number.isFinite(lat) && Number.isFinite(lon) && Math.abs(lat) <= 90 && Math.abs(lon) <= 180) {
    try { L.push(...weatherBlock(await fkWeather(lat, lon, ctx), url.searchParams.get("place") || pl.name || "")); }
    catch { /* the news without the weather */ }
  }
  return new Response(L.join("\n") + "\n", { headers: { "content-type": "text/plain; charset=utf-8", "cache-control": "no-store", "access-control-allow-origin": "*" } });
}

// GET /news/today.json and /news/days/index.json: the same files, but through the Worker and never kept in a cache.
// They change every morning under the same address, and a cached copy (it ignored ?t=) kept the cubes on an old
// paper (1 Dec 2026: error.blue still gave 30 November's at 06:40).
export async function newsFile(request, env, url) {
  if (request.method !== "GET" && request.method !== "HEAD") return json({ ok: false, error: "use GET" }, 405);
  const r = await env.ASSETS.fetch(new Request(new URL(url.pathname, url), { method: request.method }));
  const h = new Headers(r.headers);
  h.set("cache-control", "no-store");
  h.set("access-control-allow-origin", "*");
  h.delete("etag"); h.delete("last-modified");
  return new Response(request.method === "HEAD" ? null : r.body, { status: r.status, headers: h });
}

export async function handleNews(request, env, url, ctx) {
  if (url.pathname === "/api/news/weather") return weather(url, ctx);
  if (url.pathname === "/api/news/say") return say(env, url, ctx);
  if (url.pathname === "/api/news/funkey") return funkeyEdition(request, env, url, ctx);
  // the paper of the day at an /api/ address: no cache in front of it (the NEWS app reads it from here)
  if (url.pathname === "/api/news/today") return newsFile(request, env, new URL("/news/today.json", url));
  return json({ ok: false, error: "no such thing" }, 404);
}
