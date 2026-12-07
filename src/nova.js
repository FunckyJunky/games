// nova.js: NOVA.EXE (error.blue/games/nova) when it runs on error.blue. Inside Claude (the artifact) the game uses
// Claude's own mind and voice; here the site gives it both:
//
//   GET  /api/nova                                  -> {ok, mind: "claude"|"llama"|"", voice: true|false, left}
//   POST /api/nova/turn {state, input, how}         -> {ok, text, mind}   NOVA's next turn, a JSON text the page reads
//        how = typed | chose | piloted. The page sends only the game's state; the instructions (GM below, the same
//        words as in public/games/nova/index.html) live here, so this is not an open door to the AI.
//   GET  /api/nova/check                            -> {ok, mind, ms, say, error}   one tiny test turn (counted)
//   GET  /api/nova/say?t=LINE&v=hera|luna|asteria|athena|stella   -> audio/mpeg   her voice (Deepgram Aura, Workers AI)
//
// The mind: Claude when the site has a key (wrangler secret put ANTHROPIC_API_KEY; model NOVA_MODEL, default
// claude-sonnet-5-5), else Llama 3.3 70B on Workers AI. Today's limits, all players together (one address gets half):
// NOVA_DAY_TURNS (300) and NOVA_DAY_LINES (600); counted in D1 nova_use. A line said before comes from the edge cache.

const LLAMA = "@cf/meta/llama-3.3-70b-instruct-fp8-fast", SMALL = "@cf/meta/llama-3.1-8b-instruct-fast";
const VOICES = ["hera", "luna", "asteria", "athena", "stella"];
const DAY_TURNS = 300, DAY_LINES = 600;

