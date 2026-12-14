// CROSSFADE (error.blue/mix) and FEED (error.blue/feed): YouTube without an API key.
//
//   GET /api/yt/search?q=daft+punk+one+more+time[&n=20][&len=short|long][&sort=new]
//       -> {q, via, items: [{id, title, channel, dur, live, short, views, ago, age}]}   up to 12 (n: up to 20) videos, best match first
//          len=short: only videos under 4 minutes, len=long: only over 20 minutes (YouTube's own filters)
//          sort=new: newest first (ERROR-TUBE's channel subscriptions); ago = "3 days ago", age = about how many hours
//   GET /api/yt/next?v=VIDEO_ID
//       -> {v, via, items: [...]}   up to 20 videos YouTube puts next to that one ("up next" + end screen), same fields
//
// YouTube is read in two ways, the first that works wins:
//   1. "api": the JSON search the YouTube website itself uses (youtubei/v1/search, videos only)
//   2. "web": the normal results page, with its ytInitialData JSON cut out
// Both are parsed by collect(), which picks up videoRenderer and the newer lockupViewModel blocks.
// Videos whose owner turned off playing on other sites are left out: YouTube's oEmbed answers 401 for those.
// (Some label videos still refuse in the player; the page remembers those and marks them.)
// Each answer stays in the edge cache for 12 hours.

const UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";
const VER = "2.20250101.00.00";
const HDR = { "user-agent": UA, "accept-language": "en-US,en;q=0.9", cookie: "SOCS=CAI; CONSENT=YES+1" };
const VIDEOS_ONLY = "EgIQAQ%3D%3D";
const SP = { any: VIDEOS_ONLY, short: "EgQQARgB", long: "EgQQARgC", new: "CAISAhAB" };   // type = video (+ duration under 4 / over 20 min; new = sorted by upload date)
const MAX = 12;
const KEEP = 12 * 3600;

function json(data, status = 200, maxAge = 0) {
  return new Response(JSON.stringify(data), {
    status,
    headers: { "content-type": "application/json; charset=utf-8", "cache-control": maxAge ? "public, max-age=" + maxAge : "no-store" },
  });
}

const txt = (o) => !o ? "" : typeof o === "string" ? o : o.simpleText || o.content || (o.runs || []).map((r) => r.text).join("");

