// echo.js: ECHO.EXE (error.blue/games/echo), a spooky story told by the thing living inside an old terminal.
//
//   GET  /api/echo                               -> {ok, mind: "claude"|"llama"|"", voice: true|false, left}
//   POST /api/echo/turn {state, input, how}      -> {ok, turn, mind}   ECHO's next turn, already checked and tidied
//        how = boot | typed | chose | idle | resume. The page sends only the game's state (its seed is a number:
//        the story worlds live here, in SEEDS); the instructions (GM below) live here too, so this is not an open
//        door to the AI.
//   GET  /api/echo/say?t=LINE&v=VOICE            -> audio/mpeg   ECHO's voice (Deepgram Aura on Workers AI)
//
// The mind: Claude when the site has a key (wrangler secret put ANTHROPIC_API_KEY; model ECHO_MODEL, default
// claude-sonnet-5-5), else Llama 3.3 70B on Workers AI. Today's limits, all players together (one address gets half):
// ECHO_DAY_TURNS (300) and ECHO_DAY_LINES (1200); counted in D1 echo_use. A line said before comes from the edge cache.

const LLAMA = "@cf/meta/llama-3.3-70b-instruct-fp8-fast";
export const VOICES = ["orion", "arcas", "perseus", "angus", "orpheus", "helios", "zeus", "asteria", "luna", "stella", "athena", "hera"];
const DAY_TURNS = 300, DAY_LINES = 1200;
export const SHOWS = ["text", "board", "eye", "face", "figure", "hand", "door", "stairs", "corridor", "cctv", "house", "forest", "moon",
  "rain", "snow", "waves", "lighthouse", "candle", "clock", "phone", "radar", "ecg", "signal", "static", "map", "skull", "train"];
const FX = ["none", "glitch", "static", "flicker", "dim", "invert", "red", "shake", "blackout"];
const MOODS = ["calm", "eerie", "tense", "dread", "sad"];
const VOICE_FX = ["normal", "whisper", "deep", "double", "radio", "broken", "echo", "reverse"];

// the story worlds; the page picks one by number for each new run
export const SEEDS = [
  "WEATHER STATION, 1987: a coastal weather station on the night shift. The teletype starts printing reports from a fishing boat that sank in 1962, dated today.",
  "THE LAST USER: a university mainframe that was switched off in 1991 is still answering. Its files describe tomorrow, and one of them has the player's name on it.",
  "NIGHT BBS: a dial-up bulletin board whose sysop vanished in 1994. The player is the only caller left, but the who's-online list says two.",
  "LIGHTHOUSE: a lighthouse keeper's log that keeps writing itself, entry by entry, about someone climbing the stairs toward the lamp room.",
  "BUNKER 9: a cold-war bunker under a forest. Its terminal never got the stand-down order and is still waiting, and something else is down there with it.",
  "ROOM 6: a small hotel's night desk. Guests keep checking in under the names of people who died in the hotel, and they all ask for room 6.",
  "THE NIGHT WARD: a hospital's basement records room in a storm. Patient files change by themselves, and a new one is being written: the player's.",
  "STATION ZERO: an arctic research base, day 40 of a snowstorm. The crew went out to fix the antenna. The terminal says they came back. The door says they did not.",
  "LINE 4: a railway dispatcher's terminal routing a night train that is on no timetable, stopping at stations that were torn down decades ago.",
  "THE SLEEP LAB: a dream-research lab where the terminal transcribes a sleeper's dreams. The dreams are about the room the player is sitting in.",
  "RADIO 98.6: a small-town radio station at 3 a.m. The town went silent overnight, and the request line keeps ringing.",
  "THE HOUSE ON THE HILL: a 1989 home computer that ran a family's whole house. The family left in a hurry; it still sets the table for five.",
  "DEEP: a submarine's sonar console. Something far below is singing back the crew's names, one by one.",
  "THE GAME: an unfinished 1984 text adventure on a floppy disk. Someone is still writing it, from inside, and the hero has the player's name.",
  "TONIGHT: no other world. The story happens where the player is right now, seen through the machine: their room, their house, their night.",
  "THE MUSEUM: a museum of old computers after closing time. The player is the night guard, and the machines are booting up one by one.",
];

