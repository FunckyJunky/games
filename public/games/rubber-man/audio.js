'use strict';
/* =====================================================================
   AUDIO: rain, fire, crowd, a little generative noir band, sound effects.
   Everything is synthesised with WebAudio, no files.
   ===================================================================== */
const AU = {
  ctx: null, on: false, mood: 'none', want: 'none',
  vol: { music: 0.7, sfx: 0.9 },
  duck: 1,
};

AU.init = function () {
  if (AU.ctx) { if (AU.ctx.state !== 'running') AU.ctx.resume(); return; }
  const AC = window.AudioContext || window.webkitAudioContext;
  if (!AC) return;
  try { if (navigator.audioSession) navigator.audioSession.type = 'playback'; } catch (e) {}
  const c = AU.ctx = new AC();
  AU.master = c.createGain(); AU.master.gain.value = 0.9;
  const comp = c.createDynamicsCompressor(); comp.threshold.value = -16; comp.ratio.value = 4;
  AU.master.connect(comp); comp.connect(c.destination);
  AU.music = c.createGain(); AU.music.gain.value = AU.vol.music * 0.5;
  AU.mhp = c.createBiquadFilter(); AU.mhp.type = 'highpass'; AU.mhp.frequency.value = 20;
  AU.mlp = c.createBiquadFilter(); AU.mlp.type = 'lowpass'; AU.mlp.frequency.value = 18000;
  AU.music.connect(AU.mhp); AU.mhp.connect(AU.mlp); AU.mlp.connect(AU.master);
  AU.fx = c.createGain(); AU.fx.gain.value = AU.vol.sfx; AU.fx.connect(AU.master);
  AU.amb = c.createGain(); AU.amb.gain.value = AU.vol.sfx * 0.8; AU.amb.connect(AU.master);
  // reverb
  AU.verb = c.createConvolver(); AU.verb.buffer = AU.impulse(2.8, 2.2);
  AU.verbIn = c.createGain(); AU.verbIn.gain.value = 0.5;
  AU.verbIn.connect(AU.verb); AU.verb.connect(AU.master);
  // noise buffers
  AU.white = AU.noiseBuf('white', 3); AU.brown = AU.noiseBuf('brown', 3); AU.pink = AU.noiseBuf('pink', 3);
  // rain bed
  AU.rain = AU.loop(AU.pink, 'bandpass', 2400, 0.4, AU.amb); AU.rain.g.gain.value = 0;
  AU.rainLow = AU.loop(AU.brown, 'lowpass', 500, 0.7, AU.amb); AU.rainLow.g.gain.value = 0;
  // crowd murmur
  AU.crowd = AU.loop(AU.pink, 'bandpass', 600, 1.2, AU.amb); AU.crowd.g.gain.value = 0;
  AU.nextT = c.currentTime + 0.1; AU.step = 0; AU.bar = 0;
  AU.on = true;
};

AU.impulse = function (sec, decay) {
  const c = AU.ctx, n = Math.floor(c.sampleRate * sec), b = c.createBuffer(2, n, c.sampleRate);
  for (let ch = 0; ch < 2; ch++) { const d = b.getChannelData(ch); for (let i = 0; i < n; i++) d[i] = (Math.random() * 2 - 1) * Math.pow(1 - i / n, decay); }
  return b;
};
AU.noiseBuf = function (kind, sec) {
  const c = AU.ctx, n = Math.floor(c.sampleRate * sec), b = c.createBuffer(1, n, c.sampleRate), d = b.getChannelData(0);
  let last = 0, b0 = 0, b1 = 0, b2 = 0;
  for (let i = 0; i < n; i++) {
    const w = Math.random() * 2 - 1;
    if (kind === 'white') d[i] = w;
    else if (kind === 'brown') { last = (last + 0.02 * w) / 1.02; d[i] = last * 3.5; }
    else { b0 = 0.997 * b0 + w * 0.029; b1 = 0.985 * b1 + w * 0.032; b2 = 0.95 * b2 + w * 0.048; d[i] = (b0 + b1 + b2 + w * 0.02) * 1.6; }
  }
  return b;
};
AU.loop = function (buf, type, f, q, dest) {
  const c = AU.ctx, s = c.createBufferSource(); s.buffer = buf; s.loop = true;
  const fl = c.createBiquadFilter(); fl.type = type; fl.frequency.value = f; fl.Q.value = q;
  const g = c.createGain(); s.connect(fl); fl.connect(g); g.connect(dest); s.start();
  return { s, f: fl, g };
};
AU.set = function (param, v, t = 0.4) { if (!AU.ctx) return; param.cancelScheduledValues(AU.ctx.currentTime); param.setTargetAtTime(v, AU.ctx.currentTime, t); };

