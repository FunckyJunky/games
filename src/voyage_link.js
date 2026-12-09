// VOYAGE LINK: Leviathan Voyage's Real World page streams the ship to a screen: the map round her, where she is,
// her state. The screen is the RLCD board's VOYAGE.EXE (error.blue/rlcd), or anything that speaks this.
//
//   GET /api/voyage/link/ws?code=XXXXXX&role=dev    the screen (WebSocket). code = the link code it shows (6 of
//                                                    LINK_ABC). No cookie: the code is the key
//   GET /api/voyage/link/ws?code=XXXXXX&role=game   the game page (WebSocket, Voyage's code cookie)
//   POST /api/voyage/link/plan?code=XXXXXX          the game page's plan (below) as a beacon, when it goes away (game cookie)
//   GET /api/voyage/link/peek?code=XXXXXX[&at=S]    what the link holds (tests): {devs, game, live, state, map, plan,
//                                                    away} (at: the away state that many seconds after the plan began)
//
// One Durable Object per code. It keeps the newest state and maps, so a screen that (re)connects has them at once.
//   game -> server   {t:"s", ...}            the ship's state, about once a second (JSON, at most STATE_MAX)
//                    {t:"plan", rt, t0, tz, kind, end, s:[[t, x, y, hdg, v dm/s, agl, cells x10, gas x10, arrived]..]}
//                                             REAL TIME: where she will be while the game is closed, worked out as the
//                                             game will have her when it opens again (main.c web_rw_away_plan): every
//                                             30 s and when the page goes away (then exact: the game's own away flight,
//                                             run ahead). t0 = s since 1970 at t 0; kind 0 she stands, 1 the route's
//                                             timetable, 2 the autopilot, 3 the wind, 4 autoland; a sample's arrived:
//                                             1 there (holding), 2 on her gear. rt 0 = REAL TIME off (she waits)
//                    binary "LVM1"...         a map (MAP_MAX): kind 0 the one round her now (sent on to the screens),
//                                             1 all the way still to go, 2 where it ends (kept for when it is closed)
//                    {t:"say", k, who, text, tm}   what was said on the radio (k 1 ground control, 0 GLOVIA): sent on
//                    binary "LVA1"...         its voice for the screens' speakers (SAY_MAX a piece), sent on, not kept:
//                                             4 magic, u16 line, u16 piece, u16 pieces, u16 rate (16000), u32 samples
//                                             in the line, i16 + u8 the IMA ADPCM predictor and index at this piece's
//                                             start, u8 k, u16 samples in this piece, u16 spare, then 4-bit codes (the
//                                             low nibble first)
//   server -> game   {t:"devs", n, zoom, hw, ver, w, h, spk}   how many screens listen (the page streams only to n > 0),
//                                              the last one's wishes: zoom (0 closest .. 3 widest), its map's size;
//                                              spk: how many have a speaker on (the page sends voices only then)
//   dev -> server    {t:"hi", hw, ver, w, h, zoom, spk, vol}   after connecting;   {t:"zoom", z}   the zoom (0-3: 1.0-1.4's
//                    four; 8 AUTO by her height, 10-15 by hand: 1, 2, 4, 10, 25, 60 m a pixel)
//                    {t:"spk", spk, vol}   its speaker (spk 1: there is one; vol 0..100, 0 off)
//                    "ping" (text) every 30 s: "pong" comes back without waking the object
//   server -> dev    {t:"game", on}   the game page is (not) there; then each state and map as they come
//
// REAL TIME, the game closed (its socket gone, or no state for 12 s) and a plan with rt 1: the object flies her on by
// itself. An alarm every 3 s (20 s once she stands still) sends the screens her state by the plan, the last state for
// the rest, with aw:1 and GLOVIA's line saying so, and the most detailed kept map she is on. The alarm runs only while
// a screen listens. The plan, the last state and the maps are kept in storage: they outlive the object's sleep.
//
// The map ("LVM1", little-endian): 4 magic, u16 w, u16 h, u16 seq, u16 zoom + 256 x kind, f64 cx, f64 cy (the middle,
// the game's world metres: x east, y north), f32 mpp (metres a pixel), then h rows of w/8 bytes, the left pixel in the
// top bit, 1 = dark. 32 bytes of head.
import { DurableObject } from "cloudflare:workers";

