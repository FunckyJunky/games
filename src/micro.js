// MICRO.OCO: the little camera (a Seeed XIAO ESP32S3 Sense, esp32/XiaoMicro) and its web app error.blue/micro.oco.
// The board keeps a WebSocket open to here; pages that know the login code see its picture, battery and signal.
//
//   GET /api/micro/ws?role=dev    the board (WebSocket)
//   GET /api/micro/ws?role=page   the web app (WebSocket)
//
// One board, one Durable Object ("main"). The first board that says hi with a login code owns it from then on (its key is a
// random one it made itself, kept in its flash). Another board, or the same one after a full erase, gets in only by knowing
// the current login code, and then takes its place.
// The login code is NOT in this repo (it is public): it is typed on the flash page (error.blue/xiao), goes to the board over
// USB, and the board tells it to us here. Kept as a salted hash. Changing it signs every browser out.
//   dev  -> server  {t:"hi", key, code, fresh, ver, ...status}   fresh 1: the code was typed over USB just now (ends a lockout)
//                   {t:"st", ...status}     status = bat (percent, -1 = unknown), bm (0 USB only, 1 estimated, 2 measured), mv, usb, rssi, wifi, ip, cam, res, q, flip, mirror, night (-1 = firmware before 1.2), ev,
//                                           kb (a picture's size), tx (ms to send one)
//                   binary                  one JPEG picture, only while somebody watches
//                   "ping" every 25 s -> "pong" without waking this object
//   server -> dev   {t:"ok"} / {t:"no", e}, {t:"view", n} (how many watch: 0 = camera off), {t:"a"} per picture (it sends at most
//                   a few ahead), {t:"set", ...}
//   page -> server  {t:"auth", key} or {t:"auth", code} first; {t:"watch", on}, {t:"a"} per picture shown,
//                   {t:"set", res, q, flip, mirror, night, ev}, {t:"full"} (battery charged: the estimate starts again), {t:"out"} (sign this browser out)
//   server -> page  {t:"in", key} / {t:"no", e, wait}, {t:"dev", on, ...status}, binary pictures
import { DurableObject } from "cloudflare:workers";

const FRAME_MAX = 400000, AHEAD = 3, KEYS_MAX = 20, PAGES_MAX = 20, STALE_MS = 80000;
const FREE_TRIES = 5, DAY = 86400000, DAY_TRIES = 30;      // wrong codes: per address, and for everybody together per day
const CODE = /^\d{4,12}$/, KEY = /^[a-f0-9]{32,64}$/;

const json = (d, s = 200) => new Response(JSON.stringify(d), { status: s, headers: { "Content-Type": "application/json", "Cache-Control": "no-store" } });
const hex = (b) => [...new Uint8Array(b)].map((x) => x.toString(16).padStart(2, "0")).join("");
const sha = async (s) => hex(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(s)));
const rnd = (n) => hex(crypto.getRandomValues(new Uint8Array(n)));
const num = (v, lo, hi, d) => (Number.isFinite(Number(v)) && v !== null && v !== "" ? Math.max(lo, Math.min(hi, Math.round(Number(v)))) : d);

export function handleMicro(request, env, url) {
  if (url.pathname !== "/api/micro/ws") return json({ error: "not found" }, 404);
  if (request.headers.get("Upgrade") !== "websocket") return json({ error: "WebSocket only" }, 426);
  const role = url.searchParams.get("role");
  if (role !== "dev" && role !== "page") return json({ error: "role: dev or page" }, 400);
  return env.MICRO.get(env.MICRO.idFromName("main")).fetch(request);
}

// who is typing: an IPv6 home has a whole /64
function addrOf(request) {
  const ip = request.headers.get("CF-Connecting-IP") || "?";
  return ip.includes(":") ? ip.split(":").slice(0, 4).join(":") : ip;
}

