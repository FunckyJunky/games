'use strict';
/* =====================================================================
   ART: 1930s rubber-hose ink, drawn in code. Lines "boil" (a few
   hand-drawn variants a second), backgrounds are painted once.
   ===================================================================== */
const P = {
  ink: '#15110e', ink2: '#26211c', dark: '#37312b', dark2: '#48413a', mid: '#665e54', mid2: '#8a8174',
  light: '#b9b09f', paper: '#e8dfca', white: '#f5efe0',
  pink: '#f38fb3', pinkD: '#c9507a', pinkL: '#ffd3e2', brass: '#c6a14a', brassD: '#8a6a28', red: '#b3242b',
};
let BOIL = 0;                       // which hand-drawn variant (changes ~8x a second)
let GHOST = false;                  // draw everything as a pink erased outline
let WOB = 1.1;                      // wobble size
const fr = x => x - Math.floor(x);
const HH = (x, y) => fr(Math.sin(x * 12.9898 + y * 78.233 + BOIL * 37.719) * 43758.5453);
function jx(x, y) { return x + (HH(x, y) - 0.5) * 2 * WOB; }
function jy(x, y) { return y + (HH(y + 3.1, x - 7.7) - 0.5) * 2 * WOB; }

/* ---------- wobbly path builders ---------- */
function wpoly(c, pts, closed = true) {
  c.beginPath();
  for (let i = 0; i < pts.length; i += 2) { const x = jx(pts[i], pts[i + 1]), y = jy(pts[i], pts[i + 1]); i ? c.lineTo(x, y) : c.moveTo(x, y); }
  if (closed) c.closePath();
}
function wsmooth(c, pts, closed = true) {
  const n = pts.length / 2, q = [];
  for (let i = 0; i < n; i++) q.push([jx(pts[i * 2], pts[i * 2 + 1]), jy(pts[i * 2], pts[i * 2 + 1])]);
  c.beginPath();
  if (closed) {
    const m0 = [(q[n - 1][0] + q[0][0]) / 2, (q[n - 1][1] + q[0][1]) / 2]; c.moveTo(m0[0], m0[1]);
    for (let i = 0; i < n; i++) { const a = q[i], b = q[(i + 1) % n]; c.quadraticCurveTo(a[0], a[1], (a[0] + b[0]) / 2, (a[1] + b[1]) / 2); }
    c.closePath();
  } else {
    c.moveTo(q[0][0], q[0][1]);
    for (let i = 1; i < n - 1; i++) { const a = q[i], b = q[i + 1]; c.quadraticCurveTo(a[0], a[1], (a[0] + b[0]) / 2, (a[1] + b[1]) / 2); }
    c.lineTo(q[n - 1][0], q[n - 1][1]);
  }
}
function wellipse(c, cx, cy, rx, ry, n = 14, rot = 0) {
  const p = [];
  for (let i = 0; i < n; i++) { const a = i / n * Math.PI * 2, x = Math.cos(a) * rx, y = Math.sin(a) * ry; p.push(cx + x * Math.cos(rot) - y * Math.sin(rot), cy + x * Math.sin(rot) + y * Math.cos(rot)); }
  wsmooth(c, p, true);
}
function wrect(c, x, y, w, h) { wpoly(c, [x, y, x + w / 2, y, x + w, y, x + w, y + h / 2, x + w, y + h, x + w / 2, y + h, x, y + h, x, y + h / 2]); }
function wline(c, x1, y1, x2, y2) { c.beginPath(); c.moveTo(jx(x1, y1), jy(x1, y1)); c.quadraticCurveTo(jx((x1 + x2) / 2, (y1 + y2) / 2 + 0.5), jy((x1 + x2) / 2, (y1 + y2) / 2), jx(x2, y2), jy(x2, y2)); }
function ink(c, fill, lw = 3, stroke = P.ink) {
  if (GHOST) {
    if (fill) { c.fillStyle = 'rgba(243,143,179,0.13)'; c.fill(); }
    if (lw) { c.setLineDash([7, 5]); c.lineWidth = Math.max(1.5, lw * 0.7); c.strokeStyle = P.pink; c.stroke(); c.setLineDash([]); }
    return;
  }
  if (fill) { c.fillStyle = fill; c.fill(); }
  if (lw) { c.lineWidth = lw; c.strokeStyle = stroke; c.stroke(); }
}
function strokeLine(c, x1, y1, x2, y2, lw = 3, col = P.ink) { wline(c, x1, y1, x2, y2); ink(c, null, lw, col); }
function textC(c, s, x, y, size, col = P.ink, font = 'Limelight', align = 'center') {
  c.font = size + 'px ' + font + ', Georgia, serif'; c.textAlign = align; c.textBaseline = 'middle';
  c.fillStyle = GHOST ? P.pink : col; c.fillText(s, x, y);
}
function rng(seed) { let s = seed * 9301 + 49297; return () => { s = (s * 9301 + 49297) % 233280; return s / 233280; }; }

/* =====================================================================
   CHARACTERS
   ===================================================================== */
const LOOKS = {
  jack:  { h: 1, body: 'trench', coat: '#5d554b', hat: 'fedora', hatC: '#2c2723', eyes: 'pie', brows: 'low', nose: 'bulb', stubble: 1, tie: 1 },
  rosa:  { h: 0.9, body: 'dress', coat: '#837a6f', hat: 'cloche', hatC: '#3b3531', hair: 'bob', eyes: 'lash', lips: 1, nose: 'small', purse: 1 },
  otto:  { h: 0.8, body: 'round', coat: '#a29a8c', apron: 1, hair: 'bald', mustache: 1, eyes: 'pie', nose: 'bulb', glasses: 1, sleeves: 1 },
  ida:   { h: 0.8, body: 'dress', coat: '#5e564d', hair: 'bun', hairC: '#d9d1c1', glasses: 1, shawl: 1, eyes: 'dot', nose: 'small', hunch: 1 },
  mira:  { h: 0.86, body: 'coat', coat: '#958b7c', hat: 'beret', hatC: '#2c2723', hair: 'pony', scarf: 1, books: 1, eyes: 'lash', nose: 'small' },
  prim:  { h: 0.94, body: 'round', coat: '#2f2a25', hat: 'top', hatC: '#1f1b18', sash: 1, mustache: 1, monocle: 1, eyes: 'pie', nose: 'bulb' },
  vic:   { h: 1, body: 'suit', coat: '#2f2a25', hair: 'slick', bowtie: 1, smile: 1, eyes: 'pie', nose: 'small', brows: 'arch' },
  clerk: { h: 0.95, body: 'suit', coat: '#4c463f', hat: 'visor', faceless: 1, sleeves: 1 },
  tab:   { h: 0.9, body: 'thin', coat: '#6e665b', hat: 'visor', glasses: 1, sleeves: 1, stamp: 1, eyes: 'dot', nose: 'long', hair: 'none' },
  felix: { h: 0.92, body: 'suit', coat: '#6e665b', glasses: 1, hair: 'neat', eyes: 'dot', nose: 'small', smile: 1 },
  man:   { h: 0.95, body: 'suit', coat: '#5a534a', hat: 'fedora', eyes: 'dot', nose: 'small' },
  woman: { h: 0.88, body: 'dress', coat: '#7a7166', hair: 'bun', eyes: 'dot', nose: 'small' },
  kid:   { h: 0.6, body: 'coat', coat: '#8a8174', hair: 'bob', eyes: 'dot', nose: 'small' },
};

/* draw a rubber-hose character. st: {x, y, face, walk, moving, talk, t, scale, blink, pose, hidden} */
function drawChar(c, look, st) {
  const S = (st.scale || 1) * (0.92 + look.h * 0.08), t = st.t || 0, mv = st.moving, ph = st.walk || 0;
  const legL = 58 * look.h + 4, bodyH = look.body === 'dress' ? 92 * look.h : 86 * look.h;
  const bob = mv ? -Math.abs(Math.sin(ph)) * 5 : Math.sin(t * 2.1 + (st.seed || 0)) * 1.3;
  const hip = -legL + bob, top = hip - bodyH, headR = look.h < 0.7 ? 26 : 29, hy = top - headR + 6 + (look.hunch ? 8 : 0), hx = look.hunch ? 8 : 2;
  c.save();
  c.translate(st.x, st.y);
  c.scale((st.face || 1) * S, S);
  if (st.portrait) c.translate(-hx, -hy + 8);
  c.lineJoin = 'round'; c.lineCap = 'round';
  // shadow
  if (!st.portrait && !GHOST) { c.fillStyle = 'rgba(0,0,0,0.28)'; c.beginPath(); c.ellipse(0, 2, 34, 7, 0, 0, Math.PI * 2); c.fill(); }
  // legs (skirt hides most of them)
  const legW = look.h < 0.7 ? 7 : 9;
  for (const side of [-1, 1]) {
    const sw = mv ? Math.sin(ph + (side > 0 ? 0 : Math.PI)) : 0;
    const lift = mv ? Math.max(0, Math.cos(ph + (side > 0 ? 0 : Math.PI))) * 9 : 0;
    const fx = side * 9 + sw * 20, fy = -lift;
    wsmooth(c, [side * 9, hip + 6, side * 9 + sw * 6 + 4, (hip + fy) / 2, fx, fy - 7], false);
    ink(c, null, legW, P.ink);
    wellipse(c, fx + 9, fy - 6, 15, 8, 10);
    ink(c, P.ink, 2);
    if (!GHOST) { c.strokeStyle = 'rgba(255,255,255,0.35)'; c.lineWidth = 2; c.beginPath(); c.arc(fx + 12, fy - 9, 5, 3.6, 4.8); c.stroke(); }
  }
  // back arm
  arm(c, look, st, -1, top, hip, ph, mv, t);
  // body
  body(c, look, st, top, hip, t);
  // head
  head(c, look, st, hx, hy, headR, t);
  // front arm
  arm(c, look, st, 1, top, hip, ph, mv, t);
  c.restore();
}

function arm(c, look, st, side, top, hip, ph, mv, t) {
  const sh = top + 14, sx = side * 16;
  let hx, hy;
  const swing = mv ? Math.sin(ph + (side > 0 ? Math.PI : 0)) : Math.sin(t * 1.7 + side) * 0.08;
  if (st.pose === 'lens' && side > 0) { hx = 46; hy = sh - 30; }
  else if (st.pose === 'stamp' && side > 0) { const k = Math.abs(Math.sin(t * 3.3 + (st.seed || 0))); hx = 40; hy = sh + 10 - k * 40; }
  else if (st.talk && side > 0) { hx = 34 + Math.sin(t * 5) * 4; hy = sh + 20 + Math.sin(t * 4) * 8; }
  else if (look.books && side > 0) { hx = 18; hy = sh + 38; }
  else if (st.pose === 'hide') { hx = side * 10; hy = sh + 20; }
  else { hx = sx + swing * 22 + side * 4; hy = hip + 8; }
  const mx = (sx + hx) / 2 + side * 6, my = (sh + hy) / 2 + 6;
  wsmooth(c, [sx, sh, mx, my, hx, hy], false);
  ink(c, null, 8.5, P.ink);
  if (look.sleeves && !GHOST) { wsmooth(c, [sx, sh, mx, my], false); ink(c, null, 12, look.coat); }
  glove(c, hx, hy, side, look);
  if (st.pose === 'lens' && side > 0 && !GHOST) {
    c.save(); c.translate(hx + 10, hy - 6);
    wline(c, 0, 0, 16, -18); ink(c, null, 5, P.brassD);
    wellipse(c, 26, -30, 15, 15, 12); ink(c, 'rgba(243,143,179,0.25)', 4, P.brass);
    c.restore();
  }
  if (st.pose === 'stamp' && side > 0 && !GHOST) {
    wrect(c, hx - 9, hy + 4, 18, 22); ink(c, P.dark, 2.5);
    wrect(c, hx - 15, hy + 24, 30, 8); ink(c, P.ink, 2);
  }
}
function glove(c, x, y, side, look) {
  const g = GHOST ? null : (look === LOOKS.clerk ? P.light : P.white);
  wellipse(c, x, y, 10, 9, 10); ink(c, g || '#fff', 2.5);
  wellipse(c, x - side * 2, y - 9, 7, 3.5, 8); ink(c, g || '#fff', 2);
  if (!GHOST) { c.strokeStyle = P.ink; c.lineWidth = 1.5; c.beginPath(); c.moveTo(x - 3, y - 2); c.lineTo(x - 3, y + 5); c.moveTo(x + 2, y - 2); c.lineTo(x + 2, y + 5); c.stroke(); }
}

