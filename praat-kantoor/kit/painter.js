/**
 * painter.js - pictures painted in code, on a canvas, so nothing has to be downloaded. Works with both engines.
 *
 *   const sky = skyDome(paintSky({ stops: ['#3f7fc4', '#bfe3f2'], clouds: { count: 9 }, hills: [{ color: '#7fae9a', at: 0.52 }] }));
 *   scene.add(sky);
 *   const map = asTexture(paintOver(drawing, { size: 26 }), { repeat: [4, 4] });     // any drawing turned into brush strokes
 */
import { BackSide, CanvasTexture, Mesh, MeshBasicMaterial, RepeatWrapping, SphereGeometry, SRGBColorSpace } from 'three';

export function canvas(width, height = width) { const c = document.createElement('canvas'); c.width = width; c.height = height; return c; }
export function random(seed = 1) { let s = seed >>> 0 || 1; return () => { s = (s + 0x6d2b79f5) | 0; let t = Math.imul(s ^ (s >>> 15), 1 | s); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }; }

/** Smooth noise that repeats every `period` cells, so textures tile without a seam. */
export function tileNoise(period, seed = 1) {
  const next = random(seed), grid = Float32Array.from({ length: period * period }, next), ease = (t) => t * t * (3 - 2 * t);
  return (x, y) => {
    const X = Math.floor(x), Y = Math.floor(y), u = ease(x - X), v = ease(y - Y), wrap = (n) => ((n % period) + period) % period;
    const g = (i, j) => grid[wrap(Y + j) * period + wrap(X + i)];
    return (g(0, 0) * (1 - u) + g(1, 0) * u) * (1 - v) + (g(0, 1) * (1 - u) + g(1, 1) * u) * v;
  };
}

/** Random dots, arranged so that one lookup gives two neighbouring slices of three-dimensional noise. The engines use it. */
export function noiseData(px = 256) {
  const next = random(99), a = Uint8Array.from({ length: px * px }, () => next() * 256), data = new Uint8Array(px * px * 4);
  for (let y = 0; y < px; y++) for (let x = 0; x < px; x++) { const i = (y * px + x) * 4; data[i] = a[y * px + x]; data[i + 1] = a[((y + 239) % px) * px + (x + 37) % px]; data[i + 3] = 255; }
  return data;
}

/** Red is height, green is the light catching it. The engines read both. */
export function paperCanvas(kind = 'paper', px = 512) {
  const c = canvas(px), g = c.getContext('2d'), image = g.createImageData(px, px), h = new Float32Array(px * px);
  const layers = kind === 'canvas' ? [[16, 0.08], [64, 0.1], [256, 0.2]] : [[8, 0.07], [64, 0.1], [256, 0.26], [512, 0.36]];
  const noise = layers.map(([n], i) => tileNoise(n, i + 5));
  for (let y = 0; y < px; y++) for (let x = 0; x < px; x++) {
    let v = 0;
    layers.forEach(([n, k], i) => { v += (noise[i](x / px * n, y / px * n) - 0.5) * k; });
    if (kind === 'canvas') { const p = Math.PI * 2 / 6.4, X = x + noise[1](x / 8, y / 8) * 2.2, Y = y + noise[1](y / 8 + 9, x / 8) * 2.2, over = Math.sin(X * p / 2) * Math.sin(Y * p / 2) > 0; v += (over ? Math.sin(X * p) : Math.sin(Y * p)) * 0.09; }
    h[y * px + x] = v;
  }
  for (let y = 0; y < px; y++) for (let x = 0; x < px; x++) {
    const v = h[y * px + x], lit = v - h[((y + 1) % px) * px + (x + 1) % px], i = (y * px + x) * 4;
    image.data[i] = 128 + v * 170; image.data[i + 1] = 128 + lit * 105; image.data[i + 2] = 128; image.data[i + 3] = 255;
  }
  g.putImageData(image, 0, 0);
  return c;
}

export function gradientCanvas(colors, height = 512) {
  const c = canvas(4, height), g = c.getContext('2d'), fill = g.createLinearGradient(0, 0, 0, height);
  colors.forEach((k, i) => fill.addColorStop(i / Math.max(1, colors.length - 1), k));
  g.fillStyle = fill; g.fillRect(0, 0, 4, height);
  return c;
}

export function asTexture(c, { repeat = null, color = true } = {}) {
  const t = new CanvasTexture(c);
  if (color) t.colorSpace = SRGBColorSpace;
  t.anisotropy = 8;
  if (repeat) { t.wrapS = t.wrapT = RepeatWrapping; t.repeat.set(...repeat); }
  return t;
}

/**
 * Repaint a drawing with brush strokes, from big and loose to small and careful, the way a painter works.
 * size: width of the largest stroke. layers: 1 loose, 3 finished. angle: a number, or (x, y) => radians.
 * shake: how much the colour of each stroke wanders. wrap: strokes cross the border, for textures that tile.
 */
