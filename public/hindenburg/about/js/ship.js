// Copy of the game's engine room, ../../js/ship.js, version 1c93ed2c, so that this page keeps working while the game changes.
// The ship as a running machine: engines, current, gas, water, rudders, compass, air and time. Every dial aboard reads this; every control changes it.
// Numbers after the sources (idle to 1400 rpm, 220 V, 7 x 2000 kg and 8 x 500 kg of water, 14 gas valves). Warming up goes about ten times faster than in life.
const clamp = (v, a, b) => Math.max(a, Math.min(b, v)), go = (v, t, k) => v + (t - v) * Math.min(1, k);
export const ORDERS = [['Stop', 0], ['Ahead, idle', 450], ['Ahead, slow', 700], ['Ahead, half', 1000], ['Ahead, cruise', 1350], ['Astern, idle', -450], ['Astern, full', -1100]];
export const CIRC = [['Radio', 12], ['Kitchen', 85], ['Passenger lamps', 34], ['Keel lamps', 22], ['Rudder motor', 3], ['Gyro compass', 4], ['Control car', 9], ['Searchlight', 0]];
const car = () => ({ fuel: false, on: false, dir: 1, order: 0, ans: 0, wheel: 0, rpm: 0, water: 24, oil: 22, oilP: 0, fuelP: 0, exh: 22, air: 60, wait: 0, crank: 0 });
export const ship = { t: 0, sec: 0, eng: [car(), car(), car(), car()], gen: [{ on: false, rpm: 0 }, { on: false, rpm: 0 }], shore: true, sw: [1, 1, 1, 1, 1, 1, 1, 0], src: [0, 0, 0, 0, 1, 1, 0, 1], volt: 220, amp: Array(8).fill(0), earth: 0,
  ru: 0, ruT: 0, el: 0, elT: 0, gyro: 1, gyroOn: true, head: 264, card: 264, tank: [1840, 1900, 1870, 1910, 1880, 1860, 1890], open: Array(7).fill(0), pour: Array(7).fill(0), bag: [500, 500, 500, 500, 500, 500, 500, 500], cell: Array.from({ length: 14 }, (_, i) => 95.4 - (i * 7 % 5) * .3), vent: Array(14).fill(0), fuel: 58600, people: 110,
  temp: 14, gas: 15, hum: 62, baro: 1016.4, echo: 0, ping: 0, km: 0, air: 0, light: { chart: 1, ceil: 1, dial: 1, nav: 0, land: 0 }, cock: [1, 1], leg: 1, rdf: 0, tx: [0, 0], rx: 0, pitch: 0, heavy: 0, msg: '' };
const S = ship;
export const power = k => (S.volt > 60 && S.sw[k]) ? S.volt / 220 : 0; // what a circuit gets, 0..1
export const calls = { }; // main.js hangs sounds and pictures on these: bell(n, f), hiss(s, f, v), click(), morse(), ...
const say = (n, ...a) => calls[n]?.(...a);

