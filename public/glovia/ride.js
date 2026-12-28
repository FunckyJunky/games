// ride.js: is he in something that drives? The one app keeps this in one place for the hut, the drone and Harmen (his wish, 28 December 2026): she notices it from his speed, but she always
// asks, getting in and getting out. Ride is only the thinking, without a page, so it can be tested alone (tools/glovia/ride.test.mjs). one.js shows the question and tells her.
// feed(fix) and tick(now) give back null, or {ask: 'in', v, best} or {ask: 'out', how, walk}. set(how) = the answer ('' = on foot), no() = "no, not that".
(function (root) {
  const MIN = 6e4, KMH = 3.6, R = 6371e3, rad = Math.PI / 180, dist = (a, b) => Math.hypot((b.lo - a.lo) * rad * Math.cos(a.la * rad), (b.la - a.la) * rad) * R;
  const HOW = { auto: { n: 'de auto', in: 'in de auto', e: 'in a car' }, bus: { n: 'de bus', in: 'in de bus', e: 'in a bus' }, trein: { n: 'de trein', in: 'in de trein', e: 'on a train' }, tram: { n: 'de tram', in: 'in de tram', e: 'on a tram' }, fiets: { n: 'de fiets', in: 'op de fiets', e: 'on a bike' }, boot: { n: 'de boot', in: 'op de boot', e: 'on a boat' } };
  class Ride {
    constructor(old) { this.how = HOW[old?.how] ? old.how : ''; this.since = old?.since || 0; this.seen = old?.seen || 0; this.pend = ''; this.v = 0; this.f = null; this.q = []; this.fast = this.quick = this.slow = this.walk = 0; this.wait = 0; this.at = null; }
    get data() { return { how: this.how, since: this.since, seen: this.seen }; }
    set(how, now = Date.now()) { this.how = HOW[how] ? how : ''; this.since = this.seen = now; this.pend = ''; this.fast = this.quick = this.slow = this.walk = 0; this.at = null; this.wait = this.how ? 0 : now + 2 * MIN; return this.how; }
    // "no": not in anything, or still in it. Then she is quiet about it until something really changes
    no(now = Date.now()) { const p = this.pend; this.pend = ''; this.fast = this.quick = this.slow = this.walk = 0; this.at = null; this.wait = now + (p == 'in' ? 20 : 5) * MIN; }
    feed(f) {
      if (!(f.ac < 160)) return null; const last = this.seen, now = f.t; this.q.push(f); while (this.q.length > 2 && now - this.q[0].t > 14e3) this.q.shift();
      let v = f.sp; if (!(v >= 0) || v === null) { const a = this.q[0], s = (now - a.t) / 1e3, d = dist(a, f); v = s > 3 && s < 40 && d > Math.max(12, f.ac * .7) ? d / s : 0; }
      if (this.f && now - this.f.t > 40e3) { this.v = v * KMH; this.fast = this.quick = this.slow = this.walk = 0; this.at = null; } else this.v += (v * KMH - this.v) * .5;
      const gap = last && now - last > 20 * MIN; this.f = f; this.seen = now;
      // hours later it is another moment: he has been out of it for a long time
      if (this.how && last && now - last > 5 * 60 * MIN) { this.set('', now); this.wait = 0; } else if (gap && this.how) this.gap = 1;
      return this.look(now);
    }
    tick(now = Date.now()) { if (!this.f) return null; if (now - this.f.t > 12e3 && this.v < 9) this.v = 0; return now - this.f.t > 5 * MIN ? null : this.look(now); }
    look(now) {
      const v = this.v, run = (k, on) => { this[k] = on ? this[k] || now : 0; return this[k] ? now - this[k] : 0; };
      if (!this.how) {
        const a = run('fast', v > 20), b = run('quick', v > 11), c = run('slow', v < 6);
        if (this.pend == 'in') { if (c > 3 * MIN) { this.pend = ''; this.wait = now + 2 * MIN; return { gone: 1 }; } return null; }
        if (now < this.wait || !(a > 12e3 || b > MIN)) return null;
        this.pend = 'in'; return { ask: 'in', v: Math.round(v), best: v > 125 ? 'trein' : v > 75 ? 'auto' : v > 27 ? 'bus' : 'fiets' };
      }
      const fast = run('fast', v > 14), still = run('slow', v < 2.5), pace = this.how == 'fiets' ? 0 : run('walk', v >= 2 && v < 8.5); if (!this.walk) this.at = null; else this.at ||= this.f;
      if (fast > 15e3) { this.gap = 0; if (this.pend == 'out') { this.pend = ''; return { gone: 1 }; } this.wait = Math.min(this.wait, now); }
      if (this.pend || now < this.wait) return null; const walk = pace > 25e3 && this.at && dist(this.at, this.f) > 22;
      if (walk || still > (this.gap ? 12e3 : 150e3)) { this.pend = 'out'; this.gap = 0; return { ask: 'out', how: this.how, walk: !!walk }; } return null;
    }
  }
  // the stop where he gets off. near(): is it time to tell him? The same distance as in the big Glovia: what he drives in a good minute, at least 450 m, at most 3 km
  Ride.dist = dist; Ride.near = (f, to, v) => { const d = dist(f, to); return { d, soon: d < Math.max(450, Math.min(3000, v / KMH * 75)), there: d < 110 }; };
  // what he says or types: "ik zit in de bus", "they are on the train", "ik ben uitgestapt" -> how, '' = out of it, null = something else
  const KIND = [[/\b(auto|car|taxi|motor)\b/, 'auto'], [/\bbus\b/, 'bus'], [/\b(trein|train|metro|subway)\b/, 'trein'], [/\btram\b/, 'tram'], [/\b(fiets|bike|bicycle|scooter|brommer)\b/, 'fiets'], [/\b(boot|boat|ferry|veerboot|pont)\b/, 'boot']];
  const words = x => { const w = ' ' + String(x || '').toLowerCase() + ' '; if (/\b(uitgestapt|ben (er )?uit|te voet|on foot|walking (again|now)|got (off|out)|are out|not in (a|any) vehicle|loop weer|lopen weer)\b/.test(w)) return ''; if (!/\b(ik zit|we zitten|zit nu|ik ben|we zijn|they are|they re|they're|he is|i am|i'm|in it now|ingestapt)\b/.test(w) || /\b(niet|not|no longer|geweest|was|were|gisteren|yesterday|straks|morgen|tomorrow|bijna|als|if|gaan?)\b/.test(w)) return null; for (const [r, k] of KIND) if (r.test(w) && /\b(in|on|op|by|met)\b|ingestapt/.test(w)) return k; return null; };
  const kind = x => { for (const [r, k] of KIND) if (r.test(String(x).toLowerCase())) return k; return ''; };
  root.Ride = Ride; Ride.HOW = HOW; Ride.kind = kind; Ride.words = words;
})(typeof globalThis != 'undefined' ? globalThis : window);
