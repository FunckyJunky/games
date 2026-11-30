// NEWS: the morning paper on the ERROR-CUBE (and NEWS-CUBE, which starts in it).
// Every morning at about 06:00 a new paper lands on error.blue (public/news/today.json, made by a scheduled task:
// esp32/NewsCube/DAILY.md): the news, each story as a little game; things to learn; and a brand-new game of the day
// (a JavaScript file, loaded with new Function: no new firmware needed). The weather is live (/api/news/weather).
//
// Pages (swipe left / right, or - / +):
//   COVER     good morning, the date, the weather now, today's line, how far you are
//   WEATHER   a timeline you drag through (temperature, rain, sun and night, 48 hours) and the next 5 days
//   NEWS      each story: PLAY its game (quiz, true or false, guess the number, put in order, word scramble, catch),
//             then read it. Or JUST READ
//   LEARN     cool things to learn, the same way
//   GAME      today's own game
//   SCORE     today's points, your streak
// The weather sits at the top of every page. Hold - : back to the cover (on the cover: leave).
// Runs in Duktape (ES5): no let / const / arrow functions / template strings.

var APPV = '1.0';
var PLACE = { name: 'MUHLENFLIESS', lat: 52.149, lon: 12.846 };     // the paper can say another place

var CY = 0x45f0ff, PK = 0xff4fd8, YE = 0xffd23a, GR = 0x39ff7a, BL = 0x4f8cff, GY = 0x8a96a3, OR = 0xff8a3a, SKYC = 0x0d1a26;
var NIGHTC = 0x05070c;

var T = 0;                                  // ms since start
var pack = null, packBusy = false, packTry = -1e9, packMsg = 'PRINTING TODAY\'S PAPER', packErr = '';
var wx = null, wxBusy = false, wxAt = -1e9, wxTry = -1e9, wxErr = '';
var DG = null, dgErr = '', dgBusy = false, dgFor = '', dgOver = 0, dgResult = -1;
var pages = [], cur = 0, from = -1, slideAt = -1e9, slideDir = 1;
var prog = { date: '', pts: {}, v: {}, game: -1 }, streak = { last: '', n: 0 };
var mode = 'browse';                        // browse | play | dg
var play = null, playPage = null;
var drag = null;                            // a finger on the screen: {x0, y0, x, y, at, kind}
var wxView = 6;                             // the weather timeline: hours from now at the middle line
var readOff = 0;                            // a story: lines scrolled
var OX = 0;                                 // pages slide: everything a page draws is moved by OX
var checkAt = 0, newPack = null;

// ------------------------------------------------------------------ drawing, moved by OX
function R(x, y, w, h, c) { rect(x + OX, y, w, h, c); }
function F(x, y, w, h, c) { frame(x + OX, y, w, h, c); }
function L(a, b, c, d, col) { line(a + OX, b, c + OX, d, col); }
function TH(a, b, c, d, t, col) { thick(a + OX, b, c + OX, d, t, col); }
function CI(x, y, r, c) { if (r > 0.6) circ(x + OX, y, r, c); }
function RI(x, y, r, c, t) { ring(x + OX, y, r, c, t || 2); }
function FA(x, y, w, h, c, a) { fade(x + OX, y, w, h, c, a); }
function TX(s, x, y, c, size, align, glow) { return text(s, x + OX, y, c, size || 1, align || 0, glow !== false); }
function BX(x, y, w, h, c) { box(x + OX, y, w, h, c); }

function clamp(v, a, b) { return v < a ? a : v > b ? b : v; }
function pad(n) { return (n < 10 ? '0' : '') + n; }
function ease(f) { f = clamp(f, 0, 1); return 1 - (1 - f) * (1 - f) * (1 - f); }
function rnd(n) { return Math.floor(Math.random() * n); }
function shuffle(a) { for (var i = a.length - 1; i > 0; i--) { var j = rnd(i + 1), t = a[i]; a[i] = a[j]; a[j] = t; } return a; }
function up(s) { return String(s == null ? '' : s).toUpperCase(); }

// the big letters only have plain A-Z: fold the rest (the small letters have them all)
var FOLD = { 'À': 'A', 'Á': 'A', 'Â': 'A', 'Ã': 'A', 'Ä': 'A', 'Å': 'A', 'Æ': 'AE', 'Ç': 'C', 'È': 'E', 'É': 'E', 'Ê': 'E', 'Ë': 'E',
  'Ì': 'I', 'Í': 'I', 'Î': 'I', 'Ï': 'I', 'Ñ': 'N', 'Ò': 'O', 'Ó': 'O', 'Ô': 'O', 'Õ': 'O', 'Ö': 'O', 'Ø': 'O', 'Ù': 'U', 'Ú': 'U',
  'Û': 'U', 'Ü': 'U', 'Ý': 'Y', 'ß': 'SS', 'Ł': 'L', 'Ś': 'S', 'Š': 'S', 'Ž': 'Z', 'Ź': 'Z', 'Ż': 'Z', 'Č': 'C', 'Ć': 'C', 'Ř': 'R',
  'Ő': 'O', 'Ű': 'U', 'Ğ': 'G', 'İ': 'I', 'Ş': 'S', 'Œ': 'OE', 'Ę': 'E', 'Ą': 'A', 'Ń': 'N', 'Ě': 'E', 'Ů': 'U', 'Ď': 'D', 'Ť': 'T',
  '\u2018': "'", '\u2019': "'", '\u201C': '"', '\u201D': '"', '\u2013': '-', '\u2014': '-', '\u2026': '...', '\u20AC': 'EUR' };
function big(s) {
  s = up(s); var o = '';
  for (var i = 0; i < s.length; i++) { var c = s.charAt(i); o += FOLD[c] !== undefined ? FOLD[c] : (c.charCodeAt(0) < 128 || c == '°' ? c : ''); }
  return o;
}

// words into lines of at most n letters
function wrap(s, n, max) {
  var w = String(s == null ? '' : s).replace(/\s+/g, ' ').replace(/^ | $/g, '').split(' '), out = [], l = '';
  for (var i = 0; i < w.length; i++) {
    var x = w[i];
    if (!x) continue;
    while (x.length > n) { if (l) { out.push(l); l = ''; } out.push(x.substr(0, n - 1) + '-'); x = x.substr(n - 1); }
    if (!l) l = x; else if (l.length + 1 + x.length <= n) l += ' ' + x; else { out.push(l); l = x; }
  }
  if (l) out.push(l);
  if (max && out.length > max) { out = out.slice(0, max); var e = out[max - 1]; out[max - 1] = (e.length > n - 3 ? e.substr(0, n - 3) : e) + '...'; }
  return out;
}
function cut(s, n) { s = String(s == null ? '' : s); return s.length > n ? s.substr(0, n - 1) + '.' : s; }

// ------------------------------------------------------------------ the date and time
function now() {
  var c = clock();
  if (c) return c;
  return null;
}
function ymd(c) { return c ? c.year + '-' + pad(c.mon) + '-' + pad(c.day) : ''; }
function today() { return ymd(now()); }
var DAYS = ['SUNDAY', 'MONDAY', 'TUESDAY', 'WEDNESDAY', 'THURSDAY', 'FRIDAY', 'SATURDAY'];
var MONS = ['JANUARY', 'FEBRUARY', 'MARCH', 'APRIL', 'MAY', 'JUNE', 'JULY', 'AUGUST', 'SEPTEMBER', 'OCTOBER', 'NOVEMBER', 'DECEMBER'];
function dayNum(s) { var m = /^(\d{4})-(\d\d)-(\d\d)/.exec(s || ''); return m ? Date.UTC(+m[1], +m[2] - 1, +m[3]) / 864e5 : 0; }
function wday(s) { return new Date(dayNum(s) * 864e5).getUTCDay(); }
function niceDate(s) { var m = /^(\d{4})-(\d\d)-(\d\d)/.exec(s || ''); return m ? DAYS[wday(s)] + ' ' + (+m[3]) + ' ' + MONS[+m[2] - 1] : ''; }
function yesterday(s) { var d = new Date((dayNum(s) - 1) * 864e5); return d.getUTCFullYear() + '-' + pad(d.getUTCMonth() + 1) + '-' + pad(d.getUTCDate()); }

// ------------------------------------------------------------------ loading: the paper, the weather, today's game
function loadPack() {
  if (packBusy) return;
  packBusy = true; packTry = T;
  get('/news/today.json?t=' + Math.floor(ms()), function (st, txt) {
    packBusy = false;
    if (st != 200) { packErr = st ? 'ERROR.BLUE SAID ' + st : 'NO CONNECTION'; return; }
    var p;
    try { p = JSON.parse(txt); } catch (e) { packErr = 'THE PAPER IS BROKEN'; return; }
    if (!p || !p.date) { packErr = 'THE PAPER IS EMPTY'; return; }
    packErr = '';
    if (pack && pack.date == p.date && pack.made == p.made) return;
    if (mode != 'browse') newPack = p; else usePack(p);
  });
}
function usePack(p) {
  pack = p; newPack = null;
  if (p.place && p.place.lat !== undefined) PLACE = { name: big(p.place.name || PLACE.name), lat: +p.place.lat, lon: +p.place.lon };
  if (prog.date != p.date) { prog = { date: p.date, pts: {}, v: {}, game: -1 }; save('p', prog); }
  build();
  cur = 0; from = -1; readOff = 0;
  DG = null; dgErr = ''; dgFor = '';
  loadGame();
  if (!wx || T - wxAt > 60000) loadWx();
}
function loadWx() {
  if (wxBusy) return;
  wxBusy = true; wxTry = T;
  get('/api/news/weather?lat=' + PLACE.lat + '&lon=' + PLACE.lon, function (st, txt) {
    wxBusy = false;
    if (st != 200) { wxErr = st ? 'WEATHER: ' + st : 'NO WEATHER'; return; }
    try { var w = JSON.parse(txt); if (w && w.ok && w.t && w.t.length) { wx = w; wxAt = T; wxErr = ''; wxPrep(); } } catch (e) { wxErr = 'WEATHER BROKEN'; }
  });
}
function loadGame() {
  if (!pack || !pack.game || !pack.game.file || dgBusy) return;
  dgBusy = true; dgFor = pack.date;
  get(pack.game.file + '?d=' + pack.date, function (st, src) {
    dgBusy = false;
    if (st != 200) { dgErr = 'COULD NOT LOAD IT (' + st + ')'; return; }
    try {
      var f = new Function(src + '\n;return typeof GAME == "object" ? GAME : null;');
      var g = f();
      if (!g || typeof g.draw != 'function') { dgErr = 'NO GAME IN THE FILE'; return; }
      DG = g; dgErr = '';
    } catch (e) { dgErr = String(e && e.message || e); print('game: ' + dgErr); }
  });
}

