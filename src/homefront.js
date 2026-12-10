// HOME FRONT: screens at home (an ESP32-S3 board, or any browser at error.blue/thuisfront/dev) that show
// one web app, controlled from a phone at error.blue/thuisfront.
//
//   GET  /thuisfront/dev/ws?id=HF-XXXXXX&...   a device (WebSocket). Also at /api/hf/dev/ws.
//   GET  /api/hf/ws?id=HF-XXXXXX&home=CODE     a controller for one device (WebSocket)
//        ...&lite=1&who=LOG-CUBE                 a small one (a LOG-CUBE feeding the LED MATRIX's fire): it gets no
//                                                photo and no state, only {t:"dev"}, the password answers and {t:"res"};
//                                                the phones see how many are there (dev.cubes). One without the key for
//                                                a password-protected device waits (dev.cubeAsks): a phone that is in
//                                                lets it in with {t:"cubein"} (it gets a key), or it sends {t:"auth", pw}
//   GET  /api/hf/list?home=CODE                the devices with that home code ("" = no code)
//   POST /api/hf/forget {id, home, key}        take an offline device off the list
//
// A device can have a password. Then a controller gets nothing (no state, no photo) and can change nothing
// until it sends {t:"auth", key} with a key it got before, or {t:"auth", pw} with the password.
//
// Everything lives in one Durable Object ("main"). Protocol (all numbers little-endian):
//   device -> server   {t:"hi", id, name, kind, ver, wifi, ip, rssi, home, tb, rev, hw}   once, after connecting
//                      (hw = which board: "s3-lcd-1.47" or none = the ESP32-S3 1.47", "c6-amoled-1.8" = the ESP32-C6
//                      AMOLED with touch, "s3-rlcd-4.2" = the ESP32-S3 4.2" RLCD (black and white); each gets only its own
//                      firmware over WiFi)
//                      {t:"ping", rssi, fps, heap, minheap (bytes free now / lowest), psram (KB free), anim (frames playing), lt (its HH:MM), tz (its TZ)}   every 15 s
//                      {t:"got", s}                                                 a video frame is on screen
//                      {t:"mp3r", r, j}   MP3: the answer to a phone's {t:"mp3"} (j: list page / ok, and what plays)
//                      {t:"mp3now", j}    MP3: what plays now {i, n, ti, ar, al, el, du, pl, pa, v, c, lc, tt, fr, kb}
//                      {t:"mp3up", u, o, d, e}   MP3: a piece of an upload is on the card (o bytes so far, d = done, e = error)
//                      {t:"alarm", st, i, n}   ALARM: st "ring" / "test" / "snooze" / "stop" / "done" (a "once" alarm
//                                           rang: it is turned off here), i = which alarm, n = snoozes so far
//                      {t:"res", r, s, j}   the answer to a page's request (an LED MATRIX: hi has mx:1): status, JSON
//                      {t:"chat", text}     typed on the screen itself (COMM CHAT, the AMOLED's keyboard, a browser screen)
//                      {t:"mode", m}        the AMOLED's side buttons: m "chat" = COMM CHAT, "back" = COMM's photo or
//                                           text from before CHAT (comm.prev)
//   server -> device   {t:"state", state}                                           whenever it changes
//                      {t:"ota", ver, url, size, md5}   new firmware: get it over WiFi (boards that said ota:1)
//                      {t:"req", r, p}   one of its own pages asks (GET p, e.g. "/fs" or "/fx?poke=1"; LED MATRIX)
//                      {t:"chatlog", list}  the newest CHAT_DEV messages, after the state;  {t:"chat", m}  a new one
//                                           m = {i (number), f (who: a phone's name or the screen's), s (1 = typed on
//                                           the screen), x (the text: ASCII and Cyrillic, max CHAT_LEN), t (ms)}
//                      binary "HFT1..."  the text picture (sent before the state that names it)
//                      binary "HFP1..."  the photo (a JPEG, sent before the state that names it)
//                      binary "HFA1..."  or an animated photo (a GIF made into JPEG frames), in its place
//                      binary "HFS1..."  the alarm's own sound (only to boards with a speaker: hi has spk:1; hi's sb = the
//                                        one it has), sent before the state that names it (clock.snd)
//                      {t:"alarm", a, i}   a phone pressed STOP / SNOOZE / TEST (a = "stop", "snooze", "test")
//                      {t:"mp3", r, a, ...}   MP3 (boards whose hi has mp3:1, the RLCD): a = list (o, n), play (i or p), toggle,
//                                          pause, resume, next, prev, seek (f 0-1), del (p), rescan, now
//                      binary "HFM1..."  MP3: a piece of a song from a phone, for its SD card (see the phone's upload)
//                      binary "HFV1..." / "HFV2..."  one video frame (only after the last one was "got")
//   controller -> server  {t:"auth", key} or {t:"auth", pw}  first, always (ignored when there is no password)
//                         {t:"setpw", pw, old}  set / change / remove ("") the password    {t:"nopw"}  "no password, thanks"
//                         {t:"set", p:{...}}  change the state     {t:"name", name}  rename the device
//                         {t:"cubein"}  let the waiting LOG-CUBE(s) in (an LED MATRIX with a password)
//                         {t:"chat", text, from}  a chat message (from = the phone's name)   {t:"chatclear"}  empty the chat
//                         {t:"push", on, sub}  this phone wants (on 1, sub = its Web Push subscription) or no longer
//                                          wants (on 0) a notification when the screen writes in the CHAT; -> {t:"push", on}
//                         {t:"req", r, p}  the LED MATRIX's own pages (FIREPLACE, MUSIC STUDIO, GAMES & ART at
//                                          /thuisfront/matrix) ask the matrix; answered with {t:"res", r, s, j}
//                         binary "HFT1..."    new text picture     binary "HFP1..." / "HFA1..."  new photo / animation
//                         binary "HFS1..."    the alarm's own sound (a song or a sound from the phone)
//                         {t:"alarm", a, i}   ALARM: stop / snooze the ringing one, or "test" alarm i on the screen
//                         {t:"mp3", r, a, ...}   MP3: to the screen (answered with {t:"mp3r", r, j})
//                         binary "HFM1..."  MP3: "HFM1" u32 upload id, u32 offset, u32 total, u8 name length, name, data
//                                          (up to MP3_PIECE bytes; the next one after {t:"mp3up"} said o)
//                         binary "HFV1..." / "HFV2..."  video frame
//   server -> controller  {t:"state", state, dev}   {t:"dev", dev}   {t:"got", s}   {t:"err", msg}   {t:"res", r, s, j}
//                         {t:"cube", a, s, d, on}   a LOG-CUBE blew / poked / struck a match / threw wood (see cubeTell)
//                         {t:"chatlog", list} (all CHAT_KEEP, when it may see the screen)   {t:"chat", m}
//                         {t:"authok", key}   {t:"locked", dev}   {t:"authfail", wait}   {t:"pwset", key}   {t:"pwfail", msg, wait}
//
// HFT1 (text): "HFT1" u16 w, u16 h, i16 x, i16 y, u16 n, u16 flags, n x (u16 x,y,w,h) letter boxes,
//   then the w*h picture (levels 0-15) run-length coded: byte b, level b&15, count (b>>4)+1,
//   or when b>>4 == 15: count 16 + next byte.
// HFV1 (video, grey for the DOS filters): "HFV1" u16 w, u16 h, u32 seq, then w*h 4-bit levels, two per byte,
//   high nibble first.  HFV2 (video in colour): "HFV2" u16 w, u16 h, u32 seq, then a JPEG.
// HFP1 (photo): "HFP1" then a JPEG (320x172, colour; the screen applies the filter itself).
// HFA1 (animated photo, from a GIF): "HFA1" u16 n (1-64), u16 0, n x (u16 delay ms, u32 bytes), then the n JPEGs.
// HFS1 (alarm sound): "HFS1" u16 rate (16000), u8 codec (1 = IMA ADPCM), u8 name length, u32 samples, i16 first
//   predictor, u8 first step index, u8 0, the name (UTF-8), then 4-bit IMA ADPCM, low nibble first (max SOUND_MAX).

import { DurableObject } from "cloudflare:workers";

// an HFA1 whose frame table adds up (1-64 frames, each a JPEG)
function animOk(u8) {
  if (u8.length < 14) return false;
  const dv = new DataView(u8.buffer, u8.byteOffset, u8.byteLength), n = dv.getUint16(4, true);
  if (n < 1 || n > 64) return false;
  let o = 8 + 6 * n;
  for (let i = 0; i < n; i++) {
    const len = dv.getUint32(10 + 6 * i, true);
    if (len < 100 || o + len > u8.length || u8[o] !== 0xff || u8[o + 1] !== 0xd8) return false;
    o += len;
  }
  return o === u8.length;
}
import { FIRMWARE } from "./hf_firmware.js";
// Web Push (src/index.js hands its sender over: the same VAPID keys as TUSA and FUNDA EYE)
let PUSH = null;
export function setHfPush(p) { PUSH = p; }
const PUSH_MAX = 20;               // phones that get a screen's chat notifications
import { FIRMWARE_C6 } from "./hf_firmware_c6.js";
import { FIRMWARE_RLCD } from "./hf_firmware_rlcd.js";