export const LINK_ABC = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";   // (no 0/O, 1/I)
const STATE_MAX = 8000, MAP_MAX = 64000, PLAN_MAX = 120000, SAY_MAX = 20000;
const LIVE_MS = 12000;                       // a game page this long without a state: gone

const json = (d, s = 200) => new Response(JSON.stringify(d), { status: s, headers: { "Content-Type": "application/json", "Cache-Control": "no-store" } });
export const linkCode = (c) => { c = String(c || "").toUpperCase(); return c.length === 6 && [...c].every((x) => LINK_ABC.includes(x)) ? c : null; };

export async function handleVoyageLink(request, env, url, unlocked) {
  const code = linkCode(url.searchParams.get("code"));
  if (!code) return json({ error: "code: 6 letters and digits" }, 400);
  const role = url.searchParams.get("role") || "";
  if (url.pathname === "/api/voyage/link/ws") {
    if (request.headers.get("Upgrade") !== "websocket") return json({ error: "WebSocket only" }, 426);
    if (role !== "dev" && role !== "game") return json({ error: "role: dev or game" }, 400);
    if (role === "game" && !env.VLINK_OPEN && !(await unlocked())) return json({ error: "Leviathan Voyage's code first" }, 403);   // (VLINK_OPEN: local tests only)
  } else if (url.pathname === "/api/voyage/link/plan") {
    if (request.method !== "POST") return json({ error: "POST" }, 405);
    if (!env.VLINK_OPEN && !(await unlocked())) return json({ error: "Leviathan Voyage's code first" }, 403);
  } else if (url.pathname !== "/api/voyage/link/peek") return json({ error: "not found" }, 404);
  return env.VLINK.get(env.VLINK.idFromName(code)).fetch(request);
}

// the plan t s after its start: [x, y, hdg, v (m/s), agl, cells, gas, arrived], evenly between its samples
export function planAt(plan, t) {
  const S = plan.s;
  if (!S || !S.length) return null;
  const at = (r) => [r[1], r[2], r[3], r[4] / 10, r[5], r[6] / 10, r[7] / 10, r[8]];
  if (t <= S[0][0]) return at(S[0]);
  if (t >= S[S.length - 1][0]) return at(S[S.length - 1]);
  let lo = 0, hi = S.length - 1;
  while (hi - lo > 1) { const m = (lo + hi) >> 1; if (S[m][0] <= t) lo = m; else hi = m; }
  const a = S[lo], b = S[hi], k = b[0] > a[0] ? (t - a[0]) / (b[0] - a[0]) : 0;
  const L = (j) => a[j] + (b[j] - a[j]) * k;
  let dh = b[3] - a[3];
  if (dh > 180) dh -= 360; else if (dh < -180) dh += 360;
  return [L(1), L(2), (a[3] + dh * k + 360) % 360, L(4) / 10, L(5), L(6) / 10, L(7) / 10, k < 1 ? a[8] : b[8]];
}

