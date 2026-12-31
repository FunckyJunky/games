// THE INSTALLER for error.blue/c3/flash: writes an app onto the ESP32-C3 OLED board over USB (Web Serial, with
// Espressif's esptool-js, vendored: esptool-js-0.7.1.js, Apache-2.0, see esptool-js-LICENSE.txt) and shows it happening
// on a drawing of the board: the cable plugs in, the board's OLED counts up, data runs down the cable, and the 16x16
// panel's LEDs light one by one in wiring order until the app's picture is complete; then it restarts and the app shows.
//
// Each <div class="inst" data-app data-manifest data-label [data-erase="1"] [data-next="..."]> on the page becomes one.
// The manifest is the same one ESP Web Tools reads (builds[].parts: path + offset). The board is never erased unless
// asked (ERASE THE BOARD FIRST, ticked for ERROR-LINK), so saved settings and Bluetooth pairings stay.
import { ESPLoader, Transport } from './esptool-js-0.7.1.js';

const $$ = (r, s) => [...r.querySelectorAll(s)];
const sleep = ms => new Promise(r => setTimeout(r, ms));
const W = 680, H = 300;                       // the drawing (scaled to the page)
const PANEL = { x: 404, y: 22, p: 16 };       // the LED panel: 16 x 16 LEDs, 16 px apart
const BOARD = { x: 122, y: 96, w: 180, h: 112 };
const OLED = { x: 156, y: 108, w: 100, h: 56 };
const PART_NAMES = { 0: 'THE STARTER', 32768: 'THE MAP', 57344: 'THE BOOT SWITCH', 65536: 'THE APP' };
const STEPS = [['port', 'PICK THE PORT'], ['sync', 'CONNECT'], ['erase', 'ERASE'], ['write', 'WRITE'], ['reset', 'RESTART'], ['done', 'READY']];

// the app's picture (the menu's icons: window.C3ICONS, 16 wide, rows from the top) as 256 colours, or null
function appPicture(app) {
  const I = (window.C3ICONS || {})[app], C = (window.C3COLS || {})[app] || ['#9fe6ff', '#4f9fb8'];
  const px = new Array(256).fill(null);
  if (!I) return px;
  const top = Math.floor((16 - I.length) / 2);
  for (let y = 0; y < 16; y++)
    for (let x = 0; x < 16; x++)
      if ((I[y - top] || '')[x] === '#') px[y * 16 + x] = C[app === 'test' ? (x + y) % C.length : (y - top) % 5 === 0 ? 1 : 0];
  return px;
}
const rgb = h => [parseInt(h.slice(1, 3), 16), parseInt(h.slice(3, 5), 16), parseInt(h.slice(5, 7), 16)];
// LED number n along the chain -> its place (rows run left-right, then right-left: the panel's wiring)
const chainXY = n => { const y = n >> 4, k = n & 15; return [y & 1 ? 15 - k : k, y]; };