export function paintOver(source, { size = 28, layers = 3, angle = 0.5, swing = 0.7, shake = 0.07, length = 3.2, cover = 1.6, wrap = false, seed = 3 } = {}) {
  const { width: w, height: h } = source, out = canvas(w, h), g = out.getContext('2d'), next = random(seed);
  const from = source.getContext('2d', { willReadFrequently: true }).getImageData(0, 0, w, h).data;
  g.drawImage(source, 0, 0);
  const tips = [0, 1, 2, 3].map((n) => brushTip(random(seed + n)));
  const tinted = canvas(tips[0].width, tips[0].height), t = tinted.getContext('2d');
  for (let layer = 0; layer < layers; layer++) {
    const wide = size / 1.9 ** layer, long = wide * length, count = Math.min(26000, Math.round(w * h / (wide * long) * cover * (layer ? 0.75 : 1.4)));
    for (let i = 0; i < count; i++) {
      const x = next() * w, y = next() * h, p = (Math.floor(y) * w + Math.floor(x)) * 4;
      if (from[p + 3] < 20) continue;
      const lift = 1 + (next() - 0.5) * 2 * shake, drift = () => (next() - 0.5) * 255 * shake * 0.5;
      const paint = `rgb(${[0, 1, 2].map((k) => Math.max(0, Math.min(255, from[p + k] * lift + drift())) | 0)})`;
      t.globalCompositeOperation = 'copy'; t.drawImage(tips[(next() * 4) | 0], 0, 0);
      t.globalCompositeOperation = 'source-in'; t.fillStyle = paint; t.fillRect(0, 0, tinted.width, tinted.height);
      const a = (typeof angle === 'function' ? angle(x / w, y / h) : angle) + (next() - 0.5) * swing;
      const put = (X, Y) => { g.save(); g.translate(X, Y); g.rotate(a); g.drawImage(tinted, -long / 2, -wide / 2, long, wide); g.restore(); };
      put(x, y);
      if (wrap) { const X = x < long ? w : x > w - long ? -w : 0, Y = y < long ? h : y > h - long ? -h : 0; if (X) put(x + X, y); if (Y) put(x, y + Y); if (X && Y) put(x + X, y + Y); }
    }
  }
  return out;
}

/** One dab of a bristle brush, white on nothing. */
export function brushTip(next = random(1), w = 96, h = 30) {
  const c = canvas(w, h), g = c.getContext('2d');
  for (let y = 0; y < h; y++) {
    const edge = Math.sqrt(Math.max(0, 1 - ((y + 0.5) / h * 2 - 1) ** 2)), start = (1 - edge) * w * 0.25 + next() * w * 0.08, end = w - (1 - edge) * w * 0.25 - next() * w * 0.3 * (0.4 + next());
    g.fillStyle = `rgba(255,255,255,${(0.62 + next() * 0.38).toFixed(2)})`; g.fillRect(start, y, end - start, 1.25);
  }
  return c;
}

/**
 * A backdrop that wraps around the scene. Heights run from 0 (straight up) to 1 (straight down); the horizon is 0.5.
 * stops:  sky colours from the top to the horizon. ground: colour below it.
 * clouds: { count, colors: [light, middle, shade], from, to, size }
 * hills:  [{ color, at, height, rough, mist, trees }] from far to near
 * sun:    { color, x, y, size, rings }
 * brush:  settings for paintOver(), or null to leave flat shapes (cut paper, comics, screen prints)
 */
