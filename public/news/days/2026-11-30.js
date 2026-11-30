// FOG LANDING (NEWS, 30 November 2026): today's game for the cube's morning paper.
// Fly through the fog over Schiphol: tilt the cube (or drag) to steer. Fly over the runway lights for points,
// dodge birds and other planes. The fog gets thicker the longer you fly. 3 lives.
// The paper's game rules: one object GAME with init / update / draw (+ touch, key); set over + score at the end.
// The top-left corner (0..76) is the paper's quit button: nothing important there.
var GAME = (function () {
  var FOGC = 0x23272e, SKY = 0x14171c;
  var px, vx, things, nextAt, t, lives, score, dist, hitAt, view, target, puffs, flash, lights;
  function mixc(c, k) {             // a colour, k of the way into the fog (0 = clear, 1 = gone)
    k = k < 0 ? 0 : k > 1 ? 1 : k;
    var r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255, fr = (FOGC >> 16) & 255, fg = (FOGC >> 8) & 255, fb = FOGC & 255;
    return (Math.round(r + (fr - r) * k) << 16) | (Math.round(g + (fg - g) * k) << 8) | Math.round(b + (fb - b) * k);
  }
  function fogAt(x, y) { var dx = x - px, dy = y - 392, d = Math.sqrt(dx * dx + dy * dy); return (d - view * 0.45) / (view * 0.55); }
  function add() {
    var r = Math.random(), x = 50 + Math.random() * 380;
    if (r < 0.45) {                                   // a row of runway lights
      var n = 3 + Math.floor(Math.random() * 3);
      for (var i = 0; i < n; i++) things.push({ k: 'light', x: x, y: -20 - i * 34, r: 7 });
    } else if (r < 0.75) things.push({ k: 'bird', x: x, y: -20, r: 16, w: Math.random() * 6 });
    else things.push({ k: 'plane', x: x, y: -40, r: 26, dx: (Math.random() - 0.5) * 60 });
  }
  return {
    name: 'FOG LANDING',
    how: 'Tilt to steer through the fog. Lights = points, birds and planes = ouch.',
    over: false, score: 0,
    init: function () {
      px = 240; vx = 0; things = []; nextAt = 600; t = 0; lives = 3; score = 0; dist = 0; hitAt = -9999; view = 330; target = -1; flash = []; lights = 0;
      puffs = []; for (var i = 0; i < 14; i++) puffs.push({ x: Math.random() * 480, y: Math.random() * 480, r: 40 + Math.random() * 70, v: 20 + Math.random() * 30 });
      this.over = false; this.score = 0;
    },
    update: function (dt) {
      if (this.over) return;
      t += dt; dist += dt;
      var speed = 150 + Math.min(170, t / 220);                 // px per second, faster and faster
      view = Math.max(120, 330 - t / 260);                      // the fog closes in
      // steering: tilt (gravity x), or a finger
      if (target >= 0) px += Math.max(-dt * 0.8, Math.min(dt * 0.8, target - px));
      else { var g = tilt()[0]; vx += (g * 1.6 - vx) * Math.min(1, dt / 120); px += vx * dt * 0.45; }
      px = px < 40 ? 40 : px > 440 ? 440 : px;
      if (t >= nextAt) { add(); nextAt = t + Math.max(380, 1100 - t / 60); }
      for (var i = things.length - 1; i >= 0; i--) {
        var o = things[i];
        o.y += speed * dt / 1000;
        if (o.k == 'plane') o.x += o.dx * dt / 1000;
        if (o.k == 'bird') o.x += Math.sin((t + o.w * 900) / 300) * dt * 0.05;
        var dx = o.x - px, dy = o.y - 392;
        if (Math.abs(dy) < o.r + 16 && Math.abs(dx) < o.r + 22) {
          if (o.k == 'light') { score += 10; lights++; tone(1200 + (lights % 5) * 120, 30, 50); flash.push({ x: o.x, y: o.y, at: t }); things.splice(i, 1); continue; }
          if (t - hitAt > 1200) {
            lives--; hitAt = t; tone(140, 220, 90);
            if (lives <= 0) { this.over = true; this.score = score + Math.floor(dist / 1000); return; }
          }
        }
        if (o.y > 520) things.splice(i, 1);
      }
      for (var p = 0; p < puffs.length; p++) { puffs[p].y += puffs[p].v * dt / 1000 + speed * dt / 4000; if (puffs[p].y - puffs[p].r > 480) { puffs[p].y = -puffs[p].r; puffs[p].x = Math.random() * 480; } }
      for (var f = flash.length - 1; f >= 0; f--) if (t - flash[f].at > 400) flash.splice(f, 1);
      this.score = score + Math.floor(dist / 1000);
    },
    draw: function () {
      cls(SKY);
      // the runway centre line far below, rushing past
      var off = (t * 0.3) % 60;
      for (var y = -60 + off; y < 480; y += 60) rect(236, y, 8, 28, mixc(0x5a6270, fogAt(240, y)));
      // things, fading into the fog with distance from the plane
      for (var i = 0; i < things.length; i++) {
        var o = things[i], k = fogAt(o.x, o.y);
        if (k >= 1) continue;
        if (o.k == 'light') { circ(o.x, o.y, o.r, mixc(0xffd23a, k)); circ(o.x, o.y, 3, mixc(0xffffff, k)); }
        else if (o.k == 'bird') {
          var fl = Math.sin(t / 90 + o.w) * 8, c = mixc(0xe8e8e8, k);
          thick(o.x - 16, o.y - 4 + fl, o.x, o.y + 4, 3, c); thick(o.x, o.y + 4, o.x + 16, o.y - 4 + fl, 3, c);
        } else {
          var pc = mixc(0xff5a6a, k);
          thick(o.x, o.y - 26, o.x, o.y + 26, 7, pc); thick(o.x - 26, o.y + 4, o.x + 26, o.y + 4, 6, pc); thick(o.x - 10, o.y - 20, o.x + 10, o.y - 20, 4, pc);
          if (Math.floor(t / 300) % 2) circ(o.x, o.y + 28, 3, mixc(0xffffff, k));
        }
      }
      for (var f = 0; f < flash.length; f++) ring(flash[f].x, flash[f].y, 8 + (t - flash[f].at) / 12, 0xffd23a, 2);
      // drifting fog banks
      for (var p = 0; p < puffs.length; p++) { var q = puffs[p]; circ(q.x, q.y, q.r, mixc(0x3a404a, 0.35 + 0.4 * (1 - view / 330))); }
      // the fog wall: darker rings around what you can still see
      for (var r = 0; r < 4; r++) ring(px, 392, view * (0.75 + r * 0.25), FOGC, view * 0.25);
      // our plane
      var blink = t - hitAt < 1200 && Math.floor(t / 100) % 2, c2 = blink ? 0xff5a6a : 0xffffff, bank = vx * 6;
      thick(px, 368, px, 416, 8, c2); thick(px - 30, 396 - bank, px + 30, 396 + bank, 7, c2); thick(px - 12, 414, px + 12, 414, 5, c2);
      circ(px, 372, 4, 0x45f0ff);
      // score, lives, how far
      text('' + this.score, 440, 20, 0xffd23a, 2, 2);
      for (var l = 0; l < 3; l++) { var lc = l < lives ? 0xff5a6a : 0x3a404a; circ(388 - l * 22, 84, 7, lc); }
      text((Math.floor(dist / 100) / 10).toFixed(1) + ' KM', 440, 98, 0x8a96a3, 1, 2, false);
      if (t < 2500) text('TILT TO STEER', 240, 200, 0xffffff, 2, 1);
    },
    touch: function (type, x, y) { if (type == 'down' || type == 'move') target = x; if (type == 'up') target = -1; },
    key: function (k) { if (k == 'prev') px -= 40; if (k == 'next') px += 40; }
  };
})();