function body(c, look, st, top, hip, t) {
  const col = look.coat;
  if (look.body === 'trench') {
    wpoly(c, [-24, top + 6, -10, top - 2, 10, top - 2, 26, top + 6, 32, hip + 10, 4, hip + 14, -30, hip + 10]); ink(c, col, 3);
    wpoly(c, [-10, top - 2, 0, top + 30, 10, top - 2]); ink(c, P.white, 2.5);
    if (look.tie) { wpoly(c, [-3, top + 2, 3, top + 2, 4, top + 24, 0, top + 30, -4, top + 24]); ink(c, P.ink2, 1.5); }
    wpoly(c, [-10, top - 2, -2, top + 36, -16, top + 14]); ink(c, col, 2.5);
    wpoly(c, [10, top - 2, 6, top + 36, 20, top + 14]); ink(c, col, 2.5);
    wrect(c, -30, (top + hip) / 2 + 8, 62, 9); ink(c, P.ink2, 2);
    if (!GHOST) { c.fillStyle = P.light; c.fillRect(8, (top + hip) / 2 + 9, 7, 7); }
    strokeLine(c, 6, top + 40, 4, hip + 12, 2, 'rgba(0,0,0,0.6)');
  } else if (look.body === 'suit' || look.body === 'thin') {
    const w = look.body === 'thin' ? 19 : 24;
    wpoly(c, [-w, top + 6, -8, top, 8, top, w, top + 6, w + 2, hip + 4, -w - 2, hip + 4]); ink(c, col, 3);
    wpoly(c, [-8, top, 0, top + 34, 8, top]); ink(c, P.white, 2.5);
    if (look.bowtie) { wpoly(c, [-9, top + 3, 0, top + 7, 9, top + 3, 9, top + 13, 0, top + 9, -9, top + 13]); ink(c, P.ink, 1.5); }
    else if (!look.faceless) { wpoly(c, [-3, top + 4, 3, top + 4, 4, top + 26, 0, top + 32, -4, top + 26]); ink(c, P.ink2, 1.5); }
    wrect(c, -w - 2, hip - 2, 2 * w + 4, 8); ink(c, P.ink2, 2);
    if (look.sash) { wpoly(c, [-w, top + 8, -w + 10, top + 4, w + 2, hip - 4, w - 8, hip + 2]); ink(c, P.pink, 2); }
  } else if (look.body === 'round') {
    wellipse(c, 0, (top + hip) / 2 + 6, 34, (hip - top) / 2 + 10, 16); ink(c, col, 3);
    if (look.apron) { wpoly(c, [-18, top + 26, 18, top + 26, 24, hip + 12, -24, hip + 12]); ink(c, P.white, 2.5); }
    else { wpoly(c, [-8, top + 2, 0, top + 26, 8, top + 2]); ink(c, P.white, 2); }
    if (look.sash) { wpoly(c, [-26, top + 10, -18, top + 2, 32, hip - 2, 22, hip + 8]); ink(c, P.pink, 2); }
    for (let i = 0; i < 3; i++) { wellipse(c, 4, top + 40 + i * 16, 2.5, 2.5, 6); ink(c, P.ink, 0); c.fillStyle = GHOST ? P.pink : P.ink; c.fill(); }
  } else if (look.body === 'dress') {
    wpoly(c, [-17, top + 4, 17, top + 4, 21, top + 40, 40, hip + 30, 2, hip + 36, -38, hip + 30, -21, top + 40]); ink(c, col, 3);
    wpoly(c, [-20, top + 40, 20, top + 40, 21, top + 47, -21, top + 47]); ink(c, P.ink2, 1.5);
    wpoly(c, [-8, top + 4, 0, top + 16, 8, top + 4]); ink(c, P.white, 2);
    if (look.shawl) { wpoly(c, [-24, top + 2, 24, top + 2, 20, top + 30, 0, top + 46, -20, top + 30]); ink(c, P.mid2, 2.5); for (let i = -2; i <= 2; i++) strokeLine(c, i * 8, top + 30 + (2 - Math.abs(i)) * 6, i * 8 + 1, top + 40 + (2 - Math.abs(i)) * 6, 1.5); }
    if (look.purse) { wrect(c, -36, hip - 18, 16, 13); ink(c, P.ink2, 2); }
  } else if (look.body === 'coat') {
    wpoly(c, [-20, top + 6, -8, top, 8, top, 20, top + 6, 26, hip + 14, -26, hip + 14]); ink(c, col, 3);
    strokeLine(c, 0, top + 6, 0, hip + 12, 2);
    for (let i = 0; i < 3; i++) { c.beginPath(); c.arc(jx(5, top + 18 + i * 18), top + 18 + i * 18, 2.5, 0, 7); c.fillStyle = GHOST ? P.pink : P.ink; c.fill(); }
  }
  if (look.scarf) { wpoly(c, [-16, top - 2, 16, top - 2, 14, top + 8, -14, top + 8]); ink(c, P.paper, 2.5); wpoly(c, [8, top + 6, 16, top + 6, 22, top + 40, 12, top + 40]); ink(c, P.paper, 2.5); }
  if (look.books) {
    wrect(c, 4, top + 34, 30, 10); ink(c, P.ink2, 2); wrect(c, 6, top + 25, 26, 9); ink(c, P.mid, 2); wrect(c, 2, top + 44, 32, 9); ink(c, P.light, 2);
  }
}

function head(c, look, st, hx, hy, R, t) {
  const blink = (fr(t * 0.23 + (st.seed || 0) * 0.37) < 0.03);
  // hair behind
  if (look.hair === 'bob') { wellipse(c, hx - 4, hy + 2, R + 6, R + 4, 14); ink(c, GHOST ? 1 : (look.hairC || P.ink), 2.5); }
  if (look.hair === 'pony') { wellipse(c, hx - R - 4, hy + 8, 9, 20, 10, 0.4); ink(c, P.ink, 2); }
  if (look.hair === 'bun') { wellipse(c, hx - 8, hy - R + 2, 12, 10, 10); ink(c, look.hairC || P.ink, 2.5); }
  // neck + head
  if (look.faceless) {
    wellipse(c, hx, hy, R - 1, R + 2, 16); ink(c, GHOST ? 1 : '#f0c6d3', 3);
    if (!GHOST) { c.fillStyle = 'rgba(201,80,122,0.25)'; for (let i = 0; i < 5; i++) { c.beginPath(); c.ellipse(hx - 10 + i * 5, hy - 4 + (i % 2) * 8, 8, 3, 0.4, 0, 7); c.fill(); }
      c.fillStyle = 'rgba(79,240,255,0.75)'; for (let i = 0; i < 9; i++) c.fillRect(hx - 12 + i * 3, hy + 2, (i * 7) % 3 === 0 ? 2 : 1, 12); }
  } else {
    wellipse(c, hx - R + 4, hy + 4, 7, 9, 8); ink(c, P.paper, 2.5);                 // ear
    wellipse(c, hx, hy, R, R * (look.nose === 'long' ? 1.08 : 1), 16); ink(c, P.paper, 3);
    if (look.hair === 'bob' || look.hair === 'slick' || look.hair === 'neat' || look.hair === 'pony') {
      const hc = look.hair === 'slick' ? P.ink : (look.hairC || P.ink);
      wpoly(c, [hx - R - 2, hy - 2, hx - R + 2, hy - R + 4, hx, hy - R - 6, hx + R - 2, hy - R + 4, hx + R - 4, hy - 10, hx + 6, hy - R + 6, hx - 10, hy - 14]); ink(c, hc, 2.5);
      if (look.hair === 'slick' && !GHOST) { c.strokeStyle = 'rgba(255,255,255,0.5)'; c.lineWidth = 2; c.beginPath(); c.arc(hx, hy - 6, R - 6, 3.8, 5.2); c.stroke(); }
    }
    if (look.hair === 'bald' && !GHOST) { c.strokeStyle = 'rgba(255,255,255,0.6)'; c.lineWidth = 3; c.beginPath(); c.arc(hx - 4, hy - 4, R - 8, 3.7, 4.6); c.stroke(); }
    // eyes
    const ex = hx + 8, ey = hy - 4;
    for (const dx of [0, 13]) {
      if (blink || st.closed) { strokeLine(c, ex + dx - 4, ey + 1, ex + dx + 4, ey + 1, 2.5); continue; }
      if (look.eyes === 'dot') { wellipse(c, ex + dx, ey, 3, 4, 6); ink(c, P.ink, 0); c.fillStyle = GHOST ? P.pink : P.ink; c.fill(); }
      else {
        wellipse(c, ex + dx, ey, 4.5, 8, 8); ink(c, P.ink, 0); c.fillStyle = GHOST ? P.pink : P.ink; c.fill();
        if (!GHOST) { c.fillStyle = P.paper; c.beginPath(); c.moveTo(ex + dx, ey - 1); c.lineTo(ex + dx + 4, ey - 7); c.lineTo(ex + dx + 5, ey - 2); c.fill(); }
        if (look.eyes === 'lash') { strokeLine(c, ex + dx + 2, ey - 7, ex + dx + 6, ey - 11, 2); }
      }
    }
    if (look.brows === 'low') { strokeLine(c, ex - 5, ey - 13, ex + 4, ey - 10, 3.5); strokeLine(c, ex + 9, ey - 11, ex + 18, ey - 13, 3.5); }
    if (look.brows === 'arch') { strokeLine(c, ex - 4, ey - 12, ex + 4, ey - 15, 2.5); strokeLine(c, ex + 9, ey - 15, ex + 17, ey - 12, 2.5); }
    if (look.glasses) { wellipse(c, ex, ey, 8, 8, 10); ink(c, null, 2); wellipse(c, ex + 13, ey, 8, 8, 10); ink(c, null, 2); }
    if (look.monocle) { wellipse(c, ex + 13, ey, 9, 9, 10); ink(c, null, 2.5); strokeLine(c, ex + 13, ey + 9, ex + 10, ey + 30, 1); }
    // nose
    if (look.nose === 'bulb') { wellipse(c, hx + R - 2, hy + 6, 7, 6, 8); ink(c, P.paper, 2.5); }
    else if (look.nose === 'long') { wpoly(c, [hx + R - 6, hy - 2, hx + R + 12, hy + 8, hx + R - 4, hy + 10]); ink(c, P.paper, 2.5); }
    else { strokeLine(c, hx + R - 4, hy + 2, hx + R + 1, hy + 7, 2.5); }
    // mustache
    if (look.mustache) { wellipse(c, hx + R - 8, hy + 14, 10, 4, 8); ink(c, P.ink, 1); }
    // mouth
    const mx = hx + 12, my = hy + 17;
    if (st.talk && fr(t * 7.3) > 0.35) { wellipse(c, mx, my, 6, 4 + fr(t * 11) * 4, 8); ink(c, P.ink, 2); }
    else if (look.smile || look.lips) { c.beginPath(); c.moveTo(jx(mx - 7, my - 2), my - 2); c.quadraticCurveTo(mx, my + 6, jx(mx + 8, my - 3), my - 3); ink(c, null, look.lips ? 3.5 : 2.5); }
    else strokeLine(c, mx - 6, my, mx + 6, my - 1, 2.5);
    if (look.stubble && !GHOST) { c.fillStyle = 'rgba(0,0,0,0.45)'; for (let i = 0; i < 9; i++) { c.beginPath(); c.arc(hx + 2 + (i * 7) % 20, hy + 14 + (i * 5) % 10, 1, 0, 7); c.fill(); } }
  }
  // hats
  if (look.hat === 'fedora') {
    const by = hy - R + 10;
    wellipse(c, hx + 2, by, R + 16, 7, 12); ink(c, look.hatC || P.ink2, 3);
    wpoly(c, [hx - R + 4, by, hx - R + 8, by - 26, hx - 4, by - 30, hx + 4, by - 25, hx + R - 6, by - 30, hx + R - 2, by]); ink(c, look.hatC || P.ink2, 3);
    wrect(c, hx - R + 5, by - 9, 2 * R - 7, 7); ink(c, GHOST ? 1 : P.ink, 1.5);
  } else if (look.hat === 'cloche') {
    wpoly(c, [hx - R - 6, hy - 2, hx - R, hy - R - 4, hx, hy - R - 12, hx + R, hy - R - 4, hx + R + 6, hy - 6, hx + R - 4, hy - 10, hx - R + 6, hy - 10]); ink(c, look.hatC, 3);
    wellipse(c, hx + R - 8, hy - R, 6, 6, 8); ink(c, P.pink, 1.5);
  } else if (look.hat === 'top') {
    const by = hy - R + 8;
    wellipse(c, hx + 2, by, R + 10, 6, 12); ink(c, look.hatC, 3);
    wpoly(c, [hx - R + 6, by, hx - R + 4, by - 46, hx + R - 2, by - 46, hx + R - 4, by]); ink(c, look.hatC, 3);
    wrect(c, hx - R + 5, by - 12, 2 * R - 9, 7); ink(c, P.pink, 1.5);
  } else if (look.hat === 'beret') {
    wellipse(c, hx - 2, hy - R + 2, R + 4, 11, 12, -0.15); ink(c, look.hatC, 3);
  } else if (look.hat === 'visor') {
    wpoly(c, [hx - R + 2, hy - R + 12, hx + R + 18, hy - R + 18, hx + R + 14, hy - R + 24, hx - R + 4, hy - R + 20]); ink(c, GHOST ? 1 : 'rgba(79,240,255,0.55)', 2.5);
  } else if (look.hat === 'cap') {
    wellipse(c, hx, hy - R + 6, R + 2, 12, 12); ink(c, P.dark, 3);
    wpoly(c, [hx + 8, hy - R + 10, hx + R + 18, hy - R + 12, hx + R + 10, hy - R + 18, hx + 6, hy - R + 16]); ink(c, P.ink2, 2.5);
  }
}

