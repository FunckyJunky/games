// glo_bus.js: buses, trams, metros and trains for Glovia (error.blue/other/glovia). Which one to take, from which stop, when, how late.
// The data is Transitous (https://transitous.org, sources: https://transitous.org/sources), a free service run by volunteers: timetables of
// the whole Netherlands (and far beyond) with live delays where the companies share them. Their rules: open source, not commercial, few
// requests, a User-Agent with a contact, a visible link to the sources (it is in Setup, "Where does it go?"). So: only for a trip somebody
// really makes, at most 60 plans a day per person and 400 for all, answers kept 40 seconds.
//   GET /api/glo/bus?la=&lo=&tla=&tlo=[&at=ms | &by=ms]  -> {ok, trips: [trip]}    from here to there, also &to=words and &from=words
//   GET /api/glo/bus?la=&lo=                              -> {ok, near: [...]}     what leaves around here
//   GET /api/glo/bus?find=words[&la=&lo=]              -> {ok, name, at: [la, lo]}   where is that
//   GET /api/glo/bus?ride=<id>&f=<stop>&t=<stop>&s=ms     -> {ok, leg: {a, b, rt, x, tr}}   one ride again: how late is it now
// trip {go, end, ch, legs: [walk {w:1, a, b, m} | ride {k:"bus", l:"30", d:headsign, id, f, t, fi, ti, fp, tp, a, s, b, rt, x, tr, n, p}]}
//   times in ms; a = leaves, s = should have left, b = arrives, m = metres, rt = live, x = cancelled, tr = platform, n = stops, p = the stop before theirs
const PLAN_ONE = 60, PLAN_ALL = 400, LOOK_ONE = 500, LOOK_ALL = 4000;
const UA = "Glovia/1.0 (https://error.blue; https://github.com/FunckyJunky/games)";
const one = (x, n) => String(x ?? "").replace(/[\u0000-\u001f\u007f]+/g, " ").replace(/\s+/g, " ").trim().slice(0, n);
const arr = (a) => (Array.isArray(a) ? a : []), ms = (x) => Date.parse(x || "") || 0, pos = (p) => [+(+p.lat).toFixed(5), +(+p.lon).toFixed(5)];
const kind = (m) => (/BUS|COACH/.test(m) ? "bus" : /TRAM/.test(m) ? "tram" : /SUBWAY|METRO/.test(m) ? "metro" : /RAIL|SUBURBAN/.test(m) ? "train" : /FERRY/.test(m) ? "ferry" : "ride");

async function ask(env, path, q) {
  const u = (env.GLO_BUS_URL || "https://api.transitous.org") + "/api/" + path + "?" + new URLSearchParams(q), key = new Request("https://error.blue/api/glo/bus-cache?u=" + encodeURIComponent(u)), hit = await caches.default.match(key);
  if (hit) return hit.json();
  const r = await fetch(u, { headers: { "user-agent": UA, accept: "application/json" }, signal: AbortSignal.timeout(12000) }); if (!r.ok) throw new Error("transitous " + r.status);
  const t = await r.text(); await caches.default.put(key, new Response(t, { headers: { "content-type": "application/json", "cache-control": "public, max-age=40" } })); return JSON.parse(t);
}
function leg(g) {
  if (!g.tripId) return { w: 1, a: ms(g.startTime), b: ms(g.endTime), m: Math.round(g.distance || 0) };
  const mid = arr(g.intermediateStops);
  return { k: kind(g.mode), l: one(g.displayName || g.routeShortName, 20), d: one(g.headsign, 60), id: one(g.tripId, 120), f: one(g.from.name, 80), t: one(g.to.name, 80), fi: one(g.from.stopId, 80), ti: one(g.to.stopId, 80), fp: pos(g.from), tp: pos(g.to),
    a: ms(g.from.departure || g.startTime), s: ms(g.from.scheduledDeparture || g.startTime), b: ms(g.to.arrival || g.endTime), rt: g.realTime ? 1 : 0, x: g.cancelled || g.from.cancelled || g.to.cancelled ? 1 : 0, tr: one(g.from.track, 12), n: mid.length + 1, p: one(mid.length ? mid[mid.length - 1].name : "", 80) };
}
const trip = (i) => { const legs = arr(i.legs).map(leg).filter((g) => !g.w || g.b > g.a); return { go: ms(i.startTime), end: ms(i.endTime), ch: Math.max(0, legs.filter((g) => !g.w).length - 1), legs }; };