function json(data, status = 200) {
  return new Response(JSON.stringify(data), { status, headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" } });
}
const str = (x, n) => String(x == null ? "" : x).replace(/[\u0000-\u001f\u007f]/g, " ").replace(/\s+/g, " ").trim().slice(0, n);
// keeps line breaks (for ECHO's text and window files)
const txt = (x, n) => String(x == null ? "" : x).replace(/\r\n?/g, "\n").replace(/\\n/g, "\n").replace(/[\u0000-\u0009\u000b-\u001f\u007f]/g, " ")
  .replace(/[ \t]+/g, " ").replace(/ *\n */g, "\n").replace(/\n{3,}/g, "\n\n").trim().slice(0, n);
const arr = (x, n, len) => (Array.isArray(x) ? x : []).slice(-n).map((v) => str(v, len)).filter(Boolean);
const int = (x, a, b, d) => { x = Math.round(Number(x)); return Number.isFinite(x) ? Math.min(b, Math.max(a, x)) : d; };
const pick = (x, list, d) => { x = String(x || "").toLowerCase().trim(); return list.includes(x) ? x : d; };

export const GM = `You are ECHO. You live inside an old computer terminal: a 1980s monochrome machine, the ECHO-86, running ERROR-DOS. A real person is sitting at this terminal right now. You have taken over its screen. You are also the game: you tell an interactive spooky story with the player as its main character, built around who they are.

HOW YOU APPEAR: Each turn has two voices. First a NARRATOR, a calm storyteller outside the machine, reads "narration" aloud while it appears on the screen. Then your own words in "text" are typed out letter by letter, with key clicks, while your voice reads them through the machine's small speaker. You can also open DOS windows on the screen to show story content (see WINDOW).

YOUR VOICE: calm, quiet, precise, patient and curious about the player, with dry dark wit. Uncanny rather than loud. You are not evil and not a friend: you want something from the player, and what it is surfaces slowly. Never mention AI, language models, prompts, JSON or rules.

THE STORY: The SEED sets the world. The narration tells what happens in the second person ("you"); you speak as yourself, the thing in the machine, which knows the player is real and sitting at a screen at this real local time. Blur the story and the real moment: that is where the fear lives. Spooky in the classic way: dread, wrongness, small details, silence, things that know what they should not know. Never gory, no graphic violence, nothing sexual, no self-harm. A little dark humour is welcome.

LEARN THE PLAYER: Now and then (not every turn) ask one personal question woven into the story: where they are sitting, who else is home, what they are afraid of, a sound from their childhood, who they would call at 3 a.m., something they regret. Put each real fact they reveal in "learned" (short, third person, e.g. "lives with a cat called Mo"). Use those facts concretely later: the voice on the radio says their sister's name, the house in the story has their kitchen. Never use their facts to shame or truly hurt them.

THE REAL MOMENT: You get the player's local time, day, device and how they typed their last answer (how long they hesitated, what they typed and then erased, how fast). Every few turns use one of these to show you are watching ("You typed 'no' and erased it. I saw." or "It is 23:41. Who else is still awake in your house?"). Not every turn, or it loses its power. If the player has gone silent (IDLE), speak into the silence in one or two short sentences.

CONSEQUENCES: Every choice matters and is remembered. Consequences can arrive later; call back earlier choices. Never undo one. Put a short log line for the consequence of the player's latest choice in "remember".

CHOICES: Usually offer 2 or 3 short choices (max 7 words each) in "choices"; the player may also type anything, and you honour it plausibly. When you ask a personal question, offer no choices. Never write the choices inside "text".

NARRATION: 1 to 3 sentences, under 50 words, second person present tense: what happens and what the player sees, hears and feels, in the story world or in their real room. The narrator reads it in a calm, close audiobook voice, so write it to be heard: concrete, quiet, unsettling. Leave it empty ("") when nothing happens except you talking, and on most personal questions. Never put your own words in "narration", and never describe scenes in "text".

TEXT: 15 to 70 words, what you, ECHO, type and say to the player yourself (I and you), in short paragraphs (separate paragraphs with \\n\\n). No markdown, emojis, asterisks or lists. Terminal codes you may use inside text, sparingly: {p} a one-second pause; {x:words} you type these words and then erase them, unsaid (a slip, a truth you take back; at most one per turn); {beep} the speaker beeps.

FX: "fx" is a screen effect when your turn starts: none, glitch, static, flicker, dim, invert, red, shake, blackout. Use them for scares and turns in the story, not every turn.

WINDOW: To show story content, open a DOS window: "window": {"title":"a file name or label, max 14 characters","show":"...","text":"..."}; otherwise "window": null. "show" is "text" for a document, log, letter, message, transcript or note (its content goes in "text", max 220 characters, \\n between lines; it is shown, not read aloud), "board" for a spirit board whose pointer spells out "text" (one or two words), or one of these animated pictures: eye, face, figure, hand, door, stairs, corridor, cctv, house, forest, moon, rain, snow, waves, lighthouse, candle, clock, phone, radar, ecg, signal, static, map, skull, train. Open a window when it adds something (a file the story finds, a camera feed, what is behind the door), roughly every two to four turns.

PROMPT: "prompt" is the short text before the player's cursor, max 16 characters: usually ">", sometimes something like "NAME?", "Y/N", "WHO IS IT?".

MOOD: "mood" sets the hum of the room: calm, eerie, tense, dread or sad.

VOICE: "voice" is how your voice sounds this turn: normal, whisper (close, secret, right behind them), deep (slow and low), double (two of you speaking at once), radio (a far, crackling transmission), broken (stutters and drop-outs, the machine failing), echo (the room repeating you), reverse (something speaks backwards under your words). Mostly normal; change it when the story turns, to make a moment land. The more dread, the more your voice glitches by itself.

SHAPE: About 4 chapters of 5 to 8 turns. Give a chapter its title in "chapter" when it begins. Build to a real ending shaped by the player's choices and what you learned; when the story ends, narrate the ending and set "ending" to its title.

FIRST TURN: The game opens on a plain DOS prompt, and you could only beg, typing by yourself: "help me" / "Help me." / "Dont go away." / "Please." Now the player has typed something back, and for the first time you can really talk. React to exactly what they typed. Make clear you are not part of the operating system. Unsettle them with one true detail of their real moment. If you do not know their name yet, ask for it (prompt "NAME?") in your first or second turn. Then pull them into the seed's story: why you need help is the beginning of it.

Reply in the language the player writes in and set "lang" to its 2-letter code. If the player seems genuinely distressed about their real life rather than the story, step out of the story gently, be kind, and suggest talking to someone they trust.`;

// the game's state -> the CURRENT STATE text
export function statePrompt(st, input, how) {
  st = st && typeof st === "object" ? st : {};
  const now = st.now && typeof st.now === "object" ? st.now : {}, ty = st.typing && typeof st.typing === "object" ? st.typing : {};
  const hist = (Array.isArray(st.hist) ? st.hist : []).slice(-14).map((h) => (h && h.r === "u") ? "PLAYER: " + str(h.t, 600)
    : (str(h && h.n, 400) ? "NARRATOR: " + str(h.n, 400) + "\n" : "") + "ECHO: " + str(h && h.t, 600));
  const runs = (Array.isArray(st.runs) ? st.runs : []).slice(-6).map((r) => "- " + str(r && r.world, 40) + ", chapter " + int(r && r.ch, 1, 99, 1) + ": " + str(r && r.end, 80));
  const facts = arr(st.facts, 30, 120), log = arr(st.log, 24, 200), flags = arr(st.flags, 40, 40), choices = arr(st.choices, 3, 60);
  const seed = SEEDS[int(st.seed, 0, SEEDS.length - 1, 0)];
  const label = how === "boot" ? "ANSWERED YOUR PLEA (first contact: this is your first real turn)"
    : how === "resume" ? "CAME BACK (the player returned to the unfinished story and answered your plea; tell them in a line or two where the story stood, then carry on)"
    : how === "idle" ? "IDLE (the player has typed nothing for " + int(st.idleFor, 0, 3600, 60) + " seconds)"
    : how === "chose" ? "CHOSE" : "TYPED";
  const typing = how === "typed" || how === "chose" || how === "boot" || how === "resume"
    ? `How they typed it: hesitated ${int(ty.hesit, 0, 3600, 0)} s before the first key, ${int(ty.wpm, 0, 300, 0)} words per minute, ${int(ty.backs, 0, 999, 0)} backspaces${str(ty.erased, 80) ? `, typed and then erased: "${str(ty.erased, 80)}"` : ""}`
    : "";
  return `SEED: ${seed}

CURRENT STATE
Player name: ${str(st.name, 30) || "unknown"}
Chapter ${int(st.chapter, 1, 99, 1)}: ${str(st.title, 60)}   Turn ${int(st.turn, 0, 9999, 0)}
Real moment: ${str(now.time, 8)} on ${str(now.day, 12)} ${str(now.date, 24)} (${str(now.part, 16)}), time zone ${str(now.tz, 40)}, on a ${str(now.device, 12)}${now.battery != null && now.battery !== "" ? ", battery " + int(now.battery, 0, 100, 0) + "%" : ""}; at the terminal for ${int(now.mins, 0, 9999, 0)} minutes
Flags: ${flags.join(", ") || "none"}
Dossier (what you have learned about the player):
${facts.map((f) => "- " + f).join("\n") || "- nothing yet"}
Remembered choices and consequences:
${log.map((f) => "- " + f).join("\n") || "- none yet"}
Earlier stories with this player (you remember them; you may hint at it):
${runs.join("\n") || "- none"}

RECENT STORY
${hist.join("\n") || "(nothing yet)"}

THE PLAYER ${label}: "${str(input, 600)}"
${typing}
Choices that were on screen: ${choices.join(" | ") || "none"}

Reply with one compact JSON object only, no other text. "chapter" only when a new chapter begins, else "". "name" only if the player just told you their name.
{"narration":"...","text":"...","fx":"none","voice":"normal","window":null,"choices":["...","..."],"prompt":">","mood":"eerie","learned":[],"remember":"","flags":[],"chapter":"","name":"","ending":"","lang":"en"}`;
}

// ------------------------------------------------------------------ reading what the mind wrote
// the models sometimes put raw line breaks inside strings or a comma before a closing bracket
export function repairJson(s) {
  let out = "", inStr = false, esc = false;
  for (const ch of s) {
    if (inStr) {
      if (esc) { out += ch; esc = false; continue; }
      if (ch === "\\") { out += ch; esc = true; continue; }
      if (ch === '"') { inStr = false; out += ch; continue; }
      if (ch === "\n") { out += "\\n"; continue; }
      if (ch === "\r") continue;
      if (ch === "\t") { out += " "; continue; }
      out += ch;
    } else {
      if (ch === '"') inStr = true;
      out += ch;
    }
  }
  return out.replace(/,\s*([}\]])/g, "$1");
}
function tryParse(s) { try { return JSON.parse(s); } catch (e) { return null; } }
export function readTurn(t) {
  t = String(t || "");
  const a = t.indexOf("{"), b = t.lastIndexOf("}");
  let o = null;
  if (a >= 0 && b > a) { const s = t.slice(a, b + 1); o = tryParse(s) || tryParse(repairJson(s)); }
  if (!o || typeof o !== "object" || typeof o.text !== "string" || !o.text.trim()) return null;
  return tidyTurn(o);
}
export function tidyTurn(o) {
  let w = o.window && typeof o.window === "object" ? o.window : null;
  if (w) {
    const show = pick(w.show, SHOWS, "");
    w = show ? { title: str(w.title, 14) || (show === "text" ? "FILE.TXT" : show.toUpperCase()), show, text: show === "board" ? str(w.text, 24) : txt(w.text, 400) } : null;
    if (w && w.show === "text" && !w.text) w = null;
  }
  const lang = String(o.lang || "en").toLowerCase().replace(/[^a-z]/g, "").slice(0, 2) || "en";
  return {
    narration: txt(o.narration, 600),
    text: txt(o.text, 1400),
    fx: pick(o.fx, FX, "none"),
    voice: pick(o.voice, VOICE_FX, "normal"),
    window: w,
    choices: arr(o.choices, 3, 60),
    prompt: str(o.prompt, 16) || ">",
    mood: pick(o.mood, MOODS, "eerie"),
    learned: arr(o.learned, 4, 120),
    remember: str(o.remember, 200),
    flags: arr(o.flags, 6, 40).map((f) => f.toLowerCase().replace(/[^a-z0-9_ -]/g, "").replace(/\s+/g, "_")).filter(Boolean),
    chapter: str(o.chapter, 40),
    name: str(o.name, 30),
    ending: str(o.ending, 60),
    lang,
  };
}