/* ---------- the Rubber Man ---------- */
function drawRubber(c, st) {
  const S = st.scale || 1, t = st.t || 0, mv = st.moving, ph = st.walk || 0;
  c.save(); c.translate(st.x, st.y); c.scale((st.face || 1) * S, S);
  c.lineJoin = 'round'; c.lineCap = 'round';
  if (!GHOST && !st.noShadow) { c.fillStyle = 'rgba(0,0,0,0.35)'; c.beginPath(); c.ellipse(0, 2, 40, 8, 0, 0, 7); c.fill(); }
  const sway = Math.sin(t * 1.2) * 3, hip = -130 + (mv ? -Math.abs(Math.sin(ph)) * 4 : 0), top = hip - 120;
  for (const side of [-1, 1]) {
    const sw = mv ? Math.sin(ph + (side > 0 ? 0 : Math.PI)) : 0, lift = mv ? Math.max(0, Math.cos(ph + (side > 0 ? 0 : Math.PI))) * 10 : 0;
    const fx = side * 10 + sw * 30;
    wsmooth(c, [side * 8, hip + 6, side * 8 + sw * 10 + 8, hip / 2, fx, -lift - 6], false); ink(c, null, 7, P.ink);
    wellipse(c, fx + 10, -lift - 5, 17, 6, 10); ink(c, P.ink, 2);
  }
  // long arm behind
  const armL = (side) => {
    const sh = top + 16, hx = side * 14 + (mv ? Math.sin(ph + (side > 0 ? Math.PI : 0)) * 24 : Math.sin(t + side) * 4) + (st.reach && side > 0 ? 80 : 0), hy = (st.reach && side > 0) ? top + 10 : hip + 40;
    wsmooth(c, [side * 18, sh, side * 26 + (hx - side * 18) * 0.4, (sh + hy) / 2 + 20, hx, hy], false); ink(c, null, 7, P.ink);
    // grey-tipped glove, long fingers
    wellipse(c, hx, hy, 11, 13, 10); ink(c, GHOST ? 1 : '#d8d2c6', 2.5);
    if (!GHOST) { c.fillStyle = 'rgba(60,55,50,0.55)'; c.beginPath(); c.ellipse(hx, hy + 8, 10, 6, 0, 0, 7); c.fill(); }
    for (let i = -1; i <= 1; i++) { wline(c, hx + i * 5, hy + 8, hx + i * 6, hy + 26 + Math.abs(i) * -3); ink(c, null, 4, P.ink); }
  };
  armL(-1);
  // suit: long and thin, pinstripes
  wpoly(c, [-22, top + 8, -6, top, 6, top, 22, top + 8, 20, hip + 8, -20, hip + 8]); ink(c, '#1d1916', 3);
  if (!GHOST) { c.strokeStyle = 'rgba(255,255,255,0.07)'; c.lineWidth = 1; for (let x = -16; x <= 16; x += 6) { c.beginPath(); c.moveTo(x, top + 10); c.lineTo(x, hip + 6); c.stroke(); } }
  wpoly(c, [-6, top, 0, top + 30, 6, top]); ink(c, P.white, 2);
  wpoly(c, [-3, top + 3, 3, top + 3, 3, top + 22, 0, top + 27, -3, top + 22]); ink(c, P.pink, 1.2);
  // head: a worn block of pink rubber
  const hb = top - 4, hh = 82, hw = 62;
  c.save(); c.translate(sway * 0.3, 0);
  wpoly(c, [-hw / 2, hb, -hw / 2 - 2, hb - hh + 16, -hw / 2 + 10, hb - hh + 2, hw / 2 - 4, hb - hh - 10, hw / 2 + 2, hb - hh + 6, hw / 2, hb]);
  ink(c, GHOST ? 1 : P.pink, 3.5);
  if (!GHOST) {
    // worn top shading + crumbs + label band
    c.fillStyle = 'rgba(255,255,255,0.25)'; c.beginPath(); c.moveTo(-hw / 2 + 4, hb - hh + 18); c.lineTo(-hw / 2 + 12, hb - hh + 6); c.lineTo(hw / 2 - 6, hb - hh - 4); c.lineTo(hw / 2 - 8, hb - hh + 6); c.closePath(); c.fill();
    c.fillStyle = 'rgba(160,40,80,0.35)'; c.fillRect(-hw / 2 + 2, hb - 22, hw - 4, 12);
    textC(c, 'TIDY', -8, hb - 16, 9, 'rgba(255,230,240,0.8)', 'Limelight');
    c.fillStyle = 'rgba(40,10,25,0.7)'; for (let i = 0; i < 8; i++) c.fillRect(8 + i * 2.6, hb - 21, (i % 3 ? 1 : 1.8), 10);
  }
  // faces pressed into the rubber
  if (st.faces && !GHOST) {
    for (let i = 0; i < 7; i++) {
      const a = t * 0.6 + i * 0.9, fx = Math.sin(a) * 20, fy = hb - 44 + Math.cos(a * 1.3) * 18;
      c.strokeStyle = 'rgba(120,20,60,0.55)'; c.lineWidth = 1.5; c.beginPath(); c.ellipse(fx, fy, 7, 9, 0, 0, 7); c.stroke();
      c.fillStyle = 'rgba(120,20,60,0.6)'; c.fillRect(fx - 3, fy - 2, 1.6, 2); c.fillRect(fx + 2, fy - 2, 1.6, 2); c.fillRect(fx - 2, fy + 4, 4, 1.2);
    }
  }
  // eyes: hollow, no pupils
  const glow = st.glow || 0;
  for (const dx of [-12, 12]) {
    if (glow > 0 && !GHOST) { const g = c.createRadialGradient(dx, hb - 50, 2, dx, hb - 50, 26 + glow * 20); g.addColorStop(0, 'rgba(255,170,205,' + (0.9 * glow) + ')'); g.addColorStop(1, 'rgba(255,120,170,0)'); c.fillStyle = g; c.beginPath(); c.arc(dx, hb - 50, 46, 0, 7); c.fill(); }
    wellipse(c, dx, hb - 50, 8, 11, 10); ink(c, GHOST ? 1 : (glow > 0.3 ? '#fff0f6' : P.white), 2.5);
  }
  // mouth: a slit that opens when he talks
  if (st.talk) { const o = 2 + fr(t * 6.1) * 5; wellipse(c, 0, hb - 24, 13, o, 10); ink(c, P.ink, 1.5); }
  else strokeLine(c, -10, hb - 25, 10, hb - 26, 2);
  // bowler hat (off when he shows the faces)
  const hy = hb - hh - 2;
  c.save(); if (st.faces) { c.translate(-60, hy + 40); c.rotate(-0.5); } else { c.translate(6, hy); c.rotate(0.12); }
  wellipse(c, 0, 0, 26, 5, 10); ink(c, '#1d1916', 2.5);
  wsmooth(c, [-17, 0, -16, -16, 0, -24, 16, -16, 17, 0]); ink(c, '#1d1916', 2.5);
  c.restore();
  c.restore();
  armL(1);
  c.restore();
}

/* ---------- actors by id ---------- */
function drawActor(c, id, st) {
  if (id === 'rubber') return drawRubber(c, st);
  const look = LOOKS[id] || LOOKS.man;
  drawChar(c, look, st);
}

/* ---------- ghosts: erased things, as pink sketches ---------- */
function drawGhost(c, g, t, alpha) {
  if (alpha <= 0) return;
  c.save(); c.globalAlpha = alpha; GHOST = true;
  const st = { x: g.x, y: g.y, face: g.face || 1, t, seed: g.x * 0.01 };
  if (g.kind === 'man') drawChar(c, Object.assign({}, LOOKS.man, { hat: g.hat === 'none' ? null : (g.hat || 'fedora'), glasses: g.glasses }), st);
  else if (g.kind === 'woman') drawChar(c, Object.assign({}, LOOKS.woman, { glasses: g.glasses }), st);
  else if (g.kind === 'kids') { drawChar(c, LOOKS.kid, Object.assign({}, st, { x: g.x - 22 })); drawChar(c, Object.assign({}, LOOKS.kid, { hair: 'pony' }), Object.assign({}, st, { x: g.x + 24, face: -1, seed: 3 })); }
  else if (g.kind === 'bust') { c.save(); c.beginPath(); c.rect(g.x - 50, g.y - 90, 100, 90); c.clip(); drawChar(c, LOOKS.man, Object.assign({}, st, { y: g.y + 110 })); c.restore(); }
  else if (g.kind === 'print') drawChar(c, LOOKS.man, Object.assign({}, st, { scale: 0.42 }));
  else if (g.kind === 'badge') { wpoly(c, [g.x, g.y - 22, g.x + 18, g.y - 12, g.x + 14, g.y + 12, g.x, g.y + 22, g.x - 14, g.y + 12, g.x - 18, g.y - 12]); ink(c, 1, 3); wellipse(c, g.x, g.y, 7, 7, 8); ink(c, null, 2); }
  else if (g.kind === 'cello') {
    drawChar(c, LOOKS.woman, Object.assign({}, st, { x: g.x - 30 }));
    wsmooth(c, [g.x + 10, g.y - 10, g.x + 34, g.y - 30, g.x + 26, g.y - 70, g.x + 36, g.y - 100, g.x + 20, g.y - 120, g.x + 4, g.y - 100, g.x + 14, g.y - 70, g.x + 4, g.y - 30]); ink(c, 1, 3);
    strokeLine(c, g.x + 20, g.y - 118, g.x + 22, g.y - 170, 3);
  } else if (g.kind === 'typist') {
    drawChar(c, LOOKS.woman, Object.assign({}, st, { x: g.x - 26, pose: 'stamp' }));
    wrect(c, g.x + 4, g.y - 110, 56, 26); ink(c, 1, 3); wrect(c, g.x + 10, g.y - 132, 44, 22); ink(c, null, 2);
  }
  GHOST = false; c.restore();
}
/* a little pink smudge where something was rubbed out (visible without the lens) */
function drawSmudge(c, x, y, t, k = 1) {
  c.save(); c.globalAlpha = (0.35 + Math.sin(t * 2 + x) * 0.15) * k;
  c.fillStyle = P.pink;
  for (let i = 0; i < 4; i++) { c.beginPath(); c.ellipse(x - 14 + i * 9, y + (i % 2) * 5, 13, 4, -0.35, 0, 7); c.fill(); }
  c.globalAlpha *= 0.6; c.fillStyle = P.pinkD; c.beginPath(); c.arc(x + 20, y + 10, 2, 0, 7); c.arc(x + 25, y + 4, 1.5, 0, 7); c.fill();
  c.restore();
}

/* =====================================================================
   PROPS (used by the scenes)
   ===================================================================== */
