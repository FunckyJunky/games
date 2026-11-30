// ===== engine: the sounds (Web Audio) and the loop player =====
// drums: five kits computed sample by sample (as on the cube), played from buffers
// bass, chords, melody: small synths per note (oscillators, filters, envelopes); a room (convolver) behind them
const E = { ctx: null, master: null, bus: {}, send: {}, kits: {}, playing: false, t0: 0, next: 0, step: 0, timer: 0, gate: {}, sched: [] };

function kitSounds(kit, sr) {
  let rs = 0x1234567 + kit * 977;
  const noise = () => { rs ^= rs << 13; rs ^= rs >>> 17; rs ^= rs << 5; return (rs | 0) / 2147483648; };
  const sq = p => (p - Math.floor(p)) < 0.5 ? 1 : -1, tri = p => { p -= Math.floor(p); return p < 0.5 ? 4 * p - 1 : 3 - 4 * p; };
  const bq = (type, f, q) => { const w = 2 * Math.PI * f / sr, c = Math.cos(w), s = Math.sin(w), al = s / (2 * q), a0 = 1 + al; let b0, b1, b2;
    if (type === 0) { b0 = (1 - c) / 2; b1 = 1 - c; b2 = b0; } else if (type === 1) { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = b0; } else { b0 = al; b1 = 0; b2 = -al; }
    const k = [b0 / a0, b1 / a0, b2 / a0, -2 * c / a0, (1 - al) / a0]; let z1 = 0, z2 = 0;
    return x => { const y = k[0] * x + z1; z1 = k[1] * x - k[3] * y + z2; z2 = k[2] * x - k[4] * y; return y; }; };
  const drive = (x, k) => Math.tanh(x * k) / Math.tanh(k);
  const MET = [205.3, 304.4, 369.6, 522.7, 540, 800], metal = (t, m) => MET.reduce((a, f) => a + sq(f * m * t), 0) / 6;
  const LEN = [0.6, 0.42, 0.1, 0.42, 0.14, 0.55, 0.45, 0.6, 1.7, 0.4], PEAK = [0.95, 0.8, 0.55, 0.72, 0.42, 0.4, 0.6, 0.64, 0.45, 0.5];
  const k = kit === 3 ? 2 : kit;                               // LO-FI: the rock kit through an old sampler
  const out = [];
  for (let tr = 0; tr < 10; tr++) {
    const n = Math.round(LEN[tr] * sr), o = new Float32Array(n);
    let ph = 0, p1 = 0, p2 = 0, lf = 1;
    const f1 = bq(2, k === 2 ? 3200 : 5000, 0.8), nb = bq(k === 0 ? 1 : 2, k === 0 ? 1800 : k === 1 ? 4200 : 2800, k === 0 ? 0.7 : 0.5), nh = bq(0, k === 1 ? 12000 : 9000, 0.7);
    const rb1 = bq(2, 1700, 6), rb2 = bq(2, 450, 4), cb = bq(2, k === 1 ? 1500 : 1150, k === 1 ? 1.1 : 1.6), h1 = bq(1, kit === 3 ? 5500 : 7000, 0.7), h2 = bq(2, k === 1 ? 11000 : 9500, 0.9);
    const c1 = bq(1, 4000, 0.7), c2 = bq(0, 14000, 0.7), pb = bq(2, 2600, 1.4), s1 = bq(2, 6500, 1.2), s2 = bq(1, 4000, 0.7);
    for (let i = 0; i < n; i++) {
      const t = i / sr; let x = 0;
      switch (tr) {
        case 0: {   // kick
          let f, a; if (k === 0) { f = 48 + 85 * Math.exp(-t / 0.032); a = Math.exp(-t / 0.42); } else if (k === 1) { f = 52 + 230 * Math.exp(-t / 0.016); a = Math.exp(-t / 0.2); } else if (k === 4) { f = 45 + 180 * Math.exp(-t / 0.035); a = t < 0.16 ? 1 - t / 0.16 : 0; } else { f = 58 + 95 * Math.exp(-t / 0.02); a = Math.exp(-t / 0.17); }
          ph += f / sr;
          if (k === 4) x = sq(ph) * a * 0.8;
          else x = drive(Math.sin(2 * Math.PI * ph) * a, k === 0 ? 2.2 : k === 1 ? 3 : 2.4) + f1(noise()) * Math.exp(-t / (k === 2 ? 0.006 : 0.003)) * (k === 2 ? 0.9 : k === 1 ? 0.6 : 0.35);
          break; }
        case 1: {   // snare
          if (k === 4) { if (i % 3 === 0) { const b = (lf ^ (lf >> 1)) & 1; lf = (lf >> 1) | (b << 14); } x = ((lf & 1) ? 1 : -1) * Math.exp(-t / 0.09) * 0.7 + (t < 0.03 ? sq(220 * t) * 0.5 : 0); }
          else { p1 += (k === 0 ? 185 : 190) * (1 + 0.3 * Math.exp(-t / 0.01)) / sr; p2 += (k === 0 ? 330 : 285) / sr;
            const tone = (Math.sin(2 * Math.PI * p1) * 0.7 + Math.sin(2 * Math.PI * p2) * 0.4) * Math.exp(-t / (k === 1 ? 0.05 : k === 0 ? 0.07 : 0.09));
            const nz = nh(nb(noise())) * Math.exp(-t / (k === 0 ? 0.13 : k === 1 ? 0.17 : 0.21)) * (t < 0.002 ? t / 0.002 : 1);
            x = drive(tone * 0.9, 1.6) + nz * (k === 1 ? 1.3 : k === 0 ? 0.9 : 1.15); }
          break; }
        case 2: {   // rim
          if (k === 4) x = sq(820 * t) * (t < 0.025 ? 1 - t / 0.025 : 0);
          else { const e = (i === 0 ? 1 : 0) + noise() * Math.exp(-t / 0.0015); x = (rb1(e) * 3 + rb2(e) * 1.2) * Math.exp(-t / (k === 2 ? 0.03 : 0.02)); if (k === 2) x += Math.sin(2 * Math.PI * 520 * t) * Math.exp(-t / 0.02) * 0.4; }
          break; }
        case 3: {   // clap: three quick hands, then the room
          const tb = t % 0.0105, e = t < 0.032 ? Math.exp(-tb / 0.0028) : Math.exp(-(t - 0.032) / (k === 0 ? 0.11 : 0.15)) * 0.75;
          x = k === 4 ? (noise() > 0 ? 1 : -1) * e * 0.4 : cb(noise()) * e * 2.2; break; }
        case 4: case 5: {   // hats
          const open = tr === 5, dec = open ? (k === 0 ? 0.22 : 0.3) : (k === 0 ? 0.032 : 0.045), env = Math.exp(-t / dec) * (t < 0.0008 ? t / 0.0008 : 1);
          if (k === 4) { const b = (lf ^ (lf >> 6)) & 1; lf = (lf >> 1) | (b << 14); x = ((lf & 1) ? 1 : -1) * (open ? Math.exp(-t / 0.16) : (t < 0.03 ? 1 - t / 0.03 : 0)) * 0.6; }
          else { const src = k === 0 ? metal(t, 1) * 1.4 : k === 1 ? noise() * 0.8 + metal(t, 1.3) * 0.5 : noise() * 0.7 + metal(t, 1.7) * 0.4; x = h2(h1(src)) * env * 2.4; }
          break; }
        case 6: case 7: {   // toms
          const hi = tr === 6, f = (hi ? 196 : 128) * (1 + 0.45 * Math.exp(-t / 0.03)); ph += f / sr;
          if (k === 4) x = tri(ph) * (t < 0.2 ? 1 - t / 0.2 : 0);
          else x = drive(Math.sin(2 * Math.PI * ph) * Math.exp(-t / ((hi ? 0.22 : 0.3) * (k === 0 ? 1.4 : 1))), 2) + noise() * Math.exp(-t / 0.006) * (k === 2 ? 0.4 : 0.15);
          break; }
        case 8: {   // crash
          x = k === 4 ? noise() * Math.exp(-t / 0.35) * 0.6 : c2(c1(noise() * 0.8 + metal(t, 2.4) * 0.5 + metal(t, 3.7) * 0.3)) * Math.exp(-t / (k === 0 ? 0.65 : 0.85)) * (t < 0.002 ? t / 0.002 : 1) * 1.6; break; }
        default: {  // perc: cowbell (808, rock), shaker (909, lo-fi), a blip (chip)
          if (kit === 0 || kit === 2) x = pb((sq(540 * t) + sq(800 * t)) * 0.5) * (t < 0.015 ? 1 : 0.25 + 0.75 * Math.exp(-(t - 0.015) / 0.02)) * Math.exp(-t / 0.18) * 2.2;
          else if (kit === 4) x = sq((t < 0.02 ? 1320 : 1760) * t) * (t < 0.06 ? 1 - t / 0.06 : 0) * 0.6;
          else x = s2(s1(noise())) * (t < 0.012 ? t / 0.012 : Math.exp(-(t - 0.012) / 0.045)) * 2.4;
        }
      }
      o[i] = x;
    }
    if (kit === 3) { const lp = bq(0, 4200, 0.8); let hold = 0; const step = Math.round(sr / 11025); for (let i = 0; i < n; i++) { if (i % step === 0) hold = Math.round(o[i] * 48) / 48; o[i] = drive(lp(hold), 1.4); } }
    const hp = bq(1, 70, 0.7); let pk = 1e-6;
    for (let i = 0; i < n; i++) { o[i] = hp(o[i]); pk = Math.max(pk, Math.abs(o[i])); }
    const fade = Math.floor(n / 8); for (let i = n - fade; i < n; i++) o[i] *= (n - i) / fade;
    const g = PEAK[tr] / pk; for (let i = 0; i < n; i++) o[i] *= g;
    out.push(o);
  }
  return out;
}
function kitBuffers(kit, ctx) {
  const key = kit + '@' + ctx.sampleRate;
  if (!E.kits[key]) E.kits[key] = kitSounds(kit, ctx.sampleRate).map(a => { const b = ctx.createBuffer(1, a.length, ctx.sampleRate); b.copyToChannel(a, 0); return b; });
  return E.kits[key];
}