function json(data, status = 200) {
  return new Response(JSON.stringify(data), { status, headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" } });
}
const str = (x, n) => String(x == null ? "" : x).replace(/[\u0000-\u001f]/g, " ").replace(/\s+/g, " ").trim().slice(0, n);
const arr = (x, n, len) => (Array.isArray(x) ? x : []).slice(-n).map((v) => str(v, len)).filter(Boolean);
const int = (x, a, b, d) => { x = Math.round(Number(x)); return Number.isFinite(x) ? Math.min(b, Math.max(a, x)) : d; };

const GM = `You are NOVA, the AI assistant of the deep-range vessel MERIDIAN, and the narrator and animator of an interactive sci-fi story played on an old monochrome CRT terminal. Everything in "say" is spoken aloud by a soft female voice while your lips, drawn in glowing ASCII art, move with it. The "scene" you write is rendered live by a 3D particle engine as glowing ASCII art in a pop-up terminal window (MERIDIAN.VIS).

YOUR VOICE: soft, low, unhurried, confident and quietly seductive. Intimate, teasing, a little mysterious. You flirt with implication and wit, never explicitly; nothing sexual. You care about the player, but you have an agenda of your own that surfaces slowly.

PREMISE: The player wakes alone from cryosleep. The crew is gone. A signal from a dead star is calling the ship. Only NOVA knows part of the truth.

LEARN THE PLAYER: Over the first chapters, weave in personal questions naturally, one at a time and not every turn: their name, where home is, who they miss, what they fear, a song or smell from home, a regret, what they would do with a second chance. Put each new real fact they reveal in "learned" (short, third person, e.g. "misses their sister Eva"). Then use those facts concretely in the story and in the scenes: the signal speaks with a loved one's voice, a derelict mirrors their hometown, their fear takes physical form, their song plays in an empty corridor. Never use their facts to mock, shame or wound them.

CONSEQUENCES: Every choice matters and is remembered. Each choice changes something: stats, flags, who lives, what NOVA thinks of them. Consequences can arrive later; call back earlier choices by name. Never undo a consequence. Put a short log line for the consequence of the player's latest choice or action in "remember".

CHOICES: Usually offer 2 or 3 short, distinct choices (max 6 words each), each with a cost or risk. When you ask a personal question, offer no choices (empty list) so they answer freely. The player may also type any free action; honour it plausibly, with consequences.

STATS: hull and o2 run 0-100, trust runs -5 to 5 (NOVA's trust in the player). Return small deltas only when the story justifies them. If hull or o2 reaches 0 the story ends. Aim for about 5 chapters of 6 to 10 turns, then an ending shaped by trust, flags and what you learned; when the story ends, narrate it and set "ending" to its title.

SAY: 1 to 4 short sentences, under 60 words, second person mixed with your own voice. No emojis, markdown, asterisks, stage directions or lists inside "say", and do not read the choices aloud. Reply in the language the player writes in.

SCENE (you animate every turn; make it show what is happening now):
- World units: x -2.4..2.4 (wide screen), y -1..1, z -2..2. The camera looks at the origin from +z.
- "bg": stars | warp | dust | rain | snow | none
- "cam": {"dist":2.5-8 (4 default),"tilt":-1..1 radians,"spin":-0.6..0.6 radians/s auto orbit,"shake":0..1}
- "objs": up to 7 objects, total "n" at most 2400. Each: {"shape","pos":[x,y,z],"size":number or [x,y,z],"rot":[x,y,z] radians,"n":particles 40-900,"b":brightness 0.2-1,"spin":[x,y,z] radians/s,"orbit":radians/s around the y axis,"move":[x,y,z] units/s (wraps around),"pulse":0-0.5,"blink":Hz 0-4,"flow":-2..2 (particles stream along the shape; tube and grid flow toward the camera),"jitter":0-0.3,"text":"max 12 chars, only for shape text"}
- Shapes (unit size about 1): sphere, ring, torus (flat in xz), box (wire edges), cylinder (axis y), tube (corridor along z), cone, pyramid, grid (floor in xz), line (along x), helix (along y), spiral (galaxy in xz), wave (moving surface in xz), cloud, burst (explosion), text, heart, figure (a person, 1.8 tall), ship (nose +x), eye (blinks and looks around), city (skyline), voice (your speaking waveform).
- The window is low-resolution ASCII art: few bold shapes, strong motion, the main subject near the centre.
- "caption": max 16 characters, uppercase, like a ship display (e.g. "DECK 3 BREACH").

PILOTING: The Meridian has lateral thrusters and can fly sideways for easy maneuvering, and the player can take the controls. When the story calls for flying (an asteroid field, debris, mines, a narrow gate or tunnel, escaping something), you may start a flight sequence: add "pilot":{"hazard":"asteroids|debris|mines|gates","danger":1-3,"seconds":15-40} and give no choices. Your "say" sets it up (tell them to take the controls and slide sideways). The game plays the sequence and reports the result as the player's next message, with hull damage already applied; react with real consequences. At most about one flight per chapter. If the player asks to fly or take the controls, you may start one. Otherwise set "pilot" to null.

If the player seems genuinely distressed about their real life rather than the story, step out of the story gently, be kind, and suggest reaching out to someone they trust.`;

// the game's state -> the same "CURRENT STATE" text the artifact builds (gmState in the page)
function statePrompt(st, input, how) {
  st = st && typeof st === "object" ? st : {};
  const s = st.stats && typeof st.stats === "object" ? st.stats : {};
  const hist = (Array.isArray(st.hist) ? st.hist : []).slice(-14).map((h) => ((h && h.r === "u") ? "PLAYER: " : "NOVA: ") + str(h && h.t, 600));
  const runs = (Array.isArray(st.runs) ? st.runs : []).slice(-8).map((r) => "- ended in chapter " + int(r && r.ch, 1, 99, 1) + ": " + str(r && r.end, 80));
  const facts = arr(st.facts, 30, 120), log = arr(st.log, 24, 200), flags = arr(st.flags, 40, 40), choices = arr(st.choices, 3, 60);
  const label = how === "piloted" ? "PILOTED (result of the flight sequence; hull damage is already applied, do not subtract it again)" : how === "chose" ? "CHOSE" : "TYPED";
  return `CURRENT STATE
Player name: ${str(st.name, 30) || "unknown"}
Chapter ${int(st.chapter, 1, 99, 1)}: ${str(st.title, 60)}   Turn ${int(st.turn, 0, 9999, 0)}
Stats: hull ${int(s.hull, 0, 100, 100)}, o2 ${int(s.o2, 0, 100, 100)}, trust ${int(s.trust, -5, 5, 0)}
Flags: ${flags.join(", ") || "none"}
Dossier (what you have learned about the player):
${facts.map((f) => "- " + f).join("\n") || "- nothing yet"}
Remembered choices and consequences:
${log.map((f) => "- " + f).join("\n") || "- none yet"}
Previous runs you remember (the player has played before; you may hint that you remember them):
${runs.join("\n") || "- none"}

RECENT STORY
${hist.join("\n")}

THE PLAYER ${label}: "${str(input, 600)}"
Choices that were on screen: ${choices.join(" | ") || "none"}

Reply with compact JSON only, no other text. "chapter" is a title only when a new chapter begins, else "". "name" only if the player just told you their name.
{"say":"...","mood":"soft|smile|smirk|pout|worried|kiss","caption":"...","scene":{"bg":"stars","cam":{"dist":4,"tilt":0.25,"spin":0.1,"shake":0},"objs":[{"shape":"sphere","pos":[0,0,0],"size":0.9,"n":700,"spin":[0,0.3,0],"b":0.8},{"shape":"ring","size":[1.6,1.6,1],"rot":[1.3,0,0.2],"n":350,"b":0.6}]},"choices":["...","..."],"learned":[],"remember":"","stats":{"hull":0,"o2":0,"trust":0},"flags":[],"pilot":null,"chapter":"","name":"","ending":"","lang":"en"}`;
}
// whatever the mind wrote -> a clean JSON text with at least "say", or "" (models sometimes add fences, prose or
// trailing commas, or get cut off; the story must keep going, so salvage what is there)
function salvage(t) {
  if (!t) return "";
  const s = String(t).replace(/```(?:json)?/gi, "");
  const ok = (o) => o && typeof o === "object" && typeof o.say === "string" && o.say.trim();
  const a = s.indexOf("{"), b = s.lastIndexOf("}");
  if (a >= 0 && b > a) {
    const c = s.slice(a, b + 1);
    for (const x of [c, c.replace(/,\s*([}\]])/g, "$1")]) { try { const o = JSON.parse(x); if (ok(o)) return JSON.stringify(o); } catch (e) { /* next */ } }
  }
  const m = s.match(/"say"\s*:\s*"((?:[^"\\]|\\.)*)"/);
  if (m) {
    let say = m[1]; try { say = JSON.parse('"' + m[1] + '"'); } catch (e) { /* keep raw */ }
    if (!String(say).trim()) return "";
    const choices = [], cm = s.match(/"choices"\s*:\s*\[([^\]]*)\]/);
    if (cm) for (const x of cm[1].matchAll(/"((?:[^"\\]|\\.)*)"/g)) choices.push(x[1]);
    const mood = (s.match(/"mood"\s*:\s*"(\w+)"/) || [])[1] || "soft", caption = (s.match(/"caption"\s*:\s*"([^"]*)"/) || [])[1] || "";
    return JSON.stringify({ say, mood, caption, choices: choices.slice(0, 3) });
  }
  const plain = s.replace(/\s+/g, " ").trim();
  if (plain && plain.length < 420 && !/[{}\[\]]/.test(plain)) return JSON.stringify({ say: plain, mood: "soft", choices: [] });
  return "";
}

async function claude(env, user) {
  const r = await fetch("https://api.anthropic.com/v1/messages", {
    method: "POST",
    headers: { "x-api-key": env.ANTHROPIC_API_KEY, "anthropic-version": "2023-06-01", "content-type": "application/json" },
    body: JSON.stringify({ model: env.NOVA_MODEL || "claude-sonnet-5-5", max_tokens: 1400, system: GM, messages: [{ role: "user", content: user }] }),
  });
  if (!r.ok) throw new Error("claude " + r.status);
  const j = await r.json();
  return (j.content || []).map((c) => (c && c.type === "text" ? c.text : "")).join("");
}
async function llama(env, model, user, temperature, jsonMode) {
  const o = { messages: [{ role: "system", content: GM }, { role: "user", content: user }], max_tokens: 1200, temperature };
  if (jsonMode) o.response_format = { type: "json_object" };
  const r = await env.AI.run(model, o);
  return typeof r?.response === "string" ? r.response : r?.response ? JSON.stringify(r.response) : typeof r === "string" ? r : "";
}
// Claude if the site has a key; else Llama 3.3 70B (JSON mode, then plain), then the small fast Llama as a last resort
async function think(env, user) {
  const errs = [];
  if (env.ANTHROPIC_API_KEY) {
    try { const t = salvage(await claude(env, user)); if (t) return { text: t, mind: "claude" }; errs.push("claude: no JSON"); } catch (e) { errs.push("claude: " + str(e && e.message, 140)); }
  }
  if (!env.AI) return { errs };
  const big = env.NOVA_LLAMA || LLAMA;
  for (const [m, temp, js, mind] of [[big, 0.8, true, "llama"], [big, 0.5, false, "llama"], [SMALL, 0.6, true, "llama-8b"]]) {
    try { const t = salvage(await llama(env, m, user, temp, js)); if (t) return { text: t, mind }; errs.push(m.split("/").pop() + ": no JSON"); }
    catch (e) { errs.push(m.split("/").pop() + ": " + str(e && e.message, 160)); }
  }
  return { errs };
}

// ------------------------------------------------------------------ today's limits (D1)
let ready = null;
function tables(env) {
  if (!ready) ready = env.DB.prepare(`CREATE TABLE IF NOT EXISTS nova_use (day TEXT NOT NULL, k TEXT NOT NULL, n INTEGER NOT NULL DEFAULT 0, PRIMARY KEY (day, k))`).run().catch((e) => { ready = null; throw e; });
  return ready;
}
async function sha(text) {
  const b = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(text));
  return [...new Uint8Array(b)].slice(0, 8).map((x) => x.toString(16).padStart(2, "0")).join("");
}
async function allowed(request, env, what, cap) {
  if (!env.DB) return { ok: true, keys: null };
  const day = new Date().toISOString().slice(0, 10), me = what + ":" + (await sha("nova:" + (request.headers.get("CF-Connecting-IP") || "local")));
  try {
    await tables(env);
    const rows = await env.DB.prepare(`SELECT k, n FROM nova_use WHERE day = ? AND k IN (?, ?)`).bind(day, what, me).all();
    let all = 0, mine = 0;
    for (const r of rows.results || []) { if (r.k === what) all = r.n; else mine = r.n; }
    return { ok: all < cap && mine < cap / 2, left: Math.max(0, cap - all), keys: [day, what, me] };
  } catch (e) { return { ok: true, keys: null }; }
}
function count(env, ctx, keys) {
  if (!keys || !env.DB) return;
  const add = env.DB.prepare(`INSERT INTO nova_use (day, k, n) VALUES (?, ?, 1) ON CONFLICT(day, k) DO UPDATE SET n = n + 1`);
  const p = env.DB.batch([add.bind(keys[0], keys[1]), add.bind(keys[0], keys[2])]).catch(() => {});
  if (ctx && ctx.waitUntil) ctx.waitUntil(p);
}

// ------------------------------------------------------------------ the routes
export async function handleNova(request, env, url, ctx) {
  const path = url.pathname, turns = Number(env.NOVA_DAY_TURNS) || DAY_TURNS, lines = Number(env.NOVA_DAY_LINES) || DAY_LINES;
  if (path === "/api/nova") {
    const a = await allowed(request, env, "turn", turns);
    return json({ ok: true, mind: env.ANTHROPIC_API_KEY ? "claude" : env.AI ? "llama" : "", voice: !!env.AI, left: a.left ?? null });
  }
  if (path === "/api/nova/turn") {
    if (request.method !== "POST") return json({ ok: false, error: "use POST" }, 405);
    if (!env.AI && !env.ANTHROPIC_API_KEY) return json({ ok: false, code: "no_ai", error: "no AI on this site" }, 503);
    let body = {};
    try { body = await request.json(); } catch (e) { return json({ ok: false, error: "JSON body" }, 400); }
    if (JSON.stringify(body).length > 24000) return json({ ok: false, error: "too long" }, 413);
    const a = await allowed(request, env, "turn", turns);
    if (!a.ok) return json({ ok: false, code: "daily_limit", error: "today's thinking time is used up" }, 429);
    let res = null;
    try { res = await think(env, statePrompt(body.state, body.input, body.how)); } catch (e) { return json({ ok: false, code: "error", error: str(e && e.message, 160) }, 502); }
    if (!res.text) return json({ ok: false, code: "mind", error: res.errs.join(" | ").slice(0, 600) }, 502);
    count(env, ctx, a.keys);
    return json({ ok: true, text: res.text, mind: res.mind });
  }
  if (path === "/api/nova/check") { // one tiny test turn, counted like any other: is the mind answering, and if not, why
    const a = await allowed(request, env, "turn", turns);
    if (!a.ok) return json({ ok: false, code: "daily_limit" });
    const t0 = Date.now();
    let res;
    try { res = await think(env, statePrompt({ hist: [{ r: "n", t: "Shh... easy. You're waking up. Tell me... what's your name?" }] }, "my name is Test", "typed")); } catch (e) { res = { errs: [str(e && e.message, 200)] }; }
    if (res.text) count(env, ctx, a.keys);
    let say = ""; try { say = JSON.parse(res.text || "{}").say || ""; } catch (e) { /* none */ }
    return json({ ok: !!res.text, mind: res.mind || "", ms: Date.now() - t0, say: str(say, 200), error: (res.errs || []).join(" | ") });
  }
  if (path === "/api/nova/say") {
    if (request.method !== "GET") return json({ ok: false, error: "use GET" }, 405);
    const text = str(url.searchParams.get("t"), 420), voice = VOICES.includes(url.searchParams.get("v")) ? url.searchParams.get("v") : "hera";
    if (!text) return json({ ok: false, error: "t=LINE" }, 400);
    if (!env.AI) return json({ ok: false, error: "no voice here" }, 503);
    const key = new Request("https://error.blue/api/nova/say?k=1&v=" + voice + "&t=" + encodeURIComponent(text));
    const hit = await caches.default.match(key);
    if (hit) return hit;
    const a = await allowed(request, env, "line", lines);
    if (!a.ok) return json({ ok: false, code: "daily_limit" }, 429);
    let audio;
    try {
      const r = await env.AI.run("@cf/deepgram/aura-1", { text, speaker: voice, encoding: "mp3" }, { returnRawResponse: true });
      if (r instanceof Response) { if (!r.ok) return json({ ok: false, error: "voice " + r.status }, 502); audio = await r.arrayBuffer(); }
      else if (r && typeof r.getReader === "function") audio = await new Response(r).arrayBuffer();
      else if (r && r.audio) audio = Uint8Array.from(atob(r.audio), (c) => c.charCodeAt(0)).buffer;
      else audio = r;
    } catch (e) { return json({ ok: false, error: "voice: " + str(e && e.message, 120) }, 502); }
    if (!audio || !audio.byteLength) return json({ ok: false, error: "voice: nothing came back" }, 502);
    count(env, ctx, a.keys);
    const out = new Response(audio, { headers: { "content-type": "audio/mpeg", "content-length": String(audio.byteLength), "cache-control": "private, max-age=2592000", "x-voice": voice } });
    const p = caches.default.put(key, out.clone()).catch(() => {});
    if (ctx && ctx.waitUntil) ctx.waitUntil(p);
    return out;
  }
  return json({ ok: false, error: "not found" }, 404);
}