function floorBoards(c, x0, x1, y, h, col = '#3d342c') {
  c.fillStyle = col; c.fillRect(x0, y, x1 - x0, h);
  c.strokeStyle = 'rgba(0,0,0,0.5)'; c.lineWidth = 2;
  for (let i = 0; i < 5; i++) { const yy = y + 8 + i * i * 4.5; c.beginPath(); c.moveTo(x0, yy); c.lineTo(x1, yy); c.stroke(); }
  for (let x = x0; x < x1; x += 90) { c.beginPath(); c.moveTo(x, y); c.lineTo(x - 30, y + h); c.stroke(); }
  strokeLine(c, x0, y, x1, y, 4);
}
function cobbles(c, x0, x1, y, h, wet = 1) {
  c.fillStyle = '#2a2520'; c.fillRect(x0, y, x1 - x0, h);
  const r = rng(x0 + 7);
  for (let row = 0; row < 6; row++) {
    const yy = y + 6 + row * row * 2.2 + row * 6, hh = 4 + row * 2;
    for (let x = x0 + (row % 2) * 10; x < x1; x += 18 + row * 5) {
      c.fillStyle = r() < 0.5 ? '#3a332c' : '#332d27';
      c.beginPath(); c.ellipse(x, yy, 8 + row * 2, hh * 0.5, 0, 0, 7); c.fill();
    }
  }
  if (wet) { c.fillStyle = 'rgba(200,190,170,0.06)'; for (let i = 0; i < 18; i++) { c.beginPath(); c.ellipse(x0 + r() * (x1 - x0), y + 14 + r() * (h - 20), 30 + r() * 60, 4 + r() * 4, 0, 0, 7); c.fill(); } }
  strokeLine(c, x0, y, x1, y, 3);
}
function wallpaper(c, x0, x1, y0, y1, col, stripe) {
  c.fillStyle = col; c.fillRect(x0, y0, x1 - x0, y1 - y0);
  c.fillStyle = stripe;
  for (let x = x0; x < x1; x += 34) c.fillRect(x, y0, 12, y1 - y0);
  c.fillStyle = 'rgba(0,0,0,0.15)';
  for (let x = x0 + 17; x < x1; x += 68) for (let y = y0 + 20; y < y1; y += 60) { c.beginPath(); c.arc(x, y, 4, 0, 7); c.fill(); }
}
function wainscot(c, x0, x1, y, ground, col = '#2f2924') {
  c.fillStyle = col; c.fillRect(x0, y, x1 - x0, ground - y);
  strokeLine(c, x0, y, x1, y, 4);
  for (let x = x0 + 20; x < x1 - 40; x += 110) { wrect(c, x, y + 14, 90, ground - y - 26); ink(c, null, 2, 'rgba(0,0,0,0.6)'); }
}
function doorDraw(c, x, ground, w, h, opts = {}) {
  const y = ground - h;
  wrect(c, x - 6, y - 6, w + 12, h + 6); ink(c, opts.frame || P.ink2, 3);
  wrect(c, x, y, w, h); ink(c, opts.col || '#4a3f35', 3);
  if (opts.glass) {
    wrect(c, x + 10, y + 12, w - 20, h * 0.42); ink(c, opts.glassCol || 'rgba(220,210,190,0.55)', 2.5);
    if (opts.text) { textC(c, opts.text, x + w / 2, y + 12 + h * 0.15, 13, P.ink2, 'Special Elite'); if (opts.text2) textC(c, opts.text2, x + w / 2, y + 12 + h * 0.27, 9, P.ink2, 'Special Elite'); }
  } else {
    wrect(c, x + 10, y + 12, w - 20, h * 0.38); ink(c, null, 2, 'rgba(0,0,0,0.6)');
  }
  wrect(c, x + 10, y + h * 0.55, w - 20, h * 0.38); ink(c, null, 2, 'rgba(0,0,0,0.6)');
  wellipse(c, x + w - 14, y + h * 0.52, 5, 5, 8); ink(c, P.brass, 2);
  if (opts.plate !== undefined) { wrect(c, x + w / 2 - 22, y - 30, 44, 14); ink(c, P.brass, 2); if (opts.plate) textC(c, opts.plate, x + w / 2, y - 23, 8, P.ink, 'Special Elite'); }
}
function windowDraw(c, x, y, w, h, opts = {}) {
  wrect(c, x - 8, y - 8, w + 16, h + 16); ink(c, opts.frame || '#2a241f', 3);
  wrect(c, x, y, w, h); ink(c, opts.lit ? '#d9cba5' : (opts.glass || '#1a1714'), 3);
  if (opts.lit && !opts.noShade) { c.fillStyle = 'rgba(80,60,30,0.25)'; c.fillRect(x, y + h * 0.6, w, h * 0.4); }
  strokeLine(c, x + w / 2, y, x + w / 2, y + h, 4, opts.frame || '#2a241f');
  strokeLine(c, x, y + h / 2, x + w, y + h / 2, 4, opts.frame || '#2a241f');
  if (opts.sill) { wrect(c, x - 14, y + h + 6, w + 28, 9); ink(c, P.mid, 2.5); }
}
function streetLamp(c, x, ground, h = 260) {
  wrect(c, x - 9, ground - 18, 18, 18); ink(c, P.ink2, 2.5);
  wline(c, x, ground - 16, x, ground - h); ink(c, null, 8, P.ink);
  wsmooth(c, [x, ground - h, x + 6, ground - h - 26, x + 28, ground - h - 30, x + 42, ground - h - 18], false); ink(c, null, 6, P.ink);
  wpoly(c, [x + 30, ground - h - 18, x + 54, ground - h - 18, x + 50, ground - h + 8, x + 34, ground - h + 8]); ink(c, '#f3e7c3', 3);
  wpoly(c, [x + 26, ground - h - 18, x + 42, ground - h - 32, x + 58, ground - h - 18]); ink(c, P.ink, 2);
}
function posterDraw(c, x, y, w, h, kind, blank) {
  wrect(c, x, y, w, h); ink(c, P.paper, 3);
  if (blank) { drawSmudge(c, x + w / 2, y + h / 2, 0, 0.8); return; }
  if (kind === 'rubby') {
    textC(c, 'RUBBY SAYS:', x + w / 2, y + 16, 12);
    c.save(); c.translate(x + w / 2, y + h * 0.52);
    wpoly(c, [-20, 26, -22, -18, -10, -30, 20, -36, 22, -20, 20, 26]); ink(c, P.pink, 3);
    wellipse(c, -8, -8, 4, 6, 8); ink(c, P.ink, 0); c.fillStyle = P.ink; c.fill();
    strokeLine(c, 5, -8, 13, -10, 2.5);
    c.beginPath(); c.moveTo(-12, 8); c.quadraticCurveTo(0, 18, 14, 6); ink(c, null, 2.5);
    wpoly(c, [-10, 30, 0, 26, 10, 30, 10, 38, 0, 34, -10, 38]); ink(c, P.ink, 1);
    c.restore();
    textC(c, 'A CLEAN PAGE', x + w / 2, y + h - 28, 11); textC(c, 'IS A HAPPY PAGE!', x + w / 2, y + h - 14, 11);
  } else if (kind === 'report') {
    textC(c, 'SEEN A', x + w / 2, y + 22, 14); textC(c, 'SMUDGE?', x + w / 2, y + 44, 20, P.pinkD);
    c.save(); c.translate(x + w / 2, y + h / 2 + 12); c.fillStyle = P.ink; c.beginPath(); c.ellipse(0, 0, 18, 22, 0, 0, 7); c.fill(); c.fillStyle = P.paper; c.beginPath(); c.ellipse(4, -4, 6, 8, 0, 0, 7); c.fill(); c.restore();
    textC(c, 'REPORT IT TO YOUR', x + w / 2, y + h - 30, 9, P.ink, 'Special Elite'); textC(c, 'BLOCK WARDEN', x + w / 2, y + h - 16, 11);
  } else if (kind === 'voice') {
    textC(c, 'ONE CITY.', x + w / 2, y + 26, 18); textC(c, 'ONE VOICE.', x + w / 2, y + 50, 18);
    c.save(); c.translate(x + w / 2, y + h - 50); wrect(c, -26, -24, 52, 44); ink(c, P.ink2, 3); wellipse(c, 0, -4, 14, 14, 10); ink(c, P.mid2, 2); c.restore();
  } else if (kind === 'tidy') {
    textC(c, 'A TIDY CITY', x + w / 2, y + h * 0.35, 16); textC(c, 'IS A HAPPY CITY', x + w / 2, y + h * 0.62, 12);
  } else if (kind === 'fest') {
    textC(c, 'CLEAN PAGES', x + w / 2, y + 22, 13); textC(c, 'FESTIVAL', x + w / 2, y + 42, 18, P.pinkD);
    c.save(); c.translate(x + w / 2, y + h - 34); for (let i = -1; i <= 1; i++) { wpoly(c, [i * 14 - 6, 14, i * 14, -14 - (i === 0 ? 8 : 0), i * 14 + 6, 14]); ink(c, P.ink, 1); } c.restore();
  }
}
function deskDraw(c, x, ground, w, h = 90, col = '#4a3d32') {
  wrect(c, x, ground - h, w, 16); ink(c, col, 3);
  wrect(c, x + 8, ground - h + 16, w * 0.32, h - 20); ink(c, col, 3);
  for (let i = 0; i < 3; i++) { wrect(c, x + 14, ground - h + 24 + i * 22, w * 0.32 - 12, 16); ink(c, null, 2, 'rgba(0,0,0,0.6)'); c.fillStyle = P.brass; c.fillRect(x + 8 + w * 0.16 - 3, ground - h + 30 + i * 22, 7, 3); }
  wline(c, x + w - 14, ground - h + 16, x + w - 14, ground); ink(c, null, 7, P.ink);
}
function cabinetDraw(c, x, ground, w, h, drawers = 4, col = '#5a5045') {
  wrect(c, x, ground - h, w, h); ink(c, col, 3);
  const dh = (h - 12) / drawers;
  for (let i = 0; i < drawers; i++) {
    wrect(c, x + 6, ground - h + 6 + i * dh, w - 12, dh - 6); ink(c, null, 2.5, 'rgba(0,0,0,0.7)');
    wrect(c, x + w / 2 - 9, ground - h + 6 + i * dh + dh * 0.35, 18, 6); ink(c, P.brass, 1.5);
    wrect(c, x + w / 2 - 12, ground - h + 6 + i * dh + 8, 24, 10); ink(c, P.paper, 1);
  }
}
function curtainDraw(c, x, ground, w, h, col = '#5c2f36', t = 0, sway = 0) {
  const top = ground - h;
  wrect(c, x - 10, top - 10, w + 20, 10); ink(c, P.brassD, 2.5);
  const n = Math.max(3, Math.round(w / 22));
  for (let i = 0; i < n; i++) {
    const x0 = x + i * w / n, x1 = x + (i + 1) * w / n, s = Math.sin(t * 2 + i) * sway;
    wpoly(c, [x0, top, x1, top, x1 + s, ground - 4, x0 + s, ground]); ink(c, i % 2 ? col : shade(col, -18), 2.5);
  }
}
function shade(hex, d) {
  const n = parseInt(hex.slice(1), 16); const cl = v => Math.max(0, Math.min(255, v + d));
  return '#' + ((cl(n >> 16 & 255) << 16) | (cl(n >> 8 & 255) << 8) | cl(n & 255)).toString(16).padStart(6, '0');
}
function wardrobeDraw(c, x, ground, w = 110, h = 230, col = '#43382f') {
  wrect(c, x, ground - h, w, h); ink(c, col, 3.5);
  wrect(c, x - 6, ground - h - 12, w + 12, 14); ink(c, shade(col, -12), 3);
  strokeLine(c, x + w / 2, ground - h + 10, x + w / 2, ground - 12, 3);
  wrect(c, x + 10, ground - h + 16, w / 2 - 16, h - 40); ink(c, null, 2, 'rgba(0,0,0,0.6)');
  wrect(c, x + w / 2 + 6, ground - h + 16, w / 2 - 16, h - 40); ink(c, null, 2, 'rgba(0,0,0,0.6)');
  wellipse(c, x + w / 2 - 8, ground - h / 2, 4, 4, 6); ink(c, P.brass, 1.5); wellipse(c, x + w / 2 + 8, ground - h / 2, 4, 4, 6); ink(c, P.brass, 1.5);
}
function radioSet(c, x, y, s = 1, glow = 0.6) {
  c.save(); c.translate(x, y); c.scale(s, s);
  wsmooth(c, [-34, 30, -34, -14, -26, -32, 0, -38, 26, -32, 34, -14, 34, 30]); ink(c, '#2b241e', 3);
  wellipse(c, 0, -6, 18, 18, 12); ink(c, '#4b4239', 2.5);
  for (let i = -2; i <= 2; i++) strokeLine(c, -14, -6 + i * 6, 14, -6 + i * 6, 1.5, 'rgba(0,0,0,0.6)');
  wrect(c, -20, 16, 40, 8); ink(c, 'rgba(255,220,150,' + glow + ')', 2);
  for (const dx of [-24, 24]) { wellipse(c, dx, 20, 4, 4, 6); ink(c, P.light, 1.5); }
  c.restore();
}
function bookshelf(c, x, ground, w, h, empty = false, seed = 1) {
  wrect(c, x, ground - h, w, h); ink(c, '#3c3028', 3);
  const r = rng(seed), rows = Math.floor(h / 52);
  for (let i = 0; i < rows; i++) {
    const y = ground - h + 8 + i * 52;
    strokeLine(c, x + 4, y + 44, x + w - 4, y + 44, 3);
    if (empty) continue;
    for (let bx = x + 8; bx < x + w - 14;) { const bw = 6 + r() * 8, bh = 26 + r() * 14; c.fillStyle = ['#5a4e42', '#2e2620', '#8a7d6a', '#6b5e50'][r() * 4 | 0]; c.fillRect(bx, y + 44 - bh, bw, bh); c.strokeStyle = P.ink; c.lineWidth = 1.5; c.strokeRect(bx, y + 44 - bh, bw, bh); bx += bw + 1; }
  }
}
function bonfire(c, x, ground, t, s = 1) {
  c.save(); c.translate(x, ground); c.scale(s, s);
  // logs and books
  for (let i = -3; i <= 3; i++) { c.save(); c.rotate(i * 0.25); wrect(c, -8, -70, 16, 80); ink(c, '#2a2019', 2.5); c.restore(); }
  for (let i = 0; i < 9; i++) { const bx = -90 + i * 22, by = -16 - (i % 3) * 10; c.save(); c.translate(bx, by); c.rotate(Math.sin(i * 3) * 0.5); wrect(c, -12, -6, 24, 12); ink(c, i % 2 ? P.paper : P.mid2, 2); c.restore(); }
  // flames: three layers of boiling tongues
  const layers = [[120, 300, '#3b2d23'], [94, 250, '#e6d8b2'], [62, 190, '#fffaf0']];
  layers.forEach(([w, h, col], L) => {
    const p = [];
    const n = 9;
    for (let i = 0; i <= n; i++) {
      const u = i / n, xx = (u - 0.5) * 2 * w;
      const tip = i % 2 === 1;
      const yy = tip ? -h * (0.55 + 0.45 * Math.abs(Math.sin(t * (3 + L) + i * 1.7))) * (1 - Math.abs(u - 0.5) * 1.1) : -h * 0.18 * (1 - Math.abs(u - 0.5));
      p.push(xx + Math.sin(t * 4 + i) * 6, yy);
    }
    p.push(w * 0.9, -6, -w * 0.9, -6);
    wsmooth(c, p, true); ink(c, col, L === 0 ? 3 : 2);
  });
  c.restore();
}
function crowd(c, x0, x1, ground, t, seed = 2, dark = '#221d19', arms = 1, sc = 1) {
  const r = rng(seed);
  for (let x = x0; x < x1; x += (26 + r() * 20) * sc) {
    const h = (120 + r() * 50) * sc, b = Math.sin(t * 5 + x) * 3 * (r() < 0.6 ? 1 : 0), hatType = r() * 4 | 0;
    c.fillStyle = dark; c.strokeStyle = P.ink; c.lineWidth = 2;
    c.beginPath(); c.ellipse(x, ground - h * 0.4 + b, 20 * sc, h * 0.42, 0, 0, 7); c.fill();
    c.beginPath(); c.arc(x, ground - h * 0.85 + b, 15 * sc, 0, 7); c.fill();
    if (hatType === 0) { c.fillRect(x - 20, ground - h * 0.85 - 12 + b, 40, 4); c.fillRect(x - 12, ground - h * 0.85 - 26 + b, 24, 15); }
    if (hatType === 1) { c.beginPath(); c.ellipse(x, ground - h * 0.85 - 10 + b, 16, 8, 0, Math.PI, 0); c.fill(); }
    if (arms && r() < 0.35) { const up = Math.sin(t * 4 + x * 3) > 0; c.lineWidth = 6; c.beginPath(); c.moveTo(x + 12, ground - h * 0.65 + b); c.lineTo(x + 24, ground - h * (up ? 1.1 : 0.8) + b); c.stroke(); c.fillStyle = P.light; c.beginPath(); c.arc(x + 24, ground - h * (up ? 1.1 : 0.8) + b, 6, 0, 7); c.fill(); c.fillStyle = dark; }
  }
}
function bunting(c, x0, x1, y, t) {
  c.strokeStyle = P.ink; c.lineWidth = 2;
  c.beginPath(); for (let x = x0; x <= x1; x += 20) { const yy = y + Math.sin((x - x0) / (x1 - x0) * Math.PI) * 40; x === x0 ? c.moveTo(x, yy) : c.lineTo(x, yy); } c.stroke();
  for (let x = x0 + 20; x < x1; x += 46) {
    const yy = y + Math.sin((x - x0) / (x1 - x0) * Math.PI) * 40, s = Math.sin(t * 3 + x) * 3;
    wpoly(c, [x - 12, yy, x + 12, yy, x + s, yy + 26]); ink(c, (x / 46 | 0) % 2 ? P.paper : P.pink, 2);
  }
}
function phonograph(c, x, ground, t, spin) {
  wrect(c, x - 40, ground - 70, 80, 70); ink(c, '#4a3d32', 3);
  wrect(c, x - 34, ground - 84, 68, 14); ink(c, P.ink2, 2.5);
  wellipse(c, x, ground - 92, 30, 6, 12); ink(c, P.ink, 2);
  wsmooth(c, [x + 20, ground - 92, x + 26, ground - 130, x + 50, ground - 170, x + 84, ground - 196], false); ink(c, null, 5, P.brassD);
  wsmooth(c, [x + 60, ground - 220, x + 120, ground - 200, x + 110, ground - 150, x + 70, ground - 176], true); ink(c, P.brass, 3);
}
function typewriter(c, x, y) {
  wpoly(c, [x - 34, y, x + 34, y, x + 28, y - 26, x - 28, y - 26]); ink(c, P.ink2, 3);
  wrect(c, x - 26, y - 46, 52, 22); ink(c, P.paper, 2);
  wrect(c, x - 38, y - 30, 76, 6); ink(c, P.ink, 2);
}
function stampDesk(c, x, ground, white) {
  wrect(c, x - 80, ground - 96, 160, 14); ink(c, white ? '#ffffff' : '#4a3d32', 3);
  wrect(c, x - 74, ground - 82, 148, 82); ink(c, white ? '#f4f1ea' : '#3a2f27', 3);
  textC(c, 'APPROVED', x, ground - 42, 13, 'rgba(201,80,122,0.55)');
  for (let i = 0; i < 6; i++) { wrect(c, x - 64 + i * 2, ground - 102 - i * 4, 56, 4); ink(c, P.white, 1); }
  for (let i = 0; i < 4; i++) { wrect(c, x + 8 - i * 2, ground - 102 - i * 4, 52, 4); ink(c, P.white, 1); }
}

