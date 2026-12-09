// GLOVIA's voice (Leviathan Voyage: Real World, error.blue/voyage/realworld/): her line -> speech, an MP3 the
// page plays through its reverb (the ship's hull round her). Deepgram Aura on Workers AI, as the NEWS paper's
// voices (src/news.js). Only for a player who has Voyage's code (its cookie); each line is kept a month in the
// edge cache, so the lines she says again and again cost nothing after the first time.
//
//   GET /api/glovia/say?t=Line%20to%20say[&v=asteria|luna|stella|athena|orion|arcas|perseus|angus]   ->  audio/mpeg
// (the men's voices read the bases' radio messages, COMS, through the page's radio static)

const VOICES = ["asteria", "luna", "stella", "athena",      // asteria: young, clear, confident (her own)
                "orion", "arcas", "perseus", "angus"];      // the men on the bases' radios (COMS, read out)

// Workers AI refused (its free daily allowance used up, 10,000 neurons: about 7,000 characters of Aura): don't ask again
// for a while from this isolate, say why at once (the page then uses the browser's voice, and for the screen at home its
// stand-in voice, eSpeak). Lines already in the edge cache still come.
let downUntil = 0, downWhy = "";

function json(o, status = 200) {
  return new Response(JSON.stringify(o), { status, headers: { "content-type": "application/json", "cache-control": "no-store" } });
}

export async function handleGlovia(request, env, url, ctx, unlocked) {
  if (url.pathname !== "/api/glovia/say") return json({ ok: false, error: "no such thing" }, 404);
  if (request.method !== "GET") return json({ ok: false, error: "use GET" }, 405);
  const text = String(url.searchParams.get("t") || "").replace(/\s+/g, " ").trim().slice(0, 400);
  const voice = VOICES.includes(url.searchParams.get("v")) ? url.searchParams.get("v") : "asteria";
  if (!text) return json({ ok: false, error: "t=LINE" }, 400);
  if (!(await unlocked())) return json({ ok: false, error: "Voyage's code first" }, 403);
  if (!env.AI) return json({ ok: false, error: "no voice here" }, 503);
  const key = new Request("https://error.blue/api/glovia/say?k=1&v=" + voice + "&t=" + encodeURIComponent(text));
  const cache = caches.default;
  const hit = await cache.match(key);
  if (hit) return hit;
  if (Date.now() < downUntil) return json({ ok: false, error: downWhy }, 503);
  const down = (why) => { if (/4006|allocation|neuron|quota|limit|429/i.test(why)) { downUntil = Date.now() + 10 * 60000; downWhy = why; } return json({ ok: false, error: why }, 502); };
  let audio;
  try {
    const r = await env.AI.run("@cf/deepgram/aura-1", { text, speaker: voice, encoding: "mp3" }, { returnRawResponse: true });
    if (r instanceof Response) {
      if (!r.ok) return down("voice: " + r.status + " " + (await r.text()).slice(0, 200));
      audio = await r.arrayBuffer();
    } else if (r && typeof r.getReader === "function") audio = await new Response(r).arrayBuffer();
    else if (r && r.audio) audio = Uint8Array.from(atob(r.audio), (c) => c.charCodeAt(0)).buffer;
    else audio = r;
  } catch (e) { return down("voice: " + String((e && e.message) || e).slice(0, 200)); }
  if (!audio || !audio.byteLength) return json({ ok: false, error: "voice: nothing came back" }, 502);
  const out = new Response(audio, { headers: { "content-type": "audio/mpeg", "content-length": String(audio.byteLength),
    "cache-control": "private, max-age=2592000", "x-voice": voice } });
  const keep = new Response(audio, { headers: { "content-type": "audio/mpeg", "cache-control": "public, max-age=2592000" } });
  ctx.waitUntil(cache.put(key, keep));
  return out;
}
