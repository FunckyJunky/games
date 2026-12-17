// mend.js: the cloud side of Mind (was Mend; error.blue/other/mend, also error.blue/other/mind), the app for a broken heart and loneliness.
// The page is not in games.json or the ERROR-DOS menu on purpose: it's reachable by its link only.
//
// Each phone makes its own private code (24 letters and digits) and sends it in the X-Mend-Code header.
// Only a hash of the code is stored, as the key. Whoever has the code can read and change that person's data.
//   GET    /api/mend/data                          -> {ok, data|null, at}
//   PUT    /api/mend/data    {data}                -> {ok, at}   the phone's whole state (the page merges the cloud copy in first)
//   DELETE /api/mend/data                          -> {ok}       erase the cloud copy
//   POST   /api/mend/report  {data, day, tz, letters} -> {ok, report, profile, profileAt, left}
//          stores data, then writes the daily report with Workers AI (Llama 3.3 70B). It looks at the last 14 days
//          (check-ups, feelings, urges, kind things), the earlier reports, the answers to earlier questions and
//          what it knew about the person (the profile, which it updates). Letters only when letters is true.
//          3 reports a day per code, MEND_DAY_REPORTS (300) for everyone together.
//   Daily check-up reminder (Web Push, the site's VAPID keys from /api/push; no code needed, the code is optional):
//   POST   /api/mend/remind       {endpoint, keys, t: "HH:MM", tz: "Europe/Berlin", done?: day}  -> {ok}
//   DELETE /api/mend/remind       {endpoint}
//   POST   /api/mend/remind/done  {endpoint, day}   today's check-up is done: no reminder today
//   GET    /api/mend/reminder.ics?t=HH:MM          the same reminder as a daily calendar event
//   mendCron (the cron in wrangler.jsonc, :07 and :37): sends once a day when the phone's local time has passed t,
//   unless the check-up is done (told by /done, or in the cloud copy of the phone's code). The text is neutral.
//   POST   /api/mend/train   {data, day, tz, scores} -> {ok, training: {focus, drills: [{area, title, why, steps, min, tool}]}}
//          today's training (Workers AI): three drills for the weakest life areas, progressing from earlier drills.
//          3 a day per code.
//   POST   /api/mend/voice   {text, voice} -> audio/mpeg: a piece of the spoken report (at most 1900 letters), read by a
//          woman's voice: Deepgram Aura on Workers AI (asteria, luna, athena or stella). Kept 30 days in Cloudflare's
//          cache under a hash of voice + text, so listening again costs nothing. 150 new pieces a day per code.
// D1: mend_user (k, at, data), mend_use (day, k, n), mend_push (endpoint, k, p256dh, auth, t, tz, last, created).

const SMART = "@cf/meta/llama-3.3-70b-instruct-fp8-fast";
const VOICES = ["asteria", "luna", "athena", "stella"];   // Deepgram Aura women's voices
const QUICK = "@cf/meta/llama-3.1-8b-instruct-fp8-fast";
const CODE_RE = /^[A-HJ-NP-Z2-9]{24}$/;
const DAY_RE = /^\d{4}-\d\d-\d\d$/;
const MAX_DATA = 900000;
const PER_CODE = 3;
const DAY_ALL = 300;

