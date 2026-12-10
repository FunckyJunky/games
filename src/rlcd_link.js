// RLCD LINK: error.blue/rlcd talks to a program on the Waveshare RLCD board over WiFi, from anywhere, through here.
// First MP3.EXE 1.2 (esp32/RlcdMp3/net.cpp): the page lists, plays, uploads and deletes the songs on its TF card.
//
//   GET /api/rlcd/link/ws?code=XXXXXX&role=dev     the board (WebSocket); code = its LINK CODE (6 of LINK_ABC)
//   GET /api/rlcd/link/ws?code=XXXXXX&role=page    a page (error.blue/rlcd; it got the code over USB, or you typed it)
//   GET /api/rlcd/link/peek?code=XXXXXX            {dev: {on, prog, ver, ip, rssi, wifi, card} | null, pages}
//   POST /api/rlcd/link/file?code=XXXXXX&name=N    a song for the board's card (the body: the MP3, at most FILE_MAX): kept
//                                                  here for a while ({id}); the board fetches it when it can (MP3.EXE 1.8)
//   GET /api/rlcd/link/file?code=XXXXXX&id=ID      the board fetches it (over its own HTTPS, no round trips per piece)
//   GET /api/rlcd/link/files?code=XXXXXX           [{id, name, size, at}] the songs waiting for the board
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
//                   {t:"fetch", id, name, size}   a song waits here: GET it (sent again with every hi until it says got)
//   dev  -> server  {t:"got", id, e}       it has it on the card (or gave up: e); the file is deleted here
// Songs waiting here are kept in this object's storage in 1 MiB pieces (fm:<id> = {id, name, size, at, n},
// fc:<id>:<i>) and deleted when the board has them, or after KEEP_MS.
import { DurableObject } from "cloudflare:workers";
import { linkCode } from "./voyage_link.js";

