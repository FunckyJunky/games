// ===== listen: the microphone, the pads, and turning a take into a part =====
const A = { P: null, take: null, set: null, micState: '' };
const outLat = () => E.ctx ? (E.ctx.outputLatency || 0) + (E.ctx.baseLatency || 0) : 0.02;
// round trip: a sound the speaker plays is in the recording this much later (by the clock the recording keeps)
const roundTrip = () => A.set.latTested ? A.set.lat : outLat() > 0.005 ? outLat() * 1.6 + 0.02 : 0.1;
// the audio clock at the moment of a touch, as heard (what the speaker was playing then)
function heardTime(ev) {
  const ctx = E.ctx, now = performance.now(), ts = ev && ev.timeStamp > 0 && Math.abs(now - ev.timeStamp) < 1000 ? ev.timeStamp : now;
  if (ctx.getOutputTimestamp) { const o = ctx.getOutputTimestamp(); if (o && o.performanceTime > 0 && Math.abs(o.performanceTime - now) < 1000) return o.contextTime + (ts - o.performanceTime) / 1000; }
  return ctx.currentTime - outLat() - (now - ts) / 1000;
}

// ---------------------------------------------------------------------------------------- the microphone
async function openMic() {
  if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) throw Object.assign(new Error('no mic in this browser'), { name: 'NotSupportedError' });
  try { if (navigator.audioSession) navigator.audioSession.type = 'play-and-record'; } catch (e) {}
  return navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: false, noiseSuppression: false, autoGainControl: false, channelCount: 1 } });
}
function capture(stream, take) {
  const ctx = E.ctx, src = ctx.createMediaStreamSource(stream), proc = ctx.createScriptProcessor(2048, 1, 1), zero = ctx.createGain();
  zero.gain.value = 0; take.chunks = []; take.n = 0; take.sr = ctx.sampleRate; take.recT0 = null;
  proc.onaudioprocess = e => {
    const d = e.inputBuffer.getChannelData(0); take.chunks.push(new Float32Array(d)); take.n += d.length;
    // the clock of the first sample: the least late of all the callbacks
    const est = ctx.currentTime - take.n / ctx.sampleRate; take.recT0 = take.recT0 === null ? est : Math.min(take.recT0, est);
    let s = 0; for (let i = 0; i < d.length; i++) s += d[i] * d[i]; take.rms = Math.sqrt(s / d.length);
    take.peakHold = Math.max(take.rms, (take.peakHold || 0) * 0.92);
  };
  src.connect(proc); proc.connect(zero); zero.connect(ctx.destination);
  take.release = () => { try { proc.disconnect(); src.disconnect(); zero.disconnect(); } catch (e) {} stream.getTracks().forEach(t => t.stop()); try { if (navigator.audioSession) navigator.audioSession.type = 'playback'; } catch (e) {} };
}
function joinChunks(chunks, n) { const x = new Float32Array(n); let o = 0; for (const c of chunks) { x.set(c, o); o += c.length; } return x; }
function lastSeconds(take, sec) {
  const want = Math.min(take.n, Math.round(sec * take.sr)), x = new Float32Array(want); let o = want;
  for (let i = take.chunks.length - 1; i >= 0 && o > 0; i--) { const c = take.chunks[i], k = Math.min(o, c.length); x.set(c.subarray(c.length - k), o - k); o -= k; }
  return x;
}
async function fileAudio(file) {
  const ctx = ensureAudio(), buf = await ctx.decodeAudioData(await file.arrayBuffer());
  const n = buf.length, x = new Float32Array(n);
  for (let c = 0; c < buf.numberOfChannels; c++) { const d = buf.getChannelData(c); for (let i = 0; i < n; i++) x[i] += d[i] / buf.numberOfChannels; }
  // at most 90 s from the middle of a long song
  const max = buf.sampleRate * 90; return { x: n > max ? x.subarray((n - max) >> 1, ((n - max) >> 1) + max) : x, sr: buf.sampleRate };
}

