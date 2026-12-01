// CHIMNEY DROP (NEWS, 1 December 2026): today's game for the cube's morning paper.
// Sinterklaas week: a row of Dutch canal houses glides past under the night sky. Tap to drop a present,
// tilt the cube (or the - + keys) to steer it while it falls, and get it into a chimney. The houses go faster
// and the chimneys get narrower. 3 misses and you're out; deliver until the sun comes up (2 minutes).
// The paper's game rules: one object GAME with init / update / draw (+ touch, key, swipe); over + score at the end.
// The top-left corner (0..76) is the paper's quit button: nothing important there.
var GAME = (function () {
  var DROPX = 240, DROPY = 112, NIGHT = 120000;
  var houses, gifts, puffs, flakes, t, lives, score, combo, speed, lastDrop, hitAt, msg, msgAt, wind, delivered;
  var COLS = [0x6b3a2e, 0x4a5a6e, 0x7a5230, 0x3e4f3a, 0x5c3a5a, 0x806040];

  function rnd(a, b) { return a + Math.random() * (b - a); }
  function addHouse(x) {
    var w = Math.floor(rnd(96, 140)), top = Math.floor(rnd(300, 372));
    var cw = Math.max(26, 44 - t / 6000);                     // chimneys get narrower
    var h = { x: x, w: w, top: top, c: COLS[Math.floor(Math.random() * COLS.length)],
      cx: Math.floor(rnd(22, w - 22)), cw: cw, ch: 30, done: false, gable: Math.random() < 0.6 };
    houses.push(h);
    return h;
  }
  function houseAt(x) {
    for (var i = 0; i < houses.length; i++) { var h = houses[i]; if (x >= h.x && x <= h.x + h.w) return h; }
    return null;
  }
  function say(s) { msg = s; msgAt = t; }
  function miss(self) {
    lives--; combo = 0; hitAt = t; tone(150, 200, 80); say('MISS');
    if (lives <= 0) { self.over = true; self.score = score; }
  }
  function drop() {
    if (t - lastDrop < 300) return;
    for (var i = 0; i < gifts.length; i++) if (!gifts[i].landed) return; // one present in the air at a time
    lastDrop = t;
    gifts.push({ x: DROPX, y: DROPY, vx: 0, vy: 0, landed: false, house: null, off: 0, at: t });
    tone(660, 40, 40);
  }

  return {
    name: 'CHIMNEY DROP',
    how: 'Tap to drop a present, tilt to steer it into a chimney. 3 misses and you are out.',
    over: false, score: 0,
    init: function () {
      t = 0; lives = 3; score = 0; combo = 0; speed = 70; lastDrop = -9999; hitAt = -9999; msg = ''; msgAt = -9999; wind = 0; delivered = 0;
      houses = []; gifts = []; puffs = []; flakes = [];
      var x = -20;
      while (x < 560) { var h = addHouse(x); x += h.w + Math.floor(rnd(0, 30)); }
      for (var i = 0; i < 26; i++) flakes.push({ x: Math.random() * 480, y: Math.random() * 480, v: rnd(25, 60), r: Math.random() < 0.3 ? 2 : 1 });
      this.over = false; this.score = 0;
    },
    update: function (dt) {
      if (this.over) return;
      if (dt > 100) dt = 100;
      t += dt;
      speed = 70 + Math.min(110, t / 900);                        // px per second, faster and faster
      wind = t > 30000 ? Math.sin(t / 4000) * Math.min(60, (t - 30000) / 900) : 0;  // gusts after 30 s
      var s = dt / 1000, i;
      // the street glides to the left; new houses come in on the right
      for (i = houses.length - 1; i >= 0; i--) { houses[i].x -= speed * s; if (houses[i].x + houses[i].w < -40) houses.splice(i, 1); }
      var last = houses[houses.length - 1];
      if (last.x + last.w < 520) addHouse(last.x + last.w + Math.floor(rnd(0, 34)));
      // presents: gravity, tilt to steer, wind
      var g = tilt()[0];
      for (i = gifts.length - 1; i >= 0; i--) {
        var p = gifts[i];
        if (p.landed) { p.x = p.house.x + p.off; if (t - p.at > 900) gifts.splice(i, 1); continue; }
        var oy = p.y;
        p.vy += 520 * s;
        p.vx += (g * 520 + wind - p.vx) * Math.min(1, s * 4);
        p.x += p.vx * s; p.y += p.vy * s;
        if (p.x < 20) p.x = 20; if (p.x > 460) p.x = 460;
        var h = houseAt(p.x), cx = 0, ctop = 0;
        if (h) { cx = h.x + h.cx; ctop = h.top - h.ch; }
        if (h && !h.done) {
          if (oy + 10 < ctop && p.y + 10 >= ctop) {                 // reaching the chimney's top
            var d = Math.abs(p.x - cx);
            if (d <= h.cw / 2 - 6) {
              h.done = true; combo = Math.min(5, combo + 1); delivered++;
              var pts = 10 * combo + (d < 5 ? 5 : 0);
              score += pts; this.score = score;
              say(d < 5 ? 'PERFECT +' + pts : '+' + pts);
              tone(880 + combo * 110, 70, 60);
              for (var k = 0; k < 5; k++) puffs.push({ h: h, ox: h.cx + rnd(-6, 6), y: ctop - 4, r: rnd(6, 11), at: t + k * 120 });
              gifts.splice(i, 1); continue;
            }
          }
        }
        var floorY = h ? (Math.abs(p.x - cx) < h.cw / 2 + 8 ? ctop : h.top) : 999;
        if (p.y + 10 >= floorY) {                                   // on a roof or a chimney's rim: a miss
          p.landed = true; p.house = h; p.off = p.x - h.x; p.y = floorY - 10; p.at = t;
          miss(this); if (this.over) return; continue;
        }
        if (p.y > 470) { gifts.splice(i, 1); miss(this); if (this.over) return; }
      }
      for (i = puffs.length - 1; i >= 0; i--) if (t - puffs[i].at > 1400) puffs.splice(i, 1);
      for (i = 0; i < flakes.length; i++) {
        var f = flakes[i];
        f.y += f.v * s; f.x += (wind * 0.6 - speed * 0.25) * s;
        if (f.y > 480) { f.y = -4; f.x = Math.random() * 520; }
        if (f.x < -6) f.x += 490;
        if (f.x > 486) f.x -= 490;
      }
      if (t >= NIGHT) { this.over = true; score += lives * 25; this.score = score; say('SUNRISE!'); tone(1320, 200, 60); }
      this.score = score;
    },
    draw: function () {
      var k = t / NIGHT, i;                                         // 0 = midnight, 1 = sunrise
      var dawn = k > 0.8 ? (k - 0.8) / 0.2 : 0;
      var sky = (Math.round(14 + 40 * dawn) << 16) | (Math.round(18 + 30 * dawn) << 8) | Math.round(40 + 40 * dawn);
      cls(sky);
      if (dawn > 0) fade(30, 400, 420, 80, 0xff9a4a, dawn * 0.5);
      // the moon crosses the sky: the night's clock
      var mx = 420 - 340 * k, my = 150 - Math.sin(k * 3.14159) * 70;
      circ(mx, my, 20, 0xf4ecc8); circ(mx + 8, my - 5, 17, sky);
      // the present dropper: a rope and a hook at the top
      line(DROPX, 0, DROPX, DROPY - 14, 0x8a96a3);
      ring(DROPX, DROPY - 10, 6, 0x8a96a3, 2);
      var ready = true;
      for (i = 0; i < gifts.length; i++) if (!gifts[i].landed) ready = false;
      if (ready && !this.over) {
        rect(DROPX - 10, DROPY - 4, 20, 20, 0xd8323a); rect(DROPX - 2, DROPY - 4, 4, 20, 0xffd23a); rect(DROPX - 10, DROPY + 4, 20, 4, 0xffd23a);
      }
      // the houses: Dutch canal houses with step gables, lit windows and a chimney each
      for (i = 0; i < houses.length; i++) {
        var h = houses[i], x = h.x;
        if (x > 490 || x + h.w < -10) continue;
        var cx = x + h.cx;
        rect(cx - h.cw / 2, h.top - h.ch, h.cw, h.ch, 0x5a3028);   // chimney
        rect(cx - h.cw / 2 - 3, h.top - h.ch - 5, h.cw + 6, 6, h.done ? 0xffd23a : 0x3a2018);
        rect(x, h.top, h.w, 480 - h.top, h.c);
        if (h.gable) {
          var gx = cx < x + h.w / 2 ? x + h.w * 0.55 : x + h.w * 0.08, gw = h.w * 0.37;
          rect(gx, h.top - 16, gw, 17, h.c); rect(gx + gw * 0.2, h.top - 30, gw * 0.6, 15, h.c);
        }
        var wc = h.done ? 0xffd23a : 0x8a7a3a;
        for (var r = 0; r < 3; r++) {
          var wy = h.top + 22 + r * 46;
          if (wy > 450) break;
          rect(x + h.w * 0.18, wy, h.w * 0.22, 28, wc); rect(x + h.w * 0.6, wy, h.w * 0.22, 28, wc);
        }
      }
      // smoke puffs from chimneys that got a present
      for (i = 0; i < puffs.length; i++) {
        var q = puffs[i], a = t - q.at;
        if (a < 0) continue;
        circ(q.h.x + q.ox + a / 60, q.y - a / 18, q.r + a / 200, 0xb8c0c8);
      }
      // presents in the air (and the ones that landed on a roof)
      for (i = 0; i < gifts.length; i++) {
        var p = gifts[i], c = p.landed ? 0x803038 : 0xd8323a;
        rect(p.x - 10, p.y - 10, 20, 20, c); rect(p.x - 2, p.y - 10, 4, 20, 0xffd23a); rect(p.x - 10, p.y - 2, 20, 4, 0xffd23a);
      }
      for (i = 0; i < flakes.length; i++) { if (flakes[i].r > 1) circ(flakes[i].x, flakes[i].y, 2, 0xe8eef4); else pset(flakes[i].x, flakes[i].y, 0xe8eef4); }
      // score, lives (presents left), combo, wind
      text('' + score, 440, 24, 0xffd23a, 2, 2);
      for (var l = 0; l < 3; l++) {
        var lc = l < lives ? 0xd8323a : 0x3a404a;
        rect(420 - l * 26, 76, 16, 16, lc);
      }
      if (combo > 1) text('X' + combo, 440, 100, 0x45f0ff, 1, 2, false);
      if (wind > 8 || wind < -8) text(wind > 0 ? 'WIND >>' : '<< WIND', 240, 34, 0x8a96a3, 1, 1, false);
      if (t - msgAt < 900) text(msg, 240, 200, msg == 'MISS' ? 0xff5a6a : 0xffffff, 2, 1);
      else if (t < 3500) { text('TAP TO DROP', 240, 190, 0xffffff, 2, 1); text('TILT TO STEER', 240, 236, 0xffffff, 1, 1, false); }
      if (t - hitAt < 300) fade(0, 0, 480, 480, 0xff0000, 0.15);
    },
    touch: function (type, x, y) { if (type == 'down') drop(); },
    swipe: function (dir) { drop(); },
    key: function (k) {
      if (k == 'ok') { drop(); return; }
      for (var i = 0; i < gifts.length; i++) if (!gifts[i].landed) { gifts[i].x += k == 'prev' ? -24 : 24; return; }
      drop();
    }
  };
})();
