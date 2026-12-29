// max.js: Max en DOOS (error.blue/other/max), two AIs in a drawn attic. The page is built from tools/max. Only with the personal link of the owner:
// the key stands behind the # of that link, is sent as X-Max-Key, and only its hash is kept here.
//   GET  /api/max                                  -> {ok, brain, voice}
//   POST /api/max/ask {who, input, stream}         -> {ok, text, model}, or with stream lines of JSON: {t: piece} ... {ok, text, model}
//        who = max | doos | claude: each its own model. The page keeps their separate memories; nothing is stored here
//   POST /api/max/geluid {x}                       -> audio/mpeg   a sound effect of three seconds, from a description
//   POST /api/max/zeg {v, x, s}                    -> audio/mpeg   v = one of VOICES, s = how: hardop | hoofd (Max in his own head: the same voice, calmer)
// MONEY: about 1 dollar of Claude and 5,000 to 10,000 ElevenLabs letters for a whole session (24 rounds). DAY_* are hard limits for each day.
const KEY = "30cb21de663cbb4d1c74c3939808ee365aa9b5ae6696491cc8e94400e00fc94e";
// The site's own keys belong to the app for the family (src/praat.js). They are lent out only when the owner says so; otherwise this app waits for its own.
const LEND = false;
const keys = (env) => ({ brain: env.MAX_ANTHROPIC_KEY || (LEND && env.PRAAT_ANTHROPIC_KEY) || "", voice: env.MAX_ELEVENLABS_KEY || (LEND && env.PRAAT_ELEVENLABS_KEY) || "" });
const MODEL = { max: ["claude-opus-5-6", 1200], doos: ["claude-haiku-5-5", 900], claude: ["claude-sonnet-5-6", 9000] }, DAY_ASKS = 400, DAY_LETTERS = 45000;
const VOICES = { max: "1VkN95pXcsxVmiGxp2zi", robot: "rxtLK0eL1uTABJJya6oY", man: "g02xX6ZwDQb1FkIzlRx9", vrouw: "T1uvaoKN7LLhSt9tmJUv", opa: "0WRJFGZJYMMvGlGCMWLp", oma: "F6nGuJbivpy6qJE45XFS", hyper: "D2zDPjSHApQfRzJjaUCR" }, SPARE = "YgjXqgzBJa9op0K278OW";
const json = (o, status = 200) => new Response(JSON.stringify(o), { status, headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" } });
const sha = async (s) => [...new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(s)))].map((x) => x.toString(16).padStart(2, "0")).join("");
let ready = null; const table = (env) => (ready ||= env.DB.prepare(`CREATE TABLE IF NOT EXISTS max_use (day TEXT NOT NULL, k TEXT NOT NULL, n INTEGER NOT NULL, PRIMARY KEY (day, k))`).run().catch((e) => { ready = null; throw e; }));
async function take(env, k, n, most) { await table(env); return (await env.DB.prepare(`INSERT INTO max_use (day, k, n) VALUES (?, ?, ?) ON CONFLICT(day, k) DO UPDATE SET n = n + excluded.n RETURNING n`).bind(new Date().toISOString().slice(0, 10), k, n).first()).n <= most; }