// ------------------------------------------------------------------ the pages
var CATC = { WORLD: CY, NETHERLANDS: OR, NL: OR, EUROPE: BL, TECH: GR, SCIENCE: GR, SPACE: PK, SPORT: YE, CLIMATE: GR, MONEY: YE, CULTURE: PK, LEARN: PK, HEALTH: 0xff5a6a };
var GNAME = { quiz: 'QUIZ', truefalse: 'TRUE OR FALSE', guess: 'GUESS THE NUMBER', order: 'PUT IN ORDER', scramble: 'WORD SCRAMBLE', catch: 'CATCH THE WORDS' };
function prepItem(it, kind, n, of) {
  it.kind = kind; it.n = n; it.of = of;
  it.id = it.id || (kind.charAt(0) + n);
  it.cat = big(it.cat || (kind == 'learn' ? 'LEARN' : 'NEWS'));
  it.col = it.color ? parseInt(String(it.color).replace('#', ''), 16) : (CATC[it.cat] || (kind == 'learn' ? PK : CY));
  it.headline = it.headline || it.title || '';
  it.summary = it.summary || it.fact || '';
  it._hl = wrap(big(it.headline), 21, 3);
  it._sum = wrap(it.summary, 27);
  it._tz = wrap(it.teaser || '', 28, 3);
  it._src = it.source ? cut(up(it.source), 28) : '';
  return it;
}
function build() {
  pages = [{ k: 'cover' }, { k: 'wx' }];
  var i, n = (pack && pack.news) || [], l = (pack && pack.learn) || [];
  for (i = 0; i < n.length; i++) pages.push({ k: 'item', it: prepItem(n[i], 'news', i + 1, n.length) });
  for (i = 0; i < l.length; i++) pages.push({ k: 'item', it: prepItem(l[i], 'learn', i + 1, l.length) });
  if (pack && pack.game) pages.push({ k: 'game' });
  pages.push({ k: 'end' });
}
function items() { var o = []; for (var i = 0; i < pages.length; i++) if (pages[i].k == 'item') o.push(pages[i].it); return o; }
function total() {
  var s = 0; for (var k in prog.pts) s += prog.pts[k] || 0;
  if (prog.game > 0) s += Math.min(prog.game, 300);
  return s;
}
function doneCount() { var it = items(), d = 0; for (var i = 0; i < it.length; i++) if (prog.pts[it[i].id] !== undefined) d++; return d + (prog.game >= 0 ? 1 : 0); }
function markDay() {
  var d = prog.date;
  if (streak.last == d) return;
  streak.n = streak.last == yesterday(d) ? streak.n + 1 : 1; streak.last = d; save('s', streak);
}
function finish(it, pts, verdict) {
  prog.pts[it.id] = Math.round(clamp(pts, 0, 100)); prog.v[it.id] = cut(verdict, 56);
  save('p', prog); markDay();
}

function go(to, dir) {
  if (to < 0 || to >= pages.length || to == cur) { if (to < 0 || to >= pages.length) beep('thud'); return; }
  from = cur; cur = to; slideAt = T; slideDir = dir || (to > from ? 1 : -1);
  readOff = 0; beep('move');
}

// ------------------------------------------------------------------ the weather
var WX = null;                       // derived: hour index of now, min/max
function wxKind(c) {
  if (c == null) return 'cloud';
  if (c <= 1) return 'clear'; if (c == 2) return 'part'; if (c == 3) return 'cloud';
  if (c == 45 || c == 48) return 'fog';
  if (c >= 51 && c <= 57) return 'drizzle';
  if ((c >= 61 && c <= 67) || (c >= 80 && c <= 82)) return 'rain';
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return 'snow';
  if (c >= 95) return 'storm';
  return 'cloud';
}
var WXWORD = { clear: 'CLEAR', part: 'SUN AND CLOUDS', cloud: 'CLOUDY', fog: 'FOG', drizzle: 'DRIZZLE', rain: 'RAIN', snow: 'SNOW', storm: 'THUNDER' };
function wxPrep() { WX = { min: 99, max: -99 }; }
function nowIdx() {
  if (!wx) return 0;
  var c = now(), base = dayNum(wx.h0);
  if (c) return (dayNum(ymd(c)) - base) * 24 + c.h + c.m / 60;
  var m = /T(\d\d):(\d\d)/.exec(wx.at || '');
  return m ? (+m[1] + +m[2] / 60) + (T - wxAt) / 3600000 : 0;
}
function hourVal(arr, i) { i = Math.floor(i); return arr && i >= 0 && i < arr.length ? arr[i] : null; }
function deg(v) { return v == null ? '--' : Math.round(v) + '°'; }
function tcol(t) {
  if (t == null) return GY;
  if (t < -5) return 0x9a8cff; if (t < 0) return 0x7fb8ff; if (t < 6) return CY; if (t < 12) return GR; if (t < 18) return YE; if (t < 25) return OR; return 0xff5a6a;
}
function wxSentence() {
  if (!wx) return [];
  var i0 = Math.floor(nowIdx()), wet = function (i) { var p = hourVal(wx.p, i), r = hourVal(wx.r, i), k = wxKind(hourVal(wx.c, i)); return (r != null && r >= 2) || (p != null && p >= 55) || k == 'rain' || k == 'storm' || k == 'snow'; };
  var snow = function (i) { return wxKind(hourVal(wx.c, i)) == 'snow'; };
  var s = '', j;
  if (wet(i0)) {
    for (j = i0 + 1; j < i0 + 13 && wet(j); j++) {}
    s = (snow(i0) ? 'SNOW' : 'RAIN') + (j >= i0 + 13 ? ' ALL DAY' : ' UNTIL ' + pad(j % 24) + ':00');
  } else {
    for (j = i0 + 1; j < i0 + 13 && !wet(j); j++) {}
    s = j >= i0 + 13 ? 'DRY FOR THE NEXT 12 HOURS' : (snow(j) ? 'SNOW' : 'RAIN') + ' FROM ' + pad(j % 24) + ':00 (' + (hourVal(wx.p, j) || 0) + '%)';
  }
  var out = [s], lo = 99, w = 0;
  for (j = i0; j < i0 + 13; j++) { var t = hourVal(wx.t, j), v = hourVal(wx.w, j); if (t != null && t < lo) lo = t; if (v != null && v > w) w = v; }
  if (lo <= 0) out.push('FROST: DOWN TO ' + Math.round(lo) + '°');
  else if (w >= 40) out.push('WINDY: GUSTS TO ' + w + ' KM/H');
  return out;
}

// a weather picture, drawn: code, middle, radius, day (1) or night (0)
function wxIcon(code, x, y, r, day) {
  var k = wxKind(code), t = T;
  var sun = function (sx, sy, sr) {
    CI(sx, sy, sr * 0.42, YE);
    if (sr > 14) for (var i = 0; i < 8; i++) { var a = i * Math.PI / 4 + t / 4000; TH(sx + Math.cos(a) * sr * 0.58, sy + Math.sin(a) * sr * 0.58, sx + Math.cos(a) * sr * 0.86, sy + Math.sin(a) * sr * 0.86, Math.max(2, sr / 14), YE); }
    else for (var j = 0; j < 8; j++) { var b = j * Math.PI / 4; L(sx + Math.cos(b) * sr * 0.6, sy + Math.sin(b) * sr * 0.6, sx + Math.cos(b) * sr * 0.9, sy + Math.sin(b) * sr * 0.9, YE); }
  };
  var moon = function (mx, my, mr) { CI(mx, my, mr * 0.42, 0xe8e2c0); CI(mx + mr * 0.2, my - mr * 0.16, mr * 0.36, BG); };
  var cloud = function (cx, cy, cr, c) {
    CI(cx - cr * 0.32, cy + cr * 0.06, cr * 0.3, c); CI(cx + cr * 0.04, cy - cr * 0.14, cr * 0.4, c); CI(cx + cr * 0.4, cy + cr * 0.08, cr * 0.28, c);
    R(cx - cr * 0.62, cy + cr * 0.06, cr * 1.3, cr * 0.3, c);
  };
  if (k == 'clear') { if (day) sun(x, y, r); else moon(x, y, r); return; }
  if (k == 'part') { if (day) sun(x - r * 0.25, y - r * 0.22, r * 0.8); else moon(x - r * 0.25, y - r * 0.22, r * 0.8); cloud(x + r * 0.12, y + r * 0.12, r * 0.85, 0xdfe6ee); return; }
  if (k == 'fog') { cloud(x, y - r * 0.2, r * 0.8, GY); for (var f = 0; f < 3; f++) TH(x - r * 0.7 + f * r * 0.1, y + r * (0.25 + f * 0.2), x + r * 0.7 - f * r * 0.1, y + r * (0.25 + f * 0.2), Math.max(2, r / 12), 0xb8c0c8); return; }
  var dark = k == 'storm' ? 0x6a7480 : k == 'cloud' ? 0xc8d0d8 : 0x9aa4b0;
  cloud(x, y - (k == 'cloud' ? 0 : r * 0.2), r, dark);
  if (k == 'rain' || k == 'drizzle') {
    for (var d = 0; d < 3; d++) {
      var ox = x - r * 0.4 + d * r * 0.4, ph = ((t / 9 + d * 13) % (r * 0.5));
      if (k == 'rain') TH(ox, y + r * 0.3 + ph, ox - r * 0.12, y + r * 0.5 + ph, Math.max(2, r / 14), BL);
      else CI(ox, y + r * 0.35 + ph, Math.max(1.5, r / 14), BL);
    }
  } else if (k == 'snow') {
    for (var s = 0; s < 3; s++) { var sx = x - r * 0.4 + s * r * 0.4, sy = y + r * 0.35 + ((t / 30 + s * 11) % (r * 0.45)); CI(sx, sy, Math.max(1.5, r / 11), WHITE); }
  } else if (k == 'storm') {
    var b = r * 0.12;
    TH(x + b, y + r * 0.15, x - b, y + r * 0.45, Math.max(2, r / 10), YE); TH(x - b, y + r * 0.45, x + b * 1.4, y + r * 0.45, Math.max(2, r / 10), YE); TH(x + b * 1.4, y + r * 0.45, x - b * 0.6, y + r * 0.85, Math.max(2, r / 10), YE);
  }
}

