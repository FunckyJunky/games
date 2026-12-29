// bed.js: how sleep mode begins by itself (his choice, 28 December 2026): he says good night, he lays the phone on its face, or it is late and all has been still for a quarter of an hour and she asks.
// Only the thinking, no page: tools/glovia/bed.test.mjs. one.js gives it the movement of the phone and does what it says.
(function (root) {
  const NIGHT = /\b(wel ?te ?rusten|trusten|slaap (lekker|zacht)|slaap ?(modus|mode|stand)|goede ?nacht|(ik|we) (ga|gaan|wil|moet)( nu| maar| zo| even)* (slapen|naar bed|pitten)|good ?night|sleep ?mode|(i'?m|i am) (going|off) to (sleep|bed)|time for bed)\b|добраніч|на добраніч|спокійної ночі|(йду|іду|лягаю) спати/i;
  const STILL = 15 * 60e3, ASK = h => h >= 22 || h < 6, FACE = h => h >= 20 || h < 9;   // a phone on its face at noon is no bedtime
  class Bed {
    constructor() { this.moved = 0; this.g = null; this.down = 0; this.up = false; this.asked = 0; this.no = 0; this.wait = false; }
    static night(x) { x = String(x || '').trim(); return x.length > 0 && x.length < 70 && !/\?\s*$/.test(x) && !/\b(niet|nog niet|not|gisteren|yesterday|straks|later)\b/i.test(x) && NIGHT.test(x); }
    /** something happened: a touch, a word, music */
    touch(t) { this.moved = t; }
    /** the pull of the earth on the phone, z towards the ceiling when it lies on its back = -9.8 (as an iPhone says it). True once, when it was laid on its face and stays there */
    feel(x, y, z, t, h) { const g = this.g; if (!g) this.g = [x, y, z]; else { const d = Math.hypot(x - g[0], y - g[1], z - g[2]); if (d > .45) this.moved = t; for (const [i, v] of [x, y, z].entries()) g[i] += (v - g[i]) * .25; } if (!this.moved) this.moved = t;
      const face = z > 8.6 && Math.hypot(x, y) < 3.2; if (!face) { this.down = 0; if (z < 6) this.up = true; return false; } if (!this.up) return false; if (!this.down) this.down = t; if (t - this.down < 3000 || t - this.moved < 1200) return false; this.up = false; return FACE(h); }
    /** is it time to ask? once a night; after a no not again that night */
    late(t, h) { return !this.wait && ASK(h) && this.moved > 0 && t - this.moved >= STILL && t - this.asked > 8 * 36e5 && t - this.no > 8 * 36e5; }
    ask(t) { this.asked = t; this.wait = true; } answer(yes, t) { this.wait = false; if (!yes) this.no = t; }
    static yes(x) { const w = ' ' + String(x || '').toLowerCase().replace(/[.,!?]/g, ' ') + ' '; if (w.length > 45) return null; if (/^\s*(nee|nog niet|laat maar aan|no|not yet|ні)\s/.test(w)) return false; if (/^\s*(ja|graag|doe maar|is goed|oké|oke|ok|yes|yeah|please|sure|так)\s/.test(w)) return true; return null; }
  }
  /* The night itself: the phone lies next to him on the mattress. What it feels and hears becomes a small thing that happened; she reacts to that, half asleep. Only how loud and how high a sound is comes
     in here, twenty times a second: no words, nothing is kept or sent. The guesses are rough, so each kind has its rest */
  const REST = { turn: 6, woel: 15, cough: 8, snore: 25, bang: 10, up: 3, down: 0 };
  class Night {
    constructor(t) { this.t0 = t; this.g = null; this.m = null; this.held = false; this.last = t; this.turns = []; this.told = {}; this.floor = -60; this.b = null; this.coughs = []; this.snores = []; this.mute = t + 4000; this.prev = -60; }
    /** minutes that he lies still; -1 when the phone cannot feel */
    still(t) { return this.g ? (t - this.last) / 6e4 : -1; }
    /** minutes since he moved, coughed or said something: snoring does not count, then he sleeps */
    calm(t) { return (t - (this.act ?? this.t0)) / 6e4; }
    /** may she say something about it now? Moving along with him is always allowed, that makes no sound */
    may(k, t) { const m = REST[k] ?? 5; if (this.told[k] && t - this.told[k] < m * 6e4) return false; if (k != 'up' && k != 'down' && this.told.any && t - this.told.any < 45e3) return false; this.told[k] = this.told.any = t; return true; }
    /** she speaks: what the phone hears and feels of that is hers */
    hers(t, ms) { this.mute = Math.max(this.mute, t + ms + 1200); }
    feel(x, y, z, t) { const v = [x, y, z]; if (!this.g) { this.g = [...v]; this.rest = [...v]; this.last = t; return null; } const g = this.g, d = Math.hypot(...v.map((q, i) => q - g[i])); v.forEach((q, i) => { g[i] += (q - g[i]) * .12; }); const a = g.reduce((q, w, i) => q + w * this.rest[i], 0) / (Math.hypot(...g) * Math.hypot(...this.rest) || 1), tilt = Math.acos(Math.max(-1, Math.min(1, a))) * 57.3;
      if (d > .1) { this.last = t; if (!this.m) this.m = { a: t, n: 0, top: 0 }; this.m.n++; this.m.z = t; this.m.top = Math.max(this.m.top, d); }
      if (!this.held && (tilt > 28 && d > .1 || d > 5)) { this.held = true; this.m = null; this.act = t; return 'up'; }
      if (this.held) { if (t - this.last > 3500) { this.held = false; this.rest = [...g]; this.m = null; this.act = t; return 'down'; } this.act = t; return null; }
      if (this.m && t - this.m.z > 1500) { const m = this.m; this.m = null; if (m.n >= 3 && (t > this.mute || m.top > .4)) this.act = t; if (tilt > 4) this.rest = [...g]; if (m.n >= 6 && m.z - m.a >= 350 && (t > this.mute || m.top > .4)) { this.turns = [...this.turns.filter(q => t - q < 15 * 6e4), t]; if (this.turns.length >= 4) { this.turns = this.turns.slice(-1); return 'woel'; } return 'turn'; } } return null; }
    /** db: how loud (0 = as loud as it gets), hz: where the middle of the sound lies */
    hear(db, hz, t) { if (!isFinite(db)) db = -90; const was = this.prev; this.prev = db; this.floor += db < this.floor ? (db - this.floor) * .2 : Math.min(.02, (db - this.floor) * .002); if (t < this.mute || this.held) { this.b = null; return null; } const up = db - this.floor;
      if (up > 30 && db > -24 && db - was > 14) { this.b = null; this.act = t; this.mute = t + 2500; this.bangs = [...(this.bangs || []).filter(q => t - q < 9e4), t]; if (this.bangs.length > 2) { this.loud = t + 10 * 6e4; } return t < (this.loud || 0) ? null : 'bang'; }   // more than two in a row is a party or the television, not a fright
      if (up > 11) { if (!this.b) this.b = { a: t, z: t, s: 0, n: 0, top: db }; const b = this.b; b.z = t; b.s += hz; b.n++; b.top = Math.max(b.top, db); return null; } const b = this.b; if (!b || t - b.z < 140) return null; this.b = null; const ms = b.z - b.a + 50, h = b.s / b.n; if (ms >= 90 && ms <= 6000 && h > 750 && b.top - this.floor > 14) this.act = t;   // his voice, a cough, rustling in bed
      if (ms >= 90 && ms <= 650 && h > 800 && b.top - this.floor > 16) { this.coughs = [...this.coughs.filter(q => t - q < 2600), t]; if (this.coughs.length == 2) { this.coughs = []; return 'cough'; } return null; }
      if (ms >= 350 && ms <= 2600 && h < 750) { const S = this.snores, gap = S.length ? b.a - S.at(-1) : 0; if (S.length && (gap < 2200 || gap > 8000)) this.snores = [b.a]; else S.push(b.a); const L = this.snores; if (L.length >= 5) { const G = L.slice(1).map((q, i) => q - L[i]), m = G.reduce((a_, q) => a_ + q, 0) / G.length; this.snores = []; if (G.every(q => Math.abs(q - m) < m * .35)) return 'snore'; } } return null; }
  }
  root.Bed = Bed; root.Night = Night;
})(typeof window != 'undefined' ? window : globalThis);