export function paintSky({ width = 2048, height = 1024, stops = ['#4f8fd0', '#cfe8f2'], ground = null, clouds = null, hills = [], sun = null, brush = { size: 30 }, seed = 7 } = {}) {
  const c = canvas(width, height), g = c.getContext('2d'), next = random(seed), H = height, W = width;
  const sky = g.createLinearGradient(0, 0, 0, H * 0.52);
  stops.forEach((k, i) => sky.addColorStop(i / Math.max(1, stops.length - 1), k));
  g.fillStyle = sky; g.fillRect(0, 0, W, H);
  if (sun) {
    const x = (sun.x ?? 0.5) * W, y = (sun.y ?? 0.35) * H, s = (sun.size ?? 0.06) * H;
    for (let i = sun.rings ?? 0; i > 0; i--) { g.globalAlpha = 0.16; g.fillStyle = sun.color ?? '#fff3c4'; g.beginPath(); g.arc(x, y, s * (1 + i * 0.45), 0, 7); g.fill(); }
    g.globalAlpha = 1; g.fillStyle = sun.color ?? '#fff3c4'; g.beginPath(); g.arc(x, y, s, 0, 7); g.fill();
  }
  if (clouds) {
    const [light, middle, shade] = clouds.colors ?? ['#ffffff', '#dfeaf4', '#a9c3dc'];
    for (let i = 0; i < (clouds.count ?? 8); i++) {
      const x = ((i + next() * 0.7) / (clouds.count ?? 8)) * W, t = next(), y = ((clouds.from ?? 0.16) + t * ((clouds.to ?? 0.42) - (clouds.from ?? 0.16))) * H, s = (clouds.size ?? 0.11) * H * (1.25 - t * 0.7);
      const puffs = Array.from({ length: 15 }, () => { const a = (next() - 0.5) * 2; return [a * s * 1.7, -next() * s * (1 - a * a) * 0.95, s * (0.3 + next() * 0.38) * (1 - Math.abs(a) * 0.45)]; });
      for (const wrap of [-W, 0, W]) for (const [color, dx, dy, k] of [[shade, 0, 0.16, 1], [middle, -0.05, 0.03, 0.95], [light, -0.14, -0.14, 0.76]]) {
        g.fillStyle = color; g.beginPath();
        for (const [px, py, r] of puffs) { const X = x + wrap + px + dx * s, Y = y + py + dy * s; g.moveTo(X + r * k, Y); g.arc(X, Y, r * k, 0, 7); }
        g.fill();
      }
    }
  }
  if (ground) { g.fillStyle = ground; g.fillRect(0, H * 0.5, W, H * 0.5); }
  hills.forEach((hill, n) => {
    const noise = tileNoise(64, seed + n * 11 + 1), at = (hill.at ?? 0.5) * H, tall = (hill.height ?? 0.09) * H, rough = hill.rough ?? 0.5;
    const top = (x) => { const u = x / W; let v = 0, k = 1, f = 4; for (let o = 0; o < 5; o++) { v += (noise(u * f % 64, o * 3.3) - 0.5) * k; k *= 0.35 + rough * 0.3; f *= 2; } return at - (v + 0.5) * tall; };
    g.fillStyle = hill.color; g.beginPath(); g.moveTo(0, H);
    for (let x = 0; x <= W; x += 3) g.lineTo(x, top(x));
    g.lineTo(W, H); g.fill();
    if (hill.trees) for (let x = 0; x < W; x += 3 + next() * 9) { const s = (3 + next() * 7) * (H / 1024) * hill.trees, y = top(x) + 2; g.beginPath(); g.moveTo(x - s * 0.45, y); g.lineTo(x, y - s * 2.1); g.lineTo(x + s * 0.45, y); g.fill(); }
    if (hill.mist) { const m = g.createLinearGradient(0, at - tall * 0.5, 0, at + tall * 0.9), k = hill.mist; m.addColorStop(0, `${k}00`); m.addColorStop(1, k); g.fillStyle = m; g.fillRect(0, at - tall * 0.5, W, H - at + tall); }
  });
  return brush ? paintOver(c, { angle: (x, y) => (y > 0.5 ? 0.1 : 0.25 + Math.sin(x * 19) * 0.5), wrap: true, ...brush }) : c;
}

/**
 * Hang a backdrop around the scene. `span` is how many degrees of height the picture covers: about 1.5 times the
 * camera's field of view keeps strokes and clouds in proportion. The picture repeats sideways, and `turn` (radians)
 * moves the sun into view.
 */
export function skyDome(source, { radius = 80, turn = 0, span = 60 } = {}) {
  const map = asTexture(source), across = Math.max(1, Math.round(360 / (span * source.width / source.height)));
  map.wrapS = RepeatWrapping; map.repeat.set(across, 180 / span); map.offset.y = 0.5 - 90 / span;
  const dome = new Mesh(new SphereGeometry(radius, 64, 32), new MeshBasicMaterial({ map, side: BackSide, fog: false, depthWrite: false, toneMapped: false }));
  dome.rotation.y = turn; dome.scale.x = -1; dome.renderOrder = -1000; dome.frustumCulled = false;
  dome.userData = { style: { skip: true }, effect: true };
  dome.onBeforeRender = (_r, _s, camera) => { dome.position.setFromMatrixPosition(camera.matrixWorld); dome.updateMatrixWorld(); dome.modelViewMatrix.multiplyMatrices(camera.matrixWorldInverse, dome.matrixWorld); };
  return dome;
}

/** Cells per tile: how many marks fit side by side in one repeat. */
export const TILE = { dots: 16, hatch: 32, cross: 32, stipple: 24, strokes: 10, wash: 6 };

/**
 * The marks. Each is a grey tile that says how dark a place must be before it gets ink: black dots of the tile
 * appear first, white ones last. 'strokes' and 'wash' hold shades of paint instead. To invent a mark, draw a
 * tile like this yourself (stars, crosses, letters) and pass it as { kind: 'custom', tile: canvas, cells: 8 }.
 */
