// DRONE SHOW (NEWS, 2 December 2026): today's game for the cube's morning paper.
// The Netherlands gets its first New Year's Eve without fireworks for the public, so the sky needs a light show.
// Six drones hover over the city. Watch them light up, then tap them in the same order (or - + to pick, hold + to
// press). Every round adds one more drone to the tune and the show gets faster. 3 mistakes and the show is over.
// The paper's game rules: one object GAME with init / update / draw (+ touch, key); set over + score at the end.
// The top-left corner (0..76) is the paper's quit button: nothing important there.
var GAME = (function () {
  var CX = 240, CY = 262, R = 132;
  var COLS = [0xff5a6a, 0xffd23a, 0x5aff8a, 0x45f0ff, 0x6a8aff, 0xff7ae0];
  var HZ = [262, 330, 392, 523, 659, 784];
  var DIM = [], POS = [], stars = [], city = [];
  var seq, step, mode, timer, lives, score, lit, litUntil, t, cursor, keyed, badAt, downT, G;
  function dim(c) {
    var r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
    return (Math.floor(r * 0.3) << 16) | (Math.floor(g * 0.3) << 8) | Math.floor(b * 0.3);
  }
  for (var i = 0; i < 6; i++) {
    var a = -Math.PI / 2 + i * Math.PI / 3;
    POS.push([Math.round(CX + Math.cos(a) * R), Math.round(CY + Math.sin(a) * R)]);
    DIM.push(dim(COLS[i]));
  }
  for (var s = 0; s < 26; s++) stars.push([40 + Math.floor(Math.random() * 400), 60 + Math.floor(Math.random() * 300), Math.random() < 0.3 ? 0x8a96a3 : 0x4a5262]);
  var cx = 40;
  while (cx < 440) { var w = 26 + Math.floor(Math.random() * 30); city.push([cx, 18 + Math.floor(Math.random() * 30), w]); cx += w + 2; }
  function gap() { return Math.max(200, 560 - seq.length * 30); }
  function light(i, ms) { lit = i; litUntil = t + ms; tone(HZ[i], ms, 55); }
  function startShow() { mode = 'show'; step = 0; timer = 800; lit = -1; }
  function addStep() { seq.push(Math.floor(Math.random() * 6)); }
  function miss() {
    lives--; badAt = t; lit = -1; tone(120, 400, 90);
    if (lives <= 0) { mode = 'end'; G.over = true; G.score = score; return; }
    mode = 'bad'; timer = 1300;
  }
  function press(i) {
    if (mode != 'input' || G.over) return;
    light(i, 240);
    if (i == seq[step]) {
      step++; score += 5; timer = 5000;
      if (step >= seq.length) { score += 10 * seq.length; mode = 'good'; timer = 900; }
    } else miss();
    G.score = score;
  }
  function nearest(x, y) {
    var best = -1, bd = 72 * 72;
    for (var i = 0; i < 6; i++) { var dx = x - POS[i][0], dy = y - POS[i][1], d = dx * dx + dy * dy; if (d < bd) { bd = d; best = i; } }
    return best;
  }
  G = {
    name: 'DRONE SHOW',
    how: 'Watch the drones light up, then tap them in order. 3 mistakes: show over.',
    over: false, score: 0,
    init: function () {
      seq = []; lives = 3; score = 0; lit = -1; litUntil = 0; t = 0; cursor = 0; keyed = false; badAt = -9999; downT = -9999;
      addStep(); addStep(); startShow(); timer = 1500;
      this.over = false; this.score = 0;
    },
    update: function (dt) {
      t += dt;
      if (lit >= 0 && t >= litUntil) lit = -1;
      if (this.over) return;
      timer -= dt;
      if (mode == 'show') {
        if (timer <= 0) {
          if (step < seq.length) { light(seq[step], gap()); step++; timer = gap() + 170; }
          else { mode = 'input'; step = 0; timer = 5000; }
        }
      } else if (mode == 'input') {
        if (timer <= 0) miss();
      } else if (mode == 'good') {
        if (timer <= 0) { addStep(); startShow(); }
      } else if (mode == 'bad') {
        if (timer <= 0) startShow();
      }
      this.score = score;
    },
    draw: function () {
      cls(0x0a0e1c);
      for (var s = 0; s < stars.length; s++) circ(stars[s][0], stars[s][1], 1, stars[s][2]);
      // the city below, waiting for midnight
      for (var b = 0; b < city.length; b++) rect(city[b][0], 470 - city[b][1], city[b][2], city[b][1] + 10, 0x161b2b);
      // a soft glow on the roofs when a drone shines
      if (lit >= 0) rect(40, 452, 400, 4, DIM[lit]);
      for (var i = 0; i < 6; i++) {
        var p = POS[i], x = p[0], y = p[1], on = lit == i, c = on ? COLS[i] : DIM[i];
        if (on) { circ(x, y, 50, DIM[i]); ring(x, y, 50, COLS[i], 4); }
        thick(x - 28, y - 28, x + 28, y + 28, 4, 0x3a4256);
        thick(x - 28, y + 28, x + 28, y - 28, 4, 0x3a4256);
        var spin = Math.floor(t / 60) % 2 ? 9 : 11;
        ring(x - 28, y - 28, spin, 0x8a96a3, 2); ring(x + 28, y - 28, spin, 0x8a96a3, 2);
        ring(x - 28, y + 28, spin, 0x8a96a3, 2); ring(x + 28, y + 28, spin, 0x8a96a3, 2);
        circ(x, y, 22, c);
        if (on) circ(x, y, 10, 0xffffff);
        if (keyed && mode == 'input' && cursor == i) ring(x, y, 44, 0xffffff, 3);
      }
      var msg = 'WATCH', mc = 0x8a96a3;
      if (mode == 'input') { msg = 'YOUR TURN'; mc = 0x45f0ff; }
      else if (mode == 'good') { msg = 'BRAVO!'; mc = 0x5aff8a; }
      else if (mode == 'bad') { msg = 'OOPS'; mc = 0xff5a6a; }
      else if (mode == 'end') { msg = 'SHOW OVER'; mc = 0xff5a6a; }
      text(msg, CX, CY - 30, mc, 2, 1);
      text('ROUND ' + (seq.length - 1), CX, CY + 14, 0x8a96a3, 1, 1, false);
      if (mode == 'input') {
        var w = Math.max(0, Math.floor(120 * timer / 5000));
        rect(CX - 60, CY + 52, 120, 6, 0x1c2232); rect(CX - 60, CY + 52, w, 6, 0x45f0ff);
      }
      if (t - badAt < 400) ring(CX, CY, 214, 0xff5a6a, 5);
      text('' + score, 440, 20, 0xffd23a, 2, 2);
      for (var l = 0; l < 3; l++) circ(388 - l * 22, 84, 7, l < lives ? 0xff5a6a : 0x3a404a);
    },
    touch: function (type, x, y) {
      if (type == 'down') { downT = t; var i = nearest(x, y); if (i >= 0) { keyed = false; press(i); } }
      else if (type == 'tap' && t - downT > 350) { var j = nearest(x, y); if (j >= 0) press(j); }
    },
    key: function (k) {
      keyed = true;
      if (k == 'prev') { cursor = (cursor + 5) % 6; beep('move'); }
      else if (k == 'next') { cursor = (cursor + 1) % 6; beep('move'); }
      else if (k == 'ok') press(cursor);
    }
  };
  return G;
})();
