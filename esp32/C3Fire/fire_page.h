// fire_page.h: the CAMPFIRE page, served by the board itself (http://<its IP>/ or http://campfire.local/).
// The LED matrix's FIREPLACE page (matrix3d fire.h, FIRE_PAGE) with a PANEL box for the wiring and no matrix links.
#pragma once
static const char FIRE_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>CAMPFIRE</title>
<style>
body{margin:0;background:#0d0603;color:#f3d9b8;font:15px/1.5 ui-monospace,Consolas,Menlo,monospace;-webkit-user-select:none;user-select:none;-webkit-tap-highlight-color:transparent}
body:before{content:"";position:fixed;inset:0;background:radial-gradient(ellipse at 50% 30%,#5a1d0655,transparent 60%),radial-gradient(ellipse at 50% 110%,#a8390a44,transparent 55%);pointer-events:none}
main{position:relative;max-width:520px;margin:0 auto;padding:14px}
h1{font-size:24px;margin:6px 0 0;letter-spacing:4px;background:linear-gradient(90deg,#ffd27a,#ff8a2b,#e8401c);-webkit-background-clip:text;background-clip:text;color:transparent}
.sub{color:#a7805e;font-size:13px}
.box{border:1px solid #4a2612;border-radius:12px;padding:12px;margin:12px 0;background:#1a0b05cc}
h2{font-size:13px;letter-spacing:2px;color:#ff9a4a;margin:0 0 6px}
b{color:#fff}
button{background:#2b140a;color:#ffe9d2;border:1px solid #8a4520;border-radius:8px;padding:9px 11px;font:inherit;cursor:pointer;touch-action:manipulation}
button.on{background:linear-gradient(135deg,#ffb347,#ff6a1f);color:#200800;border-color:#ffc27a;font-weight:bold}
.chips{display:flex;flex-wrap:wrap;gap:6px;margin:6px 0}.chips button{padding:7px 9px;font-size:12px}
.row{display:flex;gap:10px;align-items:center;margin:8px 0}
.row label{width:96px;color:#c9a07a;font-size:12px}
.row output{width:56px;text-align:right;color:#fff;font-size:12px}
input[type=range]{flex:1;accent-color:#ff7a2b}
.big{width:100%;padding:13px;font-weight:bold;letter-spacing:1px}
.two{display:flex;gap:8px}.two button{flex:1}
#micl{transition:width .08s}#mico{min-width:7em;text-align:right}.mic{margin-top:10px;padding-top:8px;border-top:1px dashed #4a2612}
.hint{color:#a7805e;font-size:12px;margin:4px 0}
#led{width:100%;aspect-ratio:1;display:block;border-radius:10px;background:#000;touch-action:none}
.pv{position:relative}.pv .off[hidden]{display:none}
.pv .off{position:absolute;inset:0;display:flex;flex-direction:column;gap:10px;align-items:center;justify-content:center;text-align:center;padding:20px;color:#c9a07a;background:#000b;border-radius:10px}
.pv.drop{outline:3px dashed #ffb347;outline-offset:3px}
.stats{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;margin-top:10px;text-align:center}
.stats div{background:#2b140a88;border-radius:8px;padding:6px 2px}.stats b{display:block;font-size:20px;color:#ffd27a}.stats small{color:#a7805e;font-size:10px;letter-spacing:1px}
.bar{height:12px;border:1px solid #4a2612;border-radius:6px;overflow:hidden;flex:1}.bar i{display:block;height:100%;width:0;background:linear-gradient(90deg,#7a1405,#e8401c,#ffb347,#ffe27a);transition:width .5s}
.pile{display:grid;grid-template-columns:repeat(4,1fr);gap:7px}
.wd{padding:8px 2px 6px;display:flex;flex-direction:column;align-items:center;gap:6px;font-size:10px;letter-spacing:1px;touch-action:none}
.wd small{color:#a7805e;font-size:9px;letter-spacing:0;line-height:1.2}
.piece{position:relative;height:30px;display:flex;align-items:center;justify-content:center;pointer-events:none}
.log{width:52px;height:16px;border-radius:8px 6px 6px 8px;background:linear-gradient(#7a4520,#4a240c 70%,#3a1a08)}
.log:after{content:"";position:absolute;right:-2px;top:50%;width:14px;height:14px;margin-top:-7px;border-radius:50%;background:radial-gradient(circle,#e2b07a 0 18%,#b07a40 20% 34%,#e2b07a 36% 52%,#a86a30 54% 70%,#6a3a14 72%)}
.log.bigl{width:66px;height:22px}.log.bigl:after{width:20px;height:20px;margin-top:-10px}
.log.birch{background:repeating-linear-gradient(90deg,#f2eee6 0 9px,#222 9px 12px,#f2eee6 12px 17px,#555 17px 19px)}
.log.drift{background:linear-gradient(#b8b4aa,#8d877c 60%,#6c665c);border-radius:10px 4px 10px 4px;transform:rotate(-6deg)}
.log.drift:after{background:radial-gradient(circle,#d8d2c4 0 30%,#a29c90 32% 60%,#7c766a 62%)}
.sticks{width:54px;height:16px;background:linear-gradient(transparent 0 2px,#8a5426 2px 5px,transparent 5px 7px,#6e3f1a 7px 10px,transparent 10px 12px,#9a6030 12px 15px,transparent 15px);transform:rotate(-8deg)}
.cone{width:24px;height:30px;border-radius:50% 50% 45% 45%;background:repeating-linear-gradient(45deg,#7a4a22 0 4px,#4a2810 4px 6px),#5a3418;box-shadow:inset 0 0 0 2px #3a1c08}
.paper{width:30px;height:26px;border-radius:40% 55% 45% 50%;background:repeating-linear-gradient(0deg,#e8e4da 0 3px,#9a968c 3px 4px);transform:rotate(12deg)}
.xmas{width:50px;height:24px;background:radial-gradient(circle at 30% 40%,#d01818 0 3px,transparent 4px),radial-gradient(circle at 70% 60%,#f0c020 0 3px,transparent 4px),repeating-linear-gradient(60deg,#1d6a24 0 3px,#0e4a16 3px 5px);border-radius:40%}
.fly{position:fixed;z-index:9;pointer-events:none;transition:transform .55s cubic-bezier(.3,-.3,.6,1),opacity .55s}
a{color:#ffb347}
.mm{display:flex;gap:10px;align-items:center}.mm b{font-size:15px}
</style></head><body><main>
<h1>CAMPFIRE</h1><div class="sub">ESP32-C3 &middot; 16x16 LEDs &middot; feed it, poke it, blow on it, roast a marshmallow</div>

<div class="box">
  <div class="pv" id="pv"><canvas id="led" width="320" height="320"></canvas>
    <div class="off" id="off" hidden><div>The fire is out.</div><button class="on" id="light">LIGHT THE FIRE</button></div></div>
  <div class="stats"><div><b id="temp">-</b><small>DEGREES</small></div><div><b id="left">-</b><small id="leftl">BURNS ON</small></div><div><b id="since">-</b><small>BURNING FOR</small></div></div>
  <div class="row"><label>FUEL</label><div class="bar"><i id="fuel"></i></div><output id="fuelo"></output></div>
  <div class="row" id="sigrow" hidden><label>BOARD 2</label><div class="bar"><i id="sigb"></i></div><output id="sigo"></output></div>
  <div class="two"><button id="poke">POKE IT</button><button id="blow">HOLD TO BLOW</button></div>
  <div class="hint">Blowing: softly the embers glow up, hold on and it blows harder: the flames rise and dance.</div>
  <div class="mic">
    <button class="big" id="mic" style="width:100%">BLOW INTO THE MICROPHONE</button>
    <div class="row"><label>BREATH</label><div class="bar"><i id="micl"></i></div><output id="mico"></output></div>
    <div class="row"><label>SENSITIVE</label><input type="range" min="1" max="10" id="msens"><output id="msens_o"></output></div>
    <div class="hint" id="mich">Blow on the phone's microphone like on a real fire. Softly: the embers glow. Harder: the flames roar.
      Every new puff is a whoosh, so puff fast for a lively fire. A hissy breath makes the flames dance and spark, a deep one lifts them.</div>
  </div>
</div>

<div class="box">
  <h2>THE WOODPILE</h2>
  <div class="hint">Tap a piece or drag it onto the fire. It falls in, lands on the logs and catches.</div>
  <div class="pile" id="pile"></div>
  <div class="hint" id="woodn">&nbsp;</div>
</div>

<div class="box">
  <h2>MARSHMALLOW</h2>
  <div class="mm"><button class="big" id="mm" style="flex:1">ROAST A MARSHMALLOW</button></div>
  <div class="row"><label>TOASTED</label><div class="bar"><i id="toast" style="background:linear-gradient(90deg,#f4f0e0,#ffd27a,#c8771f,#5a2a0a,#111)"></i></div></div>
  <div class="hint" id="mmres">Pull it out when it is golden. Leave it in too long and it catches fire!</div>
</div>

<div class="box">
  <h2>CAMPFIRE TYPE</h2>
  <div class="chips" id="scene"></div>
  <div class="hint">LOGS (below) takes the wood away and leaves the bare fire, for the types built of wood.</div>
</div>

<div class="box">
  <h2>THE FIRE</h2>
  <div class="row"><label>FLAMES</label><input type="range" min="1" max="10" id="flame"><output id="flame_o"></output></div>
  <div class="row"><label>SPARKS</label><input type="range" min="0" max="10" id="embers"><output id="embers_o"></output></div>
  <div class="row"><label>WIND</label><input type="range" min="0" max="10" id="wind"><output id="wind_o"></output></div>
  <div class="row"><label>FLICKER</label><input type="range" min="0" max="10" id="flicker"><output id="flicker_o"></output></div>
  <div class="row"><label>GLOW</label><input type="range" min="0" max="10" id="glow"><output id="glow_o"></output></div>
  <div class="row"><label>BRIGHTNESS</label><input type="range" min="1" max="10" id="fbright"><output id="fbright_o"></output></div>
  <div class="row"><label>BURN TIME</label><input type="range" min="1" max="10" id="burn"><output id="burn_o"></output></div>
  <h2 style="margin-top:10px">FLAME TYPE</h2>
  <div class="chips" id="fcol"></div>
  <div class="chips"><button id="logs">LOGS</button><button id="keep">KEEP IT BURNING</button><button id="sigen">SIGNAL DRIVES THE FIRE</button></div>
  <div class="hint">SIGNAL DRIVES THE FIRE: board 2 near the campfire, it roars; far away, only embers glow.</div>
  <div class="hint">KEEP IT BURNING off: a load of wood lasts the BURN TIME, then it is glowing embers, unless you feed it.</div>
</div>

<div class="box">
  <h2>GOES OUT BY ITSELF</h2>
  <div class="chips" id="sleep"></div>
  <div class="hint" id="sleept">Off: it burns until you put it out.</div>
</div>

<div class="box">
  <h2>SOUND ON THIS PHONE</h2>
  <div class="chips"><button id="snd">CRACKLE</button></div>
  <div class="row"><label>VOLUME</label><input type="range" min="1" max="10" id="vol"><output id="vol_o"></output></div>
</div>

<div class="two"><button class="big" id="out">PUT IT OUT</button></div>
<div class="box">
  <h2>THE PANEL</h2>
  <div class="chips" id="orient"></div>
  <div class="chips"><button id="turn">TURNED 90&deg;</button></div>
  <div class="hint">If the fire burns upside down or the logs look mirrored, pick how the panel is wired.</div>
</div>
<p class="sub">BOOT button on the board: click = a log on the fire, double-click = poke it, triple-click = next flame type,
hold 1-2 s = next campfire type. Hold it 3 s for the WiFi setup.</p>
</main>
<script>
const $ = id => document.getElementById(id);
const WOOD = [['KINDLING', 'sticks', 'catches at once'], ['LOG', 'log', 'a good log'], ['BIG LOG', 'log bigl', 'burns for ages'],
  ['PINE CONE', 'cone', 'pops and sparks'], ['BIRCH', 'log birch', 'bright flames'], ['DRIFTWOOD', 'log drift', 'colourful flames'],
  ['PAPER', 'paper', 'one big whoosh'], ['XMAS TREE', 'xmas', 'crackles, sparks']];
const FCOL = ['CLASSIC', 'BLUE GAS', 'GREEN', 'MAGIC', 'CRIMSON', 'COPPER', 'GOLD', 'WHITE HOT', 'LAVA', 'ICE', 'TOXIC', 'PLASMA', 'SPIRIT', 'RAINBOW'];
const SCENES = ['CAMPFIRE', 'TEEPEE', 'LOG CABIN', 'STONE RING', 'FIRE BOWL', 'HEARTH', 'BONFIRE', 'CANDLE', 'TORCH', 'GAS STOVE'];
const BURN = [8, 12, 16, 20, 25, 35, 45, 60, 90, 120], SLEEP = [0, 15, 30, 60, 90, 120];
const MMR = ['STILL RAW. Back in it goes?', 'JUST WARM', 'GOLDEN! PERFECT!', 'TOASTY BROWN, nice', 'VERY DARK... crunchy', 'BURNT TO A CRISP!'];
let s = {}, sAt = 0, sliding = '', timers = {}, mmSeen = -1;
const store = (k, v) => { try { if (v === undefined) return localStorage.getItem(k); localStorage.setItem(k, v); } catch (e) {} };
const get = p => fetch(p, {cache: 'no-store'}).then(r => r.json()).then(show).catch(() => {});
const hms = t => { t = Math.max(0, Math.floor(t)); const h = Math.floor(t / 3600), m = Math.floor(t / 60) % 60; return h ? h + ':' + String(m).padStart(2, '0') : m + ':' + String(t % 60).padStart(2, '0'); };
function chips(id, names, f) { names.forEach((n, i) => { const b = document.createElement('button'); b.textContent = n; b.onclick = () => f(i); $(id).appendChild(b); }); }
function mark(id, f) { $(id).querySelectorAll('button').forEach((b, i) => b.classList.toggle('on', !!f(i))); }
chips('fcol', FCOL, i => get('/fset?fcolor=' + i));
chips('sleep', SLEEP.map(m => m ? m + ' MIN' : 'OFF'), i => get('/fset?sleep=' + SLEEP[i]));
chips('scene', SCENES, i => get('/fset?scene=' + i));
chips('orient', ['NORMAL', 'MIRRORED', 'UPSIDE DOWN', 'BOTH'], i => get('/fset?orient=' + (((s.orient || 0) & 4) | i)));
const OUT = {flame: v => v, embers: v => v, wind: v => v, flicker: v => v, glow: v => v, fbright: v => v, burn: v => BURN[v - 1] + ' min'};
for (const k in OUT) {
  $(k).oninput = () => {
    sliding = k; $(k + '_o').textContent = OUT[k](+$(k).value);
    clearTimeout(timers[k]);
    timers[k] = setTimeout(() => get('/fset?' + k + '=' + $(k).value).then(() => { if (sliding == k) sliding = ''; }), 200);
  };
}
function show(j) {
  if (!j || j.app === undefined) return;
  s = j; sAt = Date.now();
  const lit = j.app == 5;
  $('off').hidden = lit;
  $('temp').textContent = lit ? j.heat + '°' : '-';
  $('left').textContent = !lit ? '-' : j.left < 0 ? '∞' : j.left >= 60 ? Math.floor(j.left / 60) + 'h' + String(j.left % 60).padStart(2, '0') : j.left + ' min';
  $('leftl').textContent = j.dying ? 'GOING OUT' : 'BURNS ON';
  $('fuel').style.width = Math.min(100, j.fuel / 1.6) + '%';
  $('fuelo').textContent = lit ? j.fuel + '%' : '';
  $('woodn').textContent = lit ? (j.wood ? j.wood + ' piece' + (j.wood > 1 ? 's' : '') + ' of wood on this fire' : 'Nothing added yet: throw something on!') : ' ';
  for (const k in OUT) if (sliding != k) { $(k).value = j[k]; $(k + '_o').textContent = OUT[k](j[k]); }
  mark('fcol', i => j.fcolor == i);
  mark('orient', i => (j.orient & 3) == i);
  mark('scene', i => j.scene == i);
  $('sigen').classList.toggle('on', !!j.sigEn);
  $('sigrow').hidden = !j.sigEn;
  $('sigb').style.width = (j.sigHere ? j.sigp : 0) + '%';
  $('sigo').textContent = j.sigHere ? j.rssi + ' dBm' : j.sigN ? 'OUT OF REACH' : 'NOT HEARD (WiFi ch ' + j.wch + ')';
  $('turn').classList.toggle('on', !!(j.orient & 4));
  mark('sleep', i => SLEEP[i] == j.sleepMin && (j.sleep >= 0 || SLEEP[i] == 0));
  $('logs').classList.toggle('on', j.logs);
  $('keep').classList.toggle('on', j.keep);
  $('mm').textContent = j.mm ? (j.mm == 2 ? 'IT\'S ON FIRE! PULL IT OUT!' : 'PULL IT OUT') : 'ROAST A MARSHMALLOW';
  $('mm').classList.toggle('on', !!j.mm);
  $('toast').style.width = (j.mm ? Math.min(100, j.toast / 1.5) : 0) + '%';
  if (mmSeen >= 0 && j.mmn != mmSeen) $('mmres').textContent = MMR[j.mmlast] + (j.perfect ? '  (perfect ones: ' + j.perfect + ')' : '');
  mmSeen = j.mmn;
  tick();
}
function tick() {
  if (!s.app) return;
  const el = (Date.now() - sAt) / 1000;
  $('since').textContent = s.app == 5 ? hms(s.on + el) : '-';
  $('sleept').textContent = s.dying ? 'It is going out now. Throw on some wood to keep it going.' :
    s.sleep >= 0 ? 'It goes out in ' + hms(s.sleep - el) + ', then the LEDs go back to Home Front.' : 'Off: it burns until you put it out.';
}
setInterval(tick, 500);

// the woodpile: tap, or drag onto the fire
WOOD.forEach((w, i) => {
  const b = document.createElement('button');
  b.className = 'wd';
  b.innerHTML = '<div class="piece"><div class="' + w[1] + '"></div></div>' + w[0] + '<small>' + w[2] + '</small>';
  let sx = 0, sy = 0, drag = null;
  b.addEventListener('pointerdown', e => { sx = e.clientX; sy = e.clientY; drag = null; b.setPointerCapture(e.pointerId); });
  b.addEventListener('pointermove', e => {
    if (!b.hasPointerCapture(e.pointerId)) return;
    if (!drag && Math.hypot(e.clientX - sx, e.clientY - sy) > 10) {
      drag = b.querySelector('.piece').cloneNode(true);
      drag.className = 'piece fly'; drag.style.transition = 'none'; document.body.appendChild(drag);
    }
    if (drag) {
      drag.style.left = (e.clientX - 30) + 'px'; drag.style.top = (e.clientY - 15) + 'px';
      $('pv').classList.toggle('drop', overFire(e));
    }
  });
  b.addEventListener('pointerup', e => {
    $('pv').classList.remove('drop');
    if (drag) { const on = overFire(e); drag.remove(); drag = null; if (on) throwWood(i, null); }
    else throwWood(i, b);
  });
  b.addEventListener('pointercancel', () => { if (drag) drag.remove(); drag = null; $('pv').classList.remove('drop'); });
  $('pile').appendChild(b);
});
function overFire(e) { const r = $('led').getBoundingClientRect(); return e.clientX > r.left && e.clientX < r.right && e.clientY > r.top && e.clientY < r.bottom; }
function throwWood(i, from) {
  get('/fw?w=' + i);
  if (navigator.vibrate) navigator.vibrate([12, 40, 25]);
  setTimeout(() => woodSound(i), 850);
  if (!from) return;
  const p = from.querySelector('.piece'), r = p.getBoundingClientRect(), t = $('led').getBoundingClientRect();
  const f = p.cloneNode(true);
  f.className = 'piece fly'; f.style.left = r.left + 'px'; f.style.top = r.top + 'px'; f.style.width = r.width + 'px';
  document.body.appendChild(f);
  requestAnimationFrame(() => requestAnimationFrame(() => {
    f.style.transform = 'translate(' + (t.left + t.width / 2 - r.left - r.width / 2) + 'px,' + (t.top + t.height * 0.7 - r.top) + 'px) rotate(' + (Math.random() * 60 - 30) + 'deg) scale(.6)';
    f.style.opacity = '0';
  }));
  setTimeout(() => f.remove(), 700);
}

// the LEDs, live
const cv = $('led'), cx = cv.getContext('2d');
let frameBusy = 0;
function drawLeds(f) {
  const z = cv.width / 16;
  cx.fillStyle = '#000'; cx.fillRect(0, 0, cv.width, cv.height);
  for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) {
    const o = (y * 16 + x) * 6;
    let r = 0, g = 0, b = 0;
    if (f) { r = parseInt(f.substr(o, 2), 16); g = parseInt(f.substr(o + 2, 2), 16); b = parseInt(f.substr(o + 4, 2), 16); }
    const lit = r + g + b > 40;
    cx.shadowBlur = lit ? z * 0.9 : 0;
    cx.shadowColor = 'rgb(' + r + ',' + g + ',' + b + ')';
    cx.fillStyle = f ? 'rgb(' + Math.max(r, 16) + ',' + Math.max(g, 9) + ',' + Math.max(b, 6) + ')' : '#1a0d06';
    cx.beginPath(); cx.arc((x + 0.5) * z, (y + 0.5) * z, z * 0.38, 0, 7); cx.fill();
  }
  cx.shadowBlur = 0;
}
drawLeds(null);
function frame() {
  if (document.hidden || frameBusy || s.app != 5) return;
  frameBusy = 1;
  fetch('/mf', {cache: 'no-store'}).then(r => r.json()).then(j => { if (j.on && j.sc == 200) drawLeds(j.f); })
    .catch(() => {}).finally(() => { frameBusy = 0; });
}
setInterval(frame, 130);
setInterval(() => { if (!document.hidden && !sliding) get('/fs'); }, 1000);
get('/fs');

$('light').onclick = () => fetch('/a?app=5', {cache: 'no-store'}).then(() => get('/fs'));
$('out').onclick = () => fetch('/stop', {cache: 'no-store'}).then(() => get('/fs'));
$('poke').onclick = () => { get('/fx?poke=1'); crackBurst(10); if (navigator.vibrate) navigator.vibrate(20); };
let blowT = null, blowAt = 0;
// held: it starts as a soft breath (the embers glow) and gets harder (the flames go up)
const blowS = () => Math.min(100, 20 + Math.floor((Date.now() - blowAt) / 18));
const blowOn = e => { e.preventDefault(); blowAt = Date.now(); $('blow').classList.add('on'); fetch('/fx?blow=1&s=' + blowS()); blowT = setInterval(() => fetch('/fx?blow=1&s=' + blowS()), 250); whoosh(0.6); };
const blowOff = () => { $('blow').classList.remove('on'); clearInterval(blowT); blowT = null; };
$('blow').addEventListener('pointerdown', blowOn);
['pointerup', 'pointerleave', 'pointercancel'].forEach(ev => $('blow').addEventListener(ev, blowOff));
$('mm').onclick = () => get('/fx?mm=1');
$('logs').onclick = () => get('/fset?logs=' + (s.logs ? 0 : 1));
$('keep').onclick = () => get('/fset?keep=' + (s.keep ? 0 : 1));
$('sigen').onclick = () => get('/fset?sig=' + (s.sigEn ? 0 : 1));
$('turn').onclick = () => get('/fset?orient=' + ((s.orient || 0) ^ 4));

// THE MICROPHONE: blowing on the phone. It needs https: on the board's own page (http) the button opens the same
// page on error.blue, which reaches the board through error.blue (its id and home code come in /fs).
// Each 40 ms: loudness over the room's own noise (strength), the spectrum's centre (a hissy or a deep breath),
// and whether it is wind (much low rumble, or noise-like) rather than a voice. A new puff (after a pause) is a whoosh.
let mic = null, micOn = false;
$('msens').value = +(store('msens') || 6); $('msens_o').textContent = $('msens').value;
$('msens').oninput = () => { $('msens_o').textContent = $('msens').value; store('msens', $('msens').value); };
async function micStart() {
  if (location.protocol !== 'https:') {
    if (!s.rid || !s.home) { $('mich').textContent = 'The board is not on error.blue yet: wait a moment and try again.'; return; }
    location.href = 'https://error.blue/c3/fire/?id=' + encodeURIComponent(s.rid) + '&home=' + encodeURIComponent(s.home);
    return;
  }
  try {
    const st = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: false, noiseSuppression: false, autoGainControl: false } });
    const mac = new (window.AudioContext || window.webkitAudioContext)();
    await mac.resume();
    const an = mac.createAnalyser();
    an.fftSize = 1024; an.smoothingTimeConstant = 0;
    mac.createMediaStreamSource(st).connect(an);
    mic = { st, mac, an, td: new Float32Array(an.fftSize), fd: new Float32Array(an.frequencyBinCount), floor: -55, loud: 0, quiet: 99, sent: 0, puff: false, hiss: 50 };
    mic.timer = setInterval(micTick, 40);
    micOn = true;
    if (rumble && ac) rumble.gain.setTargetAtTime(0, ac.currentTime, 0.1);   // the phone's own fire sound would blow too
    $('mic').textContent = 'LISTENING... (tap to stop)'; $('mic').classList.add('on');
  } catch (e) { $('mich').textContent = 'No microphone: ' + (e && e.message || e) + '. Allow the microphone for error.blue in the settings.'; }
}
function micStop() {
  if (!mic) return;
  clearInterval(mic.timer); mic.st.getTracks().forEach(t => t.stop()); mic.mac.close();
  mic = null; micOn = false;
  $('mic').textContent = 'BLOW INTO THE MICROPHONE'; $('mic').classList.remove('on');
  $('micl').style.width = '0%'; $('mico').textContent = '';
}
$('mic').onclick = () => { if (mic) micStop(); else micStart(); };
function micTick() {
  const m = mic;
  m.an.getFloatTimeDomainData(m.td); m.an.getFloatFrequencyData(m.fd);
  let sum = 0;
  for (let i = 0; i < m.td.length; i++) sum += m.td[i] * m.td[i];
  const db = 10 * Math.log10(sum / m.td.length + 1e-12);
  const hz = m.mac.sampleRate / m.an.fftSize;
  let tot = 0, lo = 0, cen = 0, lg = 0, am = 0, n = 0;
  for (let i = 1; i < m.fd.length; i++) {
    const f = i * hz;
    if (f > 8000) break;
    const p = Math.pow(10, m.fd[i] / 10);
    tot += p; cen += p * f;
    if (f < 500) lo += p;
    if (f > 150 && f < 4000) { lg += Math.log(p + 1e-20); am += p; n++; }
  }
  const flat = n ? Math.exp(lg / n) / (am / n + 1e-20) : 0;
  const sens = +$('msens').value;
  if (db < m.floor) m.floor = db; else if (!m.loud) m.floor += (db - m.floor) * 0.01;   // the room's own noise
  const over = db - m.floor - (24 - sens * 1.8);
  const wind = tot > 0 && (lo / tot > 0.35 || flat > 0.25);
  const on = over > 0 && wind;
  if (on) m.loud++; else { if (m.loud) m.quiet = 0; m.loud = 0; m.quiet++; }
  const k = Math.max(0, Math.min(1, over / 25));
  const centre = tot > 0 ? cen / tot : 300;
  m.hiss += (Math.max(0, Math.min(100, (Math.log2(centre) - Math.log2(250)) / 4 * 100)) - m.hiss) * 0.3;   // 250 Hz deep .. 4 kHz hissy
  $('micl').style.width = Math.round(k * 100) + '%';
  $('mico').textContent = m.loud >= 2 ? (k > 0.6 ? 'STRONG' : k > 0.25 ? 'BLOWING' : 'SOFT') + (m.hiss > 60 ? ' HISS' : m.hiss < 35 ? ' DEEP' : '') : '';
  if (m.loud == 2 && m.quiet >= 4) m.puff = true;       // a new breath (2 ticks on, after 160 ms off): a whoosh
  if (m.loud >= 2 && (m.puff || Date.now() - m.sent > 120)) {
    const sv = Math.max(1, Math.round(Math.pow(k, 0.8) * 100));
    fetch('/fx?blow=1&s=' + sv + '&f=' + Math.round(m.hiss) + '&h=300' + (m.puff ? '&p=1' : ''), { cache: 'no-store' }).catch(() => {});
    m.puff = false; m.sent = Date.now();
  }
}

// the sound, made on this phone
let ac = null, snd = false, rumble = null, master = null, vol = +(store('fvol') || 6);
$('vol').value = vol; $('vol_o').textContent = vol;
$('vol').oninput = () => { vol = +$('vol').value; $('vol_o').textContent = vol; store('fvol', vol); if (master) master.gain.value = vol / 10; };
function noiseBuf(sec, shape) {
  const n = Math.floor(ac.sampleRate * sec), b = ac.createBuffer(1, n, ac.sampleRate), d = b.getChannelData(0);
  for (let i = 0; i < n; i++) d[i] = (Math.random() * 2 - 1) * shape(i / n);
  return b;
}
function play(buf, type, freq, q, gain, when) {
  const s0 = ac.createBufferSource(), f = ac.createBiquadFilter(), g = ac.createGain();
  s0.buffer = buf; f.type = type; f.frequency.value = freq; f.Q.value = q; g.gain.value = gain;
  s0.connect(f); f.connect(g); g.connect(master); s0.start(ac.currentTime + (when || 0));
  return f;
}
function crack(v) { if (!ac || micOn) return; play(noiseBuf(0.003 + Math.random() * 0.02, x => Math.pow(1 - x, 3)), 'bandpass', 1200 + Math.random() * 4000, 0.7, (0.1 + Math.random() * 0.5) * (v || 1)); }
function crackBurst(n, v) { if (!snd || !ac) return; for (let i = 0; i < n; i++) setTimeout(() => crack(v || 1.3), i * 25 + Math.random() * 60); }
function whoosh(v) {
  if (!snd || !ac || micOn) return;
  const f = play(noiseBuf(1.2, x => Math.sin(Math.PI * x)), 'lowpass', 300, 1, v || 0.8);
  f.frequency.setValueAtTime(300, ac.currentTime); f.frequency.exponentialRampToValueAtTime(2500, ac.currentTime + 0.5);
}
function thud() {
  if (!snd || !ac) return;
  const o = ac.createOscillator(), g = ac.createGain();
  o.frequency.setValueAtTime(110, ac.currentTime); o.frequency.exponentialRampToValueAtTime(40, ac.currentTime + 0.25);
  g.gain.setValueAtTime(0.7, ac.currentTime); g.gain.exponentialRampToValueAtTime(0.001, ac.currentTime + 0.35);
  o.connect(g); g.connect(master); o.start(); o.stop(ac.currentTime + 0.4);
}
let pops = 0;
function woodSound(i) {
  if (i == 6) { whoosh(1.1); crackBurst(6); return; }
  thud();
  crackBurst(i == 0 ? 10 : i == 7 ? 14 : 5);
  if (i == 3) pops = 30;                                 // a pine cone pops for half a minute
  if (i == 7) pops = 20;
}
function crackLoop() {
  if (snd && ac && s.app == 5) {
    const fuel = Math.min(1.3, (s.fuel || 50) / 100);
    if (Math.random() < 0.3 * fuel + 0.04) crack();
    if (Math.random() < 0.04 * fuel) for (let i = 0; i < 3; i++) setTimeout(crack, i * 30 + Math.random() * 40);
    if (pops > 0 && Math.random() < 0.06) crack(2.2);
    if (rumble) rumble.gain.setTargetAtTime(micOn ? 0 : (0.12 + 0.25 * fuel) * (s.dying ? 0.4 : 1), ac.currentTime, 0.5);
  } else if (rumble && ac) rumble.gain.setTargetAtTime(0, ac.currentTime, 0.3);
  setTimeout(crackLoop, 50 + Math.random() * 110);
}
setInterval(() => { if (pops > 0) pops--; }, 1000);
$('snd').onclick = () => {
  snd = !snd;
  $('snd').classList.toggle('on', snd);
  if (snd && !ac) {
    ac = new (window.AudioContext || window.webkitAudioContext)();
    master = ac.createGain(); master.gain.value = vol / 10; master.connect(ac.destination);
    let last = 0;
    const len = ac.sampleRate * 3, b = ac.createBuffer(1, len, ac.sampleRate), d = b.getChannelData(0);
    for (let i = 0; i < len; i++) { last = (last + 0.02 * (Math.random() * 2 - 1)) / 1.02; d[i] = last * 3.5; }
    const src = ac.createBufferSource(), lp = ac.createBiquadFilter();
    src.buffer = b; src.loop = true; lp.type = 'lowpass'; lp.frequency.value = 380;
    rumble = ac.createGain(); rumble.gain.value = 0;
    src.connect(lp); lp.connect(rumble); rumble.connect(master); src.start();
    crackLoop();
  }
  if (ac) { if (snd) ac.resume(); else rumble.gain.setTargetAtTime(0, ac.currentTime, 0.2); }
};
</script>
</body></html>)HTML";