// ---------------------------------------------------------------------------------------- grids: seconds -> steps of the loop
const diffs = a => a.slice(1).map((v, i) => v - a[i]);
// the take's own beat (a song file, or a take with nothing playing): the beat nearest the first note is the one
function freeGrid(P, x, sr, firstT, r0) {
  const r = r0 || (x && x.length > sr * 3 ? analyzeBeat(x, sr, P.beat.heard ? { prefer: P.bpm, lo: P.bpm * 0.6, hi: P.bpm * 1.6 } : {}) : { ok: false });
  if (r.ok && r.conf > 0.12 && r.beatTimes.length >= 4) {
    const B = r.beatTimes, per = median(diffs(B));
    let i0 = 0; for (let i = 0; i < B.length; i++) if (Math.abs(B[i] - firstT) < Math.abs(B[i0] - firstT)) i0 = i;
    const u = t => { if (t <= B[0]) return (t - B[0]) / per; const z = B.length - 1; if (t >= B[z]) return z + (t - B[z]) / per; let lo = 0, hi = z; while (hi - lo > 1) { const m = (lo + hi) >> 1; if (B[m] <= t) lo = m; else hi = m; } return lo + (t - B[lo]) / (B[lo + 1] - B[lo]); };
    return { grid: t => (u(t) - i0) * P.spb, how: 'ITS OWN BEAT', bpm: 60 / per, r };
  }
  const d = 60 / P.bpm / P.spb; return { grid: t => (t - firstT) / d, how: 'FIRST NOTE = ONE' };
}
// a take made while the loop played: the loop's clock, lined up with the beat in the recording when there is one
function loopGrid(P, x, sr, take, firstT) {
  const rt = roundTrip(), base = t => loopStepAt(P, take.recT0 + t - rt);
  let shift = 0, how = 'LOOP CLOCK';
  if (x.length > sr * 4) {
    // with a beat already heard, look for that tempo; without one, whatever the take's own tempo is
    const r = analyzeBeat(x, sr, P.beat.heard ? { prefer: P.bpm, lo: P.bpm * 0.6, hi: P.bpm * 1.6 } : {});
    const rel = r.ok ? Math.log2(r.bpm / P.bpm) : 9;
    if (r.ok && r.conf > 0.2 && Math.abs(rel) < 0.04) {
      const dur = x.length / sr, offs = r.beatTimes.filter(b => b > 0.4 && b < dur - 0.4).map(b => { const u = base(b) / P.spb; return u - Math.round(u); });
      if (offs.length >= 4) {
        const d = median(offs), mad = median(offs.map(o => Math.abs(o - d)));
        if (mad < 0.1) {
          shift = d * P.spb; how = 'LOCKED TO THE BEAT';
          // music with drums, and the loop's bar not taken from music: its "one" becomes the loop's one
          if (P.beat.info !== 'HEARD' && r.pattern.hasK && r.pattern.hasS && r.conf > 0.35) {
            const M = P.meter, b = Math.round((base(r.firstOne) - shift) / P.spb), k = ((b % M) + M) % M;
            if (k) { shift += (k > M / 2 ? k - M : k) * P.spb; how = 'LOCKED TO THE BAR'; }
          }
        }
      }
    } else if (r.ok && r.conf > 0.25 && !P.beat.heard && Math.abs(Math.abs(rel) - 1) > 0.04) {
      // music at its own tempo (no beat set yet): its beat is the grid, and the song takes its tempo
      const g = freeGrid(P, x, sr, firstT, r); if (g.bpm) return g;
    }
  }
  return { grid: t => base(t) - shift, how };
}
// a time at a step (the grid backwards)
function gridInv(grid, step, a, z) { for (let k = 0; k < 50; k++) { const m = (a + z) / 2; if (grid(m) < step) a = m; else z = m; } return (a + z) / 2; }
function firstSound(x, sr) { const w = Math.round(sr * 0.02); let mx = 0; const e = []; for (let i = 0; i + w <= x.length; i += w) { let s = 0; for (let j = i; j < i + w; j++) s += x[j] * x[j]; e.push(s); mx = Math.max(mx, s); } const k = e.findIndex(v => v > mx * 0.05); return Math.max(0, k) * w / sr; }