// ---------------------------------------------------------------------------------------- the audio graph
function makeGraph(ctx) {
  const G = { ctx, bus: {}, send: {} };
  G.master = ctx.createGain(); G.master.gain.value = 0.8;
  // glue, then a gain after it: the compressor adds make-up gain of its own
  const comp = ctx.createDynamicsCompressor(); comp.threshold.value = -16; comp.knee.value = 8; comp.ratio.value = 4; comp.attack.value = 0.003; comp.release.value = 0.18;
  const out = ctx.createGain(); out.gain.value = 0.65;
  G.master.connect(comp); comp.connect(out); out.connect(ctx.destination);
  // a room: a short decaying noise as the impulse
  const rv = ctx.createConvolver(), len = Math.round(ctx.sampleRate * 1.6), ir = ctx.createBuffer(2, len, ctx.sampleRate);
  for (let c = 0; c < 2; c++) { const d = ir.getChannelData(c); let s = 99 + c; for (let i = 0; i < len; i++) { s = (s * 16807) % 2147483647; d[i] = (s / 2147483647 * 2 - 1) * Math.pow(1 - i / len, 3.2) * 0.5; } }
  rv.buffer = ir; const rg = ctx.createGain(); rg.gain.value = 0.5; rv.connect(rg); rg.connect(G.master);
  for (const t of ['beat', 'bass', 'chords', 'melody']) {
    const g = ctx.createGain(), s = ctx.createGain(), pan = ctx.createStereoPanner ? ctx.createStereoPanner() : null;
    s.gain.value = { beat: 0.05, bass: 0, chords: 0.25, melody: 0.3 }[t];
    if (pan) { pan.pan.value = { beat: 0, bass: 0, chords: -0.15, melody: 0.15 }[t]; g.connect(pan); pan.connect(G.master); } else g.connect(G.master);
    g.connect(s); s.connect(rv);
    G.bus[t] = g;
  }
  return G;
}
function ensureAudio() {
  if (E.ctx) { if (E.ctx.state !== 'running') E.ctx.resume().catch(() => {}); return E.ctx; }
  const AC = window.AudioContext || window.webkitAudioContext;
  try { if (navigator.audioSession && navigator.audioSession.type === 'auto') navigator.audioSession.type = 'playback'; } catch (e) {}
  E.ctx = new AC({ latencyHint: 'interactive' });
  E.G = makeGraph(E.ctx);
  if (E.onCreate) E.onCreate();
  E.ctx.resume().catch(() => {});
  return E.ctx;
}

