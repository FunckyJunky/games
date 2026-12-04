// LAUNCH WINDOW (NEWS, 4 December 2026): today's game for the cube's morning paper.
// Amazon booked 120 rocket launches for its satellite network, so the sky above Earth is getting busy.
// Your rocket waits on the pad. Tap (or - +) to hop it up one orbit lane at a time, through the satellites and
// space junk that race across each lane, and tilt to slide left and right. Reach the top orbit to drop your
// satellite. Every satellite you deliver makes the traffic faster. Fuel runs out if you wait too long.
// 3 crashes and the launch season is over.
// The paper's game rules: one object GAME with init / update / draw (+ touch, swipe, key); set over + score at the end.
// The top-left corner (0..76) is the paper's quit button: nothing important there.
var GAME = (function () {
  var LANES = 6, PADY = 420, STEP = 45, TOPY = PADY - (LANES + 1) * STEP; // TOPY = 105, the target orbit
  var FUEL = 9000;
  var lanes, row, ry, rx, lives, score, level, fuel, delivered, t, flash, boomX, boomY, boomT, msg, msgT, downT, G, stars = [];
  for (var s = 0; s < 30; s++) stars.push([36 + Math.floor(Math.random() * 408), 40 + Math.floor(Math.random() * 400), Math.random() < 0.3 ? 0x8a96a3 : 0x3a4256]);
  function laneY(k) { return PADY - k * STEP; }
  function makeLanes() {
    lanes = [];
    for (var k = 1; k <= LANES; k++) {
      var dir = k % 2 ? 1 : -1;
      var sp = (38 + k * 9 + Math.random() * 18) * (1 + level * 0.14);
      var n = k == 3 || k == 6 ? 2 : 3;
      if (level >= 4 && n == 2) n = 3;
      var items = [], gapw = 600 / n, off = Math.random() * gapw;
      for (var i = 0; i < n; i++) {
        var junk = (k + i) % 3 == 0;
        items.push({ x: -60 + off + i * gapw, w: junk ? 24 : 54, junk: junk });
      }
      lanes.push({ dir: dir, sp: sp, items: items });
    }
  }
  function newRocket() { row = 0; ry = PADY; rx = 240; fuel = FUEL; }
  function say(m) { msg = m; msgT = t; }
  function crash() {
    lives--; boomX = rx; boomY = ry; boomT = t; flash = t;
    tone(110, 380, 90);
    if (lives <= 0) { G.over = true; G.score = score; say('SEASON OVER'); return; }
    say('CRASH!');
    newRocket();
  }
  function hop() {
    if (G.over) return;
    row++; score += 5; tone(330 + row * 70, 60, 40);
    if (row > LANES) {
      delivered++; level++; score += 40 + level * 10;
      tone(880, 160, 60); say('SATELLITE UP!');
      makeLanes(); newRocket();
    }
    G.score = score;
  }
  function hit() {
    if (row < 1 || row > LANES) return false;
    if (Math.abs(ry - laneY(row)) > 14) return false;
    var L = lanes[row - 1];
    for (var i = 0; i < L.items.length; i++) {
      var it = L.items[i];
      if (Math.abs(it.x - rx) < it.w / 2 + 12) return true;
    }
    return false;
  }
  function drawSat(x, y, it) {
    if (it.junk) {
      circ(x, y, 11, 0x5a5048); circ(x - 3, y - 3, 4, 0x7a6e62);
      return;
    }
    rect(x - 27, y - 7, 18, 14, 0x3a6ad0); rect(x + 9, y - 7, 18, 14, 0x3a6ad0);
    rect(x - 9, y - 10, 18, 20, 0xc8ccd4);
    circ(x, y - 12, 4, 0xffd23a);
  }
  function drawRocket(x, y) {
    rect(x - 9, y - 22, 18, 34, 0xe8ecf2);
    thick(x - 9, y - 22, x, y - 38, 3, 0xff5a6a); thick(x + 9, y - 22, x, y - 38, 3, 0xff5a6a);
    thick(x - 9, y + 4, x - 17, y + 16, 4, 0xff5a6a); thick(x + 9, y + 4, x + 17, y + 16, 4, 0xff5a6a);
    circ(x, y - 10, 4, 0x45f0ff);
    var f = Math.floor(t / 70) % 2 ? 10 : 15;
    if (row > 0 || Math.abs(ry - PADY) > 2) thick(x, y + 14, x, y + 14 + f, 6, 0xffa23a);
  }
  G = {
    name: 'LAUNCH WINDOW',
    how: 'Tap to hop your rocket up through the satellite lanes. Tilt to dodge. Reach orbit!',
    over: false, score: 0,
    init: function () {
      lives = 3; score = 0; level = 0; delivered = 0; t = 0; flash = -9999; boomT = -9999; msg = 'TAP TO LAUNCH'; msgT = 0; downT = -9999;
      makeLanes(); newRocket();
      this.over = false; this.score = 0;
    },
    update: function (dt) {
      t += dt;
      var d = dt / 1000;
      for (var k = 0; k < lanes.length; k++) {
        var L = lanes[k];
        for (var i = 0; i < L.items.length; i++) {
          var it = L.items[i];
          it.x += L.dir * L.sp * d;
          if (it.x > 540) it.x -= 600;
          if (it.x < -60) it.x += 600;
        }
      }
      if (this.over) return;
      var target = laneY(row);
      ry += (target - ry) * Math.min(1, d * 14);
      var a = tilt();
      if (a && a.length > 0) {
        var ax = a[0];
        if (ax > 0.08 || ax < -0.08) rx += ax * 420 * d;
      }
      if (rx < 70) rx = 70;
      if (rx > 410) rx = 410;
      if (row > 0) {
        fuel -= dt;
        if (fuel <= 0) { say('OUT OF FUEL'); crash(); return; }
      }
      if (hit()) crash();
      this.score = score;
    },
    draw: function () {
      cls(t - flash < 160 ? 0x3a1018 : 0x070b18);
      for (var s = 0; s < stars.length; s++) circ(stars[s][0], stars[s][1], 1, stars[s][2]);
      // the target orbit, with the satellites already delivered
      rect(40, TOPY - 2, 400, 4, 0x2a5a3a);
      var shown = Math.min(delivered, 8);
      for (var n = 0; n < shown; n++) circ(120 + n * 34, TOPY - 16, 5, 0x5aff8a);
      text('ORBIT', 240, TOPY + 4, 0x5aff8a, 1, 1, false);
      // the lanes
      for (var k = 1; k <= LANES; k++) {
        var y = laneY(k);
        line(40, y + 22, 440, y + 22, 0x141a2c);
        var L = lanes[k - 1];
        for (var i = 0; i < L.items.length; i++) {
          var it = L.items[i];
          if (it.x > 34 && it.x < 446) drawSat(Math.round(it.x), y, it);
        }
      }
      // the launch pad and Earth's edge
      rect(40, PADY + 22, 400, 18, 0x1a3a6a);
      rect(rx - 26, PADY + 16, 52, 6, 0x5a6478);
      if (!this.over) drawRocket(Math.round(rx), Math.round(ry));
      if (t - boomT < 600) {
        var r = 10 + Math.floor((t - boomT) / 12);
        ring(Math.round(boomX), Math.round(boomY), r, 0xffa23a, 4);
        ring(Math.round(boomX), Math.round(boomY), Math.floor(r / 2), 0xffd23a, 3);
      }
      // fuel bar on the right
      var fh = Math.max(0, Math.floor(200 * fuel / FUEL));
      rect(446, 160, 10, 200, 0x1c2232);
      rect(446, 360 - fh, 10, fh, fuel < 3000 ? 0xff5a6a : 0xffd23a);
      // score and lives
      text('' + score, 440, 22, 0xffd23a, 2, 2);
      for (var l = 0; l < 3; l++) circ(300 - l * 22, 44, 7, l < lives ? 0xff5a6a : 0x3a404a);
      text('LV ' + (level + 1), 120, 30, 0x8a96a3, 1, 0, false);
      if (msg && t - msgT < 1400) text(msg, 240, 238, this.over ? 0xff5a6a : 0xffffff, 2, 1);
      if (this.over) text('SATELLITES: ' + delivered, 240, 290, 0x5aff8a, 1, 1, false);
    },
    touch: function (type, x, y) {
      if (type == 'down') { downT = t; hop(); }
      else if (type == 'tap' && t - downT > 400) hop();
    },
    swipe: function (dir) { if (dir == 'up') hop(); },
    key: function (k) { if (k == 'prev' || k == 'next' || k == 'ok') hop(); }
  };
  return G;
})();