// ------------------------------------------------------------------ pictures for the stories
function icon(name, x, y, r, col) {
  var t = T, i, a, s = r / 46, c = col || FG;
  switch (name) {
    case 'globe': {
      RI(x, y, r, c, 3);
      for (i = -1; i <= 1; i++) { var yy = y + i * r * 0.5, hw = Math.sqrt(1 - 0.25 * i * i) * r; L(x - hw, yy, x + hw, yy, c); }
      for (var k = 0; k < 3; k++) {
        var ph = t / 1800 + k * Math.PI / 3, px = 0, py = 0;
        for (i = 0; i <= 10; i++) { var v = -1 + i / 5, xx = x + Math.sin(ph) * r * Math.sqrt(1 - v * v), y2 = y + v * r; if (i) L(px, py, xx, y2, c); px = xx; py = y2; }
      }
      return;
    }
    case 'flag': case 'nl': {
      var cols = name == 'nl' ? [0xe03040, WHITE, 0x2050c0] : [c, WHITE, c];
      TH(x - r * 0.8, y - r, x - r * 0.8, y + r, 4, GY);
      for (i = 0; i < 3; i++) for (var q = 0; q < 8; q++) {
        var x0 = x - r * 0.8 + q * r * 0.2, w0 = Math.sin(t / 300 + q * 0.7) * 4 * s;
        R(x0, y - r * 0.9 + i * r * 0.4 + w0, r * 0.21, r * 0.4, cols[i]);
      }
      return;
    }
    case 'money': CI(x, y, r * 0.8, YE); RI(x, y, r * 0.62, 0xb08a10, 3); text('€', x + OX, y - 22, BLACK, 2, 1, false); return;
    case 'chart': {
      TH(x - r, y + r * 0.8, x + r, y + r * 0.8, 3, GY); TH(x - r, y + r * 0.8, x - r, y - r, 3, GY);
      var pts = [0.6, 0.2, 0.4, -0.1, 0.1, -0.6];
      for (i = 1; i < pts.length; i++) TH(x - r * 0.9 + (i - 1) * r * 0.36, y + pts[i - 1] * r, x - r * 0.9 + i * r * 0.36, y + pts[i] * r, 4, c);
      CI(x - r * 0.9 + 5 * r * 0.36, y - 0.6 * r, 6 * s, c); return;
    }
    case 'vote': {
      F(x - r * 0.7, y - r * 0.1, r * 1.4, r * 0.9, c); F(x - r * 0.7 + 2, y - r * 0.1 + 2, r * 1.4 - 4, r * 0.9 - 4, c);
      R(x - r * 0.35, y - r * 0.12, r * 0.7, 5, BG); var bob = Math.sin(t / 400) * 6 * s;
      R(x - r * 0.3, y - r * 0.9 + bob, r * 0.6, r * 0.75, WHITE); TH(x - r * 0.15, y - r * 0.55 + bob, x, y - r * 0.4 + bob, 3, GR); TH(x, y - r * 0.4 + bob, x + r * 0.2, y - r * 0.75 + bob, 3, GR); return;
    }
    case 'science': case 'atom': {
      CI(x, y, r * 0.16, c);
      for (var e = 0; e < 3; e++) {
        a = e * Math.PI / 3 + t / 3000; var ca = Math.cos(a), sa = Math.sin(a), lx = 0, ly = 0;
        for (i = 0; i <= 16; i++) { var u = i / 16 * Math.PI * 2, ex = Math.cos(u) * r, ey = Math.sin(u) * r * 0.35, X = x + ex * ca - ey * sa, Y = y + ex * sa + ey * ca; if (i) L(lx, ly, X, Y, c); lx = X; ly = Y; }
        var u2 = t / 400 + e * 2; CI(x + Math.cos(u2) * r * ca - Math.sin(u2) * r * 0.35 * sa, y + Math.cos(u2) * r * sa + Math.sin(u2) * r * 0.35 * ca, 4 * s + 1, WHITE);
      }
      return;
    }
    case 'space': case 'rocket': {
      var by = y + Math.sin(t / 250) * 3;
      TH(x, by - r, x - r * 0.3, by - r * 0.4, 4, WHITE); TH(x, by - r, x + r * 0.3, by - r * 0.4, 4, WHITE);
      R(x - r * 0.3, by - r * 0.4, r * 0.6, r, WHITE); CI(x, by - r * 0.05, r * 0.14, CY);
      TH(x - r * 0.3, by + r * 0.3, x - r * 0.55, by + r * 0.6, 4, c); TH(x + r * 0.3, by + r * 0.3, x + r * 0.55, by + r * 0.6, 4, c);
      var fl = r * (0.35 + 0.2 * Math.abs(Math.sin(t / 60))); CI(x, by + r * 0.65, r * 0.2, OR); CI(x, by + r * 0.6 + fl * 0.5, r * 0.12, YE); return;
    }
    case 'health': { var p = 1 + Math.sin(t / 300) * 0.06; R(x - r * 0.22 * p, y - r * 0.7 * p, r * 0.44 * p, r * 1.4 * p, 0xff5a6a); R(x - r * 0.7 * p, y - r * 0.22 * p, r * 1.4 * p, r * 0.44 * p, 0xff5a6a); RI(x, y, r, c, 2); return; }
    case 'sport': { var bx = Math.abs(Math.sin(t / 350)) * -r * 0.3; CI(x, y + bx, r * 0.75, WHITE); CI(x, y + bx, r * 0.22, BLACK); for (i = 0; i < 5; i++) { a = i * Math.PI * 0.4 - Math.PI / 2; L(x + Math.cos(a) * r * 0.22, y + bx + Math.sin(a) * r * 0.22, x + Math.cos(a) * r * 0.72, y + bx + Math.sin(a) * r * 0.72, BLACK); } TH(x - r, y + r * 0.85, x + r, y + r * 0.85, 3, GY); return; }
    case 'climate': case 'leaf': {
      a = Math.sin(t / 700) * 0.15; var ca2 = Math.cos(a), sa2 = Math.sin(a), lx2 = 0, ly2 = 0, rx = 0, ry = 0;
      for (i = 0; i <= 10; i++) {
        var v2 = i / 10, w2 = Math.sin(v2 * Math.PI) * r * 0.45, yy2 = (v2 - 0.5) * 2 * r;
        var X1 = x + (-w2) * ca2 - yy2 * sa2, Y1 = y + (-w2) * sa2 + yy2 * ca2, X2 = x + w2 * ca2 - yy2 * sa2, Y2 = y + w2 * sa2 + yy2 * ca2;
        if (i) { TH(lx2, ly2, X1, Y1, 3, GR); TH(rx, ry, X2, Y2, 3, GR); L(X1, Y1, X2, Y2, 0x1f7a3a); }
        lx2 = X1; ly2 = Y1; rx = X2; ry = Y2;
      }
      TH(x + r * sa2, y - r * ca2, x - r * 1.1 * sa2, y + r * 1.1 * ca2, 3, GR); return;
    }
    case 'tech': case 'chip': {
      R(x - r * 0.55, y - r * 0.55, r * 1.1, r * 1.1, 0x26303a); F(x - r * 0.55, y - r * 0.55, r * 1.1, r * 1.1, c);
      for (i = 0; i < 4; i++) { var o = -r * 0.4 + i * r * 0.27; L(x + o, y - r * 0.55, x + o, y - r * 0.85, c); L(x + o, y + r * 0.55, x + o, y + r * 0.85, c); L(x - r * 0.55, y + o, x - r * 0.85, y + o, c); L(x + r * 0.55, y + o, x + r * 0.85, y + o, c); }
      if ((t / 500 | 0) % 2) CI(x, y, r * 0.15, c); return;
    }
    case 'train': { var tx = Math.sin(t / 900) * r * 0.2; R(x - r * 0.9 + tx, y - r * 0.5, r * 1.8, r, c); for (i = 0; i < 3; i++) R(x - r * 0.75 + tx + i * r * 0.55, y - r * 0.35, r * 0.4, r * 0.3, BG); CI(x - r * 0.5 + tx, y + r * 0.55, r * 0.16, GY); CI(x + r * 0.5 + tx, y + r * 0.55, r * 0.16, GY); TH(x - r, y + r * 0.75, x + r, y + r * 0.75, 3, GY); return; }
    case 'car': { var cx2 = Math.sin(t / 700) * r * 0.15; R(x - r * 0.85 + cx2, y - r * 0.1, r * 1.7, r * 0.5, c); R(x - r * 0.45 + cx2, y - r * 0.45, r * 0.9, r * 0.4, c); R(x - r * 0.35 + cx2, y - r * 0.38, r * 0.3, r * 0.26, BG); R(x + r * 0.05 + cx2, y - r * 0.38, r * 0.3, r * 0.26, BG); CI(x - r * 0.5 + cx2, y + r * 0.45, r * 0.2, GY); CI(x + r * 0.5 + cx2, y + r * 0.45, r * 0.2, GY); return; }
    case 'house': case 'building': { TH(x - r, y - r * 0.1, x, y - r, 4, c); TH(x, y - r, x + r, y - r * 0.1, 4, c); F(x - r * 0.75, y - r * 0.1, r * 1.5, r, c); R(x - r * 0.15, y + r * 0.4, r * 0.3, r * 0.5, c); R(x - r * 0.55, y + r * 0.05, r * 0.25, r * 0.25, (t / 700 | 0) % 2 ? YE : c); return; }
    case 'people': { for (i = -1; i <= 1; i += 2) { var hy = y - r * 0.35 + Math.sin(t / 300 + i) * 3; CI(x + i * r * 0.4, hy, r * 0.22, c); R(x + i * r * 0.4 - r * 0.28, hy + r * 0.3, r * 0.56, r * 0.6, c); } return; }
    case 'music': { var my = Math.sin(t / 250) * 4; CI(x - r * 0.4, y + r * 0.45 + my, r * 0.22, c); CI(x + r * 0.45, y + r * 0.3 + my, r * 0.22, c); TH(x - r * 0.22, y + r * 0.45 + my, x - r * 0.22, y - r * 0.6 + my, 4, c); TH(x + r * 0.63, y + r * 0.3 + my, x + r * 0.63, y - r * 0.75 + my, 4, c); TH(x - r * 0.22, y - r * 0.6 + my, x + r * 0.63, y - r * 0.75 + my, 6, c); return; }
    case 'food': { RI(x, y, r * 0.75, WHITE, 3); RI(x, y, r * 0.5, GY, 2); TH(x - r * 0.95, y - r * 0.6, x - r * 0.95, y + r * 0.7, 3, GY); TH(x + r * 0.95, y - r * 0.6, x + r * 0.95, y + r * 0.7, 3, GY); CI(x, y, r * 0.3, (t / 600 | 0) % 2 ? OR : YE); return; }
    case 'animal': case 'paw': { CI(x, y + r * 0.25, r * 0.4, c); for (i = 0; i < 4; i++) { a = -Math.PI * 0.85 + i * Math.PI * 0.23; CI(x + Math.cos(a) * r * 0.72, y + r * 0.1 + Math.sin(a) * r * 0.72, r * 0.18, c); } return; }
    case 'book': { var fl2 = Math.sin(t / 500) * r * 0.1; R(x - r, y - r * 0.5, r * 0.95, r, WHITE); R(x + r * 0.05, y - r * 0.5 - fl2, r * 0.95, r, WHITE); for (i = 0; i < 4; i++) { L(x - r * 0.85, y - r * 0.3 + i * r * 0.2, x - r * 0.15, y - r * 0.3 + i * r * 0.2, GY); L(x + r * 0.2, y - r * 0.3 - fl2 + i * r * 0.2, x + r * 0.85, y - r * 0.3 - fl2 + i * r * 0.2, GY); } return; }
    case 'energy': case 'bolt': { var g = (t / 120 | 0) % 6 ? YE : WHITE; TH(x + r * 0.2, y - r, x - r * 0.35, y + r * 0.1, 7, g); TH(x - r * 0.35, y + r * 0.1, x + r * 0.35, y + r * 0.1, 7, g); TH(x + r * 0.35, y + r * 0.1, x - r * 0.2, y + r, 7, g); return; }
    case 'law': { var tl = Math.sin(t / 600) * r * 0.15; TH(x, y - r * 0.8, x, y + r * 0.8, 4, c); TH(x - r * 0.7, y - r * 0.6 + tl, x + r * 0.7, y - r * 0.6 - tl, 4, c); RI(x - r * 0.7, y - r * 0.1 + tl, r * 0.25, c, 3); RI(x + r * 0.7, y - r * 0.1 - tl, r * 0.25, c, 3); TH(x - r * 0.4, y + r * 0.8, x + r * 0.4, y + r * 0.8, 5, c); return; }
    case 'ship': { var sb = Math.sin(t / 400) * 4; TH(x - r, y + r * 0.2 + sb, x + r, y + r * 0.2 + sb, 5, c); TH(x - r, y + r * 0.2 + sb, x - r * 0.7, y + r * 0.6 + sb, 5, c); TH(x + r, y + r * 0.2 + sb, x + r * 0.7, y + r * 0.6 + sb, 5, c); TH(x - r * 0.7, y + r * 0.6 + sb, x + r * 0.7, y + r * 0.6 + sb, 5, c); TH(x, y + r * 0.2 + sb, x, y - r + sb, 3, WHITE); TH(x, y - r + sb, x + r * 0.6, y + r * 0.05 + sb, 3, WHITE); for (i = 0; i < 4; i++) L(x - r + i * r * 0.6, y + r * 0.85, x - r * 0.7 + i * r * 0.6, y + r * 0.85, BL); return; }
    case 'plane': { var pb = Math.sin(t / 500) * 5; TH(x - r, y + pb, x + r, y + pb, 7, c); TH(x - r * 0.1, y - r * 0.8 + pb, x + r * 0.25, y + pb, 6, c); TH(x - r * 0.1, y + r * 0.8 + pb, x + r * 0.25, y + pb, 6, c); TH(x - r * 0.9, y - r * 0.35 + pb, x - r * 0.75, y + pb, 4, c); return; }
    case 'fire': { var f1 = Math.sin(t / 90) * r * 0.08, f2 = Math.cos(t / 70) * r * 0.08; CI(x, y + r * 0.3, r * 0.55, OR); CI(x + f1, y - r * 0.1, r * 0.4, OR); CI(x - f2, y - r * 0.45, r * 0.22, OR); CI(x, y + r * 0.35, r * 0.32, YE); CI(x + f2, y + r * 0.05, r * 0.2, YE); return; }
    case 'water': case 'drop': { var db = Math.sin(t / 400) * 4; CI(x, y + r * 0.3 + db, r * 0.55, BL); TH(x - r * 0.5, y + r * 0.1 + db, x, y - r * 0.9 + db, 5, BL); TH(x + r * 0.5, y + r * 0.1 + db, x, y - r * 0.9 + db, 5, BL); CI(x - r * 0.2, y + r * 0.25 + db, r * 0.1, WHITE); return; }
    case 'peace': { RI(x, y, r * 0.8, c, 4); TH(x, y - r * 0.8, x, y + r * 0.8, 4, c); TH(x, y, x - r * 0.56, y + r * 0.56, 4, c); TH(x, y, x + r * 0.56, y + r * 0.56, 4, c); return; }
    case 'ice': case 'snow': { for (i = 0; i < 3; i++) { a = i * Math.PI / 3 + t / 5000; TH(x - Math.cos(a) * r, y - Math.sin(a) * r, x + Math.cos(a) * r, y + Math.sin(a) * r, 4, 0xbfe8ff); } CI(x, y, r * 0.15, WHITE); return; }
    case 'game': { R(x - r, y - r * 0.4, r * 2, r * 0.9, c); CI(x - r, y + 0.05 * r, r * 0.45, c); CI(x + r, y + 0.05 * r, r * 0.45, c); R(x - r * 0.75, y - r * 0.06, r * 0.4, r * 0.12, BG); R(x - r * 0.61, y - r * 0.2, r * 0.12, r * 0.4, BG); CI(x + r * 0.55, y - r * 0.1, r * 0.1, (t / 400 | 0) % 2 ? PK : BG); CI(x + r * 0.78, y + r * 0.1, r * 0.1, BG); return; }
    case 'question': default: { RI(x, y, r * 0.9, c, 3); text('?', x + OX, y - 21, c, 2, 1); return; }
  }
}

