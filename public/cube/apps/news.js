// NEWS: the morning paper on the ERROR-CUBE (and NEWS-CUBE, which starts in it), printed like an old newspaper.
// Every morning at about 06:00 a new paper lands on error.blue (public/news/today.json, made by a scheduled task:
// esp32/NewsCube/DAILY.md): the news, each story with a halftone picture and a little game; things to learn; and a
// brand-new game of the day (a JavaScript file, loaded with new Function). The weather is live (/api/news/weather).
//
// Pages (swipe, or - / + round and round):
//   FRONT PAGE   the masthead, the date, the lead story with its picture, the weather, what's inside
//   THE WEATHER  a 48-hour timeline you drag (temperature, rain, day and night) and the next 5 days
//   NEWS         each story: its headline, picture and teaser, PLAY its game (quiz, true or false, guess the
//                number, put in order, word scramble, catch) or read it: the whole story scrolls
//   LEARN        cool things to learn, the same way
//   TODAY'S GAME the game of the day
//   THE SCORE    today's points, your streak
// The weather is in the running head of every page. Hold - : back to the front page (there: leave).
// Newspaper letters and pictures: ptext() / picture() (NEWS-CUBE 1.1+); older firmware draws the DOS letters.
// Runs in Duktape (ES5): no let / const / arrow functions / template strings.

var APPV = '3.7';
var PLACE = { name: 'Mühlenfließ', lat: 52.149, lon: 12.846 };     // the paper can say another place

// ------------------------------------------------------------------ the paper and its inks
var PAPER = 0xefe6cf, PAPER2 = 0xe0d5b9, INK = 0x1c1a16, INK2 = 0x6b6355, INK3 = 0xb3a993;
FG = INK; BG = PAPER; DIM = INK2; WHITE = 0xfbf7ec; BLACK = INK; RED = 0xa3281f; WARN = 0xa8740f;
var CY = 0x2c4a78, PK = 0x7d2c5a, YE = 0xa8740f, GR = 0x2f6b3a, BL = 0x2c4a78, GY = 0x8a8170, OR = 0xb4561b, SKYC = PAPER2;

// fonts (ptext): body, italic, bold, headline, masthead, big numbers
var BODY = 0, ITAL = 1, BOLD = 2, HEAD = 3, MAST = 4, BIG = 5;
var HAS_PT = typeof ptext == 'function', HAS_PIC = typeof picture == 'function', HAS_CLIP = typeof clip == 'function';
var LH = HAS_PT ? [pfont(0)[0], pfont(1)[0], pfont(2)[0], pfont(3)[0], pfont(4)[0], pfont(5)[0]] : [32, 32, 32, 42, 42, 96];
var STEP = HAS_PT ? [26, 25, 23, 33, 61, 70] : [30, 30, 30, 40, 42, 96];       // line to line

var T = 0;
var pack = null, packBusy = false, packTry = -1e9, packErr = '';
var wx = null, wxBusy = false, wxAt = -1e9, wxTry = -1e9, wxErr = '';
var DG = null, dgErr = '', dgBusy = false, dgFor = '', dgOver = 0, dgResult = -1, dgRetry = 0;
var PICS = {};
var pages = [], cur = 0, from = -1, slideAt = -1e9, slideDir = 1;
var prog = { date: '', pts: {}, v: {}, game: -1 }, streak = { last: '', n: 0 };
var mode = 'browse', play = null, playPage = null, drag = null;
var wxView = 6, readOff = 0, OX = 0, checkAt = 0, newPack = null;

// ------------------------------------------------------------------ drawing, moved by OX (pages slide)
function R(x, y, w, h, c) { rect(x + OX, y, w, h, c); }
function F(x, y, w, h, c) { frame(x + OX, y, w, h, c); }
function L(a, b, c, d, col) { line(a + OX, b, c + OX, d, col); }
function TH(a, b, c, d, t, col) { thick(a + OX, b, c + OX, d, t, col); }
function CI(x, y, r, c) { if (r > 0.6) circ(x + OX, y, r, c); }
function RI(x, y, r, c, t) { ring(x + OX, y, r, c, t || 2); }
function BX(x, y, w, h, c) { F(x, y, w, h, c); F(x + 3, y + 3, w - 6, h - 6, c); }
function rule(x, y, w, t, c) { R(x, y, w, t || 1, c === undefined ? INK : c); }
// newspaper letters (falls back to the DOS letters on older firmware)
function dosSize(f) { return f == BIG ? 3 : (f == HEAD || f == MAST) ? 2 : 1; }
function PT(s, x, y, c, f, align) {
  s = String(s == null ? '' : s);
  if (HAS_PT) return ptext(s, x + OX, y, c, f || 0, align || 0);
  return text(f == HEAD || f == MAST ? big(s) : s, x + OX, y, c, dosSize(f || 0), align || 0, false);
}
function PW(s, f) { return HAS_PT ? ptextw(String(s), f || 0) : textw(String(s), dosSize(f || 0)); }

function clamp(v, a, b) { return v < a ? a : v > b ? b : v; }
function pad(n) { return (n < 10 ? '0' : '') + n; }
function ease(f) { f = clamp(f, 0, 1); return 1 - (1 - f) * (1 - f) * (1 - f); }
function rnd(n) { return Math.floor(Math.random() * n); }
function shuffle(a) { for (var i = a.length - 1; i > 0; i--) { var j = rnd(i + 1), t = a[i]; a[i] = a[j]; a[j] = t; } return a; }
function up(s) { return String(s == null ? '' : s).toUpperCase(); }
function cap(s) { s = String(s || '').toLowerCase(); return s.charAt(0).toUpperCase() + s.substr(1); }
var FOLD = { 'À': 'A', 'Á': 'A', 'Â': 'A', 'Ã': 'A', 'Ä': 'A', 'Å': 'A', 'Æ': 'AE', 'Ç': 'C', 'È': 'E', 'É': 'E', 'Ê': 'E', 'Ë': 'E',
  'Ì': 'I', 'Í': 'I', 'Î': 'I', 'Ï': 'I', 'Ñ': 'N', 'Ò': 'O', 'Ó': 'O', 'Ô': 'O', 'Õ': 'O', 'Ö': 'O', 'Ø': 'O', 'Ù': 'U', 'Ú': 'U',
  'Û': 'U', 'Ü': 'U', 'Ý': 'Y', 'ß': 'SS', 'Ł': 'L', 'Ś': 'S', 'Š': 'S', 'Ž': 'Z', 'Č': 'C', 'Ř': 'R', '\u2018': "'", '\u2019': "'",
  '\u201C': '"', '\u201D': '"', '\u2013': '-', '\u2014': '-', '\u2026': '...', '\u20AC': 'EUR' };
function big(s) { s = up(s); var o = ''; for (var i = 0; i < s.length; i++) { var c = s.charAt(i); o += FOLD[c] !== undefined ? FOLD[c] : (c.charCodeAt(0) < 128 || c == '°' ? c : ''); } return o; }

// words into lines that fit width pixels (word widths are kept: measuring is the slow part)
var WC = [{}, {}, {}, {}, {}, {}];
function ww(w, f) { var c = WC[f], v = c[w]; if (v === undefined) { v = PW(w, f); c[w] = v; } return v; }
function pwrap(s, f, width, max) {
  var w = String(s == null ? '' : s).replace(/\s+/g, ' ').replace(/^ | $/g, '').split(' '), out = [], l = '', lw = 0, sp = ww(' ', f);
  for (var i = 0; i < w.length; i++) {
    var x = w[i]; if (!x) continue;
    var xw = ww(x, f);
    if (!l) { l = x; lw = xw; } else if (lw + sp + xw <= width) { l += ' ' + x; lw += sp + xw; } else { out.push(l); l = x; lw = xw; }
  }
  if (l) out.push(l);
  if (max && out.length > max) { out = out.slice(0, max); out[max - 1] = fit(out[max - 1] + '…', f, width); }
  return out;
}
function fit(s, f, width) { s = String(s); if (PW(s, f) <= width) return s; while (s.length > 1 && PW(s + '…', f) > width) s = s.substr(0, s.length - 1); return s.replace(/[ .,…]+$/, '') + '…'; }
function cut(s, n) { s = String(s == null ? '' : s); return s.length > n ? s.substr(0, n - 1) + '.' : s; }

// ------------------------------------------------------------------ the date and time
function now() { return clock(); }
function ymd(c) { return c ? c.year + '-' + pad(c.mon) + '-' + pad(c.day) : ''; }
function today() { return ymd(now()); }
var DAYS = ['SUNDAY', 'MONDAY', 'TUESDAY', 'WEDNESDAY', 'THURSDAY', 'FRIDAY', 'SATURDAY'];
var MONS = ['JANUARY', 'FEBRUARY', 'MARCH', 'APRIL', 'MAY', 'JUNE', 'JULY', 'AUGUST', 'SEPTEMBER', 'OCTOBER', 'NOVEMBER', 'DECEMBER'];
function dayNum(s) { var m = /^(\d{4})-(\d\d)-(\d\d)/.exec(s || ''); return m ? Date.UTC(+m[1], +m[2] - 1, +m[3]) / 864e5 : 0; }
function wday(s) { return new Date(dayNum(s) * 864e5).getUTCDay(); }
function niceDate(s) { var m = /^(\d{4})-(\d\d)-(\d\d)/.exec(s || ''); return m ? DAYS[wday(s)] + ', ' + (+m[3]) + ' ' + MONS[+m[2] - 1] + ' ' + m[1] : ''; }
function yesterday(s) { var d = new Date((dayNum(s) - 1) * 864e5); return d.getUTCFullYear() + '-' + pad(d.getUTCMonth() + 1) + '-' + pad(d.getUTCDate()); }
function issueNo(s) { return Math.max(1, Math.round(dayNum(s) - dayNum('2026-11-30')) + 1); }