AU.setRain = function (level, indoor) {
  if (!AU.on) return;
  AU.set(AU.rain.g.gain, level * (indoor ? 0.05 : 0.16), 0.8);
  AU.set(AU.rain.f.frequency, indoor ? 900 : 2600, 0.8);
  AU.set(AU.rainLow.g.gain, level * (indoor ? 0.12 : 0.1), 0.8);
};
AU.setCrowd = function (v) { if (AU.on) AU.set(AU.crowd.g.gain, v * 0.09, 0.6); };
AU.setVolumes = function () {
  if (!AU.on) return;
  AU.set(AU.music.gain, AU.vol.music * 0.5 * AU.duck, 0.25);
  AU.set(AU.fx.gain, AU.vol.sfx, 0.1);
  AU.set(AU.amb.gain, AU.vol.sfx * 0.8, 0.1);
};
AU.setDuck = function (d) { if (AU.duck !== d) { AU.duck = d; AU.setVolumes(); } };

/* ---------- small instruments ---------- */
const mtof = m => 440 * Math.pow(2, (m - 69) / 12);
AU.env = function (g, t, a, peak, d, sus = 0.0001) {
  g.gain.setValueAtTime(0.0001, t); g.gain.exponentialRampToValueAtTime(Math.max(peak, 0.0002), t + a);
  g.gain.exponentialRampToValueAtTime(Math.max(sus, 0.0001), t + a + d);
};
AU.osc = function (type, f, t, dur, dest, vol, a = 0.005, detune = 0) {
  const c = AU.ctx, o = c.createOscillator(), g = c.createGain();
  o.type = type; o.frequency.setValueAtTime(f, t); o.detune.value = detune;
  AU.env(g, t, a, vol, dur);
  o.connect(g); g.connect(dest); o.start(t); o.stop(t + a + dur + 0.05);
  return { o, g };
};
AU.noise = function (t, dur, type, f, q, vol, dest, buf) {
  const c = AU.ctx, s = c.createBufferSource(); s.buffer = buf || AU.white;
  const fl = c.createBiquadFilter(); fl.type = type; fl.frequency.setValueAtTime(f, t); fl.Q.value = q;
  const g = c.createGain(); AU.env(g, t, 0.004, vol, dur);
  s.connect(fl); fl.connect(g); g.connect(dest);
  s.start(t, Math.random() * 2); s.stop(t + dur + 0.1);
  return { s, f: fl, g };
};
AU.bass = function (t, m, v = 0.5) {
  const f = mtof(m), x = AU.osc('triangle', f, t, 0.55, AU.music, v * 0.55, 0.004);
  x.o.frequency.exponentialRampToValueAtTime(f * 0.985, t + 0.5);
  AU.osc('sine', f * 2, t, 0.12, AU.music, v * 0.12, 0.002);
};
AU.piano = function (t, m, v = 0.3, dur = 2.2) {
  const f = mtof(m), c = AU.ctx, g = c.createGain();
  AU.env(g, t, 0.004, v, dur);
  g.connect(AU.music); g.connect(AU.verbIn);
  [[1, 1], [2, 0.45], [3, 0.18], [4.02, 0.08]].forEach(([h, a]) => {
    const o = c.createOscillator(), og = c.createGain(); o.type = 'sine'; o.frequency.value = f * h; og.gain.value = a;
    o.connect(og); og.connect(g); o.start(t); o.stop(t + dur + 0.1);
  });
};
AU.vibe = function (t, m, v = 0.18, dur = 1.6) {
  const c = AU.ctx, f = mtof(m), g = c.createGain(), o = c.createOscillator(), lfo = c.createOscillator(), lg = c.createGain();
  o.type = 'sine'; o.frequency.value = f; lfo.frequency.value = 5.5; lg.gain.value = 0.35;
  const trem = c.createGain(); trem.gain.value = 0.65; lfo.connect(lg); lg.connect(trem.gain);
  AU.env(g, t, 0.003, v, dur);
  o.connect(trem); trem.connect(g); g.connect(AU.music); g.connect(AU.verbIn);
  o.start(t); lfo.start(t); o.stop(t + dur + 0.1); lfo.stop(t + dur + 0.1);
};
AU.pad = function (t, ms, dur, v = 0.06, type = 'sawtooth', cut = 900) {
  const c = AU.ctx, fl = c.createBiquadFilter(), g = c.createGain();
  fl.type = 'lowpass'; fl.frequency.value = cut;
  g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(v, t + dur * 0.35); g.gain.linearRampToValueAtTime(0.0001, t + dur);
  fl.connect(g); g.connect(AU.music); g.connect(AU.verbIn);
  ms.forEach(m => [-7, 7].forEach(dt => { const o = c.createOscillator(); o.type = type; o.frequency.value = mtof(m); o.detune.value = dt; o.connect(fl); o.start(t); o.stop(t + dur + 0.05); }));
};
AU.brush = function (t, v = 0.12) { AU.noise(t, 0.16, 'bandpass', 5200, 0.7, v, AU.music); };
AU.kick = function (t, v = 0.5) { const x = AU.osc('sine', 110, t, 0.25, AU.music, v); x.o.frequency.exponentialRampToValueAtTime(42, t + 0.2); };
AU.snare = function (t, v = 0.22) { AU.noise(t, 0.14, 'bandpass', 1800, 0.8, v, AU.music); AU.osc('triangle', 190, t, 0.07, AU.music, v * 0.5); };
AU.tick = function (t, v = 0.15) { AU.noise(t, 0.02, 'highpass', 6000, 1, v, AU.music); };
AU.tuba = function (t, m, v = 0.4) {
  const c = AU.ctx, f = mtof(m), o = c.createOscillator(), fl = c.createBiquadFilter(), g = c.createGain();
  o.type = 'sawtooth'; o.frequency.value = f; fl.type = 'lowpass'; fl.frequency.setValueAtTime(260, t); fl.frequency.linearRampToValueAtTime(700, t + 0.05); fl.frequency.linearRampToValueAtTime(300, t + 0.3);
  AU.env(g, t, 0.02, v, 0.32); o.connect(fl); fl.connect(g); g.connect(AU.music); o.start(t); o.stop(t + 0.4);
};
AU.brass = function (t, ms, v = 0.07, dur = 0.22) {
  const c = AU.ctx, fl = c.createBiquadFilter(), g = c.createGain();
  fl.type = 'lowpass'; fl.frequency.setValueAtTime(600, t); fl.frequency.linearRampToValueAtTime(2200, t + 0.04); fl.frequency.linearRampToValueAtTime(900, t + dur);
  AU.env(g, t, 0.015, v, dur); fl.connect(g); g.connect(AU.music); g.connect(AU.verbIn);
  ms.forEach((m, i) => { const o = c.createOscillator(); o.type = 'sawtooth'; o.frequency.value = mtof(m); o.detune.value = (i % 2 ? 9 : -9); o.connect(fl); o.start(t); o.stop(t + dur + 0.05); });
};

