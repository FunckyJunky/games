/**
 * shapes.js - for styles that live in the shapes: low-poly, voxel, clay, paper models. Works with both engines.
 *
 *   const undo = facet(scene, { size: 0.35 });     // fewer, flatter faces
 *   const undo = voxelize(hero, { size: 0.08 });   // cubes, in scene units
 *   const undo = lumpy(scene, { amount: 0.02 });   // softened corners and uneven surfaces, as if shaped by hand
 *
 * Each one swaps the geometry of the meshes below `root` and keeps the meshes, materials and animation, so page
 * code goes on working. Call them before createStyle(). undo() puts the old geometry back.
 * Skinned and morphing models are left alone, because their vertices have to keep their numbers.
 * Give one mesh its own rule with mesh.userData.shape = { skip: true } or other settings.
 */
import { BufferAttribute, BufferGeometry, Vector3 } from 'three';
import { random, tileNoise } from './painter.js';

function reshape(root, settings, make) {
  const back = [], done = new Map();
  root.traverse((o) => {
    const own = { ...settings, ...o.userData.shape };
    if (!o.isMesh || own.skip || o.userData.style?.skip || o.isSkinnedMesh || o.morphTargetInfluences?.length || !o.geometry?.attributes?.position) return;
    o.updateWorldMatrix(true, false);
    const scale = new Vector3().setFromMatrixScale(o.matrixWorld), key = `${o.geometry.uuid}|${scale.toArray().map((v) => v.toFixed(4))}|${JSON.stringify(own)}`;
    if (!done.has(key)) done.set(key, make(o.geometry, scale, own, o));
    const next = done.get(key);
    if (!next) return;
    const was = o.geometry; o.geometry = next;
    back.push(() => { o.geometry = was; });
  });
  return () => { back.forEach((f) => f()); done.forEach((g) => g?.dispose()); };
}

/** Plain lists of corners (scaled to scene units), texture coordinates and vertex colours, three per triangle. */
function soup(geometry, scale) {
  const g = geometry.index ? geometry.toNonIndexed() : geometry, a = g.attributes, n = a.position.count - (a.position.count % 3), p = new Float32Array(n * 3);
  for (let i = 0; i < n; i++) { p[i * 3] = a.position.getX(i) * scale.x; p[i * 3 + 1] = a.position.getY(i) * scale.y; p[i * 3 + 2] = a.position.getZ(i) * scale.z; }
  // Material groups are lost here on purpose, unless there is more than one material.
  return { n, p, uv: a.uv ?? null, color: a.color ?? null, groups: geometry.groups };
}
const build = (data, scale) => {
  const g = new BufferGeometry(), p = Float32Array.from(data.p);
  for (let i = 0; i < p.length; i += 3) { p[i] /= scale.x || 1; p[i + 1] /= scale.y || 1; p[i + 2] /= scale.z || 1; }
  g.setAttribute('position', new BufferAttribute(p, 3));
  if (data.uv) g.setAttribute('uv', new BufferAttribute(Float32Array.from(data.uv), 2));
  if (data.color) g.setAttribute('color', new BufferAttribute(Float32Array.from(data.color), 3));
  if (data.index) g.setIndex(data.index);
  g.computeVertexNormals();
  return g;
};

/** size: how coarse, as a share of the object's radius. 0.2 gentle, 0.35 clearly low-poly, 0.6 brutal. Rings and tubes need less. */
export function facet(root, { size = 0.35 } = {}) {
  return reshape(root, { size }, (geometry, scale, own, mesh) => {
    if (Array.isArray(mesh.material)) return null;
    const s = soup(geometry, scale); geometry.computeBoundingSphere();
    const cell = Math.max(1e-4, geometry.boundingSphere.radius * Math.cbrt(Math.abs(scale.x * scale.y * scale.z)) * own.size), cells = new Map(), at = new Int32Array(s.n);
    for (let i = 0; i < s.n; i++) { // corners that fall into the same cell become one corner, in the place of the one furthest out
      const [x, y, z] = [s.p[i * 3], s.p[i * 3 + 1], s.p[i * 3 + 2]], k = `${Math.round(x / cell)},${Math.round(y / cell)},${Math.round(z / cell)}`, far = x * x + y * y + z * z;
      let c = cells.get(k); if (!c) cells.set(k, c = { id: cells.size, x, y, z, far, n: 0 });
      if (far > c.far + 1e-9) Object.assign(c, { x, y, z, far });
      at[i] = c.id;
    }
    const spot = [...cells.values()], out = { p: [], uv: s.uv ? [] : null, color: s.color ? [] : null }, seen = new Set();
    for (let i = 0; i < s.n; i += 3) {
      const t = [at[i], at[i + 1], at[i + 2]];
      if (t[0] === t[1] || t[1] === t[2] || t[0] === t[2]) continue;
      const k = [...t].sort((a, b) => a - b).join(); if (seen.has(k)) continue; seen.add(k);
      for (let j = 0; j < 3; j++) { const c = spot[t[j]]; out.p.push(c.x, c.y, c.z); if (out.uv) out.uv.push(s.uv.getX(i + j), s.uv.getY(i + j)); if (out.color) out.color.push(s.color.getX(i + j), s.color.getY(i + j), s.color.getZ(i + j)); }
    }
    return build(out.p.length >= 36 || s.n < 12 ? (out.p.length ? out : { p: s.p }) : { p: s.p }, scale); // too coarse to survive: keep the shape, only flatten the faces
  });
}

