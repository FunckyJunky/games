// ============================================================================
//  MUSIC STUDIO: every setting for the music on the LEDs, and a live picture of them.
//  http://music.local/ (served by music.h)
// ============================================================================
#pragma once

static const char MUSIC_PAGE[] = R"HTML(<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>MUSIC MATRIX studio</title>
<style>
body{margin:0;background:#05020f;color:#cfc6ff;font:15px/1.5 ui-monospace,Consolas,Menlo,monospace;-webkit-user-select:none;user-select:none;-webkit-tap-highlight-color:transparent}
body:before{content:"";position:fixed;inset:0;background:radial-gradient(circle at 20% 0,#3a0d5c55,transparent 55%),radial-gradient(circle at 90% 30%,#0b4d7a44,transparent 50%);pointer-events:none}
main{position:relative;max-width:520px;margin:0 auto;padding:14px}
h1{font-size:24px;margin:6px 0 0;letter-spacing:4px;background:linear-gradient(90deg,#ff5fa8,#a066ff,#28c8f0,#5fffb0);-webkit-background-clip:text;background-clip:text;color:transparent}
.sub{color:#7a6fa8;font-size:13px}
.box{border:1px solid #2c1f5a;border-radius:12px;padding:12px;margin:12px 0;background:#0b0620cc}
h2{font-size:13px;letter-spacing:2px;color:#a066ff;margin:0 0 6px}
b{color:#fff}
button{background:#1a1040;color:#ece6ff;border:1px solid #5a3fb0;border-radius:8px;padding:9px 11px;font:inherit;cursor:pointer;touch-action:manipulation}
button.on{background:linear-gradient(135deg,#ff5fa8,#a066ff);color:#0b0018;border-color:#ff8fc4;font-weight:bold}
.chips{display:flex;flex-wrap:wrap;gap:6px;margin:6px 0}.chips button{padding:7px 9px;font-size:12px}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:7px}
.tile{padding:10px 4px;font-weight:bold;font-size:12px;letter-spacing:1px}
.tile small{display:block;font-weight:normal;color:#9d92d0;font-size:10px;letter-spacing:0;line-height:1.3;margin-top:3px}
.tile.on small{color:#2a0a40}.tile.live,.chips button.live{box-shadow:0 0 0 2px #5fffb0}
.row{display:flex;gap:10px;align-items:center;margin:8px 0}
.row label{width:96px;color:#9d92d0;font-size:12px}
.row output{width:30px;text-align:right;color:#fff;font-size:13px}
input[type=range]{flex:1;accent-color:#a066ff}
.big{width:100%;padding:13px;font-weight:bold;letter-spacing:1px}
.two{display:flex;gap:8px}.two button{flex:1}
.ctl{display:grid;grid-template-columns:repeat(5,1fr);gap:6px;margin:10px 0}.ctl button{font-size:18px;padding:10px 0}
.np{color:#fff;font-size:19px;font-weight:bold;word-break:break-word}
.bar{height:10px;border:1px solid #2c1f5a;border-radius:6px;overflow:hidden;flex:1}.bar i{display:block;height:100%;width:0;background:linear-gradient(90deg,#28c8f0,#a066ff,#ff5fa8)}
.bar.v i{background:linear-gradient(90deg,#5fffb0,#fd4,#ff5f5f)}
.row small{color:#9d92d0;font-size:12px;min-width:40px;text-align:center}
#led{width:100%;aspect-ratio:1;display:block;border-radius:10px;background:#000}
.pv{position:relative}.pv .off[hidden]{display:none}.pv .off{position:absolute;inset:0;display:flex;align-items:center;justify-content:center;text-align:center;padding:20px;color:#9d92d0;background:#000a}
.scn{display:flex;justify-content:space-between;align-items:center;margin-top:8px}
.dot{width:14px;height:14px;border-radius:50%;background:#2c1f5a;display:inline-block;vertical-align:middle;transition:background .08s}
.dot.hit{background:#ff5fa8;box-shadow:0 0 12px #ff5fa8}
#tap{background:#2a1450;border-color:#a066ff;padding:20px;margin-top:8px}#tap.hit{background:#a066ff;color:#000}
.hint{color:#7a6fa8;font-size:12px;margin:4px 0}
a{color:#28c8f0}
</style></head><body><main>
<h1>MUSIC STUDIO</h1><div class="sub">MUSIC MATRIX &middot; 16x16 LEDs &middot; your iPhone's music as an effect extravaganza</div>
<a href="/device"><button class="big" style="margin-top:10px">DEVICE: ROTATE, PANEL, POWER, BLUETOOTH, WIFI</button></a>

<div class="box">
  <div class="pv"><canvas id="led" width="320" height="320"></canvas><div class="off" id="off" hidden>The LEDs show something else now.<br>Tap SHOW IT ON THE LEDS.</div></div>
  <div class="scn"><span>NOW: <b id="nowsc">-</b></span><span><span id="bpmt">-</span> BPM <span class="dot" id="dot"></span></span></div>
  <button class="big" id="show" style="margin-top:10px">SHOW IT ON THE LEDS</button>
  <div class="chips"><button id="announce">ANNOUNCE A NEW SONG IN BIG LETTERS</button><button id="rnd">RANDOM LOOK FOR EVERY SONG</button></div>
</div>

<div class="box">
  <h2 id="link">...</h2><div class="hint" id="help"></div>
  <div class="np" id="title">&nbsp;</div><div class="sub" id="artist">&nbsp;</div>
  <div class="row"><small id="pos">0:00</small><div class="bar"><i id="pbar"></i></div><small id="dur">0:00</small></div>
  <div class="row"><small>VOL</small><div class="bar v"><i id="vbar"></i></div><small id="vtxt">-</small></div>
  <div class="ctl"><button data-c="6">&minus;</button><button data-c="4">&#9198;</button><button data-c="2">&#9199;</button><button data-c="3">&#9197;</button><button data-c="5">+</button></div>
</div>

<div class="box">
  <h2>SCENE</h2>
  <div class="chips" id="only3d"></div>
  <div class="hint">3D ONLY: AUTO, the RANDOMIZER and the BOOT button only go through the 3D scenes, and AUTO comes back to the GENERATOR every other turn.</div>
  <div class="grid" id="scenes"></div>
  <div id="autobox">
    <h2 style="margin-top:12px">AUTO GOES THROUGH</h2>
    <div class="chips" id="mask"></div>
    <div class="row"><label>BARS A SCENE</label><input type="range" min="1" max="32" id="bars"><output id="bars_o"></output></div>
    <div class="chips" id="shuffle"></div>
  </div>
</div>

<div class="box">
  <h2>FILTERS</h2>
  <div class="hint">Over every scene, as many as you like. AMOUNT: how strong. REACT: 0 keeps them steady, 10 moves them only with the music (the beat and how wild it is).</div>
  <h2 style="margin-top:8px">COLOUR</h2><div class="chips" id="fx0"></div>
  <h2>GRAPHIC</h2><div class="chips" id="fx1"></div>
  <h2>ANIMATION</h2><div class="chips" id="fx2"></div>
  <div class="row"><label>AMOUNT</label><input type="range" min="1" max="10" id="famt"><output id="famt_o"></output></div>
  <div class="row"><label>REACT</label><input type="range" min="0" max="10" id="freact"><output id="freact_o"></output></div>
  <h2 style="margin-top:10px">ROULETTE</h2>
  <div class="chips" id="froul"></div>
  <div class="hint">ROULETTE picks other filters every few bars; the ones on now light up green.</div>
  <button class="big" id="fxoff">NO FILTERS</button>
</div>

<div class="box">
  <h2>LOOK</h2>
  <div class="chips" id="mpal"></div>
  <div class="row"><label>BRIGHTNESS</label><input type="range" min="1" max="10" id="bright"><output id="bright_o"></output></div>
  <div class="row"><label>ENERGY</label><input type="range" min="1" max="10" id="energy"><output id="energy_o"></output></div>
  <div class="row"><label>BEAT PUNCH</label><input type="range" min="1" max="10" id="punch"><output id="punch_o"></output></div>
  <div class="row"><label>SPEED</label><input type="range" min="1" max="10" id="speed"><output id="speed_o"></output></div>
  <h2 style="margin-top:10px">RING ROUND THE EDGE</h2>
  <div class="chips" id="ring"></div>
</div>

<div class="box">
  <h2>PULSE ON THE BEAT</h2>
  <div class="chips" id="pulse"></div>
  <div class="row"><label>HOW MUCH</label><input type="range" min="1" max="10" id="depth"><output id="depth_o"></output></div>
  <div class="hint">BRIGHTNESS: it flares up on every beat and dims in between. SPEED: everything surges forward on the beat.
  PUNCH: accents like a drummer: the first beat of every bar hits hardest, the third a bit, the others softer.</div>
</div>

<div class="box">
  <h2>SURPRISE ME: THE RANDOMIZER</h2>
  <div class="two"><button id="rnd2">RANDOM FOR EVERY SONG</button><button id="shake">RANDOM NOW</button></div>
  <button class="big" id="undo" style="margin-top:8px">&#8630; BACK TO THE LOOK BEFORE</button>
  <h2 style="margin-top:12px">DURING A SONG TOO</h2>
  <div class="chips" id="revery"></div>
  <div class="row"><label>HOW WILD</label><input type="range" min="1" max="10" id="rwild"><output id="rwild_o"></output></div>
  <div class="hint">1: it only nudges your own settings a little. 10: anything goes.</div>
  <h2 style="margin-top:10px">HOW IT CHOOSES</h2>
  <div class="chips" id="rmood"></div>
  <div class="hint">FOLLOW THE SONG: fast, loud songs get wild scenes, filters and colours, slow, soft ones calm ones.
  SAME SONG, SAME LOOK: a song always gets its own look back.</div>
  <h2 style="margin-top:10px">WHAT IT MAY CHANGE</h2>
  <div class="chips" id="rwhat"></div>
  <h2 style="margin-top:10px">SCENES IT PICKS FROM</h2>
  <div class="chips" id="rsc"></div>
  <div class="chips"><button id="rscall">ALL</button><button id="rsccalm">THE CALM ONES</button><button id="rscwild">THE WILD ONES</button><button id="rscauto">SAME AS AUTO</button></div>
  <h2 style="margin-top:10px">FILTERS IT PICKS FROM</h2>
  <div class="chips" id="rfx"></div>
  <div class="chips"><button id="rfxall">ALL</button></div>
  <div class="row"><label>SONGS WITH FILTERS</label><input type="range" min="0" max="10" id="rfxch"><output id="rfxch_o"></output></div>
  <div class="row"><label>FILTERS AT ONCE</label><input type="range" min="1" max="4" id="rfxmax"><output id="rfxmax_o"></output></div>
  <div class="hint">SONGS WITH FILTERS: 0 none, 10 every song. ROULETTE (under FILTERS) picks from these filters too.
  The song name announcement, coming on by itself and the randomizer's own settings are never changed.</div>
</div>

<div class="box">
  <h2>WORDS</h2>
  <div class="hint">The letters, shapes, colours and patterns come from the words of the song. "Unknown Artist" and the like are left out.</div>
  <div class="chips" id="words"></div>
  <div class="hint" id="wordsrc">&nbsp;</div>
  <h2 style="margin-top:10px">NEXT LETTER</h2>
  <div class="chips" id="pace"></div>
  <h2 style="margin-top:10px">SONG NAME ANNOUNCED (big white letters)</h2>
  <div class="chips" id="banner"></div>
</div>

<div class="box">
  <h2>REACTS TO</h2>
  <div class="chips" id="react"></div>
  <div class="hint">VOLUME: the louder your iPhone, the wilder. SONG PROGRESS: it builds up to a finale and the colours drift. Always: the tempo drives everything, on the beat.</div>
</div>

<div class="box">
  <h2>TEMPO <span class="sub" id="src"></span></h2>
  <button class="big" id="tap">TAP ALONG ON THE BEAT</button>
  <div class="two" style="margin-top:8px"><button id="half">&divide; 2</button><button id="dbl">&times; 2</button><button id="re">LOOK IT UP</button></div>
  <div class="two" style="margin-top:8px"><button id="early">&#9664; BEAT EARLIER</button><button id="late">BEAT LATER &#9654;</button></div>
  <div class="hint">Tap at least 4 times on the beat: the matrix takes the tempo and where the beat falls.</div>
</div>

<div class="box" hidden>
  <h2>COMES ON BY ITSELF</h2>
  <div class="chips"><button id="mauto">WHEN MUSIC STARTS PLAYING</button></div>
  <div class="row"><label>BACK AFTER</label><input type="range" min="5" max="240" step="5" id="back"><output id="back_o"></output></div>
  <div class="hint">Seconds without music before it goes back to what was on.</div>
</div>

<button class="big" id="reset">ALL SETTINGS BACK TO NORMAL</button>
<p class="sub">BOOT button on the board: click = turn the picture 90&deg;, double-click = next scene, triple-click = play / pause. Hold it 3 s for the WiFi setup. <a href="/device">DEVICE settings</a></p>
</main>
<script>
const $ = id => document.getElementById(id);
const SC = ['AUTO', 'SWARM', 'SPIN', 'SHAPES', 'TUNNEL', 'MARQUEE', 'FIREWORKS', 'EQUALIZER', 'KALEIDO', 'GALAXY', 'WAVES', 'SLOT', 'FIRE TEXT', 'LIFE', 'RADAR',
  'SYNTHWAVE', 'HYPERCUBE', 'HELIX', 'GLOBE', 'ATOM', 'CASSETTE', 'VINYL', 'SPIRO', 'QUASI', 'WHIRL', 'RULES', 'GENERATOR'];
const SC3D = [2, 3, 4, 15, 16, 17, 18, 19, 26];   // 3D ONLY
const SD = ['a new scene every few bars', 'particles fly into the letters', '3D letters turn on the beat', 'a 3D solid for each word',
  'letters fly at you', 'the names scroll, letters hop', 'rockets burst into letters', 'bars shaped by the letters',
  'mirrors: one per letter', 'an arm for every letter', 'the letters set the curves', 'the word rolls in: jackpot',
  'the letters burn', 'game of life, seeded by letters', 'a sweep a bar shows the letter',
  'neon hills, the letters raise them', 'a 4D cube folds on the beat', 'a DNA twist, a rung per letter', 'the word wraps a planet',
  'an electron for every letter', 'the tape runs as the song plays', 'the arm follows the song', 'spirographs that never repeat',
  'quasicrystal waves, never the same', 'polygons whirl inward', 'a new automaton rule every bar',
  'new 3D shapes from the song\'s name, morphing on the beat'];
const FXN = ['HUE DRIFT', 'NEON', 'DUOTONE', 'THERMAL', 'INVERT', 'MIRROR', 'QUAD', 'PIXELS', 'GLITCH', 'SCANLINES',
  'TRAILS', 'ZOOM', 'SPIN', 'WOBBLE', 'FEEDBACK'];
const ROUL = [0, 4, 8, 16];
const RWN = ['SCENE', 'AUTO SET', 'COLOURS', 'ENERGY', 'PUNCH', 'SPEED', 'PULSE', 'RING', 'WORDS', 'LETTER PACE', 'FILTERS', 'BRIGHTNESS', 'REACTS TO'];
const REV = [0, 8, 16, 32, 64];
const SCL = [1, 1, 1, 0, 2, 1, 2, 2, 1, 0, 0, 1, 1, 1, 0, 2, 2, 1, 0, 1, 0, 0, 0, 1, 2, 2, 1];   // 0 calm, 1 lively, 2 wild
const scMask = f => { let b = 0; for (let i = 1; i < SC.length; i++) if (f(SCL[i])) b |= 1 << i; return b; };
const PALS = ['SONG\'S OWN', 'RAINBOW', 'FIRE', 'OCEAN', 'NEON', 'FOREST', 'SUNSET', 'DOS', 'ICE'];
const LINK = ['NO BLUETOOTH IN THIS FIRMWARE', 'NOT CONNECTED TO YOUR IPHONE', 'CONNECTING...', 'CONNECTED'];
const HELP = ['Build it with the esp32 board package and the NimBLE-Arduino library.',
  'On your iPhone: Settings → Bluetooth, tap MUSIC MATRIX (or the name you gave it), then Pair. After that it connects by itself.',
  'If your iPhone asks to pair: tap Pair.', ''];
const SRC = ['(guessed: tap along to set it)', '(looked up for this song)', '(set by you)'];
let m = {set: {}}, mAt = 0, sliding = '', timers = {};
const fmt = s => { s = Math.max(0, Math.floor(s || 0)); return Math.floor(s / 60) + ':' + String(s % 60).padStart(2, '0'); };
const get = p => fetch(p, {cache: 'no-store'}).then(r => r.json()).then(show).catch(() => {});
function chips(id, names, onclick) {
  names.forEach((n, i) => { const b = document.createElement('button'); b.textContent = n; b.onclick = () => onclick(i, b); $(id).appendChild(b); });
}
function mark(id, f) { $(id).querySelectorAll('button').forEach((b, i) => b.classList.toggle('on', !!f(i))); }

// scene tiles
SC.forEach((n, i) => {
  const b = document.createElement('button');
  b.className = 'tile';
  b.innerHTML = n + '<small>' + SD[i] + '</small>';
  b.onclick = () => get('/mset?scene=' + i);
  $('scenes').appendChild(b);
});
chips('only3d', ['ALL SCENES', '3D ONLY'], i => get('/mset?only3d=' + i));
chips('mask', SC.slice(1), i => get('/mset?mask=' + ((m.set.mask ^ (2 << i)) || (2 << i))));
chips('shuffle', ['IN ORDER', 'SHUFFLED'], i => get('/mset?shuffle=' + i));
chips('mpal', PALS, i => get('/mset?mpal=' + i));
chips('ring', ['OFF', 'PROGRESS', 'PROGRESS + BEAT', 'BEAT COMET'], i => get('/mset?ring=' + i));
chips('words', ['TITLE', 'ARTIST', 'ALBUM'], i => get('/mset?words=' + ((m.set.words ^ (1 << i)) || (1 << i))));
const PACE = [0, 1, 2, 4];
chips('pace', ['BY THE TEMPO', 'EVERY BEAT', 'EVERY 2 BEATS', 'EVERY BAR'], i => get('/mset?pace=' + PACE[i]));
chips('banner', ['NEVER', 'WHEN A SONG STARTS', 'EVERY MINUTE'], i => get('/mset?banner=' + i));
chips('pulse', ['BRIGHTNESS', 'SPEED', 'PUNCH ACCENTS'], i => get('/mset?pulse=' + (m.set.pulse ^ (1 << i))));
chips('react', ['VOLUME', 'SONG PROGRESS', 'FLASH EVERY BAR'], i => get('/mset?react=' + (m.set.react ^ (1 << i))));
[0, 1, 2].forEach(g => chips('fx' + g, FXN.slice(g * 5, g * 5 + 5), i => get('/mset?froul=0&fx=' + ((m.set.fx || 0) ^ (1 << (g * 5 + i))))));
chips('froul', ['OFF', 'EVERY 4 BARS', 'EVERY 8 BARS', 'EVERY 16 BARS'], i => get('/mset?froul=' + ROUL[i]));
$('fxoff').onclick = () => get('/mset?fx=0&froul=0');
chips('revery', ['NO', 'EVERY 8 BARS', 'EVERY 16 BARS', 'EVERY 32 BARS', 'EVERY 64 BARS'], i => get('/mset?revery=' + REV[i]));
chips('rmood', ['FOLLOW THE SONG', 'SAME SONG, SAME LOOK'], i => get('/mset?rmood=' + ((m.set.rmood || 0) ^ (1 << i))));
chips('rwhat', RWN, i => get('/mset?rwhat=' + ((m.set.rwhat || 0) ^ (1 << i))));
chips('rsc', SC.slice(1), i => get('/mset?rsc=' + (((m.set.rsc || 0) ^ (2 << i)) || (2 << i))));
chips('rfx', FXN, i => get('/mset?rfx=' + (((m.set.rfx || 0) ^ (1 << i)) || (1 << i))));
$('rscall').onclick = () => get('/mset?rsc=' + scMask(l => true));
$('rsccalm').onclick = () => get('/mset?rsc=' + scMask(l => l == 0));
$('rscwild').onclick = () => get('/mset?rsc=' + scMask(l => l == 2));
$('rscauto').onclick = () => get('/mset?rsc=' + (m.set.mask || scMask(l => true)));
$('rfxall').onclick = () => get('/mset?rfx=' + ((1 << FXN.length) - 1));
$('undo').onclick = () => get('/mset?undo=1');
const SLIDERS = ['bars', 'bright', 'energy', 'punch', 'speed', 'back', 'depth', 'famt', 'freact', 'rwild', 'rfxch', 'rfxmax'];
for (const k of SLIDERS) {
  const r = $(k);
  r.oninput = () => {
    sliding = k; $(k + '_o').textContent = r.value;
    clearTimeout(timers[k]);
    timers[k] = setTimeout(() => get('/mset?' + k + '=' + r.value).then(() => { if (sliding == k) sliding = ''; }), 200);
  };
}

function show(j) {
  if (!j || j.link === undefined) return;
  m = j; mAt = Date.now();
  const s = j.set;
  $('link').textContent = LINK[j.link] + (j.link == 3 && j.player ? ' · ' + j.player.toUpperCase() : '');
  $('help').textContent = j.link == 3 && !j.title && !j.artist ? 'Play something on your iPhone: Apple Music, Spotify, YouTube, a podcast...' : HELP[j.link];
  $('title').textContent = j.title || (j.link == 3 ? 'Nothing playing' : ' ');
  $('artist').textContent = [j.artist, j.album].filter(x => x).join(' · ') || ' ';
  $('wordsrc').textContent = [s.words & 1 ? j.title : '', s.words & 2 ? j.artist : '', s.words & 4 ? j.album : ''].filter(x => x).join(' · ') || ' ';
  $('vbar').style.width = (j.vol >= 0 ? j.vol * 100 : 0) + '%';
  $('vtxt').textContent = j.vol >= 0 ? Math.round(j.vol * 100) + '%' : '-';
  $('bpmt').textContent = Math.round(j.bpm);
  $('src').textContent = SRC[j.src] || '';
  const o3 = !!s.only3d;
  document.querySelectorAll('#scenes .tile').forEach((b, i) => { b.classList.toggle('on', j.scene == i); b.classList.toggle('live', j.now == i && j.scene == 0);
    b.style.opacity = o3 && i && !SC3D.includes(i) ? '.35' : ''; });
  mark('only3d', i => (o3 ? 1 : 0) == i);
  $('nowsc').textContent = j.now >= 0 ? (j.scene == 0 ? 'AUTO · ' : '') + SC[j.now] + (j.now == 26 && j.gen ? ' · ' + j.gen : '') : (j.app == 6 ? '...' : 'NOT ON THE LEDS');
  $('autobox').style.display = j.scene == 0 ? '' : 'none';
  mark('mask', i => s.mask & (2 << i));
  mark('shuffle', i => s.shuffle == i);
  mark('mpal', i => j.mpal == i);
  mark('ring', i => s.ring == i);
  mark('words', i => s.words & (1 << i));
  mark('pace', i => s.pace == PACE[i]);
  mark('banner', i => s.banner == i);
  mark('react', i => s.react & (1 << i));
  for (const k of SLIDERS) if (sliding != k && s[k] !== undefined) { $(k).value = s[k]; $(k + '_o').textContent = s[k]; }
  [0, 1, 2].forEach(g => $('fx' + g).querySelectorAll('button').forEach((b, i) => {
    const bit = 1 << (g * 5 + i);
    b.classList.toggle('on', !s.froul && !!(s.fx & bit));
    b.classList.toggle('live', !!s.froul && !!(j.fxl & bit));
  }));
  mark('froul', i => (s.froul || 0) == ROUL[i]);
  mark('revery', i => (s.revery || 0) == REV[i]);
  mark('rmood', i => s.rmood & (1 << i));
  mark('rwhat', i => s.rwhat & (1 << i));
  mark('rsc', i => s.rsc & (2 << i));
  mark('rfx', i => s.rfx & (1 << i));
  $('undo').style.opacity = j.undo ? 1 : 0.4;
  mark('pulse', i => s.pulse & (1 << i));
  $('announce').classList.toggle('on', s.banner > 0);
  $('announce').textContent = s.banner ? 'NEW SONG IS ANNOUNCED IN BIG LETTERS' : 'NO SONG NAME ANNOUNCEMENT';
  for (const id of ['rnd', 'rnd2']) $(id).classList.toggle('on', !!s.rnd);
  $('rnd').textContent = s.rnd ? 'RANDOM LOOK FOR EVERY SONG: ON' : 'RANDOM LOOK FOR EVERY SONG: OFF';
  $('mauto').classList.toggle('on', !!j.mauto);
  $('show').classList.toggle('on', j.app == 6);
  $('show').textContent = j.app == 6 ? 'IT IS ON THE LEDS' : 'SHOW IT ON THE LEDS';
  tick();
}
function tick() {
  if (!m.link) return;
  let p = m.pos + (m.st == 1 ? (Date.now() - mAt) / 1000 * (m.rate || 1) : 0);
  if (m.dur) p = Math.min(p, m.dur);
  $('pbar').style.width = (m.dur ? p / m.dur * 100 : 0) + '%';
  $('pos').textContent = fmt(p);
  $('dur').textContent = m.dur ? fmt(m.dur) : '-';
}
setInterval(tick, 250);

// the LEDs, live
const cv = $('led'), cx = cv.getContext('2d');
let lastBeat = -1, frameBusy = 0;
function drawLeds(f) {
  const s = cv.width / 16;
  cx.fillStyle = '#000'; cx.fillRect(0, 0, cv.width, cv.height);
  for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) {
    const o = (y * 16 + x) * 6;
    let r = 0, g = 0, b = 0;
    if (f) { r = parseInt(f.substr(o, 2), 16); g = parseInt(f.substr(o + 2, 2), 16); b = parseInt(f.substr(o + 4, 2), 16); }
    const lit = r + g + b > 40;
    cx.shadowBlur = lit ? s * 0.8 : 0;
    cx.shadowColor = 'rgb(' + r + ',' + g + ',' + b + ')';
    cx.fillStyle = lit || f ? 'rgb(' + Math.max(r, 14) + ',' + Math.max(g, 10) + ',' + Math.max(b, 22) + ')' : '#100a24';
    cx.beginPath(); cx.arc((x + 0.5) * s, (y + 0.5) * s, s * 0.38, 0, 7); cx.fill();
  }
  cx.shadowBlur = 0;
}
drawLeds(null);
function frame() {
  if (document.hidden || frameBusy) return;
  frameBusy = 1;
  fetch('/mf', {cache: 'no-store'}).then(r => r.json()).then(j => {
    $('off').hidden = j.on;
    if (j.on) drawLeds(j.f);
    if (j.on && j.b != lastBeat) { lastBeat = j.b; $('dot').classList.add('hit'); setTimeout(() => $('dot').classList.remove('hit'), 90); }
  }).catch(() => {}).finally(() => { frameBusy = 0; });
}
setInterval(frame, 130);
setInterval(() => { if (!document.hidden && !sliding) get('/ms'); }, 1000);
get('/ms');

document.querySelectorAll('[data-c]').forEach(b => b.onclick = () => { get('/mc?c=' + b.dataset.c); if (navigator.vibrate) navigator.vibrate(8); });
$('show').onclick = () => fetch('/a?app=6', {cache: 'no-store'}).then(() => get('/ms'));
$('mauto').onclick = () => get('/mset?mauto=' + (m.mauto ? 0 : 1));
$('announce').onclick = () => get('/mset?banner=' + (m.set.banner ? 0 : 1));
$('rnd').onclick = $('rnd2').onclick = () => get('/mset?rnd=' + (m.set.rnd ? 0 : 1));
$('shake').onclick = () => get('/mset?shake=1');
$('tap').addEventListener('pointerdown', e => {
  e.preventDefault();
  get('/mt?tap=1');
  $('tap').classList.add('hit');
  setTimeout(() => $('tap').classList.remove('hit'), 110);
  if (navigator.vibrate) navigator.vibrate(15);
});
$('half').onclick = () => get('/mt?x=h');
$('dbl').onclick = () => get('/mt?x=2');
$('re').onclick = () => get('/mt?re=1');
$('early').onclick = () => get('/mt?n=-1');
$('late').onclick = () => get('/mt?n=1');
$('reset').onclick = () => { if (confirm('All music settings back to normal?')) get('/mset?reset=1&scene=0&mpal=0&mauto=1'); };
</script>
</body></html>)HTML";
