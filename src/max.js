// max.js: Max en DOOS (error.blue/other/max), two AIs in a drawn attic. The page is built from tools/max. Only with the personal link of the owner:
// the key stands behind the # of that link, is sent as X-Max-Key, and only its hash is kept here.
//   GET  /api/max                                  -> {ok, brain, voice}
//   POST /api/max/ask {who, input, stream}         -> {ok, text, model}, or with stream lines of JSON: {t: piece} ... {ok, text, model}
//        who = max | doos | claude: each its own model. The page keeps their separate memories; nothing is stored here
//   POST /api/max/geluid {x}                       -> audio/mpeg   a sound effect of three seconds, from a description
//   GET  /api/max/lied?l=nl|uk                     -> the song of the trailer, or 202 while it is made
//   GET  /api/max/vast?l&wie=doos|max&i             -> audio/mpeg   one of the lines of paniek.js, spoken once and kept
//   POST /api/max/nieuw {x, l}                     -> {ok, id}    a voice that did not exist yet, designed from a description
//   GET  /api/max/saldo                            -> {ok, eleven: {op, van, weer} | null, vragen, letters}
//   POST /api/max/doos {naam, log, prompt, tijd, taal, foto} -> {ok, id}, or {id, cijfer}: keeps every DOOS that was ever made
//   GET  /api/max/dozen?voor=id                  -> {ok, L, meer}   twelve at a time, the newest first
//   POST /api/max/zeg {v, e, x, s, l: nl | uk}                    -> audio/mpeg   v = one of VOICES, s = how: hardop | hoofd (Max in his own head: the same voice, calmer)
// MONEY: about 1 dollar of Claude and 5,000 to 10,000 ElevenLabs letters for a whole session (24 rounds). DAY_* are hard limits for each day.
import { RIJM } from "../tools/max/src/trailer.js"; import { VAST } from "../tools/max/src/paniek.js";
const KEY = "30cb21de663cbb4d1c74c3939808ee365aa9b5ae6696491cc8e94400e00fc94e";
// The site's own keys belong to the app for the family (src/praat.js). They are lent out only when the owner says so; otherwise this app waits for its own.
const LEND = false;
const keys = (env) => ({ brain: env.MAX_ANTHROPIC_KEY || (LEND && env.PRAAT_ANTHROPIC_KEY) || "", voice: env.MAX_ELEVENLABS_KEY || (LEND && env.PRAAT_ELEVENLABS_KEY) || "" });
const MODEL = { max: ["claude-opus-5-6", 1200], doos: ["claude-haiku-5-5", 900], claude: ["claude-sonnet-5-6", 9000] }, DAY_ASKS = 400, DAY_LETTERS = 45000;
const VOICES = { max: "1VkN95pXcsxVmiGxp2zi", robot: "rxtLK0eL1uTABJJya6oY", man: "g02xX6ZwDQb1FkIzlRx9", vrouw: "T1uvaoKN7LLhSt9tmJUv", opa: "0WRJFGZJYMMvGlGCMWLp", oma: "F6nGuJbivpy6qJE45XFS", hyper: "D2zDPjSHApQfRzJjaUCR" }, SPARE = "YgjXqgzBJa9op0K278OW";
// In Ukrainian every part has its own native speaker. "verteller" tells the trailer.
const VOICES_UK = { max: "QkmHyAvg7ZvRyqViQWJp", robot: "11JUpgNlQsWfppULB2T8", man: "B31Kx7rXmNnYqp1QWHR2", vrouw: "upV1WVQQOkwfYxJITYqG", opa: "WtDqMP4cPOGB6kDiLZgi", oma: "FqTvupDLWXjo91Dte1vR", hyper: "YCBNvFrJ61cZtOtAFMzZ", verteller: "eLDtXX7z65CuLasDRxrP" };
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
  const x = String(b.x || "").replace(/[<>*_#`]/g, " ").replace(/\s+/g, " ").trim().slice(0, 700), uk = b.l === "uk", nl = Object.hasOwn(VOICES, b.v) ? VOICES[b.v] : VOICES.man, id = uk && Object.hasOwn(VOICES_UK, b.v) ? VOICES_UK[b.v] : Object.hasOwn(VOICES, b.v) ? nl : ""; if (!x || !id) return json({ error: "words" }, 400);
  const eigen = b.e && b.v !== "max" && /^\w{10,40}$/.test(b.e) && (await stemKast(env), await env.DB.prepare(`SELECT id FROM max_stem WHERE id = ?`).bind(b.e).first()) ? b.e : "";
  if (!(await take(env, "letters", x.length, DAY_LETTERS))) return json({ error: "day" }, 429);
  const head = b.s === "hoofd", speed = Math.min(1.2, Math.max(.7, +b.speed || 1)), voice_settings = b.v === "max" ? { stability: head ? .8 : .38, similarity_boost: .8, style: head ? 0 : .35, speed: head ? Math.min(speed, .96) : speed } : { stability: .42, similarity_boost: .75, style: .3, speed };
  const plain = x.replace(/\[[^\]]*\]/g, " ").replace(/\s+/g, " ").trim(); if (!plain) return json({ error: "words" }, 400);
  // the model that can sigh and whisper first; the others would read the stage directions aloud, so they get the words alone
  for (const [v, model_id] of [...(eigen ? [[eigen, "eleven_v4"]] : []), [id, "eleven_v4"], ...(uk ? [[nl, "eleven_v4"]] : []), [id, "eleven_flash_v2_5"], [SPARE, "eleven_flash_v2_5"]]) { const act = model_id === "eleven_v4";
    const r = await fetch(`https://api.elevenlabs.io/v1/text-to-speech/${v}?output_format=mp3_44100_64`, { method: "POST", headers: { "xi-api-key": key, "content-type": "application/json" }, body: JSON.stringify({ text: act ? x : plain, model_id, language_code: uk ? "uk" : /^[a-z]{2}$/.test(b.l || "") ? b.l : "nl", voice_settings: act ? { stability: voice_settings.stability, similarity_boost: voice_settings.similarity_boost } : voice_settings }), signal: AbortSignal.timeout(20000) }).catch(() => null);
    if (r && r.ok) return new Response(r.body, { headers: { "content-type": "audio/mpeg", "cache-control": "no-store" } });
    console.log("max: no voice", b.v, model_id, r ? r.status + " " + (await r.text().catch(() => "")).slice(0, 160) : "no answer"); if (r && (r.status === 401 || r.status === 429)) break;
  }
  return json({ error: "voice" }, 502);
}
/** voices that did not exist yet: Claude describes one, ElevenLabs designs it, and it is saved in the account of the owner, where it takes a place. So this app keeps only its
 *  newest STEMMEN, and it only ever removes voices that it made itself: those in max_stem. Designing costs as much as speaking the sample, about 150 letters */
