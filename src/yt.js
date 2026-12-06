// CROSSFADE (error.blue/mix): find a song on YouTube by its name, without an API key.
//
//   GET /api/yt/search?q=daft+punk+one+more+time
//       -> {q, via, items: [{id, title, channel, dur, live}]}   up to 12 videos, best match first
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
const MAX = 12;
const KEEP = 12 * 3600;

function json(data, status = 200, maxAge = 0) {
  return new Response(JSON.stringify(data), {
    status,
    headers: { "content-type": "application/json; charset=utf-8", "cache-control": maxAge ? "public, max-age=" + maxAge : "no-store" },
  });
}

const txt = (o) => !o ? "" : typeof o === "string" ? o : o.simpleText || o.content || (o.runs || []).map((r) => r.text).join("");

function fromRenderer(r) {
  if (!r.videoId || r.upcomingEventData) return null;
  const dur = txt(r.lengthText);
  return { id: r.videoId, title: txt(r.title), channel: txt(r.ownerText || r.longBylineText || r.shortBylineText), dur, live: !dur };
}
function fromLockup(l) {
  if (!l.contentId || !/VIDEO/.test(l.contentType || "")) return null;
  const m = (l.metadata && l.metadata.lockupMetadataViewModel) || {};
  const rows = (m.metadata && m.metadata.contentMetadataViewModel && m.metadata.contentMetadataViewModel.metadataRows) || [];
  const part = rows[0] && rows[0].metadataParts && rows[0].metadataParts[0];
  const d = JSON.stringify(l.contentImage || {}).match(/"text":"(\d+(?::\d\d){1,2})"/);
  return { id: l.contentId, title: txt(m.title), channel: part ? txt(part.text) : "", dur: d ? d[1] : "", live: !d };
}
function collect(node, out, depth = 0) {
  if (!node || typeof node !== "object" || depth > 60 || out.length >= 40) return;
  if (Array.isArray(node)) { for (const x of node) collect(x, out, depth + 1); return; }
  if (node.videoRenderer) { const v = fromRenderer(node.videoRenderer); if (v) out.push(v); return; }
  if (node.lockupViewModel) { const v = fromLockup(node.lockupViewModel); if (v) out.push(v); return; }
  for (const k in node) collect(node[k], out, depth + 1);
}

async function viaApi(q) {
  const r = await fetch("https://www.youtube.com/youtubei/v1/search?prettyPrint=false", {
    method: "POST",
    headers: { ...HDR, "content-type": "application/json", origin: "https://www.youtube.com", "x-youtube-client-name": "1", "x-youtube-client-version": VER },
    body: JSON.stringify({ context: { client: { clientName: "WEB", clientVersion: VER, hl: "en", gl: "NL" } }, query: q, params: decodeURIComponent(VIDEOS_ONLY) }),
  });
  if (!r.ok) throw new Error("api " + r.status);
  const out = [];
  collect(await r.json(), out);
  return out;
}
async function viaWeb(q) {
  const r = await fetch("https://www.youtube.com/results?hl=en&sp=" + VIDEOS_ONLY + "&search_query=" + encodeURIComponent(q), { headers: HDR });
  if (!r.ok) throw new Error("web " + r.status);
  const m = (await r.text()).match(/ytInitialData\s*=\s*(\{.+?\});\s*<\/script>/s);
  if (!m) throw new Error("web: no ytInitialData");
  const out = [];
  collect(JSON.parse(m[1]), out);
  return out;
}
// false only when YouTube says the video can't be shown on other sites (or is gone)
async function playable(v) {
  try {
    const r = await fetch("https://www.youtube.com/oembed?format=json&url=" + encodeURIComponent("https://www.youtube.com/watch?v=" + v.id), { headers: { "user-agent": UA } });
    return ![401, 403, 404].includes(r.status);
  } catch (e) {
    return true;
  }
}

export async function handleYt(request, env, url, ctx) {
  if (url.pathname !== "/api/yt/search" || request.method !== "GET") return json({ error: "not found" }, 404);
  const q = (url.searchParams.get("q") || "").trim().replace(/\s+/g, " ").slice(0, 120);
  if (q.length < 2) return json({ q, items: [] });
  const key = new Request("https://error.blue/api/yt/search?q=" + encodeURIComponent(q.toLowerCase()));
  const cache = caches.default;
  const hit = await cache.match(key);
  if (hit) return hit;

  let items = null, via = "";
  const why = [];
  for (const [name, fn] of [["api", viaApi], ["web", viaWeb]]) {
    try {
      const got = await fn(q);
      if (got.length) { items = got; via = name; break; }
      why.push(name + ": nothing found");
    } catch (e) {
      why.push(String((e && e.message) || e));
    }
  }
  if (!items) return json({ q, items: [], error: "YouTube search isn't answering right now.", why }, 502);

  const seen = new Set();
  items = items.filter((v) => v.id && v.title && !seen.has(v.id) && seen.add(v.id)).slice(0, MAX + 4);
  const ok = await Promise.all(items.map(playable));
  items = items.filter((_, i) => ok[i]).slice(0, MAX);

  const res = json({ q, via, items }, 200, KEEP);
  if (ctx && items.length) ctx.waitUntil(cache.put(key, res.clone()));
  return res;
}
