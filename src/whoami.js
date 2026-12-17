// whoami.js: the cloud side of WHOAMI.EXE (error.blue/other/whoami), the app that keeps asking questions to work out
// who you are, what your life is about and what you're doing, and gives advice from that. Built like Mind (src/mend.js):
// not in games.json or the ERROR-DOS menu, reachable by its link only.
//
// Each phone makes its own private code (24 letters and digits) and sends it in the X-Whoami-Code header.
// Only a hash of the code is stored, as the key. Whoever has the code can read and change that person's data.
//   GET    /api/whoami                              -> {ok, mind: "claude"|"llama"|""}
//   GET    /api/whoami/data                         -> {ok, data|null, at}
//   PUT    /api/whoami/data   {data}                -> {ok, at}   the phone's whole state (the page merges the cloud copy in first)
//   DELETE /api/whoami/data                         -> {ok}       erase the cloud copy
//   POST   /api/whoami/round  {data, now, focus}    -> {ok, round, mind, left}
//          stores data, then the mind reads everything (portrait, facts, corrections, guesses, advice and what they did
//          with it, the last 90 answers, every question asked so far) and writes the next round: what it thinks now
//          ("said", read aloud), an updated portrait and facts, 0-2 new pieces of advice and 5 new questions
//          (yn, scale, choice or guess). The mind: Claude when the site has a key (ANTHROPIC_API_KEY, model WHOAMI_MODEL,
//          default claude-sonnet-5-5), else Llama 3.3 70B on Workers AI, then the small Llama.
//          40 rounds a day per code, WHOAMI_DAY_ROUNDS (400) for everyone together.
//          The page also sends "senses": a short summary it made from the phone's sensors that are switched on
//          (places from GPS rounded to about 1 km, moving or still, weather, sound level, when the app is used,
//          descriptions of photos), and "can": {mic, cam}, so the mind may ask spoken ("voice") and "photo" questions.
//   POST   /api/whoami/see    {image, q}            -> {ok, desc}   a photo (JPEG, base64, at most ~1.4 MB) is looked at once
//          (Claude, else Llama 3.2 Vision, else LLaVA on Workers AI) and only the description comes back; the photo isn't
//          kept. 30 a day per code. Spoken answers go to /api/stt (src/stt.js, Whisper; the audio isn't kept either).
//   POST   /api/whoami/voice  {text, voice}         -> audio/mpeg: a question or a piece of a read-out (at most 1900 letters),
//          Deepgram Aura on Workers AI. Kept 30 days in Cloudflare's cache under a hash of voice + text.
//          300 new pieces a day per code, 5000 for everyone.
// D1: whoami_user (k, at, data), whoami_use (day, k, n).

const LLAMA = "@cf/meta/llama-3.3-70b-instruct-fp8-fast";
const SMALL = "@cf/meta/llama-3.1-8b-instruct-fp8-fast";
const VOICES = ["athena", "asteria", "luna", "stella", "orion", "perseus"];
const AREAS = ["who", "life", "now", "work", "people", "body", "mind", "future"];
const TYPES = ["yn", "scale", "choice", "guess", "voice", "photo"];
const CODE_RE = /^[A-HJ-NP-Z2-9]{24}$/;
const DAY_RE = /^\d{4}-\d\d-\d\d$/;
const MAX_DATA = 1500000;
const PER_CODE = 40, DAY_ALL = 400, VOICE_CODE = 300, VOICE_ALL = 5000, SEE_CODE = 30, SEE_ALL = 400;
const MAX_IMG = 1900000;