// ---------------------------------------------------------------------------------------- taking a part from a take
// each returns a short line for the screen, or {err}
function useBeat(P, take) {
  let r, x = take.x, sr = take.sr;
  const pads = take.pads.filter(e => e.pad !== undefined);
  if (pads.length >= 3) return useBeatPads(P, take, pads);
  if (!x) return { err: 'NOTHING HEARD — PLAY OR TAP THE PADS' };
  r = analyzeBeat(x, sr, { meter: A.set.meter === 'AUTO' ? 0 : +A.set.meter });
  if (!r.ok) return { err: r.why === 'TOO QUIET' ? 'TOO QUIET — GET CLOSER, OR PLAY LOUDER' : 'TOO SHORT — LISTEN A FEW SECONDS LONGER' };
  applyBeat(P, r);
  const out = { msg: `${r.bpm.toFixed(1)} BPM · ${STYLES[P.beat.style].name} · ${P.meter}/4${r.pattern.tapping ? ' · FINGER DRUMS' : ''}` };
  // music that keeps playing: the loop starts on its next "one", in time with it
  if (take.kind === 'mic' && !r.pattern.tapping && take.recT0 !== null) {
    const B = r.beatTimes, i1 = B.findIndex(b => Math.abs(b - r.firstOne) < 1e-6);
    if (i1 >= 0) {
      let il = i1; while (il + P.meter < B.length) il += P.meter;
      const inLat = Math.max(0, roundTrip() - outLat()), bar = 60 / P.bpm * P.meter;
      let t0 = take.recT0 + B[il] - inLat - outLat();
      while (t0 < E.ctx.currentTime + 0.1) t0 += bar;
      out.t0 = t0; out.msg += ' · IN TIME WITH THE MUSIC';
    }
  }
  return out;
}
function applyBeat(P, r) {
  setGrid(P, r.spb, r.meter);
  retime(P, Math.round(r.bpm * 10) / 10);
  P.swing = r.spb === 4 && r.swing16 > 0.2 ? Math.round(clamp(r.swing16 * 0.8, 0, 0.8) * 100) / 100 : 0;
  P.beat.feel = { bpm: r.bpm, meter: r.meter, swing8: r.swing8, swing16: r.swing16, floor4: r.floor4, busy: r.busy, bass: r.bass };
  P.beat.heard = r.pattern; P.beat.src = r.pattern.hits >= 4 ? 'MIX' : 'STYLE';
  if (P.beat.styleAuto) P.beat.style = autoStyle(r);
  P.beat.info = r.pattern.tapping ? 'FINGER DRUMS' : 'HEARD';
  buildBeat(P); update(P);
}
// pads: the taps become a little recording (low thumps, high clicks); the beat finder finds the tempo and the one,
// then each tap goes to its step on its own drum
function hitSig(kind, sr, seed) {
  const n = Math.round(0.12 * sr), y = new Float32Array(n); let lp = 0, prev = 0, s = seed;
  for (let i = 0; i < n; i++) {
    const t = i / sr; s = (s * 16807) % 2147483647; const r = s / 2147483647 * 2 - 1;
    if (kind === 'low') { lp += 0.12 * (r - lp); y[i] = (lp * 3 + Math.sin(2 * Math.PI * 90 * t) * 0.5) * Math.exp(-t / 0.03) * 0.6; }
    else { const h = r - prev; prev = r; y[i] = h * Math.exp(-t / 0.012) * 0.35; }
  }
  return y;
}
function useBeatPads(P, take, pads) {
  const sr = 22050, t0 = pads[0].t - 0.5, dur = pads[pads.length - 1].t - t0 + 1.5, x = new Float32Array(Math.ceil(dur * sr));
  let sd = 3; for (let i = 0; i < x.length; i++) { sd = (sd * 16807) % 2147483647; x[i] = (sd / 2147483647 - 0.5) * 0.002; }
  for (const e of pads) { const sig = hitSig(e.pad === 0 ? 'low' : 'high', sr, 7 + e.pad), i0 = Math.round((e.t - t0) * sr); for (let i = 0; i < sig.length && i0 + i < x.length; i++) x[i0 + i] += sig[i]; }
  let r = analyzeBeat(x, sr, { meter: A.set.meter === 'AUTO' ? 4 : +A.set.meter });
  let B, spb = 4, bpm;
  if (r.ok && r.beatTimes.length >= 2) { B = r.beatTimes.map(b => b + t0); spb = r.spb; bpm = r.bpm; }
  else { // too few taps for the beat finder: the gaps between them
    const g = diffs(pads.map(e => e.t)).filter(d => d > 0.12), per = g.length ? median(g) : 60 / P.bpm;
    let beat = per; while (60 / beat < 70) beat /= 2; while (60 / beat > 180) beat *= 2; bpm = 60 / beat;
    B = []; for (let t = pads[0].t; t < pads[pads.length - 1].t + 2 * beat; t += beat) B.push(t);
  }
  const M = A.set.meter === 'AUTO' ? (r.ok ? r.meter : 4) : +A.set.meter;
  // the beat nearest the first tap is the one
  let i0 = 0; for (let i = 0; i < B.length; i++) if (Math.abs(B[i] - pads[0].t) < Math.abs(B[i0] - pads[0].t)) i0 = i;
  const per = median(diffs(B)) || 60 / bpm;
  const u = t => { let i = 0; while (i + 1 < B.length && B[i + 1] <= t) i++; const z = B[i + 1] ?? B[i] + per; return i + (t - B[i]) / (z - B[i]); };
  const pat = emptyPattern(spb, M), n = spb * M;
  for (const e of pads) { const s = Math.round((u(e.t) - i0) * spb), j = ((s % n) + n) % n; pat.v[e.pad][j] = Math.max(pat.v[e.pad][j], e.vel || 2); }
  pat.tapping = true; pat.hits = pads.length;
  applyBeat(P, { bpm, meter: M, spb, swing16: r.ok ? r.swing16 : 0, swing8: r.ok ? r.swing8 : 0, floor4: r.ok ? r.floor4 : 0, busy: r.ok ? r.busy : 0, bass: r.ok ? r.bass : 0.4, pattern: pat });
  P.beat.info = 'PADS';
  return { msg: `${P.bpm.toFixed(1)} BPM · ${STYLES[P.beat.style].name} · ${M}/4 · ${pads.length} TAPS` };
}

