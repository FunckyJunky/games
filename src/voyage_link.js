// VOYAGE LINK: Leviathan Voyage's Real World page streams the ship to a screen: the map round her, where she is,
// her state. The screen is the RLCD board's VOYAGE.EXE (error.blue/rlcd), or anything that speaks this.
//
//   GET /api/voyage/link/ws?code=XXXXXX&role=dev    the screen (WebSocket). code = the link code it shows (6 of
//                                                    LINK_ABC). No cookie: the code is the key
//   GET /api/voyage/link/ws?code=XXXXXX&role=game   the game page (WebSocket, Voyage's code cookie)
//   GET /api/voyage/link/peek?code=XXXXXX           {devs, game, state, map (bytes)}: what the link holds (tests)
//
// One Durable Object per code. It keeps the newest state and map, so a screen that (re)connects has them at once.
//   game -> server   {t:"s", ...}            the ship's state, about once a second (JSON, at most STATE_MAX)
//                    binary "LVM1"...         the map round her (MAP_MAX); format at the end of this file
//   server -> game   {t:"devs", n, zoom, hw, ver, w, h}   how many screens listen (the page streams only to n > 0), the
//                                              last one's wishes: zoom (0 closest .. 3 widest), its map's size
//   dev -> server    {t:"hi", hw, ver, w, h, zoom}   after connecting;   {t:"zoom", z}   KEY on the board
//                    "ping" (text) every 30 s: "pong" comes back without waking the object
//   server -> dev    {t:"game", on}   the game page is (not) there; then each state and map as they come
//
// The map ("LVM1", little-endian): 4 magic, u16 w, u16 h, u16 seq, u16 zoom, f64 cx, f64 cy (the middle, the game's
// world metres: x east, y north), f32 mpp (metres a pixel), u32 spare, then h rows of w/8 bytes, the left pixel in the
// top bit, 1 = dark. 32 bytes of head.
import { DurableObject } from "cloudflare:workers";

export const LINK_ABC = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";   // (no 0/O, 1/I)
const STATE_MAX = 8000, MAP_MAX = 64000;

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
  } else if (url.pathname !== "/api/voyage/link/peek") return json({ error: "not found" }, 404);
  return env.VLINK.get(env.VLINK.idFromName(code)).fetch(request);
}

export class VoyageLink extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.state = null;                       // the newest state (text) and map (ArrayBuffer): in memory only
    this.map = null;
    this.ctx.setWebSocketAutoResponse(new WebSocketRequestResponsePair("ping", "pong"));
  }
  devs() { return this.ctx.getWebSockets("dev").filter((w) => w.readyState === 1); }   // (open ones: not one closing now)
  games() { return this.ctx.getWebSockets("game").filter((w) => w.readyState === 1); }
  send(ws, m) { try { ws.send(m); } catch (e) {} }
  tellGame() {
    const d = this.devs(), last = d.length ? d[d.length - 1].deserializeAttachment() || {} : {};
    const m = JSON.stringify({ t: "devs", n: d.length, zoom: last.zoom ?? 1, hw: last.hw || "", ver: last.ver || "", w: last.w || 0, h: last.h || 0 });
    for (const g of this.games()) this.send(g, m);
  }
  tellDevs() {
    const m = JSON.stringify({ t: "game", on: this.games().length > 0 ? 1 : 0 });
    for (const d of this.devs()) this.send(d, m);
  }
  async fetch(request) {
    const url = new URL(request.url);
    if (url.pathname === "/api/voyage/link/peek")
      return json({ devs: this.devs().length, game: this.games().length, state: this.state ? JSON.parse(this.state) : null, map: this.map ? this.map.byteLength : 0 });
    const role = url.searchParams.get("role");
    const pair = new WebSocketPair();
    this.ctx.acceptWebSocket(pair[1], [role]);
    pair[1].serializeAttachment({ role, zoom: 1, at: Date.now() });
    if (role === "dev") {
      this.send(pair[1], JSON.stringify({ t: "game", on: this.games().length > 0 ? 1 : 0 }));
      if (this.state) this.send(pair[1], this.state);
      if (this.map) this.send(pair[1], this.map);
      this.tellGame();
    } else {
      this.tellDevs();
      const d = this.devs(), last = d.length ? d[d.length - 1].deserializeAttachment() || {} : {};
      this.send(pair[1], JSON.stringify({ t: "devs", n: d.length, zoom: last.zoom ?? 1, hw: last.hw || "", ver: last.ver || "", w: last.w || 0, h: last.h || 0 }));
    }
    return new Response(null, { status: 101, webSocket: pair[0] });
  }
  async webSocketMessage(ws, msg) {
    const a = ws.deserializeAttachment() || {};
    if (a.role === "game") {
      if (typeof msg === "string") {
        if (msg.length > STATE_MAX) return;
        this.state = msg;
        for (const d of this.devs()) this.send(d, msg);
      } else {
        if (msg.byteLength > MAP_MAX || msg.byteLength < 32) return;
        if (new TextDecoder().decode(new Uint8Array(msg, 0, 4)) !== "LVM1") return;
        this.map = msg;
        for (const d of this.devs()) this.send(d, msg);
      }
      return;
    }
    if (typeof msg !== "string" || msg.length > 400) return;
    let m;
    try { m = JSON.parse(msg); } catch (e) { return; }
    if (m.t === "hi") {
      Object.assign(a, { hw: String(m.hw || "").slice(0, 24), ver: String(m.ver || "").slice(0, 12), w: m.w | 0, h: m.h | 0 });
      if (m.zoom != null) a.zoom = Math.max(0, Math.min(3, m.zoom | 0));
      ws.serializeAttachment(a);
      this.tellGame();
    } else if (m.t === "zoom") {
      a.zoom = Math.max(0, Math.min(3, m.z | 0));
      ws.serializeAttachment(a);
      this.tellGame();
    }
  }
  async webSocketClose(ws) {
    const a = ws.deserializeAttachment() || {};
    try { ws.close(); } catch (e) {}
    if (a.role === "dev") this.tellGame(); else this.tellDevs();
  }
  async webSocketError(ws) { await this.webSocketClose(ws); }
}