/* ---------- moods: a step sequencer that runs a bit ahead of time ---------- */
const MOODS = {
  none: { bpm: 60 },
  noir: { bpm: 74, swing: 0.62 },
  tense: { bpm: 58 },
  dread: { bpm: 50 },
  festival: { bpm: 116 },
  radio: { bpm: 92, swing: 0.62, radio: 1 },
  archive: { bpm: 64 },
  chase: { bpm: 148 },
  white: { bpm: 60 },
  hope: { bpm: 68 },
};
AU.setMood = function (m) {
  if (!AU.on || AU.mood === m) return;
  AU.mood = m; AU.step = 0; AU.bar = 0;
  const md = MOODS[m] || MOODS.none;
  AU.set(AU.mhp.frequency, md.radio ? 380 : 20, 0.3);
  AU.set(AU.mlp.frequency, md.radio ? 2600 : 18000, 0.3);
  if (AU.drone) { try { AU.drone.forEach(o => o.stop(AU.ctx.currentTime + 1.5)); AU.droneG.gain.setTargetAtTime(0.0001, AU.ctx.currentTime, 0.5); } catch (e) {} AU.drone = null; }
  if (m === 'dread' || m === 'white' || m === 'tense') {
    const c = AU.ctx, g = AU.droneG = c.createGain(), fl = c.createBiquadFilter();
    fl.type = 'lowpass'; fl.frequency.value = m === 'white' ? 3000 : 260;
    g.gain.value = 0.0001; g.gain.setTargetAtTime(m === 'white' ? 0.018 : 0.07, c.currentTime, 2);
    const fs = m === 'white' ? [1760, 1763.5] : m === 'tense' ? [mtof(26), mtof(26) * 1.004] : [mtof(26), mtof(27)];
    AU.drone = fs.map(f => { const o = c.createOscillator(); o.type = m === 'white' ? 'sine' : 'sawtooth'; o.frequency.value = f; o.connect(fl); o.start(); return o; });
    fl.connect(g); g.connect(AU.music);
  }
  AU.nextT = AU.ctx.currentTime + 0.12;
};