// bass or melody
function usePitched(P, part, take) {
  const kind = part === 'bass' ? 'bass' : 'mel', T = P[part];
  let heard, G, span;
  const keys = take.pads.filter(e => e.m !== undefined && e.t1);
  if (keys.length) {
    heard = keys.map(e => ({ t0: e.t0, t1: e.t1, m: e.m, e: 1 }));
    if (!take.loop) return { err: 'PRESS PLAY FIRST' };
    G = { grid: t => loopStepAt(P, t), how: 'PADS' };
    span = [G.grid(keys[0].t0) - 0.5, G.grid(take.end)];
  } else {
    const x = take.x, sr = take.sr; if (!x) return { err: 'NOTHING HEARD — SING, HUM, PLAY, OR USE THE KEYS' };
    heard = notesOf(pitchTrack(x, sr, kind), kind);
    const bias = kind === 'bass' ? 0.03 : 0.01; heard.forEach(n => { n.t0 -= bias; n.t1 -= bias; });
    if (!heard.length) return { err: 'NO NOTES HEARD — ' + (kind === 'bass' ? 'PLAY THE BASS LOUDER, OR HUM IT LOW' : 'SING, HUM OR WHISTLE LOUDER') };
    G = take.loop ? loopGrid(P, x, sr, take, heard[0].t0) : freeGrid(P, x, sr, heard[0].t0);
    if (G.bpm && !P.beat.heard) retime(P, Math.round(clamp(G.bpm, 60, 200) * 10) / 10);
    T.timbre = timbreOf(x, sr, heard);
    span = [Math.min(G.grid(0), G.grid(heard[0].t0) - 0.5), G.grid(x.length / sr)];
  }
  // the key: from what was just heard and what is there
  if (P.keyAuto) {
    const h = new Array(12).fill(0); heard.forEach(n => h[mod12(Math.round(n.m))] += (n.t1 - n.t0) * (n.e || 1));
    const k = keyFromParts(P, h); if (k) adoptKey(P, k);
  }
  const L = loopSteps(P), from = ((Math.floor(span[0]) % L) + L) % L, len = Math.max(1, Math.ceil(span[1] - span[0]));
  const noChords = !P.chords.list.length || P.chords.made === 'FIT';
  // keys pressed by hand are the notes meant: in the scale already, not moved onto the chord
  const keep = T.snapChord, snap = keys.length ? false : keep;
  T.snapChord = false;                                             // first the scale only, then chords from the notes
  T.notes = mergeNotes(T.notes, fitNotes(heard, G.grid, P, part), from, len, L);
  if (noChords) { P.chords.list = harmonize(P); P.chords.made = 'FIT'; update(P); }
  T.snapChord = snap;
  T.notes = mergeNotes(T.notes, fitNotes(heard, G.grid, P, part), from, len, L);
  T.snapChord = keep;
  T.made = keys.length ? 'KEYS' : 'HEARD'; T.varied = 0;
  update(P);
  return { msg: `${T.notes.length} NOTES · ${keyShort(P.key)} · ${G.how}${noChords ? ' · CHORDS FITTED' : ''}` };
}