/* =====================================================================
   SCENES
   bg(c)        painted once into a canvas the width of the scene
   far(c)       optional far layer (parallax 0.35)
   dyn(c,t)     animated things behind the actors
   front(c,t)   things in front of the actors
   lights(t)    [{x,y,r,a,cone}] holes in the darkness
   ===================================================================== */
const SCENE_ART = {};

/* ---------- night sky + skyline for outdoor scenes ---------- */
function skyFar(c, w, h, seed, moonX) {
  const g = c.createLinearGradient(0, 0, 0, h); g.addColorStop(0, '#0f0d0c'); g.addColorStop(1, '#2a2621'); c.fillStyle = g; c.fillRect(0, 0, w, h);
  if (moonX != null) {
    c.fillStyle = 'rgba(240,230,205,0.9)'; c.beginPath(); c.arc(moonX, 90, 46, 0, 7); c.fill();
    c.fillStyle = 'rgba(200,190,165,0.6)'; c.beginPath(); c.arc(moonX - 12, 80, 9, 0, 7); c.arc(moonX + 14, 100, 6, 0, 7); c.fill();
    c.fillStyle = 'rgba(20,18,16,0.85)'; c.beginPath(); c.ellipse(moonX + 40, 100, 120, 16, 0, 0, 7); c.ellipse(moonX - 70, 76, 90, 12, 0, 0, 7); c.fill();
  }
  const r = rng(seed);
  for (let x = -20; x < w;) {
    const bw = 60 + r() * 110, bh = 150 + r() * 230;
    c.fillStyle = r() < 0.5 ? '#1b1815' : '#211d1a'; c.fillRect(x, h - bh, bw, bh);
    if (r() < 0.3) { c.fillRect(x + bw * 0.3, h - bh - 40, bw * 0.4, 40); c.fillRect(x + bw * 0.48, h - bh - 70, 4, 30); }
    for (let wy = h - bh + 16; wy < h - 30; wy += 26) for (let wx = x + 10; wx < x + bw - 12; wx += 20) if (r() < 0.16) { c.fillStyle = r() < 0.15 ? 'rgba(243,143,179,0.5)' : 'rgba(230,215,170,0.55)'; c.fillRect(wx, wy, 8, 12); }
    x += bw + 4;
  }
}

function facade(c, x, w, top, ground, o = {}) {
  wrect(c, x, top, w, ground - top); ink(c, o.col || '#3d362f', 3);
  // bricks
  c.strokeStyle = 'rgba(0,0,0,0.22)'; c.lineWidth = 1.5; const r = rng(x);
  for (let y = top + 14; y < ground - 10; y += 16) for (let bx = x + (y / 16 % 2) * 14; bx < x + w - 20; bx += 28) if (r() < 0.25) c.strokeRect(bx, y, 24, 10);
  wrect(c, x - 8, top - 14, w + 16, 16); ink(c, shade(o.col || '#3d362f', -14), 3);
  if (o.windows !== false) {
    const rows = o.rows || 2, cols = o.cols || Math.max(1, Math.floor(w / 120));
    for (let i = 0; i < rows; i++) for (let j = 0; j < cols; j++) {
      const ww = 52, wh = 70, wx = x + (j + 0.5) * w / cols - ww / 2, wy = top + 34 + i * 110;
      if (wy + wh > ground - 150) continue;
      windowDraw(c, wx, wy, ww, wh, { lit: r() < (o.lit || 0.3), sill: 1 });
    }
  }
}

SCENE_ART.office = {
  dark: 0.5,
  bg(c, W, H, L) {
    wallpaper(c, 0, W, 0, 470, '#3b352f', '#35302a');
    wainscot(c, 0, W, 330, 470);
    // window with the Ministry sign across the street
    const wx = 320, wy = 80, ww = 200, wh = 200;
    wrect(c, wx - 12, wy - 12, ww + 24, wh + 24); ink(c, '#2a241f', 3);
    c.fillStyle = '#121010'; c.fillRect(wx, wy, ww, wh);
    c.fillStyle = '#1e1b18'; c.fillRect(wx, wy + 90, 70, 110); c.fillRect(wx + 120, wy + 60, 80, 140);
    wrect(c, wx - 20, wy + wh + 8, ww + 40, 10); ink(c, P.mid, 2.5);
    // desk, chair, lamp, phone
    deskDraw(c, 600, 470, 210, 92);
    wellipse(c, 560, 380, 16, 16, 8); ink(c, '#2a2320', 3);    // the client chair back
    wpoly(c, [520, 470, 525, 400, 600, 400, 596, 470]); ink(c, '#4a3d32', 3);
    wpoly(c, [528, 400, 534, 340, 592, 340, 596, 400]); ink(c, '#3b2f27', 3);
    // coat rack
    wline(c, 230, 470, 230, 190); ink(c, null, 7, P.ink);
    wellipse(c, 230, 470, 40, 6, 10); ink(c, P.ink2, 2);
    // filing cabinet + radio on it
    cabinetDraw(c, 920, 470, 100, 170, 4);
    // door
    doorDraw(c, 1015, 470, 100, 230, { glass: 1 });
    c.save(); c.translate(1065, 0); c.scale(-1, 1); textC(c, 'QUILL', 0, 282, 17, 'rgba(30,25,20,0.8)'); textC(c, 'PRIVATE', 0, 302, 9, 'rgba(30,25,20,0.8)', 'Special Elite'); textC(c, 'INVESTIGATIONS', 0, 314, 9, 'rgba(30,25,20,0.8)', 'Special Elite'); c.restore();
    // framed pictures
    wrect(c, 140, 120, 60, 76); ink(c, P.ink2, 3); wrect(c, 148, 128, 44, 60); ink(c, P.mid2, 2);
    wrect(c, 740, 120, 110, 70); ink(c, P.ink2, 3); textC(c, 'LICENSED', 795, 145, 12, P.light); textC(c, 'INVESTIGATOR', 795, 165, 10, P.light, 'Special Elite');
    floorBoards(c, 0, W, 470, 70);
    // rug
    wellipse(c, 600, 500, 220, 26, 16); ink(c, '#4a2a2e', 3);
  },
  dyn(c, t) {
    // neon sign outside, rain on glass
    const on = fr(t * 0.37) > 0.06 || fr(t * 9) > 0.5;
    c.save(); c.beginPath(); c.rect(320, 80, 200, 200); c.clip();
    c.fillStyle = on ? 'rgba(243,143,179,0.9)' : 'rgba(120,60,80,0.6)';
    c.font = '17px Limelight, serif'; c.textAlign = 'center'; c.fillText('A TIDY CITY', 420, 130); c.fillText('IS A HAPPY CITY', 420, 152);
    if (on) { c.fillStyle = 'rgba(243,143,179,0.12)'; c.fillRect(320, 100, 200, 70); }
    c.fillStyle = 'rgba(200,200,210,0.35)';
    for (let i = 0; i < 26; i++) { const x = 320 + fr(i * 0.618) * 200, y = 80 + fr(i * 0.37 + t * (0.1 + fr(i * 0.13) * 0.3)) * 210; c.fillRect(x, y, 1.5, 6 + fr(i * 0.7) * 8); }
    c.restore();
    // venetian blinds
    for (let i = 0; i < 11; i++) { wrect(c, 316, 84 + i * 17, 208, 6); ink(c, 'rgba(60,52,45,0.85)', 1.5); }
    strokeLine(c, 420, 70, 420, 280, 1.5);
    // desk lamp + phone + photo
    wpoly(c, [690, 378, 700, 330, 716, 330, 726, 378]); ink(c, P.ink2, 2.5);
    wpoly(c, [676, 336, 740, 336, 728, 312, 688, 312]); ink(c, '#4d6a50', 3);
    wellipse(c, 640, 372, 22, 6, 8); ink(c, P.ink, 2); wrect(c, 628, 352, 22, 16); ink(c, P.ink, 2);
    if (F.rosa_in) { c.save(); c.translate(760, 370); c.rotate(-0.12); wrect(c, -20, -14, 40, 28); ink(c, P.paper, 2); c.fillStyle = P.mid; c.fillRect(-16, -10, 14, 20); c.fillStyle = P.pink; c.fillRect(2, -10, 12, 20); c.restore(); }
    // radio
    radioSet(c, 960, 272, 0.95, 0.5 + Math.sin(t * 3) * 0.1);
    // ceiling fan shadow sweeping
    const a = t * 2.2; c.save(); c.globalAlpha = 0.12; c.fillStyle = '#000'; c.translate(600, 40);
    for (let i = 0; i < 4; i++) { c.rotate(Math.PI / 2); c.beginPath(); c.ellipse(Math.cos(a) * 0 + 90, 0, 90, 10, 0, 0, 7); c.fill(); } c.restore();
    // coat on rack
    if (!F.has_lens) { wpoly(c, [214, 196, 246, 196, 262, 340, 200, 340]); ink(c, LOOKS.jack.coat, 3); wellipse(c, 230, 186, 34, 7, 10); ink(c, LOOKS.jack.hatC, 3); wpoly(c, [208, 186, 212, 162, 252, 162, 254, 186]); ink(c, LOOKS.jack.hatC, 3); }
    else { strokeLine(c, 214, 200, 246, 200, 4); }
  },
  front(c, t) {},
  lights(t) {
    const fl = 1 - (fr(t * 0.37) < 0.06 ? 0.3 : 0);
    return [{ x: 708, y: 330, r: 260, a: 0.95 }, { x: 420, y: 180, r: 170 * fl, a: 0.7, pink: 1 }, { x: 420, y: 470, r: 180, a: 0.45, blinds: 1 }];
  },
};
SCENE_ART.office_white = {
  dark: 0,
  bg(c, W) {
    c.fillStyle = '#f2efe8'; c.fillRect(0, 0, W, 540);
    c.strokeStyle = 'rgba(0,0,0,0.12)'; c.lineWidth = 1; for (let y = 470; y < 540; y += 12) { c.beginPath(); c.moveTo(0, y); c.lineTo(W, y); c.stroke(); }
    strokeLine(c, 0, 470, W, 470, 2, 'rgba(0,0,0,0.4)');
    WOB = 0.4; deskDraw(c, 600, 470, 210, 92, '#e8e4da'); cabinetDraw(c, 920, 470, 100, 170, 4, '#e8e4da'); WOB = 1.1;
    wrect(c, 320, 80, 200, 200); ink(c, '#ffffff', 2, 'rgba(0,0,0,0.3)');
    textC(c, 'A TIDY CITY', 420, 160, 18, 'rgba(0,0,0,0.25)'); textC(c, 'IS A HAPPY CITY', 420, 184, 14, 'rgba(0,0,0,0.25)');
  },
  dyn(c, t) { wellipse(c, 640, 372, 14, 5, 8); ink(c, '#fff', 1.5); wrect(c, 630, 356, 20, 14); ink(c, '#fff', 1.5); },
  front() {}, lights() { return []; },
};