// ------------------------------------------------------------------ the mini games (one per story)
// Each: draw(), update(dt), touch(type, x, y), swipe(dir), key(k) -> true if used; done, pts (0..100), verdict
function qLines(q, max) { return wrap(q, 28, max || 4); }
function drawQ(lines, y) { for (var i = 0; i < lines.length; i++) TX(lines[i], 240, y + i * 30, WHITE, 1, 1, false); return y + lines.length * 30; }
// a tick or a cross, drawn (the big letters have neither)
function mark(ok, x, y) {
  if (ok) { TH(x - 14, y, x - 4, y + 11, 5, GR); TH(x - 4, y + 11, x + 16, y - 12, 5, GR); }
  else { TH(x - 12, y - 12, x + 12, y + 12, 5, 0xff5a6a); TH(x + 12, y - 12, x - 12, y + 12, 5, 0xff5a6a); }
}
function btn(label, x, y, w, h, on, col) {
  col = col || FG;
  if (on) { R(x, y, w, h, col); TX(label, x + w / 2, y + (h - 32) / 2 + 2, BLACK, 1, 1, false); }
  else { F(x, y, w, h, col); F(x + 1, y + 1, w - 2, h - 2, col); TX(label, x + w / 2, y + (h - 32) / 2 + 2, col, 1, 1); }
}
function hit(x, y, b) { return b && x >= b[0] - 6 && x < b[0] + b[2] + 6 && y >= b[1] - 5 && y < b[1] + b[3] + 5; }

function mkQuiz(g) {
  var o = { done: false, pts: 0, verdict: '' }, q = qLines(g.q), opts = (g.options || []).slice(0, 4), ans = clamp(g.answer | 0, 0, opts.length - 1);
  var sel = 0, pick = -1, at = 0, boxes = [];
  var lay = function () {
    var y0 = 66 + q.length * 30 + 12, h = opts.length > 3 ? 50 : 56, gap = 8;
    if (y0 + opts.length * (h + gap) > 448) { h = 46; gap = 6; }
    boxes = []; for (var i = 0; i < opts.length; i++) boxes.push([40, y0 + i * (h + gap), 400, h]);
  };
  lay();
  o.draw = function () {
    drawQ(q, 66);
    for (var i = 0; i < opts.length; i++) {
      var b = boxes[i], s = cut(up(opts[i]), 26), c = FG, fill = false;
      if (pick >= 0) { if (i == ans) { c = GR; fill = true; } else if (i == pick) { c = 0xff5a6a; fill = true; } else c = DIM; }
      else if (i == sel) fill = true;
      btn(s, b[0], b[1], b[2], b[3], fill, c);
    }
  };
  var choose = function (i) {
    if (pick >= 0 || i < 0 || i >= opts.length) return;
    pick = i; at = T;
    if (i == ans) { o.pts = 100; o.verdict = 'RIGHT!'; beep('ok'); }
    else { o.pts = 0; o.verdict = 'IT WAS: ' + up(opts[ans]); beep('err'); }
  };
  o.update = function () { if (pick >= 0 && T - at > 1500) o.done = true; };
  o.touch = function (t, x, y) { if (t == 'tap') for (var i = 0; i < boxes.length; i++) if (hit(x, y, boxes[i])) choose(i); };
  o.key = function (k) {
    if (k == 'prev') { sel = (sel + opts.length - 1) % opts.length; return true; }
    if (k == 'next') { sel = (sel + 1) % opts.length; return true; }
    if (k == 'ok') { choose(sel); return true; }
    return false;
  };
  return o;
}