// chords: the notes in each half or whole bar, the key, then the likeliest chords in a row that follows harmony
function useChords(P, take) {
  const C = P.chords, n0 = P.bars;
  const prs = take.pads.filter(e => e.d !== undefined);
  if (prs.length) {
    if (!take.loop) return { err: 'PRESS PLAY FIRST' };
    const per = C.per, n = n0 * per, slot = loopSteps(P) / n, list = C.list.length === n ? C.list.map(c => ({ ...c })) : Array.from({ length: n }, () => ({ d: 0, q: null }));
    const ev = prs.map(e => ({ s: loopStepAt(P, e.t) / slot, d: e.d, q: e.q || null }));
    // a press near a slot's start is for that slot (a little early or late is fine)
    for (let i = 0; i < ev.length; i++) {
      const e = ev[i], a = Math.round(e.s) - e.s < 0.35 && Math.round(e.s) - e.s > -0.3 ? Math.round(e.s) : Math.floor(e.s);
      const z = i + 1 < ev.length ? Math.max(a + 1, Math.round(ev[i + 1].s)) : Math.max(a + 1, Math.round(loopStepAt(P, take.end) / slot));
      for (let k = a; k < z && k < a + n; k++) list[((k % n) + n) % n] = { d: e.d, q: e.q };
    }
    C.list = list; C.made = 'PADS'; update(P);
    return { msg: list.map(c => chordName(P.key, c)).join(' ') };
  }
  const x = take.x, sr = take.sr; if (!x) return { err: 'NOTHING HEARD — PLAY CHORDS, OR USE THE PADS' };
  const ft = firstSound(x, sr), G = take.loop ? loopGrid(P, x, sr, take, ft) : freeGrid(P, x, sr, ft);
  if (G.bpm && !P.beat.heard) retime(P, Math.round(clamp(G.bpm, 60, 200) * 10) / 10);
  const dur = x.length / sr, L = loopSteps(P);
  // half bars first: if the halves of a bar sound the same, one chord per bar
  const slots = per => {
    const n = n0 * per, slot = L / n, acc = Array.from({ length: n }, () => null), win = [], idx = [];
    for (let k = Math.ceil(G.grid(0) / slot); ; k++) {
      const a = gridInv(G.grid, k * slot, 0, dur + 5), z = gridInv(G.grid, (k + 1) * slot, 0, dur + 5);
      if (a >= dur) break; if (z > dur + (z - a) * 0.3) break;
      win.push([a + 0.03, Math.min(z, dur) - 0.02]); idx.push(((k % n) + n) % n);
    }
    const cs = chromaSegs(x, sr, win);
    cs.forEach((s, i) => { if (!s) return; const k = idx[i]; if (!acc[k]) acc[k] = { c: new Float32Array(12), b: new Float32Array(12), n: 0 }; for (let j = 0; j < 12; j++) { acc[k].c[j] += s.c[j]; acc[k].b[j] += s.b[j]; } acc[k].n += s.n; });
    return { acc, win };
  };
  const two = slots(2);
  if (!two.acc.some(s => s)) return { err: 'NO CHORDS HEARD — PLAY LOUDER, OR LONGER' };
  const cos = (p, q) => { let ab = 0, aa = 0, bb = 0; for (let j = 0; j < 12; j++) { ab += p[j] * q[j]; aa += p[j] * p[j]; bb += q[j] * q[j]; } return ab / Math.sqrt(aa * bb + 1e-12); };
  let diff = 0, cnt = 0; for (let b = 0; b < n0; b++) { const p = two.acc[2 * b], q = two.acc[2 * b + 1]; if (p && q) { cnt++; if (cos(p.c, q.c) < 0.86) diff++; } }
  const per = cnt && diff / cnt > 0.5 ? 2 : 1, S = per === 2 ? two : slots(1);
  // the key
  const tot = new Array(12).fill(0); S.acc.forEach(s => s && s.c.forEach((v, j) => tot[j] += v));
  if (P.keyAuto) { const keep = C.list; C.list = []; const made = C.made; C.made = ''; const k = keyFromParts(P, tot); C.list = keep; C.made = made; if (k) adoptKey(P, k); }
  setPer(P, per);
  let list = chordsOf(S.acc, P.key);
  // slots it never heard: the chord before it
  list = list.map((c, i) => S.acc[i] ? c : null); for (let i = 0; i < list.length; i++) if (!list[i]) list[i] = { ...(list[i - 1] || list.find(c => c) || { d: 0, q: null }) };
  C.list = list; C.made = 'HEARD';
  // sound: chords that ring on (pad, organ) or fade (piano, guitar)
  let dec = 0, nd = 0;
  const e = (a, z) => { let s = 0; const i0 = Math.max(0, Math.floor(a * sr)), i1 = Math.min(x.length, Math.floor(z * sr)); for (let i = i0; i < i1; i++) s += x[i] * x[i]; return s / Math.max(1, i1 - i0); };
  for (const [a, z] of S.win) if (z - a > 0.45) { const e1 = e(a + 0.04, a + 0.2), e2 = e(z - 0.2, z - 0.04); if (e1 > 1e-7) { dec += clamp(1 - e2 / e1, 0, 1); nd++; } }
  C.timbre = { decay: nd ? dec / nd : 0.5, bright: 0.4 };
  update(P);
  return { msg: `${keyShort(P.key)} · ${list.map(c => chordName(P.key, c)).join(' ')} · ${G.how}` };
}