async function ask(env, b, key) {
  const [model, max_tokens] = MODEL[b.who] || [], L = Array.isArray(b.input) ? b.input : typeof b.input === "string" ? [{ role: "user", content: b.input }] : null;
  if (!model || !L || !L.length || L.length > 40 || L.some((m) => !["user", "assistant"].includes(m?.role) || typeof m.content !== "string" || !m.content) || JSON.stringify(L).length > 140000) return json({ error: "input" }, 400);
  if (!(await take(env, "ask", 1, DAY_ASKS))) return json({ error: "day" }, 429);
  const r = await fetch("https://api.anthropic.com/v1/messages", { method: "POST", headers: { "x-api-key": key, "anthropic-version": "2023-06-01", "content-type": "application/json" }, body: JSON.stringify({ model, max_tokens, messages: L, output_config: { effort: "low" }, stream: !!b.stream }), signal: AbortSignal.timeout(150000) }).catch((e) => { console.log("max: no answer", String(e && e.name)); return null; });
  if (!r) return json({ error: "busy" }, 504);
  if (!r.ok) { const e = ((await r.json().catch(() => 0)) || {}).error || {}; console.log("max: Claude said no", r.status, String(e.type).slice(0, 60), String(e.message).slice(0, 200)); return json({ error: /credit balance/i.test(e.message) ? "credit" : r.status === 429 || r.status === 529 ? "busy" : "off" }, r.status === 429 || r.status === 529 ? 429 : 502); }
  if (!b.stream) { const d = await r.json(); return json({ ok: true, text: (d.content || []).filter((c) => c.type === "text").map((c) => c.text).join(""), model: d.model }); }
  const { readable, writable } = new TransformStream(), w = writable.getWriter(), put = (o) => w.write(new TextEncoder().encode(JSON.stringify(o) + "\n"));
  (async () => { let rest = "", all = "", done = false; const rd = r.body.getReader(), de = new TextDecoder(); try { for (;;) { const { done: end, value } = await rd.read(); if (end) break; rest += de.decode(value, { stream: true }); const q = rest.split("\n"); rest = q.pop(); for (const l of q) if (l.startsWith("data:")) { let e; try { e = JSON.parse(l.slice(5)); } catch (x) { continue; } if (e.type === "content_block_delta" && e.delta?.type === "text_delta") { all += e.delta.text; await put({ t: e.delta.text }); } else if (e.type === "message_stop") done = true; else if (e.type === "error") throw new Error(e.error?.type); } }
    await put(done ? { ok: true, text: all, model } : { error: "busy" }); } catch (e) { console.log("max: broken off", String(e).slice(0, 100)); await put({ error: "busy" }).catch(() => {}); rd.cancel().catch(() => {}); } finally { w.close().catch(() => {}); } })();
  return new Response(readable, { headers: { "content-type": "application/x-ndjson; charset=utf-8", "cache-control": "no-store" } });
}
async function say(env, b, key) {
  const x = String(b.x || "").replace(/[<>*_#`]/g, " ").replace(/\s+/g, " ").trim().slice(0, 700), id = Object.hasOwn(VOICES, b.v) ? VOICES[b.v] : ""; if (!x || !id) return json({ error: "words" }, 400);
  if (!(await take(env, "letters", x.length, DAY_LETTERS))) return json({ error: "day" }, 429);
  const head = b.s === "hoofd", speed = Math.min(1.2, Math.max(.7, +b.speed || 1)), voice_settings = b.v === "max" ? { stability: head ? .8 : .38, similarity_boost: .8, style: head ? 0 : .35, speed: head ? Math.min(speed, .96) : speed } : { stability: .42, similarity_boost: .75, style: .3, speed };
  const plain = x.replace(/\[[^\]]*\]/g, " ").replace(/\s+/g, " ").trim(); if (!plain) return json({ error: "words" }, 400);
  // the model that can sigh and whisper first; the others would read the stage directions aloud, so they get the words alone
  for (const [v, model_id] of [[id, "eleven_v4"], [id, "eleven_flash_v2_5"], [SPARE, "eleven_flash_v2_5"]]) { const act = model_id === "eleven_v4";
    const r = await fetch(`https://api.elevenlabs.io/v1/text-to-speech/${v}?output_format=mp3_44100_64`, { method: "POST", headers: { "xi-api-key": key, "content-type": "application/json" }, body: JSON.stringify({ text: act ? x : plain, model_id, language_code: "nl", voice_settings: act ? { stability: voice_settings.stability, similarity_boost: voice_settings.similarity_boost } : voice_settings }), signal: AbortSignal.timeout(20000) }).catch(() => null);
    if (r && r.ok) return new Response(r.body, { headers: { "content-type": "audio/mpeg", "cache-control": "no-store" } });
    console.log("max: no voice", b.v, model_id, r ? r.status + " " + (await r.text().catch(() => "")).slice(0, 160) : "no answer"); if (r && (r.status === 401 || r.status === 429)) break;
  }
  return json({ error: "voice" }, 502);
}
/** a sound that Claude thought of with a change: tentacles that slither, a rocket that catches fire */
async function sound(env, b, key) {
  const text = String(b.x || "").replace(/[^\p{L}\p{N} ,.'-]/gu, " ").replace(/\s+/g, " ").trim().slice(0, 160); if (text.length < 4) return json({ error: "words" }, 400); if (!(await take(env, "sound", 1, 40))) return json({ error: "day" }, 429);
  const r = await fetch("https://api.elevenlabs.io/v1/sound-generation?output_format=mp3_44100_64", { method: "POST", headers: { "xi-api-key": key, "content-type": "application/json" }, body: JSON.stringify({ text, duration_seconds: 3, prompt_influence: .4 }), signal: AbortSignal.timeout(20000) }).catch(() => null);
  if (r && r.ok) return new Response(r.body, { headers: { "content-type": "audio/mpeg", "cache-control": "no-store" } }); console.log("max: no sound", r ? r.status + " " + (await r.text().catch(() => "")).slice(0, 160) : "no answer"); return json({ error: "sound" }, 502);
}
export async function handleMax(request, env, url) {
  if (await sha("max:" + (request.headers.get("x-max-key") || "")) !== KEY) return json({ error: "link" }, 403);
  const k = keys(env); if (url.pathname === "/api/max" && request.method === "GET") return json({ ok: true, brain: !!k.brain, voice: !!k.voice });
  if (request.method !== "POST" || +(request.headers.get("content-length") || 0) > 3e5) return json({ error: "not found" }, 404); let b; try { b = await request.json(); } catch (e) { return json({ error: "json" }, 400); }
  if (url.pathname === "/api/max/ask") return k.brain ? ask(env, b, k.brain) : json({ error: "off" }, 503);
  if (url.pathname === "/api/max/zeg") return k.voice ? say(env, b, k.voice) : json({ error: "off" }, 503);
  if (url.pathname === "/api/max/geluid") return k.voice ? sound(env, b, k.voice) : json({ error: "off" }, 503);
  return json({ error: "not found" }, 404);
}