// "3 days ago" / "Streamed 2 weeks ago" -> about how many hours ago (null when it isn't that kind of text)
const UNIT = { second: 1 / 3600, minute: 1 / 60, hour: 1, day: 24, week: 168, month: 730, year: 8760 };
function ago(v, s) {
  const m = String(s || "").match(/(\d+)\s*(second|minute|hour|day|week|month|year)s?\s+ago/i);
  if (m && !v.ago) { v.ago = m[0].replace(/^(\d+)/, "$1"); v.age = Math.round(+m[1] * UNIT[m[2].toLowerCase()] * 10) / 10; }
}
// "1.2M views" / "12,345 views" / "1,2 mln. weergaven" -> a number (0 when unknown)
function views(s) {
  const m = String(s || "").replace(/,(?=\d{3}\b)/g, "").match(/([\d.,]+)\s*([KMB])?/i);
  if (!m || !/view/i.test(s)) return 0;
  return Math.round(parseFloat(m[1].replace(",", ".")) * ({ k: 1e3, m: 1e6, b: 1e9 }[(m[2] || "").toLowerCase()] || 1)) || 0;
}
function fromRenderer(r) {
  if (!r.videoId || r.upcomingEventData) return null;
  const dur = txt(r.lengthText);
  const v = { id: r.videoId, title: txt(r.title), channel: txt(r.ownerText || r.longBylineText || r.shortBylineText), dur, live: !dur };
  const n = views(txt(r.viewCountText) || txt(r.shortViewCountText));
  if (n) v.views = n;
  ago(v, txt(r.publishedTimeText));
  return v;
}
function fromLockup(l) {
  if (!l.contentId || !/VIDEO/.test(l.contentType || "")) return null;
  const m = (l.metadata && l.metadata.lockupMetadataViewModel) || {};
  const rows = (m.metadata && m.metadata.contentMetadataViewModel && m.metadata.contentMetadataViewModel.metadataRows) || [];
  const part = rows[0] && rows[0].metadataParts && rows[0].metadataParts[0];
  const d = JSON.stringify(l.contentImage || {}).match(/"text":"(\d+(?::\d\d){1,2})"/);
  const v = { id: l.contentId, title: txt(m.title), channel: part ? txt(part.text) : "", dur: d ? d[1] : "", live: !d };
  for (const r of rows.slice(1)) for (const p of r.metadataParts || []) { const t = txt(p.text), n = views(t); if (n && !v.views) v.views = n; ago(v, t); }
  return v;
}
// Shorts: no length on them, so they are marked short instead of live
function fromReel(r) {
  if (!r.videoId) return null;
  const v = { id: r.videoId, title: txt(r.headline), channel: "", dur: "", live: false, short: true };
  const n = views(txt(r.viewCountText));
  if (n) v.views = n;
  return v;
}
function fromShortsLockup(l) {
  const id = (((l.onTap || {}).innertubeCommand || {}).reelWatchEndpoint || {}).videoId || String(l.entityId || "").replace(/^shorts-shelf-item-/, "");
  if (!/^[\w-]{11}$/.test(id)) return null;
  const o = l.overlayMetadata || {};
  const v = { id, title: txt(o.primaryText), channel: "", dur: "", live: false, short: true };
  const n = views(txt(o.secondaryText));
  if (n) v.views = n;
  return v;
}
function fromEnd(r) {
  if (!r.videoId) return null;
  const dur = txt(r.lengthText) || (r.lengthInSeconds ? Math.floor(r.lengthInSeconds / 60) + ":" + String(r.lengthInSeconds % 60).padStart(2, "0") : "");
  return { id: r.videoId, title: txt(r.title), channel: txt(r.shortBylineText || r.longBylineText), dur, live: !dur };
}
function collect(node, out, depth = 0) {
  if (!node || typeof node !== "object" || depth > 60 || out.length >= 60) return;
  if (Array.isArray(node)) { for (const x of node) collect(x, out, depth + 1); return; }
  const one = node.videoRenderer ? fromRenderer(node.videoRenderer) : node.compactVideoRenderer ? fromRenderer(node.compactVideoRenderer)
    : node.lockupViewModel ? fromLockup(node.lockupViewModel) : node.reelItemRenderer ? fromReel(node.reelItemRenderer)
    : node.shortsLockupViewModel ? fromShortsLockup(node.shortsLockupViewModel) : node.endScreenVideoRenderer ? fromEnd(node.endScreenVideoRenderer) : undefined;
  if (one !== undefined) { if (one) out.push(one); return; }
  for (const k in node) collect(node[k], out, depth + 1);
}

