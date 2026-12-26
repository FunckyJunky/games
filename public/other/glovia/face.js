// face.js: what a front camera shows of a face, worked out on this phone: a smile, a yawn, eyes, a hand that waves, and peekaboo.
// MediaPipe Face Mesh (Apache 2.0) finds 468 points; the picture goes nowhere. on(kind): 'smile' 'yawn' 'wave' 'hide' 'peek' 'gone' 'back'
const FM = 'https://cdn.jsdelivr.net/npm/@mediapipe/face_mesh@0.4.1633559619/'; let mesh = null;
const load = () => mesh ||= (async () => { if (!window.FaceMesh) await new Promise((ok, no) => { const s = document.createElement('script'); s.src = FM + 'face_mesh.js'; s.crossOrigin = 'anonymous'; s.onload = ok; s.onerror = () => no(new Error('no face points')); document.head.append(s); }); const m = new window.FaceMesh({ locateFile: f => FM + f }); m.setOptions({ maxNumFaces: 1, refineLandmarks: false, minDetectionConfidence: .5, minTrackingConfidence: .5 }); await m.initialize(); return m; })().catch(e => { mesh = null; throw e; });
/** the rules alone, so that they can be tested: step(t seconds, points or null, motion {x, e}) gives the events */
export function reader() {
  const S = { seen: 0, lost: 0, state: 'none', wide: [], smile: 0, yawn: 0, at: {}, mx: [], face: null }, L = (p, a, b) => Math.hypot(p[a].x - p[b].x, (p[a].y - p[b].y) * .75), may = (k, t, n) => t - (S.at[k] ?? -1e9) > n && (S.at[k] = t, true);
  S.step = (t, p, mo) => { const out = [];
    if (p) { const h = L(p, 10, 152), w = L(p, 234, 454), open = L(p, 13, 14) / h, wide = L(p, 61, 291) / w, up = ((p[13].y + p[14].y) / 2 - (p[61].y + p[291].y) / 2) * .75 / h; S.face = { x: p[1].x, y: p[1].y, w, open, wide, up };
      if (S.state == 'hide') { out.push(t - S.lost < 9 ? 'peek' : 'back'); S.state = 'here'; S.seen = t; } else if (S.state == 'gone') { out.push('back'); S.state = 'here'; S.seen = t; } else if (S.state == 'none') { S.state = 'here'; S.seen = t; } S.lost = t;
      if (open < .06) { S.wide.push(wide); if (S.wide.length > 90) S.wide.shift(); } const base = [...S.wide].sort((a, b) => a - b)[S.wide.length >> 2] || wide;
      S.smile = wide > base * 1.13 && up > -.012 && open < .2 ? S.smile + 1 : 0; if (S.smile == 4 && S.wide.length > 12 && may('smile', t, 20)) out.push('smile');
      if (open > .17 && wide < base * 1.12) S.yawn ||= t; else S.yawn = 0; if (S.yawn && t - S.yawn > 1.2 && may('yawn', t, 40)) out.push('yawn');
      if (mo) { S.mx.push([t, mo.x, mo.e]); while (S.mx[0] && t - S.mx[0][0] > 1.8) S.mx.shift(); let turns = 0, dir = 0, ref = S.mx[0][1], big = 0; for (const [, x, e] of S.mx) { if (e > 5) big++; if (Math.abs(x - ref) > .035) { const k = Math.sign(x - ref); if (dir && k != dir) turns++; dir = k; ref = x; } } if (turns >= 3 && big > S.mx.length * .6 && S.mx.length > 7 && may('wave', t, 15)) out.push('wave'); }
    } else { S.smile = S.yawn = 0; if (S.state == 'here' && t - S.lost > .65) { if (S.lost - S.seen > 1.5 && may('hide', t, 4)) { S.state = 'hide'; out.push('hide'); } else if (t - S.lost > 3) S.state = 'gone'; } else if (S.state == 'hide' && t - S.lost > 9) { S.state = 'gone'; out.push('gone'); } }
    return out; }; return S;
}
/** v: the video. Gives {stop, face()} and calls on(kind) */
export async function watch(v, on) {
  const m = await load(), R = reader(), c = document.createElement('canvas'), W = 32, H = 24; c.width = W; c.height = H; const x = c.getContext('2d', { willReadFrequently: true }); let live = true, P, old = null; m.onResults(r => { P = r.multiFaceLandmarks?.[0] || null; });
  // movement next to the head, for a hand that waves
  const motion = () => { x.drawImage(v, 0, 0, W, H); const d = x.getImageData(0, 0, W, H).data, g = new Float32Array(W * H); let e = 0, sx = 0, n = 0; for (let i = 0; i < g.length; i++) g[i] = (d[i * 4] + d[i * 4 + 1] + d[i * 4 + 2]) / 3; if (old && P) { const f = P[1].x, w = Math.abs(P[454].x - P[234].x) * .62; for (let j = 0; j < H; j++) for (let i = 0; i < W; i++) { const u = (i + .5) / W; if (Math.abs(u - f) < w) continue; n++; const q = Math.abs(g[j * W + i] - old[j * W + i]); if (q > 14) { e += q; sx += q * u; } } } old = g; return n ? { e: e / n, x: e ? sx / e : .5 } : null; };
  (async () => { while (live) { const t = performance.now(); if (v.videoWidth && document.visibilityState == 'visible') { P = null; try { await m.send({ image: v }); } catch (e) { console.warn('face', e); break; } if (!live) break; for (const k of R.step(t / 1000, P, motion())) on(k); } await new Promise(r => setTimeout(r, Math.max(16, 120 - (performance.now() - t)))); } })();
  return { stop() { live = false; }, get face() { return R.face; }, get state() { return R.state; } };
}