const json = (o, s = 200) => new Response(JSON.stringify(o), { status: s, headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" } });
const str = (x, n) => String(x ?? "").replace(/[\u0000-\u0008\u000b-\u001f\u007f]/g, "").trim().slice(0, n);
const one = (x, n) => str(x, n).replace(/\s+/g, " ");

let ready = null;
function tables(env) {
  if (!ready) {
    ready = env.DB.batch([
      env.DB.prepare(`CREATE TABLE IF NOT EXISTS mend_user (k TEXT PRIMARY KEY, at INTEGER NOT NULL, data TEXT NOT NULL)`),
      env.DB.prepare(`CREATE TABLE IF NOT EXISTS mend_use (day TEXT NOT NULL, k TEXT NOT NULL, n INTEGER NOT NULL DEFAULT 0, PRIMARY KEY (day, k))`),
      env.DB.prepare(`CREATE TABLE IF NOT EXISTS mend_push (endpoint TEXT PRIMARY KEY, k TEXT NOT NULL DEFAULT '', p256dh TEXT NOT NULL, auth TEXT NOT NULL, t TEXT NOT NULL, tz TEXT NOT NULL, last TEXT NOT NULL DEFAULT '', created INTEGER NOT NULL)`),
    ]).catch((e) => { ready = null; throw e; });
  }
  return ready;
}
async function keyOf(code) {
  const b = await crypto.subtle.digest("SHA-256", new TextEncoder().encode("mend:" + code));
  return [...new Uint8Array(b)].map((x) => x.toString(16).padStart(2, "0")).join("");
}
async function store(env, k, data) {
  const at = Date.now();
  await env.DB.prepare(`INSERT INTO mend_user (k, at, data) VALUES (?, ?, ?) ON CONFLICT(k) DO UPDATE SET at = excluded.at, data = excluded.data`).bind(k, at, JSON.stringify(data)).run();
  return at;
}

// ------------------------------------------------------------------ what the report is written from
const MOOD = { heavy: "heavy", lonely: "lonely", miss: "missing them", urge: "wanting to text them", angry: "angry", numb: "numb", okay: "getting by", better: "a bit better" };
const PULL = { text: "wanted to text or call them", look: "wanted to check their profile", photos: "wanted to look at old photos" };
const ACTS = ["drank water", "ate something real", "showered", "went outside", "moved", "talked to someone", "phone away before bed"];
const CU = {
  sl: { "<5": "slept under 5 h", "5-7": "slept 5-7 h", "7+": "slept 7 h or more" },
  eat: { barely: "barely ate", some: "ate some", well: "ate well" },
  mv: { no: "didn't move", little: "moved a little", yes: "moved" },
  tk: { no: "talked to no one", brief: "talked briefly", yes: "really talked to someone" },
  ex: { lot: "thought about them a lot", looked: "looked at their profile", texted: "texted or called them", they: "they made contact", hardly: "hardly thought of them" },
};
const arr = (a) => (Array.isArray(a) ? a : []);
const obj = (o) => (o && typeof o === "object" && !Array.isArray(o) ? o : {});

function context(d, day, tz, letters) {
  const L = [];
  const dayOf = (t) => new Date(Number(t) - tz * 60000).toISOString().slice(0, 10);
  const [y, m, dd] = day.split("-").map(Number);
  const base = Date.UTC(y, m - 1, dd);
  const days = [];
  for (let i = 0; i < 14; i++) days.push(new Date(base - i * 864e5).toISOString().slice(0, 10));
  const inRange = new Set(days);
  const wd = (k) => new Date(k + "T12:00:00Z").toLocaleDateString("en-GB", { weekday: "long", timeZone: "UTC" });
  L.push(`Today is ${wd(day)} ${day}.`);
  if (typeof d.since === "string" && DAY_RE.test(d.since)) {
    const n = Math.round((base - Date.parse(d.since + "T00:00:00Z")) / 864e5);
    L.push(`The relationship ended on ${d.since}, ${n} days ago.`);
  } else L.push("They haven't said when it ended.");

  const prof = arr(d.profile).map((x) => one(x, 180)).filter(Boolean).slice(0, 14);
  L.push("", "WHAT YOU KNEW ABOUT THEM BEFORE TODAY:", prof.length ? prof.map((x) => "- " + x).join("\n") : "(nothing yet: this may be the first report)");

  const ans = arr(d.answers).filter((a) => a && a.q && a.a).slice(-25);
  L.push("", "THEIR ANSWERS TO YOUR EARLIER QUESTIONS (yes/no or 1-5; oldest first):", ans.length ? ans.map((a) => `Q (${dayOf(a.t || 0)}): ${one(a.q, 240)}\nA: ${one(a.a, 700)}`).join("\n") : "(none yet)");

  const cus = obj(d.checkups);
  const cuLines = days.filter((k) => cus[k]).map((k) => {
    const c = obj(cus[k]);
    const parts = [`${k}${k === day ? " (TODAY)" : ""}: overall ${Math.max(0, Math.min(10, Number(c.o) || 0))}/10`];
    const n5 = (v) => Math.max(1, Math.min(5, Number(v) || 1)), yn = (v, y, n) => (v === true ? y : v === false ? n : "");
    if (c.slq != null) parts.push(`slept ${n5(c.slq)}/5`);
    for (const x of [yn(c.eat, "ate properly", "didn't eat properly"), yn(c.mv, "moved their body", "didn't move"), yn(c.tk, "really talked to someone", "talked to no one")]) if (x) parts.push(x);
    if (c.lon != null) parts.push(`lonely ${n5(c.lon)}/5`);
    if (c.exT != null) parts.push(`thought about the ex ${n5(c.exT)}/5`);
    for (const x of [yn(c.exL, "looked at the ex's profile or photos", "didn't look at the ex's profile"), yn(c.exC, "texted or called the ex", "didn't contact the ex"), yn(c.self, "did something kind for themselves", "did nothing kind for themselves")]) if (x) parts.push(x);
    if (c.hope != null) parts.push(`hopeful about tomorrow ${n5(c.hope)}/5`);
    for (const f of ["sl", "eat", "mv", "tk"]) if (CU[f][c[f]]) parts.push(CU[f][c[f]]);
    const ex = arr(c.ex).map((x) => CU.ex[x]).filter(Boolean);
    if (ex.length) parts.push("about the ex: " + ex.join(", "));
    if (c.hard) parts.push(`hardest moment: "${one(c.hard, 500)}"`);
    if (c.good) parts.push(`good thing: "${one(c.good, 400)}"`);
    if (c.note) parts.push(`on their mind: "${one(c.note, 700)}"`);
    return parts.join("; ");
  });
  L.push("", "DAILY CHECK-UPS, LAST 14 DAYS (newest first; scales are 1-5, overall 0-10):", cuLines.length ? cuLines.join("\n") : "(none)");

  const moods = {};
  for (const x of arr(d.moodLog)) { const k = dayOf(x && x.t); if (inRange.has(k) && MOOD[x.id]) (moods[k] = moods[k] || []).push(MOOD[x.id]); }
  const mk = days.filter((k) => moods[k]);
  L.push("", "FEELINGS THEY TAPPED DURING THE DAY:", mk.length ? mk.map((k) => `${k}: ${moods[k].join(", ")}`).join("\n") : "(none)");

  const urges = arr(d.urgeLog).filter((x) => x && inRange.has(dayOf(x.t)));
  L.push("", "URGES THEY WAITED OUT (strength before -> after, 0-10):", urges.length ? urges.map((x) => `${dayOf(x.t)}: ${PULL[x.p] || "urge about the ex"}, ${Number(x.b) || 0} -> ${Number(x.a) || 0}`).join("\n") : "(none)");

  const dys = obj(d.days);
  const kind = days.filter((k) => dys[k]).map((k) => {
    const t = obj(dys[k]);
    const a = arr(t.acts).map((i) => ACTS[i]).filter(Boolean);
    if (t.breath) a.push(`breathing exercise x${Number(t.breath) || 1}`);
    if (t.wrote) a.push("wrote");
    if (t.reach) a.push("reached out to a friend");
    return a.length ? `${k}: ${a.join(", ")}` : "";
  }).filter(Boolean);
  L.push("", "SMALL KIND THINGS THEY DID FOR THEMSELVES:", kind.length ? kind.join("\n") : "(none logged)");

  const why = arr(d.reasons).map((x) => one(x, 200)).filter(Boolean).slice(-20);
  L.push("", "THEIR OWN REASONS WHY THE RELATIONSHIP WASN'T RIGHT:", why.length ? why.map((x) => "- " + x).join("\n") : "(none written)");

  const reps = obj(d.reports);
  const prev = Object.keys(reps).filter((k) => DAY_RE.test(k) && k < day).sort().reverse().slice(0, 3);
  L.push("", "YOUR EARLIER REPORTS (newest first):", prev.length ? prev.map((k) => {
    const r = obj(reps[k]);
    return `${k}: "${one(r.title, 90)}". Tips: ${arr(r.tips).map((t) => one(t && t.t, 70)).join("; ")}. Asked: ${arr(r.questions).map((q) => one(typeof q === "string" ? q : q && q.q, 200)).join(" | ")}`;
  }).join("\n") : "(none: this is the first report)");

  const tr = obj(d.train);
  const tk = days.filter((k) => tr[k]).slice(0, 7);
  L.push("", "TRAINING DRILLS, LAST 7 DAYS (newest first):", tk.length ? tk.map((k) => `${k}: ` + arr(obj(tr[k]).drills).map((x) => `[${x && x.done ? "done" : "not done"}] ${one(x && x.area, 12)}: ${one(x && x.title, 70)}${x && x.rate ? ` (how it went: ${Math.round(Number(x.rate))}/5, 5 = easy)` : x && x.note ? ` (their note: "${one(x.note, 200)}")` : ""}`).join("; ")).join("\n") : "(none yet)");

  if (letters) {
    const j = arr(d.journal).filter((x) => x && x.text).slice(0, 4);
    if (j.length) L.push("", "THEIR MOST RECENT UNSENT LETTERS AND MESSAGES TO THE EX (private, never sent):", j.map((x) => `${dayOf(x.t)}: "${one(x.text, 700)}"`).join("\n"));
  }
  return L.join("\n").slice(0, 16000);
}

const SYSTEM = `You write the daily report in Mind, a private app for one person going through heartbreak and loneliness. Each day they do a short check-up; the app also logs feelings, urges about their ex, small kind things they did and their answers to your questions.

How to write:
- Speak to them as "you", in plain warm English, like a wise friend who is also a good therapist. Write in another language only if their own entries are clearly in that language.
- Be specific: use their own answers, days and numbers. Look across the days, not only today: sleep, food, moving, talking to people, contact with the ex, mood, what keeps coming back.
- Be honest. Never flatter, never lecture, never diagnose. If something is unhealthy (no sleep, not eating, checking the ex all the time, total isolation), say so kindly and clearly.
- Build on what you already knew and on their answers. Show them you remember.
- Tips: 2 to 4, small, concrete, doable tomorrow, tied to what you saw. No generic advice lists.
- Questions: 2 or 3 deeper questions that help you understand who they are over time: their history, family, friendships, earlier relationships, what love means to them, what they need, what they avoid, what they want their life to become. They answer only with yes or no, or on a scale from 1 to 5, so every question must be answerable that way: never "what", "why" or "how" open questions. For a scale, say what 1 and 5 mean. Gentle but real. Never repeat a question they already answered; use their earlier answers to go one step deeper.
- The check-up itself is yes/no and scales too (sleep, food, moving, talking, loneliness, thinking about the ex, checking or contacting the ex, kindness to themselves, hope). There is no free text: read the numbers and the yes/no answers closely and across the days.
- Profile: what you now know about them, updated from the previous profile. Short lines, only things they said or clear patterns in their entries. No guesses about diagnoses. At most 12 lines.
- Safety: if anything suggests hopelessness, self-harm or not wanting to live, set "care" to true and say clearly and warmly in the reflection that they deserve support today, from someone they trust, a doctor, or a helpline (113 or 0800-0113 in the Netherlands, 112 in an emergency). Otherwise "care" is false.

Answer with one JSON object only, no other text, in exactly this shape:
{"title":"a short title for today, at most 8 words","reflection":"2 or 3 short paragraphs, separated by a blank line","patterns":["1 to 4 short observations about how things are moving across the days"],"tips":[{"t":"short tip","d":"one or two sentences"}],"questions":[{"q":"a yes/no question","type":"yn"},{"q":"a question answered from 1 to 5","type":"scale","low":"what 1 means","high":"what 5 means"}],"profile":["short lines"],"care":false}`;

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
// a report question is yes/no or a 1-5 scale; a plain string from the model becomes one of those
function cleanQ(x) {
  if (typeof x === "string") x = { q: x };
  if (!x || typeof x !== "object") return null;
  const q = one(x.q || x.question, 260);
  if (!q) return null;
  const yesNo = x.type === "yn" || (x.type !== "scale" && /^(do|did|does|are|is|was|were|have|has|had|can|could|would|will|should)\b/i.test(q));
  return yesNo ? { q, type: "yn" } : { q, type: "scale", low: one(x.low, 40) || "not at all", high: one(x.high, 40) || "completely" };
}
function cleanReport(p) {
  const list = (a, k, n) => arr(a).map((x) => str(x, n)).filter(Boolean).slice(0, k);
  return {
    report: {
      title: one(p.title, 90) || "Today",
      reflection: str(p.reflection, 3200),
      patterns: list(p.patterns, 4, 280),
      tips: arr(p.tips).map((x) => typeof x === "string" ? { t: one(x, 90), d: "" } : { t: one(x && x.t, 90), d: str(x && x.d, 360) }).filter((x) => x.t || x.d).slice(0, 4),
      questions: arr(p.questions).map(cleanQ).filter(Boolean).slice(0, 3),
      care: p.care === true || p.care === "true",
    },
    profile: list(p.profile, 14, 200),
  };
}
async function aiReport(env, text, model) {
  const r = await env.AI.run(model, {
    messages: [{ role: "system", content: SYSTEM }, { role: "user", content: text + "\n\nWrite today's report now, as the JSON object." }],
    max_tokens: 1600, temperature: 0.6,
  });
  const out = r?.response;
  const parsed = out && typeof out === "object" ? out : firstJson(String(out || ""));
  if (!parsed || typeof parsed.reflection !== "string" || !parsed.reflection.trim()) throw new Error("no report in the answer");
  return cleanReport(parsed);
}

// ------------------------------------------------------------------ the daily training
const AREAS = ["sleep", "body", "people", "letgo", "mind", "growth"];
const TOOLS = ["breathe", "write", "wait", "reach"];
const TRAIN_SYSTEM = `You are the coach in Mind, a private app for one person going through heartbreak and loneliness. You make today's training: three short exercises ("drills") that train the life skills they most need right now, based on their check-ups, feelings, urges, scores and how their earlier drills went.

Areas: sleep, body (food, moving, basic care), people (connection, loneliness), letgo (letting go of the ex: not checking, not texting, grieving), mind (thoughts and feelings), growth (their own life, meaning, plans).

Rules:
- At least one drill for their weakest area, never more than two in the same area.
- Every drill is concrete, doable today, small enough to really do, and a little challenging. Use their own situation and words.
- Progress like a good trainer: look at the earlier drills. Done and went well: the next step is a bit harder. Skipped: make it easier or try a different angle. Don't repeat a drill from the last 3 days.
- "why" is one sentence that points to their own data (a day, a number, something they wrote).
- Never suggest contacting the ex or checking on them. No medical advice.
- "tool" is "breathe", "write", "wait" or "reach" when the drill uses that part of the app (breathing exercise, unsent letter or remember-why list, urge timer, message to a friend), otherwise "".
- If anything suggests they might harm themselves, the first drill is about reaching a person or a helpline today.
- Speak to them as "you", plain warm English (another language only if their entries clearly are).

Answer with one JSON object only, no other text:
{"focus":"one sentence: today's main focus","drills":[{"area":"sleep","title":"at most 6 words","why":"one sentence","steps":["2 to 4 short steps"],"min":10,"tool":""}]}`;
function cleanTrain(p) {
  const drills = arr(p.drills).slice(0, 4).map((x) => ({
    area: AREAS.includes(x && x.area) ? x.area : "mind",
    title: one(x && x.title, 70) || "One small step",
    why: one(x && x.why, 280),
    steps: arr(x && x.steps).map((q) => one(q, 200)).filter(Boolean).slice(0, 5),
    min: Math.max(1, Math.min(60, Math.round(Number(x && x.min) || 10))),
    tool: TOOLS.includes(x && x.tool) ? x.tool : "",
  })).filter((x) => x.steps.length);
  if (!drills.length) throw new Error("no drills in the answer");
  return { focus: one(p.focus, 240), drills };
}
async function aiTrain(env, text, model) {
  const r = await env.AI.run(model, {
    messages: [{ role: "system", content: TRAIN_SYSTEM }, { role: "user", content: text + "\n\nMake today's training now, as the JSON object." }],
    max_tokens: 1200, temperature: 0.7,
  });
  const out = r?.response;
  const parsed = out && typeof out === "object" ? out : firstJson(String(out || ""));
  if (!parsed) throw new Error("no training in the answer");
  return cleanTrain(parsed);
}

// ------------------------------------------------------------------ the daily reminder
const TIME_RE = /^([01]\d|2[0-3]):([0-5]\d)$/;
const NUDGES = [
  "Time for your check-up. Two minutes, just for you.",
  "How was today? Your check-up is waiting.",
  "A quiet moment for yourself: today's check-up.",
  "Before the day ends: two minutes for you.",
  "Check in with yourself. How are you, really?",
];
function localNow(tz, now) {
  const p = {};
  for (const x of new Intl.DateTimeFormat("en-CA", { timeZone: tz, year: "numeric", month: "2-digit", day: "2-digit", hour: "2-digit", minute: "2-digit", hourCycle: "h23" }).formatToParts(new Date(now))) p[x.type] = x.value;
  return { day: `${p.year}-${p.month}-${p.day}`, min: (Number(p.hour) % 24) * 60 + Number(p.minute) };
}
function tzOk(tz) {
  if (typeof tz !== "string" || !tz || tz.length > 64) return false;
  try { new Intl.DateTimeFormat("en-US", { timeZone: tz }); return true; } catch (e) { return false; }
}
function calendar(url) {
  const t = TIME_RE.exec(url.searchParams.get("t") || "") || [null, "21", "00"];
  const now = new Date(), day = now.toISOString().slice(0, 10).replace(/-/g, "");
  const stamp = now.toISOString().replace(/[-:]/g, "").replace(/\.\d+Z$/, "Z");
  const ics = ["BEGIN:VCALENDAR", "VERSION:2.0", "PRODID:-//error.blue//Mind//EN", "CALSCALE:GREGORIAN", "METHOD:PUBLISH",
    "BEGIN:VEVENT", `UID:mend-checkup-${t[1]}${t[2]}@error.blue`, `DTSTAMP:${stamp}`, `DTSTART:${day}T${t[1]}${t[2]}00`, "DURATION:PT5M",
    "RRULE:FREQ=DAILY", "SUMMARY:Mind check-up", "DESCRIPTION:Two minutes for you: https://error.blue/other/mend/#checkup",
    "URL:https://error.blue/other/mend/#checkup", "BEGIN:VALARM", "ACTION:DISPLAY", "DESCRIPTION:Mind check-up", "TRIGGER:PT0M", "END:VALARM",
    "END:VEVENT", "END:VCALENDAR", ""].join("\r\n");
  return new Response(ics, { headers: { "Content-Type": "text/calendar; charset=utf-8", "Content-Disposition": 'inline; filename="mend-reminder.ics"', "Cache-Control": "no-store" } });
}
async function remind(request, env, path, push) {
  if (!env.DB) return json({ error: "No database on this site." }, 503);
  if (!push) return json({ error: "Notifications aren't set up on this site." }, 503);
  await tables(env);
  let b = {};
  try { b = obj(await request.json()); } catch (e) {}
  const endpoint = String(b.endpoint || "");
  if (!push.ok(endpoint)) return json({ error: "That isn't a notification address." }, 400);
  if (path === "/api/mend/remind/done") {
    if (request.method !== "POST") return json({ error: "use POST" }, 405);
    if (DAY_RE.test(String(b.day || ""))) await env.DB.prepare(`UPDATE mend_push SET last = ? WHERE endpoint = ?`).bind(String(b.day), endpoint).run();
    return json({ ok: true });
  }
  if (request.method === "DELETE") {
    await env.DB.prepare(`DELETE FROM mend_push WHERE endpoint = ?`).bind(endpoint).run();
    return json({ ok: true });
  }
  if (request.method !== "POST") return json({ error: "use POST or DELETE" }, 405);
  const keys = obj(b.keys);
  if (!/^[A-Za-z0-9_-]{80,100}$/.test(keys.p256dh || "") || !/^[A-Za-z0-9_-]{16,32}$/.test(keys.auth || "")) return json({ error: "bad keys" }, 400);
  const t = String(b.t || "");
  if (!TIME_RE.test(t)) return json({ error: "Pick a time." }, 400);
  if (!tzOk(b.tz)) return json({ error: "Unknown time zone." }, 400);
  const code = String(request.headers.get("x-mend-code") || "").toUpperCase().replace(/[^A-Z0-9]/g, "");
  const k = CODE_RE.test(code) ? await keyOf(code) : "";
  const have = await env.DB.prepare(`SELECT endpoint FROM mend_push WHERE endpoint = ?`).bind(endpoint).first();
  if (!have) {
    const n = await env.DB.prepare(`SELECT COUNT(*) AS n FROM mend_push`).first();
    if (n && n.n >= 2000) return json({ error: "Mind has too many reminders right now." }, 429);
  }
  const done = DAY_RE.test(String(b.done || "")) ? String(b.done) : "";
  await env.DB.prepare(`INSERT INTO mend_push (endpoint, k, p256dh, auth, t, tz, last, created) VALUES (?, ?, ?, ?, ?, ?, ?, ?)
    ON CONFLICT(endpoint) DO UPDATE SET k = excluded.k, p256dh = excluded.p256dh, auth = excluded.auth, t = excluded.t, tz = excluded.tz,
    last = CASE WHEN excluded.last <> '' THEN excluded.last ELSE mend_push.last END`).bind(endpoint, k, keys.p256dh, keys.auth, t, b.tz, done, Date.now()).run();
  return json({ ok: true });
}
// the cron (every 30 minutes): today's reminder for every phone whose time has come
export async function mendCron(env, push, now = Date.now()) {
  if (!env.DB || !push) return 0;
  try { await tables(env); } catch (e) { return 0; }
  const rows = (await env.DB.prepare(`SELECT endpoint, k, p256dh, auth, t, tz, last FROM mend_push`).all()).results || [];
  let sent = 0;
  for (const r of rows) {
    let ln;
    try { ln = localNow(r.tz, now); } catch (e) { continue; }
    if (r.last === ln.day) continue;
    const [h, m] = String(r.t).split(":").map(Number), due = h * 60 + m;
    if (ln.min < due || ln.min - due > 50) continue;
    let done = false;
    if (r.k) {
      try {
        const u = await env.DB.prepare(`SELECT json_extract(data, ?) IS NOT NULL AS d FROM mend_user WHERE k = ?`).bind(`$.checkups."${ln.day}"`, r.k).first();
        done = !!(u && u.d);
      } catch (e) {}
    }
    await env.DB.prepare(`UPDATE mend_push SET last = ? WHERE endpoint = ?`).bind(ln.day, r.endpoint).run();
    if (done || !push.ok(r.endpoint)) continue;
    try {
      const st = await push.send(env, r, { title: "Mind", body: NUDGES[Number(ln.day.slice(8)) % NUDGES.length], tag: "mend-checkup", url: "/other/mend/#checkup" });
      if (st === 404 || st === 410) await env.DB.prepare(`DELETE FROM mend_push WHERE endpoint = ?`).bind(r.endpoint).run();
      else sent++;
    } catch (e) {}
  }
  return sent;
}

// ------------------------------------------------------------------ the routes
export async function handleMend(request, env, url, push) {
  if (url.pathname === "/api/mend/reminder.ics") return calendar(url);
  if (url.pathname === "/api/mend/remind" || url.pathname === "/api/mend/remind/done") return remind(request, env, url.pathname, push);
  const code = String(request.headers.get("x-mend-code") || "").toUpperCase().replace(/[^A-Z0-9]/g, "");
  if (!CODE_RE.test(code)) return json({ error: "That code doesn't look right." }, 400);
  if (!env.DB) return json({ error: "No database on this site." }, 503);
  await tables(env);
  const k = await keyOf(code);
  const path = url.pathname, method = request.method;
  const readBody = async () => {
    const t = await request.text();
    if (t.length > MAX_DATA) return { tooBig: true };
    try { return obj(JSON.parse(t)); } catch (e) { return {}; }
  };

  if (path === "/api/mend/data") {
    if (method === "GET") {
      const row = await env.DB.prepare(`SELECT at, data FROM mend_user WHERE k = ?`).bind(k).first();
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
      await env.DB.prepare(`DELETE FROM mend_user WHERE k = ?`).bind(k).run();
      return json({ ok: true });
    }
    return json({ error: "use GET, PUT or DELETE" }, 405);
  }

  if (path === "/api/mend/report") {
    if (method !== "POST") return json({ error: "use POST" }, 405);
    const b = await readBody();
    if (b.tooBig) return json({ error: "Too much to store in one go." }, 413);
    const data = obj(b.data);
    const day = DAY_RE.test(String(b.day || "")) ? String(b.day) : new Date().toISOString().slice(0, 10);
    const tz = Math.max(-840, Math.min(840, Number(b.tz) || 0));
    await store(env, k, data);
    if (!env.AI) return json({ error: "There's no AI on this site, so no report." }, 503);

    const today = new Date().toISOString().slice(0, 10), me = "c:" + k.slice(0, 16);
    let all = 0, mine = 0;
    const rows = await env.DB.prepare(`SELECT k, n FROM mend_use WHERE day = ? AND k IN ('all', ?)`).bind(today, me).all();
    for (const r of rows.results || []) { if (r.k === "all") all = r.n; else mine = r.n; }
    if (mine >= PER_CODE) return json({ error: "That's today's 3 reports. Your check-up is saved; a new report tomorrow." }, 429);
    if (all >= Math.max(10, Number(env.MEND_DAY_REPORTS) || DAY_ALL)) return json({ error: "Mind has written all its reports for today. Your check-up is saved; try tomorrow." }, 429);

    const text = context(data, day, tz, b.letters === true);
    let res = null, why = "";
    try { res = await aiReport(env, text, env.MEND_MODEL || SMART); } catch (e) { why = String(e?.message || e); }
    if (!res) { try { res = await aiReport(env, text, QUICK); } catch (e) { why = String(e?.message || e); } }
    if (!res) return json({ error: "The report couldn't be written just now. Your check-up is saved; try again in a minute.", why: why.slice(0, 120) }, 502);

    const add = env.DB.prepare(`INSERT INTO mend_use (day, k, n) VALUES (?, ?, 1) ON CONFLICT(day, k) DO UPDATE SET n = n + 1`);
    await env.DB.batch([add.bind(today, "all"), add.bind(today, me)]);

    const now = Date.now();
    const report = { ...res.report, at: now };
    data.reports = obj(data.reports);
    data.reports[day] = report;
    if (res.profile.length) { data.profile = res.profile; data.profileAt = now; }
    await store(env, k, data);
    return json({ ok: true, report, profile: data.profile || [], profileAt: data.profileAt || 0, left: PER_CODE - mine - 1 });
  }
  if (path === "/api/mend/voice") {
    if (method !== "POST") return json({ error: "use POST" }, 405);
    const b = await readBody();
    const text = one(b.text, 1900);
    if (!text) return json({ error: "Nothing to read." }, 400);
    const voice = VOICES.includes(b.voice) ? b.voice : "asteria";
    const cache = typeof caches !== "undefined" ? caches.default : null;
    const ck = new Request("https://error.blue/api/mend/voice-cache/" + (await keyOf(voice + "|" + text)));
    const head = { "content-type": "audio/mpeg", "cache-control": "private, max-age=86400", "x-voice": voice };
    if (cache) { const hit = await cache.match(ck); if (hit) return new Response(hit.body, { headers: head }); }
    if (!env.AI) return json({ error: "There's no voice on this site." }, 503);
    const today = new Date().toISOString().slice(0, 10), me = "v:" + k.slice(0, 16);
    let all = 0, mine = 0;
    const rows = await env.DB.prepare(`SELECT k, n FROM mend_use WHERE day = ? AND k IN ('vall', ?)`).bind(today, me).all();
    for (const r of rows.results || []) { if (r.k === "vall") all = r.n; else mine = r.n; }
    if (mine >= 150 || all >= 4000) return json({ error: "The voice has read enough for today. Read the report instead; it speaks again tomorrow." }, 429);
    let audio;
    try {
      const r = await env.AI.run("@cf/deepgram/aura-1", { text, speaker: voice, encoding: "mp3" }, { returnRawResponse: true });
      if (r instanceof Response) {
        if (!r.ok) return json({ error: "The voice isn't available right now." , why: (await r.text()).slice(0, 160) }, 502);
        audio = await r.arrayBuffer();
      } else if (r && typeof r.getReader === "function") audio = await new Response(r).arrayBuffer();
      else if (r && r.audio) audio = Uint8Array.from(atob(r.audio), (c) => c.charCodeAt(0)).buffer;
      else audio = r;
    } catch (e) { return json({ error: "The voice isn't available right now.", why: String(e?.message || e).slice(0, 160) }, 502); }
    if (!audio || !audio.byteLength) return json({ error: "The voice gave nothing back. Try again." }, 502);
    await env.DB.prepare(`INSERT INTO mend_use (day, k, n) VALUES (?, ?, 1) ON CONFLICT(day, k) DO UPDATE SET n = n + 1`).bind(today, me).run();
    await env.DB.prepare(`INSERT INTO mend_use (day, k, n) VALUES (?, 'vall', 1) ON CONFLICT(day, k) DO UPDATE SET n = n + 1`).bind(today).run();
    if (cache) { try { await cache.put(ck, new Response(audio.slice(0), { headers: { "content-type": "audio/mpeg", "cache-control": "public, max-age=2592000" } })); } catch (e) {} }
    return new Response(audio, { headers: head });
  }
  if (path === "/api/mend/train") {
    if (method !== "POST") return json({ error: "use POST" }, 405);
    const b = await readBody();
    if (b.tooBig) return json({ error: "Too much to store in one go." }, 413);
    const data = obj(b.data);
    const day = DAY_RE.test(String(b.day || "")) ? String(b.day) : new Date().toISOString().slice(0, 10);
    const tz = Math.max(-840, Math.min(840, Number(b.tz) || 0));
    await store(env, k, data);
    if (!env.AI) return json({ error: "There's no AI on this site." }, 503);
    const today = new Date().toISOString().slice(0, 10), me = "t:" + k.slice(0, 16);
    let all = 0, mine = 0;
    const rows = await env.DB.prepare(`SELECT k, n FROM mend_use WHERE day = ? AND k IN ('tall', ?)`).bind(today, me).all();
    for (const r of rows.results || []) { if (r.k === "tall") all = r.n; else mine = r.n; }
    if (mine >= PER_CODE) return json({ error: "That's today's 3 trainings. A new one tomorrow." }, 429);
    if (all >= Math.max(10, Number(env.MEND_DAY_REPORTS) || DAY_ALL)) return json({ error: "Mind has made all its trainings for today. Try tomorrow." }, 429);
    const sc = obj(b.scores);
    const scl = AREAS.map((a) => `${a}: ${sc[a] === null || sc[a] === undefined || !Number.isFinite(Number(sc[a])) ? "no data" : Math.round(Number(sc[a]))}`).join(", ");
    const text = context(data, day, tz, false) + `\n\nSCORES THIS WEEK (0-100, from their check-ups and logs; lower = needs more training): ${scl}`;
    let res = null, why = "";
    try { res = await aiTrain(env, text, env.MEND_MODEL || SMART); } catch (e) { why = String(e?.message || e); }
    if (!res) { try { res = await aiTrain(env, text, QUICK); } catch (e) { why = String(e?.message || e); } }
    if (!res) return json({ error: "The training couldn't be made just now. Here's one from Mind's own drills instead.", why: why.slice(0, 120) }, 502);
    const add = env.DB.prepare(`INSERT INTO mend_use (day, k, n) VALUES (?, ?, 1) ON CONFLICT(day, k) DO UPDATE SET n = n + 1`);
    await env.DB.batch([add.bind(today, "tall"), add.bind(today, me)]);
    return json({ ok: true, training: res, left: PER_CODE - mine - 1 });
  }
  return json({ error: "not found" }, 404);
}
