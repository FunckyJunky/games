/**
 * flora.js - leaves, grass and flowers made of brush dabs, for painted and drawn worlds. Works with both engines.
 *
 *   const crown = leaves({ shape: [[0, 3, 0, 1.4], [1, 2.6, 0.3, 1]], color: '#e58fb4', size: 0.34 });
 *   const lawn  = grass({ width: 20, depth: 20, count: 9000, color: '#7fb53d', y: (x, z) => height(x, z), where: (x, z) => !onPath(x, z) });
 *   const spots = flowers({ width: 20, depth: 20, count: 500, colors: ['#ffffff', '#f5c52c', '#e8553d'] });
 *
 * What makes a tree look painted is that all its leaves share the shading of one soft ball. A real leaf has its own
 * light and dark side, and thousands of those turn to noise. So every dab takes its normal from the whole crown.
 * These add objects to a scene: use them freely when building a new one, and ask first when restyling someone's scene.
 */
import { BufferAttribute, BufferGeometry, CanvasTexture, Color, Mesh, MeshLambertMaterial, SRGBColorSpace } from 'three';
import { canvas, random } from './painter.js';

function stamp(kind) {
  const c = canvas(128), g = c.getContext('2d'), next = random(4); g.fillStyle = '#fff';
  if (kind === 'leaf') for (let i = 0; i < 9; i++) { g.save(); g.translate(64 + (next() - 0.5) * 66, 64 + (next() - 0.5) * 66); g.rotate(next() * 6.3); g.beginPath(); g.ellipse(0, 0, 25 + next() * 9, 10 + next() * 5, 0, 0, 7); g.fill(); g.restore(); }
  if (kind === 'blade') for (let i = 0; i < 7; i++) { const x = 18 + i * 15, lean = (next() - 0.5) * 46, top = 6 + next() * 46; g.beginPath(); g.moveTo(x - 6, 128); g.quadraticCurveTo(x - 4 + lean * 0.3, 70, x + lean, top); g.quadraticCurveTo(x + 5 + lean * 0.3, 72, x + 6, 128); g.fill(); }
  if (kind === 'flower') { for (let i = 0; i < 6; i++) { g.beginPath(); g.ellipse(64 + Math.cos(i * 1.047) * 27, 64 + Math.sin(i * 1.047) * 27, 21, 15, i * 1.047, 0, 7); g.fill(); } g.beginPath(); g.arc(64, 64, 14, 0, 7); g.fill(); }
  const t = new CanvasTexture(c); t.colorSpace = SRGBColorSpace; return t;
}

/** cards: [{ at, right, up, normal, color }]. Each is drawn from both sides with the same normal, so none turns dark. */
function cards(list, kind, name) {
  const n = list.length * 12, p = new Float32Array(n * 3), m = new Float32Array(n * 3), k = new Float32Array(n * 3), uv = new Float32Array(n * 2), c = new Color();
  const corners = [[-1, -1], [1, -1], [1, 1], [-1, -1], [1, 1], [-1, 1], [-1, -1], [1, 1], [1, -1], [-1, -1], [-1, 1], [1, 1]];
  list.forEach((d, i) => { c.set(d.color).multiplyScalar(d.shade ?? 1); corners.forEach(([a, b], j) => { const v = i * 12 + j; for (let q = 0; q < 3; q++) { p[v * 3 + q] = d.at[q] + d.right[q] * a + d.up[q] * b; m[v * 3 + q] = d.normal[q]; } k.set([c.r, c.g, c.b], v * 3); uv.set([(a + 1) / 2, (b + 1) / 2], v * 2); }); });
  const g = new BufferGeometry(); g.setAttribute('position', new BufferAttribute(p, 3)); g.setAttribute('normal', new BufferAttribute(m, 3)); g.setAttribute('color', new BufferAttribute(k, 3)); g.setAttribute('uv', new BufferAttribute(uv, 2));
  const mesh = new Mesh(g, new MeshLambertMaterial({ map: stamp(kind), alphaTest: 0.5, vertexColors: true }));
  mesh.name = name; mesh.castShadow = mesh.receiveShadow = true; mesh.userData = { style: { lines: false }, shape: { skip: true } };
  return mesh;
}
const tint = (next, spread) => 1 + (next() - 0.5) * 2 * spread;