SCENE_ART.hall = {
  dark: 0.55,
  bg(c, W) {
    wallpaper(c, 0, W, 0, 470, '#433b33', '#3c352e');
    // peeling wallpaper curls
    for (let x = 160; x < W; x += 310) { wpoly(c, [x, 40, x + 46, 40, x + 40, 64, x + 22, 58, x + 6, 70]); ink(c, '#2b2520', 1.5); wsmooth(c, [x + 6, 70, x + 22, 58, x + 30, 76, x + 18, 84], false); ink(c, null, 2, '#5a5047'); }
    wainscot(c, 0, W, 340, 470, '#2e2823');
    const plates = [['', 290], ['', 470], ['', 650], ['', 1010]];
    plates.forEach(([n, x]) => doorDraw(c, x - 45, 470, 90, 220, { plate: '', col: '#43372e' }));
    for (let x = 200; x < W; x += 360) { wrect(c, x - 10, 150, 20, 26); ink(c, P.brass, 2); }
    floorBoards(c, 0, W, 470, 70, '#463c33');
    // hopscotch chalk
    c.strokeStyle = 'rgba(240,235,220,0.55)'; c.lineWidth = 2.5;
    for (let i = 0; i < 6; i++) { const x = 720 + i * 34; c.strokeRect(x, 486 + (i % 2) * 6, 30, 22); }
    c.fillStyle = 'rgba(240,235,220,0.5)'; c.font = '14px Special Elite, monospace'; c.fillText('HOME', 930, 500);
    // stairs at the end
    for (let i = 0; i < 8; i++) { wrect(c, 1240 + i * 12, 470 - i * 28, 160, 28); ink(c, '#3a312a', 2.5); }
    wline(c, 1236, 400, 1380, 190); ink(c, null, 6, P.ink);
  },
  dyn(c, t) {
    for (const x of [470, 820]) if (!hasName(x === 470 ? 'stern' : 'twins')) drawSmudge(c, x, x === 470 ? 230 : 500, t);
  },
  front() {},
  lights(t) { const f = fr(t * 0.21) < 0.04 ? 0.4 : 1; return [{ x: 200, y: 160, r: 220 * f, a: 0.9 }, { x: 560, y: 160, r: 220, a: 0.9 }, { x: 920, y: 160, r: 200 * f, a: 0.8 }, { x: 1280, y: 160, r: 200, a: 0.8 }]; },
};

SCENE_ART.street = {
  dark: 0.5, outdoor: 1, farW: 1400,
  far(c, W) { skyFar(c, W, 380, 11, 900); },
  bg(c, W) {
    // buildings along the street
    const blds = [[0, 330, 90], [330, 300, 60], [630, 360, 120], [990, 330, 40], [1320, 350, 90], [1670, 260, 150], [1930, 420, 70]];
    blds.forEach(([x, w, top], i) => facade(c, x, w, top, 380, { col: ['#3d362f', '#353029', '#433b33', '#3a332d'][i % 4], lit: 0.25 }));
    // studio lumen storefront
    wrect(c, 2000, 200, 300, 180); ink(c, '#4a4037', 3);
    wrect(c, 2020, 240, 150, 120); ink(c, '#1d1a17', 3);
    for (let i = 0; i < 3; i++) { wrect(c, 2032 + i * 46, 260, 36, 46); ink(c, P.paper, 2); c.fillStyle = P.mid; c.fillRect(2040 + i * 46, 268, 20, 30); }
    doorDraw(c, 2190, 380, 80, 170, { glass: 1, text: 'OPEN', col: '#3c332b' });
    // newsstand
    wrect(c, 640, 290, 120, 90); ink(c, '#3b322a', 3); wpoly(c, [620, 290, 780, 290, 760, 262, 640, 262]); ink(c, '#2a2420', 3);
    for (let i = 0; i < 4; i++) strokeLine(c, 652 + i * 28, 300, 652 + i * 28, 360, 2, 'rgba(0,0,0,0.5)');
    // canal railing + bridge
    wrect(c, 1640, 330, 330, 50); ink(c, '#1a1715', 3);
    for (let x = 1650; x < 1960; x += 22) strokeLine(c, x, 330, x, 380, 3);
    strokeLine(c, 1640, 330, 1970, 330, 5);
    // the widow's window and the geraniums
    windowDraw(c, 1210, 210, 80, 90, { lit: 1, sill: 1 });
    windowDraw(c, 1400, 210, 80, 90, { lit: 0, sill: 1 });
    for (let i = 0; i < 4; i++) { wellipse(c, 1412 + i * 18, 300, 9, 8, 8); ink(c, P.pinkD, 2); }
    wrect(c, 1404, 304, 72, 12); ink(c, '#5a3a2a', 2);
    // sidewalk + street
    c.fillStyle = '#4a433b'; c.fillRect(0, 380, W, 100); strokeLine(c, 0, 380, W, 380, 3);
    for (let x = 0; x < W; x += 80) strokeLine(c, x, 380, x - 20, 480, 1.5, 'rgba(0,0,0,0.4)');
    strokeLine(c, 0, 480, W, 480, 4);
    cobbles(c, 0, W, 480, 60);
    // posters
    posterDraw(c, 340, 210, 100, 140, 'rubby');
    posterDraw(c, 935, 210, 90, 130, 'report');
    posterDraw(c, 1700, 140, 120, 70, 'tidy');
    // lamps
    [120, 560, 1140, 1600, 2380].forEach(x => streetLamp(c, x, 480));
  },
  dyn(c, t) {
    // studio sign
    const blank = F.ch1_done || PROPS.lumen_blank;
    wrect(c, 2030, 206, 240, 30); ink(c, P.paper, 3);
    if (!blank) textC(c, 'STUDIO LUMEN', 2150, 222, 20); else drawSmudge(c, 2150, 220, t);
    // puddle reflections of lamps
    [120, 560, 1140, 1600, 2380].forEach(x => { c.fillStyle = 'rgba(243,231,195,' + (0.12 + Math.sin(t * 3 + x) * 0.03) + ')'; c.beginPath(); c.ellipse(x + 42, 505, 40, 5, 0, 0, 7); c.fill(); });
    // the neighbour in her window
    if (F.ch === 'ch1') {
      c.save(); c.beginPath(); c.rect(1210, 210, 80, 90); c.clip();
      drawChar(c, Object.assign({}, LOOKS.ida, { shawl: 1, glasses: 0 }), { x: 1250, y: 400, face: -1, t, talk: talkingNow === 'widow' });
      c.restore();
    }
    if (F.ch === 'ch1') { if (!hasName('winter')) drawSmudge(c, 700, 340, t); if (!hasName('bloom')) drawSmudge(c, 1440, 260, t); }
    // the Rubber Man at the far lamp (title screen and endings)
    if (PROPS.rm_street) drawRubber(c, { x: PROPS.rm_street, y: 480, face: -1, t, scale: 0.95 });
  },
  front(c, t) {},
  lights(t) {
    const L = [120, 560, 1140, 1600, 2380].map((x, i) => ({ x: x + 42, y: 210, r: 260 * (i === 3 && fr(t * 0.3) < 0.05 ? 0.3 : 1), a: 0.95, cone: 1 }));
    L.push({ x: 1250, y: 255, r: 120, a: 0.8 }, { x: 2150, y: 300, r: 170, a: F.ch1_done ? 0.2 : 0.8 });
    return L;
  },
};

SCENE_ART.studio = {
  dark: 0.45,
  bg(c, W) {
    wallpaper(c, 0, W, 0, 470, '#4a4239', '#433c34');
    wainscot(c, 0, W, 360, 470, '#352e28');
    // portraits wall (some with gaps)
    const r = rng(5);
    for (let i = 0; i < 9; i++) {
      const x = 120 + (i % 5) * 80, y = 90 + (i / 5 | 0) * 110, w = 60, h = 80;
      wrect(c, x, y, w, h); ink(c, P.ink2, 3); wrect(c, x + 6, y + 6, w - 12, h - 12); ink(c, P.light, 1.5);
      const n = 1 + (r() * 3 | 0);
      for (let k = 0; k < n; k++) { const px = x + 14 + k * 14; c.fillStyle = P.mid; c.beginPath(); c.arc(px + 4, y + 30, 6, 0, 7); c.fill(); c.fillRect(px - 2, y + 37, 12, 30); }
      if (r() < 0.5) { c.fillStyle = 'rgba(243,143,179,0.55)'; c.fillRect(x + 36, y + 22, 12, 44); }
    }
    // backdrop + counter
    wrect(c, 520, 70, 300, 290); ink(c, '#6b6257', 3);
    c.fillStyle = 'rgba(255,255,255,0.06)'; c.beginPath(); c.ellipse(670, 220, 120, 110, 0, 0, 7); c.fill();
    // camera on tripod
    for (const dx of [-30, 0, 30]) { wline(c, 850, 300, 850 + dx, 470); ink(c, null, 4, P.ink); }
    wrect(c, 815, 250, 70, 52); ink(c, P.ink2, 3); wellipse(c, 815, 276, 14, 14, 10); ink(c, P.dark, 3); wpoly(c, [885, 254, 930, 246, 930, 320, 885, 300]); ink(c, P.ink, 2);
    // darkroom curtain glow
    curtainDraw(c, 990, 470, 90, 250, '#2b2421');
    floorBoards(c, 0, W, 470, 70, '#3f362d');
  },
  mid(c, t) { wrect(c, 480, 380, 290, 90); ink(c, '#4a3d32', 3); wrect(c, 470, 368, 310, 16); ink(c, '#3a2f27', 3); wrect(c, 520, 340, 40, 28); ink(c, P.paper, 2); },
  dyn(c, t) {
    c.fillStyle = 'rgba(200,30,40,' + (0.18 + Math.sin(t * 2) * 0.05) + ')'; c.fillRect(1080, 220, 10, 250);
    // bell over the door
    wellipse(c, 110, 210, 10, 9, 8); ink(c, P.brass, 2);
    // flash bulb pop now and then
    if (fr(t * 0.09) < 0.01) { c.fillStyle = 'rgba(255,255,255,0.5)'; c.fillRect(0, 0, 1150, 540); }
  },
  front() {},
  lights(t) { return [{ x: 670, y: 160, r: 300, a: 0.95 }, { x: 300, y: 120, r: 220, a: 0.7 }, { x: 1040, y: 360, r: 130, a: 0.5 }]; },
};

SCENE_ART.darkroom = {
  dark: 0.35, red: 1,
  bg(c, W) {
    c.fillStyle = '#2a2523'; c.fillRect(0, 0, W, 470);
    // sink and trays
    wrect(c, 180, 380, 260, 90); ink(c, '#3b3430', 3);
    for (let i = 0; i < 3; i++) { wrect(c, 196 + i * 84, 366, 74, 16); ink(c, '#bdb4a3', 2.5); }
    // enlarger
    wrect(c, 620, 360, 120, 110); ink(c, '#3b3430', 3); wline(c, 680, 360, 680, 160); ink(c, null, 8, P.ink); wpoly(c, [650, 160, 710, 160, 720, 230, 640, 230]); ink(c, P.ink2, 3);
    // the canal prints (old and new)
    wrect(c, 380, 170, 120, 90); ink(c, P.paper, 3);
    wrect(c, 470, 180, 130, 100); ink(c, P.paper, 3);
    floorBoards(c, 0, W, 470, 70, '#2f2a26');
  },
  dyn(c, t) {
    // clotheslines with prints that may turn
    for (const [y, x0, x1] of [[90, 60, 900], [140, 620, 920]]) {
      c.strokeStyle = P.ink; c.lineWidth = 2; c.beginPath(); c.moveTo(x0, y); c.quadraticCurveTo((x0 + x1) / 2, y + 18, x1, y); c.stroke();
      for (let x = x0 + 30; x < x1 - 20; x += 70) {
        const yy = y + 10 + Math.sin((x - x0) / (x1 - x0) * Math.PI) * 14, turn = PROPS.prints_turn ? 1 : 0;
        c.save(); c.translate(x, yy); c.rotate(Math.sin(t * 1.5 + x) * 0.04);
        wrect(c, -22, 0, 44, 54); ink(c, P.paper, 2);
        c.fillStyle = P.mid; c.beginPath(); c.arc(turn ? -2 : 4, 18, 8, 0, 7); c.fill(); c.fillRect(-6, 27, 14, 24);
        if (turn) { c.fillStyle = P.ink; c.fillRect(-6, 15, 3, 3); c.fillRect(0, 15, 3, 3); }
        if ((x / 70 | 0) % 2) { c.fillStyle = 'rgba(243,143,179,0.6)'; c.fillRect(8, 8, 10, 40); }
        wrect(c, -4, -6, 8, 10); ink(c, P.mid2, 1.5);
        c.restore();
      }
    }
    // the canal print: three men, water
    c.save(); c.beginPath(); c.rect(470, 180, 130, 100); c.clip();
    c.fillStyle = P.mid2; c.fillRect(470, 250, 130, 30);
    for (const x of [490, 520, 545]) { c.fillStyle = P.ink2; c.beginPath(); c.arc(x, 222, 7, 0, 7); c.fill(); c.fillRect(x - 7, 229, 14, 30); }
    if (PROPS.rm_print) { c.fillStyle = P.pink; c.fillRect(562, 196, 14, 18); c.fillStyle = P.ink; c.fillRect(564, 214, 10, 46); }
    c.restore();
    c.save(); c.beginPath(); c.rect(380, 170, 120, 90); c.clip();
    c.fillStyle = P.mid2; c.fillRect(380, 235, 120, 25);
    for (const x of [395, 420, 445, 470]) { c.fillStyle = P.ink2; c.beginPath(); c.arc(x, 205, 7, 0, 7); c.fill(); c.fillRect(x - 7, 212, 14, 30); }
    c.restore();
    textC(c, 'BEFORE', 440, 270, 9, P.ink, 'Special Elite'); textC(c, 'AFTER', 535, 292, 9, P.ink, 'Special Elite');
    if (!hasName('voss') && F.saw_print) drawSmudge(c, 572, 230, t, 0.7);
    // safelight
    wrect(c, 300, 40, 50, 30); ink(c, '#ff3b3b', 2.5);
  },
  front() {},
  lights(t) { return [{ x: 325, y: 60, r: 520, a: 0.9 }]; },
};