// the firmware for this board (null = none from here): the S3 1.47" (no hw: older firmware) or the C6 AMOLED
const HW_RE = /^[a-z0-9.-]{1,24}$/;
function fwFor(d) {
  if (!d || d.kind !== "esp") return null;
  if (!d.hw || d.hw === "s3-lcd-1.47") return FIRMWARE;
  if (d.hw === "c6-amoled-1.8") return FIRMWARE_C6;
  if (d.hw === "s3-rlcd-4.2") return FIRMWARE_RLCD;
  return null;
}
// each board's screen (its specs): the panel, and the picture Home Front draws on it, w x h (LCD_W x LCD_H in the
// firmware: the S3's LCD as it is, the C6 AMOLED's 448x368 at 2x). A screen says its size in "hi" (firmware 1.17 and
// later, browser screens); before that every screen drew 320x172. The phone makes text, photos and video that size.
const SPECS = {
  "s3-lcd-1.47": { panel: '1.47" LCD 320x172', w: 320, h: 172 },
  "c6-amoled-1.8": { panel: '1.8" AMOLED 448x368', w: 224, h: 184 },
  "s3-rlcd-4.2": { panel: '4.2" RLCD 400x300 B/W', w: 400, h: 300, mono: 1 },   // reflective, black and white: it dithers
};
const SIZE_OK = (v) => (v ? int(v, 64, 640, 0) : 0);
function screenOf(d) {
  const spec = SPECS[d.hw] || {};
  return { w: d.w && d.h ? d.w : 320, h: d.w && d.h ? d.h : 172, panel: d.kind === "web" ? "BROWSER" : spec.panel || '1.47" LCD 320x172', mono: spec.mono ? 1 : 0 };
}

// "1.10" > "1.9": compare version numbers part by part
function newer(a, b) {
  const x = String(a || "").split(".").map(Number), y = String(b || "").split(".").map(Number);
  for (let i = 0; i < Math.max(x.length, y.length); i++) { const d = (x[i] || 0) - (y[i] || 0); if (d) return d > 0; }
  return false;
}

const ID_RE = /^(HF|WEB)-[A-F0-9]{4,12}$/;
const HOME_RE = /^[A-Z0-9]{0,12}$/;
const TEXT_MAX = 1000000;          // bytes of one HFT1
const FRAME_MAX = 120000;          // bytes of one video frame (HFV1 320x172 is 27532, HFV2 is a JPEG)
const PHOTO_MAX = 500000;          // bytes of one HFP1
const ANIM_MAX = 1000000;          // bytes of one HFA1 (the board keeps it in its memory)
const SOUND_MAX = 1000000;         // bytes of one HFS1 (2 minutes at 16 kHz; a WebSocket message stays under 1 MiB)
const ALARMS_MAX = 4;
const MP3_PIECE = 262144;          // bytes of one HFM1 (a piece of an uploaded song; the phone sends 160 KB)
const MP3_ACTS = ["list", "play", "toggle", "pause", "resume", "next", "prev", "seek", "del", "rescan", "now"];
const ALARM_SOUNDS = [0, 1, 2, 3, 4, 5, 9, 10];   // BEEP, CHIME, RISING, DIGITAL, BIRDS, MARIMBA, 9 = the uploaded one, 10 = the SD card song (amp)
const CHUNK = 100000;              // HFT1 is stored in pieces this big
const ONLINE_MS = 45000;           // no ping for this long = offline
const FLOW_MS = 1500;              // a frame the device never "got" is given up after this
const PW_ITER = 10000;             // PBKDF2 rounds for device passwords
const KEYS_MAX = 30;               // browsers that know the password, per device
const REQ_RE = /^\/[a-z]{1,6}(\?[A-Za-z0-9_.~%&=+-]{0,200})?$/;   // an LED MATRIX page's request (its matrix3d.local path)
const REQ_OPEN = 8;                // a phone's requests on their way at once, at most
const REQ_MS = 10000;              // an unanswered request is given up after this
const REQ_MAX = 8000;              // bytes of one answer

const APPS = ["", "comm", "clock", "eta", "fox", "mp3"];
const TZ_RE = /^[A-Za-z0-9_+\-\/]{1,40}$/;                     // an IANA time zone, for browsers
const PTZ_RE = /^[A-Z]{3}[-+]?\d{1,2}(:\d\d)?([A-Z]{3}([-+]?\d{1,2}(:\d\d)?)?(,M\d{1,2}\.\d\.\d(\/\d{1,2}(:\d\d)?)?){2})?$/;   // the same as a POSIX TZ, for the board
const MODES = ["text", "video", "both", "photo", "chat"];
const CHAT_LEN = 160;              // letters in one chat message
const CHAT_KEEP = 60;              // messages kept per screen (phones get them all)
const CHAT_DEV = 14;               // ... the screen gets the newest this many (its memory is small)
const ANIMS = ["static", "scroll", "rise", "type", "blink", "wave", "glitch", "pulse"];
const STYLES = ["plain", "shadow", "outline", "bold"];

