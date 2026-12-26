// glo_find.js: more things Glovia can look up (error.blue/other/glovia). This server asks, so they never see who does.
//   GET  /api/glo/find?kind=recipe&q=chicken,rice   -> {ok, items: [{n, has: how many of these are in it, all: [ingredients], how: the steps, c: kitchen}]}   TheMealDB
//   GET  /api/glo/find?kind=word&q=gezellig         -> {ok, items: [{l: language, k: noun, d: [meanings]}]}                                             Wiktionary (CC BY-SA), in English
//   GET  /api/glo/find?kind=trains&q=Alkmaar[&la&lo] -> {ok, name, items: [{l, d, a, s, rt, x, tr}]}                                                    Transitous (glo_bus.js)
//   GET  /api/glo/find?kind=history&day=12-26       -> {ok, items: [{y, x}]}                                                                              Wikipedia (CC BY-SA), in English
//   POST /api/glo/agenda {u: the address of a calendar (.ics)} -> {ok, items: [{t, e, all, n, w}]}  the next eight days. Nothing of it is kept here
// GLO_FIND_URL: a pretend one, for tests.
import { find as place, board } from "./glo_bus.js";
const UA = "Glovia/1.0 (https://error.blue; https://github.com/FunckyJunky/games)", one = (x, n) => String(x ?? "").replace(/\s+/g, " ").trim().slice(0, n), arr = (a) => (Array.isArray(a) ? a : []);
const get = async (env, u) => { const r = await fetch(env.GLO_FIND_URL ? env.GLO_FIND_URL + "?u=" + encodeURIComponent(u) : u, { headers: { "user-agent": UA, "api-user-agent": UA, accept: "application/json" }, signal: AbortSignal.timeout(8000) }); if (r.status === 404) return null; if (!r.ok) throw new Error(new URL(u).host + " " + r.status); return r.json(); };
const plain = (h) => one(String(h ?? "").replace(/<(style|ol|ul|dl)[\s\S]*?<\/\1>/g, "").replace(/<[^>]+>/g, "").replace(/&nbsp;/g, " ").replace(/&lt;/g, "<").replace(/&gt;/g, ">").replace(/&quot;/g, '"').replace(/&#39;|&#x27;/g, "'").replace(/&amp;/g, "&"), 300);
const MEAL = "https://www.themealdb.com/api/json/v1/1/";
async function recipe(env, q) {
  const w = q.toLowerCase().split(/,| and /).map((x) => one(x, 30)).filter(Boolean).slice(0, 5); if (!w.length) return [];
  const got = await Promise.allSettled(w.map((x) => get(env, MEAL + "filter.php?i=" + encodeURIComponent(x.replace(/ /g, "_"))))); if (got.every((g) => g.status === "rejected")) throw got[0].reason;
  const M = new Map(); got.forEach((g) => arr(g.value && g.value.meals).forEach((m) => M.set(m.idMeal, (M.get(m.idMeal) || 0) + 1))); const best = [...M].sort((a, b) => b[1] - a[1] || Math.random() - 0.5).slice(0, 3);
  const full = await Promise.all(best.map(([id]) => get(env, MEAL + "lookup.php?i=" + encodeURIComponent(id)).catch(() => null)));
  return full.map((f, i) => { const m = f && arr(f.meals)[0]; if (!m) return null; const all = []; for (let n = 1; n <= 20; n++) if (one(m["strIngredient" + n], 40)) all.push(`${one(m["strMeasure" + n], 30)} ${one(m["strIngredient" + n], 40)}`.trim()); return { n: one(m.strMeal, 80), has: best[i][1], all, how: one(m.strInstructions, 1800), c: one(m.strArea, 30) }; }).filter(Boolean);
}
async function word(env, q) {
  const w = one(q, 60), tries = [...new Set([w, w.toLowerCase(), w[0]?.toUpperCase() + w.slice(1).toLowerCase()])]; let j = null;
  for (const x of tries) { j = await get(env, "https://en.wiktionary.org/api/rest_v1/page/definition/" + encodeURIComponent(x.replace(/ /g, "_"))); if (j && Object.keys(j).length) break; }
  const L = Object.entries(j || {}).flatMap(([k, l]) => arr(l).map((e) => ({ o: ["nl", "uk", "en"].indexOf(k) + 1 || 9, l: one(e.language, 30), k: one(e.partOfSpeech, 30), d: arr(e.definitions).map((d) => plain(d.definition)).filter(Boolean).slice(0, 4) }))).filter((e) => e.d.length);
  return L.sort((a, b) => a.o - b.o).slice(0, 7).map(({ o, ...e }) => e);
}
async function history(env, day) {
  const [m, d] = day.split("-"), j = await get(env, `https://en.wikipedia.org/api/rest_v1/feed/onthisday/selected/${m}/${d}`); return arr(j && j.selected).map((e) => ({ y: +e.year || 0, x: one(e.text, 300) })).filter((e) => e.x).slice(0, 14);
}
export async function lookFor(env, p, take) {
  const kind = one(p.get("kind"), 10), q = one(p.get("q"), 120), day = /^\d\d-\d\d$/.test(p.get("day") || "") ? p.get("day") : ""; if (!["recipe", "word", "trains", "history"].includes(kind) || (kind === "history" ? !day : !q)) return { ok: false, error: "what" };
  if (kind === "trains") { if (!(await take("u", 60, 400))) return { ok: false, error: "enough" }; const la = +p.get("la"), lo = +p.get("lo"), s = await place(env, /station|centraal|вокзал/i.test(q) ? q : q + " station", la && lo ? [+la.toFixed(3), +lo.toFixed(3)] : null); return s ? { ok: true, name: s.name, items: await board(env, s.at) } : { ok: true, name: "", items: [] }; }
  const key = new Request("https://error.blue/api/glo/find-cache?" + new URLSearchParams({ kind, q: q.toLowerCase(), day })), hit = await caches.default.match(key); if (hit) return hit.json();
  if (!(await take("f", 80, 600))) return { ok: false, error: "enough" };
  const o = { ok: true, items: await { recipe: () => recipe(env, q), word: () => word(env, q), history: () => history(env, day) }[kind]() };
  await caches.default.put(key, new Response(JSON.stringify(o), { headers: { "content-type": "application/json", "cache-control": `public, max-age=${kind === "recipe" ? 3600 : 86400}` } })); return o;
}

// ---- a calendar. Only from the places where people keep one
const HOSTS = /^(calendar\.google\.com|([a-z0-9-]+\.)*icloud\.com|outlook\.(live|office|office365)\.com)$/i;
/** a clock time in some time zone into ms */
function zoned(y, mo, d, h, mi, tz, off) {
  const u = Date.UTC(y, mo - 1, d, h, mi); try { if (!tz) throw 0; const f = new Intl.DateTimeFormat("en-GB", { timeZone: tz, hourCycle: "h23", year: "numeric", month: "2-digit", day: "2-digit", hour: "2-digit", minute: "2-digit" }), at = (t) => { const p = Object.fromEntries(f.formatToParts(new Date(t)).map((x) => [x.type, +x.value])); return Date.UTC(p.year, p.month - 1, p.day, p.hour, p.minute) - t; }; let t = u - at(u); return u - at(t); } catch (e) { return u + off * 6e4; }
}
const un = (x) => one(x.replace(/\\n/gi, " ").replace(/\\([,;\\])/g, "$1"), 120), DAYS = ["SU", "MO", "TU", "WE", "TH", "FR", "SA"];
/** the events of an .ics text between two moments. off: minutes west of UTC of the person (Date.getTimezoneOffset), tz: their time zone */
export function events(text, from, to, tz, off = 0) {
  const V = [], S = new Set(); let e = null; for (const l of text.replace(/\r?\n[ \t]/g, "").split(/\r?\n/)) {
    if (l === "BEGIN:VEVENT") { e = { ex: [] }; continue; } if (l === "END:VEVENT") { if (e && e.s) V.push(e); e = null; continue; } if (!e) continue; const m = /^([A-Z-]+)((?:;[^:;="]+=(?:"[^"]*"|[^:;]*))*):(.*)$/.exec(l); if (!m) continue; const [, k, ps, v] = m, z = /;TZID="?([^";:]+)"?/.exec(ps)?.[1];
    const when = (x) => { const q = /^(\d{4})(\d\d)(\d\d)(?:T(\d\d)(\d\d)\d\d(Z)?)?/.exec(x); return q ? { y: +q[1], mo: +q[2], d: +q[3], h: +(q[4] || 0), mi: +(q[5] || 0), z: q[6] ? "UTC" : z || tz, all: !q[4] } : null; };
    if (k === "DTSTART") e.s = when(v); else if (k === "DTEND") e.e = when(v); else if (k === "SUMMARY") e.n = un(v); else if (k === "LOCATION") e.w = un(v); else if (k === "UID") e.u = v; else if (k === "RRULE") e.r = Object.fromEntries(v.split(";").map((x) => x.split("="))); else if (k === "EXDATE") e.ex.push(...v.split(",").map(when).filter(Boolean)); else if (k === "RECURRENCE-ID") e.rid = when(v); else if (k === "STATUS") e.off = v === "CANCELLED"; }
  const ms = (q) => zoned(q.y, q.mo, q.d, q.h, q.mi, q.z, off), out = [], add = (e, t, len) => { if (t < to && t + Math.max(len, 6e4) > from && !e.off) out.push({ t, e: t + len, all: e.s.all ? 1 : 0, n: e.n || "Busy", w: e.w || "" }); };
  for (const e of V) if (e.rid) S.add(e.u + ms(e.rid));
  for (const e of V) {
    const t0 = ms(e.s), len = e.e ? Math.max(0, ms(e.e) - t0) : e.s.all ? 864e5 : 0; if (!e.r || e.rid) { add(e, t0, len); continue; }
    const r = e.r, step = Math.max(1, +r.INTERVAL || 1), until = r.UNTIL ? (/^(\d{4})(\d\d)(\d\d)/.exec(r.UNTIL) || []).slice(1).map(Number) : null, last = until && until.length ? Date.UTC(until[0], until[1] - 1, until[2] + 1) : Infinity, ex = new Set(e.ex.map(ms)), by = (r.BYDAY || "").split(",").map((x) => /^(-?\d+)?([A-Z]{2})$/.exec(x)).filter(Boolean), D0 = Date.UTC(e.s.y, e.s.mo - 1, e.s.d);
    let n = 0; const one_ = (D) => { const x = new Date(D), t = ms({ ...e.s, y: x.getUTCFullYear(), mo: x.getUTCMonth() + 1, d: x.getUTCDate() }); if (D < D0) return true; if (t > last || t >= to || (r.COUNT && n >= +r.COUNT)) return false; n++; if (!ex.has(t) && !S.has(e.u + t)) add(e, t, len); return true; };
    for (let i = 0, go = true; go && i < 4000; i++) {
      if (r.FREQ === "DAILY") go = one_(D0 + i * step * 864e5);
      else if (r.FREQ === "WEEKLY") { const wk = D0 - ((new Date(D0).getUTCDay() + 6) % 7) * 864e5 + i * step * 7 * 864e5, ds = by.length ? by.map((b) => (DAYS.indexOf(b[2]) + 6) % 7).sort((a, b) => a - b) : [(new Date(D0).getUTCDay() + 6) % 7]; for (const d of ds) if (!(go = one_(wk + d * 864e5))) break; }
      else if (r.FREQ === "MONTHLY" || r.FREQ === "YEARLY") { const M = e.s.mo - 1 + i * step * (r.FREQ === "YEARLY" ? 12 : 1), b = by[0]; let D; if (b && r.FREQ === "MONTHLY") { const w = DAYS.indexOf(b[2]), k = +(b[1] || r.BYSETPOS || 1); if (k > 0) { const f = new Date(Date.UTC(e.s.y, M, 1)); D = f.getTime() + (((w - f.getUTCDay() + 7) % 7) + (k - 1) * 7) * 864e5; } else { const f = new Date(Date.UTC(e.s.y, M + 1, 0)); D = f.getTime() - (((f.getUTCDay() - w + 7) % 7) + (-k - 1) * 7) * 864e5; } } else { D = Date.UTC(e.s.y, M, e.s.d); if (new Date(D).getUTCDate() !== e.s.d) continue; } go = one_(D); }
      else { one_(D0); go = false; } } }
  return out.sort((a, b) => a.t - b.t).slice(0, 60);
}
export async function agenda(b, take) {
  let u; try { u = new URL(one(b.u, 600).replace(/^webcals?:/i, "https:")); } catch (e) { return { ok: false, error: "address" }; } if (u.protocol !== "https:" || !HOSTS.test(u.hostname)) return { ok: false, error: "address" };
  if (!(await take("g", 120, 800))) return { ok: false, error: "enough" }; const r = await fetch(u, { headers: { "user-agent": UA, accept: "text/calendar" }, signal: AbortSignal.timeout(9000) }); if (!r.ok) return { ok: false, error: r.status === 404 || r.status === 403 ? "address" : "busy" };
  const t = (await r.text()).slice(0, 8e6); if (!/BEGIN:VCALENDAR/.test(t.slice(0, 2000))) return { ok: false, error: "address" };
  const off = Math.max(-900, Math.min(900, +b.off || 0)), now = Date.now(), D = new Date(now - off * 6e4), from = Date.UTC(D.getUTCFullYear(), D.getUTCMonth(), D.getUTCDate()) + off * 6e4; return { ok: true, items: events(t, from, from + 8 * 864e5, one(b.tz, 60), off) };
}