/** amount: how uneven, in scene units. round: 0 keeps corners, 1 melts them. detail: longest edge left, in scene units. */
export function lumpy(root, { amount = 0.02, round = 0.6, size = 0.3, detail = null, seed = 5 } = {}) {
  const noise = [0, 1, 2].map((i) => tileNoise(32, seed + i)), wave = (n, a, b, c) => noise[n](a + c * 0.71 + 40, b + c * 0.53 + 40) - 0.5;
  return reshape(root, { amount, round, size, detail }, (geometry, scale, own, mesh) => {
    if (Array.isArray(mesh.material)) return null;
    let { p, n } = soup(geometry, scale); const map = !!mesh.material.map, uv0 = map && geometry.attributes.uv ? soup(geometry, scale).uv : null;
    let uv = uv0 ? Array.from({ length: n * 2 }, (_, i) => (i % 2 ? uv0.getY(i >> 1) : uv0.getX(i >> 1))) : null;
    geometry.computeBoundingSphere();
    const wide = geometry.boundingSphere.radius * Math.max(scale.x, scale.y, scale.z), longest = own.detail ?? Math.max(own.size * 0.4, wide / 14);
    for (let pass = 0; pass < 9 && n < 60000; pass++) { // split long edges, or there is nothing to bend
      const q = [], w = uv ? [] : null; let cut = false;
      for (let i = 0; i < n; i += 3) {
        const v = [0, 1, 2].map((j) => [p[(i + j) * 3], p[(i + j) * 3 + 1], p[(i + j) * 3 + 2], uv?.[(i + j) * 2], uv?.[(i + j) * 2 + 1]]), len = [0, 1, 2].map((j) => Math.hypot(...[0, 1, 2].map((k) => v[j][k] - v[(j + 1) % 3][k])));
        const e = len.indexOf(Math.max(...len)), add = (...t) => { for (const c of t) { q.push(c[0], c[1], c[2]); w?.push(c[3], c[4]); } };
        if (len[e] <= longest) { add(...v); continue; }
        cut = true; const a = v[e], b = v[(e + 1) % 3], c = v[(e + 2) % 3], m = a.map((k, i2) => (k + b[i2]) / 2); add(a, m, c); add(m, b, c);
      }
      p = q; n = q.length / 3; uv = w; if (!cut) break;
    }
    const ids = new Map(), at = new Int32Array(n), spot = [];
    for (let i = 0; i < n; i++) { const k = `${Math.round(p[i * 3] * 2e4)},${Math.round(p[i * 3 + 1] * 2e4)},${Math.round(p[i * 3 + 2] * 2e4)}`; let id = ids.get(k); if (id === undefined) { ids.set(k, id = spot.length); spot.push([p[i * 3], p[i * 3 + 1], p[i * 3 + 2]]); } at[i] = id; }
    const full = [0, 1, 2].map((k) => spot.reduce((r, s) => [Math.min(r[0], s[k]), Math.max(r[1], s[k])], [Infinity, -Infinity]));
    const near = spot.map(() => new Set()), rim = new Map();
    for (let i = 0; i < n; i += 3) for (let j = 0; j < 3; j++) { const a = at[i + j], b = at[i + (j + 1) % 3]; near[a].add(b); near[b].add(a); const k = a < b ? `${a},${b}` : `${b},${a}`; rim.set(k, (rim.get(k) ?? 0) + 1); }
    const border = new Set(); rim.forEach((c, k) => { if (c === 1) k.split(',').forEach((v) => border.add(+v)); }); // open edges stay where they are
    for (let pass = 0; pass < Math.round(own.round * 5); pass++) {
      const next = spot.map((s, i) => { if (border.has(i) || !near[i].size) return s; const m = [0, 0, 0]; near[i].forEach((j) => { for (let k = 0; k < 3; k++) m[k] += spot[j][k] / near[i].size; }); return s.map((v, k) => v + (m[k] - v) * 0.55); });
      next.forEach((s, i) => { spot[i] = s; });
    }
    const box = (list) => [0, 1, 2].map((k) => list.reduce((r, s) => [Math.min(r[0], s[k]), Math.max(r[1], s[k])], [Infinity, -Infinity])), now = box(spot); // softening shrinks small parts, which would come loose
    for (const s of spot) for (let k = 0; k < 3; k++) { const w = now[k][1] - now[k][0]; if (w > 1e-6) s[k] = full[k][0] + (s[k] - now[k][0]) / w * (full[k][1] - full[k][0]); }
    const f = 1 / own.size;
    for (const s of spot) { const [x, y, z] = s.map((v) => v * f); s[0] += wave(0, y, z, x) * own.amount * 2; s[1] += wave(1, x, z, y) * own.amount * 2; s[2] += wave(2, x, y, z) * own.amount * 2; }
    if (!uv) return build({ p: spot.flat(), index: Array.from(at) }, scale);
    return build({ p: Array.from(at).flatMap((i) => spot[i]), uv }, scale);
  });
}