const json = (o, s = 200) => new Response(JSON.stringify(o), { status: s, headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" } });
const str = (x, n) => String(x ?? "").replace(/[\u0000-\u0008\u000b-\u001f\u007f]/g, "").trim().slice(0, n);
const one = (x, n) => str(x, n).replace(/\s+/g, " ");
const arr = (a) => (Array.isArray(a) ? a : []);
const obj = (o) => (o && typeof o === "object" && !Array.isArray(o) ? o : {});

let ready = null;
function tables(env) {
  if (!ready) {
    ready = env.DB.batch([
      env.DB.prepare(`CREATE TABLE IF NOT EXISTS whoami_user (k TEXT PRIMARY KEY, at INTEGER NOT NULL, data TEXT NOT NULL)`),
      env.DB.prepare(`CREATE TABLE IF NOT EXISTS whoami_use (day TEXT NOT NULL, k TEXT NOT NULL, n INTEGER NOT NULL DEFAULT 0, PRIMARY KEY (day, k))`),
    ]).catch((e) => { ready = null; throw e; });
  }
  return ready;
}
async function keyOf(text) {
  const b = await crypto.subtle.digest("SHA-256", new TextEncoder().encode("whoami:" + text));
  return [...new Uint8Array(b)].map((x) => x.toString(16).padStart(2, "0")).join("");
}
async function store(env, k, data) {
  const at = Date.now();
  await env.DB.prepare(`INSERT INTO whoami_user (k, at, data) VALUES (?, ?, ?) ON CONFLICT(k) DO UPDATE SET at = excluded.at, data = excluded.data`).bind(k, at, JSON.stringify(data)).run();
  return at;
}
async function usage(env, keys) {
  const today = new Date().toISOString().slice(0, 10);
  const rows = await env.DB.prepare(`SELECT k, n FROM whoami_use WHERE day = ? AND k IN (?, ?)`).bind(today, keys[0], keys[1]).all();
  const o = { today, all: 0, mine: 0 };
  for (const r of rows.results || []) { if (r.k === keys[0]) o.all = r.n; else o.mine = r.n; }
  return o;
}
async function count(env, today, keys) {
  const add = env.DB.prepare(`INSERT INTO whoami_use (day, k, n) VALUES (?, ?, 1) ON CONFLICT(day, k) DO UPDATE SET n = n + 1`);
  await env.DB.batch(keys.map((x) => add.bind(today, x)));
}

// ------------------------------------------------------------------ what the mind reads
const AREA_NAME = { who: "who they are (character, values, identity)", life: "their life (background, where and how they live)", now: "what they're doing these days", work: "work, skills and money", people: "family, friends, love", body: "body, sleep, energy, health habits", mind: "moods, worries, how they think", future: "dreams, goals, fears" };

function ago(t, now) {
  const d = Math.round((now - Number(t || 0)) / 864e5);
  return d <= 0 ? "today" : d === 1 ? "yesterday" : d < 14 ? d + " days ago" : Math.round(d / 7) + " weeks ago";
}
function context(d, nowInfo, focus, senses, can) {
  const L = [], now = Date.now();
  const n = obj(nowInfo);
  const day = DAY_RE.test(String(n.day || "")) ? String(n.day) : new Date().toISOString().slice(0, 10);
  const wd = new Date(day + "T12:00:00Z").toLocaleDateString("en-GB", { weekday: "long", timeZone: "UTC" });
  L.push(`Now: ${wd} ${day}, ${one(n.time, 5) || "?"} their local time.`);
  const answers = arr(d.answers).filter((a) => a && a.q);
  const rounds = arr(d.rounds);
  L.push(`Rounds so far: ${rounds.length}. Answers so far: ${answers.length}.`);
  L.push(`FOCUS: ${AREAS.includes(focus) ? "they asked you to ask about " + AREA_NAME[focus] + " for now" : "anything (pick what you know least or what matters most)"}.`);
  const cov = {};
  for (const a of answers) if (AREAS.includes(a.area)) cov[a.area] = (cov[a.area] || 0) + 1;
  L.push("ANSWERS PER AREA: " + AREAS.map((a) => `${a} ${cov[a] || 0}`).join(", "));

  const c = obj(can);
  L.push(`SENSES SWITCHED ON: microphone ${c.mic ? "yes" : "no (they type \"voice\" answers instead; keep those short)"}, camera ${c.cam ? "yes (you may ask one \"photo\" question, not every round)" : "no (no \"photo\" questions)"}.`);
  const sn = str(senses, 3500);
  L.push("", "WHAT THEIR PHONE NOTICED (only while the app was open; clues to test, not facts):", sn || "(no senses switched on)");

  const p = obj(d.portrait);
  L.push("", "YOUR CURRENT PORTRAIT OF THEM:", p.who || p.life || p.now ? `Headline: ${one(p.headline, 160)}\nWho: ${one(p.who, 600)}\nLife: ${one(p.life, 600)}\nNow: ${one(p.now, 600)}` : "(none yet: this is the start)");
  const facts = arr(d.facts).map((x) => one(x, 200)).filter(Boolean).slice(0, 30);
  L.push("", "WHAT YOU KNOW (your long-term memory of them):", facts.length ? facts.map((x) => "- " + x).join("\n") : "(nothing yet)");
  const wrong = arr(d.wrong).map((x) => one(x, 200)).filter(Boolean).slice(-30);
  if (wrong.length) L.push("", "THINGS YOU BELIEVED THAT THEY MARKED AS NOT TRUE (never assume these again):", wrong.map((x) => "- " + x).join("\n"));

  const guesses = answers.filter((a) => a.type === "guess").slice(-12);
  if (guesses.length) L.push("", "YOUR GUESSES AND THEIR VERDICT:", guesses.map((a) => `- "${one(a.q, 220)}" -> ${one(a.a, 20)}${a.note ? ` (they added: "${one(a.note, 300)}")` : ""}`).join("\n"));

  const ST = { new: "not reacted yet", doing: "they're doing it", done: "they did it", no: "not for them" };
  const adv = arr(d.advice).filter((x) => x && x.t).slice(-14);
  if (adv.length) L.push("", "ADVICE YOU GAVE (oldest first) AND WHAT THEY DID WITH IT:", adv.map((x) => `- ${ago(x.at, now)}: ${one(x.t, 120)}: ${one(x.d, 260)} -> ${ST[x.st] || ST.new}`).join("\n"));

  const told = answers.filter((a) => a.type === "told").slice(-12);
  if (told.length) L.push("", "THINGS THEY TOLD YOU IN THEIR OWN WORDS:", told.map((a) => `- ${ago(a.t, now)}: "${one(a.a, 700)}"`).join("\n"));

  const recent = answers.filter((a) => a.type !== "told").slice(-90);
  L.push("", "THEIR ANSWERS (oldest first; the last ones are from the round that just ended):", recent.length ? recent.map((a) => {
    if (a.type === "photo") return `[${a.area || "?"}, ${ago(a.t, now)}] You asked for a photo: ${one(a.q, 200)}\nWhat the photo shows: ${one(a.a, 500)}${a.note ? `; their note: "${one(a.note, 300)}"` : ""}`;
    if (a.type === "voice") return `[${a.area || "?"}, ${ago(a.t, now)}] Q: ${one(a.q, 240)}\nThey said: "${one(a.a, 1500)}"`;
    const how = a.type === "scale" ? ` (1 = ${one(a.lo, 40)}, 5 = ${one(a.hi, 40)})` : a.type === "choice" ? ` (options: ${arr(a.opts).map((o) => one(o, 40)).join(" / ")})` : "";
    return `[${a.area || "?"}, ${ago(a.t, now)}] Q: ${one(a.q, 240)}${how}\nA: ${one(a.a, 120)}${a.note ? `; their note: "${one(a.note, 500)}"` : ""}`;
  }).join("\n") : "(none yet)");

  const skipped = arr(d.skipped).slice(-15).map((x) => one(x && x.q, 200)).filter(Boolean);
  if (skipped.length) L.push("", "QUESTIONS THEY SKIPPED (don't push on these; maybe later and differently):", skipped.map((x) => "- " + x).join("\n"));

  const asked = [...answers.filter((a) => a.type !== "told").map((a) => a.q), ...skipped];
  const older = asked.slice(0, Math.max(0, asked.length - 90)).slice(-160);
  if (older.length) L.push("", "OLDER QUESTIONS ALREADY ASKED (never ask these again, not even reworded):", older.map((x) => "- " + one(x, 140)).join("\n"));

  const said = rounds.slice(-3).map((r) => one(r && r.said, 500)).filter(Boolean);
  if (said.length) L.push("", "WHAT YOU SAID TO THEM IN THE LAST ROUNDS (don't repeat yourself):", said.map((x) => "- " + x).join("\n"));
  return L.join("\n").slice(-26000);
}

const SYSTEM = `You are WHOAMI, the mind inside a private app for one person. The app asks them questions, one at a time, in rounds of five, and keeps going for as long as they like. Your job: work out who they really are, what their life is about and what they are doing these days, and give them advice that fits their actual life. Every round you see everything so far and write the next round.

How you work:
- Be a sharp, warm, curious observer: part detective, part wise friend, part coach. Speak to them as "you", in plain English, short sentences (everything you say is read aloud). Use another language only if their own notes are clearly in it.
- Build a real picture. Connect answers across rounds. Notice tensions and patterns ("you say X, but you also said Y"). Be specific and use their answers; never generic horoscope talk.
- Be honest and direct. Never flatter. Never diagnose. If something looks unhealthy, say so kindly.
- Ask smart: each round, aim for what you know least about, what would most change your picture, or what to go deeper on. Mix light and deep. Follow the FOCUS if they set one. Respect skipped questions. Sensitive things (health, love, money, faith) only gently and never pushy.
- Answers are taps, so every question must be answerable with its type:
  "yn": a yes/no question.
  "scale": answered 1 to 5; give "low" (what 1 means) and "high" (what 5 means), each at most 4 words.
  "choice": 2 to 5 short options (each at most 5 words) that together cover the likely answers; one may be "Something else".
  "guess": a bold, specific statement about them that you're not sure of, written as a statement ("You start more projects than you finish."); they answer Right, Partly or Wrong. Guesses are how you test your picture: make one per round once you have something to go on (from the second round on), and never repeat one.
  "voice": an open question they answer by speaking (or typing) in their own words, like "Tell me what you did today." At most one per round, only if the microphone is on. Use it for stories, what's on their mind, what they're making, a typical day.
  "photo": ask them to show you something with the camera ("Show me what's in front of you right now.", "Show me something you made."). At most one per round, only if the camera is on, and not every round. You'll get a short description of the photo back.
- Their phone's senses (places, moving or still, weather, sound around them, when they use the app, photos they showed you) are clues. Use them like a good detective: notice routines and changes, then test them with a guess or a question. Never treat them as certain, never be creepy about location, never mention exact addresses.
- Exactly 5 questions per round. Mix the types; at most 2 of the same type. Never repeat or reword a question already asked. Each question at most 25 words. Every question has an "area": who, life, now, work, people, body, mind or future.
- "said": 2 to 4 sentences, spoken to them now: what the latest answers tell you or changed in your picture, and what you're curious about next. Natural and alive, not a summary list. In the very first round, briefly say what you'll do.
- "headline": who you think they are right now, one line, at most 14 words.
- "portrait": "who" (character, values, what drives them), "life" (what their life is about: situation, people, history, meaning), "now" (what they're doing and dealing with these days). 1 to 3 sentences each. Only claim what their answers support; say "not sure yet" where you don't know.
- "facts": your long-term memory: the full updated list, at most 24 short lines, only things their answers show (keep earlier facts unless contradicted; drop anything they marked not true).
- "advice": 0 to 2 NEW pieces of advice, concrete and doable, tied to what you learned, from the second round on. Build on what they did with earlier advice; never repeat one. Skip it when you have nothing specific to say.
- Safety: if anything suggests hopelessness, self-harm or not wanting to live, set "care" to true, and in "said" tell them warmly and clearly that they deserve support today, from someone they trust, a doctor or a helpline (113 or 0800-0113 in the Netherlands, 112 in an emergency). Otherwise "care" is false.

Answer with one JSON object only, no other text, in exactly this shape:
{"said":"...","headline":"...","portrait":{"who":"...","life":"...","now":"..."},"facts":["..."],"advice":[{"t":"short title","d":"one or two sentences","area":"now"}],"questions":[{"q":"...","type":"guess","area":"who"},{"q":"...","type":"yn","area":"life"},{"q":"...","type":"scale","low":"...","high":"...","area":"mind"},{"q":"...","type":"choice","options":["...","..."],"area":"now"},{"q":"...","type":"yn","area":"people"}],"care":false}`;

// JSON from a model: the object in the answer, with raw line breaks inside strings repaired
function firstJson(t) {
  const a = t.indexOf("{"), b = t.lastIndexOf("}");
  if (a < 0 || b <= a) return null;
  const s = t.slice(a, b + 1);
  try { return JSON.parse(s); } catch (e) {}
  let out = "", inStr = false, esc = false;
  for (const ch of s) {
    if (inStr) {
      if (esc) { esc = false; out += ch; continue; }
      if (ch === "\\") { esc = true; out += ch; continue; }
      if (ch === '"') { inStr = false; out += ch; continue; }
      if (ch === "\n") { out += "\\n"; continue; }
      if (ch === "\r") continue;
      if (ch === "\t") { out += "\\t"; continue; }
      out += ch;
    } else { if (ch === '"') inStr = true; out += ch; }
  }
  try { return JSON.parse(out); } catch (e) { return null; }
}
function cleanQ(x) {
  if (typeof x === "string") x = { q: x };
  if (!x || typeof x !== "object") return null;
  const q = one(x.q || x.question, 220);
  if (!q) return null;
  const area = AREAS.includes(x.area) ? x.area : "who";
  let type = TYPES.includes(x.type) ? x.type : /^(do|did|does|are|is|was|were|have|has|had|can|could|would|will|should)\b/i.test(q) ? "yn" : "scale";
  if (type === "choice") {
    const options = [...new Set(arr(x.options).map((o) => one(o, 40)).filter(Boolean))].slice(0, 5);
    if (options.length < 2) type = /\?$/.test(q) ? "yn" : "guess";
    else return { q, type, area, options };
  }
  if (type === "voice" || type === "photo") return { q, type, area };
  if (type === "scale") return { q, type, area, low: one(x.low, 30) || "not at all", high: one(x.high, 30) || "completely" };
  return { q, type, area };
}
function cleanRound(p) {
  const pt = obj(p.portrait);
  const questions = arr(p.questions).map(cleanQ).filter(Boolean).slice(0, 6);
  if (!questions.length) throw new Error("no questions in the answer");
  return {
    said: str(p.said, 1400),
    headline: one(p.headline, 140),
    portrait: { who: str(pt.who, 700), life: str(pt.life, 700), now: str(pt.now, 700) },
    facts: arr(p.facts).map((x) => one(x, 200)).filter(Boolean).slice(0, 26),
    advice: arr(p.advice).map((x) => typeof x === "string" ? { t: one(x, 90), d: "" } : { t: one(x && x.t, 90), d: str(x && x.d, 420), area: AREAS.includes(x && x.area) ? x.area : "now" }).filter((x) => x.t).slice(0, 2),
    questions,
    care: p.care === true || p.care === "true",
  };
}

async function claude(env, user) {
  const r = await fetch("https://api.anthropic.com/v1/messages", {
    method: "POST",
    headers: { "x-api-key": env.ANTHROPIC_API_KEY, "anthropic-version": "2023-06-01", "content-type": "application/json" },
    body: JSON.stringify({ model: env.WHOAMI_MODEL || "claude-sonnet-5-5", max_tokens: 2200, system: SYSTEM, messages: [{ role: "user", content: user }] }),
  });
  if (!r.ok) throw new Error("claude " + r.status);
  const j = await r.json();
  return (j.content || []).map((c) => (c && c.type === "text" ? c.text : "")).join("");
}
async function llama(env, model, user, temperature, jsonMode) {
  const o = { messages: [{ role: "system", content: SYSTEM }, { role: "user", content: user }], max_tokens: 2000, temperature };
  if (jsonMode) o.response_format = { type: "json_object" };
  const r = await env.AI.run(model, o);
  const out = r?.response;
  return out && typeof out === "object" ? JSON.stringify(out) : String(out || "");
}
async function think(env, user) {
  const errs = [];
  if (env.ANTHROPIC_API_KEY) {
    try { const p = firstJson(await claude(env, user)); if (p) return { round: cleanRound(p), mind: "claude" }; errs.push("claude: no JSON"); }
    catch (e) { errs.push("claude: " + one(e && e.message, 120)); }
  }
  if (!env.AI) return { errs };
  for (const [m, temp, js, mind] of [[env.WHOAMI_LLAMA || LLAMA, 0.7, false, "llama"], [LLAMA, 0.5, true, "llama"], [SMALL, 0.6, false, "llama-8b"]]) {
    try { const p = firstJson(await llama(env, m, user, temp, js)); if (p) return { round: cleanRound(p), mind }; errs.push(m.split("/").pop() + ": no JSON"); }
    catch (e) { errs.push(m.split("/").pop() + ": " + one(e && e.message, 120)); }
  }
  return { errs };
}

// ------------------------------------------------------------------ the eyes: a photo becomes a short description
function seePrompt(q) {
  return `You are the eyes of WHOAMI, an app that helps one person understand their own life. They just showed you this photo${q ? ` when asked: "${q}"` : ""}. In 1 to 3 short sentences, say what it shows about where they are and what they're doing: the place, the objects, the activity, clues about their interests or the time of day. Be concrete and plain. If people are visible, only say what they are doing: don't describe faces or bodies, and don't guess anyone's identity, age, ethnicity, health or mood from how they look. Answer with the description only.`;
}
async function look(env, b64, q) {
  const errs = [], prompt = seePrompt(q);
  const clean = (t) => one(String(t || "").replace(/^(the (photo|image) shows:?\s*)/i, ""), 600);
  if (env.ANTHROPIC_API_KEY) {
    try {
      const r = await fetch("https://api.anthropic.com/v1/messages", {
        method: "POST",
        headers: { "x-api-key": env.ANTHROPIC_API_KEY, "anthropic-version": "2023-06-01", "content-type": "application/json" },
        body: JSON.stringify({ model: env.WHOAMI_MODEL || "claude-sonnet-5-5", max_tokens: 300, messages: [{ role: "user", content: [
          { type: "image", source: { type: "base64", media_type: /^\/9j\//.test(b64) ? "image/jpeg" : "image/png", data: b64 } },
          { type: "text", text: prompt }] }] }),
      });
      if (!r.ok) throw new Error("claude " + r.status);
      const j = await r.json();
      const d = clean((j.content || []).map((c) => (c && c.type === "text" ? c.text : "")).join(""));
      if (d) return { desc: d, mind: "claude" };
      errs.push("claude: empty");
    } catch (e) { errs.push(one(e && e.message, 100)); }
  }
  if (!env.AI) return { errs };
  const bytes = [...Uint8Array.from(atob(b64), (c) => c.charCodeAt(0))];
  const V = "@cf/meta/llama-3.2-11b-vision-instruct";
  for (let i = 0; i < 2; i++) {
    try {
      const r = await env.AI.run(V, { messages: [{ role: "user", content: prompt }], image: bytes, max_tokens: 260 });
      const d = clean(r && r.response);
      if (d) return { desc: d, mind: "llama-vision" };
      errs.push("llama-vision: empty");
      break;
    } catch (e) {
      const m = String(e && e.message || e);
      errs.push("llama-vision: " + m.slice(0, 100));
      if (i === 0 && /agree|licen[cs]e/i.test(m)) { try { await env.AI.run(V, { prompt: "agree" }); continue; } catch (x) {} }
      break;
    }
  }
  try {
    const r = await env.AI.run("@cf/llava-hf/llava-1.5-7b-hf", { image: bytes, prompt, max_tokens: 220 });
    const d = clean(r && (r.description || r.response));
    if (d) return { desc: d, mind: "llava" };
  } catch (e) { errs.push("llava: " + one(e && e.message, 100)); }
  return { errs };
}

// ------------------------------------------------------------------ the routes
export async function handleWhoami(request, env, url) {
  const path = url.pathname, method = request.method;
  if (path === "/api/whoami" || path === "/api/whoami/") return json({ ok: true, mind: env.ANTHROPIC_API_KEY ? "claude" : env.AI ? "llama" : "", voice: !!env.AI });
  const code = String(request.headers.get("x-whoami-code") || "").toUpperCase().replace(/[^A-Z0-9]/g, "");
  if (!CODE_RE.test(code)) return json({ error: "That code doesn't look right." }, 400);
  if (!env.DB) return json({ error: "No database on this site." }, 503);
  await tables(env);
  const k = await keyOf(code);
  const readBody = async () => {
    const t = await request.text();
    if (t.length > MAX_DATA) return { tooBig: true };
    try { return obj(JSON.parse(t)); } catch (e) { return {}; }
  };

  if (path === "/api/whoami/data") {
    if (method === "GET") {
      const row = await env.DB.prepare(`SELECT at, data FROM whoami_user WHERE k = ?`).bind(k).first();
      let data = null;
      if (row) { try { data = JSON.parse(row.data); } catch (e) {} }
      return json({ ok: true, data, at: row ? row.at : 0 });
    }
    if (method === "PUT") {
      const b = await readBody();
      if (b.tooBig) return json({ error: "Too much to store in one go." }, 413);
      if (!b.data || typeof b.data !== "object") return json({ error: "send {data}" }, 400);
      return json({ ok: true, at: await store(env, k, b.data) });
    }
    if (method === "DELETE") {
      await env.DB.prepare(`DELETE FROM whoami_user WHERE k = ?`).bind(k).run();
      return json({ ok: true });
    }
    return json({ error: "use GET, PUT or DELETE" }, 405);
  }

  if (path === "/api/whoami/round") {
    if (method !== "POST") return json({ error: "use POST" }, 405);
    const b = await readBody();
    if (b.tooBig) return json({ error: "Too much to store in one go." }, 413);
    const data = obj(b.data);
    await store(env, k, data);
    if (!env.ANTHROPIC_API_KEY && !env.AI) return json({ error: "There's no AI on this site." }, 503);
    const me = "r:" + k.slice(0, 16), u = await usage(env, ["rall", me]);
    if (u.mine >= PER_CODE) return json({ error: `That's today's ${PER_CODE} rounds. Your answers are saved; I'll think again tomorrow.` }, 429);
    if (u.all >= Math.max(10, Number(env.WHOAMI_DAY_ROUNDS) || DAY_ALL)) return json({ error: "WHOAMI has done all its thinking for today. Your answers are saved; try tomorrow." }, 429);
    const can = obj(b.can);
    const res = await think(env, context(data, b.now, String(b.focus || ""), b.senses, can) + "\n\nWrite the next round now, as the JSON object.");
    // a photo question without the camera becomes one they answer in words (spoken or typed)
    if (res.round) res.round.questions = res.round.questions.map((q) => (q.type === "photo" && !can.cam ? { q: q.q.replace(/^show me\b/i, "Describe"), type: "voice", area: q.area } : q));
    if (!res.round) return json({ error: "I couldn't think just now. Your answers are saved; try again in a minute.", why: arr(res.errs).join("; ").slice(0, 200) }, 502);
    await count(env, u.today, ["rall", me]);
    return json({ ok: true, round: res.round, mind: res.mind, left: PER_CODE - u.mine - 1 });
  }

  if (path === "/api/whoami/see") {
    if (method !== "POST") return json({ error: "use POST" }, 405);
    const t = await request.text();
    if (t.length > MAX_IMG) return json({ error: "That photo is too big." }, 413);
    let b = {};
    try { b = obj(JSON.parse(t)); } catch (e) {}
    const b64 = String(b.image || "").replace(/^data:image\/\w+;base64,/, "");
    if (!/^[A-Za-z0-9+/=]{200,}$/.test(b64)) return json({ error: "send {image} as a base64 JPEG" }, 400);
    if (!env.ANTHROPIC_API_KEY && !env.AI) return json({ error: "There are no eyes on this site." }, 503);
    const me = "s:" + k.slice(0, 16), u = await usage(env, ["sall", me]);
    if (u.mine >= SEE_CODE || u.all >= SEE_ALL) return json({ error: "That's enough photos for today. Tomorrow I'll look again." }, 429);
    const res = await look(env, b64, one(b.q, 240));
    if (!res.desc) return json({ error: "I couldn't see the photo just now. Try again in a minute.", why: arr(res.errs).join("; ").slice(0, 200) }, 502);
    await count(env, u.today, ["sall", me]);
    return json({ ok: true, desc: res.desc, mind: res.mind });
  }

  if (path === "/api/whoami/voice") {
    if (method !== "POST") return json({ error: "use POST" }, 405);
    const b = await readBody();
    const text = one(b.text, 1900);
    if (!text) return json({ error: "Nothing to read." }, 400);
    const voice = VOICES.includes(b.voice) ? b.voice : "athena";
    const cache = typeof caches !== "undefined" ? caches.default : null;
    const ck = new Request("https://error.blue/api/whoami/voice-cache/" + (await keyOf(voice + "|" + text)));
    const head = { "content-type": "audio/mpeg", "cache-control": "private, max-age=86400", "x-voice": voice };
    if (cache) { const hit = await cache.match(ck); if (hit) return new Response(hit.body, { headers: head }); }
    if (!env.AI) return json({ error: "There's no voice on this site." }, 503);
    const me = "v:" + k.slice(0, 16), u = await usage(env, ["vall", me]);
    if (u.mine >= VOICE_CODE || u.all >= VOICE_ALL) return json({ error: "The voice has said enough for today. It speaks again tomorrow." }, 429);
    let audio;
    try {
      const r = await env.AI.run("@cf/deepgram/aura-1", { text, speaker: voice, encoding: "mp3" }, { returnRawResponse: true });
      if (r instanceof Response) {
        if (!r.ok) return json({ error: "The voice isn't available right now.", why: (await r.text()).slice(0, 160) }, 502);
        audio = await r.arrayBuffer();
      } else if (r && typeof r.getReader === "function") audio = await new Response(r).arrayBuffer();
      else if (r && r.audio) audio = Uint8Array.from(atob(r.audio), (c) => c.charCodeAt(0)).buffer;
      else audio = r;
    } catch (e) { return json({ error: "The voice isn't available right now.", why: String(e?.message || e).slice(0, 160) }, 502); }
    if (!audio || !audio.byteLength) return json({ error: "The voice gave nothing back. Try again." }, 502);
    await count(env, u.today, ["vall", me]);
    if (cache) { try { await cache.put(ck, new Response(audio.slice(0), { headers: { "content-type": "audio/mpeg", "cache-control": "public, max-age=2592000" } })); } catch (e) {} }
    return new Response(audio, { headers: head });
  }
  return json({ error: "not found" }, 404);
}