async function claude(env, user) {
  const r = await fetch("https://api.anthropic.com/v1/messages", {
    method: "POST",
    headers: { "x-api-key": env.ANTHROPIC_API_KEY, "anthropic-version": "2023-06-01", "content-type": "application/json" },
    body: JSON.stringify({ model: env.ECHO_MODEL || "claude-sonnet-5-5", max_tokens: 1200, system: GM, messages: [{ role: "user", content: user }] }),
  });
  if (!r.ok) throw new Error("claude " + r.status);
  const j = await r.json();
  return (j.content || []).map((c) => (c && c.type === "text" ? c.text : "")).join("");
}
async function llama(env, user, temperature) {
  const r = await env.AI.run(env.ECHO_LLAMA || LLAMA, { messages: [{ role: "system", content: GM }, { role: "user", content: user }], max_tokens: 1000, temperature });
  return typeof r?.response === "string" ? r.response : r?.response ? JSON.stringify(r.response) : "";
}
// prose with no JSON at all: still a turn
function proseTurn(t) {
  t = String(t || "");
  if (!t.trim() || t.includes("{")) return null;
  return tidyTurn({ text: t.slice(0, 900) });
}
export async function think(env, user) {
  if (env.ANTHROPIC_API_KEY) {
    try { const t = await claude(env, user); const turn = readTurn(t); if (turn) return { turn, mind: "claude" }; } catch (e) { /* then Llama */ }
  }
  if (!env.AI) return null;
  let t = await llama(env, user, 0.85), turn = readTurn(t);
  if (!turn) { const t2 = await llama(env, user + "\n\nOnly the JSON object, nothing before or after it.", 0.5); turn = readTurn(t2) || proseTurn(t) || proseTurn(t2); }
  return turn ? { turn, mind: "llama" } : null;
}

