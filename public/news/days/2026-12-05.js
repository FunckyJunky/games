// GIFT TOWER (NEWS, 5 December 2026): today's game for the cube's morning paper.
// It is Sinterklaas evening in the Netherlands: the presents are piling up.
// A present swings from side to side above the pile. Tap (or - +) to drop it. The part that hangs over the
// present below falls off, so the presents get narrower. Drop it exactly on top for a PERFECT and a little
// extra width back. The swing gets faster as the tower grows. Miss completely 3 times and the night is over.
// The paper's game rules: one object GAME with init / update / draw (+ touch, swipe, key); set over + score at the end.
// The top-left corner (0..76) is the paper's quit button: nothing important there.
var GAME = (function () {
  var H = 26, BASEY = 420, SWY = 132, TOPS = 262;
  var COLS = [0xff5a6a, 0x45c0ff, 0xffd23a, 0x5aff8a, 0xc87aff, 0xff9a3a];
  var RIB = [0xffd23a, 0xffffff, 0xff5a6a, 0xffffff, 0xffd23a, 0x45c0ff];
  var stack, debris, mx, mw, dir, state, fy, fv, cam, lives, score, combo, t, lastDrop, msg, msgT, flash, G;
  var flakes = [];
  for (var s = 0; s < 14; s++) flakes.push([40 + Math.random() * 400, 40 + Math.random() * 400, 14 + Math.random() * 26]);
  function say(m) { msg = m; msgT = t; }
  function top() { return stack[stack.length - 1]; }
  function topY() { return BASEY - (stack.length - 1) * H + cam; } // screen y of the top present's upper edge
  function speed() { return Math.min(140 + (stack.length - 1) * 10, 440); }
  function newSwing() {
    mw = top().w; state = 'swing';
    dir = Math.random() < 0.5 ? 1 : -1;
    mx = dir > 0 ? 40 : 440 - mw;
  }
  function drop() {
    if (G.over || state != 'swing' || t - lastDrop < 350) return;
    lastDrop = t; state = 'fall'; fy = SWY; fv = 0;
    tone(520, 40, 30);
  }
  function land() {
    var b = top();
    var left = Math.max(mx, b.x), right = Math.min(mx + mw, b.x + b.w);
    var ci = stack.length % COLS.length;
    if (right - left <= 0) {
      debris.push({ x: mx, y: fy, w: mw, c: COLS[ci], v: 120 });
      lives--; combo = 0; flash = t;
      tone(130, 300, 80);
      if (lives <= 0) { G.over = true; G.score = score; say('NIGHT OVER'); return; }
      say('MISSED!');
      newSwing();
      return;
    }
    var nb;
    if (Math.abs(mx - b.x) <= 5) {
      combo++;
      var w = Math.min(b.w + 6, 200);
      nb = { x: Math.max(40, Math.min(440 - w, b.x - 3)), w: w, c: ci };
      score += 20 + combo * 10;
      tone(660 + Math.min(combo, 6) * 80, 120, 50);
      say(combo > 1 ? 'PERFECT x' + combo : 'PERFECT!');
    } else {
      combo = 0;
      nb = { x: left, w: right - left, c: ci };
      if (mx < left) debris.push({ x: mx, y: fy, w: left - mx, c: COLS[ci], v: 60 });
      if (mx + mw > right) debris.push({ x: right, y: fy, w: mx + mw - right, c: COLS[ci], v: 60 });
      score += 10;
      tone(392, 70, 40);
    }
    stack.push(nb);
    G.score = score;
    if (debris.length > 8) debris.splice(0, debris.length - 8);
    newSwing();
  }
  function gift(x, y, w, ci, h) {
    var c = COLS[ci % COLS.length], r = RIB[ci % RIB.length];
    rect(x, y, w, h, c);
    if (w > 10) rect(x + Math.floor(w / 2) - 3, y, 6, h, r);
    rect(x, y + Math.floor(h / 2) - 2, w, 4, r);
    frame(x, y, w, h, 0x10141e);
  }
  G = {
    name: 'GIFT TOWER',
    how: 'Tap to drop each present on the pile. Overhang falls off: aim well!',
    over: false, score: 0,
    init: function () {
      stack = [{ x: 150, w: 180, c: 0 }];
      debris = []; cam = 0; lives = 3; score = 0; combo = 0; t = 0; lastDrop = -9999; flash = -9999;
      msg = 'TAP TO DROP'; msgT = 0;
      newSwing();
      this.over = false; this.score = 0;
    },
    update: function (dt) {
      t += dt;
      var d = dt / 1000;
      for (var s = 0; s < flakes.length; s++) {
        var f = flakes[s];
        f[1] += f[2] * d; f[0] += Math.sin((t / 900) + s) * 8 * d;
        if (f[1] > 440) { f[1] = 40; f[0] = 40 + Math.random() * 400; }
      }
      for (var i = debris.length - 1; i >= 0; i--) {
        var p = debris[i];
        p.v += 1500 * d; p.y += p.v * d;
        if (p.y > 520) debris.splice(i, 1);
      }
      var want = Math.max(0, TOPS - (BASEY - (stack.length - 1) * H));
      cam += (want - cam) * Math.min(1, d * 6);
      if (this.over) return;
      if (state == 'swing') {
        var sp = speed();
        var a = tilt();
        if (a && a.length > 0 && (a[0] > 0.15 || a[0] < -0.15)) sp *= 1 + Math.min(0.4, Math.abs(a[0]) * 0.4);
        mx += dir * sp * d;
        if (mx < 40) { mx = 40; dir = 1; }
        if (mx > 440 - mw) { mx = 440 - mw; dir = -1; }
      } else if (state == 'fall') {
        fv += 2400 * d; fy += fv * d;
        var ly = topY() - H;
        if (fy >= ly) { fy = ly; land(); }
      }
      this.score = score;
    },
    draw: function () {
      cls(t - flash < 160 ? 0x2a0e18 : 0x0a1024);
      circ(380, 110, 26, 0xe8e4c8); circ(370, 104, 22, 0x0a1024);
      for (var s = 0; s < flakes.length; s++) circ(Math.round(flakes[s][0]), Math.round(flakes[s][1]), 2, 0xc8d4e8);
      // rooftops far away
      var gy = BASEY + 26 + Math.round(cam);
      if (gy < 470) {
        rect(40, gy, 400, 480 - gy, 0x1a2238);
        rect(60, gy - 40, 70, 40, 0x141a2c); rect(350, gy - 54, 60, 54, 0x141a2c);
        rect(370, gy - 74, 14, 22, 0x141a2c);
      }
      // the pile (only what is on the screen)
      for (var i = 0; i < stack.length; i++) {
        var y = BASEY - i * H + Math.round(cam);
        if (y > 470 || y < 60) continue;
        var b = stack[i];
        if (i == 0) { rect(b.x - 10, y, b.w + 20, H, 0x8a5a3a); frame(b.x - 10, y, b.w + 20, H, 0x10141e); }
        else gift(Math.round(b.x), y, Math.round(b.w), b.c, H);
      }
      for (var k = 0; k < debris.length; k++) {
        var p = debris[k];
        if (p.y < 470) rect(Math.round(p.x), Math.round(p.y), Math.max(2, Math.round(p.w)), H, p.c);
      }
      if (!this.over) {
        var ci = stack.length % COLS.length;
        var yy = state == 'fall' ? Math.round(fy) : SWY;
        if (state == 'swing') line(Math.round(mx + mw / 2), 96, Math.round(mx + mw / 2), SWY, 0x5a6478);
        gift(Math.round(mx), yy, Math.round(mw), ci, H);
      }
      text('' + score, 440, 22, 0xffd23a, 2, 2);
      for (var l = 0; l < 3; l++) circ(310 - l * 22, 44, 7, l < lives ? 0xff5a6a : 0x3a404a);
      text('GIFTS ' + (stack.length - 1), 100, 30, 0x8a96a3, 1, 0, false);
      if (msg && t - msgT < 1200) text(msg, 240, 190, this.over ? 0xff5a6a : 0xffffff, 2, 1);
      if (this.over) text('PRESENTS: ' + (stack.length - 1), 240, 240, 0x5aff8a, 1, 1, false);
    },
    touch: function (type, x, y) {
      if (x < 80 && y < 80) return;
      if (type == 'down' || type == 'tap') drop();
    },
    swipe: function (dir) { drop(); },
    key: function (k) { drop(); }
  };
  return G;
})();