function json(data, status = 200) {
  return new Response(JSON.stringify(data), {
    status,
    headers: { "Content-Type": "application/json; charset=utf-8", "Cache-Control": "no-store", "Access-Control-Allow-Origin": "*" },
  });
}
const int = (v, lo, hi, d) => { const n = Math.round(Number(v)); return Number.isFinite(n) ? Math.max(lo, Math.min(hi, n)) : d; };
const pick = (v, list, d) => (list.includes(v) ? v : d);
const str = (v, max) => String(v == null ? "" : v).slice(0, max);
function cleanName(v) {
  return String(v || "").replace(/[\u0000-\u001f<>"\\]/g, "").trim().slice(0, 20).toUpperCase();
}
const b64 = (u8) => { let s = ""; for (const c of u8) s += String.fromCharCode(c); return btoa(s); };
const unb64 = (s) => Uint8Array.from(atob(s), (c) => c.charCodeAt(0));
const enc = (s) => new TextEncoder().encode(s);
async function pwHash(pw, salt) {
  const k = await crypto.subtle.importKey("raw", enc(pw), "PBKDF2", false, ["deriveBits"]);
  return b64(new Uint8Array(await crypto.subtle.deriveBits({ name: "PBKDF2", hash: "SHA-256", salt, iterations: PW_ITER }, k, 256)));
}
const sha = async (s) => b64(new Uint8Array(await crypto.subtle.digest("SHA-256", enc(s))));
const cleanPw = (v) => (typeof v === "string" ? v.slice(0, 64) : "");
// an ETA description: ASCII and Cyrillic (the screens have both), a few signs made plain, accents off Latin letters, max 60
function cleanEtaText(v) { return cleanScreenText(v, 60); }
function cleanScreenText(v, max) {
  let out = "";
  for (const ch of String(v == null ? "" : v).normalize("NFC")) {
    const cp = ch.codePointAt(0);
    if ((cp >= 32 && cp <= 126) || (cp >= 0x400 && cp <= 0x45f) || cp === 0x490 || cp === 0x491) out += ch;
    else if (cp === 0x2018 || cp === 0x2019 || cp === 0x2bc) out += "'";
    else if ([0xab, 0xbb, 0x201c, 0x201d, 0x201e].includes(cp)) out += '"';
    else if (cp === 0x2013 || cp === 0x2014) out += "-";
    else if (cp >= 0xc0 && cp <= 0x24f) out += ch.normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/[^\x20-\x7e]/g, "?");
    else out += "?";
  }
  return Array.from(out).slice(0, max).join("");
}
// a few emoji the screens can't draw, as the text faces they come from
const EMOJI = [[/[\u{1F600}-\u{1F607}\u{1F60A}\u{1F642}\u{263A}]/gu, ":)"], [/[\u{1F602}\u{1F923}\u{1F606}]/gu, ":D"], [/\u{1F609}/gu, ";)"],
  [/[\u{1F61B}\u{1F61C}\u{1F61D}]/gu, ":P"], [/[\u{1F622}\u{1F62D}\u{1F641}\u{2639}\u{1F61E}]/gu, ":("], [/[\u{1F618}\u{1F617}\u{1F619}\u{1F61A}]/gu, ":*"],
  [/[\u{1F62E}\u{1F632}\u{1F631}]/gu, ":O"], [/[\u{2764}\u{2665}\u{1F496}\u{1F497}\u{1F49C}\u{1F499}\u{1F49A}\u{1F49B}\u{1F9E1}\u{1F90D}\u{1F5A4}]/gu, "<3"],
  [/\u{1F44D}/gu, "(Y)"], [/\u{1F44E}/gu, "(N)"], [/[\u{FE0F}\u{200D}\u{1F3FB}-\u{1F3FF}]/gu, ""]];
// a chat message: one line of ASCII and Cyrillic (what the screens can draw), max CHAT_LEN letters, "" = nothing
function cleanChat(v) {
  let t = String(v == null ? "" : v).slice(0, CHAT_LEN * 4).replace(/[\r\n\t]+/g, " ");
  for (const [re, to] of EMOJI) t = t.replace(re, to);
  return cleanScreenText(t, CHAT_LEN).trim();
}
const cleanHome = (v) => { const h = String(v || "").toUpperCase().replace(/[^A-Z0-9]/g, "").slice(0, 12); return HOME_RE.test(h) ? h : ""; };

export function defaultState() {
  return {
    rev: 1, app: "", screen: 1, bright: 80, scan: 0, fx: 1,      // fx 0 = all effects off (no animation, scanlines, glitches)
    comm: {
      mode: "text", tb: "", pb: "", anim: "static", speed: 5, tpal: 0, vpal: 0, bg: 0, motion: 0, msens: 5, mtime: 60,
      ppal: 4, pfit: "fill", pbri: 0, pcon: 0, ppx: 0, ppy: 0, pzm: 100,
      text: "", font: "vt323", size: 0, align: "c", valign: "m", style: "plain", caps: 0,
      vq: "hi", look: "smooth", vbri: 0, vcon: 0, mirror: 1, fps: 12,
      csize: 1, cskin: 1,          // CHAT: the 8x8 letters at 1x or 2x; skin 0 = DOS, 1 = PAPER (a notebook, a pen)
      tsz: "",                     // the screen size the text picture was made for ("224x184"): the phone makes it again if it changed
    },
    // CLOCK: the time in big dot-matrix digits. sec 0 = no seconds, 1 = a row of 60 dots, 2 = HH:MM:SS
    // ALARM: up to 4 alarms {on, t (minutes after midnight), d (days: bit 0 = Sunday .. 6; 0 = once), lb (label), s (sound),
    // v (volume 10-100), f (fade in, s), z (snooze, min), skip (YYYYMMDD it doesn't ring), k (changes, set here)};
    // alstop: stops by itself after minutes; alzmax: snoozes at most (10 = no limit); alsleep: the clock shows the sleep
    // left; algoal: sleep goal in half hours; snd / sndName / sndLen: the uploaded sound (HFS1); amp: the RLCD's alarm
    // song on its SD card (a path from the MP3 app's list; alarms with s 10 play it)
    clock: { pal: 0, bg: 0, h24: 1, sec: 1, date: 1, tz: "", ptz: "", motion: 0, msens: 5, mtime: 60,
      alarms: [], alstop: 10, alzmax: 3, alsleep: 1, algoal: 16, snd: "", sndName: "", sndLen: 0, amp: "" },
    // ETA: when I arrive (unix seconds from / to), a description, a progress bar; done = I'm here
    eta: { from: 0, to: 0, text: "", pal: 0, done: 0, lang: 0 },
    // FOX: a 3D fox that feels the screen move. axes: how the board's motion sensor sits behind its screen
    // ("+x+y+z" = screen right, up, out of the screen; set with SET UP on the phone), "" = not set yet
    fox: { pal: 0, axes: "", zero: [] },             // zero: CENTRE (the screen's "up" and resting gyro then), [] = none
    // MP3 (the RLCD board: its SD card and speaker): view 0 DOT MATRIX, 1 DOS, 2 CASSETTE, 3 TAPE DECK, 4 TURNTABLE;
    // volume; shuffle; repeat 0 all / 1 one / 2 off; paper = dark on light. The songs themselves: {t:"mp3"}
    mp3: { view: 2, vol: 60, shuf: 0, rep: 0, paper: 0 },
  };
}

// only known settings, with sane values
function mergeState(s, p) {
  if (!p || typeof p !== "object") return false;
  let changed = false;
  const set = (o, k, v) => { if (o[k] !== v) { o[k] = v; changed = true; } };
  if ("app" in p) set(s, "app", pick(p.app, APPS, s.app));
  if ("screen" in p) set(s, "screen", p.screen ? 1 : 0);
  if ("bright" in p) set(s, "bright", int(p.bright, 5, 100, s.bright));
  if ("scan" in p) set(s, "scan", p.scan ? 1 : 0);
  if ("fx" in p) set(s, "fx", p.fx ? 1 : 0);
  const k = p.clock, q = s.clock;
  if (k && typeof k === "object") {
    if ("pal" in k) set(q, "pal", int(k.pal, 0, 3, q.pal));
    if ("bg" in k) set(q, "bg", int(k.bg, 0, 1, q.bg));
    if ("h24" in k) set(q, "h24", k.h24 ? 1 : 0);
    if ("sec" in k) set(q, "sec", int(k.sec, 0, 2, q.sec));
    if ("date" in k) set(q, "date", k.date ? 1 : 0);
    if ("tz" in k && (k.tz === "" || TZ_RE.test(String(k.tz)))) set(q, "tz", String(k.tz));
    if ("ptz" in k && (k.ptz === "" || (String(k.ptz).length <= 60 && PTZ_RE.test(String(k.ptz))))) set(q, "ptz", String(k.ptz));
    // motion: 1 = the screen is dark until the device is moved, then on for mtime seconds; msens 1 (a shake) - 10 (a touch)
    if ("motion" in k) set(q, "motion", k.motion ? 1 : 0);
    if ("msens" in k) set(q, "msens", int(k.msens, 1, 10, q.msens ?? 5));
    if ("mtime" in k) set(q, "mtime", int(k.mtime, 5, 3600, q.mtime ?? 60));
    if (Array.isArray(k.alarms)) {
      const old = Array.isArray(q.alarms) ? q.alarms : [];
      const list = k.alarms.slice(0, ALARMS_MAX).map((a, i) => {
        a = a && typeof a === "object" ? a : {};
        const o = old[i] || {};
        const n = { on: a.on ? 1 : 0, t: int(a.t, 0, 1439, 420), d: int(a.d, 0, 127, 0), lb: cleanScreenText(a.lb, 16).toUpperCase(),
          s: ALARM_SOUNDS.includes(Number(a.s)) ? Number(a.s) : 0, v: int(a.v, 10, 100, 70), f: int(a.f, 0, 120, 30), z: int(a.z, 1, 30, 9),
          skip: /^20\d{6}$/.test(String(a.skip || "")) ? Number(a.skip) : 0 };
        const same = o && ["on", "t", "d", "lb", "s", "v", "f", "z", "skip"].every((f) => o[f] === n[f]);
        n.k = same ? o.k || 0 : (o.k || 0) + 1;      // the board: a "once" alarm that rang stays off until this changes
        return n;
      });
      if (JSON.stringify(list) !== JSON.stringify(old)) { q.alarms = list; changed = true; }
    }
    if ("alstop" in k) set(q, "alstop", int(k.alstop, 1, 60, q.alstop ?? 10));
    if ("alzmax" in k) set(q, "alzmax", int(k.alzmax, 0, 10, q.alzmax ?? 3));
    if ("alsleep" in k) set(q, "alsleep", k.alsleep ? 1 : 0);
    if ("algoal" in k) set(q, "algoal", int(k.algoal, 8, 24, q.algoal ?? 16));
    if ("snd" in k && k.snd === "") { set(q, "snd", ""); set(q, "sndName", ""); set(q, "sndLen", 0); }   // (only to remove it)
    // amp: the RLCD's alarm song, a path on its SD card (the MP3 app's list); amp_n its name for the page
    if ("amp" in k && typeof k.amp === "string" && k.amp.length <= 200 && (k.amp === "" || k.amp[0] === "/") && !/[\u0000-\u001f]/.test(k.amp)) set(q, "amp", k.amp);
  }
  const m3 = p.mp3;
  if (m3 && typeof m3 === "object") {
    s.mp3 = s.mp3 || { ...defaultState().mp3 };
    const q3 = s.mp3;
    if ("view" in m3) set(q3, "view", int(m3.view, 0, 4, q3.view));
    if ("vol" in m3) set(q3, "vol", int(m3.vol, 0, 100, q3.vol));
    if ("shuf" in m3) set(q3, "shuf", m3.shuf ? 1 : 0);
    if ("rep" in m3) set(q3, "rep", int(m3.rep, 0, 2, q3.rep));
    if ("paper" in m3) set(q3, "paper", m3.paper ? 1 : 0);
  }
  const e = p.eta, r = s.eta;
  if (e && typeof e === "object") {
    const lim = Math.floor(Date.now() / 1000) + 8 * 86400;
    if ("from" in e) set(r, "from", int(e.from, 0, lim, r.from));
    if ("to" in e) set(r, "to", int(e.to, 0, lim, r.to));
    if ("text" in e) set(r, "text", cleanEtaText(e.text));
    if ("lang" in e) set(r, "lang", int(e.lang, 0, 1, r.lang));
    if ("pal" in e) set(r, "pal", int(e.pal, 0, 3, r.pal));
    if ("done" in e) set(r, "done", e.done ? 1 : 0);
  }
  const fx = p.fox, fo = s.fox;
  if (fx && typeof fx === "object") {
    if ("pal" in fx) set(fo, "pal", int(fx.pal, 0, 3, fo.pal));
    if ("axes" in fx && (fx.axes === "" || axesOk(fx.axes))) set(fo, "axes", String(fx.axes));
    if ("zero" in fx && Array.isArray(fx.zero)) {
      const z = fx.zero.slice(0, 6).map(Number), l = z.length === 6 ? Math.hypot(z[0], z[1], z[2]) : 0;
      const ok = l > 0.5 && l < 1.5 && z.every(Number.isFinite) && Math.abs(z[3]) < 1 && Math.abs(z[4]) < 1 && Math.abs(z[5]) < 1;
      const v = ok ? [z[0] / l, z[1] / l, z[2] / l, z[3], z[4], z[5]].map((x) => Math.round(x * 1000) / 1000) : [];
      if (JSON.stringify(v) !== JSON.stringify(fo.zero || [])) { fo.zero = v; changed = true; }
    }
  }
  const c = p.comm, o = s.comm;
  if (c && typeof c === "object") {
    if ("mode" in c) {
      const nm = pick(c.mode, MODES, o.mode);
      if (nm === "chat" && o.mode !== "chat") o.prev = o.mode;               // what a screen's "back" button returns to
      set(o, "mode", nm);
    }
    if ("anim" in c) set(o, "anim", pick(c.anim, ANIMS, o.anim));
    if ("speed" in c) set(o, "speed", int(c.speed, 1, 10, o.speed));
    if ("tpal" in c) set(o, "tpal", int(c.tpal, 0, 3, o.tpal));
    if ("vpal" in c) set(o, "vpal", int(c.vpal, 0, 4, o.vpal));          // 4 = no filter, real colours
    if ("ppal" in c) set(o, "ppal", int(c.ppal, 0, 4, o.ppal));
    if ("motion" in c) set(o, "motion", c.motion ? 1 : 0);                   // COMM's own SCREEN ON: WHEN MOVED (as clock)
    if ("msens" in c) set(o, "msens", int(c.msens, 1, 10, o.msens ?? 5));
    if ("mtime" in c) set(o, "mtime", int(c.mtime, 5, 3600, o.mtime ?? 60));
    if ("pfit" in c) set(o, "pfit", pick(c.pfit, ["fill", "fit"], o.pfit));
    if ("pbri" in c) set(o, "pbri", int(c.pbri, -50, 50, o.pbri));
    if ("pcon" in c) set(o, "pcon", int(c.pcon, -50, 50, o.pcon));
    if ("ppx" in c) set(o, "ppx", int(c.ppx, -4000, 4000, o.ppx || 0));     // where the photo sits (already in its JPEG)
    if ("ppy" in c) set(o, "ppy", int(c.ppy, -4000, 4000, o.ppy || 0));
    if ("pzm" in c) set(o, "pzm", int(c.pzm, 100, 500, o.pzm || 100));
    if ("bg" in c) set(o, "bg", int(c.bg, 0, 2, o.bg));
    if ("text" in c) set(o, "text", str(c.text, 2000));
    if ("font" in c) set(o, "font", str(c.font, 24).replace(/[^a-z0-9-]/g, ""));
    if ("size" in c) set(o, "size", int(c.size, 0, 640, o.size));
    if ("align" in c) set(o, "align", pick(c.align, ["l", "c", "r"], o.align));
    if ("valign" in c) set(o, "valign", pick(c.valign, ["t", "m", "b"], o.valign));
    if ("style" in c) set(o, "style", pick(c.style, STYLES, o.style));
    if ("caps" in c) set(o, "caps", c.caps ? 1 : 0);
    if ("vq" in c) set(o, "vq", pick(c.vq, ["lo", "hi"], o.vq));
    if ("look" in c) set(o, "look", pick(c.look, ["smooth", "dither"], o.look));
    if ("vbri" in c) set(o, "vbri", int(c.vbri, -50, 50, o.vbri));
    if ("vcon" in c) set(o, "vcon", int(c.vcon, -50, 50, o.vcon));
    if ("mirror" in c) set(o, "mirror", c.mirror ? 1 : 0);
    if ("fps" in c) set(o, "fps", int(c.fps, 1, 30, o.fps));
    if ("csize" in c) set(o, "csize", int(c.csize, 1, 2, o.csize || 1));
    if ("cskin" in c) set(o, "cskin", int(c.cskin, 0, 1, o.cskin ?? 1));
    if ("tsz" in c) set(o, "tsz", /^[0-9]{2,3}x[0-9]{2,3}$/.test(String(c.tsz)) ? String(c.tsz) : "");
  }
  return changed;
}

// "+x-z+y": which sensor axis (with its sign) points to the screen's right, up and out; each axis once
function axesOk(a) {
  const m = /^([+-])([xyz])([+-])([xyz])([+-])([xyz])$/.exec(String(a));
  return !!m && new Set([m[2], m[4], m[6]]).size === 3;
}
const magic = (u8) => (u8.length >= 4 ? String.fromCharCode(u8[0], u8[1], u8[2], u8[3]) : "");

export class HomeFront extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.devs = new Map();     // id -> device record (cache of storage "dev:<id>")
    this.states = new Map();   // id -> state (cache of storage "st:<id>")
    this.chats = new Map();    // id -> chat messages (cache of storage "chat:<id>")
    this.flow = new Map();     // id -> { busy, at, pending }   video frames on their way
    this.tries = new Map();    // id -> { n, until }   wrong passwords (in memory)
    this.otaAt = new Map();    // id -> when it was last told to update (in memory)
    this.reqs = new Map();     // n -> { ws, r, id, at }   a matrix page's request on its way (in memory)
    this.reqN = 0;
  }

  // ---------- storage ----------
  async dev(id) {
    if (!this.devs.has(id)) this.devs.set(id, (await this.ctx.storage.get("dev:" + id)) || null);
    return this.devs.get(id);
  }
  async saveDev(d) { this.devs.set(d.id, d); await this.ctx.storage.put("dev:" + d.id, d); }
  async state(id) {
    if (!this.states.has(id)) {
      const s = (await this.ctx.storage.get("st:" + id)) || defaultState();
      s.comm = { ...defaultState().comm, ...(s.comm || {}) };
      s.clock = { ...defaultState().clock, ...(s.clock || {}) };
      s.eta = { ...defaultState().eta, ...(s.eta || {}) };
      s.fox = { ...defaultState().fox, ...(s.fox || {}) };
      s.mp3 = { ...defaultState().mp3, ...(s.mp3 || {}) };
      this.states.set(id, s);
    }
    return this.states.get(id);
  }
  async saveState(id, s) { this.states.set(id, s); await this.ctx.storage.put("st:" + id, s); }
  // CHAT: the messages of one screen, oldest first (in memory too)
  async chat(id) {
    if (!this.chats.has(id)) this.chats.set(id, (await this.ctx.storage.get("chat:" + id)) || []);
    return this.chats.get(id);
  }
  async chatAdd(id, from, screen, text) {
    const list = await this.chat(id), last = list[list.length - 1];
    const m = { i: last ? last.i + 1 : 1, f: cleanName(from).slice(0, 20) || (screen ? "SCREEN" : "PHONE"), s: screen ? 1 : 0, x: text, t: Date.now() };
    list.push(m);
    if (list.length > CHAT_KEEP) list.splice(0, list.length - CHAT_KEEP);
    await this.ctx.storage.put("chat:" + id, list);
    for (const ws of this.socks("dev", id)) this.send(ws, { t: "chat", m });
    this.toPhones(id, { t: "chat", m });
  }
  // a screen wrote in the CHAT: a notification on every phone that asked for one (dead ones are forgotten)
  async chatNotify(id, name, text) {
    if (!PUSH) return;
    const subs = (await this.ctx.storage.get("push:" + id)) || [];
    if (!subs.length) return;
    const msg = { title: name || id, body: text, tag: "hf-chat-" + id, url: "/thuisfront/?chat=" + encodeURIComponent(id) + "#comm=" + id };
    const dead = [];
    await Promise.all(subs.map(async (s) => {
      try { const st = await PUSH.send(this.env, s, msg); if (st === 404 || st === 410) dead.push(s.endpoint); } catch { /* try again next time */ }
    }));
    if (dead.length) await this.ctx.storage.put("push:" + id, subs.filter((s) => !dead.includes(s.endpoint)));
  }
  async chatLog(ws, id, n) { const list = await this.chat(id); this.send(ws, { t: "chatlog", list: list.slice(-n) }); }
  async loadText(id) { return this.loadBlob("tb", id); }
  async saveText(id, tb, data) { return this.saveBlob("tb", id, tb, data); }
  async loadPhoto(id) { return this.loadBlob("pb", id); }
  async savePhoto(id, pb, data) { return this.saveBlob("pb", id, pb, data); }
  // kind "tb" = text picture, "pb" = photo; stored as <kind>m:<id> (meta) + <kind>c:<id>:<n> (pieces)
  async loadBlob(kind, id) {
    const meta = await this.ctx.storage.get(kind + "m:" + id);
    if (!meta) return null;
    const keys = []; for (let i = 0; i < meta.n; i++) keys.push(kind + "c:" + id + ":" + i);
    const got = await this.ctx.storage.get(keys);
    const out = new Uint8Array(meta.size);
    let o = 0;
    for (const k of keys) { const part = got.get(k); if (!part) return null; out.set(new Uint8Array(part), o); o += part.byteLength; }
    return { tb: meta.tb, data: out };
  }
  async saveBlob(kind, id, tag, data) {
    const old = await this.ctx.storage.get(kind + "m:" + id);
    const put = {};
    let n = 0;
    for (let o = 0; o < data.length; o += CHUNK, n++) put[kind + "c:" + id + ":" + n] = data.slice(o, o + CHUNK).buffer;
    put[kind + "m:" + id] = { tb: tag, n, size: data.length };
    await this.ctx.storage.put(put);
    if (old && old.n > n) { const del = []; for (let i = n; i < old.n; i++) del.push(kind + "c:" + id + ":" + i); await this.ctx.storage.delete(del); }
  }

  // ---------- sockets ----------
  socks(role, id) { return this.ctx.getWebSockets(role + ":" + id); }
  devSock(id) {
    const list = this.socks("dev", id);
    return list.length ? list[list.length - 1] : null;      // the newest connection wins
  }
  online(id) {
    const now = Date.now();
    return this.socks("dev", id).some((ws) => { const a = ws.deserializeAttachment() || {}; return now - (a.seen || 0) < ONLINE_MS; });
  }
  send(ws, msg) { try { ws.send(typeof msg === "string" || msg instanceof ArrayBuffer || ArrayBuffer.isView(msg) ? msg : JSON.stringify(msg)); } catch { /* gone */ } }
  // controllers that may see this device (no password, or they gave it)
  ctlSocks(id) { return this.socks("ctl", id).filter((ws) => (ws.deserializeAttachment() || {}).ok); }
  toPhones(id, msg) {                          // controllers but not the LOG-CUBEs (they only feed a fire)
    const s = JSON.stringify(msg);
    for (const ws of this.ctlSocks(id)) if (!(ws.deserializeAttachment() || {}).lite) this.send(ws, s);
  }
  toCtl(id, msg) {
    const s = JSON.stringify(msg), all = msg.t !== "state";      // a lite controller (LOG-CUBE) needs no state
    for (const ws of this.ctlSocks(id)) if (all || !(ws.deserializeAttachment() || {}).lite) this.send(ws, s);
  }
  // what a LOG-CUBE just did, for the phones (the FIREPLACE page's BLOW indicator): {t:"cube", a, s, d, on}
  // a: "blow" (s 1-100 how hard, d -100..100 from where), "poke", "light" (a match), "wood" (k), "start";
  // on: the matrix is online to get it
  cubeTell(id, p, on) {
    const q = new URLSearchParams(p.split("?")[1] || ""), path = p.split("?")[0];
    let m = null;
    if (path === "/fx" && q.has("blow")) m = { a: "blow", s: int(q.get("s"), 1, 100, 75), d: int(q.get("d"), -100, 100, 0) };
    else if (path === "/fx" && q.has("poke")) m = { a: "poke" };
    else if (path === "/fx" && q.has("light")) m = { a: "light" };
    else if (path === "/fw") m = { a: "wood", k: int(q.get("w"), 0, 7, 0) };
    else if (path === "/a") m = { a: "start" };
    if (!m) return;
    const s = JSON.stringify({ t: "cube", ...m, on: on ? 1 : 0 });
    for (const o of this.ctlSocks(id)) if (!(o.deserializeAttachment() || {}).lite) this.send(o, s);
  }
  // LOG-CUBEs (lite controllers) linked to this device right now, and the ones waiting to be let in
  cubes(id) { return this.ctlSocks(id).filter((ws) => (ws.deserializeAttachment() || {}).lite).length; }
  cubesWaiting(id) { return this.socks("ctl", id).filter((ws) => { const a = ws.deserializeAttachment() || {}; return a.lite && a.wants && !a.ok; }); }
  // passwords: the device record has pw {salt, hash} and keys (SHA-256 of the keys handed out to browsers)
  async keyOk(d, key) { return !d.pw || (typeof key === "string" && key.length > 10 && key.length < 80 && (d.keys || []).includes(await sha(key))); }
  async newKey(d) {
    const k = b64(crypto.getRandomValues(new Uint8Array(24))).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "");
    d.keys = [...(d.keys || []), await sha(k)].slice(-KEYS_MAX);
    return k;
  }
  // a wrong password counts; 5 wrong ones = wait 30 s, then twice as long each time (max 15 min)
  // (tk = the counter: the device id for typing the password to get in, id + "#set" for changing it)
  waitFor(tk) { const t = this.tries.get(tk); return t && t.until > Date.now() ? Math.ceil((t.until - Date.now()) / 1000) : 0; }
  async pwOk(tk, d, pw) {
    if (await pwHash(pw, unb64(d.pw.salt)) === d.pw.hash) { this.tries.delete(tk); return true; }
    const t = this.tries.get(tk) || { n: 0, until: 0 };
    t.n++; if (t.n >= 5) t.until = Date.now() + Math.min(15 * 60000, 30000 * 2 ** (t.n - 5));
    this.tries.set(tk, t);
    return false;
  }
  async sendAll(ws, id) {                       // a controller that may see it: the photo (for its preview), then the state
    if ((ws.deserializeAttachment() || {}).lite) {     // a LOG-CUBE: only how the device is; the phones see it came
      this.send(ws, { t: "dev", dev: await this.devInfo(id) });
      return this.toCtl(id, { t: "dev", dev: await this.devInfo(id) });
    }
    const s = await this.state(id), d = await this.dev(id);
    if (s.comm.pb) { const p = await this.loadPhoto(id); if (p && p.tb === s.comm.pb) this.send(ws, p.data); }
    this.send(ws, { t: "state", state: { ...s, name: d ? d.name : "" }, dev: await this.devInfo(id) });
    await this.chatLog(ws, id, CHAT_KEEP);
  }
  async devInfo(id) {
    const d = await this.dev(id);
    if (!d) return null;
    const ws = this.devSock(id), a = ws ? ws.deserializeAttachment() || {} : {};
    const s = await this.state(id);
    return {
      id: d.id, name: d.name, kind: d.kind, ver: d.ver, wifi: d.wifi, ip: d.ip, rssi: a.rssi ?? d.rssi,
      fps: a.fps || 0, psram: a.psram || 0, heap: a.heap || 0, minheap: a.minheap || 0, anim: a.anim || 0, hw: d.hw || "", lt: a.lt || "", tzNow: a.tz || "", seen: Math.max(d.seen || 0, a.seen || 0), online: this.online(id), app: s.app, screen: s.screen, fx: s.fx === 0 ? 0 : 1,
      mode: s.comm.mode, homeSet: !!d.home, locked: !!d.pw, pwAsked: !!(d.pwAsked || d.pw),
      mp3: !!d.mp3, mp3now: a.mp3n || null,
      spk: !!d.spk, alarm: a.al && Date.now() - (a.al.at || 0) < 3 * 3600000 ? a.al : null,
      ota: !!d.ota, imu: d.kind === "esp" ? !!d.imu : null, mx: !!d.mx, cubes: d.mx ? this.cubes(id) : 0, cubeAsks: d.mx ? this.cubesWaiting(id).length : 0, touch: !!d.touch,
      ...screenOf(d),                         // w, h: the picture it draws; panel: its screen
      fwNew: fwFor(d) && newer(fwFor(d).ver, d.ver) ? fwFor(d).ver : "",
    };
  }
  async pushState(id, alsoText, alsoPhoto) {
    const s = await this.state(id), d = await this.dev(id);
    const out = { ...s, name: d ? d.name : "" };
    const t = alsoText ? await this.loadText(id) : null, p = alsoPhoto ? await this.loadPhoto(id) : null;
    for (const ws of this.socks("dev", id)) {
      if (t && t.tb === s.comm.tb) this.send(ws, t.data);
      if (p && p.tb === s.comm.pb) this.send(ws, p.data);
      this.send(ws, { t: "state", state: out });
    }
    if (p && p.tb === s.comm.pb) for (const ws of this.ctlSocks(id)) if (!(ws.deserializeAttachment() || {}).lite) this.send(ws, p.data);   // other phones see the new photo too
    this.toCtl(id, { t: "state", state: out, dev: await this.devInfo(id) });
  }

  async fetch(request) {
    const url = new URL(request.url);
    const path = url.pathname;

    if (path === "/api/hf/list") {
      const home = cleanHome(url.searchParams.get("home"));
      const all = await this.ctx.storage.list({ prefix: "dev:" });
      const out = [];
      for (const d of all.values()) {
        this.devs.set(d.id, d);
        if ((d.home || "") !== home) continue;
        out.push(await this.devInfo(d.id));
      }
      out.sort((a, b) => (b.online - a.online) || (b.seen - a.seen));
      return json({ devices: out, now: Date.now() });
    }

    if (path === "/api/hf/forget" && request.method === "POST") {
      let b = {};
      try { b = await request.json(); } catch { /* empty */ }
      const id = String(b.id || "");
      const d = ID_RE.test(id) ? await this.dev(id) : null;
      if (!d) return json({ error: "no such device" }, 404);
      if ((d.home || "") !== cleanHome(b.home)) return json({ error: "wrong home code" }, 403);
      if (!(await this.keyOk(d, b.key))) return json({ error: "it has a password: open it with the password first" }, 403);
      if (this.online(id)) return json({ error: "it is online" }, 409);
      const del = ["dev:" + id, "st:" + id, "chat:" + id, "push:" + id];
      this.chats.delete(id);
      for (const kind of ["tb", "pb", "sb"]) {
        const meta = await this.ctx.storage.get(kind + "m:" + id);
        del.push(kind + "m:" + id);
        if (meta) for (let i = 0; i < meta.n; i++) del.push(kind + "c:" + id + ":" + i);
      }
      await this.ctx.storage.delete(del);
      this.devs.delete(id); this.states.delete(id); this.tries.delete(id); this.tries.delete(id + "#set");
      return json({ ok: true });
    }

    const isDev = path === "/thuisfront/dev/ws" || path === "/api/hf/dev/ws";
    if (isDev || path === "/api/hf/ws") {
      if (request.headers.get("Upgrade") !== "websocket") return json({ error: "connect with a WebSocket" }, 426);
      const id = String(url.searchParams.get("id") || "").toUpperCase();
      if (!ID_RE.test(id)) return json({ error: "bad device id" }, 400);
      let d = null;
      if (!isDev) {
        d = await this.dev(id);
        if (!d) return json({ error: "no such device" }, 404);
        if ((d.home || "") !== cleanHome(url.searchParams.get("home"))) return json({ error: "wrong home code" }, 403);
      }
      const pair = new WebSocketPair();
      const role = isDev ? "dev" : "ctl";
      const ok = isDev || !d.pw;                // a phone for a device with a password: first {t:"auth"}
      const lite = !isDev && url.searchParams.get("lite") === "1" ? 1 : 0;   // a LOG-CUBE (see the top)
      this.ctx.acceptWebSocket(pair[1], [role + ":" + id]);
      pair[1].serializeAttachment({ role, id, seen: Date.now(), ok, lite, who: lite ? cleanName(url.searchParams.get("who")) || "LOG-CUBE" : "" });
      if (!isDev && ok) await this.sendAll(pair[1], id);
      return new Response(null, { status: 101, webSocket: pair[0] });
    }
    return json({ error: "not found" }, 404);
  }

  async webSocketMessage(ws, msg) {
    const a = ws.deserializeAttachment() || {};
    const id = a.id;
    if (!id) return;
    if (typeof msg !== "string") return a.role === "ctl" && a.ok ? this.ctlBinary(id, new Uint8Array(msg)) : undefined;
    let m;
    try { m = JSON.parse(msg); } catch { return; }
    if (!m || typeof m !== "object") return;
    if (a.role === "dev") return this.devMessage(ws, a, id, m);
    if (m.t === "auth") return this.ctlAuth(ws, a, id, m);
    if (!a.ok) return;                          // a password is needed first
    return this.ctlMessage(ws, id, m);
  }

  // ---------- a controller and the password ----------
  async ctlAuth(ws, a, id, m) {
    if (a.ok) return;
    const d = await this.dev(id);
    if (!d) return;
    const letIn = async (key) => { a.ok = true; ws.serializeAttachment(a); this.send(ws, { t: "authok", key: key || "" }); await this.sendAll(ws, id); };
    if (await this.keyOk(d, m.key)) return letIn("");
    const pw = cleanPw(m.pw);
    if (!pw) {
      if (a.lite && !a.wants) {                 // a LOG-CUBE without the key: it waits, the phones may let it in
        a.wants = 1; ws.serializeAttachment(a);
        this.toCtl(id, { t: "dev", dev: await this.devInfo(id) });
      }
      return this.send(ws, { t: "locked", dev: await this.devInfo(id) });
    }
    const wait = this.waitFor(id);
    if (wait) return this.send(ws, { t: "authfail", wait });
    if (await this.pwOk(id, d, pw)) { a.wants = 0; const key = await this.newKey(d); await this.saveDev(d); return letIn(key); }
    this.send(ws, { t: "authfail", wait: this.waitFor(id) });
  }

  // ---------- from a device ----------
  async devMessage(ws, a, id, m) {
    const now = Date.now();
    if (m.t === "hi") {
      const old = await this.dev(id);
      const d = old || { id, created: now };
      // the device's own name counts the first time, or when it was renamed on the device itself (rename: 1);
      // otherwise the name set from a phone (stored here) wins
      if (!d.name || m.rename) d.name = cleanName(m.name) || id;
      d.kind = m.kind === "web" ? "web" : "esp";
      d.ver = str(m.ver, 16); d.wifi = str(m.wifi, 32); d.ip = str(m.ip, 40); d.rssi = int(m.rssi, -120, 0, 0);
      d.home = cleanHome(m.home); d.seen = now;
      d.ota = m.ota ? 1 : 0;
      d.imu = m.imu ? 1 : 0;                    // a board with a motion sensor (CLOCK: on when moved)
      d.mx = m.mx ? 1 : 0;                      // an LED MATRIX: its own pages work through here (req / res)
      d.hw = HW_RE.test(String(m.hw || "")) ? String(m.hw) : "";   // which board (firmware updates pick by it)
      d.touch = m.touch ? 1 : 0;                // a touch screen (the C6 AMOLED)
      d.w = SIZE_OK(m.w); d.h = SIZE_OK(m.h);   // the picture it draws (0 = older firmware: 320x172), see SPECS
      d.spk = m.spk ? 1 : 0;                    // a speaker (the RLCD): it gets the alarm's own sound
      d.mp3 = m.mp3 ? 1 : 0;                    // the MP3 app (the RLCD: SD card + speaker)
      await this.saveDev(d);
      ws.serializeAttachment({ ...a, seen: now, rssi: d.rssi, fps: 0 });
      this.flow.delete(id);
      // only one device connection per id: close older ones
      for (const o of this.socks("dev", id)) if (o !== ws) { try { o.close(4000, "replaced"); } catch { /* closed */ } }
      const s = await this.state(id);
      if (s.comm.tb && m.tb !== s.comm.tb) { const t = await this.loadText(id); if (t && t.tb === s.comm.tb) this.send(ws, t.data); }
      if (s.comm.pb && m.pb !== s.comm.pb) { const p = await this.loadPhoto(id); if (p && p.tb === s.comm.pb) this.send(ws, p.data); }
      if (d.spk && s.clock.snd && m.sb !== s.clock.snd) { const b = await this.loadBlob("sb", id); if (b && b.tb === s.clock.snd) this.send(ws, b.data); }
      this.send(ws, { t: "state", state: { ...s, name: d.name } });
      await this.chatLog(ws, id, CHAT_DEV);
      if (m.ota) { const fw = fwFor(d); this.offerFirmware(id, ws, fw && m.otafail === fw.ver ? 60 * 60000 : 10 * 60000); }
      this.watchTell(id);
      this.toCtl(id, { t: "dev", dev: await this.devInfo(id) });
      return;
    }
    if (m.t === "ping") {
      const wasOn = this.online(id);
      ws.serializeAttachment({ ...a, seen: now, rssi: int(m.rssi, -120, 0, a.rssi || 0), fps: int(m.fps, 0, 99, 0), psram: int(m.psram, 0, 65535, 0), anim: int(m.anim, 0, 64, 0),
        heap: int(m.heap, 0, 99999999, 0), minheap: int(m.minheap, 0, 99999999, 0),
        lt: /^\d\d:\d\d$/.test(String(m.lt || "")) ? m.lt : "", tz: /^[A-Za-z0-9,.:\/+<>-]{0,60}$/.test(String(m.tz || "")) ? String(m.tz || "") : "" });
      const d = await this.dev(id);
      if (d && now - (d.seen || 0) > 5 * 60 * 1000) { d.seen = now; await this.saveDev(d); }   // "last seen", now and then
      if (!wasOn || this.socks("ctl", id).length) this.toCtl(id, { t: "dev", dev: await this.devInfo(id) });
      this.offerFirmware(id, ws, 10 * 60000);   // new firmware also reaches boards that stay connected (a deploy keeps them on)
      return;
    }
    if (m.t === "fox") {                         // the fox's pose (and the sensor, raw) for the phones watching it
      const p = Array.isArray(m.p) ? m.p.slice(0, 32).map((v) => (Number.isFinite(+v) ? Math.round(+v * 100) / 100 : 0)) : null;
      const r = Array.isArray(m.r) ? m.r.slice(0, 6).map((v) => (Number.isFinite(+v) ? Math.round(+v * 1000) / 1000 : 0)) : undefined;
      const u = Array.isArray(m.u) ? m.u.slice(0, 6).map((v) => (Number.isFinite(+v) ? Math.round(+v * 1000) / 1000 : 0)) : undefined;   // for CENTRE
      if (!p) return;
      const s = JSON.stringify({ t: "fox", p, r, u });
      for (const o of this.ctlSocks(id)) if ((o.deserializeAttachment() || {}).watch) this.send(o, s);
      return;
    }
    if (m.t === "res") {                         // the answer to a page's request: to the phone that asked
      const q = this.reqs.get(Number(m.r));
      if (!q || q.id !== id) return;
      this.reqs.delete(Number(m.r));
      const j = m.j && typeof m.j === "object" ? JSON.stringify(m.j) : "null";
      if (j.length > REQ_MAX) return this.send(q.ws, { t: "res", r: q.r, s: 502, j: null });
      return this.send(q.ws, `{"t":"res","r":${q.r},"s":${int(m.s, 100, 599, 500)},"j":${j}}`);
    }
    if (m.t === "mode") {                       // a side button on the screen: CHAT, or back to the photo / text
      const s = await this.state(id), c = s.comm;
      if (m.m === "chat") { if (c.mode !== "chat") c.prev = c.mode; c.mode = "chat"; }
      else if (m.m === "back") c.mode = c.prev === "photo" ? "photo" : "text";
      else return;
      s.app = "comm"; s.screen = 1; s.rev++;
      await this.saveState(id, s);
      return this.pushState(id, false, false);
    }
    if (m.t === "chat") {                       // typed on the screen itself
      const text = cleanChat(m.text), d = await this.dev(id);
      if (text && d) {
        await this.chatAdd(id, d.name || id, true, text);
        this.ctx.waitUntil(this.chatNotify(id, d.name || id, text));   // the phones that asked: a notification
      }
      return;
    }
    if (m.t === "mp3r") {                       // MP3: the answer to a phone's {t:"mp3"}: to that phone
      const q = this.reqs.get(Number(m.r));
      if (!q || q.id !== id || q.kind !== "mp3") return;
      this.reqs.delete(Number(m.r));
      if (m.j && m.j.now) { ws.serializeAttachment({ ...(ws.deserializeAttachment() || {}), mp3n: m.j.now }); }
      return this.send(q.ws, { t: "mp3r", r: q.r, j: m.j || null });
    }
    if (m.t === "mp3now") {                     // MP3: what plays, for the phones
      if (!m.j || typeof m.j !== "object") return;
      ws.serializeAttachment({ ...(ws.deserializeAttachment() || {}), mp3n: m.j });
      return this.toPhones(id, { t: "mp3now", j: m.j });
    }
    if (m.t === "mp3up") {                      // MP3: a piece of an upload is on the card
      return this.toPhones(id, { t: "mp3up", u: int(m.u, 0, 2 ** 32, 0), o: int(m.o, 0, 2 ** 32, 0), d: m.d ? 1 : 0, e: str(m.e, 40) });
    }
    if (m.t === "alarm") {                      // ALARM: it rings / snoozes / stopped; a "once" alarm that rang goes off
      const stv = pick(m.st, ["ring", "test", "snooze", "stop", "done"], "");
      if (!stv) return;
      const i = int(m.i, -1, ALARMS_MAX - 1, -1);
      if (stv === "done") {
        const s = await this.state(id), al = s.clock.alarms || [];
        if (al[i] && al[i].d === 0 && al[i].on) { al[i].on = 0; al[i].k = (al[i].k || 0) + 1; s.rev++; await this.saveState(id, s); await this.pushState(id, false, false); }
        return;
      }
      ws.serializeAttachment({ ...a, al: stv === "stop" ? null : { st: stv, i, n: int(m.n, 0, 99, 0), at: now } });
      this.toCtl(id, { t: "dev", dev: await this.devInfo(id) });
      return;
    }
    if (m.t === "got") {
      const f = this.flow.get(id);
      if (f) {
        f.busy = false;
        if (f.pending) { const p = f.pending; f.pending = null; this.sendFrame(id, p); }
      }
      this.toCtl(id, { t: "got", s: int(m.s, 0, 4294967295, 0) });
    }
  }

  // a board with older firmware that can update over WiFi: tell it where the new one is (not more often than "every" ms)
  offerFirmware(id, ws, every) {
    const d = this.devs.get(id);
    const fw = fwFor(d);
    if (!ws || !d || !fw || !fw.size || !d.ota || !newer(fw.ver, d.ver)) return false;
    const now = Date.now();
    if (now - (this.otaAt.get(id) || 0) < every) return false;
    this.otaAt.set(id, now);
    this.send(ws, { t: "ota", ver: fw.ver, url: fw.path, size: fw.size, md5: fw.md5 });
    return true;
  }

  sendFrame(id, data) {
    const ws = this.devSock(id);
    if (!ws) return false;
    const f = this.flow.get(id) || { busy: false, at: 0, pending: null };
    this.flow.set(id, f);
    const now = Date.now();
    if (f.busy && now - f.at < FLOW_MS) { f.pending = data; return true; }   // only the newest one waits
    f.busy = true; f.at = now; f.pending = null;
    this.send(ws, data);
    return true;
  }

  // ---------- from a controller ----------
  async ctlBinary(id, u8) {
    const kind = magic(u8);
    if (kind === "HFV1" || kind === "HFV2") {
      if (u8.length < 12 || u8.length > FRAME_MAX) return;
      if (!this.sendFrame(id, u8)) this.toCtl(id, { t: "err", msg: "device offline" });
      return;
    }
    if (kind === "HFT1") {
      if (u8.length < 16 || u8.length > TEXT_MAX) return this.toCtl(id, { t: "err", msg: "text too big" });
      const tb = Date.now().toString(36);
      await this.saveText(id, tb, u8);
      const s = await this.state(id);
      s.comm.tb = tb; s.rev++;
      await this.saveState(id, s);
      await this.pushState(id, true, false);
    }
    if (kind === "HFM1") {                      // MP3: a piece of a song, straight on to the screen's SD card
      const d = await this.dev(id), dws = this.devSock(id);
      const u = u8.length >= 8 ? new DataView(u8.buffer, u8.byteOffset, u8.byteLength).getUint32(4, true) : 0;
      const err = (e) => this.toPhones(id, { t: "mp3up", u, o: 0, d: 0, e });
      if (u8.length < 17 || u8.length > MP3_PIECE + 400) return err("PIECE TOO BIG");
      if (!d || !d.mp3) return err("NO MP3 PLAYER");
      if (!dws) return err("SCREEN OFFLINE");
      this.send(dws, u8);
      return;
    }
    if (kind === "HFS1") {                      // ALARM: the uploaded sound
      const dv = new DataView(u8.buffer, u8.byteOffset, u8.byteLength);
      if (u8.length < 1000 || u8.length > SOUND_MAX) return this.toCtl(id, { t: "err", msg: "sound too big" });
      const rate = dv.getUint16(4, true), codec = u8[6], nl = u8[7], samples = dv.getUint32(8, true);
      if (rate < 8000 || rate > 48000 || codec !== 1 || 16 + nl + Math.ceil(samples / 2) > u8.length) return this.toCtl(id, { t: "err", msg: "not a sound" });
      const name = cleanScreenText(new TextDecoder().decode(u8.subarray(16, 16 + nl)), 40);
      const sb = "s" + Date.now().toString(36);
      await this.saveBlob("sb", id, sb, u8);
      const s = await this.state(id);
      s.clock.snd = sb; s.clock.sndName = name; s.clock.sndLen = Math.round(samples / rate); s.rev++;
      await this.saveState(id, s);
      const d = await this.dev(id);
      if (d && d.spk) for (const ws of this.socks("dev", id)) this.send(ws, u8);
      await this.pushState(id, false, false);
      return;
    }
    if (kind === "HFP1" || kind === "HFA1") {
      if (kind === "HFP1" ? u8.length < 100 || u8.length > PHOTO_MAX : u8.length > ANIM_MAX || !animOk(u8)) return this.toCtl(id, { t: "err", msg: "photo too big" });
      const pb = "p" + Date.now().toString(36);
      await this.savePhoto(id, pb, u8);
      const s = await this.state(id);
      s.comm.pb = pb; s.rev++;
      await this.saveState(id, s);
      await this.pushState(id, false, true);
    }
  }

  async ctlMessage(ws, id, m) {
    if (m.t === "chat") {                       // COMM CHAT: a message from a phone
      if ((ws.deserializeAttachment() || {}).lite) return;
      const text = cleanChat(m.text);
      if (text && (await this.dev(id))) await this.chatAdd(id, m.from, false, text);
      return;
    }
    if (m.t === "push") {                       // CHAT notifications for this phone (see the top)
      if ((ws.deserializeAttachment() || {}).lite) return;
      const sub = m.sub || {}, keys = sub.keys || {}, endpoint = String(sub.endpoint || m.endpoint || "");
      if (!PUSH || !PUSH.ok(endpoint, this.env.PUSH_LOCAL_TEST === "1")) return this.send(ws, { t: "push", on: 0, err: "not a push address" });
      let subs = ((await this.ctx.storage.get("push:" + id)) || []).filter((s) => s.endpoint !== endpoint);
      if (m.on) {
        if (!/^[A-Za-z0-9_-]{80,100}$/.test(keys.p256dh || "") || !/^[A-Za-z0-9_-]{16,32}$/.test(keys.auth || "")) return this.send(ws, { t: "push", on: 0, err: "bad keys" });
        subs = [...subs, { endpoint, p256dh: keys.p256dh, auth: keys.auth, at: Date.now() }].slice(-PUSH_MAX);
      }
      await this.ctx.storage.put("push:" + id, subs);
      this.send(ws, { t: "push", on: m.on ? 1 : 0 });
      if (m.on) {                               // the first one at once, so you see it works
        const d = await this.dev(id), name = (d && d.name) || id;
        try { await PUSH.send(this.env, { endpoint, p256dh: keys.p256dh, auth: keys.auth }, { title: name, body: "Notifications are on: you get one when " + name + " writes in the chat.", tag: "hf-chat-" + id, url: "/thuisfront/?chat=" + encodeURIComponent(id) + "#comm=" + id }); } catch { /* no test then */ }
      }
      return;
    }
    if (m.t === "chatclear") {
      if ((ws.deserializeAttachment() || {}).lite) return;
      this.chats.set(id, []); await this.ctx.storage.delete("chat:" + id);
      for (const o of this.socks("dev", id)) this.send(o, { t: "chatlog", list: [] });
      return this.toPhones(id, { t: "chatlog", list: [] });
    }
    if (m.t === "setpw") {                      // set, change or remove ("") the password; changing needs the old one
      const d = await this.dev(id);
      if (!d) return;
      const pw = cleanPw(m.pw);
      if (pw && pw.length < 4) return this.send(ws, { t: "pwfail", msg: "at least 4 letters" });
      if (d.pw) {
        const wait = this.waitFor(id + "#set");
        if (wait) return this.send(ws, { t: "pwfail", msg: "too many tries", wait });
        if (!(await this.pwOk(id + "#set", d, cleanPw(m.old)))) return this.send(ws, { t: "pwfail", msg: "wrong password", wait: this.waitFor(id + "#set") });
      }
      d.pwAsked = true;
      let key = "";
      if (pw) {
        const salt = crypto.getRandomValues(new Uint8Array(16));
        d.pw = { salt: b64(salt), hash: await pwHash(pw, salt) };
        d.keys = [];
        key = await this.newKey(d);             // this browser stays in; every other one has to type the new password
      } else { d.pw = null; d.keys = []; }
      await this.saveDev(d);
      this.send(ws, { t: "pwset", key });
      const info = await this.devInfo(id);
      if (pw) {
        for (const o of this.socks("ctl", id)) {
          if (o === ws) continue;
          const oa = o.deserializeAttachment() || {};
          if (oa.ok) { oa.ok = false; o.serializeAttachment(oa); this.send(o, { t: "locked", dev: info }); }
        }
      }
      return this.toCtl(id, { t: "dev", dev: info });
    }
    if (m.t === "ota") {                        // UPDATE FIRMWARE from a phone
      const ok = this.offerFirmware(id, this.devSock(id), 0);
      return this.send(ws, ok ? { t: "err", msg: "updating: about a minute" } : { t: "err", msg: "no update for this screen" });
    }
    if (m.t === "nopw") {
      const d = await this.dev(id);
      if (d && !d.pwAsked) { d.pwAsked = true; await this.saveDev(d); this.toCtl(id, { t: "dev", dev: await this.devInfo(id) }); }
      return;
    }
    if (m.t === "mp3") {                        // MP3: play / list / delete on the screen (its answer comes back as mp3r)
      const r = int(m.r, 0, 2 ** 31, 0), act = pick(m.a, MP3_ACTS, ""), now = Date.now();
      const no = (e) => this.send(ws, { t: "mp3r", r, j: null, e });
      const d = await this.dev(id), dws = this.devSock(id);
      if (!act) return no("what?");
      if (!d || !d.mp3) return no("this screen has no MP3 player");
      if (!dws) return no("screen offline");
      let mine = 0;
      for (const [k, q] of this.reqs) { if (now - q.at > REQ_MS) this.reqs.delete(k); else if (q.ws === ws) mine++; }
      if (mine >= REQ_OPEN) return no("busy");
      const n = ++this.reqN;
      this.reqs.set(n, { ws, r, id, at: now, kind: "mp3" });
      const out = { t: "mp3", r: n, a: act };
      if (act === "list") { out.o = int(m.o, 0, 100000, 0); out.n = int(m.n, 1, 60, 40); }
      if (act === "play") { if (m.p) out.p = str(m.p, 300); else out.i = int(m.i, 0, 100000, 0); }
      if (act === "seek") out.f = Math.max(0, Math.min(1, Number(m.f) || 0));
      if (act === "del") out.p = str(m.p, 300);
      return this.send(dws, out);
    }
    if (m.t === "alarm") {                      // ALARM: STOP / SNOOZE from a phone, or TEST alarm i on the screen
      const act = pick(m.a, ["stop", "snooze", "test"], "");
      const dws = this.devSock(id);
      if (!act || !dws) return this.send(ws, { t: "err", msg: "screen offline" });
      return this.send(dws, { t: "alarm", a: act, i: int(m.i, 0, ALARMS_MAX - 1, 0) });
    }
    if (m.t === "set") {
      const s = await this.state(id);
      if (mergeState(s, m.p)) { s.rev++; await this.saveState(id, s); await this.pushState(id, false, false); }
      return;
    }
    if (m.t === "name") {
      const d = await this.dev(id), name = cleanName(m.name);
      if (!d || !name) return;
      d.name = name; await this.saveDev(d);
      return this.pushState(id, false, false);
    }
    if (m.t === "watch") {                      // a phone opened (1) or left (0) the FOX view: the screen sends poses only then
      const a = ws.deserializeAttachment() || {};
      a.watch = m.fox ? 1 : 0; ws.serializeAttachment(a);
      return this.watchTell(id);
    }
    if (m.t === "req") {                        // a matrix page on this phone asks its matrix (GET p), see the top
      const r = int(m.r, 0, 2 ** 31, 0), p = String(m.p || ""), now = Date.now();
      const no = (s) => this.send(ws, { t: "res", r, s, j: null });
      if (!REQ_RE.test(p)) return no(400);
      const d = await this.dev(id), dws = this.devSock(id);
      if (!d || !d.mx) return no(404);
      if ((ws.deserializeAttachment() || {}).lite) this.cubeTell(id, p, !!dws);   // the phones see what the LOG-CUBE does
      if (!dws) return no(503);
      let mine = 0;
      for (const [k, q] of this.reqs) { if (now - q.at > REQ_MS) this.reqs.delete(k); else if (q.ws === ws) mine++; }
      if (mine >= REQ_OPEN) return no(429);
      const n = ++this.reqN;
      this.reqs.set(n, { ws, r, id, at: now });
      return this.send(dws, { t: "req", r: n, p });
    }
    if (m.t === "cubein") {                     // this phone lets the waiting LOG-CUBE(s) in: each gets a key of its own
      const d = await this.dev(id);
      if (!d) return;
      for (const c of this.cubesWaiting(id)) {
        const a = c.deserializeAttachment() || {};
        a.ok = true; a.wants = 0; c.serializeAttachment(a);
        const key = d.pw ? await this.newKey(d) : "";
        this.send(c, { t: "authok", key });
        this.send(c, { t: "dev", dev: await this.devInfo(id) });
      }
      await this.saveDev(d);
      return this.toCtl(id, { t: "dev", dev: await this.devInfo(id) });
    }
    if (m.t === "foxgo") {                      // a tap on the phone's FOX preview: the fox goes to that spot on its floor
      const x = Number(m.x), z = Number(m.z), d = this.devSock(id);
      if (!d || !Number.isFinite(x) || !Number.isFinite(z)) return;
      const r = (v) => Math.round(Math.max(-3, Math.min(3, v)) * 100) / 100;
      return this.send(d, { t: "foxgo", x: r(x), z: r(z) });
    }
    if (m.t === "hello") this.send(ws, { t: "state", state: { ...(await this.state(id)), name: (await this.dev(id)).name }, dev: await this.devInfo(id) });
  }

  // how many phones watch the fox -> the screen (it streams its pose only while someone watches)
  watchTell(id) {
    const n = this.ctlSocks(id).filter((o) => (o.deserializeAttachment() || {}).watch).length, d = this.devSock(id);
    if (d) this.send(d, { t: "watch", fox: n });
  }
  async webSocketClose(ws, code, reason) {
    await this.gone(ws);
    try { ws.close(code, reason); } catch { /* closed */ }
  }
  async webSocketError(ws) { await this.gone(ws); }
  async gone(ws) {
    const a = ws.deserializeAttachment() || {};
    if (a.role === "ctl" && a.id && a.lite && (a.ok || a.wants)) {    // a LOG-CUBE left (or stopped waiting): the phones see it
      a.ok = false; a.wants = 0; ws.serializeAttachment(a);
      return this.toCtl(a.id, { t: "dev", dev: await this.devInfo(a.id) });
    }
    if (a.role === "ctl" && a.id && a.watch) { a.watch = 0; ws.serializeAttachment(a); return this.watchTell(a.id); }
    if (a.role !== "dev" || !a.id) return;
    ws.serializeAttachment({ ...a, seen: 0 });
    this.flow.delete(a.id);
    const d = await this.dev(a.id);
    if (d) { d.seen = Date.now(); await this.saveDev(d); }
    this.toCtl(a.id, { t: "dev", dev: await this.devInfo(a.id) });
  }
}