export function tickShip(dt, hour) { S.sec += dt; S.t = hour * 3600; const h = (S.t / 3600) % 24;
  // the air in the hangar on a day in May
  S.temp = go(S.temp, 12.5 + 5.5 * Math.sin((h - 9.5) / 24 * 6.283), dt * .5); S.hum = go(S.hum, clamp(92 - (S.temp - 7) * 3.4, 35, 95), dt * .3); S.baro = 1016.4 + Math.sin(S.t / 5200) * 2.1; S.gas = go(S.gas, S.temp + 1.4 + (h > 8 && h < 19 ? 1.6 : 0), dt * .05);
  // current: the hangar's cable, or the ship's own diesels
  for (const g of S.gen) g.rpm = go(g.rpm, g.on ? 1500 : 0, dt * (g.on ? .9 : .5)); const v = Math.max(S.shore ? 220 : 0, ...S.gen.map(g => g.rpm / 1500 * 220)); const load = S.amp.reduce((a, c) => a + c, 0); S.volt = v ? Math.max(0, v - load * .012 + Math.sin(S.sec * 2.1) * .5) : 0;
  CIRC.forEach(([, a], i) => { let q = power(i) * a; if (i == 4) q += power(4) * (Math.abs(S.ruT - S.ru) + Math.abs(S.elT - S.el) > .4 ? 26 : 0); if (i == 7) q = power(7) * 62; if (i == 0) q += power(0) * (S.tx[0] + S.tx[1]) * 9; if (i == 5) q += power(5) * (S.gyro < .97 && S.gyroOn ? 7 : 0); if (i == 6) q += power(6) * (S.light.ceil * 2 + S.light.land * 8); S.amp[i] = go(S.amp[i], q, dt * 6); });
  // engines
  S.eng.forEach(e => { if (e.crank > 0) { e.crank -= dt; e.air = Math.max(0, e.air - dt * 5); e.rpm = go(e.rpm, 170, dt * 3); if (e.crank <= 0 && e.fuel && e.air > 8) { e.on = true; e.dir = e.want || 1; e.wheel = Math.max(e.wheel, 1); } }
    if (!e.fuel) e.on = false; const T = e.on ? [0, 450, 700, 1000, 1350, 1400][e.wheel] : e.crank > 0 ? 170 : 0; if (e.on && !e.wheel) e.on = false; e.rpm = go(e.rpm, T + (e.on ? Math.sin(S.sec * 7 + e.air) * 5 : 0), dt * (e.on ? .8 : .45)); if (e.rpm < 2) e.rpm = 0;
    // the mechanic carries out the bridge's order when his engine runs
    if (e.wait > 0 && (e.wait -= dt) <= 0) { const w = ORDERS[e.order][1]; if (e.on || !w) { e.ans = e.order; const d = w < 0 ? -1 : 1; e.wheel = !w ? 0 : [1, 1, 2, 3, 4, 1, 3][e.order]; if (w && d != e.dir) { e.dir = d; e.rpm *= .2; e.air = Math.max(10, e.air - 6); say('hiss', .9, 1500, .2); } say('bell', 1, 1500); } }
    const r = e.rpm / 1350; e.water = go(e.water, e.on ? 58 + r * 18 : S.temp + 4, dt * (e.on ? .035 : .008)); e.oil = go(e.oil, e.on ? 50 + r * 22 : S.temp + 3, dt * (e.on ? .028 : .007)); e.oilP = go(e.oilP, e.rpm > 40 ? clamp(1.6 + r * 4.2 - (e.oil - 60) * .012, .6, 7.6) : 0, dt * 2.4); e.fuelP = go(e.fuelP, e.fuel ? 1.15 + r * .7 : 0, dt * 2); e.exh = go(e.exh, e.on ? 150 + r * 260 : S.temp + 3, dt * (e.on ? .16 : .03)); if (e.on) { e.air = Math.min(60, e.air + dt * .5); S.fuel -= dt * r * r * r * 130 / 3600; } });
  // rudders and compass
  const k = .55 + .45 * power(4); S.ru += clamp(S.ruT - S.ru, -dt * 9 * k, dt * 9 * k); S.el += clamp(S.elT - S.el, -dt * 9 * k, dt * 9 * k); if (S.sweep) { S.sweep.t += dt; const a = Math.sin(Math.min(1, S.sweep.t / 5) * 6.283) * 20; S[S.sweep.k + 'T'] = a; if (S.sweep.t >= 5) { S[S.sweep.k + 'T'] = 0; S.sweep = null; } }
  S.gyro = go(S.gyro, S.gyroOn && power(5) > .5 ? 1 : 0, dt * (S.gyroOn ? .35 : .05)); S.card += (S.head - S.card) * Math.min(1, dt * S.gyro * .9) + (1 - S.gyro) * dt * 7 * Math.sin(S.sec * .13 + 1);
  // water and gas. In the hangar the ground crew keeps the hose and the gas line on, so nothing stays empty
  S.tank.forEach((v, i) => { const q = (S.open[i] ? 45 : 0) + (S.pour[i] > 0 ? 200 : 0); S.pour[i] = Math.max(0, S.pour[i] - dt); S.tank[i] = q ? Math.max(0, v - q * dt) : v < 1500 ? v + dt * 9 : v; }); S.bag.forEach((v, i) => { if (S.dump?.[i] > 0) { S.dump[i] -= dt; S.bag[i] = Math.max(0, v - 260 * dt); } else if (v < 500) S.bag[i] = Math.min(500, v + dt * 6); });
  S.cell.forEach((v, i) => { if (S.vent[i] > 0) { S.vent[i] -= dt; S.cell[i] = v - dt * .22; } else if (v < 94) S.cell[i] = v + dt * .03; });
  // weigh-off: lift of the gas (1.1 kg a cubic metre, less when warm air is thin) against everything aboard
  const air = 353 / (273 + S.temp) * S.baro / 1013, full = S.cell.reduce((a, c) => a + c, 0) / 14 / 100, lift = 200000 * full * (air - .09) * .938, water = S.tank.reduce((a, c) => a + c, 0) + S.bag.reduce((a, c) => a + c, 0); S.zero ??= lift - water - S.fuel - 600; S.heavy = go(S.heavy, water + S.fuel + S.zero - lift, dt * 1.5); const bow = S.tank.slice(4).reduce((a, c) => a + c, 0) + S.bag.slice(0, 4).reduce((a, c) => a + c, 0), aft = S.tank.slice(0, 3).reduce((a, c) => a + c, 0) + S.bag.slice(4).reduce((a, c) => a + c, 0); S.trim = bow - aft; S.pitch = go(S.pitch, clamp(-(S.trim - 20) / 900 + S.el * .02, -5, 5), dt * .4);
  // a sounding: out and back at 340 m/s, the car hangs 3 m over the floor
  if (S.ping > 0) { S.ping -= dt; S.echo = go(S.echo, S.ping > 0 ? 2.9 : S.echo, dt * 5); }
}
export const pressure = i => (S.cell[i] - 78) * .62 + (S.gas - S.temp) * .35; // mm of water in a gas cell
export const meanP = () => S.cell.reduce((a, _, i) => a + pressure(i), 0) / 14;
// ---- things one can do -----------------------------------------------------------------------------------------------------------------------
export const doing = { order: (i, o) => { const e = S.eng[i]; e.order = o; e.wait = 1.6; say('bell', [5, 1, 1, 2, 3, 2, 4][o], 1760); }, all: o => { S.eng.forEach(e => { e.order = o; e.wait = 1.2 + Math.random(); }); say('bell', 1, 1760); }, start: (i, d = 1) => { const e = S.eng[i]; if (e.air < 12) return 'Too little air. It fills when another engine runs.'; e.want = d; e.crank = 1.5; if (e.on) { e.rpm *= .3; } say('hiss', 1.6, 1500, .35); return e.fuel ? '' : 'It turns, but the fuel is shut.'; }, vent: (i, s = 2) => { (i == 'all' ? [1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12] : [i]).forEach(j => S.vent[j] = s); say('hiss', s, 3200, .13); }, bags: a => { S.dump ||= Array(8).fill(0); for (const i of a) S.dump[i] = 2.2; say('hiss', 2.3, 600, .34); }, water: i => { S.pour[i] = 2.5; say('hiss', 2.5, 700, .3); }, ping: () => { S.ping = 1.2; S.echo = 180; say('chirp'); },
  cold: () => { Object.assign(S, { gyroOn: false, gyro: 0, card: 197, ruT: 0, elT: 0, sweep: null, shore: false }); S.gen.forEach(g => g.on = false); S.sw = [0, 0, 1, 1, 0, 1, 0, 0]; S.eng.forEach(e => Object.assign(e, { fuel: false, on: false, order: 0, ans: 0, wheel: 0, wait: 0, crank: 0, air: 60 })); }, cruise: on => S.eng.forEach(e => { e.fuel = on; e.on = on; e.dir = 1; e.order = e.ans = on ? 2 : 0; e.wheel = on ? 2 : 0; }) };