function mkTrueFalse(g) {
  var o = { done: false, pts: 0, verdict: '' }, S = (g.statements || []).slice(0, 5), i = 0, right = 0;
  var dx = 0, res = null, resAt = 0, hold = 0, center = false, down = null, wl = [];
  var lines = function () { return wrap(S[i] ? S[i].s : '', 22, 6); };
  wl = lines();
  var answer = function (v) {
    if (res || !S[i]) return;
    var ok = (!!S[i].t) == v; res = { ok: ok, v: v }; resAt = T; if (ok) right++;
    beep(ok ? 'ok' : 'err');
  };
  o.update = function (dt) {
    if (res) {
      if (T - resAt > (S[i].why ? 2300 : 1000)) {
        i++; res = null; dx = 0; down = null;
        if (i >= S.length) { o.done = true; o.pts = Math.round(100 * right / S.length); o.verdict = right + ' OF ' + S.length + ' RIGHT'; }
        else wl = lines();
      }
      return;
    }
    var g0 = tilt()[0];
    if (center) { if (Math.abs(g0) < 0.25) center = false; hold = 0; return; }
    if (g0 > 0.45 || g0 < -0.45) { hold += dt; if (hold > 260) { answer(g0 > 0); center = true; hold = 0; } } else hold = 0;
  };
  o.draw = function () {
    TX((i + 1) + ' / ' + S.length, 240, 62, DIM, 1, 1, false);
    var off = dx, rot = 0;
    if (res) off = (res.v ? 1 : -1) * Math.min(400, (T - resAt) * 1.4);
    var x = 60 + off, c = res ? (res.ok ? GR : 0xff5a6a) : FG;
    if (!res || T - resAt < 300) {
      BX(x, 100, 360, 230, c);
      for (var k = 0; k < wl.length; k++) TX(wl[k], x + 180, 120 + (6 - wl.length) * 15 + k * 32, WHITE, 1, 1, false);
    }
    if (res) {
      mark(res.ok, 150, 168);
      TX(res.ok ? 'RIGHT' : 'WRONG', 262, 150, res.ok ? GR : 0xff5a6a, 2, 1);
      TX('IT\'S ' + (S[i].t ? 'TRUE' : 'FALSE'), 240, 200, WHITE, 1, 1, false);
      if (S[i].why) { var w = wrap(S[i].why, 28, 3); for (var j = 0; j < w.length; j++) TX(w[j], 240, 244 + j * 30, DIM, 1, 1, false); }
    }
    var lf = dx < -30 || (res && !res.v), rt = dx > 30 || (res && res.v);
    btn('◄ FALSE', 40, 352, 190, 54, lf, 0xff5a6a);
    btn('TRUE ►', 250, 352, 190, 54, rt, GR);
    TX('SWIPE, TILT OR - / +', 240, 412, DIM, 1, 1, false);
  };
  o.touch = function (t, x, y) {
    if (res) return;
    if (t == 'down') down = { x: x, y: y };
    else if (t == 'move' && down && down.y < 340) dx = x - down.x;
    else if (t == 'up') { if (down && down.y < 340) { if (dx > 80) answer(true); else if (dx < -80) answer(false); } dx = 0; down = null; }
    else if (t == 'tap' && y > 345) { if (x < 240) answer(false); else answer(true); }
  };
  o.swipe = function (d) { if (d == 'left') answer(false); else if (d == 'right') answer(true); };
  o.key = function (k) { if (k == 'prev') { answer(false); return true; } if (k == 'next') { answer(true); return true; } return false; };
  return o;
}

// numbers with spaces between thousands (the big digits have a space but no comma)
function num(v, dec) {
  var neg = v < 0, s = Math.abs(v).toFixed(dec || 0), p = s.split('.'), a = p[0], o = '';
  while (a.length > 3) { o = ' ' + a.substr(a.length - 3) + o; a = a.substr(0, a.length - 3); }
  return (neg ? '-' : '') + a + o + (p[1] ? '.' + p[1] : '');
}
function mkGuess(g) {
  var o = { done: false, pts: 0, verdict: '' }, q = qLines(g.q, 3), lo = +g.min, hi = +g.max, ans = +g.answer, lg = !!g.log && lo > 0;
  var unit = up(g.unit || ''), dec = g.decimals | 0, f = 0.5, locked = false, at = 0, dragging = false;
  var val = function (u) { var v = lg ? lo * Math.pow(hi / lo, u) : lo + (hi - lo) * u; var st = g.step ? +g.step : 0; if (st) v = Math.round(v / st) * st; else if (!dec) { var m = Math.pow(10, Math.max(0, Math.floor(Math.log(Math.abs(v) || 1) / Math.LN10) - 1)); v = Math.round(v / m) * m; } return v; };
  var pos = function (v) { return lg ? Math.log(v / lo) / Math.log(hi / lo) : (v - lo) / (hi - lo); };
  var X0 = 56, X1 = 424;
  o.draw = function () {
    var y = drawQ(q, 66);
    var v = locked ? val(f) : val(f), s = num(v, dec);
    var c = locked ? WHITE : FG;
    TX(s, 240, Math.max(y + 4, 160), c, 3, 1);
    if (unit) TX(unit, 240, Math.max(y + 4, 160) + 92, DIM, 1, 1, false);
    var ty = 330;
    TH(X0, ty, X1, ty, 4, DIM);
    for (var k = 0; k <= 4; k++) L(X0 + (X1 - X0) * k / 4, ty - 8, X0 + (X1 - X0) * k / 4, ty + 8, DIM);
    TX(num(lo, dec), X0 - 10, ty + 16, DIM, 1, 0, false); TX(num(hi, dec), X1 + 10, ty + 16, DIM, 1, 2, false);
    var kx = X0 + (X1 - X0) * f;
    CI(kx, ty, 16, locked ? WHITE : FG); RI(kx, ty, 22, FG, 2);
    if (locked) {
      var ax = X0 + (X1 - X0) * clamp(pos(ans), 0, 1);
      TH(ax, ty - 30, ax, ty + 26, 4, GR); CI(ax, ty - 30, 7, GR);
      TX('ANSWER ' + num(ans, dec) + (unit ? ' ' + unit : ''), 240, 384, GR, 1, 1);
      TX('+' + o.pts, 240, 414, o.pts >= 60 ? GR : WARN, 1, 1);
    } else btn('LOCK IT IN', 140, 384, 200, 52, false, FG);
  };
  var lock = function () {
    if (locked) return;
    locked = true; at = T;
    var d = Math.abs(clamp(pos(ans), 0, 1) - f);
    o.pts = Math.round(100 * clamp(1 - d / 0.3, 0, 1));
    o.verdict = 'YOU: ' + num(val(f), dec) + ' · ANSWER: ' + num(ans, dec) + (unit ? ' ' + unit : '');
    beep(o.pts >= 60 ? 'ok' : 'err');
  };
  o.update = function () { if (locked && T - at > 2600) o.done = true; };
  o.touch = function (t, x, y) {
    if (locked) return;
    if (t == 'down' && y > 290 && y < 372) dragging = true;
    if ((t == 'down' || t == 'move') && dragging) f = clamp((x - X0) / (X1 - X0), 0, 1);
    if (t == 'up') dragging = false;
    if (t == 'tap') { if (y > 290 && y < 372) f = clamp((x - X0) / (X1 - X0), 0, 1); else if (y >= 378 && y < 444 && x > 130 && x < 350) lock(); }
  };
  o.key = function (k) {
    if (locked) return true;
    if (k == 'prev') { f = clamp(f - 0.025, 0, 1); return true; }
    if (k == 'next') { f = clamp(f + 0.025, 0, 1); return true; }
    if (k == 'ok') { lock(); return true; }
    return false;
  };
  return o;
}

function mkOrder(g) {
  var o = { done: false, pts: 0, verdict: '' }, q = qLines(g.q, 3), it = (g.items || []).slice(0, 5), n = it.length;
  var disp = [], placed = [], next = 0, miss = 0, bad = -1, badAt = 0, sel = 0, endAt = 0, boxes = [];
  for (var i = 0; i < n; i++) { disp.push(i); placed.push(0); }
  for (var tries = 0; tries < 8; tries++) { shuffle(disp); var same = true; for (var j = 0; j < n; j++) if (disp[j] != j) same = false; if (!same) break; }
  var y0 = 66 + q.length * 30 + 14, h = n > 4 ? 50 : 56;
  for (var b = 0; b < n; b++) boxes.push([40, y0 + b * (h + 10), 400, h]);
  var pick = function (r) {
    if (endAt || r < 0 || r >= n || placed[r]) return;
    if (disp[r] == next) { next++; placed[r] = next; tone(500 + next * 120, 70, 70); if (next == n) { endAt = T; o.pts = Math.max(0, 100 - 30 * miss); o.verdict = miss ? miss + ' MISTAKE' + (miss > 1 ? 'S' : '') + ' ON THE WAY' : 'PERFECT ORDER'; beep('ok'); } }
    else { miss++; bad = r; badAt = T; beep('err'); }
  };
  o.update = function () { if (endAt && T - endAt > 1400) o.done = true; };
  o.draw = function () {
    drawQ(q, 66);
    for (var r = 0; r < n; r++) {
      var bx = boxes[r], sh = (r == bad && T - badAt < 400) ? Math.sin((T - badAt) / 25) * 8 : 0;
      var c = placed[r] ? GR : (r == bad && T - badAt < 400) ? 0xff5a6a : (r == sel ? WHITE : FG);
      F(bx[0] + sh, bx[1], bx[2], bx[3], c); F(bx[0] + 1 + sh, bx[1] + 1, bx[2] - 2, bx[3] - 2, c);
      if (placed[r]) { CI(bx[0] + 30 + sh, bx[1] + bx[3] / 2, 17, GR); TX('' + placed[r], bx[0] + 30 + sh, bx[1] + bx[3] / 2 - 15, BLACK, 1, 1, false); }
      else RI(bx[0] + 30 + sh, bx[1] + bx[3] / 2, 17, DIM, 2);
      TX(cut(up(it[disp[r]]), 22), bx[0] + 60 + sh, bx[1] + (bx[3] - 32) / 2 + 2, c, 1, 0, !placed[r]);
    }
  };
  o.touch = function (t, x, y) { if (t == 'tap') for (var r = 0; r < n; r++) if (hit(x, y, boxes[r])) pick(r); };
  o.key = function (k) {
    if (k == 'prev') { sel = (sel + n - 1) % n; return true; }
    if (k == 'next') { sel = (sel + 1) % n; return true; }
    if (k == 'ok') { pick(sel); return true; }
    return false;
  };
  return o;
}