SCENE_ART.square = {
  dark: 0.42, outdoor: 1, farW: 1600,
  far(c, W) { skyFar(c, W, 360, 23, 300); },
  bg(c, W) {
    // town hall + shops around the square
    facade(c, 0, 520, 140, 380, { col: '#3a332d', lit: 0.4 });
    facade(c, 520, 420, 170, 380, { col: '#423a33', lit: 0.3 });
    facade(c, 940, 600, 120, 380, { col: '#3a332d', lit: 0.45, cols: 5 });
    // the library: columns and steps
    wrect(c, 2160, 120, 540, 260); ink(c, '#4a443d', 3);
    wpoly(c, [2140, 120, 2430, 40, 2720, 120]); ink(c, '#524b43', 3);
    textC(c, 'PUBLIC LIBRARY', 2430, 98, 20, P.paper);
    for (let i = 0; i < 6; i++) { wrect(c, 2190 + i * 90, 130, 34, 250); ink(c, '#6a6258', 3); }
    wrect(c, 2370, 250, 120, 130); ink(c, '#100e0c', 3);
    for (let i = 0; i < 4; i++) { wrect(c, 2140 - i * 10, 380 + i * 12, 580 + i * 20, 12); ink(c, '#5a534a', 2); }
    // banners
    posterDraw(c, 560, 200, 90, 120, 'fest'); posterDraw(c, 1100, 190, 90, 120, 'rubby'); posterDraw(c, 1900, 190, 90, 120, 'fest');
    // podium
    wpoly(c, [1560, 485, 1580, 330, 1720, 330, 1740, 485]); ink(c, '#3a2f27', 3);
    wrect(c, 1570, 316, 160, 16); ink(c, '#2a221c', 3);
    wrect(c, 1600, 360, 100, 60); ink(c, P.pink, 2.5); textC(c, 'TIDY!', 1650, 390, 18, P.ink);
    // Ida's empty bookstall
    wrect(c, 300, 390, 180, 95); ink(c, '#4a3d32', 3); wpoly(c, [280, 300, 500, 300, 490, 270, 290, 270]); ink(c, P.pinkD, 3);
    wline(c, 300, 300, 300, 390); ink(c, null, 5, P.ink); wline(c, 480, 300, 480, 390); ink(c, null, 5, P.ink);
    textC(c, 'BRANDT BOOKS', 390, 286, 13, P.paper);
    // ground
    c.fillStyle = '#4a433b'; c.fillRect(0, 380, W, 105); strokeLine(c, 0, 380, W, 380, 3);
    cobbles(c, 0, W, 485, 55);
    [140, 900, 2050].forEach(x => streetLamp(c, x, 485, 280));
  },
  dyn(c, t) {
    crowd(c, 540, 1180, 438, t, 3, '#1d1815', 1, 0.78);
    crowd(c, 1500, 2120, 438, t, 7, '#1d1815', 1, 0.78);
    bunting(c, 0, 1300, 60, t); bunting(c, 1300, 2700, 70, t);
    // band
    for (let i = 0; i < 4; i++) { const x = 640 + i * 46, b = Math.sin(t * 6 + i) * 2; c.fillStyle = '#2a2420'; c.beginPath(); c.ellipse(x, 430 + b, 16, 40, 0, 0, 7); c.fill(); c.beginPath(); c.arc(x, 384 + b, 13, 0, 7); c.fill(); c.fillStyle = P.brass; if (i === 0) { c.beginPath(); c.arc(x + 14, 410 + b, 16, 0, 7); c.fill(); } else { c.fillRect(x + 6, 396 + b, 26, 5); } }
    const gl = c.createRadialGradient(1340, 330, 20, 1340, 330, 300); gl.addColorStop(0, 'rgba(255,244,215,0.35)'); gl.addColorStop(1, 'rgba(255,244,215,0)'); c.fillStyle = gl; c.fillRect(1040, 30, 600, 460);
    bonfire(c, 1340, 485, t, 1.3);
    // sparks
    for (let i = 0; i < 30; i++) { const k = fr(t * (0.25 + fr(i * 0.31) * 0.3) + i * 0.137); c.fillStyle = 'rgba(245,239,224,' + (1 - k) + ')'; c.fillRect(1340 + Math.sin(i * 7 + t) * (40 + k * 90), 470 - k * 400, 3, 3); }
    if (!hasName('ode')) drawSmudge(c, 2400, 300, t);
    if (F.pages && !hasName('ida')) drawSmudge(c, 390, 360, t);
    if (F.pages) { c.save(); c.translate(420, 470); c.rotate(Math.sin(t * 2) * 0.12); wrect(c, -16, -50, 32, 50); ink(c, '#4a3d32', 2.5); c.restore(); }
  },
  front(c, t) {},
  lights(t) {
    const f = 0.85 + Math.sin(t * 13) * 0.08 + Math.sin(t * 7.7) * 0.07;
    return [{ x: 1340, y: 380, r: 560 * f, a: 1 }, { x: 182, y: 205, r: 220, a: 0.8, cone: 1 }, { x: 942, y: 205, r: 220, a: 0.8, cone: 1 }, { x: 2092, y: 205, r: 220, a: 0.8, cone: 1 }];
  },
};

SCENE_ART.lobby = {
  dark: 0.42,
  bg(c, W) {
    c.fillStyle = '#3c362f'; c.fillRect(0, 0, W, 470);
    // art deco sunburst
    c.strokeStyle = 'rgba(198,161,74,0.25)'; c.lineWidth = 3;
    for (let i = 0; i < 14; i++) { const a = Math.PI + i / 13 * Math.PI; c.beginPath(); c.moveTo(600, 470); c.lineTo(600 + Math.cos(a) * 700, 470 + Math.sin(a) * 700); c.stroke(); }
    wainscot(c, 0, W, 380, 470, '#2a2420');
    // pyramid of radios
    for (let row = 0; row < 4; row++) for (let i = 0; i <= row; i++) radioSet(c, 330 + (i - row / 2) * 76, 150 + row * 64, 0.9, 0.5);
    wrect(c, 160, 400, 340, 70); ink(c, '#3a2f27', 3);
    posterDraw(c, 520, 150, 110, 150, 'voice');
    // elevator
    wrect(c, 860, 230, 90, 240); ink(c, P.brassD, 3); strokeLine(c, 905, 236, 905, 466, 3);
    wrect(c, 862, 300, 86, 26); ink(c, P.paper, 2); textC(c, 'OUT OF ORDER', 905, 313, 9, P.ink, 'Special Elite');
    wellipse(c, 905, 200, 30, 14, 12); ink(c, P.brass, 2.5);
    doorDraw(c, 1060, 470, 90, 220, { glass: 1, text: 'STAIRS', col: '#3a2f27' });
    floorBoards(c, 0, W, 470, 70, '#2c2622');
    for (let x = 0; x < W; x += 60) { c.fillStyle = (x / 60) % 2 ? 'rgba(255,255,255,0.05)' : 'rgba(0,0,0,0.12)'; c.fillRect(x, 470, 60, 70); }
  },
  mid(c, t) { wpoly(c, [600, 470, 610, 360, 820, 360, 830, 470]); ink(c, '#2f2823', 3); wrect(c, 596, 350, 238, 14); ink(c, P.brassD, 3); radioSet(c, 780, 330, 0.5, 0.6); },
  dyn(c, t) {
    // dials glow in time with the voice
    const k = 0.15 + Math.abs(Math.sin(t * 6)) * 0.25;
    c.fillStyle = 'rgba(255,220,150,' + k + ')';
    for (let row = 0; row < 4; row++) for (let i = 0; i <= row; i++) c.fillRect(330 + (i - row / 2) * 76 - 18, 150 + row * 64 + 14, 36, 7);
    wpoly(c, [905, 200, 905 + Math.cos(t * 0.3 + 3.6) * 24, 200 + Math.sin(t * 0.3 + 3.6) * 10]); ink(c, null, 2);
    if (!hasName('dusek')) drawSmudge(c, 380, 420, t);
  },
  front() {},
  lights(t) { return [{ x: 330, y: 250, r: 300, a: 0.8 }, { x: 715, y: 300, r: 220, a: 0.8 }, { x: 905, y: 200, r: 120, a: 0.6 }]; },
};

SCENE_ART.booth = {
  dark: 0.45,
  bg(c, W) {
    c.fillStyle = '#3a342d'; c.fillRect(0, 0, W, 470);
    // padded walls
    for (let x = 0; x < W; x += 50) for (let y = 20; y < 470; y += 50) { wellipse(c, x + 25, y + 25, 22, 22, 8); ink(c, 'rgba(70,62,54,0.9)', 1.5, 'rgba(0,0,0,0.35)'); }
    // orchestra corner
    for (let i = 0; i < 4; i++) { wline(c, 200 + i * 60, 470, 210 + i * 60, 330); ink(c, null, 3, P.ink); wrect(c, 192 + i * 60, 320, 40, 28); ink(c, P.paper, 2); }
    // turntable desk
    wrect(c, 440, 370, 170, 100); ink(c, '#3a2f27', 3); wrect(c, 430, 356, 190, 16); ink(c, P.ink2, 3);
    // the glass booth
    wrect(c, 700, 90, 320, 380); ink(c, '#2a241f', 4);
    c.fillStyle = 'rgba(170,190,190,0.12)'; c.fillRect(712, 102, 296, 260);
    strokeLine(c, 712, 362, 1008, 362, 4);
    wrect(c, 790, 380, 180, 90); ink(c, '#2f2823', 3);
    for (let i = 0; i < 4; i++) { wellipse(c, 812 + i * 40, 405, 9, 9, 8); ink(c, P.light, 2); }
    // big ribbon mic
    wline(c, 900, 470, 900, 230); ink(c, null, 5, P.ink);
    wsmooth(c, [878, 190, 878, 150, 900, 138, 922, 150, 922, 190, 900, 204]); ink(c, P.light, 3);
    for (let i = 0; i < 5; i++) strokeLine(c, 884, 152 + i * 9, 916, 152 + i * 9, 1.5);
    // ON AIR sign
    wrect(c, 790, 40, 140, 36); ink(c, '#2a1414', 3);
    // clock: NOW
    wellipse(c, 640, 150, 44, 44, 16); ink(c, P.paper, 3);
    for (let i = 0; i < 12; i++) { const a = i / 12 * Math.PI * 2; textC(c, 'NOW', 640 + Math.cos(a) * 32, 150 + Math.sin(a) * 32, 6, P.ink, 'Special Elite'); }
    doorDraw(c, 60, 470, 90, 220, { glass: 1, text: 'STAIRS', col: '#3a2f27' });
    doorDraw(c, 1120, 470, 90, 220, { glass: 1, text: 'BACK', col: '#3a2f27' });
    floorBoards(c, 0, W, 470, 70, '#2c2622');
  },
  dyn(c, t) {
    const on = PROPS.on_air || (fr(t * 0.5) < 0.5 && false);
    wrect(c, 796, 46, 128, 24); ink(c, on ? '#ff5050' : '#5a2a2a', 1.5);
    textC(c, 'ON AIR', 860, 58, 16, on ? '#fff' : '#8a5050');
    // record spinning
    c.save(); c.translate(500, 350); wellipse(c, 0, 0, 40, 10, 12); ink(c, P.ink, 2); c.fillStyle = P.pink; c.beginPath(); c.ellipse(0, 0, 9, 3, 0, 0, 7); c.fill(); c.restore();
    wline(c, 560, 330, 520, 348); ink(c, null, 3, P.light);
    // clock hand
    const a = t * 0.5; strokeLine(c, 640, 150, 640 + Math.cos(a) * 26, 150 + Math.sin(a) * 26, 2.5);
    if (!hasName('lederer')) drawSmudge(c, 300, 400, t);
  },
  front() {},
  lights(t) { const fl = PROPS.flicker && fr(t * 8) < 0.5 ? 0.2 : 1; return [{ x: 860, y: 140, r: 320 * fl, a: 0.85 }, { x: 520, y: 300, r: 200 * fl, a: 0.7 }, { x: 260, y: 300, r: 160 * fl, a: 0.6 }]; },
};