const CMD_MAX = 380, OUT_MAX = 800000, PIECE_MAX = 270000, REQ_MS = 60000, REQ_OPEN = 6;
const FILE_MAX = 300 * 1024 * 1024, WAIT_MAX = 1024 * 1024 * 1024, CHUNK = 1024 * 1024, KEEP_MS = 3 * 86400000;
// a song's name on the card: plain letters (as the board takes them), .mp3
export function fileName(n) {
  let b = String(n || "").replace(/\.[^.]*$/, "").normalize("NFD").replace(/[\u0300-\u036f]/g, "");
  b = b.replace(/[^A-Za-z0-9 \-_.()&',!]/g, "_").replace(/_+/g, "_").replace(/\s+/g, " ").trim().slice(0, 80);
  return (b || "SONG") + ".mp3";
}

const json = (d, s = 200) => new Response(JSON.stringify(d), { status: s, headers: { "Content-Type": "application/json", "Cache-Control": "no-store" } });

export async function handleRlcdLink(request, env, url) {
  const code = linkCode(url.searchParams.get("code"));
  if (!code) return json({ error: "code: 6 letters and digits" }, 400);
  if (url.pathname === "/api/rlcd/link/ws") {
    if (request.headers.get("Upgrade") !== "websocket") return json({ error: "WebSocket only" }, 426);
    const role = url.searchParams.get("role") || "";
    if (role !== "dev" && role !== "page") return json({ error: "role: dev or page" }, 400);
  } else if (url.pathname === "/api/rlcd/link/file") {
    if (request.method !== "POST" && request.method !== "GET") return json({ error: "POST or GET" }, 405);
  } else if (url.pathname !== "/api/rlcd/link/peek" && url.pathname !== "/api/rlcd/link/files") return json({ error: "not found" }, 404);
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

  // ---- songs waiting here for the board
  async files() { return [...(await this.ctx.storage.list({ prefix: "fm:" })).values()].sort((a, b) => a.at - b.at); }
  offer(ws, f) { this.send(ws, { t: "fetch", id: f.id, name: f.name, size: f.size }); }
  async dropFile(id) {
    const f = await this.ctx.storage.get("fm:" + id);
    if (!f) return null;
    const keys = ["fm:" + id];
    for (let i = 0; i < f.n; i++) keys.push("fc:" + id + ":" + i);
    for (let i = 0; i < keys.length; i += 100) await this.ctx.storage.delete(keys.slice(i, i + 100));
    return f;
  }
  async alarm() {                                // the old ones go
    const now = Date.now();
    for (const f of await this.files()) if (now - f.at > KEEP_MS) await this.dropFile(f.id);
    if ((await this.files()).length) await this.ctx.storage.setAlarm(Date.now() + 6 * 3600000);
  }
  async putFile(request, url) {
    const size = Number(request.headers.get("Content-Length") || 0);
    if (!size || size > FILE_MAX) return json({ error: size ? "too big (300 MB at most)" : "no Content-Length" }, size ? 413 : 411);
    const waiting = (await this.files()).reduce((n, f) => n + f.size, 0);
    if (waiting + size > WAIT_MAX) return json({ error: "too many songs waiting for the board: let it fetch them first" }, 507);
    const id = crypto.getRandomValues(new Uint32Array(1))[0] || 1;
    const name = fileName(url.searchParams.get("name"));
    const rd = request.body.getReader();
    let buf = new Uint8Array(CHUNK), at = 0, n = 0, got = 0;
    for (;;) {
      const { value, done } = await rd.read();
      if (done) break;
      let v = value, o = 0;
      got += v.length;
      if (got > size) break;
      while (o < v.length) {
        const k = Math.min(CHUNK - at, v.length - o);
        buf.set(v.subarray(o, o + k), at); at += k; o += k;
        if (at === CHUNK) { await this.ctx.storage.put("fc:" + id + ":" + n++, buf); buf = new Uint8Array(CHUNK); at = 0; }
      }
    }
    if (got !== size) {                          // not all of it came: throw the pieces away
      for (let i = 0; i < n; i++) await this.ctx.storage.delete("fc:" + id + ":" + i);
      return json({ error: "the upload broke off" }, 400);
    }
    if (at) await this.ctx.storage.put("fc:" + id + ":" + n++, buf.slice(0, at));
    const f = { id, name, size, at: Date.now(), n };
    await this.ctx.storage.put("fm:" + id, f);
    if (!(await this.ctx.storage.getAlarm())) await this.ctx.storage.setAlarm(Date.now() + 6 * 3600000);
    const dev = this.devs()[0];
    if (dev && this.devInfo().on) this.offer(dev, f);
    const out = JSON.stringify({ t: "up", u: id, o: 0, d: 0, e: "", s: "here" });
    for (const p of this.pages()) this.send(p, out);
    return json({ id, name, size, board: this.devInfo().on });
  }
  async getFile(url) {
    const id = Number(url.searchParams.get("id")) >>> 0;
    const f = await this.ctx.storage.get("fm:" + id);
    if (!f) return json({ error: "no such song (fetched already, or too old)" }, 404);
    const fl = new FixedLengthStream(f.size);
    (async () => {
      const w = fl.writable.getWriter();
      try {
        for (let i = 0; i < f.n; i++) {
          const c = await this.ctx.storage.get("fc:" + id + ":" + i);
          if (!c) throw new Error("piece missing");
          await w.write(c instanceof Uint8Array ? c : new Uint8Array(c));
        }
        await w.close();
      } catch (e) { try { await w.abort(e); } catch (_) {} }
    })();
    return new Response(fl.readable, { headers: { "Content-Type": "audio/mpeg", "Content-Length": String(f.size), "Cache-Control": "no-store" } });
  }

  async fetch(request) {
    const url = new URL(request.url);
    if (url.pathname === "/api/rlcd/link/file") return request.method === "POST" ? this.putFile(request, url) : this.getFile(url);
    if (url.pathname === "/api/rlcd/link/files") return json((await this.files()).map(({ id, name, size, at }) => ({ id, name, size, at })));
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

  async fromDev(ws, a, msg) {
    if (typeof msg !== "string") return;
    let m;
    try { m = JSON.parse(msg); } catch (e) { return; }
    if (!m || typeof m !== "object") return;
    const s = (v, n) => String(v == null ? "" : v).slice(0, n);
    if (m.t === "hi") {
      ws.serializeAttachment({ ...a, hi: 1, prog: s(m.prog, 16), ver: s(m.ver, 16), hw: s(m.hw, 24), ip: s(m.ip, 20), rssi: Number(m.rssi) || 0, wifi: s(m.wifi, 40), card: s(m.card, 32) });
      this.tellPages();
      this.tellDev();
      for (const f of await this.files()) this.offer(ws, f);    // songs waiting for it
      return;
    }
    if (m.t === "got") {                         // it has the song on its card (or gave up): delete it here
      const f = await this.dropFile(Number(m.id) >>> 0);
      const out = JSON.stringify({ t: "up", u: Number(m.id) >>> 0, o: f ? f.size : 0, d: m.e ? 0 : 1, e: s(m.e, 40) });
      for (const p of this.pages()) this.send(p, out);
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