function mkScramble(g) {
  var o = { done: false, pts: 0, verdict: '' }, q = qLines(g.q || g.hint, 3), word = big(g.word).replace(/[^A-Z]/g, '').substr(0, 10), n = word.length;
  var tiles = word.split(''), used = [], got = [], tries = 0, sel = 0, shakeAt = -1e9, endAt = 0, reveal = false;
  for (var k = 0; k < 10; k++) { shuffle(tiles); if (tiles.join('') != word) break; }
  for (var i = 0; i < n; i++) used.push(false);
  var tw = n > 8 ? 40 : 46, gap = n > 8 ? 4 : 6, rowW = n * tw + (n - 1) * gap, tx0 = 240 - rowW / 2;
  var tileBox = function (j) { return [tx0 + j * (tw + gap), 280, tw, 56]; };
  var check = function () {
    if (got.length < n) return;
    var s = ''; for (var j = 0; j < got.length; j++) s += tiles[got[j]];
    if (s == word) { endAt = T; o.pts = Math.max(25, 100 - 25 * tries); o.verdict = 'YOU SPELLED ' + word; beep('ok'); }
    else { tries++; shakeAt = T; beep('err'); if (tries >= 3) { reveal = true; endAt = T; o.pts = 0; o.verdict = 'THE WORD WAS ' + word; } }
  };
  var take = function (j) {
    if (endAt || j < 0 || j >= n || used[j]) return;
    used[j] = true; got.push(j); tone(700 + got.length * 60, 40, 60);
    if (got.length == n) check();
  };
  var undo = function () { if (endAt || !got.length) return; used[got.pop()] = false; beep('key'); };
  o.update = function () {
    if (!endAt && got.length == n && T - shakeAt > 500) { for (var j = 0; j < n; j++) used[j] = false; got = []; }
    if (endAt && T - endAt > (reveal ? 2200 : 1500)) o.done = true;
  };
  o.draw = function () {
    drawQ(q, 66);
    var sh = T - shakeAt < 450 ? Math.sin((T - shakeAt) / 22) * 9 : 0;
    for (var j = 0; j < n; j++) {
      var x = tx0 + j * (tw + gap) + sh, ch = reveal ? word.charAt(j) : (j < got.length ? tiles[got[j]] : '');
      TH(x + 4, 252, x + tw - 4, 252, 3, endAt && !reveal ? GR : DIM);
      if (ch) TX(ch, x + tw / 2, 206, endAt ? (reveal ? WARN : GR) : WHITE, 2, 1);
    }
    for (var m = 0; m < n; m++) {
      var b = tileBox(m);
      if (used[m]) { F(b[0], b[1], b[2], b[3], DIM); continue; }
      if (m == sel) R(b[0], b[1], b[2], b[3], FG); else { F(b[0], b[1], b[2], b[3], FG); F(b[0] + 1, b[1] + 1, b[2] - 2, b[3] - 2, FG); }
      TX(tiles[m], b[0] + b[2] / 2, b[1] + 7, m == sel ? BLACK : FG, 2, 1, m != sel);
    }
    btn('◄ UNDO', 70, 370, 160, 50, false, DIM);
    TX('TRY ' + Math.min(tries + 1, 3) + ' / 3', 320, 380, DIM, 1, 1, false);
  };
  o.touch = function (t, x, y) {
    if (t != 'tap') return;
    for (var j = 0; j < n; j++) if (hit(x, y, tileBox(j))) { take(j); return; }
    if (y >= 364 && y < 426 && x < 240) undo();
  };
  o.key = function (k) {
    if (k == 'prev') { do { sel = (sel + n - 1) % n; } while (used[sel] && got.length < n); return true; }
    if (k == 'next') { do { sel = (sel + 1) % n; } while (used[sel] && got.length < n); return true; }
    if (k == 'ok') { take(sel); return true; }
    return false;
  };
  return o;
}

function mkCatch(g) {
  var o = { done: false, pts: 0, verdict: '' }, q = wrap(g.q, 28, 2), good = (g.good || []).slice(0, 10), bad = (g.bad || []).slice(0, 10);
  var dur = clamp((g.secs || 22) * 1000, 10000, 40000), t0 = T, words = [], nextAt = T + 600, bx = 240, score = 0, caught = 0, wrong = 0, shown = 0, endAt = 0, target = -1, flash = [];
  var pool = []; for (var i = 0; i < good.length; i++) pool.push({ s: up(good[i]), ok: true }); for (var j = 0; j < bad.length; j++) pool.push({ s: up(bad[j]), ok: false });
  var spawn = function () {
    if (!pool.length) return;
    var p = pool[rnd(pool.length)], w = textw(cut(p.s, 14), 1) + 18;
    words.push({ s: cut(p.s, 14), ok: p.ok, x: 30 + rnd(Math.max(1, 420 - w)), y: 126, w: w, v: 70 + rnd(50) + (T - t0) / 400 });
    if (p.ok) shown++;
  };
  o.update = function (dt) {
    if (endAt) { if (T - endAt > 1600) o.done = true; return; }
    if (T - t0 > dur) {
      endAt = T; o.pts = clamp(score, 0, 100);
      o.verdict = 'CAUGHT ' + caught + ' GOOD WORD' + (caught == 1 ? '' : 'S') + (wrong ? ', ' + wrong + ' WRONG' : '');
      beep(o.pts >= 50 ? 'ok' : 'disk'); return;
    }
    if (T >= nextAt) { spawn(); nextAt = T + 1100 - Math.min(500, (T - t0) / 40); }
    var tl = tilt()[0];
    if (target >= 0) bx += clamp(target - bx, -dt * 0.9, dt * 0.9);
    else bx += tl * dt * 0.75;
    bx = clamp(bx, 80, 400);
    for (var k = words.length - 1; k >= 0; k--) {
      var w = words[k]; w.y += w.v * dt / 1000;
      if (w.y + 30 >= 388 && w.y < 410 && w.x + w.w > bx - 70 && w.x < bx + 70) {
        if (w.ok) { score += 15; caught++; tone(990, 50, 70); } else { score -= 10; wrong++; tone(180, 120, 80); }
        flash.push({ x: w.x + w.w / 2, y: 370, s: w.ok ? '+15' : '-10', c: w.ok ? GR : 0xff5a6a, at: T });
        words.splice(k, 1);
      } else if (w.y > 440) words.splice(k, 1);
    }
    for (var f = flash.length - 1; f >= 0; f--) if (T - flash[f].at > 700) flash.splice(f, 1);
  };
  o.draw = function () {
    for (var i = 0; i < q.length; i++) TX(q[i], 240, 58 + i * 28, WHITE, 1, 1, false);
    var left = clamp(1 - (T - t0) / dur, 0, 1);
    R(30, 118, 420 * left, 4, left < 0.25 ? WARN : FG);
    for (var k = 0; k < words.length; k++) { var w = words[k]; R(w.x, w.y, w.w, 32, BG); F(w.x, w.y, w.w, 32, FG); TX(w.s, w.x + 9, w.y, FG, 1, 0, false); }
    TH(bx - 70, 392, bx - 60, 422, 5, CY); TH(bx - 60, 422, bx + 60, 422, 5, CY); TH(bx + 60, 422, bx + 70, 392, 5, CY);
    for (var f = 0; f < flash.length; f++) TX(flash[f].s, flash[f].x, flash[f].y - (T - flash[f].at) / 12, flash[f].c, 1, 1);
    TX('' + Math.max(0, score), 444, 126, YE, 1, 2);
    if (endAt) { BX(90, 180, 300, 120, FG); TX('TIME!', 240, 200, FG, 2, 1); TX(o.verdict.length > 26 ? caught + ' CAUGHT' : o.verdict, 240, 250, WHITE, 1, 1, false); }
  };
  o.touch = function (t, x, y) { if (t == 'down' || t == 'move') target = x; if (t == 'up') target = -1; };
  o.key = function (k) { if (k == 'prev') { bx -= 50; return true; } if (k == 'next') { bx += 50; return true; } return false; };
  return o;
}

function mkGame(g) {
  var k = g && g.type;
  if (k == 'quiz') return mkQuiz(g);
  if (k == 'truefalse') return mkTrueFalse(g);
  if (k == 'guess') return mkGuess(g);
  if (k == 'order') return mkOrder(g);
  if (k == 'scramble') return mkScramble(g);
  if (k == 'catch') return mkCatch(g);
  return null;
}

// ------------------------------------------------------------------ the frame: weather at the top, dots at the bottom
function topBar() {
  var c = now();
  text(c ? pad(c.h) + ':' + pad(c.m) : '--:--', 44, 12, FG, 1, 0);
  if (wx && wx.now) {
    var n = wx.now, i0 = Math.floor(nowIdx()), p = hourVal(wx.p, i0);
    var s = deg(n.t), w = textw(s, 1) + 30 + (p != null ? textw(' ' + p + '%', 1) + 14 : 0), x = 240 - w / 2;
    var ox = OX; OX = 0; wxIcon(n.c, x + 12, 28, 13, n.d); OX = ox;
    text(s, x + 30, 12, WHITE, 1, 0, false);
    if (p != null) { var dx = x + 30 + textw(s, 1) + 14; circ(dx + 4, 32, 4, BL); thick(dx + 4, 22, dx + 4, 29, 3, BL); text(p + '%', dx + 12, 12, p >= 50 ? BL : DIM, 1, 0, false); }
  } else text(wxBusy ? 'WEATHER...' : wxErr || 'WEATHER', 240, 12, DIM, 1, 1, false);
  if (pages.length) text((cur + 1) + '/' + pages.length, 438, 12, DIM, 1, 2, false);
  line(36, 51, 444, 51, DIM); line(36, 54, 444, 54, DIM);
}
function dots() {
  var n = pages.length; if (n < 2) return;
  var gap = Math.min(18, 360 / n), x0 = 240 - (n - 1) * gap / 2;
  for (var i = 0; i < n; i++) {
    var p = pages[i], x = x0 + i * gap, done = p.k == 'item' ? prog.pts[p.it.id] !== undefined : p.k == 'game' ? prog.game >= 0 : false;
    var col = p.k == 'item' ? p.it.col : p.k == 'game' ? YE : FG;
    if (i == cur) circ(x, 462, 6, col);
    else if (done) circ(x, 462, 3.5, col);
    else ring(x, 462, 4, DIM, 1);
  }
}
function chip(s, x, y, col) { var w = textw(s, 1) + 16; R(x, y, w, 30, col); TX(s, x + 8, y - 1, BLACK, 1, 0, false); return w; }