/* chase corridors: hiding places are part of the art and of the logic */
SCENE_ART.corridor = {
  dark: 0.5,
  bg(c, W) {
    wallpaper(c, 0, W, 0, 470, '#3b342d', '#36302a');
    wainscot(c, 0, W, 360, 470, '#2b2520');
    for (let x = 300; x < W - 200; x += 520) { doorDraw(c, x, 470, 80, 200, { col: '#3a3029', plate: '' }); }
    for (let x = 120; x < W; x += 400) { wrect(c, x, 100, 70, 90); ink(c, P.ink2, 3); radioSet(c, x + 35, 150, 0.6, 0.3); }
    floorBoards(c, 0, W, 470, 70, '#302923');
  },
  dyn(c, t) {}, front() {},
  lights(t) { const L = []; for (let x = 200; x < 3400; x += 420) L.push({ x, y: 120, r: 230 * (fr(t * 0.4 + x) < 0.05 ? 0.3 : 1), a: 0.85 }); return L; },
};
SCENE_ART.stacks = {
  dark: 0.55,
  bg(c, W) {
    c.fillStyle = '#2f2a25'; c.fillRect(0, 0, W, 470);
    for (let x = 0; x < W; x += 260) { cabinetDraw(c, x + 20, 470, 220, 400, 8, '#4a4239'); }
    floorBoards(c, 0, W, 470, 70, '#2c2622');
  },
  dyn(c, t) {
    if (F.burned) {
      for (let x = 200; x < 3300; x += 600) { c.save(); c.globalAlpha = 0.8; bonfire(c, x, 470, t + x, 0.45); c.restore(); }
      c.fillStyle = 'rgba(20,16,14,0.35)'; for (let i = 0; i < 6; i++) { c.beginPath(); c.ellipse(fr(i * 0.37 + t * 0.03) * 3400, 80 + i * 20, 300, 40, 0, 0, 7); c.fill(); }
    }
  },
  front() {},
  lights(t) { const L = []; for (let x = 200; x < 3400; x += (F.burned ? 600 : 500)) L.push({ x, y: F.burned ? 400 : 120, r: F.burned ? 380 + Math.sin(t * 9 + x) * 30 : 220, a: 0.9 }); return L; },
};

SCENE_ART.archive = {
  dark: 0.5,
  bg(c, W) {
    c.fillStyle = '#2d2823'; c.fillRect(0, 0, W, 470);
    // endless cabinets in depth
    for (let x = -40; x < W; x += 150) { c.fillStyle = '#26221e'; c.fillRect(x, 40, 120, 340); c.strokeStyle = 'rgba(0,0,0,0.6)'; c.lineWidth = 2; for (let y = 50; y < 380; y += 24) c.strokeRect(x + 6, y, 108, 18); }
    for (let x = 0; x < W; x += 340) { if (x > 700 && x < 1300) continue; cabinetDraw(c, x + 60, 470, 160, 320, 7, '#4e463d'); }
    // ladders
    for (const x of [300, 1500]) { wline(c, x, 470, x + 40, 120); ink(c, null, 5, '#5a4a3a'); wline(c, x + 40, 470, x + 80, 120); ink(c, null, 5, '#5a4a3a'); for (let i = 0; i < 12; i++) strokeLine(c, x + 4 * (11 - i) / 11 * 10 + i * 3.6, 450 - i * 28, x + 40 + i * 3.6, 450 - i * 28, 3, '#5a4a3a'); }
    // card catalogue (many small drawers)
    wrect(c, 770, 300, 220, 170); ink(c, '#5a4e42', 3);
    for (let i = 0; i < 6; i++) for (let j = 0; j < 5; j++) { wrect(c, 778 + i * 35, 308 + j * 31, 31, 26); ink(c, null, 1.5, 'rgba(0,0,0,0.6)'); c.fillStyle = P.paper; c.fillRect(786 + i * 35, 313 + j * 31, 15, 7); }
    // the great ledger on a lectern
    wpoly(c, [1120, 470, 1130, 360, 1170, 360, 1180, 470]); ink(c, '#3a2f27', 3);
    wpoly(c, [1090, 360, 1210, 360, 1196, 320, 1104, 320]); ink(c, P.paper, 3); strokeLine(c, 1150, 322, 1150, 358, 2);
    // mop and bucket
    wpoly(c, [1330, 470, 1334, 430, 1366, 430, 1370, 470]); ink(c, P.mid, 2.5); wline(c, 1380, 470, 1410, 300); ink(c, null, 4, '#5a4a3a');
    // Felix's desk with phonograph
    deskDraw(c, 1680, 475, 170, 90, '#4f4236'); phonograph(c, 1730, 385, 0);
    // the forger's empty desk
    deskDraw(c, 1990, 475, 140, 80, '#3f352c');
    for (let i = 0; i < 4; i++) { wrect(c, 2004 + i * 26, 382, 18, 12); ink(c, P.ink2, 1.5); }
    floorBoards(c, 0, W, 475, 65, '#3a322b');
    textC(c, 'HALL OF RECORDS', 520, 30, 22, P.brass);
  },
  dyn(c, t) {
    if (!hasName('roos')) drawSmudge(c, 1350, 420, t);
    if (!hasName('sander')) drawSmudge(c, 2050, 370, t);
    if (PROPS.fire) { bonfire(c, 880, 470, t, 0.8); bonfire(c, 500, 470, t + 1, 0.6); }
  },
  front() {},
  lights(t) {
    const L = [{ x: 880, y: 200, r: 260, a: 0.8 }, { x: 1150, y: 260, r: 200, a: 0.85 }, { x: 1760, y: 260, r: 240, a: 0.9 }, { x: 400, y: 180, r: 230, a: 0.7 }, { x: 2050, y: 250, r: 200, a: 0.6 }];
    if (PROPS.fire) L.push({ x: 800, y: 380, r: 600 + Math.sin(t * 9) * 40, a: 1 });
    return L;
  },
};

SCENE_ART.ministry = {
  dark: 0, white: 1,
  bg(c, W) {
    c.fillStyle = '#f3f0e9'; c.fillRect(0, 0, W, 540);
    c.strokeStyle = 'rgba(80,120,170,0.12)'; c.lineWidth = 1;
    for (let y = 30; y < 480; y += 28) { c.beginPath(); c.moveTo(0, y); c.lineTo(W, y); c.stroke(); }
    c.strokeStyle = 'rgba(200,80,90,0.18)'; c.beginPath(); c.moveTo(60, 0); c.lineTo(60, 540); c.stroke();
    strokeLine(c, 0, 480, W, 480, 2, 'rgba(0,0,0,0.35)');
    for (let y = 490; y < 540; y += 10) { c.strokeStyle = 'rgba(0,0,0,0.06)'; c.beginPath(); c.moveTo(0, y); c.lineTo(W, y); c.stroke(); }
  },
  mid(c, t) {
    for (const x of [520, 820, 1300]) stampDesk(c, x + 22, 480, 1);
    wrect(c, 1700, 300, 420, 26); ink(c, '#ffffff', 3);
    wrect(c, 1720, 326, 380, 154); ink(c, '#f8f6f0', 3);
    textC(c, 'MINISTRY OF CLEAN PAGES', 1910, 400, 17, 'rgba(0,0,0,0.5)');
    if (PROPS.form) { c.save(); c.translate(1830, 296); c.rotate(-0.05); wrect(c, -70, -10, 140, 16); ink(c, '#fff', 2); textC(c, 'VOLUNTARY CORRECTION', 0, -2, 9, P.ink, 'Special Elite'); strokeLine(c, 50, -14, 90, -30, 3, P.ink); c.restore(); }
  },
  dyn(c, t) {
    typewriter(c, 1060, 400);
    if (!hasName('archer')) drawSmudge(c, 1040, 420, t);
  },
  front() {}, lights() { return []; },
};

SCENE_ART.epilogue = {
  dark: 0.15, outdoor: 1, farW: 1200, day: 1,
  far(c, W) {
    const g = c.createLinearGradient(0, 0, 0, 380); g.addColorStop(0, '#8d8777'); g.addColorStop(1, '#d9cfb6'); c.fillStyle = g; c.fillRect(0, 0, W, 380);
    const r = rng(41);
    for (let x = -20; x < W;) { const bw = 60 + r() * 110, bh = 120 + r() * 200; c.fillStyle = 'rgba(90,82,72,0.55)'; c.fillRect(x, 380 - bh, bw, bh); x += bw + 6; }
  },
  bg(c, W) {
    const blds = [[0, 360, 100], [360, 400, 70], [760, 380, 110], [1140, 460, 80]];
    blds.forEach(([x, w, top], i) => facade(c, x, w, top, 380, { col: ['#6d655a', '#776e62', '#6a6258', '#7a7165'][i], lit: 0 }));
    doorDraw(c, 560, 380, 70, 150, { col: '#4a4037' }); doorDraw(c, 880, 380, 70, 150, { col: '#4a4037' }); doorDraw(c, 1240, 380, 70, 150, { col: '#4a4037' }); doorDraw(c, 200, 380, 70, 150, { col: '#4a4037' });
    textC(c, '9', 915, 214, 16, P.paper);
    c.fillStyle = '#8f877a'; c.fillRect(0, 380, W, 100); strokeLine(c, 0, 380, W, 380, 3);
    for (let x = 0; x < W; x += 80) strokeLine(c, x, 380, x - 20, 480, 1.5, 'rgba(0,0,0,0.25)');
    strokeLine(c, 0, 480, W, 480, 4);
    c.fillStyle = '#6a6358'; c.fillRect(0, 480, W, 60);
    [120, 760, 1440].forEach(x => streetLamp(c, x, 480));
  },
  dyn(c, t) {
    // brass stones in front of the doors
    const ids = ST.names.filter(n => NAMES[n]);
    const spots = [235, 595, 915, 945, 1275, 265, 625, 975, 1305, 205, 565, 885, 1245, 295, 655, 1005, 1335, 175, 535];
    ids.forEach((id, i) => {
      if (i >= spots.length) return;
      const x = spots[i], y = 430 + (i % 3) * 14;
      const gl = 0.5 + Math.sin(t * 2 + i) * 0.3;
      c.save(); c.translate(x, y); c.scale(1, 0.45);
      c.fillStyle = 'rgba(255,240,180,' + gl * 0.35 + ')'; c.beginPath(); c.arc(0, 0, 24, 0, 7); c.fill();
      wrect(c, -12, -12, 24, 24); ink(c, P.brass, 2, P.brassD);
      c.restore();
    });
  },
  front(c, t) {
    // light rays
    c.save(); c.globalAlpha = 0.12; c.fillStyle = '#fff6d8';
    for (let i = 0; i < 4; i++) { const x = 200 + i * 360 + Math.sin(t * 0.2 + i) * 20; c.beginPath(); c.moveTo(x, 0); c.lineTo(x + 120, 0); c.lineTo(x + 360, 540); c.lineTo(x + 180, 540); c.fill(); }
    c.restore();
  },
  lights() { return []; },
};

/* ---------- full-screen fright: the face comes right up to the glass ---------- */
function drawScare(c, W, H, t, k) {
  c.save();
  c.fillStyle = 'rgba(10,4,8,' + (0.85 * k) + ')'; c.fillRect(0, 0, W, H);
  c.translate(W / 2 + (Math.random() - 0.5) * 16 * k, H * 0.95 + (Math.random() - 0.5) * 16 * k);
  const s = 2.6 + k * 0.8; c.scale(s, s);
  drawRubber(c, { x: 0, y: 0, face: 1, t, glow: 1, talk: 1, noShadow: 1 });
  c.restore();
}

/* the portrait in the dialogue box */
function drawPortrait(c, id, t, talking) {
  const W = c.canvas.width, H = c.canvas.height;
  c.setTransform(1, 0, 0, 1, 0, 0); c.clearRect(0, 0, W, H);
  c.fillStyle = id === 'rubber' ? '#3a1828' : '#d9cfb8'; c.fillRect(0, 0, W, H);
  c.fillStyle = 'rgba(0,0,0,0.08)'; for (let i = 0; i < 8; i++) c.fillRect(0, i * H / 8, W, H / 16);
  const s = W / 120;
  c.setTransform(s, 0, 0, s, 0, 0);
  if (id === 'rubber') { drawRubber(c, { x: 58, y: 372, face: 1, t, talk: talking, scale: 1, noShadow: 1 }); }
  else if (id === 'radio') { radioSet(c, 60, 66, 1.3, 0.4 + (talking ? Math.abs(Math.sin(t * 10)) * 0.5 : 0)); }
  else if (LOOKS[id]) drawChar(c, LOOKS[id], { x: 60, y: 70, face: 1, t, talk: talking, portrait: 1, scale: 1.25 });
  c.setTransform(1, 0, 0, 1, 0, 0);
}
