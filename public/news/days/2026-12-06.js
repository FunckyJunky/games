// THIN ICE (NEWS, 6 December 2026): today's game for the cube's morning paper.
// A penguin skates on a frozen pond and never stops gliding: tilt the cube (or hold a finger where to go) to turn.
// Every patch of ice it crosses cracks; cross a cracked patch again and it breaks: splash! Cracks freeze over
// again after a while. Pick up the pepernoten (and the gold ones, quick!). Faster and faster; 3 lives, 2 minutes.
// The paper's game rules: one object GAME with init / update / draw (+ touch, key); set over + score at the end.
// The top-left corner (0..76) is the paper's quit button: nothing important there.
var GAME = (function () {
  var N = 7, T = 48, X0 = 72, Y0 = 96, ROUND = 120000;
  var ICE = 0xa9d9ef, ICE2 = 0x9dd0ea, WATER = 0x0b3557, NIGHT = 0x0a1422, SNOW = 0xe6eef5;
  var tiles, px, py, ang, cur, t, lives, score, snacks, trail, splashAt, sx, sy, safeUntil, tx, ty, touching, pops, got, msgAt, msg;
  function mix(a, b, k) {
    k = k < 0 ? 0 : k > 1 ? 1 : k;
    var r = (a >> 16) & 255, g = (a >> 8) & 255, bl = a & 255;
    return (Math.round(r + (((b >> 16) & 255) - r) * k) << 16) | (Math.round(g + (((b >> 8) & 255) - g) * k) << 8) | Math.round(bl + ((b & 255) - bl) * k);
  }
  function speed() { return 82 + Math.min(80, t * 0.0007); }        // px per second
  function healT() { return 6500 + Math.min(5500, t * 0.045); }     // cracks take longer to freeze over
  function tileAt(x, y) {
    var c = Math.floor((x - X0) / T), r = Math.floor((y - Y0) / T);
    if (c < 0 || r < 0 || c >= N || r >= N) return -1;
    return r * N + c;
  }
  function cx(i) { return X0 + (i % N) * T + T / 2; }
  function cy(i) { return Y0 + Math.floor(i / N) * T + T / 2; }
  function placeSnack(gold) {
    var tries = 0, i;
    do { i = Math.floor(Math.random() * N * N); tries++; }
    while (tries < 60 && (tiles[i].s != 0 || i == cur || taken(i) || Math.abs(cx(i) - px) + Math.abs(cy(i) - py) < 100));
    snacks.push({ i: i, x: cx(i), y: cy(i), gold: gold, at: t });
  }
  function taken(i) { for (var k = 0; k < snacks.length; k++) if (snacks[k].i == i) return true; return false; }
  function respawn() {
    // the solid patch furthest from any hole, facing the middle of the pond
    var best = 24, bestD = -1;
    for (var i = 0; i < N * N; i++) {
      if (tiles[i].s != 0) continue;
      var d = 999;
      for (var j = 0; j < N * N; j++) if (tiles[j].s != 0) { var e = Math.abs(cx(i) - cx(j)) + Math.abs(cy(i) - cy(j)); if (e < d) d = e; }
      d -= (Math.abs(cx(i) - 240) + Math.abs(cy(i) - 264)) * 0.2;
      if (d > bestD) { bestD = d; best = i; }
    }
    px = cx(best); py = cy(best); cur = best;
    if (tiles[best].s == 0) { tiles[best].s = 1; tiles[best].at = t; }
    ang = Math.atan2(264 - py, 240 - px); if (Math.abs(264 - py) + Math.abs(240 - px) < 10) ang = -Math.PI / 2;
    safeUntil = t + 1800; trail = [];
  }
  return {
    name: 'THIN ICE',
    how: 'Tilt to turn. Cracked ice breaks if you skate on it again!',
    over: false, score: 0,
    init: function () {
      tiles = []; for (var i = 0; i < N * N; i++) tiles.push({ s: 0, at: 0, k: Math.random() * 6.28 });
      t = 0; lives = 3; score = 0; snacks = []; pops = []; got = 0; splashAt = -9999; sx = -1; touching = false; msgAt = -9999; msg = '';
      px = 240; py = Y0 + T * 6 + T / 2; ang = -Math.PI / 2; cur = tileAt(px, py); tiles[cur].s = 1; tiles[cur].at = 0;
      safeUntil = 1500; trail = [];
      placeSnack(false); placeSnack(false);
      this.over = false; this.score = 0;
    },
    update: function (dt) {
      if (this.over) return;
      if (dt > 100) dt = 100;
      t += dt;
      var i, o;
      // the ice freezes over again: holes become cracks, cracks become solid
      for (i = 0; i < N * N; i++) {
        o = tiles[i];
        if (o.s == 2 && t - o.at > 9000) { o.s = 1; o.at = t; }
        else if (o.s == 1 && i != cur && t - o.at > healT()) o.s = 0;
      }
      for (i = pops.length - 1; i >= 0; i--) if (t - pops[i].at > 700) pops.splice(i, 1);
      if (t >= ROUND) { this.over = true; score += lives * 25; this.score = score; beep('ok'); return; }
      if (t - splashAt < 900) return;                 // still in the water
      if (splashAt > 0 && t - splashAt >= 900 && sx >= 0) { sx = -1; respawn(); }
      // turning: tilt left / right, or towards the finger
      var turn = 0;
      if (touching) {
        var want = Math.atan2(ty - py, tx - px), d = want - ang;
        while (d > Math.PI) d -= 2 * Math.PI; while (d < -Math.PI) d += 2 * Math.PI;
        turn = d > 0.08 ? 1 : d < -0.08 ? -1 : d * 10;
      } else {
        var g = tilt()[0];
        if (Math.abs(g) > 0.05) turn = Math.max(-1, Math.min(1, g * 2.4));
      }
      ang += turn * 3.4 * dt / 1000;
      var v = speed() * dt / 1000;
      px += Math.cos(ang) * v; py += Math.sin(ang) * v;
      // bounce off the snow banks
      if (px < X0 + 8) { px = X0 + 8; ang = Math.PI - ang; tone(300, 40, 40); }
      if (px > X0 + N * T - 8) { px = X0 + N * T - 8; ang = Math.PI - ang; tone(300, 40, 40); }
      if (py < Y0 + 8) { py = Y0 + 8; ang = -ang; tone(300, 40, 40); }
      if (py > Y0 + N * T - 8) { py = Y0 + N * T - 8; ang = -ang; tone(300, 40, 40); }
      trail.push(px, py); if (trail.length > 36) trail.splice(0, 2);
      // a new patch of ice under the skates
      var now = tileAt(px, py);
      if (now >= 0 && now != cur) {
        o = tiles[now];
        if (o.s == 0) { o.s = 1; o.at = t; tone(900 + Math.random() * 300, 15, 25); }
        else if (t < safeUntil) { o.at = t; }
        else {
          o.s = 2; o.at = t; lives--; splashAt = t; sx = px; sy = py; tone(160, 260, 90); beep('thud');
          msg = 'SPLASH'; msgAt = t;
          if (lives <= 0) { this.over = true; this.score = score; return; }
        }
        cur = now;
      }
      // pepernoten
      for (i = snacks.length - 1; i >= 0; i--) {
        o = snacks[i];
        if (o.gold && t - o.at > 6000) { snacks.splice(i, 1); continue; }
        if (tiles[o.i].s == 2) { snacks.splice(i, 1); placeSnack(false); continue; }
        var dx = o.x - px, dy = o.y - py;
        if (dx * dx + dy * dy < 22 * 22) {
          var pts = o.gold ? 40 : 10; score += pts; got++;
          pops.push({ x: o.x, y: o.y, at: t, s: '+' + pts });
          tone(o.gold ? 1568 : 1175, 50, 60); if (o.gold) tone(2093, 60, 50);
          snacks.splice(i, 1);
          if (!o.gold) placeSnack(false);
          if (got % 5 == 0) { placeSnack(true); msg = 'GOLD'; msgAt = t; }
        }
      }
      while (snacks.length < 2) placeSnack(false);
      this.score = score;
    },
    draw: function () {
      cls(NIGHT);
      // the snow bank and the pond
      rect(X0 - 14, Y0 - 14, N * T + 28, N * T + 28, SNOW);
      rect(X0, Y0, N * T, N * T, ICE);
      var i, o, x, y;
      for (i = 0; i < N * N; i++) {
        o = tiles[i]; x = cx(i); y = cy(i);
        if (o.s == 0) { if ((i % N + Math.floor(i / N)) % 2 == 0) rect(x - 24, y - 24, T, T, ICE2); continue; }
        if (o.s == 2) {
          rect(x - 22, y - 22, 44, 44, 0x6f9fbf);
          circ(x, y, 21, WATER);
          ring(x, y, 8 + ((t - o.at) / 60) % 12, 0x2a6a96, 2);
          continue;
        }
        // a crack: dark at first, fading as it freezes over
        var k = (t - o.at) / healT(), c = mix(0x24506e, ICE, k * k), a = o.k;
        if ((i % N + Math.floor(i / N)) % 2 == 0) rect(x - 24, y - 24, T, T, ICE2);
        line(x - 20 * Math.cos(a), y - 20 * Math.sin(a), x + 20 * Math.cos(a), y + 20 * Math.sin(a), c);
        line(x, y, x + 18 * Math.cos(a + 2), y + 18 * Math.sin(a + 2), c);
        line(x + 9 * Math.cos(a), y + 9 * Math.sin(a), x + 9 * Math.cos(a) + 12 * Math.cos(a - 1.3), y + 9 * Math.sin(a) + 12 * Math.sin(a - 1.3), c);
        if (k < 0.5) line(x, y, x + 16 * Math.cos(a - 2.3), y + 16 * Math.sin(a - 2.3), c);
      }
      // skate marks
      for (i = 2; i < trail.length; i += 2) line(trail[i - 2], trail[i - 1], trail[i], trail[i + 1], 0xf2fbff);
      // pepernoten (and gold ones that melt away)
      for (i = 0; i < snacks.length; i++) {
        o = snacks[i];
        if (o.gold) {
          var left = 6000 - (t - o.at);
          if (left > 1500 || Math.floor(t / 120) % 2) { circ(o.x, o.y, 12, 0xffc92e); ring(o.x, o.y, 12, 0x9a6a00, 2); circ(o.x - 3, o.y - 4, 3, 0xfff2b0); }
        } else {
          circ(o.x, o.y + 2, 10, 0x6b3b16); circ(o.x, o.y, 10, 0xb8722e); circ(o.x - 3, o.y - 3, 2, 0x7a4218); circ(o.x + 4, o.y + 2, 2, 0x7a4218);
        }
      }
      // the penguin (or the splash)
      if (t - splashAt < 900 && sx >= 0) {
        var s = (t - splashAt) / 900;
        ring(sx, sy, 8 + s * 30, 0xd8f3ff, 3); ring(sx, sy, 4 + s * 16, 0xd8f3ff, 2);
        for (i = 0; i < 6; i++) { var b = i * 1.047; circ(sx + Math.cos(b) * (6 + s * 26), sy + Math.sin(b) * (6 + s * 26) - 14 * Math.sin(s * 3.14), 3, 0xffffff); }
      } else {
        var blink = t < safeUntil && Math.floor(t / 110) % 2;
        var ca = Math.cos(ang), sa = Math.sin(ang);
        circ(px - ca * 3, py - sa * 3 + 3, 14, 0x061018);
        circ(px, py, 14, blink ? 0x5f7d93 : 0x1b2633);
        circ(px + ca * 5, py + sa * 5, 8, 0xffffff);
        thick(px + ca * 12, py + sa * 12, px + ca * 20, py + sa * 20, 4, 0xff9a1f);
        circ(px + ca * 6 - sa * 6, py + sa * 6 + ca * 6, 2, 0x000000);
        circ(px + ca * 6 + sa * 6, py + sa * 6 - ca * 6, 2, 0x000000);
        thick(px - sa * 12, py + ca * 12, px + sa * 12, py - ca * 12, 3, 0xe0342f);       // a red scarf
      }
      for (i = 0; i < pops.length; i++) { o = pops[i]; text(o.s, o.x, o.y - 30 - (t - o.at) / 25, 0xffe680, 1, 1); }
      // score, lives, time
      text('' + score, 440, 22, 0xffe680, 2, 2);
      for (i = 0; i < 3; i++) circ(104 + i * 24, 52, 8, i < lives ? 0xff5a6a : 0x2a3442);
      var left2 = Math.max(0, Math.ceil((ROUND - t) / 1000));
      text(left2 + ' S', 240, 22, left2 <= 10 ? 0xff5a6a : 0xcfe6f5, 2, 1);
      if (t < 3000) { fade(90, 230, 300, 56, 0x000000, 0.55); text('TILT TO TURN', 240, 240, 0xffffff, 2, 1); }
      else if (t - msgAt < 900) text(msg, 240, 240, msg == 'GOLD' ? 0xffc92e : 0xffffff, 2, 1);
    },
    touch: function (type, x, y) {
      if (type == 'down' || type == 'move') { touching = true; tx = x; ty = y; }
      if (type == 'up') touching = false;
      if (type == 'tap') { touching = false; ang = Math.atan2(y - py, x - px); }
    },
    key: function (k) {
      if (k == 'prev') { ang -= Math.PI / 4; return true; }
      if (k == 'next') { ang += Math.PI / 4; return true; }
      return false;
    }
  };
})();