// ------------------------------------------------------------------ COVER
function drawCover() {
  var c = now(), h = c ? c.h : 8;
  var hello = h < 5 ? 'GOOD NIGHT' : h < 12 ? 'GOOD MORNING' : h < 18 ? 'GOOD AFTERNOON' : 'GOOD EVENING';
  TX(hello, 240, 60, FG, 2, 1);
  var d = pack ? pack.date : today();
  TX(niceDate(d) || 'TODAY', 240, 102, DIM, 1, 1, false);
  if (pack && c && pack.date != ymd(c)) { chip('OLDER PAPER', 168, 134, WARN); }
  if (wx && wx.now) {
    wxIcon(wx.now.c, 125, 200, 50, wx.now.d);
    TX(deg(wx.now.t), 335, 140, WHITE, 3, 1);
    var td = wx.days && wx.days[0];
    if (td) TX('HI ' + deg(td.hi) + '  LO ' + deg(td.lo), 335, 234, DIM, 1, 1, false);
    var s = wxSentence();
    for (var i = 0; i < s.length && i < 2; i++) TX(cut(s[i], 30), 240, 268 + i * 28, s[i].indexOf('RAIN') >= 0 || s[i].indexOf('SNOW') >= 0 ? BL : s[i].indexOf('FROST') >= 0 ? 0x9ad8ff : CY, 1, 1, false);
  } else {
    wxIcon(3, 125, 200, 50, 1);
    TX(wxBusy ? 'LOOKING OUTSIDE' : (wxErr || 'NO WEATHER YET'), 335, 184, DIM, 1, 1, false);
  }
  if (pack) {
    var hl = wrap(pack.hello || '', 28, 2);
    for (var j = 0; j < hl.length; j++) TX(hl[j], 240, 330 + j * 30, WHITE, 1, 1, false);
    var its = items(), n = its.length + (pack.game ? 1 : 0), bw = Math.min(26, 300 / Math.max(1, n)), x0 = 240 - (n * bw) / 2 - 50;
    for (var k = 0; k < n; k++) {
      var done = k < its.length ? prog.pts[its[k].id] !== undefined : prog.game >= 0, col = k < its.length ? its[k].col : YE;
      if (done) R(x0 + k * bw, 404, bw - 6, 20, col); else F(x0 + k * bw, 404, bw - 6, 20, DIM);
    }
    if (!doneCount()) { if ((T / 600 | 0) % 2) TX('SWIPE ►', x0 + n * bw + 12, 398, FG, 1, 0, false); }
    else TX(total() + ' PTS', x0 + n * bw + 12, 398, YE, 1, 0);
  } else {
    var dd = ''; for (var m = 0; m < (T / 400 | 0) % 4; m++) dd += '.';
    TX(packErr ? 'NO PAPER: ' + packErr : packMsg + dd, 240, 340, packErr ? WARN : FG, 1, 1, false);
    if (packErr) TX('TRYING AGAIN SOON', 240, 374, DIM, 1, 1, false);
  }
}

// ------------------------------------------------------------------ WEATHER
var PXH = 30;
function drawWx() {
  TX('WEATHER · ' + cut(PLACE.name, 18), 240, 60, FG, 1, 1);
  if (!wx) { TX(wxBusy ? 'LOOKING OUTSIDE...' : (wxErr || 'NO WEATHER YET'), 240, 220, DIM, 1, 1, false); return; }
  var ni = nowIdx(), mid = ni + wxView, n = wx.t.length, i, x;
  var a = Math.max(0, Math.floor(ni - 2)), b = Math.min(n - 1, Math.ceil(ni + 50));
  var tmin = 99, tmax = -99;
  for (i = a; i <= b; i++) { var tv = wx.t[i]; if (tv != null) { if (tv < tmin) tmin = tv; if (tv > tmax) tmax = tv; } }
  if (tmax - tmin < 4) { var mm = (tmax + tmin) / 2; tmin = mm - 2; tmax = mm + 2; }
  var ty = function (t) { return 236 - (t - tmin) / (tmax - tmin) * 92; };
  var xOf = function (h) { return 240 + (h - mid) * PXH; };
  var h0 = Math.max(a, Math.floor(mid - 8.5)), h1 = Math.min(b, Math.ceil(mid + 8.5));
  // day (a bit of sky) and night (black)
  for (i = h0; i <= h1; i++) { x = xOf(i); if (wx.d[i]) FA(x, 96, PXH, 212, SKYC, 0.9); }
  // rain: chance (dark) and how much (bright)
  for (i = h0; i <= h1; i++) {
    x = xOf(i); var p = wx.p[i] || 0, r = (wx.r[i] || 0) / 10;
    if (p) R(x + 3, 296 - p * 0.36, PXH - 6, p * 0.36, 0x16304f);
    if (r > 0) R(x + 7, 296 - Math.min(36, 8 + r * 14), PXH - 14, Math.min(36, 8 + r * 14), BL);
  }
  // midnight lines and the day's name
  for (i = h0; i <= h1; i++) if (i % 24 == 0 && i > 0) { x = xOf(i); for (var yy = 100; yy < 300; yy += 12) L(x, yy, x, yy + 6, DIM); }
  // temperature
  for (i = h0; i < h1; i++) { var t1 = wx.t[i], t2 = wx.t[i + 1]; if (t1 == null || t2 == null) continue; TH(xOf(i) + PXH / 2, ty(t1), xOf(i + 1) + PXH / 2, ty(t2), 4, tcol((t1 + t2) / 2)); }
  for (i = h0; i <= h1; i++) {
    if (i % 3) continue;
    x = xOf(i) + PXH / 2; var t = wx.t[i];
    if (t != null) { CI(x, ty(t), 5, tcol(t)); TX(deg(t), x, ty(t) - 36, WHITE, 1, 1, false); }
    wxIcon(wx.c[i], x, 114, 12, wx.d[i]);
    TX(i % 24 == 0 ? DAYS[wday(dayStr(i))].substr(0, 3) : pad(i % 24), x, 298, i % 24 == 0 ? FG : DIM, 1, 1, false);
  }
  // now
  x = xOf(ni) + PXH / 2;
  if (x > 20 && x < 460) { TH(x, 100, x, 300, 2, FG); R(x + 2, 98, 52, 30, BG); TX('NOW', x + 6, 96, FG, 1, 0); }
  // the middle line: that hour
  for (var y2 = 96; y2 < 300; y2 += 8) L(240, y2, 240, y2 + 4, WHITE);
  var hi = Math.floor(mid + 0.5);
  if (hi >= 0 && hi < n) {
    var ds = dayStr(hi), lab = (dayStr(hi) == dayStr(Math.floor(ni)) ? '' : DAYS[wday(ds)].substr(0, 3) + ' ') + pad(hi % 24) + ':00  ' + deg(wx.t[hi]) + '  RAIN ' + (wx.p[hi] || 0) + '%' + (wx.r[hi] ? ' ' + (wx.r[hi] / 10).toFixed(1) + 'MM' : '');
    TX(cut(lab, 30), 240, 324, WHITE, 1, 1, false);
  }
  // the next 5 days
  var days = wx.days || [];
  for (var k = 0; k < 5 && k < days.length; k++) {
    var dx = 40 + k * 80 + 40, dd = days[k];
    TX(k == 0 ? 'TODAY' : DAYS[wday(dd.d)].substr(0, 3), dx, 356, k == 0 ? FG : DIM, 1, 1, false);
    wxIcon(dd.c, dx, 404, 13, 1);
    TX(Math.round(dd.hi) + '/' + Math.round(dd.lo), dx, 420, tcol(dd.hi), 1, 1, false);
    if (k) L(dx - 40, 362, dx - 40, 444, 0x202830);
  }
}
function dayStr(i) {
  var d = new Date((dayNum(wx.h0) + Math.floor(i / 24)) * 864e5);
  return d.getUTCFullYear() + '-' + pad(d.getUTCMonth() + 1) + '-' + pad(d.getUTCDate());
}

// ------------------------------------------------------------------ a story (or a thing to learn)
function itemPhase(it) { return it._phase || (prog.pts[it.id] !== undefined ? 'read' : 'intro'); }
var playBtn = [90, 352, 300, 56], readBtn = [120, 412, 240, 36];
function drawItem(it) {
  var ph = itemPhase(it), right = (it.kind == 'learn' ? 'LEARN ' : 'NEWS ') + it.n + '/' + it.of;
  chip(cut(it.cat, 16), 36, 62, it.col);
  if (ph == 'intro') {
    TX(right, 444, 62, DIM, 1, 2, false);
    icon(it.icon || (it.kind == 'learn' ? 'book' : 'globe'), 240, 172 + Math.sin(T / 500) * 4, 48, it.col);
    for (var i = 0; i < it._tz.length; i++) TX(it._tz[i], 240, 228 + i * 30, WHITE, 1, 1, false);
    TX('GAME: ' + (GNAME[it.game && it.game.type] || '?'), 240, 320, DIM, 1, 1, false);
    var pulse = (T / 500 | 0) % 2;
    btn('► PLAY', playBtn[0], playBtn[1], playBtn[2], playBtn[3], pulse, it.col);
    TX('OR JUST READ IT', 240, 414, DIM, 1, 1, false);
    return;
  }
  // read
  var p = prog.pts[it.id];
  if (p !== undefined) TX(prog.v[it.id] === 'READ' ? 'READ' : '+' + p, 444, 62, p >= 60 ? GR : p > 0 ? YE : DIM, 1, 2);
  var y = 98;
  for (var h = 0; h < it._hl.length; h++) { TX(it._hl[h], 240, y, WHITE, 2, 1); y += 40; }
  var v = prog.v[it.id];
  if (v && v != 'READ') { TX(cut(v, 30), 240, y + 2, p >= 60 ? GR : WARN, 1, 1, false); y += 32; }
  y += 6;
  var maxL = Math.floor((408 - y) / 30), sum = it._sum;
  readOff = clamp(readOff, 0, Math.max(0, sum.length - maxL));
  for (var k = 0; k < maxL && k + readOff < sum.length; k++) TX(sum[k + readOff], 36, y + k * 30, FG, 1, 0, false);
  if (sum.length > maxL) {
    var sh = 408 - y, th = Math.max(20, sh * maxL / sum.length), tt = y + (sh - th) * readOff / Math.max(1, sum.length - maxL);
    R(452, y, 2, sh, 0x202830); R(450, tt, 6, th, DIM);
  }
  if (it._src) TX(it._src, 240, 414, DIM, 1, 1, false);
}
function startPlay(it) {
  var g = mkGame(it.game);
  if (!g) { it._phase = 'read'; finish(it, 0, 'READ'); return; }
  play = g; playPage = it; mode = 'play'; fps(30); beep('ok');
}
function endPlay() {
  var it = playPage;
  if (play && play.done) finish(it, play.pts, play.verdict);
  play = null; playPage = null; mode = 'browse'; fps(20);
  if (it) it._phase = 'read';
  if (newPack) usePack(newPack);
}