const STEMMEN = 4, DAY_STEMMEN = 15, PROEF = { nl: "Hallo. Ja, ik ben het echt. Ik klink anders, dat hoor ik zelf ook wel. Maar wie heeft er nou weer aan mijn draden gezeten? Ik wil hier eerst eens rustig over nadenken.", uk: "Привіт. Так, це справді я. Звучу інакше, я й сам це чую. Але хто знову ліз до моїх дротів? Я хочу спершу спокійно все це обміркувати." };
let stemK = null; const stemKast = (env) => (stemK ||= env.DB.prepare(`CREATE TABLE IF NOT EXISTS max_stem (id TEXT PRIMARY KEY, at INTEGER NOT NULL, k TEXT NOT NULL)`).run().catch((e) => { stemK = null; throw e; }));
const stand = async (env, k) => { await liedKast(env); await env.DB.prepare(`INSERT INTO max_lied (k, at, mp3) VALUES ('stemrecht', ?, ?) ON CONFLICT(k) DO UPDATE SET at = excluded.at, mp3 = excluded.mp3`).bind(Date.now(), k).run(); };
async function nieuw(env, b, key) {
  const l = /^[a-z]{2}$/.test(b.l || "") ? b.l : "nl", wat = String(b.x || "").replace(/[<>*_#`]/g, " ").replace(/\s+/g, " ").trim().slice(0, 600); if (wat.length < 20) return json({ error: "words" }, 400); let taal = "Dutch"; try { taal = new Intl.DisplayNames(["en"], { type: "language" }).of(l) || taal; } catch (e) { /* then Dutch */ }
  const x = `Native ${taal}. ${wat}`, k = (await sha(x)).slice(0, 24), roep = (p, body, method = "POST") => fetch("https://api.elevenlabs.io/v1" + p, { method, headers: { "xi-api-key": key, "content-type": "application/json" }, body: body && JSON.stringify(body), signal: AbortSignal.timeout(45000) }).catch(() => null);
  await stemKast(env); const h = await env.DB.prepare(`SELECT id FROM max_stem WHERE k = ?`).bind(k).first(); if (h) return json({ ok: true, id: h.id }); if (!(await take(env, "stemmen", 1, DAY_STEMMEN))) return json({ error: "day" }, 429);
  const nee = async (r, waar) => { const t = r ? (await r.text().catch(() => "")).slice(0, 300) : "no answer"; console.log("max: no new voice", waar, r?.status, t); const recht = r && (r.status === 401 || r.status === 403) || /missing_permissions/.test(t); if (recht) await stand(env, "nee"); return json({ error: recht ? "recht" : "stem" }, 502); };
  const ruim = async (houd) => { const { results } = await env.DB.prepare(`SELECT id FROM max_stem ORDER BY at DESC LIMIT 20 OFFSET ?`).bind(houd).all(); for (const o of results) { const r = await roep("/voices/" + o.id, null, "DELETE"); if (r && (r.ok || r.status === 404 || r.status === 400 && /not_found|does_not_exist/.test(await r.text().catch(() => "")))) await env.DB.prepare(`DELETE FROM max_stem WHERE id = ?`).bind(o.id).run(); else console.log("max: voice stays", r?.status); } };
  const vorm = (model_id) => roep("/text-to-voice/design?output_format=mp3_22050_32", { voice_description: x, model_id, guidance_scale: 5, ...(PROEF[l] ? { text: PROEF[l] } : { auto_generate_text: true }) });
  let r = await vorm("eleven_ttv_v4"); if (r && (r.status === 400 || r.status === 422)) { console.log("max: v4 would not", (await r.text().catch(() => "")).slice(0, 200)); r = await vorm("eleven_ttv_v3"); } if (!r || !r.ok) return nee(r, "design"); const g = (await r.json().catch(() => ({}))).previews?.[0]?.generated_voice_id; if (!g) return nee(null, "empty");
  await ruim(STEMMEN - 1); const maak = () => roep("/text-to-voice", { voice_name: "DOOS " + k.slice(0, 6), voice_description: x, generated_voice_id: g }); let m = await maak(); if (m && !m.ok && /limit/i.test(await m.clone().text().catch(() => ""))) { await ruim(1); m = await maak(); } if (!m || !m.ok) return nee(m, "create");
  const id = (await m.json().catch(() => ({}))).voice_id; if (!/^\w{10,40}$/.test(id || "")) return nee(null, "no id"); await env.DB.prepare(`INSERT INTO max_stem (id, at, k) VALUES (?, ?, ?) ON CONFLICT(id) DO NOTHING`).bind(id, Date.now(), k).run(); await stand(env, "ja"); return json({ ok: true, id });
}
/** a sound that Claude thought of with a change: tentacles that slither, a rocket that catches fire */
async function sound(env, b, key) {
  const text = String(b.x || "").replace(/[^\p{L}\p{N} ,.'-]/gu, " ").replace(/\s+/g, " ").trim().slice(0, 160); if (text.length < 4) return json({ error: "words" }, 400); if (!(await take(env, "sound", 1, 40))) return json({ error: "day" }, 429);
  const r = await fetch("https://api.elevenlabs.io/v1/sound-generation?output_format=mp3_44100_64", { method: "POST", headers: { "xi-api-key": key, "content-type": "application/json" }, body: JSON.stringify({ text, duration_seconds: 3, prompt_influence: .4 }), signal: AbortSignal.timeout(20000) }).catch(() => null);
  if (r && r.ok) return new Response(r.body, { headers: { "content-type": "audio/mpeg", "cache-control": "no-store" } }); console.log("max: no sound", r ? r.status + " " + (await r.text().catch(() => "")).slice(0, 160) : "no answer"); return json({ error: "sound" }, 502);
}
/** the archive: every DOOS that was ever made, with his picture */
let kast = null; const archief = (env) => (kast ||= env.DB.prepare(`CREATE TABLE IF NOT EXISTS max_dozen (id INTEGER PRIMARY KEY AUTOINCREMENT, at INTEGER NOT NULL, naam TEXT NOT NULL, log TEXT NOT NULL, prompt TEXT NOT NULL, tijd TEXT NOT NULL, taal TEXT NOT NULL, cijfer REAL, foto TEXT NOT NULL)`).run().catch((e) => { kast = null; throw e; }));
async function doos(env, b) {
  await archief(env); if (b.id) { const c = +b.cijfer; if (!(c >= 1 && c <= 10) || !Number.isInteger(b.id)) return json({ error: "input" }, 400); await env.DB.prepare(`UPDATE max_dozen SET cijfer = ? WHERE id = ?`).bind(Math.round(c * 10) / 10, b.id).run(); return json({ ok: true, id: b.id }); }
  const s = (x, n) => String(x || "").replace(/\s+/g, " ").trim().slice(0, n), foto = String(b.foto || ""), naam = s(b.naam, 120); if (!naam || foto.length > 160000 || !/^data:image\/jpeg;base64,[A-Za-z0-9+/]+=*$/.test(foto)) return json({ error: "input" }, 400);
  if (!(await take(env, "dozen", 1, 80))) return json({ error: "day" }, 429);
  const r = await env.DB.prepare(`INSERT INTO max_dozen (at, naam, log, prompt, tijd, taal, foto) VALUES (?, ?, ?, ?, ?, ?, ?) RETURNING id`).bind(Date.now(), naam, s(b.log, 200), s(b.prompt, 800), s(b.tijd, 5), b.taal === "uk" ? "uk" : "nl", foto).first(); return json({ ok: true, id: r.id });
}
async function dozen(env, url) { await archief(env); const voor = +url.searchParams.get("voor") || 0, N = 12, { results } = await env.DB.prepare(`SELECT id, at, naam, log, tijd, cijfer, foto FROM max_dozen WHERE (?1 = 0 OR id < ?1) ORDER BY id DESC LIMIT ?2`).bind(voor, N + 1).all(); return json({ ok: true, L: results.slice(0, N), meer: results.length > N }); }
/** the song of the trailer, 38 seconds, its parts exactly as long as the parts of the film (tools/max/src/trailer.js). Made once for each language, about 1,000 credits, then kept.
 *  200 the song, 202 somebody is making it, 502 it did not work */
const LIED_KEER = 1, STUK = [[0, 1, 4000, "Intro"], [1, 5, 10000, "Verse 1"], [5, 9, 9000, "Chorus"], [9, 13, 9000, "Verse 2"], [13, 15, 6000, "Outro"]];
const liedPlan = (l) => { const taal = l === "uk" ? "Ukrainian" : "Dutch"; return { chunks: STUK.map(([a, b, duration_ms, naam], i) => ({ text: `[${naam}]\n${RIJM[l].slice(a, b).join("\n")}${i === 4 ? "\n{abrupt stop}" : ""}`, duration_ms, context_adherence: "high",
  positive_styles: [[`${taal} lyrics, clear native ${taal} pronunciation`, "comedic hardcore electro rap", "distorted 8-bit chiptune lead", "heavy 808 bass", "fast breakbeat drums", "150 BPM", "raspy sarcastic male rapper", "vocals start immediately", "spoken tense intro"], ["fast aggressive rap verse", "driving drums", "dry close vocals", "no instrumental gaps"], ["explosive chorus", "shouted gang vocals", "sirens and synth stabs", "maximum energy"], ["fast rap verse", "playful menacing bass", "record scratches", "building tension"], ["shouted hook", "final hit", "then one whispered pleading robotic voice"]][i], negative_styles: ["slow", "long instrumental", "mumbled vocals", ...(i ? [] : ["long intro", "fade in"])] })) }; };
let plank = null; const liedKast = (env) => (plank ||= env.DB.prepare(`CREATE TABLE IF NOT EXISTS max_lied (k TEXT PRIMARY KEY, at INTEGER NOT NULL, mp3 TEXT)`).run().catch((e) => { plank = null; throw e; }));
async function lied(env, l, key, later) {
  l = l === "uk" ? "uk" : "nl"; const k = `${LIED_KEER}-${l}`; await liedKast(env); const h = await env.DB.prepare(`SELECT at, mp3 FROM max_lied WHERE k = ?`).bind(k).first(), uit = (x) => new Response(Uint8Array.from(atob(x), (c) => c.charCodeAt(0)), { headers: { "content-type": "audio/mpeg", "cache-control": "no-store" } });
  if (h?.mp3) return uit(h.mp3); if (!key) return json({ error: "off" }, 503); if (h && Date.now() - h.at < 170000) return json({ ok: true, state: "busy" }, 202); if (!(await take(env, "lied", 1, 4))) return json({ error: "day" }, 429);
  await env.DB.prepare(`INSERT INTO max_lied (k, at, mp3) VALUES (?, ?, NULL) ON CONFLICT(k) DO UPDATE SET at = excluded.at`).bind(k, Date.now()).run();
  const werk = (async () => { const r = await fetch("https://api.elevenlabs.io/v1/music?output_format=mp3_44100_128", { method: "POST", headers: { "xi-api-key": key, "content-type": "application/json" }, body: JSON.stringify({ model_id: "music_v2_5", composition_plan: liedPlan(l) }), signal: AbortSignal.timeout(160000) }).catch((e) => { console.log("max: no song", String(e && e.name)); return null; });
    if (!r || !r.ok) { if (r) console.log("max: no song", r.status, (await r.text().catch(() => "")).slice(0, 300)); await env.DB.prepare(`DELETE FROM max_lied WHERE k = ? AND mp3 IS NULL`).bind(k).run(); return null; }
    const a = new Uint8Array(await r.arrayBuffer()); let b = ""; for (let i = 0; i < a.length; i += 24576) b += String.fromCharCode(...a.subarray(i, i + 24576)); b = btoa(b); if (a.length > 50000 && b.length < 1900000) await env.DB.prepare(`UPDATE max_lied SET mp3 = ? WHERE k = ?`).bind(b, k).run(); else console.log("max: odd song", a.length); return b; })();
  later?.waitUntil?.(werk.catch(() => {})); const b = await werk; return b ? uit(b) : json({ error: "lied" }, 502);
}
/** a line that never changes: the first time it is spoken, after that it comes from here and costs nothing */
async function vast(env, q, key) {
  const l = q.get("l") === "uk" ? "uk" : "nl", wie = q.get("wie") === "max" ? "max" : "doos", x = VAST[l][wie][+q.get("i")]; if (!x) return json({ error: "input" }, 400); await liedKast(env); const uit = (a) => new Response(a, { headers: { "content-type": "audio/mpeg", "cache-control": "no-store" } }), k = `vast-${l}-${wie}-` + (await sha(x)).slice(0, 16), h = await env.DB.prepare(`SELECT mp3 FROM max_lied WHERE k = ?`).bind(k).first(); if (h?.mp3) return uit(Uint8Array.from(atob(h.mp3), (c) => c.charCodeAt(0)));
  if (!key) return json({ error: "off" }, 503); const r = await say(env, { v: wie === "max" ? "max" : "robot", x, s: "hardop", l }, key); if (!r.ok) return r; const a = new Uint8Array(await r.arrayBuffer()); let b = ""; for (let i = 0; i < a.length; i += 24576) b += String.fromCharCode(...a.subarray(i, i + 24576)); b = btoa(b); if (a.length > 1500 && b.length < 1500000) await env.DB.prepare(`INSERT INTO max_lied (k, at, mp3) VALUES (?, ?, ?) ON CONFLICT(k) DO UPDATE SET mp3 = excluded.mp3`).bind(k, Date.now(), b).run(); return uit(a);
}
/** what is left: the credits of ElevenLabs (null when its key may not read them), and this game's own limits for today */
async function saldo(env, key) {
  await table(env); const dag = new Date().toISOString().slice(0, 10), n = async (k) => (await env.DB.prepare(`SELECT n FROM max_use WHERE day = ? AND k = ?`).bind(dag, k).first())?.n || 0; let eleven = null;
  if (key) { const r = await fetch("https://api.elevenlabs.io/v1/user/subscription", { headers: { "xi-api-key": key }, signal: AbortSignal.timeout(8000) }).catch(() => null); if (r && r.ok) { const d = await r.json().catch(() => null); if (d && Number.isFinite(d.character_limit)) eleven = { op: +d.character_count || 0, van: d.character_limit, weer: d.next_character_count_reset_unix || 0 }; } else console.log("max: no balance", r ? r.status : "no answer"); }
  return json({ ok: true, eleven, vragen: { op: await n("ask"), van: DAY_ASKS }, letters: { op: await n("letters"), van: DAY_LETTERS }, nieuw: (await liedKast(env), (await env.DB.prepare(`SELECT mp3 FROM max_lied WHERE k = 'stemrecht'`).first())?.mp3) || null });
}
export async function handleMax(request, env, url, ctx) {
  if (await sha("max:" + (request.headers.get("x-max-key") || "")) !== KEY) return json({ error: "link" }, 403);
  const k = keys(env); if (url.pathname === "/api/max" && request.method === "GET") return json({ ok: true, brain: !!k.brain, voice: !!k.voice });
  if (url.pathname === "/api/max/dozen" && request.method === "GET") return dozen(env, url);
  if (url.pathname === "/api/max/lied" && request.method === "GET") return lied(env, url.searchParams.get("l"), k.voice, ctx);
  if (url.pathname === "/api/max/vast" && request.method === "GET") return vast(env, url.searchParams, k.voice);
  if (url.pathname === "/api/max/saldo" && request.method === "GET") return saldo(env, k.voice);
  if (request.method !== "POST" || +(request.headers.get("content-length") || 0) > 3e5) return json({ error: "not found" }, 404); let b; try { b = await request.json(); } catch (e) { return json({ error: "json" }, 400); }
  if (url.pathname === "/api/max/doos") return doos(env, b);
  if (url.pathname === "/api/max/ask") return k.brain ? ask(env, b, k.brain) : json({ error: "off" }, 503);
  if (url.pathname === "/api/max/zeg") return k.voice ? say(env, b, k.voice) : json({ error: "off" }, 503);
  if (url.pathname === "/api/max/nieuw") return k.voice ? nieuw(env, b, k.voice) : json({ error: "off" }, 503);
  if (url.pathname === "/api/max/geluid") return k.voice ? sound(env, b, k.voice) : json({ error: "off" }, 503);
  return json({ error: "not found" }, 404);
}