export class MicroCam extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.sent = new Map();                         // page socket -> pictures on their way to it
    ctx.setWebSocketAutoResponse(new WebSocketRequestResponsePair("ping", "pong"));
    ctx.blockConcurrencyWhile(async () => {
      this.own = (await ctx.storage.get("own")) || null;       // {key, salt, code} (hashes)
      this.keys = (await ctx.storage.get("keys")) || [];       // hashes of the keys browsers got
      this.bad = (await ctx.storage.get("bad")) || { day: 0, n: 0, ip: {} };
    });
  }
  att(ws) { return ws.deserializeAttachment() || {}; }
  send(ws, m) { try { ws.send(typeof m === "string" || m instanceof ArrayBuffer ? m : JSON.stringify(m)); } catch (e) {} }
  open(tag) { return this.ctx.getWebSockets(tag).filter((w) => w.readyState === 1); }
  dev() { return this.open("dev").find((w) => this.att(w).ok) || null; }
  pages() { return this.open("page").filter((w) => this.att(w).ok); }
  watchers() { return this.pages().filter((w) => this.att(w).watch); }
  // the board is there while it pings (the pings don't wake us, but their time is kept)
  alive(ws) {
    const p = this.ctx.getWebSocketAutoResponseTimestamp(ws);
    return Date.now() - Math.max(this.att(ws).at || 0, p ? p.getTime() : 0) < STALE_MS;
  }
  info() {
    const d = this.dev();
    if (!d || !this.alive(d)) return { on: false, last: d ? this.att(d).st : this.last || null };
    return { on: true, ...this.att(d).st };
  }
  tellPages() { const m = JSON.stringify({ t: "dev", ...this.info() }); for (const p of this.pages()) this.send(p, m); }
  tellDev() { const d = this.dev(); if (d) this.send(d, { t: "view", n: this.watchers().length }); }

  // ---- wrong codes. Counted before the check, so many at once don't slip through.
  wait(ip) {
    const now = Date.now(), b = this.bad;
    if (now - b.day > DAY) this.bad = { day: now, n: 0, ip: {} };
    if (this.bad.n >= DAY_TRIES) return this.bad.day + DAY - now;
    const e = this.bad.ip[ip];
    return e && e.until > now ? e.until - now : 0;
  }
  count(ip) {
    const e = this.bad.ip[ip] || (this.bad.ip[ip] = { n: 0, until: 0 });
    e.n++; this.bad.n++;
    if (e.n >= FREE_TRIES) e.until = Date.now() + Math.min(3600000, 60000 * 2 ** (e.n - FREE_TRIES));
  }
  uncount(ip) { const e = this.bad.ip[ip]; if (e) { this.bad.n = Math.max(0, this.bad.n - e.n); delete this.bad.ip[ip]; } }
  async tryCode(ip, code) {                        // -> {ok} or {e, wait}
    if (!this.own) return { e: "setup" };
    const w = this.wait(ip);
    if (w) return { e: "wait", wait: Math.ceil(w / 1000) };
    this.count(ip);
    const own = this.own, ok = CODE.test(code) && (await sha(own.salt + code)) === own.code;
    if (ok) this.uncount(ip);
    await this.ctx.storage.put("bad", this.bad);
    return ok ? { ok: true } : { e: "wrong", wait: Math.ceil(this.wait(ip) / 1000) };
  }

  async fetch(request) {
    const role = new URL(request.url).searchParams.get("role");
    const all = this.open(role).filter((w) => !this.att(w).ok);
    if (all.length >= PAGES_MAX) { try { all[0].close(1013, "too many"); } catch (e) {} }     // the oldest that never signed in
    const pair = new WebSocketPair();
    this.ctx.acceptWebSocket(pair[1], [role]);
    pair[1].serializeAttachment({ role, ip: addrOf(request), at: Date.now() });
    return new Response(null, { status: 101, webSocket: pair[0] });
  }

  async webSocketMessage(ws, msg) {
    const a = this.att(ws);
    if (typeof msg !== "string") { if (a.role === "dev") this.picture(ws, a, msg); return; }
    if (msg.length > 2000) return;
    let m;
    try { m = JSON.parse(msg); } catch (e) { return; }
    if (!m || typeof m !== "object") return;
    return a.role === "dev" ? this.fromDev(ws, a, m) : this.fromPage(ws, a, m);
  }

  // ---------- the board ----------
  status(m) {
    return { bat: num(m.bat, -1, 100, -1), mv: num(m.mv, 0, 6000, 0), bm: num(m.bm, 0, 2, 0), usb: m.usb ? 1 : 0, rssi: num(m.rssi, -120, 0, 0),
      wifi: String(m.wifi || "").slice(0, 32), cam: String(m.cam || "").slice(0, 12), res: num(m.res, 0, 3, 1), q: num(m.q, 0, 2, 1),
      flip: m.flip ? 1 : 0, mirror: m.mirror ? 1 : 0, night: m.night == null ? -1 : num(m.night, 0, 2, 0), ev: num(m.ev, -2, 2, 0),
      kb: num(m.kb, 0, 999, 0), tx: num(m.tx, 0, 60000, 0), low: m.low ? 1 : 0, ver: String(m.ver || "").slice(0, 12) };
  }
  async fromDev(ws, a, m) {
    if (m.t === "hi") {
      const code = String(m.code || ""), key = String(m.key || "");
      if (!CODE.test(code) || !KEY.test(key)) return this.send(ws, { t: "no", e: "code" });
      const kh = await sha(key);
      const salt = rnd(16), fresh = { key: kh, salt, code: await sha(salt + code) };
      if (!this.own) { this.own = fresh; await this.ctx.storage.put("own", fresh); }      // the first board: it's bound now
      else if (this.own.key === kh) {
        const same = (await sha(this.own.salt + code)) === this.own.code;
        if (!same) {                                // a new code: every browser signs in again
          this.own = fresh; this.keys = [];
          await this.ctx.storage.put({ own: fresh, keys: [] });
          for (const p of this.pages()) { this.send(p, { t: "no", e: "newcode" }); try { p.close(1000, "new code"); } catch (e) {} }
        }
        if (!same || m.fresh) { this.bad = { day: Date.now(), n: 0, ip: {} }; await this.ctx.storage.put("bad", this.bad); }
      } else {                                      // another board: only with the login code
        const r = await this.tryCode("dev " + a.ip, code);
        if (!r.ok) return this.send(ws, { t: "no", e: r.e === "wait" ? "wait" : "other" });
        this.own = { ...this.own, key: kh };
        await this.ctx.storage.put("own", this.own);
      }
      for (const o of this.ctx.getWebSockets("dev")) if (o !== ws && this.att(o).ok) {
        o.serializeAttachment({ ...this.att(o), ok: 0 });
        try { o.close(1000, "a newer connection"); } catch (e) {}
      }
      ws.serializeAttachment({ ...a, ok: 1, at: Date.now(), st: this.status(m) });
      this.send(ws, { t: "ok" });
      this.tellDev();
      this.tellPages();
      return;
    }
    if (m.t === "st" && a.ok) {
      ws.serializeAttachment({ ...a, at: Date.now(), st: this.status({ ver: a.st && a.st.ver, ...m }) });
      this.tellPages();
    }
  }
  picture(ws, a, buf) {
    if (!a.ok) { try { ws.close(1008, "say hi first"); } catch (e) {} return; }
    this.send(ws, '{"t":"a"}');
    const u = new Uint8Array(buf);
    if (u.length > FRAME_MAX || u.length < 100 || u[0] !== 0xff || u[1] !== 0xd8) return;
    for (const p of this.watchers()) {              // a slow page skips pictures, it doesn't fall behind
      const n = this.sent.get(p) || { n: 0, at: 0 }, now = Date.now();
      if (n.n >= AHEAD && now - n.at < 5000) continue;
      if (n.n >= AHEAD) n.n = 0;
      n.n++; n.at = now;
      this.sent.set(p, n);
      this.send(p, buf);
    }
  }

  // ---------- a page ----------
  async fromPage(ws, a, m) {
    if (m.t === "auth") {
      if (a.ok) return;
      if (m.key) {
        if (KEY.test(String(m.key)) && this.keys.includes(await sha(String(m.key)))) return this.letIn(ws, a, String(m.key));
        return this.send(ws, { t: "no", e: "key" });
      }
      const r = await this.tryCode(a.ip, String(m.code || ""));
      if (!r.ok) return this.send(ws, { t: "no", e: r.e, wait: r.wait || 0 });
      const key = rnd(24);
      this.keys = [...this.keys, await sha(key)].slice(-KEYS_MAX);
      await this.ctx.storage.put("keys", this.keys);
      return this.letIn(ws, a, key);
    }
    if (!a.ok) return;
    if (m.t === "a") { const n = this.sent.get(ws); if (n && n.n) n.n--; return; }
    if (m.t === "watch") {
      ws.serializeAttachment({ ...a, watch: m.on ? 1 : 0 });
      this.sent.delete(ws);
      this.tellDev();
      if (m.on) this.send(ws, { t: "dev", ...this.info() });
      return;
    }
    if (m.t === "set") {
      const d = this.dev(), s = { t: "set" };
      if ("res" in m) s.res = num(m.res, 0, 3, 1);
      if ("q" in m) s.q = num(m.q, 0, 2, 1);
      if ("flip" in m) s.flip = m.flip ? 1 : 0;
      if ("mirror" in m) s.mirror = m.mirror ? 1 : 0;
      if ("night" in m) s.night = num(m.night, 0, 2, 0);
      if ("ev" in m) s.ev = num(m.ev, -2, 2, 0);
      if (d) this.send(d, s);
      return;
    }
    if (m.t === "full") { const d = this.dev(); if (d) this.send(d, { t: "full" }); return; }
    if (m.t === "out") {
      this.keys = this.keys.filter((k) => k !== a.kh);
      await this.ctx.storage.put("keys", this.keys);
      try { ws.close(1000, "signed out"); } catch (e) {}
      this.gone(ws, a);
    }
  }
  async letIn(ws, a, key) {
    ws.serializeAttachment({ ...a, ok: 1, kh: await sha(key) });
    this.send(ws, { t: "in", key });
    this.send(ws, { t: "dev", ...this.info() });
    if (!(await this.ctx.storage.getAlarm())) await this.ctx.storage.setAlarm(Date.now() + 30000);
  }
  // while a page is open: notice a board that went away without a word
  async alarm() {
    if (!this.pages().length) return;
    const d = this.dev();
    if (d && !this.alive(d)) { this.last = this.att(d).st; this.tellPages(); }
    await this.ctx.storage.setAlarm(Date.now() + 30000);
  }

  gone(ws, a) {
    if (a.role === "dev") {
      if (a.ok) { this.last = a.st; ws.serializeAttachment({ ...a, ok: 0 }); this.tellPages(); }
    } else {
      this.sent.delete(ws);
      ws.serializeAttachment({ ...a, ok: 0, watch: 0 });
      if (a.watch) this.tellDev();
    }
  }
  async webSocketClose(ws) { const a = this.att(ws); try { ws.close(); } catch (e) {} this.gone(ws, a); }
  async webSocketError(ws) { await this.webSocketClose(ws); }
}