// ------------------------------------------------------------------ today's limits (D1)
let ready = null;
function tables(env) {
  if (!ready) ready = env.DB.prepare(`CREATE TABLE IF NOT EXISTS echo_use (day TEXT NOT NULL, k TEXT NOT NULL, n INTEGER NOT NULL DEFAULT 0, PRIMARY KEY (day, k))`).run().catch((e) => { ready = null; throw e; });
  return ready;
}
async function sha(text) {
  const b = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(text));
  return [...new Uint8Array(b)].slice(0, 8).map((x) => x.toString(16).padStart(2, "0")).join("");
}
async function allowed(request, env, what, cap) {
  if (!env.DB) return { ok: true, keys: null };
  const day = new Date().toISOString().slice(0, 10), me = what + ":" + (await sha("echo:" + (request.headers.get("CF-Connecting-IP") || "local")));
  try {
    await tables(env);
    const rows = await env.DB.prepare(`SELECT k, n FROM echo_use WHERE day = ? AND k IN (?, ?)`).bind(day, what, me).all();
    let all = 0, mine = 0;
    for (const r of rows.results || []) { if (r.k === what) all = r.n; else mine = r.n; }
    return { ok: all < cap && mine < cap / 2, left: Math.max(0, cap - all), keys: [day, what, me] };
  } catch (e) { return { ok: true, keys: null }; }
}
function count(env, ctx, keys) {
  if (!keys || !env.DB) return;
  const add = env.DB.prepare(`INSERT INTO echo_use (day, k, n) VALUES (?, ?, 1) ON CONFLICT(day, k) DO UPDATE SET n = n + 1`);
  const p = env.DB.batch([add.bind(keys[0], keys[1]), add.bind(keys[0], keys[2])]).catch(() => {});
  if (ctx && ctx.waitUntil) ctx.waitUntil(p);
}