const PROG = {
  noir: [[50, 53, 57, 60], [46, 50, 53, 57], [43, 46, 50, 53], [45, 49, 52, 55]],         // Dm7 Bbmaj7 Gm7 A7
  radio: [[48, 52, 55, 59], [45, 48, 52, 55], [50, 53, 57, 60], [43, 47, 50, 53]],       // Cmaj7 Am7 Dm7 G7
  hope: [[50, 57, 62, 65], [46, 53, 58, 62], [41, 53, 57, 60], [48, 55, 60, 64]],        // Dm Bb F C
};
const BLUES = [62, 65, 67, 68, 69, 72, 74, 77];

AU.tick16 = function (t, s) {
  const m = AU.mood, beat = s % 4 === 0, q = s / 4 | 0, bar = AU.bar, R = Math.random;
  if (m === 'noir') {
    const ch = PROG.noir[bar % 4];
    if (beat) { AU.bass(t, ch[[0, 2, 1, 3][q]] - 12 + (q === 3 && R() < 0.4 ? 1 : 0), 0.55); }
    if (s === 4 || s === 12) AU.brush(t, 0.1);
    if (s % 2 === 0 && R() < 0.5) AU.brush(t, 0.035);
    if ((s === 6 || s === 14) && R() < 0.35) ch.slice(1).forEach(n => AU.piano(t, n + 12, 0.05, 1.4));
    if (R() < 0.07) AU.piano(t, BLUES[R() * BLUES.length | 0], 0.09, 2.6);
  } else if (m === 'radio') {
    const ch = PROG.radio[bar % 4];
    if (beat) AU.bass(t, ch[q % 2 ? 2 : 0] - 12, 0.45);
    if (s === 4 || s === 12) AU.brush(t, 0.12);
    if (s === 0 || s === 6) ch.forEach(n => AU.vibe(t, n + 12, 0.05, 1.2));
    if (R() < 0.08) AU.vibe(t, ch[R() * 4 | 0] + 24, 0.06, 0.9);
  } else if (m === 'tense') {
    if (s === 0 || s === 8) AU.bass(t, 38, 0.45);
    if (s === 0 && bar % 2 === 0) AU.pad(t, [62, 63], 4, 0.025, 'triangle', 1400);
    if (R() < 0.04) AU.piano(t, 74 + (R() * 3 | 0), 0.07, 3);
    if (s === 0 || s === 3) AU.kick(t, 0.25);
  } else if (m === 'dread') {
    if (s === 0 && bar % 2 === 0) AU.pad(t, [38, 39, 45], 8, 0.04, 'sawtooth', 500);
    if (R() < 0.025) AU.piano(t, 86 + (R() * 4 | 0), 0.05, 4);
    if (R() < 0.01) AU.piano(t, 26, 0.25, 4);
  } else if (m === 'festival') {
    const roots = [53, 48, 53, 48, 58, 53, 48, 53], r = roots[bar % 8];
    if (s === 0 || s === 8) AU.tuba(t, r - 12 + (s === 8 ? 7 : 0), 0.4);
    if (s === 4 || s === 12) { AU.brass(t, [r + 4, r + 7, r + 12], 0.05); AU.snare(t, 0.14); }
    const mel = [65, 69, 72, 69, 67, 64, 60, 64];
    if (s % 4 === 2 && R() < 0.6) { let n = mel[(s / 2 + bar) % 8 | 0] + 12; if (bar % 4 === 3 && s === 14) n += 1; AU.vibe(t, n, 0.05, 0.4); }
  } else if (m === 'archive') {
    if (beat) AU.tick(t, 0.1);
    if (s === 0 && bar % 2 === 0) AU.piano(t, [38, 41, 36, 43][(bar / 2 | 0) % 4], 0.22, 4);
    if (R() < 0.05) AU.piano(t, [62, 65, 69, 72][R() * 4 | 0], 0.06, 3);
    if (s === 0 && bar % 4 === 0) AU.pad(t, [50, 57, 60], 8, 0.02, 'triangle', 1200);
  } else if (m === 'chase') {
    const pat = [38, 38, 39, 38, 38, 41, 38, 39];
    if (s % 2 === 0) AU.bass(t, pat[(s / 2) % 8] + (bar % 4 === 3 ? 1 : 0), 0.5);
    if (s === 0 || s === 8) AU.kick(t, 0.55);
    if (s === 4 || s === 12) AU.snare(t, 0.12);
    if (s % 4 === 2) AU.noise(t, 0.05, 'highpass', 7000, 1, 0.05, AU.music);
    if (s === 0 && bar % 2 === 0) AU.pad(t, [74, 75], 3.2, 0.02, 'sawtooth', 3000);
  } else if (m === 'white') {
    if (beat) { AU.kick(t, 0.18); AU.noise(t, 0.04, 'bandpass', 900, 2, 0.08, AU.music); }
    if (s === 8) AU.tick(t, 0.06);
  } else if (m === 'hope') {
    const ch = PROG.hope[bar % 4];
    if (s % 4 === 0) AU.piano(t, ch[q] + (q === 0 ? -12 : 0), 0.18, 2.5);
    if (s % 4 === 2 && R() < 0.5) AU.piano(t, ch[(q + 2) % 4] + 12, 0.07, 2);
    if (s === 0) AU.pad(t, ch.slice(1), 3.4, 0.022, 'triangle', 1600);
  }
};