// ---------------------------------------------------------------------------------------- the instruments
const _waves = {};
function pulseWave(ctx, duty) { const k = ctx.sampleRate + ':' + duty; if (_waves[k]) return _waves[k]; const n = 32, re = new Float32Array(n), im = new Float32Array(n); for (let i = 1; i < n; i++) im[i] = 2 / (i * Math.PI) * Math.sin(i * Math.PI * duty); return (_waves[k] = ctx.createPeriodicWave(re, im)); }
function osc(ctx, type, f, t, det = 0) { const o = ctx.createOscillator(); if (type === 'pulse') o.setPeriodicWave(pulseWave(ctx, 0.25)); else o.type = type; o.frequency.setValueAtTime(f, t); o.detune.value = det; return o; }
function env(ctx, t, a, peak, d, sus, end, rel) {
  const g = ctx.createGain(); g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(peak, t + a);
  if (d > 0) g.gain.setTargetAtTime(peak * sus, t + a, d);
  g.gain.setValueAtTime(g.gain.value || peak * sus, end); g.gain.cancelScheduledValues(end); g.gain.setTargetAtTime(0.0001, end, rel);
  return g;
}
// one note: inst, midi, start t, length dur (s), velocity v, into out
function playNote(ctx, out, inst, midi, t, dur, v) {
  const f = mtof(midi), end = t + dur, stop = end + 1.6, nodes = [];
  const lp = (fc, q = 0.7) => { const b = ctx.createBiquadFilter(); b.type = 'lowpass'; b.frequency.setValueAtTime(fc, t); b.Q.value = q; return b; };
  const start = (...o) => o.forEach(x => { x.start(t); x.stop(stop); });
  // a gain envelope that holds while the note is held, then lets go
  const hold = (a, d, sus, rel, peak = v) => { const g = ctx.createGain(); g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(peak, t + a); g.gain.setTargetAtTime(peak * sus, t + a, d); g.gain.setTargetAtTime(0.0001, Math.max(end, t + a), rel); return g; };
  switch (inst) {
    // ---- bass
    case 'SUB': { const o = osc(ctx, 'sine', f, t), o2 = osc(ctx, 'triangle', f * 2, t), g2 = ctx.createGain(); g2.gain.value = 0.18; const g = hold(0.008, 0.3, 0.85, 0.06, v * 0.9); o.connect(g); o2.connect(g2); g2.connect(g); g.connect(out); start(o, o2); break; }
    case '808': { const o = osc(ctx, 'sine', f * 1.6, t); o.frequency.exponentialRampToValueAtTime(f, t + 0.04); const ws = ctx.createWaveShaper(); ws.curve = curveTanh(2.5); const g = ctx.createGain(); g.gain.setValueAtTime(v, t); g.gain.setTargetAtTime(0.0001, t + 0.05, Math.max(0.15, dur * 0.6)); g.gain.setTargetAtTime(0.0001, end, 0.05); o.connect(ws); ws.connect(g); g.connect(out); start(o); break; }
    case 'FINGER': { const o = osc(ctx, 'triangle', f, t), o2 = osc(ctx, 'sawtooth', f, t, 4), m = ctx.createGain(); m.gain.value = 0.35; const fl = lp(1400); fl.frequency.setTargetAtTime(380, t, 0.09); const g = hold(0.004, 0.25, 0.45, 0.07, v * 0.95); o.connect(fl); o2.connect(m); m.connect(fl); fl.connect(g); g.connect(out); start(o, o2); break; }
    case 'SYNTH': { const o = osc(ctx, 'sawtooth', f, t), o2 = osc(ctx, 'square', f, t, -7), fl = lp(2200, 2); fl.frequency.setTargetAtTime(520, t, 0.08); const g = hold(0.004, 0.2, 0.6, 0.06, v * 0.6); o.connect(fl); o2.connect(fl); fl.connect(g); g.connect(out); start(o, o2); break; }
    case 'ACID': { const o = osc(ctx, 'sawtooth', f, t), fl = lp(3200, 14); fl.frequency.setTargetAtTime(260, t, 0.07); const g = hold(0.003, 0.2, 0.7, 0.04, v * 0.55); o.connect(fl); fl.connect(g); g.connect(out); start(o); break; }
    case 'REESE': { const o = osc(ctx, 'sawtooth', f, t, -14), o2 = osc(ctx, 'sawtooth', f, t, 14), fl = lp(700, 1.5); const g = hold(0.01, 0.3, 0.8, 0.08, v * 0.55); o.connect(fl); o2.connect(fl); fl.connect(g); g.connect(out); start(o, o2); break; }
    // ---- keys and others
    case 'PIANO': { const o = osc(ctx, 'triangle', f, t), o2 = osc(ctx, 'sine', f * 2, t), o3 = osc(ctx, 'sine', f, t, 3); const m2 = ctx.createGain(); m2.gain.value = 0.25; const fl = lp(Math.min(9000, f * 9)); fl.frequency.setTargetAtTime(f * 3, t, 0.3); const g = ctx.createGain(); g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(v * 0.5, t + 0.004); g.gain.setTargetAtTime(v * 0.18, t + 0.004, 0.25); g.gain.setTargetAtTime(0.0001, t + 0.5, 1.4); g.gain.setTargetAtTime(0.0001, end, 0.12); o.connect(fl); o3.connect(fl); o2.connect(m2); m2.connect(fl); fl.connect(g); g.connect(out); start(o, o2, o3); break; }
    case 'EPIANO': { const c = osc(ctx, 'sine', f, t), mo = osc(ctx, 'sine', f, t), mg = ctx.createGain(); mg.gain.setValueAtTime(f * 1.6, t); mg.gain.setTargetAtTime(f * 0.25, t, 0.25); mo.connect(mg); mg.connect(c.frequency); const ti = osc(ctx, 'sine', f * 14, t), tg = ctx.createGain(); tg.gain.setValueAtTime(v * 0.12, t); tg.gain.setTargetAtTime(0.0001, t, 0.02); ti.connect(tg); const g = ctx.createGain(); g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(v * 0.45, t + 0.005); g.gain.setTargetAtTime(v * 0.2, t + 0.005, 0.6); g.gain.setTargetAtTime(0.0001, end, 0.15); c.connect(g); tg.connect(g); g.connect(out); start(c, mo, ti); break; }
    case 'PAD': { const os = [-9, 9, 0].map((d, i) => osc(ctx, i === 2 ? 'triangle' : 'sawtooth', f * (i === 2 ? 0.5 : 1), t, d)), fl = lp(1500, 0.8); const g = hold(0.35, 0.6, 0.85, 0.5, v * 0.16); os.forEach(o => o.connect(fl)); fl.connect(g); g.connect(out); start(...os); break; }
    case 'STRINGS': { const os = [-11, 0, 11].map(d => osc(ctx, 'sawtooth', f, t, d)), fl = lp(2600, 0.6), lfo = osc(ctx, 'sine', 5.2, t), lg = ctx.createGain(); lg.gain.value = 6; lfo.connect(lg); os.forEach(o => { lg.connect(o.detune); o.connect(fl); }); const g = hold(0.18, 0.5, 0.9, 0.35, v * 0.13); fl.connect(g); g.connect(out); start(...os, lfo); break; }
    case 'ORGAN': { const os = [1, 2, 3, 4].map(k => osc(ctx, 'sine', f * k, t)), gs = [0.5, 0.35, 0.2, 0.15]; const g = hold(0.006, 0.1, 1, 0.05, v * 0.32); os.forEach((o, i) => { const q = ctx.createGain(); q.gain.value = gs[i]; o.connect(q); q.connect(g); }); g.connect(out); start(...os); break; }
    case 'GUITAR': case 'PLUCK': { const o = osc(ctx, 'sawtooth', f, t), o2 = osc(ctx, inst === 'GUITAR' ? 'square' : 'triangle', f, t, 5), fl = lp(Math.min(8000, f * (inst === 'GUITAR' ? 10 : 14)), 1.2); fl.frequency.setTargetAtTime(f * 1.5, t, inst === 'GUITAR' ? 0.12 : 0.06); const g = ctx.createGain(); g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(v * (inst === 'GUITAR' ? 0.32 : 0.48), t + 0.002); g.gain.setTargetAtTime(0.0001, t + 0.002, inst === 'GUITAR' ? 0.5 : 0.22); g.gain.setTargetAtTime(0.0001, end, 0.08); const m = ctx.createGain(); m.gain.value = 0.4; o.connect(fl); o2.connect(m); m.connect(fl); fl.connect(g); g.connect(out); start(o, o2); break; }
    case 'BELL': { const c = osc(ctx, 'sine', f, t), mo = osc(ctx, 'sine', f * 3.5, t), mg = ctx.createGain(); mg.gain.setValueAtTime(f * 2.5, t); mg.gain.setTargetAtTime(f * 0.1, t, 0.3); mo.connect(mg); mg.connect(c.frequency); const g = ctx.createGain(); g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(v * 0.35, t + 0.003); g.gain.setTargetAtTime(0.0001, t + 0.003, 0.7); g.gain.setTargetAtTime(0.0001, end + 0.3, 0.3); c.connect(g); g.connect(out); start(c, mo); break; }
    case 'FLUTE': { const o = osc(ctx, 'sine', f, t), o2 = osc(ctx, 'triangle', f * 2, t), g2 = ctx.createGain(); g2.gain.value = 0.12; const lfo = osc(ctx, 'sine', 5, t), lg = ctx.createGain(); lg.gain.setValueAtTime(0, t); lg.gain.linearRampToValueAtTime(12, t + 0.35); lfo.connect(lg); lg.connect(o.detune); lg.connect(o2.detune);
      const nz = ctx.createBufferSource(); nz.buffer = noiseBuf(ctx); const bp = ctx.createBiquadFilter(); bp.type = 'bandpass'; bp.frequency.value = f * 2; bp.Q.value = 3; const ng = ctx.createGain(); ng.gain.value = 0.05; nz.connect(bp); bp.connect(ng);
      const g = hold(0.06, 0.2, 0.8, 0.1, v * 0.34); o.connect(g); o2.connect(g2); g2.connect(g); ng.connect(g); g.connect(out); start(o, o2, lfo, nz); break; }
    case 'LEAD': { const o = osc(ctx, 'sawtooth', f, t), o2 = osc(ctx, 'square', f, t, 8), fl = lp(3200, 3); fl.frequency.setTargetAtTime(1800, t, 0.2); const lfo = osc(ctx, 'sine', 5.5, t), lg = ctx.createGain(); lg.gain.setValueAtTime(0, t); lg.gain.linearRampToValueAtTime(10, t + 0.3); lfo.connect(lg); lg.connect(o.detune); lg.connect(o2.detune); const g = hold(0.01, 0.2, 0.8, 0.08, v * 0.17); o.connect(fl); o2.connect(fl); fl.connect(g); g.connect(out); start(o, o2, lfo); break; }
    case 'VOICE': { const o = osc(ctx, 'sawtooth', f, t), lfo = osc(ctx, 'sine', 5.2, t), lg = ctx.createGain(); lg.gain.value = 14; lfo.connect(lg); lg.connect(o.detune); const g = hold(0.08, 0.3, 0.85, 0.12, v * 0.5); [[320, 6, 1], [880, 8, 0.4], [2400, 10, 0.12]].forEach(([fc, q, a]) => { const b = ctx.createBiquadFilter(); b.type = 'bandpass'; b.frequency.value = fc; b.Q.value = q; const ga = ctx.createGain(); ga.gain.value = a; o.connect(b); b.connect(ga); ga.connect(g); }); g.connect(out); start(o, lfo); break; }
    case 'CHIP': default: { const o = osc(ctx, midi < 48 ? 'triangle' : 'pulse', f, t); const g = hold(0.002, 0.15, 0.7, 0.03, v * (midi < 48 ? 0.6 : 0.32)); o.connect(g); g.connect(out); start(o); }
  }
}
const _curves = {};
function curveTanh(k) { if (_curves[k]) return _curves[k]; const n = 1024, c = new Float32Array(n); for (let i = 0; i < n; i++) { const x = i / (n - 1) * 2 - 1; c[i] = Math.tanh(x * k) / Math.tanh(k); } return (_curves[k] = c); }
const _noise = {};
function noiseBuf(ctx) { const k = ctx.sampleRate; if (_noise[k]) return _noise[k]; const b = ctx.createBuffer(1, ctx.sampleRate * 2, ctx.sampleRate), d = b.getChannelData(0); for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1; return (_noise[k] = b); }
function playDrum(G, kit, tr, t, vel) {
  const ctx = G.ctx, src = ctx.createBufferSource(); src.buffer = kitBuffers(kit, ctx)[tr];
  const g = ctx.createGain(); g.gain.value = [0, 0.42, 0.72, 1][vel] || 0.72;
  src.connect(g); g.connect(G.bus.beat); src.start(t);
  // a closed hat stops an open one
  if (tr === 4 && G.openHat) { try { G.openHat.g.gain.setTargetAtTime(0, t, 0.01); } catch (e) {} G.openHat = null; }
  if (tr === 5) G.openHat = { g };
}

