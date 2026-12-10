// RLCD LINK: error.blue/rlcd talks to a program on the Waveshare RLCD board over WiFi, from anywhere, through here.
// First MP3.EXE 1.2 (esp32/RlcdMp3/net.cpp): the page lists, plays, uploads and deletes the songs on its TF card.
//
//   GET /api/rlcd/link/ws?code=XXXXXX&role=dev     the board (WebSocket); code = its LINK CODE (6 of LINK_ABC)
//   GET /api/rlcd/link/ws?code=XXXXXX&role=page    a page (error.blue/rlcd; it got the code over USB, or you typed it)
//   GET /api/rlcd/link/peek?code=XXXXXX            {dev: {on, prog, ver, ip, rssi, wifi, card} | null, pages}
//
// One Durable Object per code; it keeps nothing (all of it is on the board). One board per code: a new one closes the old.
//   dev  -> server  {t:"hi", prog, ver, hw, ip, rssi, wifi, card}   after connecting
//                   {t:"out", r, text}     what a page's command printed (r = this object's number for it); or {t:"out", r, e}
//                   {t:"ev", text}         news for every page ("NOW ...", "LIST CHANGED ..."; the last NOW is kept for
//                                          pages that come later)
//                   {t:"up", u, o, d, e}   a piece of an upload is on the card (o bytes so far, d 1 = all of it, e = error)
//                   "ping" (text) every 30 s: "pong" comes back without waking the object
//   page -> server  {t:"cmd", r, line}     a command line, the same as over USB (LIST 1 300, PLAY 3, DEL /MUSIC/x.mp3, ...)
//                   binary "MP3U"...       a piece of a song for the card (passed on as it is, PIECE_MAX at most):
//                                          "MP3U" u32 id, u32 offset, u32 total, u8 name length, name, data (little-endian)
//                   "ping" -> "pong"
//   server -> page  {t:"dev", on, prog, ver, ip, rssi, wifi, card}   the board came or went (and as soon as the page connects)
//                   {t:"out", r, text} / {t:"out", r, e}   the answer to its command (e: "offline", "busy", "no answer")
//                   {t:"ev", text}, {t:"up", ...}
//   server -> dev   {t:"cmd", r, line}, the pieces, {t:"pages", n} (how many pages are open: it sends news only then)
import { DurableObject } from "cloudflare:workers";
import { linkCode } from "./voyage_link.js";

const CMD_MAX = 380, OUT_MAX = 800000, PIECE_MAX = 270000, REQ_MS = 60000, REQ_OPEN = 6;

const json = (d, s = 200) => new Response(JSON.stringify(d), { status: s, headers: { "Content-Type": "application/json", "Cache-Control": "no-store" } });

export async function handleRlcdLink(request, env, url) {
  const code = linkCode(url.searchParams.get("code"));
  if (!code) return json({ error: "code: 6 letters and digits" }, 400);
  if (url.pathname === "/api/rlcd/link/ws") {
    if (request.headers.get("Upgrade") !== "websocket") return json({ error: "WebSocket only" }, 426);
    const role = url.searchParams.get("role") || "";
    if (role !== "dev" && role !== "page") return json({ error: "role: dev or page" }, 400);
  } else if (url.pathname !== "/api/rlcd/link/peek") return json({ error: "not found" }, 404);
  return env.RLINK.get(env.RLINK.idFromName(code)).fetch(request);
}