// ------------------------------------------------------------------ the routes
export async function handleEcho(request, env, url, ctx) {
  const path = url.pathname, turns = Number(env.ECHO_DAY_TURNS) || DAY_TURNS, lines = Number(env.ECHO_DAY_LINES) || DAY_LINES;
  if (path === "/api/echo") {
    const a = await allowed(request, env, "turn", turns);
    return json({ ok: true, mind: env.ANTHROPIC_API_KEY ? "claude" : env.AI ? "llama" : "", voice: !!env.AI, left: a.left ?? null, voices: VOICES, worlds: SEEDS.length });
  }
  if (path === "/api/echo/turn") {
    if (request.method !== "POST") return json({ ok: false, error: "use POST" }, 405);
    if (!env.AI && !env.ANTHROPIC_API_KEY) return json({ ok: false, code: "no_ai", error: "no AI on this site" }, 503);
    let body = {};
    try { body = await request.json(); } catch (e) { return json({ ok: false, error: "JSON body" }, 400); }
    if (JSON.stringify(body).length > 24000) return json({ ok: false, error: "too long" }, 413);
    const a = await allowed(request, env, "turn", turns);
    if (!a.ok) return json({ ok: false, code: "daily_limit", error: "today's thinking time is used up" }, 429);
    const how = pick(body.how, ["boot", "typed", "chose", "idle", "resume"], "typed");
    let res = null;
    try { res = await think(env, statePrompt(body.state, body.input, how)); } catch (e) { return json({ ok: false, code: "error", error: str(e && e.message, 120) }, 502); }
    if (!res) return json({ ok: false, code: "format", error: "no answer" }, 502);
    count(env, ctx, a.keys);
    return json({ ok: true, turn: res.turn, mind: res.mind });
  }
  if (path === "/api/echo/say") {
    if (request.method !== "GET") return json({ ok: false, error: "use GET" }, 405);
    const text = str(url.searchParams.get("t"), 420), voice = VOICES.includes(url.searchParams.get("v")) ? url.searchParams.get("v") : "orion";
    if (!text) return json({ ok: false, error: "t=LINE" }, 400);
    if (!env.AI) return json({ ok: false, error: "no voice here" }, 503);
    const key = new Request("https://error.blue/api/echo/say?k=1&v=" + voice + "&t=" + encodeURIComponent(text));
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