class Installer {
  constructor(el) {
    this.el = el; el.__inst = this;
    this.app = el.dataset.app; this.manifest = el.dataset.manifest; this.label = el.dataset.label || 'THE APP';
    this.state = 'idle'; this.since = performance.now(); this.p = 0; this.msg = ''; this.detail = '';
    this.pic = appPicture(this.app);
    this.col = rgb(((window.C3COLS || {})[this.app] || ['#9fe6ff'])[0]);
    this.drops = [];
    el.innerHTML = `
      <canvas class="inst-cv"></canvas>
      <ol class="inst-steps">${STEPS.filter(s => s[0] !== 'erase' || el.dataset.erase === '1').map(s => `<li data-s="${s[0]}">${s[1]}</li>`).join('')}</ol>
      <div class="inst-row">
        <button class="btn inst-go">INSTALL ${this.label}</button>
        ${el.dataset.erase === '1' ? '<label class="inst-erase"><input type="checkbox" checked> ERASE THE BOARD FIRST (its WiFi and settings go)</label>' : ''}
      </div>
      <div class="inst-msg"></div>
      <div class="inst-detail dim"></div>`;
    this.cv = el.querySelector('.inst-cv');
    this.g = this.cv.getContext('2d');
    this.btn = el.querySelector('.inst-go');
    this.btn.onclick = () => this.install();
    this.set('idle');
    const loop = () => { if (this.el.offsetParent !== null) this.draw(); requestAnimationFrame(loop); };
    requestAnimationFrame(loop);
  }
  set(state, msg, detail) {
    this.state = state; this.since = performance.now();
    const M = {
      idle: `Plug the board into this computer (a USB-C cable that carries data), then press INSTALL ${this.label}.`,
      port: "Pick the board's port in the list: USB JTAG/serial debug unit (or COMx).",
      sync: 'Talking to the board...',
      erase: 'Erasing the board...',
      write: `Writing ${this.label} onto the board...`,
      reset: 'Restarting the board...',
      done: `${this.label} is on the board.`,
      error: 'That didn\'t work.',
    };
    this.msg = msg || M[state] || '';
    this.detail = detail || '';
    this.el.querySelector('.inst-msg').textContent = this.msg;
    this.el.querySelector('.inst-detail').innerHTML = this.detail;
    const busy = !['idle', 'done', 'error'].includes(state);
    this.btn.disabled = busy;
    this.btn.textContent = state === 'done' ? 'INSTALL AGAIN' : state === 'error' ? 'TRY AGAIN' : `INSTALL ${this.label}`;
    const order = STEPS.map(s => s[0]), at = order.indexOf(state);
    $$(this.el, '.inst-steps li').forEach(li => {
      const i = order.indexOf(li.dataset.s);
      li.className = state === 'done' || (at >= 0 && i < at) ? 'did' : i === at ? 'now' : '';
    });
  }
  log(line) { if (line && /error|fail|chip is|connected|warning/i.test(line)) this.lastLog = String(line).slice(0, 160); }

  async install() {
    if (!('serial' in navigator)) { this.set('error', "This browser can't talk to USB boards: use Chrome or Edge on a computer."); return; }
    try { window.c3Release && window.c3Release(); } catch (e) {}   // the settings' connections let go of the port
    this.p = 0; this.lastLog = '';
    this.set('port');
    let port;
    try { port = await navigator.serial.requestPort(); }
    catch (e) { this.set('idle', e.name === 'NotFoundError' ? 'No port picked. Plug the board in and press INSTALL again.' : e.message); return; }
    let transport = null;
    try {
      this.set('sync');
      const man = await fetch(this.manifest, { cache: 'no-store' }).then(r => r.json());
      const build = (man.builds || [])[0], want = build.chipFamily || 'ESP32-C3';
      const files = await Promise.all(build.parts.map(async p => {
        const r = await fetch(p.path, { cache: 'no-store' });
        if (!r.ok) throw new Error(`Couldn't download ${p.path} (${r.status})`);
        return { data: new Uint8Array(await r.arrayBuffer()), address: p.offset };
      }));
      this.version = man.version;
      const T = window.__C3FakeTransport || Transport, L = window.__C3FakeLoader || ESPLoader;   // (tests swap in a pretend board)
      transport = new T(port, false);
      const loader = new L({
        transport, baudrate: 115200, romBaudrate: 115200, debugLogging: false,
        terminal: { clean() {}, writeLine: l => this.log(l), write: l => this.log(l) },
      });
      const chip = await loader.main();
      if (!String(chip).toUpperCase().includes(want)) throw new Error(`This board has an ${chip}, not an ${want}: is the right one picked?`);
      this.chip = chip;
      const erase = !!this.el.querySelector('.inst-erase input:checked');
      const sizes = files.map(f => f.data.length), total = sizes.reduce((a, b) => a + b, 0);
      const before = i => sizes.slice(0, i).reduce((a, b) => a + b, 0);
      this.set(erase ? 'erase' : 'write');
      this.t0 = performance.now();
      await loader.writeFlash({
        fileArray: files, flashMode: 'keep', flashFreq: 'keep', flashSize: 'keep', eraseAll: erase, compress: true,
        reportProgress: (i, done, all) => {
          if (this.state === 'erase') { this.set('write'); this.t0 = performance.now(); }
          this.p = Math.min(1, (before(i) + (all ? done / all : 0) * sizes[i]) / total);
          const el = (performance.now() - this.t0) / 1000, left = this.p > 0.03 ? el / this.p * (1 - this.p) : 0;
          const name = PART_NAMES[files[i].address] || 'PART ' + (i + 1);
          this.el.querySelector('.inst-detail').textContent =
            `${name}: ${Math.round(this.p * total / 1024)} of ${Math.round(total / 1024)} KB` + (left > 1 ? ` · ${Math.ceil(left)} s left` : '');
        },
      });
      this.p = 1;
      this.set('reset');
      try { await loader.after('hard_reset'); } catch (e) {}
      try { await transport.disconnect(); } catch (e) {}
      transport = null;
      await sleep(900);
      this.set('done', `${this.label}${this.version && /^[0-9.]+$/.test(this.version) ? ' ' + this.version : ''} is on the board.`,
        (this.el.dataset.next || '') + ' It doesn\'t start by itself? Press <b>RST</b> on the board once.');
      this.el.dispatchEvent(new CustomEvent('installed', { bubbles: true, detail: { app: this.app, port } }));
    } catch (e) {
      try { if (transport) await transport.disconnect(); } catch (e2) {}
      const m = String((e && e.message) || e);
      if (/open|in use|access denied|NetworkError/i.test(m))
        this.set('error', 'The board\'s port is busy: close other tabs or apps that use it (or a CONNECT on this page), then TRY AGAIN.');
      else if (/connect|timeout|sync|Invalid head|No serial data/i.test(m))
        this.set('error', "The board didn't answer.", 'Put it in install mode: hold <b>BOOT</b>, press and let go of <b>RST</b>, let go of BOOT, then TRY AGAIN. ' +
          '<span class="dim">(' + m.replace(/[<&]/g, '') + ')</span>');
      else this.set('error', m);
    }
  }

