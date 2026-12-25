// sounds.js: the fire, the rain and the wind, made on the spot. const S = createRoom(ac); S.step({ fire, rain, wind, ...}) each frame; S.click(), S.poke(), S.creak()
export function createRoom(ac) {
  const rate = ac.sampleRate, n = rate * 7 | 0, R = Math.random, out = ac.createGain(), nz = ac.createBuffer(1, n, rate), d = nz.getChannelData(0); out.gain.value = 0; const soft = ac.createDynamicsCompressor(); soft.threshold.value = -12; soft.ratio.value = 14; soft.attack.value = .001; soft.release.value = .12; out.connect(soft); soft.connect(ac.destination);   // a loud crack never distorts
  for (let i = 0; i < n; i++) d[i] = R() * 2 - 1;
  const gain = (v, to) => { const g = ac.createGain(); g.gain.value = v; g.connect(to); return g; }, band = (type, f, q, to) => { const b = ac.createBiquadFilter(); b.type = type; b.frequency.value = f; b.Q.value = q; b.connect(to); return b; };
  const src = (to, speed = 1) => { const s = ac.createBufferSource(); s.buffer = nz; s.loop = true; s.playbackRate.value = speed; s.connect(to); s.start(0, R() * 6); return s; };
  // fire: a low flutter, a soft hiss, and crackles that never come twice in the same way
  // from across the room it is soft and dull, close by it is loud and crisp
  const air = band('lowpass', 2400, .3, out), fire = gain(0, air), flut = gain(.5, fire); src(band('lowpass', 210, .5, flut), .6); src(band('bandpass', 1500, .5, gain(.035, fire)));
  // rain: far away on the roof, close by on the window
  const rain = gain(0, out); src(band('highpass', 900, .4, band('lowpass', 5200, .3, gain(.16, rain)))); src(band('bandpass', 420, .6, gain(.12, rain)), .8);
  // wind: two howls around the chimney that wander up and down
  const wind = gain(0, out), wA = gain(.5, wind), wB = gain(.3, wind), fA = band('bandpass', 320, 5, wA), fB = band('bandpass', 610, 9, wB); src(fA, .7); src(fB, .9); src(band('lowpass', 160, .4, gain(.35, wind)), .5);
  const hit = (to, at, f, q, len, v) => { const s = ac.createBufferSource(), g = ac.createGain(), b = band('bandpass', f, q, g); s.buffer = nz; s.connect(b); g.connect(to); g.gain.setValueAtTime(0, at); g.gain.linearRampToValueAtTime(v, at + .0012); g.gain.exponentialRampToValueAtTime(.0004, at + len); s.start(at, R() * 6, len + .02); s.onended = () => g.disconnect(); };
  const drop = at => { const o = ac.createOscillator(), g = ac.createGain(), f = 1300 + R() * 2200; o.frequency.setValueAtTime(f, at); o.frequency.exponentialRampToValueAtTime(f * .55, at + .035); g.gain.setValueAtTime(.05 * R() + .008, at); g.gain.exponentialRampToValueAtTime(.0004, at + .05); o.connect(g).connect(rain); o.start(at); o.stop(at + .06); o.onended = () => g.disconnect(); };
  const to = (g, v, t = .5) => g.gain.setTargetAtTime(v, ac.currentTime, t); let nC = 0, nD = 0, nF = 0, on = false;
  return {
    out,
    step(o) {   // every level 0..1; power: how high the fire burns; near: how close they are to it; duck: she is talking
      if (ac.state != 'running') return; const t = ac.currentTime; on = o.vol > 0; to(out, o.vol * (o.duck ? .45 : 1), .25); to(fire, o.fire * (.5 + o.near * 1.2), .35); air.frequency.setTargetAtTime(2400 + o.near * o.near * 13000, ac.currentTime, .35); to(rain, o.rain); to(wind, o.wind);
      if (t > nF) { nF = t + .5 + R() * 1.6; flut.gain.setTargetAtTime(.32 + R() * .3 + o.power * .4, t, .3); const g = R(); fA.frequency.setTargetAtTime(240 + g * 260, t, 1.1); fB.frequency.setTargetAtTime(480 + g * 420, t, 1.4); wA.gain.setTargetAtTime(.2 + g * .7, t, .9); wB.gain.setTargetAtTime(g * g * .5, t, 1.2); }
      if (nC < t) nC = t; while (on && o.fire > 0 && nC < t + .12) { nC += -Math.log(1 - R()) / (4 + o.power * 7); const big = R() < .07; hit(fire, nC, big ? 500 + R() * 700 : 1400 + R() * 5200, big ? 1.2 : 2.4, big ? .07 + R() * .06 : .006 + R() * .026, (big ? 1.5 : .25 + R() ** 3 * 1.7)); if (big && R() < .6) for (let i = 0; i < 4; i++) hit(fire, nC + .03 + R() * .12, 2500 + R() * 3500, 3, .012, .7); }
      if (nD < t) nD = t; while (on && o.rain > .01 && nD < t + .12) { nD += -Math.log(1 - R()) / 16; drop(nD); }
    },
    // a tune in her own hum: soft, a little breath, a little vibrato, and she slides from note to note
    tune(list, bpm = 96) { if (!on) return 0; const b = 60 / bpm, g = ac.createGain(), f1 = band('bandpass', 480, 1.1, g), f2 = band('lowpass', 1150, .6, gain(.5, g)), o = ac.createOscillator(), o2 = ac.createOscillator(), l = ac.createOscillator(), lg = ac.createGain(), air = src(band('bandpass', 1900, .8, gain(.02, g))); let t = ac.currentTime + .05; const t0 = t; o.type = 'sawtooth'; o2.type = 'triangle'; l.frequency.value = 5.1; l.connect(lg); lg.connect(o.detune); lg.connect(o2.detune); lg.gain.value = 9; o.connect(gain(.5, f1)); o.connect(gain(.16, f2)); o2.connect(gain(.55, f2)); g.gain.value = 0; g.connect(out);
      let last = 0; for (const [f, n] of list) { const d = n * b; if (f) { for (const x of [o, o2]) { if (last) x.frequency.setTargetAtTime(f, t, .035); else x.frequency.setValueAtTime(f, t); } g.gain.setTargetAtTime(.34, t, .05); g.gain.setTargetAtTime(.2, t + d * .55, d * .3 + .01); g.gain.setTargetAtTime(.05, t + d - .06, .025); last = f; } else { g.gain.setTargetAtTime(0, t, .06); last = 0; } t += d; }
      g.gain.setTargetAtTime(0, t, .12); for (const x of [o, o2, l]) { x.start(t0); x.stop(t + 1); } air.stop(t + 1); o.onended = () => g.disconnect(); return t - t0; },
    click() { if (on) { hit(out, ac.currentTime + .005, 2600, 3, .02, .8); hit(out, ac.currentTime + .05, 1700, 3, .018, .5); } },
    poke() { if (on) for (let i = 0; i < 16; i++) hit(fire, ac.currentTime + .01 + R() * .5, 900 + R() * 4500, 2, .02 + R() * .05, 1.4 * R() + .3); },
    creak() { if (!on) return; const t = ac.currentTime + .01, o = ac.createOscillator(), g = ac.createGain(), b = band('bandpass', 700, 4, g); o.type = 'sawtooth'; o.frequency.setValueAtTime(58, t); o.frequency.linearRampToValueAtTime(92, t + .35); o.frequency.linearRampToValueAtTime(66, t + .8); g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(.09, t + .1); g.gain.linearRampToValueAtTime(0, t + .85); o.connect(b); g.connect(out); o.start(t); o.stop(t + .9); o.onended = () => g.disconnect(); }
  };
}