AU.update = function () {
  if (!AU.on || AU.ctx.state !== 'running') return;
  const md = MOODS[AU.mood] || MOODS.none;
  const s16 = 60 / md.bpm / 4;
  while (AU.nextT < AU.ctx.currentTime + 0.25) {
    let t = AU.nextT;
    if (md.swing && AU.step % 2 === 1) t += s16 * (md.swing - 0.5) * 2;
    if (AU.mood !== 'none') AU.tick16(t, AU.step);
    AU.nextT += s16; AU.step = (AU.step + 1) % 16; if (AU.step === 0) AU.bar++;
  }
  // fire crackle
  if (AU.fireOn && Math.random() < 0.35) {
    const t = AU.ctx.currentTime + Math.random() * 0.05;
    AU.noise(t, 0.01 + Math.random() * 0.03, 'highpass', 1500 + Math.random() * 3000, 1, 0.04 + Math.random() * 0.08, AU.amb);
    if (Math.random() < 0.1) AU.noise(t, 0.4, 'lowpass', 300, 1, 0.06, AU.amb, AU.brown);
  }
};

/* ---------- sound effects ---------- */
AU.sfx = function (id, o = {}) {
  if (!AU.on || AU.ctx.state !== 'running') return;
  const c = AU.ctx, t = c.currentTime + 0.01, D = AU.fx, R = Math.random;
  switch (id) {
    case 'step': {
      AU.noise(t, 0.06, 'lowpass', 380 + R() * 200, 1, 0.22 * (o.v || 1), D, AU.brown);
      if (o.wet) AU.noise(t + 0.01, 0.09, 'bandpass', 2400 + R() * 1500, 1.5, 0.05, D);
      break;
    }
    case 'steps': for (let i = 0; i < 6; i++) AU.noise(t + i * 0.28, 0.07, 'lowpass', 420, 1, 0.2, D, AU.brown); break;
    case 'squeak': {
      const n = o.n || 3 + (R() * 3 | 0);
      for (let i = 0; i < n; i++) {
        const tt = t + i * (0.07 + R() * 0.05), f = 1500 + R() * 900;
        const x = AU.osc('triangle', f, tt, 0.06 + R() * 0.05, D, 0.07, 0.004);
        const l = c.createOscillator(), lg = c.createGain(); l.frequency.value = 55 + R() * 30; lg.gain.value = f * 0.12; l.connect(lg); lg.connect(x.o.frequency); l.start(tt); l.stop(tt + 0.2);
        x.o.frequency.linearRampToValueAtTime(f * (0.8 + R() * 0.5), tt + 0.1);
        x.g.connect(AU.verbIn);
      }
      break;
    }
    case 'knock': for (let i = 0; i < 3; i++) { const tt = t + i * 0.24; AU.osc('sine', 120, tt, 0.14, D, 0.5); AU.noise(tt, 0.05, 'lowpass', 900, 1, 0.3, D, AU.brown); } break;
    case 'door': { const x = AU.osc('sawtooth', 90, t, 0.7, D, 0.05, 0.08); x.o.frequency.linearRampToValueAtTime(140 + R() * 60, t + 0.6); AU.noise(t + 0.7, 0.12, 'lowpass', 500, 1, 0.3, D, AU.brown); break; }
    case 'cloth': AU.noise(t, 0.3, 'bandpass', 1200, 0.6, 0.12, D); break;
    case 'paper': case 'rustle': for (let i = 0; i < 4; i++) AU.noise(t + i * 0.05, 0.06, 'bandpass', 3000 + R() * 3000, 1.2, 0.08, D); break;
    case 'static': AU.noise(t, 0.6, 'bandpass', 2000, 0.5, 0.12, D); break;
    case 'bell': [1, 1.5, 2.4].forEach((h, i) => { const x = AU.osc('sine', 1320 * h, t + i * 0.01, 1.2, D, 0.08 / (i + 1)); x.g.connect(AU.verbIn); }); break;
    case 'sting': {
      [37, 38, 44, 49, 50].forEach(m => { const x = AU.osc('sawtooth', mtof(m + 12), t, 2.2, D, 0.045, 0.01, R() * 20 - 10); x.g.connect(AU.verbIn); });
      AU.noise(t, 1.2, 'lowpass', 200, 1, 0.5, D, AU.brown);
      break;
    }
    case 'flash': AU.noise(t, 0.2, 'highpass', 2000, 1, 0.3, D); AU.osc('sine', 3000, t, 0.4, D, 0.05); break;
    case 'whoosh': { const x = AU.noise(t, 1.0, 'bandpass', 300, 1, 0.3, D, AU.pink); x.f.frequency.exponentialRampToValueAtTime(2200, t + 0.8); break; }
    case 'cheer': { const x = AU.noise(t, 1.6, 'bandpass', 900, 0.6, 0.18, D, AU.pink); x.f.frequency.linearRampToValueAtTime(1300, t + 0.6); break; }
    case 'needle': AU.noise(t, 0.8, 'bandpass', 3500, 1, 0.06, D); break;
    case 'needle_off': { AU.noise(t, 0.25, 'bandpass', 1200, 1, 0.12, D); break; }
    case 'switch': AU.noise(t, 0.03, 'highpass', 2000, 1, 0.4, D); AU.osc('square', 80, t, 0.05, D, 0.1); break;
    case 'match': { AU.noise(t, 0.12, 'bandpass', 3000, 1, 0.3, D); const x = AU.noise(t + 0.1, 0.9, 'bandpass', 900, 0.6, 0.12, D, AU.pink); x.f.frequency.linearRampToValueAtTime(500, t + 0.9); break; }
    case 'drawer': AU.noise(t, 0.35, 'lowpass', 700, 1, 0.25, D, AU.brown); AU.osc('sine', 600, t + 0.33, 0.1, D, 0.05); break;
    case 'stamp': AU.osc('sine', 90, t, 0.12, D, 0.45); AU.noise(t, 0.05, 'lowpass', 1200, 1, 0.3, D, AU.brown); break;
    case 'pen': for (let i = 0; i < 6; i++) AU.noise(t + i * 0.07, 0.06, 'bandpass', 4000 + R() * 2000, 2, 0.06, D); break;
    case 'pickup': AU.osc('sine', 880, t, 0.15, D, 0.1); AU.osc('sine', 1320, t + 0.08, 0.2, D, 0.08); break;
    case 'name': [72, 76, 79, 84].forEach((m, i) => { const x = AU.osc('sine', mtof(m), t + i * 0.09, 1.6, D, 0.07); x.g.connect(AU.verbIn); }); break;
    case 'heart': AU.kick(t, 0.5); AU.kick(t + 0.22, 0.35); break;
    case 'thunder': { const x = AU.noise(t, 3.5, 'lowpass', 900, 0.7, 0.6, D, AU.brown); x.f.frequency.exponentialRampToValueAtTime(120, t + 3); break; }
    case 'catch': AU.osc('triangle', 660, t, 0.08, D, 0.12); AU.osc('triangle', 990, t + 0.06, 0.12, D, 0.1); break;
    case 'burn': AU.noise(t, 0.3, 'highpass', 2500, 1, 0.12, D); break;
    case 'caught': { AU.sfx('squeak', { n: 6 }); const x = AU.noise(t, 0.9, 'bandpass', 1500, 2, 0.3, D, AU.pink); x.f.frequency.exponentialRampToValueAtTime(200, t + 0.8); break; }
    case 'hide': AU.noise(t, 0.25, 'bandpass', 900, 0.6, 0.15, D); break;
    case 'ui': AU.osc('triangle', 520, t, 0.04, D, 0.06); break;
    case 'choice': AU.osc('sine', 392, t, 0.2, D, 0.06); AU.osc('sine', 587, t + 0.05, 0.25, D, 0.05); break;
    case 'iris': AU.osc('sine', 220, t, 0.3, D, 0.04); break;
    case 'chapter': [38, 50, 53, 57, 62].forEach((m, i) => AU.piano(t + i * 0.02, m, 0.16, 3.5)); break;
    case 'nameSay': [74, 79].forEach((m, i) => { const x = AU.osc('sine', mtof(m), t + i * 0.05, 1.2, D, 0.05); x.g.connect(AU.verbIn); }); break;
  }
};

