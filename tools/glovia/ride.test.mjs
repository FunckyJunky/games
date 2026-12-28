// node tools/glovia/ride.test.mjs : days of travelling, second by second
import assert from 'assert'; import '../../public/glovia/ride.js'; const { Ride } = globalThis;
let t, la, r, ev; const start = o => { t = 1.8e12; la = 52.9; r = new Ride(o); ev = []; };
const go = (sec, kmh, o = {}) => { for (let i = 0; i < sec; i++) { t += 1000; la += kmh / 3.6 / 111195; const e = o.dead ? r.tick(t) : r.feed({ t, la: la + (o.jit || 0) * (i % 2 ? 1 : -1) / 111195, lo: 4.76, ac: o.ac || 8, sp: o.nosp ? null : kmh / 3.6 }); if (e) ev.push({ s: i + 1, ...e }); } return ev.splice(0); };
start(); assert.equal(go(600, 5).length, 0, 'walking: quiet'); assert.equal(go(20, 14).length, 0, 'a run for the bus');
let e = go(60, 45); assert.equal(e.length, 1); assert.equal(e[0].ask, 'in'); assert.equal(e[0].best, 'bus'); assert.ok(e[0].s < 25, 'soon'); assert.equal(go(300, 45).length, 0, 'asks once');
r.set('bus', t); assert.equal(go(60, 0).length, 0, 'a stop or a red light'); assert.equal(go(100, 50).length, 0); assert.equal(go(110, 0).length, 0, 'the next stop'); assert.equal(go(100, 50).length, 0);
e = go(20, 0).concat(go(60, 5)); assert.equal(e.length, 1); assert.equal(e[0].ask, 'out'); assert.equal(e[0].walk, true); r.no(t); assert.equal(go(120, 0).length, 0, 'no = quiet'); go(120, 50); e = go(15, 0).concat(go(60, 5)); assert.equal(e.length, 1, 'asks again after driving on'); r.set('', t); assert.equal(r.how, ''); assert.equal(go(600, 5).length, 0);
start(); go(40, 90); r.set('auto', t); e = go(400, 0); assert.equal(e.length, 1); assert.equal(e[0].walk, false); assert.ok(e[0].s >= 145, 'a car park, not a red light'); e = go(60, 60); assert.ok(e[0].gone, 'the question goes when he drives on'); assert.equal(r.how, 'auto');
start(); go(40, 60); r.no(t); assert.equal(go(900, 60).length, 0, 'no: not in anything, quiet'); 
start(); go(30, 140, { nosp: 1 }); assert.equal(r.pend, 'in', 'also when the phone gives no speed');
start(); assert.equal(go(900, 0, { nosp: 1, jit: 9, ac: 25 }).length, 0, 'jumping about indoors is no ride'); assert.equal(go(300, 60, { ac: 900 }).length, 0, 'a bad place counts for nothing');
start(); go(40, 60); r.set('bus', t); { const d = r.data; r = new Ride(JSON.parse(JSON.stringify(d))); } t += 45 * 6e4; e = go(40, 0); assert.equal(e[0]?.ask, 'out', 'the app was closed and he is somewhere now'); assert.ok(e[0].s < 25);
start(); go(40, 60); r.set('trein', t); r = new Ride(r.data); t += 9 * 36e5; assert.equal(go(200, 0).length, 0); assert.equal(r.how, '', 'the next day it is over by itself');
start(); go(40, 60); r.set('bus', t); go(5, 0); e = go(200, 0, { dead: 1 }); assert.equal(e.length, 1, 'a phone that lies still sends nothing');
start(); go(70, 17); assert.equal(r.pend, 'in'); r.set('fiets', t); assert.equal(go(120, 7).length, 0, 'slow on a bike uphill');
for (const [x, h] of [['ik zit in de bus', 'bus'], ['they are on the train', 'trein'], ['They are in a car now', 'auto'], ['we zitten op de boot', 'boot'], ['ik ben uitgestapt', ''], ['they are on foot again', ''], ['they got off the bus', ''], ['vlieg naar het busstation', null], ['ik zit niet in de bus', null], ['speel een liedje over de trein', null]]) assert.strictEqual(Ride.words(x), h, x);
console.log('ride: all good');