export class VoyageLink extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.state = null;                       // the newest state (text), plan (object), maps (ArrayBuffer by kind)
    this.plan = null;
    this.maps = [null, null, null];
    this.stateAt = 0;                        // when the last state came (ms)
    this.loaded = false;
    this.sentMap = "";                       // (away: the map the screens have now)
    this.keptAt = 0;
    this.ctx.setWebSocketAutoResponse(new WebSocketRequestResponsePair("ping", "pong"));
  }
  devs() { return this.ctx.getWebSockets("dev").filter((w) => w.readyState === 1); }   // (open ones: not one closing now)
  games() { return this.ctx.getWebSockets("game").filter((w) => w.readyState === 1); }
  live() { return this.games().length > 0 && Date.now() - this.stateAt < LIVE_MS; }
  away() { return !this.live() && !!(this.plan && this.plan.rt && this.plan.s && this.plan.s.length); }
  send(ws, m) { try { ws.send(m); } catch (e) {} }
  async load() {                             // (after a sleep: what was kept)
    if (this.loaded) return;
    this.loaded = true;
    const g = await this.ctx.storage.get(["state", "plan", "map0", "map1", "map2", "stateAt"]);
    this.state = this.state || g.get("state") || null;
    this.plan = this.plan || g.get("plan") || null;
    for (let k = 0; k < 3; k++) this.maps[k] = this.maps[k] || g.get("map" + k) || null;
    this.stateAt = this.stateAt || g.get("stateAt") || 0;
  }
  async keep(force) {                        // the last state, now and then (not each second: storage writes)
    if (!this.state || (!force && Date.now() - this.keptAt < 30000)) return;
    this.keptAt = Date.now();
    await this.ctx.storage.put({ state: this.state, stateAt: this.stateAt });
  }
  async tick(ms) {                           // the next alarm, unless one comes sooner
    const a = await this.ctx.storage.getAlarm();
    if (a == null || a > Date.now() + ms) await this.ctx.storage.setAlarm(Date.now() + ms);
  }
  devsMsg() {
    const d = this.devs(), last = d.length ? d[d.length - 1].deserializeAttachment() || {} : {};
    const spk = d.filter((w) => { const a = w.deserializeAttachment() || {}; return a.spk && a.vol > 0; }).length;
    return JSON.stringify({ t: "devs", n: d.length, zoom: last.zoom ?? 1, hw: last.hw || "", ver: last.ver || "", w: last.w || 0, h: last.h || 0, spk });
  }
  tellGame() { const m = this.devsMsg(); for (const g of this.games()) this.send(g, m); }
  tellDevs() {
    const m = JSON.stringify({ t: "game", on: this.games().length > 0 ? 1 : 0 });
    for (const d of this.devs()) this.send(d, m);
  }

  // ---- REAL TIME, the game closed: her state by the plan, the last state for the rest
  awayState(nowS) {
    const P = this.plan;
    if (!P || !P.rt || !P.s || !P.s.length) return null;
    const q = planAt(P, nowS - P.t0);
    if (!q) return null;
    let o;
    try { o = this.state ? JSON.parse(this.state) : {}; } catch (e) { o = {}; }
    const [x, y, h, v, a, c, g, arr] = q;
    Object.assign(o, { t: "s", aw: 1, x: Math.round(x), y: Math.round(y), h: Math.round(h), v: Math.round(v * 3.6), a: Math.round(a), vs: 0, c: Math.round(c), g: Math.round(g) });
    const down = P.kind === 0 || arr === 2;               // (on her gear: standing, or come down by herself)
    if (down) { o.v = 0; o.a = 0; if (!o.st) o.st = 1; }
    else { o.st = 0; if (P.kind !== 4) o.ap = P.kind === 3 ? 0 : 1; }
    if (Array.isArray(o.crs) && o.crs.length >= 4) {
      const d = Math.hypot(o.crs[0] - x, o.crs[1] - y);
      o.crs[3] = Math.round(d);
      o.eta = arr || down || v < 0.5 || P.kind >= 3 ? -1 : Math.round(d / v);
    } else o.eta = -1;
    // the game's clock on from the last state (REAL TIME: it goes as the real one), a new day each morning at nine
    const tm = /^D(\d+) (\d\d):(\d\d)/.exec(String(o.tm || "")), hm = (m) => String(Math.floor(m / 60) % 24).padStart(2, "0") + ":" + String(Math.floor(m % 60)).padStart(2, "0");
    if (tm) {
      const m0 = +tm[2] * 60 + +tm[3], m1 = m0 + Math.max(0, nowS - (this.stateAt ? this.stateAt / 1000 : P.t0)) / 60;
      o.tm = "D" + (+tm[1] + Math.floor((m1 - 540) / 1440) - Math.floor((m0 - 540) / 1440)) + " " + hm(m1 % 1440);
    } else { const lt = new Date((nowS + (P.tz || 0) * 60) * 1000); o.tm = hm(lt.getUTCHours() * 60 + lt.getUTCMinutes()); }
    const doing = down ? "SHE WAITS WHERE SHE IS" : P.kind === 3 ? "ADRIFT ON THE WIND"   // (the screen: 2 lines of 16)
      : P.kind === 4 ? "AUTOLAND: SHE COMES DOWN" : arr ? "AUTOPILOT HOLDS HER THERE" : "AUTOPILOT: SHE FLIES ON ALONE";
    o.gl = Object.assign({ on: 0, held: 0 }, o.gl || {}, { d: doing, td: c <= 0 ? [[3, "CELLS FLAT", 0]] : g <= 5 ? [[3, "GAS LOW", 0]] : [] });
    if (o.run) o.run = "ON HOLD: GAME OFF";
    o.static = down || arr || (P.kind === 3 && v < 0.3) ? 1 : 0;
    return o;
  }
  // the most detailed kept map she is on (with an eighth's margin), else the widest
  pickMap(x, y) {
    let best = null, bm = 1e9, wide = null, wm = 0;
    this.maps.forEach((b, k) => {
      if (!b) return;
      const d = new DataView(b), w = d.getUint16(4, true), h = d.getUint16(6, true), cx = d.getFloat64(12, true), cy = d.getFloat64(20, true), mpp = d.getFloat32(28, true);
      if (mpp > wm) { wm = mpp; wide = k; }
      const sc = mpp * (1 + Math.hypot(x - cx, y - cy) / (w * mpp));   // (the closest; of two alike, her nearer the middle)
      if (Math.abs(x - cx) < w * mpp * 0.4375 && Math.abs(y - cy) < h * mpp * 0.4375 && sc < bm) { bm = sc; best = k; }
    });
    return best != null ? best : wide;
  }
  async awayTick() {
    const devs = this.devs();
    if (!devs.length) return false;
    const o = this.awayState(Date.now() / 1000);
    if (!o) return false;
    const still = o.static;
    delete o.static;
    const m = JSON.stringify(o);
    for (const d of devs) this.send(d, m);
    const k = this.pickMap(o.x, o.y);
    if (k != null) {
      const key = k + ":" + new DataView(this.maps[k]).getUint16(8, true);
      if (key !== this.sentMap) { this.sentMap = key; for (const d of devs) this.send(d, this.maps[k]); }
    }
    await this.tick(still ? 20000 : 3000);
    return true;
  }
  async alarm() {
    await this.load();
    if (!this.devs().length) return;                 // nobody watching: no ticks until a screen comes
    if (this.live()) { this.sentMap = ""; await this.tick(10000); return; }   // (watching for the page going quiet)
    if (this.games().length && !this.quiet) {        // (its socket open, but no state: a tab put away)
      this.quiet = true;
      const m = JSON.stringify({ t: "game", on: 0 });
      for (const d of this.devs()) this.send(d, m);
    }
    if (!(await this.awayTick())) await this.tick(10000);
  }

  async takePlan(msg) {
    if (msg.length > PLAN_MAX) return false;
    let p;
    try { p = JSON.parse(msg); } catch (e) { return false; }
    if (p.t !== "plan") return false;
    const s = Array.isArray(p.s) ? p.s.filter((r) => Array.isArray(r) && r.length >= 9 && r.every((v) => typeof v === "number" && isFinite(v))) : [];
    this.plan = { rt: p.rt ? 1 : 0, t0: +p.t0 || 0, tz: p.tz | 0, kind: p.kind | 0, exact: p.exact ? 1 : 0, end: Array.isArray(p.end) ? p.end.slice(0, 2).map(Number) : null, s };
    await this.ctx.storage.put("plan", this.plan);
    if (!this.live() && this.devs().length) { this.sentMap = ""; await this.tick(300); }   // (gone already: by this one now)
    return true;
  }
  async fetch(request) {
    const url = new URL(request.url);
    await this.load();
    if (url.pathname === "/api/voyage/link/plan") return json({ ok: await this.takePlan(await request.text()) });
    if (url.pathname === "/api/voyage/link/peek") {
      const at = url.searchParams.get("at");
      return json({ devs: this.devs().length, game: this.games().length, live: this.live(), state: this.state ? JSON.parse(this.state) : null,
                    map: this.maps.map((b) => (b ? b.byteLength : 0)),
                    plan: this.plan ? { rt: this.plan.rt, kind: this.plan.kind, exact: this.plan.exact, t0: this.plan.t0, n: (this.plan.s || []).length, end: this.plan.end } : null,
                    away: at != null && this.plan ? this.awayState(this.plan.t0 + +at) : null });
    }
    const role = url.searchParams.get("role");
    const pair = new WebSocketPair();
    this.ctx.acceptWebSocket(pair[1], [role]);
    pair[1].serializeAttachment({ role, zoom: 1, at: Date.now() });
    if (role === "dev") {
      this.send(pair[1], JSON.stringify({ t: "game", on: this.live() ? 1 : 0 }));
      if (this.away()) this.sentMap = "";               // (her state by the plan in a moment, the alarm)
      else {
        if (this.state) this.send(pair[1], this.state);
        if (this.maps[0]) this.send(pair[1], this.maps[0]);
      }
      this.tellGame();
      await this.tick(this.away() ? 200 : 10000);
    } else {
      this.tellDevs();
      this.send(pair[1], this.devsMsg());
    }
    return new Response(null, { status: 101, webSocket: pair[0] });
  }
  async webSocketMessage(ws, msg) {
    const a = ws.deserializeAttachment() || {};
    await this.load();
    if (a.role === "game") {
      if (typeof msg === "string") {
        if (msg.startsWith('{"t":"plan"')) { await this.takePlan(msg); return; }
        if (msg.startsWith('{"t":"say"')) { if (msg.length <= 800) for (const d of this.devs()) this.send(d, msg); return; }
        if (msg.length > STATE_MAX) return;
        const was = this.live();
        this.state = msg;
        this.stateAt = Date.now();
        if (!was) { this.quiet = false; this.tellDevs(); this.sentMap = ""; if (this.maps[0]) for (const d of this.devs()) this.send(d, this.maps[0]); }   // (back from away)
        for (const d of this.devs()) this.send(d, msg);
        await this.keep(false);
      } else {
        if (msg.byteLength > MAP_MAX || msg.byteLength < 24) return;
        const magic = new TextDecoder().decode(new Uint8Array(msg, 0, 4));
        if (magic === "LVA1") { if (msg.byteLength <= SAY_MAX) for (const d of this.devs()) this.send(d, msg); return; }
        if (magic !== "LVM1" || msg.byteLength < 32) return;
        const kind = (new DataView(msg).getUint16(10, true) >> 8) & 3;
        if (kind > 2) return;
        this.maps[kind] = msg;
        await this.ctx.storage.put("map" + kind, msg);
        if (kind === 0) for (const d of this.devs()) this.send(d, msg);
      }
      return;
    }
    if (typeof msg !== "string" || msg.length > 400) return;
    let m;
    try { m = JSON.parse(msg); } catch (e) { return; }
    if (m.t === "hi") {
      Object.assign(a, { hw: String(m.hw || "").slice(0, 24), ver: String(m.ver || "").slice(0, 12), w: m.w | 0, h: m.h | 0 });
      if (m.zoom != null) a.zoom = Math.max(0, Math.min(15, m.zoom | 0));
      a.spk = m.spk ? 1 : 0; a.vol = Math.max(0, Math.min(100, m.vol | 0));
      ws.serializeAttachment(a);
      this.tellGame();
    } else if (m.t === "spk") {
      a.spk = m.spk ? 1 : 0; a.vol = Math.max(0, Math.min(100, m.vol | 0));
      ws.serializeAttachment(a);
      this.tellGame();
    } else if (m.t === "zoom") {
      a.zoom = Math.max(0, Math.min(15, m.z | 0));
      ws.serializeAttachment(a);
      this.tellGame();
    }
  }
  async webSocketClose(ws) {
    const a = ws.deserializeAttachment() || {};
    try { ws.close(); } catch (e) {}
    await this.load();
    if (a.role === "dev") { this.tellGame(); return; }
    this.tellDevs();
    await this.keep(true);
    if (!this.games().length) { this.sentMap = ""; if (this.devs().length) await this.tick(1000); }
  }
  async webSocketError(ws) { await this.webSocketClose(ws); }
}
