// skirt.js: a short fitted skirt, like a superhero's: tight over the hips, with crisp pleats at the edge. It is cloth: it swings with her steps, turns with her, moves in the wind and lies down
// over her legs when she sits. At rest it always goes back to the same shape. const k = createSkirt(H, material, J); k.wind = 0..1; k.step(dt, B, floor)
import * as T from 'three';
import { mix, cl, ss, V } from './kit.js';
export function createSkirt(H, mat, J) {
  const N = 96, M = 11, TOP = H.waist, LEN = .185, cz = H.cz, [y0, dy] = H.ys, R = H.R, n = N * M, wide = (y, i) => { const f = Math.max(0, Math.min(R.length - 1.001, (y - y0) / dy)), a = f | 0, k = f - a, q = Math.round(i * R[0].length / N) % R[0].length; return R[a][q] * (1 - k) + R[a + 1][q] * k; };
  const rest = new Float32Array(n * 3), p = new Float32Array(n * 3), o = new Float32Array(n * 3), dip = i => .012 * Math.pow(Math.max(0, Math.cos(i / N * 6.2832)), 6);
  for (let i = 0; i < N; i++) { const a = i / N * 6.2832; let most = 0; for (let j = 0; j < M; j++) { const v = j / (M - 1), y = TOP - dip(i) * (1 - v) - v * LEN; most = Math.max(most * .985, wide(Math.max(y, .93), i)); const fl = ss(.42, 1, v), r = most + .0065 + .03 * fl + .0065 * fl * (Math.abs((i % 6) - 3) / 1.5 - 1); const k = (j * N + i) * 3; rest[k] = Math.sin(a) * r; rest[k + 1] = y; rest[k + 2] = cz + Math.cos(a) * r; } }
  // threads: along, around and across
  const L = []; const link = (a, b, s) => L.push([a, b, Math.hypot(rest[a * 3] - rest[b * 3], rest[a * 3 + 1] - rest[b * 3 + 1], rest[a * 3 + 2] - rest[b * 3 + 2]), s]); for (let j = 0; j < M; j++) for (let i = 0; i < N; i++) { const a = j * N + i, r = j * N + (i + 1) % N; if (j) { link(a, r, .9); link(a, a - N, 1); link(a, r - N, .35); link(r, a - N, .35); } if (j > 1) link(a, a - 2 * N, .25); if (j) link(a, j * N + (i + 3) % N, .2); }
  const LA = new Uint16Array(L.length), LB = new Uint16Array(L.length), LL = new Float32Array(L.length), LS = new Float32Array(L.length); L.forEach((q, i) => { [LA[i], LB[i], LL[i], LS[i]] = q; });
  const geo = (cols, rows, off = 0) => { const g = new T.BufferGeometry(), I = []; for (let j = 0; j < rows - 1; j++) for (let i = 0; i < cols; i++) { const a = j * cols + i, b = j * cols + (i + 1) % cols; I.push(a, a + cols, b, b, a + cols, b + cols); } g.setIndex(I); return g; };
  const g = geo(N, M), at = new T.BufferAttribute(p, 3), nn = new T.BufferAttribute(new Float32Array(n * 3), 3); at.setUsage(T.DynamicDrawUsage); g.setAttribute('position', at); g.setAttribute('normal', nn); const mesh = new T.Mesh(g, mat); mesh.frustumCulled = false; mesh.castShadow = mesh.receiveShadow = true;
  // the belt, with a point at the front
  const bn = N * 4, bg = geo(N, 4), bp = new Float32Array(bn * 3); for (let i = 0; i < N; i++) { const a = i / N * 6.2832, r = Math.hypot(rest[i * 3], rest[i * 3 + 2] - cz), y = TOP - dip(i); for (const [j, dy_, dr] of [[0, .009, .001], [1, .008, .0055], [2, -.011, .0065], [3, -.013, .001]]) { const k = (j * N + i) * 3, r_ = r + dr; bp[k] = Math.sin(a) * r_; bp[k + 1] = y + dy_ - (j > 1 ? dip(i) * .8 : 0); bp[k + 2] = cz + Math.cos(a) * r_; } } bg.setAttribute('position', new T.BufferAttribute(bp, 3)); bg.computeVertexNormals(); const bm = mat.clone(); bm.color.set('#3f282e'); const belt = new T.Mesh(bg, bm); belt.matrixAutoUpdate = false; belt.frustumCulled = false; belt.castShadow = belt.receiveShadow = true;
  const q = V(), q2 = V(), inv = new T.Matrix4(), caps = [[7, -1], [10, 1]].map(([b, s]) => ({ b, a: V(J.th[0] * s, J.th[1], J.th[2]), z: V(J.kn[0] * s, J.kn[1], J.kn[2]), A: V(), Z: V() })), last = V(); let live = 0, t = 0;
  const S = { mesh, belt, wind: 0, blow: V(.8, .05, .6), reset() { live = 0; },
    step(dt, B, floor = 0) {
      const M0 = B[0], e = M0.elements; belt.matrix.copy(M0); belt.matrixWorldNeedsUpdate = true; dt = Math.min(dt, .05); if (dt <= 0) return; t += dt;
      const put = (k, f) => { q.set(rest[k], rest[k + 1], rest[k + 2]).applyMatrix4(M0); f(q); };
      q2.set(e[12], e[13], e[14]); if (!live || q2.distanceTo(last) > .35) { for (let k = 0; k < n * 3; k += 3) put(k, w => { p[k] = o[k] = w.x; p[k + 1] = o[k + 1] = w.y; p[k + 2] = o[k + 2] = w.z; }); live = 1; } last.copy(q2);
      for (const c of caps) { c.A.copy(c.a).applyMatrix4(B[c.b]); c.Z.copy(c.z).applyMatrix4(B[c.b]); } inv.copy(M0).invert(); const I = inv.elements, steps = Math.max(1, Math.round(dt * 90)), h = dt / steps, up = V(e[4], e[5], e[6]).y;
      for (let s = 0; s < steps; s++) {
        const gust = S.wind * (.55 + .45 * Math.sin(t * 1.3) * Math.sin(t * .47 + 1)) , drag = Math.exp(-h * 3.2);
        for (let i = N; i < n; i++) { const k = i * 3, v = (i / N | 0) / (M - 1), a = i % N / N * 6.2832; put(k, w => { const wv = gust * v * v * (5.5 + 3.5 * Math.sin(t * 7.1 + a * 2 + v * 3) + 2 * Math.sin(t * 12.7 - a * 5)), pull = mix(260, 34, ss(.15, .9, v)) * (up > .3 ? 1 : .8);   // it wants its own shape back: stiff at the hip, loose at the edge
          for (let c = 0; c < 3; c++) { const x = p[k + c], vel = (x - o[k + c]) * drag, g_ = c == 1 ? -5.5 * v : 0, W = c == 0 ? w.x : c == 1 ? w.y : w.z, b = c == 0 ? S.blow.x : c == 1 ? S.blow.y + .25 : S.blow.z; o[k + c] = x; p[k + c] = x + vel + ((W - x) * pull + g_ + wv * b) * h * h; } }); }
        for (let i = 0; i < N; i++) { const k = i * 3; put(k, w => { p[k] = o[k] = w.x; p[k + 1] = o[k + 1] = w.y; p[k + 2] = o[k + 2] = w.z; }); }
        for (let it = 0; it < 3; it++) { for (let l = 0; l < LA.length; l++) { const a = LA[l] * 3, b = LB[l] * 3, x = p[b] - p[a], y = p[b + 1] - p[a + 1], z = p[b + 2] - p[a + 2], d = Math.sqrt(x * x + y * y + z * z) || 1e-6, wa = a < N * 3 ? 0 : 1, wb = b < N * 3 ? 0 : 1, m = (d - LL[l]) / d * LS[l] / (wa + wb || 1); p[a] += x * m * wa; p[a + 1] += y * m * wa; p[a + 2] += z * m * wa; p[b] -= x * m * wb; p[b + 1] -= y * m * wb; p[b + 2] -= z * m * wb; }
          for (let i = N; i < n; i++) { const k = i * 3; let x = p[k], y = p[k + 1], z = p[k + 2];
            for (const c of caps) { const bx = c.Z.x - c.A.x, by = c.Z.y - c.A.y, bz = c.Z.z - c.A.z, u = cl(((x - c.A.x) * bx + (y - c.A.y) * by + (z - c.A.z) * bz) / (bx * bx + by * by + bz * bz)), dx = x - c.A.x - bx * u, dy_ = y - c.A.y - by * u, dz = z - c.A.z - bz * u, d = Math.sqrt(dx * dx + dy_ * dy_ + dz * dz) || 1e-6, r = mix(.081, .066, u * 1.6 > 1 ? 1 : u * 1.6); if (d < r) { const m = r / d - 1; x += dx * m; y += dy_ * m; z += dz * m; } }
            // never into her hips
            const lx = I[0] * x + I[4] * y + I[8] * z + I[12], ly = I[1] * x + I[5] * y + I[9] * z + I[13], lz = I[2] * x + I[6] * y + I[10] * z + I[14] - cz; if (ly > .955 && ly < TOP) { const d = Math.hypot(lx, lz) || 1e-6, a = Math.atan2(lx, lz) / 6.2832 * N, r = wide(ly, (Math.round(a) + N) % N) + .005; if (d < r) { const m = r / d, X = lx * m, Z = lz * m + cz; x = e[0] * X + e[4] * ly + e[8] * Z + e[12]; y = e[1] * X + e[5] * ly + e[9] * Z + e[13]; z = e[2] * X + e[6] * ly + e[10] * Z + e[14]; } }
            if (y < floor + .008) y = floor + .008; p[k] = x; p[k + 1] = y; p[k + 2] = z; } }
      }
      if (!(p[n * 3 - 1] < 1e4 && p[n * 3 - 1] > -1e4)) { live = 0; return; } at.needsUpdate = true; g.computeVertexNormals(); }
  }; return S;
}