// ------------------------------------------------------------------ TODAY'S GAME
var dgBtn = [90, 352, 300, 56];
function drawGamePage() {
  var g = pack && pack.game || {};
  chip('TODAY\'S GAME', 36, 62, YE);
  if (prog.game >= 0) TX('BEST ' + prog.game, 444, 62, YE, 1, 2);
  TX(cut(big(g.name || (DG && DG.name) || 'GAME'), 21), 240, 102, WHITE, 2, 1);
  icon(g.icon || 'game', 240, 196 + Math.sin(T / 400) * 4, 44, YE);
  var how = wrap(g.how || (DG && DG.how) || '', 28, 3);
  for (var i = 0; i < how.length; i++) TX(how[i], 240, 252 + i * 30 - (how.length > 2 ? 10 : 0), FG, 1, 1, false);
  if (DG) btn('► PLAY', dgBtn[0], dgBtn[1], dgBtn[2], dgBtn[3], (T / 500 | 0) % 2, YE);
  else TX(dgErr ? 'IT DIDN\'T LOAD: ' + cut(dgErr, 14) : (dgBusy ? 'LOADING THE GAME...' : 'NO GAME TODAY'), 240, 366, dgErr ? WARN : DIM, 1, 1, false);
  if (DG) TX('HOLD - OR TAP X TO STOP', 240, 414, DIM, 1, 1, false);
}
function dgCall(fn, a, b, c) {
  if (!DG || typeof DG[fn] != 'function') return undefined;
  try { return DG[fn](a, b, c); }
  catch (e) { dgErr = String(e && e.message || e); print('game ' + fn + ': ' + dgErr); DG = null; mode = 'browse'; fps(20); beep('err'); return undefined; }
}
function startDG() {
  if (!DG) return;
  DG.over = false; DG.score = 0; dgOver = 0; dgResult = -1;
  mode = 'dg'; fps(30); beep('ok');
  dgCall('init');
}
function stopDG() { mode = 'browse'; fps(20); cls(); if (newPack) usePack(newPack); }

// ------------------------------------------------------------------ SCORE
function drawEnd() {
  TX('THAT\'S TODAY', 240, 62, FG, 2, 1);
  TX('' + total(), 240, 108, YE, 3, 1);
  TX('POINTS', 240, 204, DIM, 1, 1, false);
  var its = items(), n = its.length + (pack && pack.game ? 1 : 0), w = Math.min(36, 400 / Math.max(1, n)), x0 = 240 - n * w / 2;
  for (var k = 0; k < n; k++) {
    var done = k < its.length ? prog.pts[its[k].id] !== undefined : prog.game >= 0, col = k < its.length ? its[k].col : YE;
    if (done) { R(x0 + k * w + 3, 244, w - 6, w - 6, col); TX('✓', x0 + k * w + w / 2, 244 + (w - 6) / 2 - 16, BLACK, 1, 1, false); }
    else F(x0 + k * w + 3, 244, w - 6, w - 6, DIM);
  }
  TX('STREAK: ' + (streak.n || 0) + ' DAY' + (streak.n == 1 ? '' : 'S'), 240, 296, WHITE, 1, 1);
  TX('NEXT PAPER: TOMORROW 06:00', 240, 334, DIM, 1, 1, false);
  if (pack && pack.made) { var m = /T(\d\d:\d\d)/.exec(pack.made); if (m) TX('THIS ONE WAS PRINTED AT ' + m[1], 240, 368, DIM, 1, 1, false); }
  if (doneCount() >= n && n) {
    for (var i = 0; i < 24; i++) {
      var a = i * 2.4 + T / 900, r = 120 + ((T / 6 + i * 37) % 160);
      pset(240 + OX + Math.cos(a) * r, 240 + Math.sin(a) * r * 0.8, [YE, PK, CY, GR][i % 4]);
      circ(240 + OX + Math.cos(a) * r, 240 + Math.sin(a) * r * 0.8, 2, [YE, PK, CY, GR][i % 4]);
    }
    TX('ALL DONE!', 240, 404, GR, 1, 1);
  }
}

// ------------------------------------------------------------------ the cube calls these
function init() {
  var p = load('p', null); if (p && p.date) prog = p;
  var s = load('s', null); if (s && s.n !== undefined) streak = s;
  build();
  fps(20);
  if (typeof stayAwake == 'function') stayAwake(false);       // NEWS-CUBE: the screen may sleep while reading
  loadPack(); loadWx();
}

function update(dt) {
  T += dt;
  if (mode == 'play' && play) { play.update(dt); if (play.done) endPlay(); }
  if (mode == 'dg' && DG) {
    dgCall('update', dt);
    if (DG && DG.over && !dgOver) { dgOver = T; dgResult = Math.round(+DG.score || 0); if (dgResult > prog.game) { prog.game = dgResult; save('p', prog); } if (prog.game < 0) { prog.game = 0; save('p', prog); } markDay(); beep('alarm'); }
  }
  if (typeof stayAwake == 'function') stayAwake(mode != 'browse');
  if (T - checkAt > 15000) {
    checkAt = T;
    var d = today();
    if (!packBusy && (!pack ? T - packTry > 30000 : (d && d != pack.date && T - packTry > 20 * 60000))) loadPack();
    if (!wxBusy && (wx ? T - wxAt > 30 * 60000 : T - wxTry > 30000)) loadWx();
    if (pack && pack.game && !DG && !dgBusy && !dgErr && dgFor != pack.date) loadGame();
  }
}

function draw() {
  if (mode == 'dg' && DG) {
    dgCall('draw');
    if (!DG) return;
    ring(40, 40, 18, DIM, 2); line(32, 32, 48, 48, DIM); line(48, 32, 32, 48, DIM);
    if (dgOver) {
      rect(60, 140, 360, 230, BG); box(60, 140, 360, 230, YE);
      text('GAME OVER', 240, 158, YE, 2, 1);
      text('' + dgResult, 240, 204, WHITE, 2, 1);
      text(dgResult >= prog.game ? 'YOUR BEST TODAY!' : 'BEST TODAY: ' + prog.game, 240, 252, FG, 1, 1, false);
      text('TAP: PLAY AGAIN', 240, 290, DIM, 1, 1, false);
      text('X OR HOLD - : STOP', 240, 320, DIM, 1, 1, false);
    }
    return;
  }
  cls();
  if (mode == 'play' && play) {
    topBar();
    OX = 0;
    play.draw();
    return;
  }
  topBar();
  var f = ease((T - slideAt) / 260);
  if (f < 1 && from >= 0 && from < pages.length) {
    OX = -slideDir * 480 * f; drawPage(pages[from]);
    OX = slideDir * 480 * (1 - f); drawPage(pages[cur]);
  } else { OX = 0; drawPage(pages[cur]); }
  OX = 0;
  dots();
}
function drawPage(p) {
  if (!p) return;
  if (p.k == 'cover') drawCover();
  else if (p.k == 'wx') drawWx();
  else if (p.k == 'item') drawItem(p.it);
  else if (p.k == 'game') drawGamePage();
  else if (p.k == 'end') drawEnd();
}

function touch(type, x, y) {
  if (mode == 'play' && play) { if (play.touch) play.touch(type, x, y); return; }
  if (mode == 'dg') {
    if (type == 'tap' && x < 76 && y < 76) { stopDG(); return; }
    if (dgOver) { if (type == 'tap' && T - dgOver > 600) startDG(); return; }
    dgCall('touch', type, x, y); return;
  }
  var p = pages[cur];
  if (type == 'down') drag = { x0: x, y0: y, x: x, y: y, view: wxView, off: readOff };
  else if (type == 'move' && drag) {
    drag.x = x; drag.y = y;
    if (p.k == 'wx' && drag.y0 > 90 && drag.y0 < 345) wxView = clamp(drag.view - (x - drag.x0) / PXH, -1, 44);
    if (p.k == 'item' && itemPhase(p.it) == 'read') readOff = Math.max(0, drag.off - Math.round((y - drag.y0) / 30));
  } else if (type == 'up') drag = null;
  else if (type == 'tap') {
    if (p.k == 'item' && itemPhase(p.it) == 'intro') {
      if (hit(x, y, playBtn)) startPlay(p.it);
      else if (hit(x, y, readBtn)) { p.it._phase = 'read'; finish(p.it, 0, 'READ'); beep('key'); }
    } else if (p.k == 'game' && DG && hit(x, y, dgBtn)) startDG();
    else if (p.k == 'cover' && !pack && packErr) loadPack();
  }
}

function swipe(dir) {
  if (mode == 'play' && play) { if (play.swipe) play.swipe(dir); return; }
  if (mode == 'dg') { dgCall('swipe', dir); return; }
  var p = pages[cur];
  // dragging the weather timeline or scrolling a story is not turning the page
  if (p.k == 'wx' && drag && drag.y0 > 90 && drag.y0 < 345) return;
  if (dir == 'left') go(cur + 1, 1);
  else if (dir == 'right') go(cur - 1, -1);
  else if (p.k == 'item' && itemPhase(p.it) == 'read') readOff += dir == 'up' ? 3 : -3;
}

function key(k) {
  if (mode == 'play' && play) {
    if (k == 'back') { play = null; mode = 'browse'; fps(20); beep('thud'); return true; }
    return play.key ? (play.key(k), true) : true;
  }
  if (mode == 'dg') {
    if (k == 'back') { stopDG(); return true; }
    if (dgOver && k == 'ok') { startDG(); return true; }
    dgCall('key', k); return true;
  }
  var p = pages[cur];
  if (k == 'next') { go(cur + 1, 1); return true; }
  if (k == 'prev') { go(cur - 1, -1); return true; }
  if (k == 'ok') {
    if (p.k == 'item' && itemPhase(p.it) == 'intro') startPlay(p.it);
    else if (p.k == 'game' && DG) startDG();
    else if (p.k == 'cover') go(cur + 1, 1);
    return true;
  }
  if (k == 'back') { if (cur != 0) { go(0, -1); return true; } return false; }
  return false;
}

function onmsg(m) {
  if (m && m.cmd == 'reload') { loadPack(); loadWx(); }
  if (m && m.cmd == 'page' && m.n !== undefined) {           // the control page (or the simulator): show page n
    if (mode == 'play') { play = null; mode = 'browse'; fps(20); }
    if (mode == 'dg') stopDG();
    go(clamp(m.n | 0, 0, pages.length - 1));
  }
}