/* =====================================================================
   TTS: every line is spoken. Voices are picked per character from what
   the device has; pitch and rate make the rest of the difference.
   ===================================================================== */
const TTS = {
  ok: 'speechSynthesis' in window && 'SpeechSynthesisUtterance' in window,
  voices: [], male: [], female: [], any: [], speaking: false, unlocked: false,
  on: true, rate: 1, jackVoice: '',
};
const VOICE_BAD = /Bad News|Bells|Boing|Bubbles|Cellos|Good News|Jester|Organ|Superstar|Trinoids|Whisper|Wobble|Zarvox|Bahh|Albert|Hysterical|Deranged|Novelty/i;
const VOICE_M = /\b(Daniel|Alex|Arthur|Aaron|Rishi|Oliver|Thomas|Gordon|Lee|Tom|Evan|Nathan|Fred|Ralph|Bruce|Junior|Reed|Rocko|Eddy|Grandpa|David|Mark|Guy|Ryan|George|Christopher|Eric|Andrew|Brian|Roger|Steffan|Davis|Liam|William|Jason|Tony|Male|Matthew|James|Noah|Ethan|Sam)\b/i;
const VOICE_F = /\b(Samantha|Karen|Moira|Tessa|Fiona|Victoria|Allison|Ava|Susan|Serena|Kate|Martha|Catherine|Nicky|Zoe|Kathy|Veena|Flo|Grandma|Shelley|Sandy|Zira|Hazel|Aria|Jenny|Sonia|Libby|Michelle|Emma|Female|Joanna|Salli|Kimberly|Ivy|Amy|Olivia|Natasha|Clara|Jane|Nancy|Sara|Ana|Heather|Linda|Elizabeth|Google US English|Google UK English Female)\b/i;

