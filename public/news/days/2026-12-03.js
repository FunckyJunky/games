// SHOE NIGHT (NEWS, 3 December 2026): today's game for the cube's morning paper.
// Two nights before Sinterklaas: wooden shoes pop up by the fireplace, each with a carrot for the horse.
// Tap a shoe before its time runs out to fill it with a present. Don't wake the sleeping cats!
// A missed shoe or a woken cat costs a life. 3 lives, and the shoes come faster and faster.
// The paper's game rules: one object GAME with init / update / draw (+ touch, key); set over + score at the end.
// The top-left corner (0..76) is the paper's quit button: nothing important there.
var GAME = (function () {
  var XS = [130, 240, 350], YS = [196, 300, 404];
  var cells, t, lives, score, combo, nextAt, hitAt, cursor, pops, filled, stars;
  var SHOE = 0xd9a35b, SHOE_D = 0x8a5a2a, GOLD = 0xffd23a, CAT = 0x8a8f9c;
  function free() {
    var list = [];
    for (var i = 0; i < 9; i++) if (cells[i].k == 0 && t - cells[i].at > 250) list.push(i);
    return list;
  }
  function spawn() {
    var list = free();
    if (!list.length) return;
    var i = list[Math.floor(Math.random() * list.length)], r = Math.random(), c = cells[i];
    var catChance = Math.min(0.3, 0.12 + t / 400000);
    c.at = t;
    if (r < catChance) { c.k = 2; c.life = 1700; }
    else {
      c.k = 1; c.gold = Math.random() < 0.08;
      c.life = Math.max(950, 2400 - t / 55);
      if (c.gold) c.life *= 0.7;
    }
  }
  function lose(i, why) {
    lives--; hitAt = t; combo = 0;
    tone(why == 'cat' ? 520 : 150, 220, 90);
    if (why == 'cat') tone(380, 160, 70);
    pops.push({ x: XS[i % 3], y: YS[Math.floor(i / 3)] - 40, s: why == 'cat' ? 'MEOW!' : 'MISSED', c: 0xff5a6a, at: t });
  }
  function hit(i) {
    var c = cells[i];
    if (c.k == 1) {
      combo++;
      var pts = (c.gold ? 50 : 10) + Math.min(20, (combo - 1) * 2);
      score += pts; filled++;
      tone(c.gold ? 1500 : 900 + Math.min(8, combo) * 60, 40, 60);
      pops.push({ x: XS[i % 3], y: YS[Math.floor(i / 3)] - 40, s: '+' + pts, c: c.gold ? GOLD : 0x7dffa0, at: t });
      c.k = 3; c.at = t;
    } else if (c.k == 2) {
      c.k = 0; c.at = t;
      lose(i, 'cat');
    }
  }
  function cellAt(x, y) {
    for (var i = 0; i < 9; i++) {
      var dx = x - XS[i % 3], dy = y - YS[Math.floor(i / 3)];
      if (dx > -52 && dx < 52 && dy > -60 && dy < 48) return i;
    }
    return -1;
  }
  function drawShoe(x, y, col, dark) {
    rect(x - 34, y - 6, 52, 26, col);
    circ(x + 18, y + 7, 13, col);
    circ(x - 30, y + 7, 13, col);
    rect(x - 26, y - 8, 24, 8, dark);
    circ(x - 14, y - 4, 10, dark);
    line(x - 40, y + 20, x + 28, y + 20, dark);
  }
  function drawCarrot(x, y) {
    thick(x - 12, y - 6, x - 2, y - 42, 8, 0xff8a2a);
    thick(x - 2, y - 42, x - 10, y - 56, 3, 0x5fd16a);
    thick(x - 2, y - 42, x + 4, y - 56, 3, 0x5fd16a);
  }
  function drawGift(x, y) {
    rect(x - 30, y - 38, 30, 28, 0xff5a6a);
    rect(x - 18, y - 38, 6, 28, 0xffd23a);
    rect(x - 30, y - 27, 30, 6, 0xffd23a);
    circ(x - 15, y - 41, 5, 0xffd23a);
  }
  function drawCat(x, y, k) {
    circ(x, y + 6, 30, CAT);
    thick(x - 22, y - 12, x - 16, y - 34, 6, CAT); thick(x - 16, y - 34, x - 4, y - 20, 6, CAT);
    thick(x + 22, y - 12, x + 16, y - 34, 6, CAT); thick(x + 16, y - 34, x + 4, y - 20, 6, CAT);
    line(x - 15, y + 2, x - 6, y + 4, 0x23272e); line(x + 6, y + 4, x + 15, y + 2, 0x23272e);
    circ(x, y + 12, 3, 0xff9ab0);
    text('z', x + 30, y - 40 - (Math.floor(t / 300) % 3) * 4, 0xbfd0ff, 1, 1, false);
  }
  return {
    name: 'SHOE NIGHT',
    how: 'Tap the shoes to fill them before time runs out. Never tap a sleeping cat!',
    over: false, score: 0,
    init: function () {
      cells = []; for (var i = 0; i < 9; i++) cells.push({ k: 0, at: -9999, life: 0, gold: false });
      t = 0; lives = 3; score = 0; combo = 0; nextAt = 900; hitAt = -9999; cursor = 4; pops = []; filled = 0;
      stars = []; for (var s = 0; s < 18; s++) stars.push({ x: 90 + Math.random() * 300, y: 70 + Math.random() * 50, p: Math.random() * 6 });
      this.over = false; this.score = 0;
    },
    update: function (dt) {
      if (this.over) return;
      t += dt;
      if (t >= nextAt) {
        spawn();
        if (t > 30000 && Math.random() < 0.35) spawn();
        nextAt = t + Math.max(380, 1150 - t / 80);
      }
      for (var i = 0; i < 9; i++) {
        var c = cells[i];
        if (c.k == 1 && t - c.at > c.life) {
          c.k = 0; c.at = t;
          if (!c.gold) lose(i, 'miss');
        } else if (c.k == 2 && t - c.at > c.life) { c.k = 0; c.at = t; }
        else if (c.k == 3 && t - c.at > 450) { c.k = 0; c.at = t; }
        if (lives <= 0) { this.over = true; this.score = score; return; }
      }
      for (var p = pops.length - 1; p >= 0; p--) if (t - pops[p].at > 700) pops.splice(p, 1);
      this.score = score;
    },
    draw: function () {
      cls(0x101626);
      // the night outside the window, with twinkling stars
      rect(80, 60, 320, 70, 0x1a2440);
      for (var s = 0; s < stars.length; s++) if (Math.sin(t / 400 + stars[s].p) > -0.3) pset(stars[s].x, stars[s].y, 0xffffff);
      circ(360, 84, 12, 0xfff3c0);
      frame(80, 60, 320, 70, 0x5a6270); line(240, 60, 240, 130, 0x5a6270);
      // the mantelpiece and the warm floor
      rect(40, 140, 400, 10, 0x6b4a2e);
      rect(30, 448, 420, 32, 0x2a1d14);
      // the 9 spots by the fireplace
      for (var i = 0; i < 9; i++) {
        var x = XS[i % 3], y = YS[Math.floor(i / 3)], c = cells[i];
        ring(x - 6, y + 14, 34, 0x24304a, 2);
        if (c.k == 1) {
          var left = 1 - (t - c.at) / c.life, shake = left < 0.3 ? Math.sin(t / 30) * 3 : 0;
          drawCarrot(x + shake, y);
          drawShoe(x + shake, y, c.gold ? GOLD : SHOE, c.gold ? 0xb08a10 : SHOE_D);
          rect(x - 40, y + 30, 70 * left, 5, left < 0.3 ? 0xff5a6a : 0x7dffa0);
        } else if (c.k == 2) drawCat(x - 6, y, 1);
        else if (c.k == 3) { drawShoe(x, y, SHOE, SHOE_D); drawGift(x, y); }
        if (i == cursor && t - hitAt > 0 && Math.floor(t / 500) % 2 == 0 && this.keyed) frame(x - 52, y - 60, 100, 104, 0x45f0ff);
      }
      for (var p = 0; p < pops.length; p++) {
        var q = pops[p];
        text(q.s, q.x, q.y - (t - q.at) / 20, q.c, 2, 1);
      }
      // score, lives, combo
      text('' + score, 440, 20, 0xffd23a, 2, 2);
      for (var l = 0; l < 3; l++) { var lc = l < lives ? 0xff5a6a : 0x3a404a; circ(330 - l * 24, 40, 8, lc); }
      if (combo > 2) text('x' + combo, 140, 30, 0x7dffa0, 1, 1, false);
      if (t < 3000) text('TAP THE SHOES!', 240, 250, 0xffffff, 2, 1);
      if (t - hitAt < 300) fade(0, 0, 480, 480, 0xff2a3a, 0.25);
    },
    keyed: false,
    touch: function (type, x, y) {
      if (type != 'down' || this.over) return;
      var i = cellAt(x, y);
      if (i >= 0) hit(i);
    },
    key: function (k) {
      this.keyed = true;
      if (k == 'prev') cursor = (cursor + 8) % 9;
      if (k == 'next') cursor = (cursor + 1) % 9;
      if (k == 'ok') hit(cursor);
    }
  };
})();