export function markCanvas(kind, px = 512, seed = 11) {
  const c = canvas(px), g = c.getContext('2d', { willReadFrequently: true }), n = TILE[kind], unit = px / n, next = random(seed);
  if (kind === 'strokes') {
    g.fillStyle = '#808080'; g.fillRect(0, 0, px, px);
    const tips = [0, 1, 2, 3, 4].map((i) => brushTip(random(seed + i), 128, 34)), ink = canvas(128, 34), t = ink.getContext('2d');
    for (let i = 0; i < n * n * 5; i++) {
      const x = next() * px, y = next() * px, v = Math.round(255 * (0.12 + next() * 0.76)), long = unit * (2.6 + next() * 1.8), wide = unit * (0.85 + next() * 0.5), a = (next() - 0.5) * 0.7;
      t.globalCompositeOperation = 'copy'; t.drawImage(tips[(next() * 5) | 0], 0, 0);
      t.globalCompositeOperation = 'source-in'; t.fillStyle = `rgb(${v},${v},${v})`; t.fillRect(0, 0, 128, 34);
      for (const X of [-px, 0, px]) for (const Y of [-px, 0, px]) {
        if (x + X < -long || x + X > px + long || y + Y < -long || y + Y > px + long) continue;
        g.save(); g.translate(x + X, y + Y); g.rotate(a); g.drawImage(ink, -long / 2, -wide / 2, long, wide); g.restore();
      }
    }
    return c;
  }
  const image = g.createImageData(px, px), put = (x, y, v) => { const i = (y * px + x) * 4, b = Math.max(0, Math.min(255, v * 255)); image.data[i] = image.data[i + 1] = image.data[i + 2] = b; image.data[i + 3] = 255; };
  if (kind === 'dots') for (let y = 0; y < px; y++) for (let x = 0; x < px; x++) put(x, y, Math.hypot(x / unit % 1 - 0.5, y / unit % 1 - 0.5) / 0.72);
  else if (kind === 'wash') {
    const a = tileNoise(6, seed), b = tileNoise(24, seed + 1), d = tileNoise(96, seed + 2), e = tileNoise(12, seed + 3);
    for (let y = 0; y < px; y++) for (let x = 0; x < px; x++) {
      const u = x / px, v = y / px, w = (e(u * 12, v * 12) - 0.5) * 0.16, U = u + w, V = v + (e(v * 12 + 5, u * 12) - 0.5) * 0.16;
      const pool = a((U + 1) * 6, (V + 1) * 6) * 0.58 + b((U + 1) * 24, (V + 1) * 24) * 0.27 + d(u * 96, v * 96) * 0.15;
      put(x, y, 0.5 + (pool - 0.5) * 1.7);
    }
  } else if (kind === 'stipple') {
    const spots = Array.from({ length: n * n }, (_, i) => [(i % n) + next(), Math.floor(i / n) + next(), next(), 0.2 + next() * 0.16]), grid = Array.from({ length: n * n }, () => []);
    for (const s of spots) grid[(Math.floor(s[1]) % n) * n + (Math.floor(s[0]) % n)].push(s);
    for (let y = 0; y < px; y++) for (let x = 0; x < px; x++) {
      const X = x / unit, Y = y / unit; let v = 1;
      for (let j = -1; j <= 1; j++) for (let i = -1; i <= 1; i++) for (const [sx, sy, order, r] of grid[((Math.floor(Y) + j + n) % n) * n + ((Math.floor(X) + i + n) % n)]) {
        const dx = Math.abs(X - sx), dy = Math.abs(Y - sy), far = Math.hypot(Math.min(dx, n - dx), Math.min(dy, n - dy));
        v = Math.min(v, order * 0.94 + 0.03 + Math.max(0, far - r) * 7);
      }
      put(x, y, v);
    }
  } else { // hatch, cross: no hand draws a perfectly straight line, and every stroke starts, ends and presses differently
    const sway = tileNoise(4, seed), shiver = tileNoise(16, seed + 1), rows = Array.from({ length: n }, () => ({ cut: next(), parts: 1 + Math.floor(next() * 2.4), press: [next(), next(), next(), next()] }));
    for (let y = 0; y < px; y++) for (let x = 0; x < px; x++) {
      const Y = y / unit + (sway(x / px * 4, y / px * 4) - 0.5) * 1.8 + (shiver(x / px * 16, y / px * 16) - 0.5) * 0.35 + n, row = rows[Math.floor(Y) % n], along = (x / px + row.cut) % 1 * row.parts, t = along % 1;
      const ends = Math.min(1, t / 0.05) * Math.min(1, (1 - t) / 0.22), press = 0.62 + 0.38 * row.press[Math.floor(along)];
      put(x, y, Math.abs(Y % 1 - 0.5) / (0.47 * press * (0.35 + 0.65 * ends)));
    }
  }
  g.putImageData(image, 0, 0);
  return c;
}
