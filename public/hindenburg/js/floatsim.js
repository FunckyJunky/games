// How she floats, as numbers: gas, water, weight, height and trim of the ship, for the page about the gas and ballast board (float.js). No drawing here, so it can be tested alone.
// Known: 200,000 m³ of gas, 16 cells on 14 valves, 7 tanks of 2,000 kg, 8 bags of 500 kg at rings 47 and 218, 130 kg of diesel an hour and engine at cruise. Reckoned: how fast gas and water run, how the hull drags, how stiff she lies.
export const RINGS = [20, 33.5, 47, 62, 77, 92, 107, 123.5, 140, 156.5, 173, 188, 203, 218, 233], END = [3.5, ...RINGS, 244.6];
const RT = [0, 1.87, 3.5, 5.13, 6.7, 8.23, 9.72, 11.13, 12.51, 13.77, 14.83, 15.77, 16.6, 17.3, 17.92, 18.46, 18.9, 19.28, 19.6, 19.87, 20.1, 20.28, 20.4, 20.51, 20.58, 20.6, 20.6, 20.6, 20.6, 20.57, 20.51, 20.42, 20.32, 20.19, 20.03, 19.85, 19.64, 19.38, 19.06, 18.65, 18.14, 17.5, 16.65, 15.61, 14.43, 12.9, 11.06, 8.87, 6.21, 2.74];
export const R = x => { const q = Math.max(0, Math.min(48.999, x / 5)), i = q | 0; return RT[i] + (RT[i + 1] - RT[i]) * (q - i); };
export const cellOf = c => c < 2 ? 0 : c > 13 ? 13 : c - 1; // 16 cells on 14 valves
export const NAMES = ['1 and 2', '3', '4', '5', '6', '7', '8', '9', '10', '11', '12', '13', '14', '15 and 16'], ALL = [1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12];
export const TANKX = [54.4, 81.9, 106.65, 120.4, 134.15, 194.65, 197.4], BAGX = [47, 47, 47, 47, 218, 218, 218, 218]; // here bags 0-3 are the tail, 4-7 the bow
const VOL = Array(14).fill(0), XG = Array(14).fill(0); for (let c = 0; c < 16; c++) for (let k = 0; k < 20; k++) { const x = END[c] + (END[c + 1] - END[c]) * (k + .5) / 20, v = R(x) ** 2 * (END[c + 1] - END[c]) / 20; VOL[cellOf(c)] += v; XG[cellOf(c)] += v * x; }
const sumV = VOL.reduce((a, b) => a + b, 0); VOL.forEach((v, i) => { XG[i] /= v; VOL[i] = v / sumV * 200000; }); export { VOL, XG };
const X0 = VOL.reduce((a, v, i) => a + v * XG[i], 0) / 200000, clamp = (v, a, b) => Math.max(a, Math.min(b, v)), sum = a => a.reduce((x, y) => x + y, 0);
export const rho = h => 1.225 * (1 - 2.25577e-5 * Math.max(0, h)) ** 4.25588, H2 = .0695, PURE = .965, STIFF = 22000; // kg·m that tilt her by one degree
export const FLOW = 7, POUR = 200, RUN = 45, SPEEDS = [0, 14, 24, 34.7]; // m³ a second through one valve; kg a second by the short pull and by the lever
export function makeSim() {
  const S = { t: 0, h: 0, v: 0, pitch: 0, U: 0, order: 0, el: 0, tank: Array(7).fill(1800), bag: Array(8).fill(500), gas: Array(14).fill(.95), sun: 0, warm: 0, rain: 0, wet: 0, wind: 0, fuel: 58000, base: 0, M0: 0, vent: Array(14).fill(0), held: Array(14).fill(0), auto: Array(14).fill(0), pour: Array(7).fill(0), open: Array(7).fill(0), dump: Array(8).fill(0), lost: 0, drop: 0, blown: 0, hit: null, ground: true, lock: null };
  const fill = i => S.gas[i] * 1.225 / rho(S.h) * (1 + S.warm / 288), liftOf = i => { const r = rho(S.h), T = 1 + S.warm / 288; return VOL[i] * Math.min(1.004, fill(i)) * r * (1 - H2 / T) * PURE; };
  const lift = () => { let a = 0; for (let i = 0; i < 14; i++) a += liftOf(i); return a; }, water = () => sum(S.tank) + sum(S.bag), weight = () => S.base + S.fuel + water() + S.wet, heavy = () => weight() - lift();
  const moment = () => { let m = 0; for (let i = 0; i < 14; i++) m += liftOf(i) * (XG[i] - X0); S.tank.forEach((q, i) => m -= q * (TANKX[i] - X0)); S.bag.forEach((q, i) => m -= q * (BAGX[i] - X0)); return m; };
  const dyn = () => { const u = S.U; if (u < 3) return 0; const a = S.pitch - (S.v - S.wind) / u * 57.3; return clamp(a, -9, 9) * 2500 * (u / 34.7) ** 2; }; // kg of lift from the wind over the slanting hull
  // the height at which the fullest cell is full
  const top = mean => { const g = (mean ? ALL.reduce((a, i) => a + S.gas[i], 0) / ALL.length : Math.max(...S.gas)) * (1 + S.warm / 288); let a = 0, b = 6000; for (let k = 0; k < 24; k++) { const m = (a + b) / 2; g * 1.225 / rho(m) > 1 ? b = m : a = m; } return a; };
  const settle = (heavyBy = 0) => { S.base = 0; S.base = lift() - weight() + heavyBy; S.M0 = moment(); };
  function set(o = {}) { Object.assign(S, { t: 0, h: 0, v: 0, pitch: 0, U: 0, order: 0, el: 0, sun: 0, warm: 0, rain: 0, wet: 0, wind: 0, fuel: 58000, lost: 0, drop: 0, blown: 0, hit: null, lock: null }); for (const k of ['vent', 'held', 'auto', 'pour', 'open', 'dump']) S[k].fill(0); const g = o.gas ?? .95; S.gas = Array.isArray(g) ? [...g] : Array(14).fill(g); S.tank = o.tank ? [...o.tank] : Array(7).fill(1800); S.bag = Array(8).fill(500); S.warm = o.warm || 0; S.h = o.h || 0; settle(o.heavy || 0); if (o.after) o.after(S); for (const k of ['U', 'order', 'el', 'sun', 'rain', 'wind', 'fuel', 'pitch', 'wet', 'lock']) if (o[k] != null) { if (k == 'fuel') S.base += 58000 - o.fuel; S[k] = o[k]; } S.ground = S.h <= 0; }
  const act = { pull: i => { if (S.tank[i] > 0) S.pour[i] = 2.5; }, lever: (i, on = !S.open[i]) => S.open[i] = on ? 1 : 0, valve: (i, on) => { for (const j of i == 'all' ? ALL : [i]) S.held[j] = on ? 1 : 0; if (on) for (const j of i == 'all' ? ALL : [i]) S.vent[j] = Math.max(S.vent[j], .6); }, bags: a => { for (let i = a; i < a + 4; i++) if (S.bag[i] > 0) S.dump[i] = 2.6 + (i - a) * .35; } };
  function step(dt) { S.t += dt;
    S.tank.forEach((q, i) => { const w = Math.min(q, ((S.pour[i] > 0 ? POUR : 0) + (S.open[i] ? RUN : 0)) * dt); S.pour[i] = Math.max(0, S.pour[i] - dt); S.tank[i] -= w; S.drop += w; if (S.tank[i] < .5) S.tank[i] = S.open[i] = S.pour[i] = 0; }); S.bag.forEach((q, i) => { if (S.dump[i] > 0) { S.dump[i] -= dt; const w = Math.min(q, 240 * dt); S.bag[i] -= w; S.drop += w; } });
    for (let i = 0; i < 14; i++) { S.vent[i] = Math.max(0, S.vent[i] - dt); if (S.held[i] || S.vent[i] > 0) { const m = FLOW * dt / VOL[i] * rho(S.h) / 1.225; const w = Math.min(S.gas[i], m); S.gas[i] -= w; S.lost += w * VOL[i]; } const over = fill(i) - 1; if (over > 0) { const w = Math.min(over + .0004, .004 * dt * (1 + over * 400)); S.gas[i] -= w; S.lost += w * VOL[i]; S.blown += w * VOL[i]; S.auto[i] = 1.2; } else S.auto[i] = Math.max(0, S.auto[i] - dt); }
    // sun, rain, fuel
    S.warm += (S.sun - S.warm) * Math.min(1, dt / 90); const wt = S.rain * 2600; S.wet += (wt - S.wet) * Math.min(1, dt / (S.rain ? 120 : 200)); if (S.rain) for (const i of [2, 3, 4]) S.tank[i] = Math.min(2000, S.tank[i] + S.rain * 1.1 * dt);
    S.U += (SPEEDS[S.order] - S.U) * Math.min(1, dt / 35); const burn = [0, 28, 62, 130][S.order] * 4 / 3600 * (1 + Math.abs(S.pitch) * .03) * dt; S.fuel = Math.max(0, S.fuel - burn);
    // trim, then height
    const tilt = clamp((moment() - S.M0) / STIFF + S.el * .55 * (S.U / 34.7) ** 2, -14, 14); S.pitch += (tilt - S.pitch) * Math.min(1, dt / 9);
    const net = lift() - weight() + dyn(), m = weight() + 200000, vr = S.v - S.wind; if (S.lock != null) { S.v = 0; S.h = S.lock; return; } S.v += (net * 9.81 - .5 * rho(S.h) * 8000 * vr * Math.abs(vr)) / m * dt; S.h += S.v * dt; if (S.h <= 0) { if (!S.ground && S.v < -.02) S.hit = { v: -S.v, pitch: S.pitch, t: S.t }; S.h = 0; S.ground = true; if (S.v < 0) S.v = 0; } else if (S.h > .3) S.ground = false; }
  // hours in a moment: only the fuel is counted, she is held at her height by the elevators
  const hours = n => { const b = Math.min(S.fuel, n * 520); S.fuel -= b; return b; };
  return { S, fill, lift, water, weight, heavy, dyn, top, set, act, step, hours, moment, X0, tilt: () => (moment() - S.M0) / STIFF };
}