export class RlcdLink extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.reqs = new Map();                   // our number -> {ws, r, at} (a page's command on its way)
    this.n = 0;
    this.ctx.setWebSocketAutoResponse(new WebSocketRequestResponsePair("ping", "pong"));
  }
  devs() { return this.ctx.getWebSockets("dev").filter((w) => w.readyState === 1); }
  pages() { return this.ctx.getWebSockets("page").filter((w) => w.readyState === 1); }
  send(ws, m) { try { ws.send(typeof m === "string" || m instanceof ArrayBuffer || ArrayBuffer.isView(m) ? m : JSON.stringify(m)); } catch (e) {} }
  devInfo() {
    const d = this.devs()[0], a = d ? d.deserializeAttachment() || {} : null;
    if (!a || !a.hi) return { on: false };
    return { on: true, prog: a.prog || "", ver: a.ver || "", ip: a.ip || "", rssi: a.rssi || 0, wifi: a.wifi || "", card: a.card || "" };
  }
  tellPages() { const m = JSON.stringify({ t: "dev", ...this.devInfo() }); for (const p of this.pages()) this.send(p, m); }
  tellDev() { const m = JSON.stringify({ t: "pages", n: this.pages().length }); for (const d of this.devs()) this.send(d, m); }

  async fetch(request) {
    const url = new URL(request.url);
    if (url.pathname === "/api/rlcd/link/peek") {
      const d = this.devInfo();
      return json({ dev: d.on ? d : null, pages: this.pages().length });
    }
    const role = url.searchParams.get("role");
    const pair = new WebSocketPair();
    if (role === "dev") for (const old of this.ctx.getWebSockets("dev")) { try { old.close(1000, "a newer connection"); } catch (e) {} }
    this.ctx.acceptWebSocket(pair[1], [role]);
    pair[1].serializeAttachment({ role, at: Date.now() });
    if (role === "page") {
      this.send(pair[1], { t: "dev", ...this.devInfo() });
      const d = this.devs()[0], da = d ? d.deserializeAttachment() || {} : {};
      if (da.hi && da.now) this.send(pair[1], { t: "ev", text: da.now });    // what plays now
      this.tellDev();
    }
    return new Response(null, { status: 101, webSocket: pair[0] });
  }

  async webSocketMessage(ws, msg) {
    const a = ws.deserializeAttachment() || {};
    if (a.role === "dev") return this.fromDev(ws, a, msg);
    return this.fromPage(ws, msg);
  }

  fromDev(ws, a, msg) {
    if (typeof msg !== "string") return;
    let m;
    try { m = JSON.parse(msg); } catch (e) { return; }
    if (!m || typeof m !== "object") return;
    const s = (v, n) => String(v == null ? "" : v).slice(0, n);
    if (m.t === "hi") {
      ws.serializeAttachment({ ...a, hi: 1, prog: s(m.prog, 16), ver: s(m.ver, 16), hw: s(m.hw, 24), ip: s(m.ip, 20), rssi: Number(m.rssi) || 0, wifi: s(m.wifi, 40), card: s(m.card, 32) });
      this.tellPages();
      this.tellDev();
      return;
    }
    if (m.t === "out") {
      const q = this.reqs.get(Number(m.r));
      if (!q) return;
      this.reqs.delete(Number(m.r));
      if (m.e) return this.send(q.ws, { t: "out", r: q.r, e: s(m.e, 60) });
      const text = typeof m.text === "string" ? m.text : "";
      if (text.length > OUT_MAX) return this.send(q.ws, { t: "out", r: q.r, e: "too much" });
      return this.send(q.ws, { t: "out", r: q.r, text });
    }
    if (m.t === "ev") {
      if (typeof m.text !== "string" || m.text.length > 4000) return;
      if (/^NOW /.test(m.text) && m.text.length < 1000) ws.serializeAttachment({ ...a, now: m.text });   // (for pages that come later)
      const out = JSON.stringify({ t: "ev", text: m.text });
      for (const p of this.pages()) this.send(p, out);
      return;
    }
    if (m.t === "up") {
      const out = JSON.stringify({ t: "up", u: Number(m.u) >>> 0, o: Number(m.o) >>> 0, d: m.d ? 1 : 0, e: s(m.e, 40) });
      for (const p of this.pages()) this.send(p, out);
    }
  }

  fromPage(ws, msg) {
    const dev = this.devs()[0], on = this.devInfo().on;
    if (typeof msg !== "string") {                 // a piece of an upload
      const u8 = new Uint8Array(msg);
      const u = u8.length >= 8 ? new DataView(u8.buffer, u8.byteOffset, u8.byteLength).getUint32(4, true) : 0;
      const magic = u8.length >= 4 ? String.fromCharCode(u8[0], u8[1], u8[2], u8[3]) : "";
      const no = (e) => this.send(ws, { t: "up", u, o: 0, d: 0, e });
      if (magic !== "MP3U" || u8.length < 17) return no("NOT A PIECE");
      if (u8.length > PIECE_MAX) return no("PIECE TOO BIG");
      if (!dev || !on) return no("THE BOARD IS OFFLINE");
      return this.send(dev, u8);
    }
    let m;
    try { m = JSON.parse(msg); } catch (e) { return; }
    if (!m || m.t !== "cmd") return;
    const r = Number(m.r) >>> 0, now = Date.now();
    const no = (e) => this.send(ws, { t: "out", r, e });
    const line = typeof m.line === "string" ? m.line.replace(/[\r\n]+/g, " ") : "";
    if (!line || line.length > CMD_MAX) return no("bad line");
    if (!dev || !on) return no("offline");
    let mine = 0;
    for (const [k, q] of this.reqs) { if (now - q.at > REQ_MS) this.reqs.delete(k); else if (q.ws === ws) mine++; }
    if (mine >= REQ_OPEN) return no("busy");
    const n = ++this.n;
    this.reqs.set(n, { ws, r, at: now });
    this.send(dev, { t: "cmd", r: n, line });
  }

  async webSocketClose(ws) {
    const a = ws.deserializeAttachment() || {};
    try { ws.close(); } catch (e) {}
    if (a.role === "dev") {
      for (const [k, q] of this.reqs) { this.send(q.ws, { t: "out", r: q.r, e: "offline" }); this.reqs.delete(k); }
      this.tellPages();
    } else {
      for (const [k, q] of this.reqs) if (q.ws === ws) this.reqs.delete(k);
      this.tellDev();
    }
  }
  async webSocketError(ws) { await this.webSocketClose(ws); }
}