TTS.score = function (v) {
  let s = 0;
  if (/Premium/i.test(v.name)) s += 40;
  if (/Enhanced/i.test(v.name)) s += 30;
  if (/Natural|Neural|Online/i.test(v.name)) s += 25;
  if (/Google/i.test(v.name)) s += 12;
  if (/^en[-_](US|GB)/i.test(v.lang)) s += 8;
  if (/^en[-_](AU|IE|CA|ZA)/i.test(v.lang)) s += 4;
  if (v.localService) s += 2;
  if (/Grandpa|Grandma|Eddy|Flo|Reed|Rocko|Sandy|Shelley|Junior|Ralph|Fred/i.test(v.name)) s -= 15;
  return s;
};
TTS.load = function () {
  if (!TTS.ok) return;
  const all = speechSynthesis.getVoices().filter(v => /^en/i.test(v.lang) && !VOICE_BAD.test(v.name));
  if (!all.length) return;
  // one voice per name (Chrome lists some twice)
  const seen = new Set(); const vs = [];
  all.sort((a, b) => TTS.score(b) - TTS.score(a)).forEach(v => { if (!seen.has(v.name)) { seen.add(v.name); vs.push(v); } });
  TTS.voices = vs;
  TTS.male = vs.filter(v => VOICE_M.test(v.name) && !VOICE_F.test(v.name.replace(/Google UK English Male/, '')));
  TTS.female = vs.filter(v => VOICE_F.test(v.name) && !TTS.male.includes(v));
  TTS.any = vs;
  if (typeof onVoicesReady === 'function') onVoicesReady();
};
TTS.init = function () {
  if (!TTS.ok) return;
  TTS.load();
  speechSynthesis.onvoiceschanged = TTS.load;
  setTimeout(TTS.load, 600); setTimeout(TTS.load, 2000);
};
TTS.unlock = function () {
  if (!TTS.ok || TTS.unlocked) return;
  TTS.unlocked = true;
  try { const u = new SpeechSynthesisUtterance(' '); u.volume = 0; speechSynthesis.speak(u); } catch (e) {}
};
TTS.cfg = function (who) {
  const ch = CHARS[who] || CHARS.n, vc = ch.voice;
  let v = null, pitch = vc.pitch, rate = vc.rate;
  if (who === 'n' || who === 'jack') {
    if (TTS.jackVoice) v = TTS.voices.find(x => x.name === TTS.jackVoice) || null;
  }
  if (!v) {
    const list = vc.sex === 'f' ? TTS.female : TTS.male;
    if (list.length) v = list[vc.slot % list.length];
    else if (TTS.any.length) { v = TTS.any[vc.slot % TTS.any.length]; if (vc.sex === 'f') pitch = Math.min(2, pitch * 1.3); else pitch *= 0.85; }
  }
  // the Rubber Man: as deep and slow as the device allows
  if (who === 'rubber') { pitch = 0.1; rate = 0.74; }
  return { v, pitch: Math.max(0.1, Math.min(2, pitch)), rate: Math.max(0.5, Math.min(1.8, rate * TTS.rate)) };
};
TTS.chunks = function (text) {
  const out = []; const re = /[^.!?…]+[.!?…]*["'”’)]*\s*/g; let m, i = 0;
  while ((m = re.exec(text))) { out.push({ t: m[0], at: m.index }); i = re.lastIndex; if (m[0] === '') break; }
  if (!out.length) out.push({ t: text, at: 0 });
  // merge very short pieces into their neighbour so the voice doesn't stutter
  const merged = [];
  out.forEach(c => { const last = merged[merged.length - 1]; if (last && (last.t.length < 28 || c.t.length < 12) && last.t.length + c.t.length < 180) last.t += c.t; else merged.push({ t: c.t, at: c.at }); });
  return merged;
};
/* speak text; onProgress(charIndex) as words are reached; resolves when done or stopped */
TTS.speak = function (text, who, opts = {}, onProgress) {
  return new Promise(resolve => {
    if (!TTS.ok || !TTS.on || !TTS.voices.length && !speechSynthesis.getVoices().length) return resolve(false);
    let wasBusy = false;
    try { wasBusy = speechSynthesis.speaking || speechSynthesis.pending; if (wasBusy) speechSynthesis.cancel(); } catch (e) {}
    const cfg = TTS.cfg(who), parts = TTS.chunks(text);
    let done = false, started = false, left = parts.length;
    const finish = ok => { if (done) return; done = true; TTS.speaking = false; clearTimeout(wd); clearTimeout(hard); TTS._stop = null; resolve(ok); };
    TTS._stop = () => { try { speechSynthesis.cancel(); } catch (e) {} finish(true); };
    const est = text.length / (14 * cfg.rate) * 1000;
    const wd = setTimeout(() => { if (!started) { try { speechSynthesis.cancel(); } catch (e) {} finish(false); } }, 2600);
    const hard = setTimeout(() => finish(true), est * 2.4 + 4000);
    TTS.speaking = true;
    TTS._utts = [];
    const go = () => parts.forEach(p => {
      const u = new SpeechSynthesisUtterance(p.t);
      if (cfg.v) { u.voice = cfg.v; u.lang = cfg.v.lang; } else u.lang = 'en-US';
      u.pitch = cfg.pitch; u.rate = cfg.rate; u.volume = opts.far ? 0.8 : 1;
      u.onstart = () => { started = true; if (onProgress) onProgress(p.at, true); };
      u.onboundary = e => { if (onProgress && e.charIndex != null) onProgress(p.at + e.charIndex + (e.charLength || 0), false); };
      u.onend = () => { if (onProgress) onProgress(p.at + p.t.length, false); if (--left <= 0) finish(true); };
      u.onerror = e => { if (e.error === 'interrupted' || e.error === 'canceled') return finish(true); if (--left <= 0) finish(started); };
      TTS._utts.push(u);
      speechSynthesis.speak(u);
    });
    // Safari drops an utterance spoken in the same tick as cancel()
    if (wasBusy) setTimeout(() => { if (!done) go(); }, 70); else go();
  });
};
TTS.stop = function () { if (TTS._stop) TTS._stop(); else if (TTS.ok) try { speechSynthesis.cancel(); } catch (e) {} };