async function youtubei(what, body) {
  const r = await fetch("https://www.youtube.com/youtubei/v1/" + what + "?prettyPrint=false", {
    method: "POST",
    headers: { ...HDR, "content-type": "application/json", origin: "https://www.youtube.com", "x-youtube-client-name": "1", "x-youtube-client-version": VER },
    body: JSON.stringify({ context: { client: { clientName: "WEB", clientVersion: VER, hl: "en", gl: "NL" } }, ...body }),
  });
  if (!r.ok) throw new Error("api " + r.status);
  const out = [];
  collect(await r.json(), out);
  return out;
}
async function webPage(address) {
  const r = await fetch(address, { headers: HDR });
  if (!r.ok) throw new Error("web " + r.status);
  const m = (await r.text()).match(/ytInitialData\s*=\s*(\{.+?\});\s*<\/script>/s);
  if (!m) throw new Error("web: no ytInitialData");
  const out = [];
  collect(JSON.parse(m[1]), out);
  return out;
}
const viaApi = (q, sp) => youtubei("search", { query: q, params: decodeURIComponent(sp) });
const viaWeb = (q, sp) => webPage("https://www.youtube.com/results?hl=en&sp=" + sp + "&search_query=" + encodeURIComponent(q));
const nextApi = (v) => youtubei("next", { videoId: v });
const nextWeb = (v) => webPage("https://www.youtube.com/watch?hl=en&v=" + v);
// false only when YouTube says the video can't be shown on other sites (or is gone)
async function playable(v) {
  try {
    const r = await fetch("https://www.youtube.com/oembed?format=json&url=" + encodeURIComponent("https://www.youtube.com/watch?v=" + v.id), { headers: { "user-agent": UA } });
    return ![401, 403, 404].includes(r.status);
  } catch (e) {
    return true;
  }
}

// the first way that finds something wins; then doubles and unplayable videos are left out
async function fetchList(ways, arg, keep, skip) {
  let items = null, via = "";
  const why = [];
  for (const [name, fn] of ways) {
    try {
      const got = await fn(...arg);
      if (got.length) { items = got; via = name; break; }
      why.push(name + ": nothing found");
    } catch (e) {
      why.push(String((e && e.message) || e));
    }
  }
  if (!items) return { items: null, why };
  const seen = new Set(skip ? [skip] : []);
  items = items.filter((v) => v.id && v.title && !seen.has(v.id) && seen.add(v.id)).slice(0, keep + 4);
  const ok = await Promise.all(items.map(playable));
  return { items: items.filter((_, i) => ok[i]).slice(0, keep), via };
}

export async function handleYt(request, env, url, ctx) {
  if (request.method !== "GET") return json({ error: "not found" }, 404);
  const cache = caches.default;

  if (url.pathname === "/api/yt/next") {
    const v = url.searchParams.get("v") || "";
    if (!/^[\w-]{11}$/.test(v)) return json({ error: "v must be a YouTube video id" }, 400);
    const key = new Request("https://error.blue/api/yt/next?v=" + v);
    const hit = await cache.match(key);
    if (hit) return hit;
    const got = await fetchList([["api", nextApi], ["web", nextWeb]], [v], 20, v);
    if (!got.items) return json({ v, items: [], error: "YouTube isn't answering right now.", why: got.why }, 502);
    const res = json({ v, via: got.via, items: got.items }, 200, KEEP);
    if (ctx && got.items.length) ctx.waitUntil(cache.put(key, res.clone()));
    return res;
  }

  if (url.pathname !== "/api/yt/search") return json({ error: "not found" }, 404);
  const q = (url.searchParams.get("q") || "").trim().replace(/\s+/g, " ").slice(0, 120);
  if (q.length < 2) return json({ q, items: [] });
  const n = Math.max(1, Math.min(20, parseInt(url.searchParams.get("n"), 10) || MAX));
  const len = url.searchParams.get("sort") === "new" ? "new" : SP[url.searchParams.get("len")] ? url.searchParams.get("len") : "any";
  const key = new Request("https://error.blue/api/yt/search?q=" + encodeURIComponent(q.toLowerCase()) + (n !== MAX ? "&n=" + n : "") + (len !== "any" ? "&len=" + len : ""));
  const hit = await cache.match(key);
  if (hit) return hit;

  const got = await fetchList([["api", viaApi], ["web", viaWeb]], [q, SP[len]], n);
  if (!got.items) return json({ q, items: [], error: "YouTube search isn't answering right now.", why: got.why }, 502);
  const res = json({ q, via: got.via, items: got.items }, 200, len === "new" ? 3600 : KEEP);
  if (ctx && got.items.length) ctx.waitUntil(cache.put(key, res.clone()));
  return res;
}