/** words into a point: the best match near them */
export async function find(env, words, near) {
  const l = arr(await ask(env, "v1/geocode", { text: words, language: "nl", ...(near ? { place: near.join(","), placeBias: "3" } : {}) })), p = l[0]; if (!p) return null;
  const town = arr(p.areas).find((a) => a.default) || {}; return { name: one(p.name, 80) + (town.name && !String(p.name).includes(town.name) ? ", " + one(town.name, 40) : ""), at: pos(p) };
}
export async function plan(env, from, to, at, by) {
  const j = await ask(env, "v5/plan", { fromPlace: from.join(","), toPlace: to.join(","), numItineraries: "4", maxTransfers: "4", detailedTransfers: "false", detailedLegs: "false", language: "nl", ...(by ? { time: new Date(by).toISOString(), arriveBy: "true" } : at ? { time: new Date(at).toISOString() } : {}) });
  const l = arr(j.itineraries).map(trip).filter((t) => t.legs.some((g) => !g.w)), walk = arr(j.direct)[0]; l.sort((a, b) => (by ? b.go - a.go : a.go - b.go));
  return { trips: l.slice(0, 4), foot: walk ? Math.round(walk.duration / 60) : 0 };
}
export async function near(env, at) {
  const j = await ask(env, "v5/stoptimes", { center: at.join(","), radius: "450", n: "14", language: "nl" });
  return arr(j.stopTimes).filter((x) => x.place && x.place.departure && x.pickupDropoffType !== "NOT_ALLOWED").map((x) => ({ k: kind(x.mode), l: one(x.displayName || x.routeShortName, 20), d: one(x.headsign, 60), f: one(x.place.name, 80), tr: one(x.place.track, 12), a: ms(x.place.departure), s: ms(x.place.scheduledDeparture), rt: x.realTime ? 1 : 0, x: x.cancelled || x.tripCancelled || x.place.cancelled ? 1 : 0, fp: pos(x.place) }));
}
/** the trains that leave from a station */
export async function board(env, at) {
  const j = await ask(env, "v5/stoptimes", { center: at.map((x) => x.toFixed(4)).join(","), radius: "500", n: "40", language: "nl", mode: "RAIL" });
  return arr(j.stopTimes).filter((x) => x.place && x.place.departure && kind(x.mode) === "train" && x.pickupDropoffType !== "NOT_ALLOWED" && ms(x.place.departure) > Date.now() - 6e4).map((x) => ({ l: one(x.displayName || x.routeShortName, 20), d: one(x.headsign, 60), tr: one(x.place.track, 12), a: ms(x.place.departure), s: ms(x.place.scheduledDeparture), rt: x.realTime ? 1 : 0, x: x.cancelled || x.tripCancelled || x.place.cancelled ? 1 : 0 })).slice(0, 12);
}
/** one ride again. A round trip passes a stop twice: the pass closest to the timetable counts */
export async function again(env, id, f, t, s) {
  const g = arr((await ask(env, "v5/trip", { tripId: id, detailedLegs: "false", language: "nl" })).legs)[0]; if (!g) return null;
  const all = [g.from, ...arr(g.intermediateStops), g.to], pick = (stop, from, time) => all.map((p, i) => [p, i]).filter(([p, i]) => p.stopId === stop && i >= from).sort((x, y) => Math.abs(time(x[0]) - s) - Math.abs(time(y[0]) - s))[0];
  const a = pick(f, 0, (p) => ms(p.scheduledDeparture)), b = a && pick(t, a[1] + 1, (p) => ms(p.scheduledArrival)); if (!a || !b) return null;
  return { a: ms(a[0].departure), s: ms(a[0].scheduledDeparture), b: ms(b[0].arrival), rt: g.realTime ? 1 : 0, x: g.cancelled || a[0].cancelled || b[0].cancelled ? 1 : 0, tr: one(a[0].track, 12) };
}

export async function bus(env, q, take) {
  const n = (k) => { const x = q.get(k); return x === null || x === "" ? NaN : Number(x); }, spot = (a, b) => { const la = n(a), lo = n(b); return Math.abs(la) <= 90 && Math.abs(lo) <= 180 ? [+la.toFixed(4), +lo.toFixed(4)] : null; };
  if (q.get("ride")) { if (!(await take("ul", LOOK_ONE, LOOK_ALL))) return { ok: false, error: "enough" }; const g = await again(env, one(q.get("ride"), 120), one(q.get("f"), 80), one(q.get("t"), 80), n("s") || Date.now()); return g ? { ok: true, leg: g } : { ok: false, error: "gone" }; }
  if (q.get("find")) { if (!(await take("u", PLAN_ONE, PLAN_ALL))) return { ok: false, error: "enough" }; const p = await find(env, one(q.get("find"), 100), spot("la", "lo")); return p ? { ok: true, name: p.name, at: p.at } : { ok: false, error: "to" }; }
  if (!(await take("u", PLAN_ONE, PLAN_ALL))) return { ok: false, error: "enough" };
  let from = spot("la", "lo"), to = spot("tla", "tlo"); const names = {};
  if (q.get("from")) { const p = await find(env, one(q.get("from"), 100), from); if (!p) return { ok: false, error: "from" }; from = p.at; names.from = p.name; }
  if (!from) return { ok: false, error: "where" };
  if (!to && q.get("to")) { const p = await find(env, one(q.get("to"), 100), from); if (!p) return { ok: false, error: "to" }; to = p.at; names.to = p.name; }
  if (!to) return { ok: true, ...names, near: await near(env, from) };
  return { ok: true, ...names, at: to, ...(await plan(env, from, to, n("at") || 0, n("by") || 0)) };
}