  // ---------------------------------------------------------------- the drawing
  draw() {
    const cv = this.cv, g = this.g, dpr = window.devicePixelRatio || 1;
    const cw = cv.clientWidth || 640, ch = Math.round(cw * H / W);
    if (cv.width !== Math.round(cw * dpr)) { cv.width = Math.round(cw * dpr); cv.height = Math.round(ch * dpr); cv.style.height = ch + 'px'; }
    g.setTransform(cv.width / W, 0, 0, cv.height / H, 0, 0);
    const t = performance.now() / 1000, st = this.state, ts = (performance.now() - this.since) / 1000;
    g.clearRect(0, 0, W, H);
    g.fillStyle = '#020608'; g.fillRect(0, 0, W, H);
    const plugged = st !== 'idle' && st !== 'port' ? 1 : st === 'port' ? Math.min(1, ts * 1.5) : 0;
    const powered = ['sync', 'erase', 'write', 'reset', 'done', 'error'].includes(st) && !(st === 'reset' && ts < 0.5);
    // --- the cable from the computer
    const plugX = 60 + 54 * plugged;
    g.strokeStyle = '#3a4a58'; g.lineWidth = 7; g.lineCap = 'round';
    g.beginPath(); g.moveTo(-10, 152); g.bezierCurveTo(30, 152, 20, 152, plugX - 4, 152); g.stroke();
    g.fillStyle = '#7f8c96'; this.rr(plugX - 6, 145, 14, 14, 3); g.fill();          // the plug
    g.fillStyle = '#c9d3da'; g.fillRect(plugX + 6, 148, 8, 8);
    g.fillStyle = '#4f9fb8'; g.font = '16px VT323, monospace'; g.fillText('FROM THIS', 4, 184); g.fillText('COMPUTER', 4, 200);
    // data running down the cable while it writes
    if (st === 'write' || st === 'erase' || st === 'sync') {
      if (Math.random() < (st === 'write' ? 0.9 : 0.25)) this.drops.push({ x: -5, v: 160 + Math.random() * 120 });
    }
    this.drops = this.drops.filter(d => (d.x += d.v / 60) < plugX + 10);
    for (const d of this.drops) { g.fillStyle = st === 'erase' ? '#ff8060' : '#d6f6ff'; g.shadowColor = g.fillStyle; g.shadowBlur = 8; g.fillRect(d.x, 150, 6, 4); }
    g.shadowBlur = 0;
    // --- the board
    const B = BOARD;
    g.fillStyle = '#0a1d36'; this.rr(B.x, B.y, B.w, B.h, 8); g.fill();
    g.strokeStyle = '#1f3d63'; g.lineWidth = 2; g.stroke();
    g.fillStyle = '#b8c4cc'; this.rr(B.x - 8, 143, 16, 18, 4); g.fill();            // its USB-C socket
    g.fillStyle = '#1a1e22'; this.rr(B.x - 5, 148, 10, 8, 2); g.fill();
    for (let i = 0; i < 9; i++) { g.fillStyle = '#c8a040'; g.fillRect(B.x + 14 + i * 18, B.y + B.h - 7, 6, 4); }   // pins
    // the chip: glows while it works
    const busy = st === 'write' || st === 'erase' || st === 'sync';
    g.fillStyle = busy ? `rgba(${this.col.join(',')},${0.25 + 0.2 * Math.sin(t * 12)})` : '#151a20';
    this.rr(B.x + 96, B.y + 74, 30, 26, 3); g.fill();
    g.fillStyle = '#2a3440'; this.rr(B.x + 100, B.y + 78, 22, 18, 2); g.fill();
    g.fillStyle = '#6a7a88'; g.font = '13px VT323, monospace'; g.fillText('C3', B.x + 105, B.y + 92);
    // BOOT and RST: pressed in the "install mode" hint after an error
    const hint = st === 'error' && /BOOT/.test(this.detail);
    const ph = (t % 3);
    const bootDown = hint && ph < 2.2, rstDown = hint && ph > 0.8 && ph < 1.4;
    this.button(B.x + 148, B.y + 20, 'BOOT', bootDown, hint);
    this.button(B.x + 148, B.y + 70, 'RST', rstDown, hint);
    // the blue LED
    const led = st === 'write' ? (Math.sin(t * 20) > 0) : st === 'sync' ? (Math.sin(t * 6) > 0) : st === 'done' ? false : false;
    g.fillStyle = led ? '#4aa8ff' : '#16283a'; g.shadowColor = '#4aa8ff'; g.shadowBlur = led ? 12 : 0;
    g.beginPath(); g.arc(B.x + 22, B.y + 92, 4, 0, 7); g.fill(); g.shadowBlur = 0;
    // the OLED
    this.oled(t, ts, powered);
    // --- the wires to the panel (5V, GND, DIN)
    const wires = [['#d04040', 0], ['#202428', 10], ['#30c060', 20]];
    for (const [c, dy] of wires) {
      g.strokeStyle = c; g.lineWidth = 3;
      g.beginPath(); g.moveTo(B.x + B.w, B.y + 34 + dy); g.bezierCurveTo(B.x + B.w + 50, B.y + 34 + dy, PANEL.x - 60, 140 + dy, PANEL.x - 4, 140 + dy); g.stroke();
    }
    g.fillStyle = '#4f9fb8'; g.font = '14px VT323, monospace';
    g.fillText('5V GND DIN', B.x + B.w + 10, B.y + 96);
    // --- the panel
    this.panel(t, ts);
    // labels
    g.fillStyle = '#4f9fb8'; g.font = '16px VT323, monospace';
    g.fillText((this.el.dataset.chip || 'ESP32-C3') + ' BOARD', B.x + 34, B.y + B.h + 22);
    g.fillText('16x16 LED PANEL', PANEL.x + 78, H - 2);
  }
  rr(x, y, w, h, r) { const g = this.g; g.beginPath(); g.roundRect ? g.roundRect(x, y, w, h, r) : g.rect(x, y, w, h); }
  button(x, y, label, down, hint) {
    const g = this.g;
    g.fillStyle = '#c8ccd0'; this.rr(x, y, 20, 16, 3); g.fill();
    g.fillStyle = down ? '#ffcf5a' : '#3a3f44'; g.beginPath(); g.arc(x + 10, y + 8, down ? 4 : 5, 0, 7); g.fill();
    g.fillStyle = hint ? '#ffcf5a' : '#6a7a88'; g.font = '13px VT323, monospace'; g.fillText(label, x - 2, y + 28);
    if (hint && down) { g.strokeStyle = '#ffcf5a'; g.lineWidth = 2; g.beginPath(); g.arc(x + 10, y + 8, 13, 0, 7); g.stroke(); }
  }
  oled(t, ts, on) {
    const g = this.g, O = OLED, st = this.state;
    g.fillStyle = '#05070a'; this.rr(O.x - 4, O.y - 4, O.w + 8, O.h + 8, 3); g.fill();
    g.fillStyle = '#000'; g.fillRect(O.x, O.y, O.w, O.h);
    if (!on) return;
    g.save(); g.beginPath(); g.rect(O.x, O.y, O.w, O.h); g.clip();
    g.fillStyle = '#bfefff'; g.shadowColor = '#7fdfff'; g.shadowBlur = 3; g.font = '15px VT323, monospace';
    const line = (s, row, big) => { g.font = (big ? 22 : 15) + 'px VT323, monospace'; g.fillText(s, O.x + 4, O.y + 14 + row * 14); };
    if (st === 'sync') { line('HELLO?', 0); line('.'.repeat(1 + Math.floor(t * 3) % 3), 1); }
    else if (st === 'erase') { line('ERASING', 0); g.fillRect(O.x + 4, O.y + 24, ((t * 40) % 92), 6); }
    else if (st === 'write') {
      line('WRITING', 0); line(Math.floor(this.p * 100) + '%', 1.25, true);
      g.strokeStyle = '#bfefff'; g.lineWidth = 1; g.strokeRect(O.x + 4.5, O.y + 44.5, 91, 7); g.fillRect(O.x + 6, O.y + 46, 88 * this.p, 4);
    }
    else if (st === 'reset') { if (Math.sin(ts * 18) > 0) line('RESTART', 1); }
    else if (st === 'done') { line(this.label.split(' ')[0], 0); line(this.label.split(' ').slice(1).join(' ') || 'READY', 1); line('READY ✓', 2.4); }
    else if (st === 'error') { line('ERROR', 0); line('TRY AGAIN', 1.2); }
    g.restore(); g.shadowBlur = 0;
  }
  panel(t, ts) {
    const g = this.g, P = PANEL, st = this.state, pic = this.pic, col = this.col;
    g.fillStyle = '#0b0e10'; this.rr(P.x - 6, P.y - 6, 16 * P.p + 12, 16 * P.p + 12, 4); g.fill();
    const lit = st === 'write' ? Math.floor(this.p * 256) : st === 'reset' || st === 'done' ? 256 : 0;
    for (let n = 0; n < 256; n++) {
      const [x, y] = chainXY(n), i = y * 16 + x;
      let c = null, a = 0;
      if (st === 'idle' || st === 'port' || st === 'sync') { if (pic[i]) { c = rgb(pic[i]); a = 0.08; } }       // what comes, faintly
      else if (st === 'erase') { const k = (t * 90) % 300; if (Math.abs(n - k) < 18) { c = [255, 80, 50]; a = 0.5 * (1 - Math.abs(n - k) / 18); } }
      else if (st === 'write') {
        if (n < lit) { c = pic[i] ? rgb(pic[i]) : col; a = pic[i] ? 0.95 : 0.1; }
        else if (n === lit) { c = [255, 255, 255]; a = 1; }                                            // the LED being written
        else if (pic[i]) { c = rgb(pic[i]); a = 0.06; }
      } else if (st === 'reset') { if (ts > 0.5 && pic[i]) { c = rgb(pic[i]); a = Math.min(1, (ts - 0.5) * 2); } }
      else if (st === 'done') {                                                                     // it runs: a glow breathes, a ring goes out
        const d = Math.hypot(x - 7.5, y - 7.5), ring = Math.abs(d - ((ts * 9) % 16));
        if (pic[i]) { c = rgb(pic[i]); a = 0.75 + 0.25 * Math.sin(t * 3 - d * 0.4); }
        else if (ring < 1) { c = col; a = 0.35 * (1 - ring) * Math.max(0, 1 - ts / 6); }
        else { c = col; a = 0.05; }
      } else if (st === 'error') { if (x === y || x === 15 - y) { c = [255, 60, 50]; a = 0.8; } }
      const cx = P.x + x * P.p + P.p / 2, cy = P.y + y * P.p + P.p / 2;
      if (c && a > 0.02) {
        g.fillStyle = `rgba(${c[0]},${c[1]},${c[2]},${a})`; g.shadowColor = g.fillStyle; g.shadowBlur = a > 0.4 ? 9 : 0;
      } else { g.fillStyle = '#15191c'; g.shadowBlur = 0; }
      g.beginPath(); g.arc(cx, cy, 5.4, 0, 6.2832); g.fill();
    }
    g.shadowBlur = 0;
  }
}

function init() { document.querySelectorAll('.inst').forEach(el => { if (!el.__inst) new Installer(el); }); }
if (document.fonts && document.fonts.load) document.fonts.load('16px VT323').finally(init); else init();
window.C3Installer = Installer;