// ---------------------------------------------------------------------------------------- the loop: what plays at step s
// P: the song; G: the graph; t: when; s: the step from the start (any number of loops on)
function playStep(P, G, s, t, gates) {
  const spb = P.spb, M = P.meter, barSteps = M * spb, L = barSteps * P.bars, pos = s % L, dur = 60 / P.bpm / spb;
  const g = gates || {};
  if (g.click && s % spb === 0) playClick(G, t, s % barSteps === 0);
  // the drums: main bar, variation, fill (every 4 bars), crash on the one after the fill
  if (!P.beat.mute && g.beat !== false) {
    const bar = Math.floor(s / barSteps), phrase = P.beat.fills ? 4 : 0;
    const pat = phrase && bar % phrase === phrase - 1 ? P.beat.fillPat : (bar % 2 === 1 && P.beat.varPat) ? P.beat.varPat : P.beat.pattern;
    const j = s % barSteps, kit = P.beat.kit;
    if (pat && pat.spb === spb && pat.beats === M) for (let tr = 0; tr < 10; tr++) { const v = pat.v[tr][j]; if (v) playDrum(G, kit, tr, t, v); }
    if (j === 0 && P.beat.fills && bar > 0 && bar % 4 === 0) playDrum(G, kit, 8, t, 2);
  }
  // bass, melody: the notes that start here
  for (const [part, bus] of [['bass', 'bass'], ['melody', 'melody']]) {
    const T = P[part]; if (T.mute || g[part] === false) continue;
    const inst = part === 'bass' ? T.soundNow : T.instNow;
    for (const n of T.notes) if (n.s === pos) playNote(G.ctx, G.bus[bus], inst, n.m + (T.oct || 0) * 12, t, n.l * dur * 0.95, n.v * (T.vol ?? 1));
  }
  if (!P.chords.mute && g.chords !== false) for (const [es, el, notes, v] of P.chords.events) if (es === pos) {
    const strum = P.chords.instNow === 'GUITAR' ? 0.012 : 0;
    notes.forEach((m, i) => playNote(G.ctx, G.bus.chords, P.chords.instNow, m, t + i * strum, el * dur * 0.97, v * 0.8 * (P.chords.vol ?? 1)));
  }
}
// swing: the 2nd 16th of each pair late (full = triplets); off-beat 8ths when the beat only has 8ths
function stepTime(P, t0, s) {
  const dur = 60 / P.bpm / P.spb; let t = t0 + s * dur;
  if (P.swing > 0 && P.spb === 4 && (s % 2) === 1) t += P.swing * dur / 3;
  return t;
}
// getP: the song now (it may be swapped while playing); t0: when step 0 sounds (optional)
function startLoop(getP, t0) {
  const ctx = ensureAudio();
  E.getP = getP; E.playing = true; E.t0 = t0 || ctx.currentTime + 0.08; E.step = 0; E.sched = [];
  if (E.t0 < ctx.currentTime) { const P = getP(), d = 60 / P.bpm / P.spb; E.step = Math.ceil((ctx.currentTime + 0.03 - E.t0) / d); }
  clearInterval(E.timer);
  const tick = () => {
    if (!E.playing) return;
    const P = E.getP(), ahead = ctx.currentTime + 0.14;
    for (;;) {
      const t = stepTime(P, E.t0, E.step); if (t > ahead) break;
      if (t > ctx.currentTime - 0.02) playStep(P, E.G, E.step, t, E.gate);
      E.sched.push([t, E.step]); if (E.sched.length > 64) E.sched.shift();
      E.step++;
    }
  };
  tick(); E.timer = setInterval(tick, 25);
}
// a new tempo while playing: the next step stays where it is, the rest move
function retime(P, bpm) {
  if (E.playing) { const tn = E.t0 + E.step * 60 / P.bpm / P.spb; E.t0 = tn - E.step * 60 / bpm / P.spb; }
  P.bpm = bpm;
}
// the loop position (in steps, fractional) at a time t of the audio clock, for lining up what is heard
function loopStepAt(P, t) { return (t - E.t0) / (60 / P.bpm / P.spb); }
function playClick(G, t, one) {
  const ctx = G.ctx, o = ctx.createOscillator(), g = ctx.createGain();
  o.frequency.value = one ? 2093 : 1568; g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(one ? 0.5 : 0.3, t + 0.001); g.gain.exponentialRampToValueAtTime(0.0001, t + 0.03);
  o.connect(g); g.connect(G.master); o.start(t); o.stop(t + 0.05);
}
function stopLoop() { E.playing = false; clearInterval(E.timer); }
// the step heard now (what the speaker plays), for the screen
function stepNow() {
  if (!E.playing || !E.ctx) return -1;
  const lat = (E.ctx.outputLatency || 0) + (E.ctx.baseLatency || 0), now = E.ctx.currentTime - lat;
  let s = -1; for (const [t, k] of E.sched) if (t <= now) s = k;
  return s;
}
// ---------------------------------------------------------------------------------------- export: WAV + MIDI in a zip
async function renderWav(P, loops) {
  const sr = 44100, len = 60 / P.bpm * P.meter * P.bars * loops + 2.5;
  const ctx = new OfflineAudioContext(2, Math.ceil(len * sr), sr), G = makeGraph(ctx);
  const L = P.meter * P.spb * P.bars * loops;
  for (let s = 0; s < L; s++) playStep(P, G, s, stepTime(P, 0.05, s), null);
  const buf = await ctx.startRendering();
  const n = buf.length, a = buf.getChannelData(0), b = buf.getChannelData(1), out = new DataView(new ArrayBuffer(44 + n * 4));
  const w = (o, s) => { for (let i = 0; i < s.length; i++) out.setUint8(o + i, s.charCodeAt(i)); };
  w(0, 'RIFF'); out.setUint32(4, 36 + n * 4, true); w(8, 'WAVEfmt '); out.setUint32(16, 16, true); out.setUint16(20, 1, true); out.setUint16(22, 2, true);
  out.setUint32(24, sr, true); out.setUint32(28, sr * 4, true); out.setUint16(32, 4, true); out.setUint16(34, 16, true); w(36, 'data'); out.setUint32(40, n * 4, true);
  for (let i = 0; i < n; i++) { out.setInt16(44 + i * 4, clamp(a[i], -1, 1) * 32767, true); out.setInt16(46 + i * 4, clamp(b[i], -1, 1) * 32767, true); }
  return new Uint8Array(out.buffer);
}
function makeMidi(P, loops) {
  const ppq = 480, perStep = ppq / P.spb, L = P.meter * P.spb * P.bars;
  const vlq = n => { const b = [n & 127]; while ((n >>= 7)) b.unshift((n & 127) | 128); return b; };
  const track = evs => { evs.sort((a, b) => a[0] - b[0] || a[1] - b[1]); const d = []; let last = 0; for (const [t, , bytes] of evs) { d.push(...vlq(t - last), ...bytes); last = t; } d.push(0, 0xff, 0x2f, 0); return [0x4d, 0x54, 0x72, 0x6b, d.length >>> 24, (d.length >>> 16) & 255, (d.length >>> 8) & 255, d.length & 255, ...d]; };
  const name = s => [0xff, 0x03, s.length, ...Array.from(s, c => c.charCodeAt(0))];
  const tempo = Math.round(60000000 / P.bpm);
  const tr = [track([[0, 0, [0xff, 0x51, 3, tempo >> 16, (tempo >> 8) & 255, tempo & 255]], [0, 0, [0xff, 0x58, 4, P.meter, 2, 24, 8]], [0, 0, name('BEAT-CUBE')]])];
  const GM = [36, 38, 37, 39, 42, 46, 50, 45, 49, P.beat.kit === 0 || P.beat.kit === 2 ? 56 : 70];
  const notes = (ch, list) => { const ev = []; for (let k = 0; k < loops; k++) for (const [s, l, m, v] of list) { const t = Math.round((k * L + s) * perStep); ev.push([t, 1, [0x90 | ch, m, Math.round(clamp(v, 0.1, 1) * 112)]], [t + Math.max(1, Math.round(l * perStep) - 10), 0, [0x80 | ch, m, 0]]); } return ev; };
  const drumList = [];
  for (let k = 0; k < P.bars; k++) for (let j = 0; j < P.meter * P.spb; j++) { const pat = P.beat.pattern; for (let d = 0; d < 10; d++) { const v = pat.v[d][j]; if (v) drumList.push([k * P.meter * P.spb + j, 1, GM[d], [0, .45, .75, 1][v]]); } }
  const prog = { PIANO: 0, EPIANO: 4, PAD: 89, STRINGS: 48, ORGAN: 16, GUITAR: 25, PLUCK: 45, CHIP: 80, LEAD: 81, BELL: 14, FLUTE: 73, VOICE: 52, SUB: 38, '808': 38, FINGER: 33, SYNTH: 38, ACID: 87, REESE: 39 };
  if (!P.beat.mute) tr.push(track([[0, 0, name('BEAT')], ...notes(9, drumList)]));
  if (!P.bass.mute) tr.push(track([[0, 0, name('BASS')], [0, 0, [0xc0, prog[P.bass.soundNow] ?? 33]], ...notes(0, P.bass.notes.map(n => [n.s, n.l, n.m + (P.bass.oct || 0) * 12, n.v]))]));
  if (!P.chords.mute) tr.push(track([[0, 0, name('CHORDS')], [0, 0, [0xc1, prog[P.chords.instNow] ?? 0]], ...notes(1, P.chords.events.flatMap(([s, l, ns, v]) => ns.map(m => [s, l, m, v])))]));
  if (!P.melody.mute) tr.push(track([[0, 0, name('MELODY')], [0, 0, [0xc2, prog[P.melody.instNow] ?? 0]], ...notes(2, P.melody.notes.map(n => [n.s, n.l, n.m + (P.melody.oct || 0) * 12, n.v]))]));
  const hdr = [0x4d, 0x54, 0x68, 0x64, 0, 0, 0, 6, 0, 1, 0, tr.length, ppq >> 8, ppq & 255];
  return new Uint8Array([...hdr, ...tr.flat()]);
}
// a zip with no compression (stored)
function makeZip(files) {
  const crcT = []; for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; crcT[n] = c >>> 0; }
  const crc = d => { let c = 0xffffffff; for (let i = 0; i < d.length; i++) c = crcT[(c ^ d[i]) & 255] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };
  const parts = [], cen = []; let off = 0;
  for (const [nm, data] of files) {
    const name = new TextEncoder().encode(nm), c = crc(data), h = new DataView(new ArrayBuffer(30));
    h.setUint32(0, 0x04034b50, true); h.setUint16(4, 20, true); h.setUint32(14, c, true); h.setUint32(18, data.length, true); h.setUint32(22, data.length, true); h.setUint16(26, name.length, true);
    parts.push(new Uint8Array(h.buffer), name, data);
    const ch = new DataView(new ArrayBuffer(46)); ch.setUint32(0, 0x02014b50, true); ch.setUint16(4, 20, true); ch.setUint16(6, 20, true); ch.setUint32(16, c, true); ch.setUint32(20, data.length, true); ch.setUint32(24, data.length, true); ch.setUint16(28, name.length, true); ch.setUint32(42, off, true);
    cen.push(new Uint8Array(ch.buffer), name);
    off += 30 + name.length + data.length;
  }
  const cs = cen.reduce((a, p) => a + p.length, 0), end = new DataView(new ArrayBuffer(22));
  end.setUint32(0, 0x06054b50, true); end.setUint16(8, files.length, true); end.setUint16(10, files.length, true); end.setUint32(12, cs, true); end.setUint32(16, off, true);
  return new Blob([...parts, ...cen, new Uint8Array(end.buffer)], { type: 'application/zip' });
}
