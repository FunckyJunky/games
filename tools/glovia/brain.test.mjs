// node tools/glovia/brain.test.mjs : a made-up day through Glovia's brain (public/other/glovia/brain.js)
import '../../public/other/glovia/brain.js'; import assert from 'node:assert';
const { Brain, merge, live, empty } = globalThis.Glo, M = 6e4, T = new Date(2026, 11, 14, 8, 0).getTime(), H = { la: 52.37, lo: 4.89 }, W = { la: 52.39, lo: 4.93 };
const b = new Brain(); let r = null;
for (let i = 0; i <= 40; i++) { const x = b.feed({ ...H, t: T + i * M, ac: 20, sp: 0 }); r ??= x; }
assert(r?.fresh && live(b.S.places).length == 1, 'home is a place'); assert.equal(b.S.visits[0].s - b.S.visits[0].a, 40 * M);
for (let i = 1; i < 15; i++) b.feed({ la: H.la + (W.la - H.la) * i / 15, lo: H.lo + (W.lo - H.lo) * i / 15, t: T + (40 + i) * M, ac: 15, sp: 11 });
assert.equal(live(b.S.places).length, 1, 'driving makes no places'); assert.match(b.now(T + 54 * M), /going fast/);
for (let i = 0; i < 200; i++) b.feed({ ...W, t: T + (55 + i) * M, ac: 30, sp: null }); assert.equal(live(b.S.places).length, 2);
for (let i = 0; i < 5; i++) b.feed({ ...H, t: T + (300 + i) * M, ac: 25, sp: 0 }); assert.equal(live(b.S.visits).length, 3, 'home, work, home'); assert.equal(live(b.S.places).length, 2, 'same home');
b.fix.t = Date.now(); assert.match(b.hello(), /What should I call you/); b.remember('Their name is Sam.', 'name'); assert.equal(b.S.name.x, 'Sam'); assert.match(b.hello(), /Sam.*(know this place|This is new)/);
b.namePlace('Home', 'home'); assert.equal(b.S.places[0].name, 'Home'); assert.equal(b.remember('Plays football on Tuesdays.', 'fun'), 'Saved.'); assert.match(b.remember('plays football on tuesdays', 'fun'), /already/);
b.moment('Eating soup'); assert.match(b.recall('football'), /Tuesdays/); assert.match(b.recall('today'), /soup/); assert.match(b.recall('2026-12-14'), /08:00/); assert.match(b.recall('elephant'), /Nothing/);
const c = merge(empty(), JSON.parse(JSON.stringify(b.S))); assert.match(b.forget('football tuesdays'), /Deleted/); assert.match(b.forget('unicorn'), /nothing was deleted/);
const m = merge(c, b.S); assert.equal(live(m.facts).length, 0, 'deleted stays deleted after a merge'); assert(!JSON.stringify(m.facts).includes('football'), 'and its words are gone');
const p = new Brain(b.S), t = Date.now() + 1e4, Z = { la: 52.5, lo: 5 }; p.pings([{ ...Z, t }, { ...Z, t: t + 60 * M }, { la: 52.6, lo: 5.2, t: t + 90 * M }]); assert.equal(live(p.S.places).length, 3, 'two pings make a place, one does not'); assert.equal(p.pings([{ ...Z, t }]), 0, 'a ping counts once');
p.drop('places', p.S.places[0].id); assert(!live(p.S.visits).some(v => v.p == b.S.places[0].id)); for (const f of ['about', 'placesText', 'recent', 'insights', 'now']) assert.equal(typeof p[f](), 'string');
{ // people and the journal
  const q = new Brain(), n = new Date(); n.setHours(12, 0, 0, 0); const now = +n, y = now - 864e5, k = Glo.dayId(y);
  q.person('sister', 'sister', 'Lives in Utrecht.'); q.person('Anna', 'sister', 'Works at a school.'); assert.equal(live(q.S.people).length, 1, 'the sister gets her name'); assert.equal(q.S.people[0].name, 'Anna'); assert.equal(q.S.people[0].notes.length, 2);
  q.person('Anna', '', 'lives in Utrecht'); q.person('Anna', '', 'works at a school. Has two cats'); assert.equal(q.S.people[0].notes.length, 2, 'the same thing is kept once'); assert.match(q.S.people[0].notes[1], /^Works.*cats/);
  q.person('Anna de Vries'); assert.equal(q.S.people[0].name, 'Anna de Vries'); q.person('Mark', 'colleague'); q.person('Tom', 'colleague'); assert.equal(live(q.S.people).length, 3, 'two colleagues stay two people'); assert.match(q.about(), /Anna de Vries \(sister\)/); assert.match(q.recall('Anna'), /Utrecht/);
  assert.equal(q.unwritten(now), ''); q.moment('Lunch with Mark', y); assert.equal(q.unwritten(now), k); q.learn({ diary: 'You had lunch with Mark.', people: [{ name: 'Mark', rel: '', note: '' }] }, now, k); assert.equal(q.unwritten(now), ''); assert(q.findPerson('mark').days.includes(k));
  q.write(k, 'My own words.', true); q.learn({ diary: 'Something else.' }, now, k); assert.equal(live(q.S.days)[0].x, 'My own words.'); assert.match(q.forget('Mark'), /Deleted/);
  q.learn({ people: [{ name: 'Tom', rel: '', note: '', bond: 'You work together and laugh a lot.' }] }, now, k); q.moment('Coffee with Tom', y); const tom = q.findPerson('Tom'); assert.match(tom.bond, /laugh/); assert.match(q.story(tom).days.find(d => d.k == k).x, /Coffee/); assert.match(q.about(), /laugh a lot/);
  const old = JSON.parse(JSON.stringify(q.S)); delete old.people; assert.equal(live(merge(old, q.S).people).length, live(q.S.people).length, 'data from before the people log still loads');
}
{ // the bus: habits, her own places, a trip in words
  const q = new Brain(); q.remember('Sam', 'name'); const now = new Date(2026, 11, 16, 8, 30).getTime(), D = 864e5, P = (id, name, kind, la) => q.S.places.push({ id, name, kind, la, lo: 4.75, geo: null, t: 1, at: 1 }), V = (p, d, a, z) => q.S.visits.push({ id: p + d + a, p, a: now - d * D + a * M, s: now - d * D + z * M, at: 1 });
  P('h', 'Home', 'home', 52.94); P('w', 'Office', 'work', 52.96); P('g', 'Gym', 'sport', 52.95); for (const d of [1, 2]) { V('h', d, -300, 5); V('w', d, 40, 400); } V('h', 0, -400, -1); q.fix = { t: now, la: 52.94, lo: 4.75, ac: 10 };
  assert.equal(q.usual(now).p.id, 'w', 'home to work around half past eight'); assert.equal(q.usual(now + 6 * 36e5), null, 'not in the afternoon'); assert.equal(q.ownPlace('my work').id, 'w'); assert.equal(q.ownPlace('home').id, 'h'); assert.equal(q.ownPlace('Schagen'), null);
  assert.equal(Glo.spoken(new Date(2026, 11, 16, 16, 41).getTime()), 'sixteen forty-one'); assert.equal(Glo.spoken(new Date(2026, 11, 16, 9, 5).getTime()), 'nine oh five'); assert.equal(Glo.spoken(new Date(2026, 11, 16, 20, 0).getTime()), "twenty o'clock");
  assert.equal(q.clockTime('09:15', now), now + 45 * M); assert.equal(q.clockTime('07:00', now), now - 90 * M + D); assert.equal(q.clockTime('25:00', now), 0);
  const g = { k: 'bus', l: '30', d: 'Den Helder Station', id: 'x', f: 'Drs. Bijlweg', t: 'Station', a: now + 14 * M, s: now + 10 * M, b: now + 24 * M, rt: 1, x: 0, tr: '', n: 10, p: 'Van Galenstraat' }, trip = { go: now + 11 * M, end: now + 25 * M, ch: 0, legs: [{ w: 1, a: now + 11 * M, b: now + 14 * M, m: 158 }, g, { w: 1, a: g.b, b: g.b + M, m: 60 }] };
  q.follow('Office', 52.96, 4.75, trip, now); assert.match(q.now(now), /going to Office.*leave at 08:41 \(in 11 min\), walk 3 min.*bus 30 towards Den Helder Station at 08:44.*4 min late, planned 08:40.*get off at Station at 08:54/); assert.equal(q.S.places[1].by, 'bus 30'); assert.match(q.hello(now), /Still going to Office\? Bus 30/);
  const o = merge(JSON.parse(JSON.stringify(q.S)), empty()); assert.equal(o.ride.to, 'Office', 'the trip goes along to another phone'); assert(q.unfollow(now)); assert.equal(merge(o, q.S).ride.del, 1); assert.match(q.now(now), /usually go from Home to Office \(2 times seen\), last time by bus 30/); assert.equal(q.riding(now), null);
}
{ // what they left open comes back, and goes away when it is settled
  const q = new Glo.Brain(); q.learn({ open: ['You doubted whether starting your own bureau is wise.'] }, T); assert.match(q.openText(T + 3 * 864e5), /own bureau/); assert.match(Glo.CAST.glovia.note(q), /STILL OPEN.*own bureau/s); assert.doesNotMatch(q.lore('glovia'), /own bureau/); q.learn({ closed: ['You doubted whether starting your own bureau is wise.'] }, T + 9); assert.equal(q.openText(), '');
}
console.log('brain ok\n' + b.now() + '\n' + b.recent(14, T + 9e7).slice(0, 300));