/** shape: balls [x, y, z, radius] that make up the crown or the bush. */
export function leaves({ shape = [[0, 0, 0, 1]], color = '#6fae4a', colors = null, count = 900, size = 0.3, spread = 0.16, seed = 3 } = {}) {
  const next = random(seed), total = shape.reduce((s, b) => s + b[3] ** 2, 0), mid = [0, 1, 2].map((k) => shape.reduce((s, b) => s + b[k] * b[3] ** 2, 0) / total), list = [];
  for (const [x, y, z, r] of shape) for (let i = 0; i < count * r ** 2 / total; i++) {
    const a = next() * 6.2832, h = next() * 2 - 1, w = Math.sqrt(1 - h * h), d = [Math.cos(a) * w, h, Math.sin(a) * w], far = r * (0.78 + next() * 0.28), at = [x + d[0] * far, y + d[1] * far, z + d[2] * far];
    const s = size * (0.7 + next() * 0.6), t = next() * 6.2832, side = [Math.cos(t), (next() - 0.5) * 0.9, Math.sin(t)], up = [-side[2] * 0.4 + d[0] * 0.3, 0.9, side[0] * 0.4 + d[2] * 0.3];
    const out = [0, 1, 2].map((k) => at[k] - mid[k]), len = Math.hypot(...out) || 1;
    list.push({ at, right: side.map((v) => v * s), up: up.map((v) => v * s), normal: out.map((v, k) => (v / len) * 0.75 + d[k] * 0.25), color: colors ? colors[(next() * colors.length) | 0] : color, shade: tint(next, spread) });
  }
  return cards(list, 'leaf', 'leaves');
}

const scatter = (o, next, each) => { const out = []; for (let i = 0; i < o.count; i++) { const x = (next() - 0.5) * o.width, z = (next() - 0.5) * o.depth; if (o.where(x, z)) out.push(each(x, o.y(x, z), z)); } return out; };

/** The lawn takes its light from the ground, so its blades melt into one painted surface. */
export function grass({ width = 10, depth = 10, count = 5000, height = 0.32, color = '#7fb53d', colors = null, y = () => 0, where = () => true, spread = 0.18, seed = 5 } = {}) {
  const next = random(seed);
  return Object.assign(cards(scatter({ width, depth, count, y, where }, next, (x, h, z) => {
    const s = height * (0.6 + next() * 0.8), t = next() * 3.1416;
    return { at: [x, h + s * 0.42, z], right: [Math.cos(t) * s * 0.9, 0, Math.sin(t) * s * 0.9], up: [(next() - 0.5) * s * 0.4, s * 0.5, (next() - 0.5) * s * 0.4], normal: [0, 1, 0], color: colors ? colors[(next() * colors.length) | 0] : color, shade: tint(next, spread) };
  }), 'blade', 'grass'), { castShadow: false });
}

export function flowers({ width = 10, depth = 10, count = 300, size = 0.09, height = 0.26, colors = ['#ffffff', '#ffd23e', '#f0603f'], y = () => 0, where = () => true, seed = 7 } = {}) {
  const next = random(seed);
  return Object.assign(cards(scatter({ width, depth, count, y, where }, next, (x, h, z) => {
    const s = size * (0.7 + next() * 0.7), t = next() * 6.2832;
    return { at: [x, h + height * (0.7 + next() * 0.5), z], right: [Math.cos(t) * s, 0, Math.sin(t) * s], up: [-Math.sin(t) * s * 0.7, s * 0.7, Math.cos(t) * s * 0.7], normal: [0, 1, 0], color: colors[(next() * colors.length) | 0] };
  }), 'flower', 'flowers'), { castShadow: false });
}