// ---------------------------------------------------------------------------------------- the latency test
// clicks out of the speaker, into the microphone: how late they come back
async function latencyTest() {
  const ctx = ensureAudio(), stream = await openMic(), take = { pads: [] };
  capture(stream, take);
  await new Promise(r => setTimeout(r, 400));
  const times = []; for (let i = 0; i < 8; i++) { const t = ctx.currentTime + 0.3 + i * 0.35; times.push(t); playClick(E.G, t, true); }
  await new Promise(r => setTimeout(r, 0.3e3 + 8 * 350 + 700));
  take.release();
  const x = joinChunks(take.chunks, take.n), sr = take.sr;
  // where each click starts: the first sample well above the noise after the moment it was sent
  let hp = 0, prev = 0; const y = Float32Array.from(x, v => { hp = 0.95 * (hp + v - prev); prev = v; return Math.abs(hp); });
  const noise = pct(y.subarray(0, Math.round(sr * 0.25)), 0.99) || 1e-4, lags = [];
  for (const t of times) {
    const i0 = Math.round((t - take.recT0) * sr), lim = Math.round(sr * 0.5);
    let mx = 0; for (let i = Math.max(0, i0); i < Math.min(y.length, i0 + lim); i++) mx = Math.max(mx, y[i]);
    if (mx < noise * 4) continue;
    for (let i = Math.max(0, i0); i < Math.min(y.length, i0 + lim); i++) if (y[i] > mx * 0.35) { lags.push(i / sr + take.recT0 - t); break; }
  }
  if (lags.length < 4) throw new Error('CLICKS NOT HEARD — TURN THE VOLUME UP');
  return median(lags);
}