// ------------------------------------------------------------------ loading: one download at a time
var Q = [], qBusy = false, qAt = 0;
// the paper on the cube (fsave / fload, ERROR-CUBE 1.6.4 / NEWS-CUBE 1.1): C:\appdata\news\. NEWS-CUBE downloads the
// day there every morning by itself (also with the screen off); this app keeps what it downloads there too. So the
// paper, its pictures and game and the weather for the day are on the cube: the whole day works without WiFi.
var HAS_F = typeof fload == 'function' && typeof fsave == 'function';
function cname(path) {          // "/news/days/2026-11-30/sport.pic" -> "2026-11-30_sport.pic" (as the firmware names it)
  var s = String(path || '').replace(/\?.*$/, '').replace(/^\/+/, '').replace(/^news\/days\//, '').replace(/\//g, '_');
  return /^[A-Za-z0-9_-][A-Za-z0-9._-]{0,47}$/.test(s) ? s : '';
}
function cget(name) { if (!HAS_F || !name) return null; try { return fload(name); } catch (e) { return null; } }
function cput(name, txt) { if (HAS_F && name && txt) try { fsave(name, txt); } catch (e) { print('fsave ' + name + ': ' + (e && e.message)); } }
function cjson(name) { var t = cget(name); if (!t) return null; try { return JSON.parse(t); } catch (e) { return null; } }
function fetchq(path, cb, first) { if (first) Q.unshift([path, cb]); else Q.push([path, cb]); pump(); }
function pump() {
  if (qBusy || !Q.length) return;
  var j = Q.shift(); qBusy = true; qAt = T;
  get(j[0], function (st, txt) {
    qBusy = false;
    try { j[1](st, txt); } catch (e) { print('fetch ' + j[0] + ': ' + (e && e.message)); }
    pump();
  });
}
function offerPack(p) {
  if (!p || !p.date) return false;
  if (pack && (pack.date > p.date || (pack.date == p.date && pack.made == p.made))) return false;
  if (newPack && newPack.date == p.date && newPack.made == p.made) return false;
  if (mode != 'browse') newPack = p; else usePack(p);
  return true;
}
function loadPack(net) {
  // first the paper on the cube; error.blue only if that isn't today's (or asked)
  packTry = T;
  var c = cjson('day.json');
  if (c && c.date) { offerPack(c); packErr = ''; }
  var d = today();
  if (!net && c && c.date && d && c.date >= d) return;
  if (packBusy) return;
  packBusy = true; packTry = T;
  fetchq('/news/today.json?t=' + Math.floor(ms()), function (st, txt) {
    packBusy = false;
    if (st != 200) { packErr = st ? 'error.blue said ' + st : 'no connection'; return; }
    var p;
    try { p = JSON.parse(txt); } catch (e) { packErr = 'the paper is broken'; return; }
    if (!p || !p.date) { packErr = 'the paper is empty'; return; }
    packErr = '';
    var have = cjson('day.json');
    if (!have || !have.date || p.date > have.date || (p.date == have.date && p.made != have.made)) cput('day.json', txt);
    offerPack(p);
  }, true);
}
function usePack(p) {
  pack = p; newPack = null;
  if (p.place && p.place.lat !== undefined) PLACE = { name: p.place.name || PLACE.name, lat: +p.place.lat, lon: +p.place.lon };
  if (prog.date != p.date) { prog = { date: p.date, pts: {}, v: {}, game: -1 }; save('p', prog); }
  PICS = {};
  build();
  cur = 0; from = -1; readOff = 0; fpOff = 0; FP = null;
  DG = null; dgErr = ''; dgFor = '';
  if (!wx || T - wxAt > 60000) loadWx();
  loadGame();
  loadPics();
}
function wxCache() {
  var w = cjson('wx.json');
  if (w && w.ok && w.t && w.t.length && (!wx || !wx.at || (w.at || '') > wx.at)) { wx = w; wxAt = T; wxErr = ''; return true; }
  return false;
}
function loadWx() {
  if (!wx) wxCache();
  if (wxBusy) return;
  wxBusy = true; wxTry = T;
  fetchq('/api/news/weather?lat=' + PLACE.lat + '&lon=' + PLACE.lon, function (st, txt) {
    wxBusy = false;
    if (st != 200) { wxErr = st ? 'weather: ' + st : 'no weather'; return; }
    var w = JSON.parse(txt); if (w && w.ok && w.t && w.t.length) { wx = w; wxAt = T; wxErr = ''; cput('wx.json', txt); } else wxErr = 'weather broken';
  });
}
function useGame(src) {
  try {
    var f = new Function(src + '\n;return typeof GAME == "object" ? GAME : null;');
    var g = f();
    if (!g || typeof g.draw != 'function') { dgErr = 'no game in the file'; return false; }
    DG = g; dgErr = ''; return true;
  } catch (e) { dgErr = String(e && e.message || e); print('game: ' + dgErr); return false; }
}
function loadGame() {
  if (!pack || !pack.game || !pack.game.file || dgBusy) return;
  dgFor = pack.date;
  var file = pack.game.file, cn = cname(file), c = cget(cn);
  if (c && useGame(c)) return;
  dgBusy = true;
  fetchq(file + '?d=' + pack.date, function (st, src) {
    dgBusy = false;
    if (st != 200) { dgErr = st ? 'could not load it (' + st + ')' : 'no WiFi to fetch it'; dgRetry = T + 60000; return; }
    if (useGame(src)) cput(cn, src);
  });
}
// the pictures: halftone, 1 bit a pixel, base64 ({w, h, bpp, s, d}): the page you're on first
function loadPics() {
  if (!HAS_PIC || !pack) return;
  for (var i = 0; i < pages.length; i++) { var p = pages[i]; var it = p.k == 'item' ? p.it : p.k == 'game' ? pack.game : null; if (it && it.pic) loadPic(it.pic); }
}
function loadPic(path, first) {
  if (!HAS_PIC || !path || PICS[path]) return;
  var cn = cname(path), c = cjson(cn);
  if (c && c.d && c.w) { PICS[path] = c; return; }
  PICS[path] = 'loading';
  fetchq(path + '?d=' + (pack ? pack.date : ''), function (st, txt) {
    if (st != 200) { PICS[path] = 'fail'; return; }
    var o = JSON.parse(txt);
    PICS[path] = o && o.d && o.w ? o : 'fail';
    if (PICS[path] != 'fail') cput(cn, txt);
  }, first);
}
function pic(path) { var o = path && PICS[path]; return o && typeof o == 'object' ? o : null; }

// ------------------------------------------------------------------ the pages
var CATC = { WORLD: 0x2c4a78, UKRAINE: 0x1d5fa0, NETHERLANDS: 0xb4561b, NL: 0xb4561b, EUROPE: 0x2c4a78, TECH: 0x2f6b3a, SCIENCE: 0x2f6b3a, SPACE: 0x7d2c5a,
  SPORT: 0x2f6b3a, CLIMATE: 0x2f6b3a, MONEY: 0xa8740f, CULTURE: 0x7d2c5a, LEARN: 0x7d2c5a, HEALTH: 0xa3281f };
var GSHORT = { quiz: 'QUIZ', truefalse: 'TRUE OR FALSE', guess: 'GUESS', order: 'IN ORDER', scramble: 'SCRAMBLE', catch: 'CATCH' };
function prepItem(it, kind, n, of) {
  it.kind = kind; it.n = n; it.of = of;
  it.id = it.id || (kind.charAt(0) + n);
  it.cat = up(it.cat || (kind == 'learn' ? 'LEARN' : 'NEWS'));
  it.col = it.color ? parseInt(String(it.color).replace('#', ''), 16) : (CATC[it.cat] || (kind == 'learn' ? PK : CY));
  it.headline = it.headline || it.title || '';
  it.summary = it.summary || it.fact || '';
  it._hl = pwrap(it.headline, HEAD, 420, 3);
  it._tz = pwrap(it.teaser || '', ITAL, 420, 2);
  it._read = null;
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
function total() { var s = 0; for (var k in prog.pts) s += prog.pts[k] || 0; if (prog.game > 0) s += Math.min(prog.game, 300); return s; }
function doneCount() { var it = items(), d = 0; for (var i = 0; i < it.length; i++) if (prog.pts[it[i].id] !== undefined) d++; return d + (prog.game >= 0 ? 1 : 0); }
function markDay() { var d = prog.date; if (streak.last == d) return; streak.n = streak.last == yesterday(d) ? streak.n + 1 : 1; streak.last = d; save('s', streak); }
function finish(it, pts, verdict) { prog.pts[it.id] = Math.round(clamp(pts, 0, 100)); prog.v[it.id] = cut(verdict, 60); it._read = null; save('p', prog); markDay(); }

function go(to, dir) {
  if (to < 0 || to >= pages.length || to == cur) { if (to < 0 || to >= pages.length) beep('thud'); return; }
  from = cur; cur = to; slideAt = T; slideDir = dir || (to > from ? 1 : -1);
  stopTalk();
  readOff = 0; beep('move');
  var p = pages[cur], it = p.k == 'item' ? p.it : p.k == 'game' && pack ? pack.game : null;
  if (it && it.pic && !PICS[it.pic]) loadPic(it.pic, true);
}

// ------------------------------------------------------------------ the weather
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
var WXWORD = { clear: 'clear', part: 'sun and cloud', cloud: 'cloudy', fog: 'fog', drizzle: 'drizzle', rain: 'rain', snow: 'snow', storm: 'thunder' };
function nowIdx() {
  if (!wx) return 0;
  var c = now(), base = dayNum(wx.h0);
  if (c) return (dayNum(ymd(c)) - base) * 24 + c.h + c.m / 60;
  var m = /T(\d\d):(\d\d)/.exec(wx.at || '');
  return m ? (+m[1] + +m[2] / 60) + (T - wxAt) / 3600000 : 0;
}
function wxCur() {               // the weather now: the download's "now" if it's from this hour, else that hour's forecast
  if (!wx) return null;
  var c = now(), m = /^(\d{4}-\d\d-\d\d)T(\d\d):(\d\d)/.exec(wx.at || '');
  if (wx.now && (!c || (m && dayNum(m[1]) == dayNum(ymd(c)) && Math.abs(c.h * 60 + c.m - (+m[2] * 60 + +m[3])) < 60))) return wx.now;
  var i = Math.floor(nowIdx()), t = hourVal(wx.t, i);
  if (t == null) return wx.now || null;
  return { t: t, c: hourVal(wx.c, i), d: hourVal(wx.d, i), w: hourVal(wx.w, i), p: hourVal(wx.p, i) };
}
// the forecast on the cube is the one from the morning (or the last time there was WiFi): say from when, once it's
// older than 2 hours (no WiFi: it all still works from it, hour by hour, for days)
function wxFrom() {
  var m = wx && /^(\d{4}-\d\d-\d\d)T(\d\d):(\d\d)/.exec(wx.at || ''), c = now();
  if (!m || !c) return '';
  var age = (dayNum(ymd(c)) - dayNum(m[1])) * 24 + c.h + c.m / 60 - (+m[2] + +m[3] / 60);
  if (age < 2) return '';
  return ' · from ' + (age >= 20 ? cap(DAYS[wday(m[1])].substr(0, 3)) + ' ' : '') + m[2] + ':' + m[3];
}
function hourVal(arr, i) { i = Math.floor(i); return arr && i >= 0 && i < arr.length ? arr[i] : null; }
function deg(v) { return v == null ? '--' : Math.round(v) + '°'; }
function wxSentence() {
  if (!wx) return [];
  var i0 = Math.floor(nowIdx()), wet = function (i) { var p = hourVal(wx.p, i), r = hourVal(wx.r, i), k = wxKind(hourVal(wx.c, i)); return (r != null && r >= 2) || (p != null && p >= 55) || k == 'rain' || k == 'storm' || k == 'snow'; };
  var snow = function (i) { return wxKind(hourVal(wx.c, i)) == 'snow'; };
  var s, j;
  if (wet(i0)) { for (j = i0 + 1; j < i0 + 13 && wet(j); j++) {} s = (snow(i0) ? 'Snow' : 'Rain') + (j >= i0 + 13 ? ' all day' : ' until ' + pad(j % 24) + ':00'); }
  else { for (j = i0 + 1; j < i0 + 13 && !wet(j); j++) {} s = j >= i0 + 13 ? 'Dry for 12 hours' : (snow(j) ? 'Snow' : 'Rain') + ' from ' + pad(j % 24) + ':00 (' + (hourVal(wx.p, j) || 0) + '%)'; }
  var out = [s], lo = 99, w = 0;
  for (j = i0; j < i0 + 13; j++) { var t = hourVal(wx.t, j), v = hourVal(wx.w, j); if (t != null && t < lo) lo = t; if (v != null && v > w) w = v; }
  if (lo <= 0) out.push('Frost, down to ' + Math.round(lo) + '°');
  else if (w >= 40) out.push('Windy, gusts to ' + w + ' km/h');
  return out;
}
// a weather picture in ink: code, middle, radius, day (1) or night (0)
function wxIcon(code, x, y, r, day) {
  var k = wxKind(code), t = T;
  var sun = function (sx, sy, sr) {
    CI(sx, sy, sr * 0.42, 0xd9a53a); RI(sx, sy, sr * 0.42, INK, Math.max(1, sr / 16));
    for (var i = 0; i < 8; i++) { var a = i * Math.PI / 4 + t / 5000; TH(sx + Math.cos(a) * sr * 0.6, sy + Math.sin(a) * sr * 0.6, sx + Math.cos(a) * sr * 0.88, sy + Math.sin(a) * sr * 0.88, Math.max(1, sr / 14), INK); }
  };
  var moon = function (mx, my, mr) { CI(mx, my, mr * 0.44, INK2); CI(mx + mr * 0.2, my - mr * 0.16, mr * 0.38, PAPER); };
  var cloud = function (cx, cy, cr, c) {
    var o = Math.max(1, cr / 14);
    CI(cx - cr * 0.32, cy + cr * 0.06, cr * 0.3 + o, INK); CI(cx + cr * 0.04, cy - cr * 0.14, cr * 0.4 + o, INK); CI(cx + cr * 0.4, cy + cr * 0.08, cr * 0.28 + o, INK);
    R(cx - cr * 0.62 - o, cy + cr * 0.06, cr * 1.3 + 2 * o, cr * 0.3 + o, INK);
    CI(cx - cr * 0.32, cy + cr * 0.06, cr * 0.3, c); CI(cx + cr * 0.04, cy - cr * 0.14, cr * 0.4, c); CI(cx + cr * 0.4, cy + cr * 0.08, cr * 0.28, c);
    R(cx - cr * 0.62, cy + cr * 0.06, cr * 1.3, cr * 0.3, c);
  };
  if (k == 'clear') { if (day) sun(x, y, r); else moon(x, y, r); return; }
  if (k == 'part') { if (day) sun(x - r * 0.25, y - r * 0.22, r * 0.8); else moon(x - r * 0.25, y - r * 0.22, r * 0.8); cloud(x + r * 0.12, y + r * 0.12, r * 0.85, 0xf6f0e0); return; }
  if (k == 'fog') { cloud(x, y - r * 0.2, r * 0.8, 0xd6ccb4); for (var f = 0; f < 3; f++) TH(x - r * 0.7 + f * r * 0.1, y + r * (0.25 + f * 0.2), x + r * 0.7 - f * r * 0.1, y + r * (0.25 + f * 0.2), Math.max(1, r / 12), INK2); return; }
  var fill = k == 'storm' ? 0x8a8170 : k == 'cloud' ? 0xe8dfc8 : 0xc9bfa6;
  cloud(x, y - (k == 'cloud' ? 0 : r * 0.2), r, fill);
  if (k == 'rain' || k == 'drizzle') {
    for (var d = 0; d < 3; d++) {
      var ox = x - r * 0.4 + d * r * 0.4, ph = ((t / 9 + d * 13) % (r * 0.5));
      if (k == 'rain') TH(ox, y + r * 0.3 + ph, ox - r * 0.12, y + r * 0.5 + ph, Math.max(1.5, r / 14), BL); else CI(ox, y + r * 0.35 + ph, Math.max(1.5, r / 14), BL);
    }
  } else if (k == 'snow') {
    for (var s = 0; s < 3; s++) { var sx = x - r * 0.4 + s * r * 0.4, sy = y + r * 0.35 + ((t / 30 + s * 11) % (r * 0.45)); CI(sx, sy, Math.max(1.5, r / 11), INK2); }
  } else if (k == 'storm') {
    var b = r * 0.12, th = Math.max(2, r / 10);
    TH(x + b, y + r * 0.15, x - b, y + r * 0.45, th, YE); TH(x - b, y + r * 0.45, x + b * 1.4, y + r * 0.45, th, YE); TH(x + b * 1.4, y + r * 0.45, x - b * 0.6, y + r * 0.85, th, YE);
  }
}

// ------------------------------------------------------------------ small pictures, drawn (when a story has no halftone)
function icon(name, x, y, r, col) {
  var t = T, i, a, s = r / 46, c = col || FG;
  switch (name) {
    case 'globe': {
      RI(x, y, r, c, 3);
      for (i = -1; i <= 1; i++) { var yy = y + i * r * 0.5, hw = Math.sqrt(1 - 0.25 * i * i) * r; L(x - hw, yy, x + hw, yy, c); }
      for (var k = 0; k < 3; k++) { var ph = t / 1800 + k * Math.PI / 3, px = 0, py = 0; for (i = 0; i <= 10; i++) { var v = -1 + i / 5, xx = x + Math.sin(ph) * r * Math.sqrt(1 - v * v), y2 = y + v * r; if (i) L(px, py, xx, y2, c); px = xx; py = y2; } }
      return;
    }
    case 'flag': case 'nl': { var cols = name == 'nl' ? [0xa3281f, WHITE, 0x2c4a78] : [c, WHITE, c]; TH(x - r * 0.8, y - r, x - r * 0.8, y + r, 4, INK2); for (i = 0; i < 3; i++) for (var q = 0; q < 8; q++) { var x0 = x - r * 0.8 + q * r * 0.2, w0 = Math.sin(t / 300 + q * 0.7) * 4 * s; R(x0, y - r * 0.9 + i * r * 0.4 + w0, r * 0.21, r * 0.4, cols[i]); } return; }
    case 'money': CI(x, y, r * 0.8, YE); RI(x, y, r * 0.62, INK, 3); PT('€', x, y - 16, INK, HEAD, 1); return;
    case 'chart': { TH(x - r, y + r * 0.8, x + r, y + r * 0.8, 3, INK2); TH(x - r, y + r * 0.8, x - r, y - r, 3, INK2); var pts = [0.6, 0.2, 0.4, -0.1, 0.1, -0.6]; for (i = 1; i < pts.length; i++) TH(x - r * 0.9 + (i - 1) * r * 0.36, y + pts[i - 1] * r, x - r * 0.9 + i * r * 0.36, y + pts[i] * r, 4, c); return; }
    case 'vote': { BX(x - r * 0.7, y - r * 0.1, r * 1.4, r * 0.9, c); R(x - r * 0.35, y - r * 0.12, r * 0.7, 5, PAPER2); var bob = Math.sin(t / 400) * 6 * s; R(x - r * 0.3, y - r * 0.9 + bob, r * 0.6, r * 0.75, WHITE); F(x - r * 0.3, y - r * 0.9 + bob, r * 0.6, r * 0.75, INK); return; }
    case 'science': case 'atom': { CI(x, y, r * 0.16, c); for (var e = 0; e < 3; e++) { a = e * Math.PI / 3 + t / 3000; var ca = Math.cos(a), sa = Math.sin(a), lx = 0, ly = 0; for (i = 0; i <= 16; i++) { var u = i / 16 * Math.PI * 2, ex = Math.cos(u) * r, ey = Math.sin(u) * r * 0.35, X = x + ex * ca - ey * sa, Y = y + ex * sa + ey * ca; if (i) L(lx, ly, X, Y, c); lx = X; ly = Y; } } return; }
    case 'space': case 'rocket': { var by = y + Math.sin(t / 250) * 3; R(x - r * 0.3, by - r * 0.4, r * 0.6, r, INK2); TH(x, by - r, x - r * 0.3, by - r * 0.4, 4, INK); TH(x, by - r, x + r * 0.3, by - r * 0.4, 4, INK); CI(x, by - r * 0.05, r * 0.14, PAPER); CI(x, by + r * 0.7, r * 0.18, OR); return; }
    case 'health': { R(x - r * 0.22, y - r * 0.7, r * 0.44, r * 1.4, RED); R(x - r * 0.7, y - r * 0.22, r * 1.4, r * 0.44, RED); RI(x, y, r, c, 2); return; }
    case 'sport': { var bx = Math.abs(Math.sin(t / 350)) * -r * 0.3; CI(x, y + bx, r * 0.75, WHITE); RI(x, y + bx, r * 0.75, INK, 3); CI(x, y + bx, r * 0.22, INK); TH(x - r, y + r * 0.85, x + r, y + r * 0.85, 3, INK2); return; }
    case 'house': case 'building': { TH(x - r, y - r * 0.1, x, y - r, 4, c); TH(x, y - r, x + r, y - r * 0.1, 4, c); F(x - r * 0.75, y - r * 0.1, r * 1.5, r, c); R(x - r * 0.15, y + r * 0.4, r * 0.3, r * 0.5, c); return; }
    case 'book': { R(x - r, y - r * 0.5, r * 0.95, r, WHITE); R(x + r * 0.05, y - r * 0.5, r * 0.95, r, WHITE); F(x - r, y - r * 0.5, r * 0.95, r, INK); F(x + r * 0.05, y - r * 0.5, r * 0.95, r, INK); for (i = 0; i < 4; i++) { L(x - r * 0.85, y - r * 0.3 + i * r * 0.2, x - r * 0.15, y - r * 0.3 + i * r * 0.2, INK2); L(x + r * 0.2, y - r * 0.3 + i * r * 0.2, x + r * 0.85, y - r * 0.3 + i * r * 0.2, INK2); } return; }
    case 'energy': case 'bolt': { TH(x + r * 0.2, y - r, x - r * 0.35, y + r * 0.1, 7, YE); TH(x - r * 0.35, y + r * 0.1, x + r * 0.35, y + r * 0.1, 7, YE); TH(x + r * 0.35, y + r * 0.1, x - r * 0.2, y + r, 7, YE); return; }
    case 'law': { TH(x, y - r * 0.8, x, y + r * 0.8, 4, c); TH(x - r * 0.7, y - r * 0.6, x + r * 0.7, y - r * 0.6, 4, c); RI(x - r * 0.7, y - r * 0.1, r * 0.25, c, 3); RI(x + r * 0.7, y - r * 0.1, r * 0.25, c, 3); TH(x - r * 0.4, y + r * 0.8, x + r * 0.4, y + r * 0.8, 5, c); return; }
    case 'plane': { TH(x - r, y, x + r, y, 7, c); TH(x - r * 0.1, y - r * 0.8, x + r * 0.25, y, 6, c); TH(x - r * 0.1, y + r * 0.8, x + r * 0.25, y, 6, c); TH(x - r * 0.9, y - r * 0.35, x - r * 0.75, y, 4, c); return; }
    case 'water': case 'drop': { CI(x, y + r * 0.3, r * 0.55, BL); TH(x - r * 0.5, y + r * 0.1, x, y - r * 0.9, 5, BL); TH(x + r * 0.5, y + r * 0.1, x, y - r * 0.9, 5, BL); return; }
    case 'game': { R(x - r, y - r * 0.4, r * 2, r * 0.9, c); CI(x - r, y + 0.05 * r, r * 0.45, c); CI(x + r, y + 0.05 * r, r * 0.45, c); R(x - r * 0.75, y - r * 0.06, r * 0.4, r * 0.12, PAPER); R(x - r * 0.61, y - r * 0.2, r * 0.12, r * 0.4, PAPER); CI(x + r * 0.55, y - r * 0.1, r * 0.1, PAPER); return; }
    default: { RI(x, y, r * 0.9, c, 3); PT('?', x, y - 16, c, HEAD, 1); return; }
  }
}
// a story's picture: its halftone (440 x 150) or, while it loads / without one, its drawn icon on grey paper
function picBox(it, x, y) {
  var p = it && pic(it.pic);
  if (p && HAS_PIC) { picture(x + OX, y, p.w, p.h, p.bpp || 1, p.s || 1, p.d, [-1, INK]); F(x, y, p.w, p.h, INK); return p.h; }
  R(x, y, 440, 150, PAPER2); F(x, y, 440, 150, INK);
  icon((it && it.icon) || 'globe', x + 220, y + 75, 46, (it && it.col) || INK);
  if (it && it.pic && PICS[it.pic] == 'loading' && (T / 400 | 0) % 2) PT('printing…', x + 432, y + 122, INK2, ITAL, 2);
  return 150;
}

// ------------------------------------------------------------------ the mini games (one per story), in ink
function qLines(q, max) { return pwrap(q, BODY, 420, max || 4); }
function drawQ(lines, y) { for (var i = 0; i < lines.length; i++) PT(lines[i], 240, y + i * STEP[BODY], INK, BODY, 1); return y + lines.length * STEP[BODY]; }
function btn(label, x, y, w, h, on, col) {
  col = col || INK;
  var ty = y + (h - LH[BOLD]) / 2 + 1;
  if (on) { R(x, y, w, h, col); PT(fit(label, BOLD, w - 12), x + w / 2, ty, PAPER, BOLD, 1); }
  else { F(x, y, w, h, col); F(x + 1, y + 1, w - 2, h - 2, col); PT(fit(label, BOLD, w - 12), x + w / 2, ty, col, BOLD, 1); }
}
function mark(ok, x, y) {
  if (ok) { TH(x - 14, y, x - 4, y + 11, 5, GR); TH(x - 4, y + 11, x + 16, y - 12, 5, GR); }
  else { TH(x - 12, y - 12, x + 12, y + 12, 5, RED); TH(x + 12, y - 12, x - 12, y + 12, 5, RED); }
}
function hit(x, y, b) { return b && x >= b[0] - 6 && x < b[0] + b[2] + 6 && y >= b[1] - 5 && y < b[1] + b[3] + 5; }

function mkQuiz(g) {
  var o = { done: false, pts: 0, verdict: '' }, q = qLines(g.q), opts = (g.options || []).slice(0, 4), ans = clamp(g.answer | 0, 0, opts.length - 1);
  var sel = 0, pick = -1, at = 0, boxes = [];
  var y0 = 56 + q.length * STEP[BODY] + 10, h = opts.length > 3 ? 48 : 54, gap = 9;
  if (y0 + opts.length * (h + gap) > 448) { h = 44; gap = 6; }
  for (var i = 0; i < opts.length; i++) boxes.push([40, y0 + i * (h + gap), 400, h]);
  o.draw = function () {
    drawQ(q, 56);
    for (var i = 0; i < opts.length; i++) {
      var b = boxes[i], c = INK, fill = false;
      if (pick >= 0) { if (i == ans) { c = GR; fill = true; } else if (i == pick) { c = RED; fill = true; } else c = INK3; }
      else if (i == sel) fill = true;
      btn(String(opts[i]), b[0], b[1], b[2], b[3], fill, c);
    }
  };
  var choose = function (i) {
    if (pick >= 0 || i < 0 || i >= opts.length) return;
    pick = i; at = T;
    if (i == ans) { o.pts = 100; o.verdict = 'Right!'; beep('ok'); } else { o.pts = 0; o.verdict = 'It was: ' + opts[ans]; beep('err'); }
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
  var lines = function () { return pwrap(S[i] ? S[i].s : '', BODY, 320, 7); };
  wl = lines();
  var answer = function (v) { if (res || !S[i]) return; var ok = (!!S[i].t) == v; res = { ok: ok, v: v }; resAt = T; if (ok) right++; beep(ok ? 'ok' : 'err'); };
  o.update = function (dt) {
    if (res) {
      if (T - resAt > (S[i].why ? 2300 : 1000)) {
        i++; res = null; dx = 0; down = null;
        if (i >= S.length) { o.done = true; o.pts = Math.round(100 * right / S.length); o.verdict = right + ' of ' + S.length + ' right'; }
        else wl = lines();
      }
      return;
    }
    var g0 = tilt()[0];
    if (center) { if (Math.abs(g0) < 0.25) center = false; hold = 0; return; }
    if (g0 > 0.45 || g0 < -0.45) { hold += dt; if (hold > 260) { answer(g0 > 0); center = true; hold = 0; } } else hold = 0;
  };
  o.draw = function () {
    PT('Statement ' + (i + 1) + ' of ' + S.length, 240, 50, INK2, ITAL, 1);
    var off = dx; if (res) off = (res.v ? 1 : -1) * Math.min(420, (T - resAt) * 1.4);
    var x = 60 + off, c = res ? (res.ok ? GR : RED) : INK;
    if (!res || T - resAt < 300) {
      R(x, 82, 360, 240, WHITE); BX(x, 82, 360, 240, c);
      var top = 82 + (240 - wl.length * STEP[BODY]) / 2;
      for (var k = 0; k < wl.length; k++) PT(wl[k], x + 180, top + k * STEP[BODY], INK, BODY, 1);
    }
    if (res) {
      mark(res.ok, 160, 150);
      PT(res.ok ? 'Right!' : 'Wrong', 262, 132, res.ok ? GR : RED, HEAD, 1);
      PT('It is ' + (S[i].t ? 'true' : 'false') + '.', 240, 180, INK, BODY, 1);
      if (S[i].why) { var w = pwrap(S[i].why, ITAL, 400, 3); for (var j = 0; j < w.length; j++) PT(w[j], 240, 222 + j * STEP[ITAL], INK2, ITAL, 1); }
    }
    var lf = dx < -30 || (res && !res.v), rt = dx > 30 || (res && res.v);
    btn('← FALSE', 40, 344, 190, 50, lf, RED);
    btn('TRUE →', 250, 344, 190, 50, rt, GR);
    PT('swipe, tilt, or press - / +', 240, 402, INK2, ITAL, 1);
  };
  o.touch = function (t, x, y) {
    if (res) return;
    if (t == 'down') down = { x: x, y: y };
    else if (t == 'move' && down && down.y < 334) dx = x - down.x;
    else if (t == 'up') { if (down && down.y < 334) { if (dx > 80) answer(true); else if (dx < -80) answer(false); } dx = 0; down = null; }
    else if (t == 'tap' && y > 336) { if (x < 240) answer(false); else answer(true); }
  };
  o.swipe = function (d) { if (d == 'left') answer(false); else if (d == 'right') answer(true); };
  o.key = function (k) { if (k == 'prev') { answer(false); return true; } if (k == 'next') { answer(true); return true; } return false; };
  return o;
}

function num(v, dec) {
  var neg = v < 0, s = Math.abs(v).toFixed(dec || 0), p = s.split('.'), a = p[0], o = '';
  while (a.length > 3) { o = ' ' + a.substr(a.length - 3) + o; a = a.substr(0, a.length - 3); }
  return (neg ? '-' : '') + a + o + (p[1] ? '.' + p[1] : '');
}
function mkGuess(g) {
  var o = { done: false, pts: 0, verdict: '' }, q = qLines(g.q, 3), lo = +g.min, hi = +g.max, ans = +g.answer, lg = !!g.log && lo > 0;
  var unit = String(g.unit || ''), dec = g.decimals | 0, f = 0.5, locked = false, at = 0, dragging = false;
  var val = function (u) { var v = lg ? lo * Math.pow(hi / lo, u) : lo + (hi - lo) * u; var st = g.step ? +g.step : 0; if (st) v = Math.round(v / st) * st; else if (!dec) { var m = Math.pow(10, Math.max(0, Math.floor(Math.log(Math.abs(v) || 1) / Math.LN10) - 1)); v = Math.round(v / m) * m; } return v; };
  var pos = function (v) { return lg ? Math.log(v / lo) / Math.log(hi / lo) : (v - lo) / (hi - lo); };
  var X0 = 56, X1 = 424;
  o.draw = function () {
    var y = drawQ(q, 56), ny = Math.max(y + 6, 140);
    PT(num(val(f), dec), 240, ny, INK, BIG, 1);
    if (unit) PT(unit, 240, ny + 74, INK2, ITAL, 1);
    var ty = 318;
    TH(X0, ty, X1, ty, 3, INK);
    for (var k = 0; k <= 4; k++) L(X0 + (X1 - X0) * k / 4, ty - 8, X0 + (X1 - X0) * k / 4, ty + 8, INK);
    PT(num(lo, dec), X0 - 8, ty + 12, INK2, BOLD, 0); PT(num(hi, dec), X1 + 8, ty + 12, INK2, BOLD, 2);
    var kx = X0 + (X1 - X0) * f;
    CI(kx, ty, 15, locked ? INK2 : INK); RI(kx, ty, 20, INK, 2);
    if (locked) {
      var ax = X0 + (X1 - X0) * clamp(pos(ans), 0, 1);
      TH(ax, ty - 30, ax, ty + 24, 4, GR); CI(ax, ty - 30, 7, GR);
      PT('The answer: ' + num(ans, dec) + (unit ? ' ' + unit : ''), 240, 370, GR, BOLD, 1);
      PT('+' + o.pts + ' points', 240, 398, o.pts >= 60 ? GR : RED, ITAL, 1);
    } else btn('LOCK IT IN', 140, 376, 200, 48, false, RED);
  };
  var lock = function () {
    if (locked) return;
    locked = true; at = T;
    var d = Math.abs(clamp(pos(ans), 0, 1) - f);
    o.pts = Math.round(100 * clamp(1 - d / 0.3, 0, 1));
    o.verdict = 'You: ' + num(val(f), dec) + ' · answer: ' + num(ans, dec) + (unit ? ' ' + unit : '');
    beep(o.pts >= 60 ? 'ok' : 'err');
  };
  o.update = function () { if (locked && T - at > 2600) o.done = true; };
  o.touch = function (t, x, y) {
    if (locked) return;
    if (t == 'down' && y > 280 && y < 360) dragging = true;
    if ((t == 'down' || t == 'move') && dragging) f = clamp((x - X0) / (X1 - X0), 0, 1);
    if (t == 'up') dragging = false;
    if (t == 'tap') { if (y > 280 && y < 360) f = clamp((x - X0) / (X1 - X0), 0, 1); else if (y >= 370 && y < 430 && x > 130 && x < 350) lock(); }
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
  var y0 = 56 + q.length * STEP[BODY] + 12, h = n > 4 ? 48 : 54;
  for (var b = 0; b < n; b++) boxes.push([40, y0 + b * (h + 10), 400, h]);
  var pick = function (r) {
    if (endAt || r < 0 || r >= n || placed[r]) return;
    if (disp[r] == next) { next++; placed[r] = next; tone(500 + next * 120, 70, 70); if (next == n) { endAt = T; o.pts = Math.max(0, 100 - 30 * miss); o.verdict = miss ? miss + ' mistake' + (miss > 1 ? 's' : '') + ' on the way' : 'Perfect order'; beep('ok'); } }
    else { miss++; bad = r; badAt = T; beep('err'); }
  };
  o.update = function () { if (endAt && T - endAt > 1400) o.done = true; };
  o.draw = function () {
    drawQ(q, 56);
    for (var r = 0; r < n; r++) {
      var bx = boxes[r], sh = (r == bad && T - badAt < 400) ? Math.sin((T - badAt) / 25) * 8 : 0;
      var c = placed[r] ? GR : (r == bad && T - badAt < 400) ? RED : INK;
      if (r == sel && !placed[r]) R(bx[0] + sh, bx[1], bx[2], bx[3], PAPER2);
      F(bx[0] + sh, bx[1], bx[2], bx[3], c); F(bx[0] + 1 + sh, bx[1] + 1, bx[2] - 2, bx[3] - 2, c);
      if (placed[r]) { CI(bx[0] + 30 + sh, bx[1] + bx[3] / 2, 16, GR); PT('' + placed[r], bx[0] + 30 + sh, bx[1] + bx[3] / 2 - 12, PAPER, BOLD, 1); }
      else RI(bx[0] + 30 + sh, bx[1] + bx[3] / 2, 16, INK2, 2);
      PT(fit(String(it[disp[r]]), BODY, 330), bx[0] + 60 + sh, bx[1] + (bx[3] - LH[BODY]) / 2 + 2, c, BODY, 0);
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
  var tileBox = function (j) { return [tx0 + j * (tw + gap), 270, tw, 54]; };
  var check = function () {
    var s = ''; for (var j = 0; j < got.length; j++) s += tiles[got[j]];
    if (s == word) { endAt = T; o.pts = Math.max(25, 100 - 25 * tries); o.verdict = 'You spelled ' + word; beep('ok'); }
    else { tries++; shakeAt = T; beep('err'); if (tries >= 3) { reveal = true; endAt = T; o.pts = 0; o.verdict = 'The word was ' + word; } }
  };
  var take = function (j) { if (endAt || j < 0 || j >= n || used[j]) return; used[j] = true; got.push(j); tone(700 + got.length * 60, 40, 60); if (got.length == n) check(); };
  var undo = function () { if (endAt || !got.length) return; used[got.pop()] = false; beep('key'); };
  o.update = function () {
    if (!endAt && got.length == n && T - shakeAt > 500) { for (var j = 0; j < n; j++) used[j] = false; got = []; }
    if (endAt && T - endAt > (reveal ? 2200 : 1500)) o.done = true;
  };
  o.draw = function () {
    drawQ(q, 56);
    var sh = T - shakeAt < 450 ? Math.sin((T - shakeAt) / 22) * 9 : 0;
    for (var j = 0; j < n; j++) {
      var x = tx0 + j * (tw + gap) + sh, ch = reveal ? word.charAt(j) : (j < got.length ? tiles[got[j]] : '');
      TH(x + 4, 240, x + tw - 4, 240, 3, endAt && !reveal ? GR : INK2);
      if (ch) PT(ch, x + tw / 2, 200, endAt ? (reveal ? RED : GR) : INK, HEAD, 1);
    }
    for (var m = 0; m < n; m++) {
      var b = tileBox(m);
      if (used[m]) { F(b[0], b[1], b[2], b[3], INK3); continue; }
      R(b[0], b[1], b[2], b[3], m == sel ? INK : WHITE); F(b[0], b[1], b[2], b[3], INK); F(b[0] + 1, b[1] + 1, b[2] - 2, b[3] - 2, INK);
      PT(tiles[m], b[0] + b[2] / 2, b[1] + 9, m == sel ? PAPER : INK, HEAD, 1);
    }
    btn('← UNDO', 70, 360, 160, 48, false, INK2);
    PT('try ' + Math.min(tries + 1, 3) + ' of 3', 330, 372, INK2, ITAL, 1);
  };
  o.touch = function (t, x, y) { if (t != 'tap') return; for (var j = 0; j < n; j++) if (hit(x, y, tileBox(j))) { take(j); return; } if (y >= 354 && y < 416 && x < 240) undo(); };
  o.key = function (k) {
    if (k == 'prev') { do { sel = (sel + n - 1) % n; } while (used[sel] && got.length < n); return true; }
    if (k == 'next') { do { sel = (sel + 1) % n; } while (used[sel] && got.length < n); return true; }
    if (k == 'ok') { take(sel); return true; }
    return false;
  };
  return o;
}

function mkCatch(g) {
  var o = { done: false, pts: 0, verdict: '' }, q = pwrap(g.q, ITAL, 420, 2), good = (g.good || []).slice(0, 10), bad = (g.bad || []).slice(0, 10);
  var dur = clamp((g.secs || 22) * 1000, 10000, 40000), t0 = T, words = [], nextAt = T + 600, bx = 240, score = 0, caught = 0, wrong = 0, endAt = 0, target = -1, flash = [];
  var pool = []; for (var i = 0; i < good.length; i++) pool.push({ s: up(good[i]), ok: true }); for (var j = 0; j < bad.length; j++) pool.push({ s: up(bad[j]), ok: false });
  var spawn = function () { if (!pool.length) return; var p = pool[rnd(pool.length)], w = PW(p.s, BOLD) + 18; words.push({ s: p.s, ok: p.ok, x: 30 + rnd(Math.max(1, 420 - w)), y: 108, w: w, v: 70 + rnd(50) + (T - t0) / 400 }); };
  o.update = function (dt) {
    if (endAt) { if (T - endAt > 1600) o.done = true; return; }
    if (T - t0 > dur) { endAt = T; o.pts = clamp(score, 0, 100); o.verdict = 'Caught ' + caught + ' good word' + (caught == 1 ? '' : 's') + (wrong ? ', ' + wrong + ' wrong' : ''); beep(o.pts >= 50 ? 'ok' : 'disk'); return; }
    if (T >= nextAt) { spawn(); nextAt = T + 1100 - Math.min(500, (T - t0) / 40); }
    if (target >= 0) bx += clamp(target - bx, -dt * 0.9, dt * 0.9); else bx += tilt()[0] * dt * 0.75;
    bx = clamp(bx, 80, 400);
    for (var k = words.length - 1; k >= 0; k--) {
      var w = words[k]; w.y += w.v * dt / 1000;
      if (w.y + 28 >= 388 && w.y < 410 && w.x + w.w > bx - 70 && w.x < bx + 70) {
        if (w.ok) { score += 15; caught++; tone(990, 50, 70); } else { score -= 10; wrong++; tone(180, 120, 80); }
        flash.push({ x: w.x + w.w / 2, y: 362, s: w.ok ? '+15' : '-10', c: w.ok ? GR : RED, at: T }); words.splice(k, 1);
      } else if (w.y > 440) words.splice(k, 1);
    }
    for (var f = flash.length - 1; f >= 0; f--) if (T - flash[f].at > 700) flash.splice(f, 1);
  };
  o.draw = function () {
    for (var i = 0; i < q.length; i++) PT(q[i], 240, 48 + i * STEP[ITAL], INK, ITAL, 1);
    var left = clamp(1 - (T - t0) / dur, 0, 1);
    R(30, 100, 420 * left, 3, left < 0.25 ? RED : INK);
    for (var k = 0; k < words.length; k++) { var w = words[k]; R(w.x, w.y, w.w, 28, WHITE); F(w.x, w.y, w.w, 28, INK); PT(w.s, w.x + 9, w.y + 3, INK, BOLD, 0); }
    TH(bx - 70, 392, bx - 60, 422, 5, INK); TH(bx - 60, 422, bx + 60, 422, 5, INK); TH(bx + 60, 422, bx + 70, 392, 5, INK);
    for (var f = 0; f < flash.length; f++) PT(flash[f].s, flash[f].x, flash[f].y - (T - flash[f].at) / 12, flash[f].c, BOLD, 1);
    PT('' + Math.max(0, score), 446, 106, RED, BOLD, 2);
    if (endAt) { R(90, 170, 300, 110, PAPER); BX(90, 170, 300, 110, INK); PT('Time!', 240, 184, INK, HEAD, 1); PT(fit(o.verdict, ITAL, 280), 240, 232, INK2, ITAL, 1); }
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

// ------------------------------------------------------------------ the running head: time, weather, page
function head() {
  var c = now(), ox = OX; OX = 0;
  PT(c ? pad(c.h) + ':' + pad(c.m) : '--:--', 40, 9, INK, BOLD, 0);
  if (wxCur()) {
    var n = wxCur(), i0 = Math.floor(nowIdx()), p = hourVal(wx.p, i0);
    var s = deg(n.t), sw = PW(s, BOLD), ps = p != null ? p + '%' : '', w = 28 + sw + (ps ? 22 + PW(ps, ITAL) : 0), x = 240 - w / 2;
    wxIcon(n.c, x + 11, 20, 12, n.d);
    PT(s, x + 28, 9, INK, BOLD, 0);
    if (ps) { var dx = x + 28 + sw + 12; CI(dx + 4, 26, 3.5, BL); TH(dx + 4, 17, dx + 4, 24, 2, BL); PT(ps, dx + 11, 8, p >= 50 ? BL : INK2, ITAL, 0); }
  } else PT(wxBusy ? 'the weather…' : (wxErr || ''), 240, 8, INK2, ITAL, 1);
  if (pages.length) PT('page ' + (cur + 1), 440, 8, INK2, ITAL, 2);
  rule(30, 37, 420, 2); rule(30, 41, 420, 1);
  OX = ox;
}
function section(label, col, right, y) {
  y = y || 46;
  PT(label, 30, y, col, BOLD, 0);
  var lw = PW(label, BOLD), rw = right ? PW(right, ITAL) : 0;
  rule(30 + lw + 8, y + 12, 420 - lw - 16 - (rw ? rw + 8 : 0), 1, col);
  if (right) PT(right, 450, y - 1, INK2, ITAL, 2);
}
function dots() {
  var n = pages.length; if (n < 2) return;
  var gap = Math.min(18, 360 / n), x0 = 240 - (n - 1) * gap / 2;
  for (var i = 0; i < n; i++) {
    var p = pages[i], x = x0 + i * gap, done = p.k == 'item' ? prog.pts[p.it.id] !== undefined : p.k == 'game' ? prog.game >= 0 : false;
    if (i == cur) circ(x, 463, 5, INK);
    else if (done) circ(x, 463, 3, INK2);
    else ring(x, 463, 3.5, INK3, 1);
  }
}

// ------------------------------------------------------------------ READ ALOUD (NEWS-CUBE 1.2: aplay)
// Every story read aloud: error.blue makes it each morning (a man's voice, sometimes a woman's) and NEWS-CUBE downloads
// it with the paper (C:\appdata\news\DATE_<id>.mp3), so it works offline. LISTEN on a story; the newsreel speaks too.
var HAS_A = typeof aplay == 'function' && typeof astate == 'function' && typeof fsize == 'function';
var talk = null;                       // the story being read: {it, at}
function voiceName(it) { return pack && it ? pack.date + '_' + it.id + '.mp3' : ''; }
function hasVoice(it) { return HAS_A && !!it && fsize(voiceName(it)) > 1000; }
function listen(it) {
  if (talk && talk.it === it) { stopTalk(); return; }
  stopTalk();
  if (!hasVoice(it)) { beep('err'); return; }
  if (aplay(voiceName(it))) { talk = { it: it, at: T }; beep('key'); }
}
function stopTalk() { if (talk && HAS_A) aplay(''); talk = null; }
function talkState() { if (!talk || !HAS_A) return null; var a = astate(); if (a[0] == 3 || a[0] == 4 || (a[0] == 0 && T - talk.at > 1500)) { talk = null; return null; } return a; }
function mmss(ms) { var s = Math.max(0, Math.round(ms / 1000)); return (s / 60 | 0) + ':' + pad(s % 60); }
function speaker(x, y, col) {         // a little loudspeaker
  R(x, y + 5, 5, 8, col);
  for (var i = 0; i < 7; i++) R(x + 5 + i, y + 5 - i * 0.7, 1, 8 + i * 1.4, col);
  if ((T / 400 | 0) % 2 || !talk) { R(x + 15, y + 6, 2, 6, col); R(x + 19, y + 3, 2, 12, col); }
}
// the volume (volume(): the cube's, kept): - / + next to STOP while a story is read, swipe up / down in the newsreel
var HAS_V = typeof volume == 'function', volAt = -1e9, volDn = null, volUp = null;
function volStep(d) { if (!HAS_V) return; volume(clamp(volume() + d, 0, 100)); volAt = T; }
function volNote() { return HAS_V && T - volAt < 1600 ? (volume() ? 'volume ' + volume() + '%' : 'silent') : ''; }
// the LISTEN / STOP label (on a story's picture, and on the read page)
var listenBtn = null;
function drawListen(it, x, y) {
  if (!hasVoice(it)) { listenBtn = null; volDn = volUp = null; return; }
  var on = talk && talk.it === it, a = on ? talkState() : null, w = 118;
  listenBtn = [x, y, w, 32];
  volDn = volUp = null;
  if (on && HAS_V) {
    volDn = [x - 78, y, 34, 32]; volUp = [x - 40, y, 34, 32];
    R(x - 82, y - 4, 82, 40, PAPER);
    for (var b = 0; b < 2; b++) { var bx = x - 78 + b * 38; R(bx, y, 34, 32, PAPER); F(bx, y, 34, 32, INK); F(bx + 1, y + 1, 32, 30, INK); PT(b ? '+' : '-', bx + 17, y + 3, INK, BOLD, 1); }
    var vn = volNote(); if (vn) { R(x - 82, y - 30, 200, 26, PAPER); PT(vn, x + w, y - 28, INK2, ITAL, 2); }
  }
  R(x, y, w, 32, on ? RED : INK);
  if (on) {
    R(x + 10, y + 10, 12, 12, PAPER);
    PT(a && a[2] ? mmss(a[2] - a[1]) : 'STOP', x + 70, y + 5, PAPER, BOLD, 1);
    if (a && a[2]) R(x, y + 29, w * clamp(a[1] / a[2], 0, 1), 3, PAPER);
  } else { speaker(x + 10, y + 7, PAPER); PT('LISTEN', x + 72, y + 5, PAPER, BOLD, 1); }
}

// ------------------------------------------------------------------ THE NEWSREEL: each story as a short old film
// Made on the cube from the paper itself (its picture, headline and story; no video files to download, so it works
// without WiFi too): a countdown, the story's topic, then its picture panning by with the headline and the facts
// typed out underneath, flicker, dust and scratches. ► WATCH on a story; ► WATCH on the front page = all stories
// (or the topic's). Tap or hold +: pause; swipe / - +: the story before / after; hold - or ✕: stop.
var reel = null;
var FILM = 0x17130e, SEP = [0xd9c9a3, 0xd5c59f, 0xdccca7, 0xd1c19b], SEP2 = 0x3a2e22, CAP = 0xf2e8cf, CAP2 = 0xa89a7c;
function reelCards(it, voiceMs) {     // voiceMs: the story is read aloud this long: all its sentences, in time with it
  var c = [{ k: 'title', L: pwrap(it.headline, HEAD, 420, 3) }];
  var txt = String(it.summary || '').replace(/\s+/g, ' ');
  var ss = txt.match(/[^.!?]+[.!?]+["'’”)]*\s*/g) || (txt ? [txt] : []);
  for (var i = 0; i < ss.length && c.length < (voiceMs ? 8 : 3); i++) { var x = ss[i].replace(/^\s+|\s+$/g, ''); if (x.length > 3) c.push({ k: 'fact', L: pwrap(x, BODY, 420, 4) }); }
  c.push({ k: 'end', L: [] });
  var t = 0, all = 0, j;
  for (j = 0; j < c.length; j++) { c[j].n = c[j].L.join(' ').length; all += c[j].n; }
  for (j = 0; j < c.length; j++) {
    if (c[j].k == 'end') c[j].d = voiceMs ? 1800 : 2200;
    else c[j].d = voiceMs ? Math.max(1500, voiceMs * c[j].n / Math.max(1, all)) : clamp(1000 + c[j].n * 42, 2600, 5600);
    c[j].t0 = t; t += c[j].d;
  }
  return { cards: c, len: t };
}
function startReel(its) {
  if (!its || !its.length) return;
  if (mode == 'play') { play = null; }
  reel = { its: its, i: 0, t: 0, pause: false, R: null, card: -1 };
  reelLoad(); mode = 'reel'; fps(20); beep('ok');
}
function reelLoad() {
  var it = reel.its[reel.i];
  if (reel.voice) aplay('');
  reel.R = reelCards(it); reel.card = -1; reel.voice = false; reel.vsync = false;
  reel.t = -(1300 + (reel.i == 0 ? 3000 : 0));            // the countdown (first story), the topic card
  if (it.pic && !PICS[it.pic]) loadPic(it.pic, true);
}
function stopReel(quiet) {
  if (reel && reel.voice) aplay('');
  var inShow = reel && reel.inShow;
  reel = null; mode = 'browse'; fps(20);
  if (quiet) return;
  if (inShow && show) { showNext(1); return; }           // the slideshow goes on
  beep('thud'); if (newPack) usePack(newPack);
}
function reelSkip(d) {
  var n = reel.i + d;
  if (n >= reel.its.length) { stopReel(); return; }
  if (n < 0) n = 0;
  reel.i = n; reelLoad(); reel.t = -1300; beep('move');
}
function reelUpdate(dt) {
  if (reel.pause) return;
  var it = reel.its[reel.i], t0 = reel.t;
  reel.t += dt;
  if (t0 < 0 && reel.t >= 0 && hasVoice(it) && aplay(voiceName(it))) { reel.voice = true; reel.vsync = false; }
  if (reel.voice) {
    var a = astate();
    if (!reel.vsync && a[2] > 0) { reel.R = reelCards(it, a[2]); reel.vsync = true; }
    if (a[0] == 1 && reel.t > reel.R.len - 1800) reel.t = reel.R.len - 1800;       // the voice is still reading
    if (a[0] == 3 || a[0] == 4) reel.voice = false;
  }
  var R = reel.R;
  for (var k = 0; k < R.cards.length; k++) if (reel.t >= R.cards[k].t0 && reel.t < R.cards[k].t0 + R.cards[k].d && k != reel.card) { reel.card = k; tone(880, 25, 0.08); }
  if (reel.t > R.len) { if (reel.i + 1 < reel.its.length) { reel.i++; reelLoad(); reel.t = -1300; } else stopReel(); }
}
function reelText(L, x, y, step, f, col, chars) {     // typed out, letter by letter
  for (var i = 0; i < L.length && chars > 0; i++) {
    var s = L[i]; PT(chars >= s.length ? s : s.substr(0, chars), x, y + i * step, col, f, 0);
    chars -= s.length + 1;
  }
}
function drawReel() {
  var r = reel, it = r.its[r.i], t = r.t, R = r.R, sep = SEP[(Math.random() * SEP.length) | 0];
  OX = 0;
  cls(FILM);
  if (t < -1300) {                                        // the leader: 3, 2, 1
    var left = -1300 - t, num = Math.min(3, Math.floor(left / 1000) + 1), a = (left % 1000) / 1000 * 6.283;
    rect(0, 0, 480, 480, sep);
    ring(240, 240, 170, SEP2, 4); ring(240, 240, 132, SEP2, 2);
    line(240, 30, 240, 450, SEP2); line(30, 240, 450, 240, SEP2);
    thick(240, 240, 240 + 170 * Math.sin(a), 240 - 170 * Math.cos(a), 3, SEP2);
    PT('' + num, 240, 190, SEP2, BIG, 1);
    filmDust(sep);
    return;
  }
  if (t < 0) {                                            // the topic card
    var tit = it.kind == 'learn' ? 'THINGS TO LEARN' : it.cat;
    rule(60, 170, 360, 2, CAP2);
    PT(tit, 240, 186, CAP, HEAD, 1);
    PT((it.kind == 'learn' ? 'learn ' : 'story ') + it.n + ' of ' + it.of, 240, 232, CAP2, ITAL, 1);
    rule(60, 272, 360, 2, CAP2);
    PT('The Daily Cube · Newsreel', 240, 300, CAP2, ITAL, 1);
    filmDust(FILM);
    reelHead(it);
    return;
  }
  // the picture, panning (2x: the halftone dots become film grain)
  var f = clamp(t / R.len, 0, 1), p = pic(it.pic), jit = Math.random() < 0.12 ? 2 : 0;
  rect(0, 50, 480, 288, sep);
  if (p && HAS_PIC) {
    var pw = p.w * 2, ph = p.h * 2, x = (r.i % 2) ? -(pw - 480) * f : -(pw - 480) * (1 - f);
    if (HAS_CLIP) clip(0, 50, 480, 288);
    picture(Math.round(x) + jit, 50 + Math.round((288 - ph) / 2), p.w, p.h, p.bpp || 1, 2, p.d, [-1, SEP2]);
    if (HAS_CLIP) clip();
  } else icon(it.icon || 'globe', 240 + jit, 194, 90, SEP2);
  filmDust(sep);
  // underneath: the headline, then the facts, typed out
  var card = R.cards[Math.max(0, r.card)];
  var ty = 352, chars = Math.floor((t - card.t0) / 26);
  if (card.k == 'title') reelText(card.L, 30, ty, STEP[HEAD], HEAD, CAP, chars);
  else if (card.k == 'fact') reelText(card.L, 30, ty, STEP[BODY], BODY, CAP, chars);
  else {
    PT('In the paper: ' + (GSHORT[it.game && it.game.type] || 'the story') + ' »', 30, ty, 0xe0796b, BOLD, 0);
    var nx = reel.its[r.i + 1];
    if (nx) { PT('Next:', 30, ty + 36, CAP2, ITAL, 0); var nl = pwrap(nx.headline, BODY, 360, 2); for (var k = 0; k < nl.length; k++) PT(nl[k], 90, ty + 36 + k * STEP[BODY], CAP, BODY, 0); }
    else PT('That was the news. » play it in the paper', 30, ty + 36, CAP2, ITAL, 0);
  }
  reelHead(it);
  if (r.pause && !show) { rect(120, 142, 240, 126, FILM); frame(120, 142, 240, 126, CAP2); rect(214, 158, 20, 62, CAP); rect(246, 158, 20, 62, CAP); PT('paused · tap to go on', 240, 230, CAP, ITAL, 1); }
}
function reelHead(it) {
  ring(46, 27, 14, CAP2, 2); line(40, 21, 52, 33, CAP2); line(52, 21, 40, 33, CAP2);
  PT(show ? 'SLIDESHOW' : 'NEWSREEL', 70, 14, CAP, BOLD, 0);
  var n = reel.its.length, w = 180 / n;
  for (var i = 0; i < n; i++) {
    var x = 190 + i * w, f = i < reel.i ? 1 : i > reel.i ? 0 : clamp(reel.t / reel.R.len, 0, 1);
    rect(x, 22, w - 3, 3, 0x4a3f30); if (f > 0) rect(x, 22, (w - 3) * f, 3, CAP);
  }
  var vn = volNote();
  if (vn) rect(300, 4, 170, 36, FILM);
  PT(vn || (it.kind == 'learn' ? 'LEARN' : it.cat), 450, vn ? 11 : 12, vn ? CAP : CAP2, vn ? ITAL : BOLD, 2);
}
function filmDust(bg) {
  var k = (Math.random() * 3) | 0;
  for (var i = 0; i < k; i++) circ(Math.random() * 480, 50 + Math.random() * 288, 1 + Math.random() * 2, Math.random() < 0.5 ? SEP2 : 0xf4ead2);
  if (Math.random() < 0.3) { var sx = 40 + Math.random() * 400; line(sx, 50, sx + Math.random() * 6 - 3, 338, 0x8c7c5f); }
}
function tri(x, yc, h, col) {        // a "play" triangle (the newspaper type has no ►)
  var w = Math.round(h * 0.85);
  for (var i = 0; i < w; i++) { var hh = h * (1 - i / w); R(x + i, Math.round(yc - hh / 2), 1, Math.max(1, Math.round(hh)), col); }
}
function reelTouch(type, x, y) {
  if (type != 'tap') return;
  if (x < 86 && y < 64) { if (show) stopShow(); else stopReel(); return; }
  if (show) { showPause(); return; }
  reel.pause = !reel.pause; beep('key');
  if (reel.voice) apause(reel.pause);
}

// ------------------------------------------------------------------ THE SLIDESHOW: the whole paper, hands-free
// Every page and every newsreel one after another, like the news on TV: the front page (scrolling through all the
// headlines), the weather (the timeline moving on), then each story: its page, then its newsreel (read aloud), the
// things to learn the same way, today's game and the score. SLIDESHOW on the front page, or hold + there.
// Tap / hold +: pause; - / + or swipe: back / on; swipe up / down: volume; hold - or the X: stop.
var show = null;                     // {seg: [{k: 'page', p, d} | {k: 'reel', it}], i, t, pause}
function showSegs(its) {
  var s = [], all = its.length == items().length, i;
  if (all) { s.push({ k: 'page', p: 0, d: 10000, scroll: true }); s.push({ k: 'page', p: 1, d: 9000, wx: true }); }
  for (i = 0; i < its.length; i++) { var pg = pageOf(its[i]); if (pg > 0) s.push({ k: 'page', p: pg, d: 3500 }); s.push({ k: 'reel', it: its[i] }); }
  if (all) { var gp = gamePage(); if (gp > 0) s.push({ k: 'page', p: gp, d: 7000 }); s.push({ k: 'page', p: pages.length - 1, d: 7000 }); }
  return s;
}
function startShow(its) {
  its = its || items();
  if (!its.length) return;
  stopTalk();
  show = { seg: showSegs(its), i: -1, t: 0, pause: false, reels: 0 };
  beep('ok');
  showNext(1);
}
function showNext(d) {
  if (!show) return;
  if (reel) stopReel(true);
  show.i += d; show.t = 0; show.pause = false;
  if (show.i < 0) show.i = 0;
  if (show.i >= show.seg.length) { stopShow(); return; }
  var g = show.seg[show.i];
  if (g.k == 'reel') {
    startReel([g.it]);
    if (reel) { reel.inShow = true; if (show.reels++) reel.t = -1300; }      // the 3-2-1 countdown only the first time
    return;
  }
  mode = 'browse'; fps(20);
  if (g.p != cur) go(g.p, d >= 0 ? 1 : -1);
  if (g.scroll) fpOff = 0;
  if (g.wx) { g.v0 = wxView; }
}
function stopShow() {
  if (!show) return;
  if (reel) stopReel(true);
  show = null; mode = 'browse'; fps(20); beep('thud');
  if (newPack) usePack(newPack);
  if (cur != 0) go(0, -1);
  fpOff = 0;
}
function showPause() {
  if (!show) return;
  show.pause = !show.pause; beep('key');
  if (reel) { reel.pause = show.pause; if (reel.voice) apause(show.pause); }
}
function showUpdate(dt) {
  var g = show.seg[show.i];
  if (!g || g.k != 'page' || show.pause || mode != 'browse') return;
  show.t += dt;
  var f = clamp((show.t - 2000) / Math.max(1, g.d - 3500), 0, 1), e = f < 0.5 ? 2 * f * f : 1 - 2 * (1 - f) * (1 - f);
  if (g.scroll && FP) fpOff = Math.max(0, FP.H - (FPB - FPT)) * e;
  if (g.wx) wxView = clamp((g.v0 || 0) + 18 * e, -1, 44);
  if (show.t > g.d) showNext(1);
}
function drawShowBar(dark) {           // how far the slideshow is, at the bottom; "paused"
  var n = show.seg.length, w = 300 / n;
  for (var i = 0; i < n; i++) rect(90 + i * w, 474, Math.max(1, w - 1), 3, i < show.i ? (dark ? CAP : INK) : i == show.i ? RED : (dark ? 0x4a3f30 : INK3));
  var vn = volNote();
  if (vn && mode == 'browse') { rect(170, 432, 140, 26, PAPER); PT(vn, 240, 434, INK2, ITAL, 1); }
  if (show.pause) {
    var bg = dark ? FILM : INK, fg = dark ? CAP : PAPER;
    rect(140, 190, 200, 96, bg); if (dark) frame(140, 190, 200, 96, CAP2);
    rect(214, 206, 16, 44, fg); rect(250, 206, 16, 44, fg);
    PT('paused · tap to go on', 240, 254, fg, ITAL, 1);
  }
}

// ------------------------------------------------------------------ FRONT PAGE
// The front page of a paper: the masthead with its two "ears" (the weather now, the time and your points), the date,
// a bar of topics and below that, scrolling: ALL = the lead story with its picture, then every other story in two
// columns, then the weather and the game of the day. A topic = only its stories, bigger, each with a bit of its
// picture and its teaser. Tap a story: its page (play or read). - / +: page by page as always; BACK: here again.
var fpSec = 'ALL', fpOff = 0, FP = null, chips = [], chipOff = 0, FPT = 131, FPB = 452;
var CHIP = { NETHERLANDS: 'NL', UKRAINE: 'UA', SCIENCE: 'SCIENCE', CULTURE: 'CULTURE' };
function secOf(it) { return it.kind == 'learn' ? 'LEARN' : it.cat; }
function sections() {
  var s = ['ALL'], its = items();
  for (var i = 0; i < its.length; i++) if (s.indexOf(secOf(its[i])) < 0) s.push(secOf(its[i]));
  return s;
}
function pageOf(it) { for (var i = 0; i < pages.length; i++) if (pages[i].it === it) return i; return -1; }
function gamePage() { for (var i = 0; i < pages.length; i++) if (pages[i].k == 'game') return i; return -1; }
function setSec(sc) { if (sc == fpSec) return; fpSec = sc; fpOff = 0; FP = null; save('t', fpSec); beep('key'); }
function oldPaper() { var c = now(); return !!(pack && c && pack.date < ymd(c)); }
function fpLayout() {
  var its = items(), sc = sections(); if (sc.indexOf(fpSec) < 0) fpSec = 'ALL';
  var key = (pack ? pack.date + pack.made : '') + '|' + fpSec + '|' + its.length + '|' + oldPaper();
  if (FP && FP.key == key) return FP;
  var B = [], y = 0, i, it;
  if (oldPaper()) { B.push({ k: 'old', x: 20, y: y, w: 440, h: 28 }); y += 30; }
  if (fpSec == 'ALL') {
    if (its[0]) {
      var hl = pwrap(its[0].headline, HEAD, 420, 3);
      B.push({ k: 'lead', it: its[0], x: 20, y: y, w: 440, h: 26 + 96 + 6 + hl.length * STEP[HEAD] + 8, hl: hl }); y += B[B.length - 1].h;
    }
    if (its.length) { B.push({ k: 'reel', x: 20, y: y, w: 440, h: 44, its: its }); y += 46; }
    var cy = [y, y], cx = [30, 248], CW = 202, top = y;
    for (i = 1; i < its.length; i++) {      // each into the shorter column
      it = its[i];
      var h2 = pwrap(it.headline, BOLD, CW, 4), c = cy[1] < cy[0] ? 1 : 0, h = 26 + h2.length * STEP[BOLD] + 14;
      B.push({ k: 'col', it: it, x: cx[c], y: cy[c], w: CW, h: h, hl: h2 }); cy[c] += h;
    }
    y = Math.max(cy[0], cy[1]);
    if (y > top) B.push({ k: 'vrule', x: 239, y: top + 4, w: 1, h: y - top - 12 });
    B.push({ k: 'more', x: 20, y: y, w: 440, h: 128 }); y += 130;
  } else {
    var mine = []; for (i = 0; i < its.length; i++) if (secOf(its[i]) == fpSec) mine.push(its[i]);
    if (mine.length) { B.push({ k: 'reel', x: 20, y: y, w: 440, h: 44, its: mine }); y += 46; }
    for (i = 0; i < its.length; i++) {
      it = its[i]; if (secOf(it) != fpSec) continue;
      var hl3 = pwrap(it.headline, HEAD, 420, 3), tz = pwrap(it.teaser || it.summary || '', ITAL, 420, 3);
      B.push({ k: 'sec', it: it, x: 20, y: y, w: 440, h: 26 + 86 + 6 + hl3.length * STEP[HEAD] + tz.length * STEP[ITAL] + 16, hl: hl3, tz: tz });
      y += B[B.length - 1].h;
    }
  }
  FP = { key: key, B: B, H: y + 6 };
  return FP;
}
// a strip of an item's picture (its middle), cut to the scrolling area
function picStrip(it, x, y, w, h) {
  var p = it && pic(it.pic), y0 = Math.max(y, FPT), y1 = Math.min(y + h, FPB);
  if (y1 <= y0) return;
  if (p && HAS_PIC && HAS_CLIP) {
    clip(x, y0, w, y1 - y0);
    picture(x, y - Math.round((p.h - h) / 2), p.w, p.h, p.bpp || 1, p.s || 1, p.d, [-1, INK]);
    clip(0, FPT, 480, FPB - FPT);
  } else {
    R(x, y, w, h, PAPER2);
    icon((it && it.icon) || 'globe', x + w / 2, y + h / 2, Math.min(40, h * 0.4), (it && it.col) || INK);
  }
  F(x, y, w, h, INK);
}
// the line above a story: its topic, and right: what to do / how you did
function kicker(it, x, y, w) {
  PT(it.kind == 'learn' && it.cat != 'LEARN' ? 'LEARN · ' + it.cat : it.cat, x, y, it.col, BOLD, 0);
  var lw = PW(it.kind == 'learn' && it.cat != 'LEARN' ? 'LEARN · ' + it.cat : it.cat, BOLD), p = prog.pts[it.id], r;
  if (p !== undefined) r = prog.v[it.id] == 'READ' ? 'read' : '+' + p;
  else r = '» ' + (GSHORT[it.game && it.game.type] || 'PLAY').toLowerCase();
  if (lw + PW(r, ITAL) + 12 <= w) PT(r, x + w, y - 1, p !== undefined ? INK2 : RED, ITAL, 2);
  else if (p !== undefined) mark(true, x + w - 10, y + 10);
}
function drawChips(y) {
  var sc = sections(), x = 0, i;
  chips = [];
  var pad = 18, lw = 0;                          // narrower chips when there are many topics
  for (i = 0; i < sc.length; i++) lw += PW(CHIP[sc[i]] || sc[i], BOLD) + 4;
  if (lw + pad * sc.length > 424) pad = Math.max(8, Math.floor((424 - lw) / sc.length));
  for (i = 0; i < sc.length; i++) { var l = CHIP[sc[i]] || sc[i], w = PW(l, BOLD) + pad; chips.push({ s: sc[i], l: l, x: x, w: w }); x += w + 4; }
  var tw = x - 4, sel = 0;
  for (i = 0; i < chips.length; i++) if (chips[i].s == fpSec) sel = i;
  if (tw <= 420) chipOff = (420 - tw) / 2 * -1;
  else { var cs = chips[sel]; if (cs.x - chipOff < 0) chipOff = cs.x; if (cs.x + cs.w - chipOff > 420) chipOff = cs.x + cs.w - 420; chipOff = clamp(chipOff, 0, tw - 420); }
  if (HAS_CLIP) clip(30, y, 420, 30);
  for (i = 0; i < chips.length; i++) {
    var ch = chips[i], cx = 30 + ch.x - chipOff;
    ch.b = [cx, y, ch.w, 28];
    if (ch.s == fpSec) { R(cx, y + 1, ch.w, 26, INK); PT(ch.l, cx + ch.w / 2, y + 3, PAPER, BOLD, 1); }
    else { PT(ch.l, cx + ch.w / 2, y + 3, ch.s == 'ALL' ? INK : INK2, BOLD, 1); if (i) R(cx - 3, y + 8, 1, 12, INK3); }
  }
  if (HAS_CLIP) clip();
  if (tw > 420) { if (chipOff > 0) PT('«', 20, y + 2, INK2, BOLD, 1); if (chipOff < tw - 420) PT('»', 460, y + 2, INK2, BOLD, 1); }
}
function drawCover() {
  var c = now(), d = pack ? pack.date : today();
  PT('The Daily Cube', 240, 0, INK, MAST, 1);
  // the masthead's "ears" (low and inward: the screen has round corners): the weather now, your points
  if (240 - PW('The Daily Cube', MAST) / 2 > 72) {
    var w = wxCur();
    if (w) { wxIcon(w.c, 52, 25, 10, w.d); PT(deg(w.t), 52, 37, INK, BOLD, 1); }
    if (doneCount()) { PT(total() + '', 428, 22, RED, BOLD, 1); PT('pts', 428, 40, INK2, ITAL, 1); }
  }
  rule(30, 61, 420, 3); rule(30, 66, 420, 1);
  // the date line: the date, the issue, the time
  var dl = niceDate(d), dw = PW(dl, BOLD), tm = c ? pad(c.h) + ':' + pad(c.m) : '', tw = PW(tm, BOLD), no = 'No. ' + issueNo(d);
  PT(dl, 30, 70, INK, BOLD, 0);
  if (30 + dw + 10 + PW(no, ITAL) + 14 + tw <= 450) PT(no, 30 + dw + 10, 69, INK2, ITAL, 0);
  if (tm) PT(tm, 450, 70, INK, BOLD, 2);
  rule(30, 93, 420, 1);
  if (!pack) {
    var y = 140;
    R(20, y, 440, 150, PAPER2); F(20, y, 440, 150, INK);
    var dd = ''; for (var m = 0; m < (T / 400 | 0) % 4; m++) dd += '.';
    PT(packErr ? 'No paper: ' + packErr : 'The presses are rolling' + dd, 240, y + 50, packErr ? RED : INK, packErr ? ITAL : HEAD, 1);
    if (packErr) PT('trying again soon', 240, y + 84, INK2, ITAL, 1);
    return;
  }
  drawChips(97);
  rule(30, 127, 420, 1);
  var L = fpLayout(), view = FPB - FPT;
  fpOff = clamp(fpOff, 0, Math.max(0, L.H - view));
  if (HAS_CLIP) clip(0, FPT, 480, view);
  for (var i = 0; i < L.B.length; i++) {
    var b = L.B[i], by = FPT + 4 + b.y - fpOff, it = b.it, k;
    if (by + b.h < FPT || by > FPB) continue;
    if (b.k == 'old') PT(packErr && c && c.h * 60 + c.m > 375 ? 'an older paper: no WiFi for today\'s' : 'an older paper: today\'s is on its way', 240, by + 2, RED, ITAL, 1);
    else if (b.k == 'lead') {
      kicker(it, 30, by, 420);
      picStrip(it, 20, by + 26, 440, 96);
      for (k = 0; k < b.hl.length; k++) PT(b.hl[k], 30, by + 128 + k * STEP[HEAD], INK, HEAD, 0);
      rule(30, by + b.h - 4, 420, 2);
    } else if (b.k == 'col') {
      kicker(it, b.x, by + 2, b.w);
      for (k = 0; k < b.hl.length; k++) PT(b.hl[k], b.x, by + 26 + k * STEP[BOLD], INK, BOLD, 0);
      rule(b.x, by + b.h - 6, b.w, 1, INK3);
    } else if (b.k == 'vrule') R(b.x, by, 1, b.h, INK3);
    else if (b.k == 'sec') {
      kicker(it, 30, by, 420);
      picStrip(it, 20, by + 26, 440, 86);
      var yy = by + 118;
      for (k = 0; k < b.hl.length; k++) PT(b.hl[k], 30, yy + k * STEP[HEAD], INK, HEAD, 0);
      yy += b.hl.length * STEP[HEAD];
      for (k = 0; k < b.tz.length; k++) PT(b.tz[k], 30, yy + k * STEP[ITAL], INK, ITAL, 0);
      rule(30, by + b.h - 8, 420, 1);
    } else if (b.k == 'more') drawMore(by);
    else if (b.k == 'reel') {
      var lab = 'NEWSREEL', lw2 = PW(lab, BOLD) + 46;
      b.b1 = [30, b.y + 4, lw2, 32];
      R(30, by + 4, lw2, 32, INK); tri(42, by + 20, 14, PAPER); PT(lab, 60, by + 9, PAPER, BOLD, 0);
      var lab2 = 'SLIDESHOW', x2 = 30 + lw2 + 10, lw3 = PW(lab2, BOLD) + 46;
      b.b2 = [x2, b.y + 4, lw3, 32];
      R(x2, by + 4, lw3, 32, RED); tri(x2 + 12, by + 20, 14, PAPER); PT(lab2, x2 + 30, by + 9, PAPER, BOLD, 0);
      var sl = b.its.length == 1 ? '1 story' : b.its.length + ' stories';
      if (x2 + lw3 + 10 + PW(sl, ITAL) <= 450) PT(sl, 450, by + 8, INK2, ITAL, 2);
    }
  }
  if (HAS_CLIP) clip();
  if (L.H > view) {
    var th = Math.max(24, view * view / L.H), tt = FPT + (view - th) * fpOff / Math.max(1, L.H - view);
    R(463, FPT, 2, view, INK3); R(461, tt, 6, th, INK2);
  }
}
// the bottom of the front page: the weather (left) and today's game (right)
function drawMore(by) {
  rule(30, by, 420, 2);
  R(239, by + 10, 1, 110, INK3);
  PT('THE WEATHER', 30, by + 6, INK, BOLD, 0);
  var w = wxCur();
  if (w) {
    wxIcon(w.c, 46, by + 50, 15, w.d);
    PT(deg(w.t), 68, by + 30, INK, HEAD, 0);
    var td = wx.days && wx.days[0];
    PT(td ? 'hi ' + deg(td.hi) + ' lo ' + deg(td.lo) : WXWORD[wxKind(w.c)], 122, by + 36, INK2, ITAL, 0);
    var s = wxSentence();
    for (var k = 0; k < s.length && k < 2; k++) PT(fit(s[k], ITAL, 200), 30, by + 70 + k * 23, s[k].charAt(0) == 'R' || s[k].charAt(0) == 'S' ? BL : INK, ITAL, 0);
  } else PT(wxBusy ? 'looking outside…' : (wxErr || 'no weather yet'), 30, by + 36, INK2, ITAL, 0);
  var g = pack && pack.game;
  PT("TODAY'S GAME", 250, by + 6, RED, BOLD, 0);
  if (g) {
    var nl = pwrap(g.name || (DG && DG.name) || 'The game', BOLD, 196, 2);
    for (var j = 0; j < nl.length; j++) PT(nl[j], 250, by + 32 + j * STEP[BOLD], INK, BOLD, 0);
    PT(prog.game >= 0 ? 'your best: ' + prog.game : 'new today', 250, by + 34 + nl.length * STEP[BOLD], INK2, ITAL, 0);
    PT('» play', 450, by + 98, RED, ITAL, 2);
  } else PT('none today', 250, by + 34, INK2, ITAL, 0);
}
function coverTap(x, y) {
  if (!pack) { if (packErr) loadPack(true); return; }
  if (y >= 94 && y < 128) {
    for (var i = 0; i < chips.length; i++) if (chips[i].b && hit(x, y, chips[i].b)) { setSec(chips[i].s); return; }
    return;
  }
  if (y < FPT || y > FPB || !FP) return;
  var ly = y - FPT - 4 + fpOff;
  for (var j = 0; j < FP.B.length; j++) {
    var b = FP.B[j];
    if (ly < b.y || ly >= b.y + b.h || x < b.x - 8 || x >= b.x + b.w + 8) continue;
    if (b.k == 'reel') { if (b.b2 && x >= b.b2[0] - 4) startShow(b.its); else startReel(b.its); return; }
    if (b.it) { var pg = pageOf(b.it); if (pg > 0) go(pg, 1); return; }
    if (b.k == 'more') { var gp = gamePage(); go(x < 240 || gp < 0 ? 1 : gp, 1); return; }
  }
}

// ------------------------------------------------------------------ THE WEATHER
var PXH = 30;
function drawWx() {
  section('THE WEATHER', INK, PLACE.name + wxFrom());
  if (!wx) { PT(wxBusy ? 'Looking outside…' : (wxErr || 'No weather yet'), 240, 200, INK2, ITAL, 1); return; }
  var ni = nowIdx(), mid = ni + wxView, n = wx.t.length, i, x;
  var a = Math.max(0, Math.floor(ni - 2)), b = Math.min(n - 1, Math.ceil(ni + 50)), tmin = 99, tmax = -99;
  for (i = a; i <= b; i++) { var tv = wx.t[i]; if (tv != null) { if (tv < tmin) tmin = tv; if (tv > tmax) tmax = tv; } }
  if (tmax - tmin < 4) { var mm = (tmax + tmin) / 2; tmin = mm - 2; tmax = mm + 2; }
  var ty = function (t) { return 232 - (t - tmin) / (tmax - tmin) * 100; };
  var xOf = function (h) { return 240 + (h - mid) * PXH; };
  var h0 = Math.max(a, Math.floor(mid - 8.5)), h1 = Math.min(b, Math.ceil(mid + 8.5));
  for (i = h0; i <= h1; i++) { x = xOf(i); if (!wx.d[i]) R(x, 74, PXH, 214, PAPER2); }
  for (i = h0; i <= h1; i++) {
    x = xOf(i); var p = wx.p[i] || 0, r = (wx.r[i] || 0) / 10, ph = p * 0.34;
    for (var hx = x + 4; hx < x + PXH - 3; hx += 3) L(hx, 288 - ph, hx, 288, 0x9fb0c8);
    if (r > 0) { var rh = Math.min(34, 6 + r * 14); R(x + 8, 288 - rh, PXH - 16, rh, BL); }
  }
  for (i = h0; i <= h1; i++) if (i % 24 == 0 && i > 0) { x = xOf(i); for (var yy = 76; yy < 288; yy += 10) L(x, yy, x, yy + 5, INK2); }
  for (i = h0; i < h1; i++) { var t1 = wx.t[i], t2 = wx.t[i + 1]; if (t1 == null || t2 == null) continue; TH(xOf(i) + PXH / 2, ty(t1), xOf(i + 1) + PXH / 2, ty(t2), 3, INK); }
  for (i = h0; i <= h1; i++) {
    if (i % 3) continue;
    x = xOf(i) + PXH / 2; var t = wx.t[i];
    if (t != null) { CI(x, ty(t), 4, INK); PT(deg(t), x, ty(t) - 28, INK, BOLD, 1); }
    wxIcon(wx.c[i], x, 94, 11, wx.d[i]);
    PT(i % 24 == 0 ? cap(DAYS[wday(dayStr(i))].substr(0, 3)) : pad(i % 24), x, 290, i % 24 == 0 ? INK : INK2, BOLD, 1);
  }
  x = xOf(ni) + PXH / 2;
  if (x > 20 && x < 460) { TH(x, 76, x, 288, 2, RED); R(x + 3, 76, 34, 22, PAPER); PT('now', x + 5, 74, RED, ITAL, 0); }
  for (var y2 = 74; y2 < 288; y2 += 7) L(240, y2, 240, y2 + 3, INK2);
  var hi = Math.floor(mid + 0.5);
  if (hi >= 0 && hi < n) {
    var lab = (dayStr(hi) == dayStr(Math.floor(ni)) ? '' : cap(DAYS[wday(dayStr(hi))].substr(0, 3)) + ' ') + pad(hi % 24) + ':00 · ' + deg(wx.t[hi]) + ' · rain ' + (wx.p[hi] || 0) + '%' + (wx.r[hi] ? ' · ' + (wx.r[hi] / 10).toFixed(1) + ' mm' : '');
    PT(fit(lab, ITAL, 420), 240, 314, INK, ITAL, 1);
  }
  rule(30, 342, 420, 1);
  var days = wx.days || [];
  for (var k = 0; k < 5 && k < days.length; k++) {
    var dx = 70 + k * 85, dd = days[k];
    PT(k == 0 ? 'Today' : cap(DAYS[wday(dd.d)].substr(0, 3)), dx, 348, INK, BOLD, 1);
    wxIcon(dd.c, dx, 392, 13, 1);
    PT(Math.round(dd.hi) + '° / ' + Math.round(dd.lo) + '°', dx, 412, INK, BODY, 1);
    if (k) R(dx - 43, 352, 1, 88, INK3);
  }
}
function dayStr(i) { var d = new Date((dayNum(wx.h0) + Math.floor(i / 24)) * 864e5); return d.getUTCFullYear() + '-' + pad(d.getUTCMonth() + 1) + '-' + pad(d.getUTCDate()); }

// ------------------------------------------------------------------ a story (or a thing to learn)
function itemPhase(it) { return it._phase || (prog.pts[it.id] !== undefined ? 'read' : 'intro'); }
var playBtn = [24, 394, 200, 42], readBtn = [230, 394, 226, 42], watchBtn = null;
function itemRight(it) { return (it.kind == 'learn' ? 'learn ' : 'news ') + it.n + ' of ' + it.of; }
function drawItem(it) {
  if (itemPhase(it) == 'read') { drawRead(it); return; }
  section(it.cat, it.col, itemRight(it));
  var y = 70;
  for (var i = 0; i < it._hl.length; i++) PT(it._hl[i], 30, y + i * STEP[HEAD], INK, HEAD, 0);
  y += it._hl.length * STEP[HEAD] + 6;
  var py = y;
  y += picBox(it, 20, y) + 6;
  watchBtn = [338, py + 112, 116, 32];
  R(338, py + 112, 116, 32, INK); tri(352, py + 128, 16, PAPER); PT('WATCH', 372, py + 117, PAPER, BOLD, 0);
  drawListen(it, 212, py + 112);
  for (var j = 0; j < it._tz.length; j++) PT(it._tz[j], 30, y + j * STEP[ITAL], INK, ITAL, 0);
  var by = Math.max(394, Math.min(408, y + it._tz.length * STEP[ITAL] + 4));
  playBtn[1] = readBtn[1] = by;
  var label = '» PLAY: ' + (GSHORT[it.game && it.game.type] || 'GAME'), on = (T / 600 | 0) % 2;
  playBtn[2] = Math.min(260, PW(label, BOLD) + 28);
  btn(label, playBtn[0], by, playBtn[2], 40, on, RED);
  readBtn[0] = playBtn[0] + playBtn[2] + 10; readBtn[2] = 456 - readBtn[0];
  PT('or just read it →', 452, by + 8, INK2, ITAL, 2);
}
// the whole story, scrolling: headline, how you did, the picture, the text, the source
function readLayout(it) {
  var Ls = [], y = 0, v = prog.v[it.id], p = prog.pts[it.id];
  Ls.push({ k: 'sec', y: y, h: 28 }); y += 28;
  var hl = pwrap(it.headline, HEAD, 420);
  for (var i = 0; i < hl.length; i++) { Ls.push({ k: 'hl', y: y, h: STEP[HEAD], s: hl[i] }); y += STEP[HEAD]; }
  if (v && v != 'READ') { Ls.push({ k: 'v', y: y + 2, h: 26, s: fit(v, ITAL, 420), c: p >= 60 ? GR : RED }); y += 28; }
  y += 6; Ls.push({ k: 'pic', y: y, h: 150 }); y += 158;
  var sum = pwrap(it.summary, BODY, 420);
  for (var j = 0; j < sum.length; j++) { Ls.push({ k: 'b', y: y, h: STEP[BODY], s: sum[j] }); y += STEP[BODY]; }
  if (it.source) { y += 6; Ls.push({ k: 'src', y: y, h: 26, s: fit('Source: ' + it.source, ITAL, 420) }); y += 26; }
  y += 10;
  return { L: Ls, H: y };
}
function drawRead(it) {
  if (!it._read) it._read = readLayout(it);
  var R0 = it._read, top = 46, view = 456 - top, p = prog.pts[it.id];
  readOff = clamp(readOff, 0, Math.max(0, R0.H - view));
  if (HAS_CLIP) clip(0, top, 480, view);
  for (var i = 0; i < R0.L.length; i++) {
    var b = R0.L[i], y = top + b.y - readOff;
    if (y + b.h < top || y > 456) continue;
    if (b.k == 'sec') section(it.cat, it.col, p !== undefined && prog.v[it.id] != 'READ' ? '+' + p + ' points' : itemRight(it), y);
    else if (b.k == 'hl') PT(b.s, 30, y, INK, HEAD, 0);
    else if (b.k == 'v') PT(b.s, 30, y, b.c, ITAL, 0);
    else if (b.k == 'pic') picBox(it, 20, y);
    else if (b.k == 'b') PT(b.s, 30, y, INK, BODY, 0);
    else if (b.k == 'src') PT(b.s, 30, y, INK2, ITAL, 0);
  }
  if (HAS_CLIP) clip();
  if (R0.H > view) {
    var th = Math.max(24, view * view / R0.H), tt = top + (view - th) * readOff / Math.max(1, R0.H - view);
    R(458, top, 2, view, INK3); R(456, tt, 6, th, INK2);
  }
  if (hasVoice(it)) { R(326, 410, 126, 40, PAPER); drawListen(it, 330, 414); } else { listenBtn = null; volDn = volUp = null; }
}
function startPlay(it) {
  stopTalk();
  var g = mkGame(it.game);
  if (!g) { it._phase = 'read'; finish(it, 0, 'READ'); return; }
  play = g; playPage = it; mode = 'play'; fps(30); beep('ok');
}
function endPlay() {
  var it = playPage;
  if (play && play.done) finish(it, play.pts, play.verdict);
  play = null; playPage = null; mode = 'browse'; fps(20); readOff = 0;
  if (it) it._phase = 'read';
  if (newPack) usePack(newPack);
}

// ------------------------------------------------------------------ TODAY'S GAME
var dgBtn = [24, 394, 140, 42];
function drawGamePage() {
  var g = pack && pack.game || {};
  section("TODAY'S GAME", RED, prog.game >= 0 ? 'your best: ' + prog.game : 'new today');
  PT(fit(g.name || (DG && DG.name) || 'The game', HEAD, 420), 30, 70, INK, HEAD, 0);
  var y = 70 + STEP[HEAD] + 6;
  y += picBox({ pic: g.pic, icon: g.icon || 'game', col: RED }, 20, y) + 6;
  var how = pwrap(g.how || (DG && DG.how) || '', ITAL, 420, 2);
  for (var i = 0; i < how.length; i++) PT(how[i], 30, y + i * STEP[ITAL], INK, ITAL, 0);
  var by = Math.max(394, Math.min(408, y + how.length * STEP[ITAL] + 4));
  dgBtn[1] = by;
  if (DG) { btn('» PLAY', dgBtn[0], by, 140, 40, (T / 600 | 0) % 2, RED); PT('hold - or tap × to stop', 452, by + 8, INK2, ITAL, 2); }
  else PT(dgErr ? 'It didn\'t load: ' + cut(dgErr, 30) : (dgBusy ? 'Loading the game…' : 'No game today'), 30, by + 8, dgErr ? RED : INK2, ITAL, 0);
}
function dgCall(fn, a, b, c) {
  if (!DG || typeof DG[fn] != 'function') return undefined;
  try { return DG[fn](a, b, c); }
  catch (e) { dgErr = String(e && e.message || e); print('game ' + fn + ': ' + dgErr); DG = null; mode = 'browse'; fps(20); beep('err'); return undefined; }
}
function startDG() { if (!DG) return; DG.over = false; DG.score = 0; dgOver = 0; dgResult = -1; mode = 'dg'; fps(30); beep('ok'); dgCall('init'); }
function stopDG() { mode = 'browse'; fps(20); if (newPack) usePack(newPack); }

// ------------------------------------------------------------------ THE SCORE
function drawEnd() {
  section('THE SCORE', INK, pack ? cap(niceDate(pack.date).split(',')[0]) : '');
  PT('' + total(), 240, 74, INK, BIG, 1);
  PT('points today', 240, 152, INK2, ITAL, 1);
  var its = items(), n = its.length + (pack && pack.game ? 1 : 0), w = Math.min(36, 400 / Math.max(1, n)), x0 = 240 - n * w / 2;
  for (var k = 0; k < n; k++) {
    var done = k < its.length ? prog.pts[its[k].id] !== undefined : prog.game >= 0, col = k < its.length ? its[k].col : RED, bx = x0 + k * w;
    if (done) { R(bx + 3, 190, w - 6, w - 6, col); TH(bx + 9, 190 + w / 2 - 3, bx + w / 2 - 1, 190 + w - 12, 3, PAPER); TH(bx + w / 2 - 1, 190 + w - 12, bx + w - 9, 198, 3, PAPER); }
    else F(bx + 3, 190, w - 6, w - 6, INK2);
  }
  rule(30, 244, 420, 1);
  PT('Streak: ' + (streak.n || 0) + ' day' + (streak.n == 1 ? '' : 's') + ' in a row', 240, 254, INK, BODY, 1);
  PT('The next paper comes tomorrow at 06:00.', 240, 286, INK2, ITAL, 1);
  if (pack && pack.made) { var m = /T(\d\d:\d\d)/.exec(pack.made); if (m) PT('This one went to press at ' + m[1] + '.', 240, 312, INK2, ITAL, 1); }
  rule(30, 346, 420, 1);
  if (doneCount() >= n && n) {
    PT('All done. Extra! Extra!', 240, 360, RED, HEAD, 1);
    for (var i = 0; i < 16; i++) { var a = i * 2.4 + T / 900, r = 150 + ((T / 6 + i * 37) % 60); CI(240 + Math.cos(a) * r, 300 + Math.sin(a) * r * 0.5, 2, [RED, BL, GR, YE][i % 4]); }
  } else PT((n - doneCount()) + ' still to read or play', 240, 362, INK2, ITAL, 1);
}

// ------------------------------------------------------------------ the cube calls these
function init() {
  var p = load('p', null); if (p && p.date) prog = p;
  var s = load('s', null); if (s && s.n !== undefined) streak = s;
  var t = load('t', null); if (typeof t == 'string') fpSec = t;
  build();
  fps(20);
  if (typeof stayAwake == 'function') stayAwake(false);
  loadPack(); loadWx();
}

function update(dt) {
  T += dt;
  if (mode == 'play' && play) { play.update(dt); if (play.done) endPlay(); }
  if (mode == 'reel' && reel) reelUpdate(dt);
  if (show) showUpdate(dt);
  if (mode == 'dg' && DG) {
    dgCall('update', dt);
    if (DG && DG.over && !dgOver) { dgOver = T; dgResult = Math.round(+DG.score || 0); if (dgResult > prog.game) prog.game = dgResult; if (prog.game < 0) prog.game = 0; save('p', prog); markDay(); beep('alarm'); }
  }
  if (typeof stayAwake == 'function') stayAwake(mode != 'browse' || !!show);
  if (qBusy && T - qAt > 45000) { qBusy = false; pump(); }        // an answer that never came
  if (T - checkAt > 15000) {
    checkAt = T;
    var d = today();
    if (!packBusy && (!pack ? T - packTry > 30000 : (d && d != pack.date && T - packTry > 20 * 60000))) loadPack();
    if (!wxBusy && (wx ? T - wxAt > 30 * 60000 : T - wxTry > 30000)) loadWx();
    if (pack && pack.game && !DG && !dgBusy && ((!dgErr && dgFor != pack.date) || (dgRetry && T > dgRetry))) { dgRetry = 0; loadGame(); }
    for (var k in PICS) if (PICS[k] == 'fail') { delete PICS[k]; loadPic(k); }
  }
}

function draw() {
  if (mode == 'reel' && reel) { drawReel(); if (show) drawShowBar(true); return; }
  if (mode == 'dg' && DG) {
    dgCall('draw');
    if (!DG) return;
    ring(40, 40, 18, 0x8a8170, 2); line(32, 32, 48, 48, 0x8a8170); line(48, 32, 32, 48, 0x8a8170);
    if (dgOver) {
      rect(60, 140, 360, 230, PAPER); frame(60, 140, 360, 230, INK); frame(66, 146, 348, 218, INK);
      PT('Game over', 240, 156, INK, HEAD, 1);
      PT('' + dgResult, 240, 194, INK, BIG, 1);
      PT(dgResult >= prog.game ? 'your best today!' : 'best today: ' + prog.game, 240, 274, RED, ITAL, 1);
      PT('tap: play again · hold - to stop', 240, 310, INK2, ITAL, 1);
    }
    return;
  }
  cls(PAPER);
  if (mode == 'play' && play) { head(); OX = 0; play.draw(); return; }
  var p = pages[cur];
  if (p && p.k != 'cover') head();
  var f = ease((T - slideAt) / 260);
  if (f < 1 && from >= 0 && from < pages.length && pages[from].k != 'cover' && p.k != 'cover') {
    OX = -slideDir * 480 * f; drawPage(pages[from]);
    OX = slideDir * 480 * (1 - f); drawPage(p);
  } else { OX = 0; drawPage(p); }
  OX = 0;
  dots();
  if (show) drawShowBar(false);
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
  if (mode == 'reel' && reel) { reelTouch(type, x, y); return; }
  if (show) { if (type == 'tap') showPause(); return; }             // the slideshow: a tap pauses it
  if (mode == 'play' && play) { if (play.touch) play.touch(type, x, y); return; }
  if (mode == 'dg') {
    if (type == 'tap' && x < 76 && y < 76) { stopDG(); return; }
    if (dgOver) { if (type == 'tap' && T - dgOver > 600) startDG(); return; }
    dgCall('touch', type, x, y); return;
  }
  var p = pages[cur];
  if (type == 'down') drag = { x0: x, y0: y, x: x, y: y, view: wxView, off: readOff, fo: fpOff };
  else if (type == 'move' && drag) {
    drag.x = x; drag.y = y;
    if (p.k == 'wx' && drag.y0 > 66 && drag.y0 < 336) wxView = clamp(drag.view - (x - drag.x0) / PXH, -1, 44);
    if (p.k == 'item' && itemPhase(p.it) == 'read') readOff = Math.max(0, drag.off - (y - drag.y0));
    if (p.k == 'cover' && drag.y0 > FPT) fpOff = Math.max(0, drag.fo - (y - drag.y0));
  } else if (type == 'up') drag = null;
  else if (type == 'tap') {
    if (p.k == 'item' && talk && volDn && hit(x, y, volDn)) { volStep(-10); return; }
    if (p.k == 'item' && talk && volUp && hit(x, y, volUp)) { volStep(10); return; }
    if (p.k == 'item' && itemPhase(p.it) == 'read' && listenBtn && hit(x, y, listenBtn)) { listen(p.it); return; }
    if (p.k == 'item' && itemPhase(p.it) == 'intro') {
      if (hit(x, y, watchBtn)) startReel([p.it]);
      else if (listenBtn && hit(x, y, listenBtn)) listen(p.it);
      else if (hit(x, y, playBtn)) startPlay(p.it);
      else if (hit(x, y, readBtn)) { p.it._phase = 'read'; finish(p.it, 0, 'READ'); beep('key'); }
    } else if (p.k == 'game' && DG && hit(x, y, dgBtn)) startDG();
    else if (p.k == 'cover') coverTap(x, y);
  }
}

function swipe(dir) {
  if (show) { if (dir == 'left') showNext(1); else if (dir == 'right') showNext(-1); else if (dir == 'up') volStep(10); else if (dir == 'down') volStep(-10); return; }
  if (mode == 'reel' && reel) { if (dir == 'left') reelSkip(1); else if (dir == 'right') reelSkip(-1); else if (dir == 'up') volStep(10); else if (dir == 'down') volStep(-10); return; }
  if (mode == 'play' && play) { if (play.swipe) play.swipe(dir); return; }
  if (mode == 'dg') { dgCall('swipe', dir); return; }
  var p = pages[cur];
  if (p.k == 'wx' && drag && drag.y0 > 66 && drag.y0 < 336) return;
  if ((p.k == 'cover' || (p.k == 'item' && itemPhase(p.it) == 'read')) && (dir == 'up' || dir == 'down')) return;     // the drag scrolled already
  if (dir == 'left') go(cur + 1, 1);
  else if (dir == 'right') go(cur - 1, -1);
}

function key(k) {
  if (show) {                                                         // the slideshow
    if (k == 'back') stopShow();
    else if (k == 'next') showNext(1);
    else if (k == 'prev') showNext(-1);
    else if (k == 'ok') showPause();
    return true;
  }
  if (mode == 'reel' && reel) {
    if (k == 'back') stopReel();
    else if (k == 'next') reelSkip(1);
    else if (k == 'prev') reelSkip(-1);
    else if (k == 'ok') { reel.pause = !reel.pause; beep('key'); if (reel.voice) apause(reel.pause); }
    return true;
  }
  if (mode == 'play' && play) {
    if (k == 'back') { play = null; mode = 'browse'; fps(20); beep('thud'); return true; }
    if (play.key) play.key(k);
    return true;
  }
  if (mode == 'dg') {
    if (k == 'back') { stopDG(); return true; }
    if (dgOver && k == 'ok') { startDG(); return true; }
    dgCall('key', k); return true;
  }
  var p = pages[cur], n = pages.length;
  if (k == 'next') { go((cur + 1) % n, 1); return true; }              // - / +: round and round
  if (k == 'prev') { go((cur + n - 1) % n, -1); return true; }
  if (k == 'ok') {
    if (p.k == 'item' && itemPhase(p.it) == 'intro') startPlay(p.it);
    else if (p.k == 'game' && DG) startDG();
    else if (p.k == 'cover' && pack) {    // hold + on the front page: the slideshow (of the topic you picked)
      var its = items(), l = [];
      for (var i = 0; i < its.length; i++) if (fpSec == 'ALL' || secOf(its[i]) == fpSec) l.push(its[i]);
      startShow(l);
    }
    return true;
  }
  if (k == 'back') { if (cur != 0) { go(0, -1); return true; } return false; }
  return false;
}

function onmsg(m) {
  if (m && m.cmd == 'reload') { loadPack(true); loadWx(); }
  if (m && m.cmd == 'synced') { loadPack(); wxCache(); if (pack && !DG && !dgBusy) { dgErr = ''; loadGame(); } for (var k in PICS) if (PICS[k] == 'fail') delete PICS[k]; loadPics(); }
  if (m && m.cmd == 'topic' && m.s) { setSec(String(m.s).toUpperCase()); if (cur) go(0, -1); }     // (the control page, tests)
  if (m && m.cmd == 'scroll' && m.y !== undefined) fpOff = +m.y || 0;
  if (m && m.cmd == 'show') { if (cur) go(0, -1); startShow(); }
  if (m && m.cmd == 'reel') { var its = items(), l = []; for (var i = 0; i < its.length; i++) if (m.n === undefined || i == m.n) l.push(its[i]); startReel(l); if (m.t) reel.t = +m.t; }
  if (m && m.cmd == 'page' && m.n !== undefined) {
    if (mode == 'play') { play = null; mode = 'browse'; fps(20); }
    if (mode == 'dg') stopDG();
    go(clamp(m.n | 0, 0, pages.length - 1));
  }
}