/** size: the edge of one cube, in scene units. Every part keeps its own grid, so moving parts still move freely. */
export function voxelize(root, { size = 0.08, limit = 60000 } = {}) {
  return reshape(root, { size, limit }, (geometry, scale, own, mesh) => {
    if (Array.isArray(mesh.material)) return null;
    const s = soup(geometry, scale), cells = new Map(), e = own.size;
    geometry.computeBoundingBox(); const b = geometry.boundingBox, mid = [b.min.x + b.max.x, b.min.y + b.max.y, b.min.z + b.max.z].map((v, i) => v / 2 * scale.getComponent(i));
    const count = [b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z].map((v, i) => Math.max(1, Math.round(v * Math.abs(scale.getComponent(i)) / e)));
    const from = mid.map((v, i) => v - count[i] * e / 2), slot = (v, i) => Math.min(count[i] - 1, Math.max(0, Math.floor((v - from[i]) / e)));
    for (let i = 0; i < s.n; i += 3) {
      const v = [0, 1, 2].map((j) => [s.p[(i + j) * 3], s.p[(i + j) * 3 + 1], s.p[(i + j) * 3 + 2]]), long = Math.max(Math.hypot(...v[0].map((k, j) => k - v[1][j])), Math.hypot(...v[1].map((k, j) => k - v[2][j])), Math.hypot(...v[2].map((k, j) => k - v[0][j])));
      const steps = Math.min(900, Math.ceil(long / (e * 0.45)));
      for (let x = 0; x <= steps; x++) for (let y = 0; y <= steps - x; y++) {
        const w = [1 - (x + y) / steps, x / steps, y / steps], q = [0, 1, 2].map((k) => v[0][k] * w[0] + v[1][k] * w[1] + v[2][k] * w[2]), id = q.map(slot), k = id.join();
        if (cells.has(k)) continue;
        if (cells.size > own.limit) { console.warn(`stylized-3d: "${mesh.name || 'a mesh'}" would need more than ${own.limit} cubes at size ${e}, so it was left as it is.`); return null; }
        cells.set(k, { id, uv: s.uv ? [0, 1].map((c) => [0, 1, 2].reduce((t, j) => t + (c ? s.uv.getY(i + j) : s.uv.getX(i + j)) * w[j], 0)) : null, color: s.color ? [s.color.getX(i), s.color.getY(i), s.color.getZ(i)] : null });
      }
    }
    const out = { p: [], uv: s.uv ? [] : null, color: s.color ? [] : null };
    const sides = [[0, 1, 2, 1], [0, 1, 2, -1], [1, 2, 0, 1], [1, 2, 0, -1], [2, 0, 1, 1], [2, 0, 1, -1]];
    for (const c of cells.values()) for (const [a, u, v, dir] of sides) {
      const n = [...c.id]; n[a] += dir; if (cells.has(n.join())) continue;
      for (const [x, y] of dir > 0 ? [[0, 0], [1, 0], [1, 1], [0, 0], [1, 1], [0, 1]] : [[0, 0], [1, 1], [1, 0], [0, 0], [0, 1], [1, 1]]) {
        const q = [...c.id]; if (dir > 0) q[a] += 1; q[u] += x; q[v] += y;
        out.p.push(...q.map((t, i) => from[i] + t * e)); out.uv?.push(...c.uv); out.color?.push(...c.color);
      }
    }
    return build(out, scale);
  });
}

/** Tip, turn and resize the copies of a repeated thing a little, so that nothing looks stamped. Returns undo. */
export function uneven(objects, { turn = 0.06, scale = 0.06, seed = 9 } = {}) {
  const next = random(seed), back = objects.map((o) => { const r = o.rotation.clone(), s = o.scale.clone(); return () => { o.rotation.copy(r); o.scale.copy(s); }; });
  for (const o of objects) { o.rotation.x += (next() - 0.5) * turn; o.rotation.y += (next() - 0.5) * turn * 2; o.rotation.z += (next() - 0.5) * turn; o.scale.multiplyScalar(1 + (next() - 0.5) * 2 * scale); }
  return () => back.forEach((f) => f());
}
