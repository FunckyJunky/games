/**
 * recipe.js - what a style is made of. Plain data, shared by both engines (webgl.js and webgpu.js).
 *
 * A recipe only lists what differs from the defaults below, so a short one is fine:
 *   { name: 'Cut paper', light: { tones: [{ multiply: '#8d86b8' }, { at: 0.35 }] }, surface: { kind: 'paper' } }
 *
 * Sizes are in CSS pixels, angles in degrees, colours in '#rrggbb'. Everything else is 0..1 unless noted.
 * Lengths inside the scene (colour.distance, surface.relief.size) are counted in "reaches": 1 is the distance from
 * the camera to the middle of the scene when the style starts. So recipes fit a teacup as well as a town.
 */
import { Box3, Vector3 } from 'three';

export const DEFAULTS = {
  name: 'Untitled',

  // 1. LIGHT - how brightness is simplified. Tones run from darkest to lightest; `at` is the light level (0..1)
  // where a tone begins. Each tone is the object's own colour x `multiply`, moved towards `replace` by `amount`.
  light: {
    tones: [{ multiply: '#7f7aa8' }, { at: 0.12 }],
    soft: 0.03,        // width of the step between tones: 0.01 cut with a knife, 0.3 airbrushed
    ragged: 0,         // breaks up the step like a dry brush
    raggedSize: 26,
    fill: 0,           // form inside the shade: what faces up stays a little lighter. 0.2 to 0.35 when much of the picture is in shadow
    own: 0,            // with tones that `replace`: how far dark things (eyes, tyres, hair) stay dark
    stain: 0.3,        // how much coloured lamps tint what they light
    exposure: 1,       // raise it if too much of the scene falls into the darkest tone
    highlight: null,   // { color: '#ffffff', size: 0.5, amount: 1 }  shiny materials only (roughness below 0.75)
    rim: null,         // { color: '#ffffff', width: 0.35, amount: 0.6 }  an edge of light
  },

  // 2. COLOUR
  colour: {
    saturation: 1, contrast: 1,
    lift: 0,           // thins dark colours, as if painted transparently on white: 0.3 to 0.6 for watercolour and pastel
    repaint: null,     // { '#oldcolour or mesh or material name': '#newcolour' }
    keep: [],          // names or colours that stay themselves and are only shaded: a brand colour, or the one accent in an ink drawing
    palette: null,     // ['#..', ...] up to 16: the only colours allowed in the finished picture
    background: null,  // '#hex', or ['#top', ..., '#bottom']. Null leaves it alone. Ignored on a see-through canvas over a page
    distance: null,    // { color: '#f2ecdc', from: 1.2, to: 4, steps: 0, amount: 1 }  far things fade, in reaches
  },

  // 3. LINES - null for none
  lines: null,
  // 4. MARKS - a list, drawn in order
  marks: [],

  // 5. SURFACE - what the picture is made on or of
  surface: {
    kind: 'none',      // 'paper' | 'canvas' | 'none'
    amount: 0.5, color: '#ffffff', size: 1,
    bleed: 0,          // pixels that colour wanders over the edge, as in watercolour
    edge: 0,           // darker rim where a patch of colour ends, as in watercolour
    relief: null,      // { amount: 0.4, size: 0.03 } dents pressed into every object (clay). Size in reaches
  },

  // 6. SHAPE - a note for you: what to do with shapes.js before createStyle(). The engine ignores it.
  shape: null,

  // 7. PRINT AND LENS
  print: {
    paint: 0,          // 2..8: smears detail into flat dabs of paint
    inks: null,        // ['#00aeef', '#ec008c', '#ffe600', '#1b1420']: rebuild the picture from 1 to 4 inks on `paper`
    paper: '#ffffff',
    screen: null,      // { kind: 'dots' | 'lines' | 'grain', size: 6, angle: 15, amount: 1 }  how the inks are laid down
    shift: 0,          // pixels the ink plates are out of line. Without inks: how far the colours slip from their outlines
    wear: 0,           // small gaps where the ink did not take
    glow: null,        // { amount: 0.6, size: 24, from: 0.7 }  light spilling from bright places: lamps, neon, glass
    frame: null,       // { color: '#f4ead6', width: 18, ragged: 60 }  bare paper around the picture; ragged like a brush running out
    pixel: 0,          // 2..8: size of one fat pixel
    jitter: false,     // with pixel: corners snap to the grid, like early consoles
    dither: 0,         // with a palette: mixes neighbouring colours in a checkered pattern
    vignette: 0, grain: 0,
  },

  // 8. MOVEMENT - motion.js has stepped animation and ghosts
  movement: {
    boil: 0,           // redraws per second of lines and ragged edges: 0 still, 4 to 8 lively
  },
};

export const LINE_DEFAULTS = {
  color: '#1b1620',    // null: a darker version of the colour underneath
  width: 1.6,
  vary: 0.4,           // thick and thin, like pressure on a brush
  varySize: 40,
  dry: 0,              // gaps where the brush ran out of ink
  wobble: 0,           // pixels the line strays from the true edge
  wobbleSize: 70,
  repeat: 1,           // 2 or 3: drawn over again, slightly off, like a sketch
  outline: 1, depth: 1, crease: 0.6, // strength of: object borders, overlaps inside one object, folds
  creaseAngle: 35,     // folds sharper than this get a line
  amount: 1,
};

export const MARK_DEFAULTS = {
  kind: 'hatch',       // 'dots' | 'hatch' | 'cross' | 'stipple' | 'strokes' | 'wash' | 'custom'
  tile: null, cells: null, // for 'custom': a canvas that repeats, and how many marks fit across it (see markCanvas in painter.js)
  on: 'shade',         // 'shade' | 'light' | 'all'
  size: 7,             // pixels between marks. They stay this size at any distance and still stick to the object
  angle: 40,
  density: 0.5,        // for on: 'all'
  reach: 0.55,         // how far marks spread from the darkest (or lightest) part
  own: 0,              // with on: 'shade', how far naturally dark objects get marks too. Use it when marks carry all the tone
  color: null,         // null: a darker (on light: lighter) version of the colour underneath
  amount: 1,
  anchor: 'surface',   // 'surface' sticks to objects, 'page' stays put like dots on printed paper
};

const isObject = (v) => v && typeof v === 'object' && !Array.isArray(v);
function merge(base, over, path) {
  const out = { ...base };
  for (const [k, v] of Object.entries(over ?? {})) {
    if (!(k in base)) { console.warn(`stylized-3d: "${path}${k}" is not a recipe setting, so it does nothing.`); continue; }
    out[k] = isObject(base[k]) && isObject(v) ? merge(base[k], v, `${path}${k}.`) : v;
  }
  return out;
}

/** Fill in the defaults and catch mistakes that would otherwise fail silently. */
export function readRecipe(recipe = {}) {
  const r = merge(DEFAULTS, recipe, '');
  r.lines = r.lines && merge(LINE_DEFAULTS, r.lines, 'lines.');
  r.marks = (r.marks ?? []).map((m) => merge(MARK_DEFAULTS, m, 'marks.'));
  const tones = r.light.tones.map((t, i) => ({ at: i ? 0.5 : 0, multiply: '#ffffff', replace: '#000000', amount: 0, ...t }));
  if (tones.length > 5) throw new Error('stylized-3d: at most five tones.');
  tones.forEach((t, i) => { if (i && t.at <= tones[i - 1].at) throw new Error(`stylized-3d: tone ${i + 1} has to start above tone ${i}. "at" goes from dark to light.`); });
  r.light.tones = tones;
  if (r.colour.palette && r.colour.palette.length > 16) throw new Error('stylized-3d: at most 16 palette colours.');
  if (r.print.inks) {
    const bright = (hex) => rgb(hex).reduce((s, v) => s + v, 0);
    if (r.print.inks.length > 4) throw new Error('stylized-3d: at most four inks.');
    if (r.print.inks.length > 1 && r.print.inks.some((k) => bright(k) >= bright(r.print.paper))) throw new Error('stylized-3d: ink can only darken paper, so every ink has to be darker than print.paper. For light on dark use one ink, or no inks and a dark background with light lines and marks.');
  }
  if (r.print.screen) r.print.screen = { kind: 'dots', size: 6, angle: 15, amount: 1, ...r.print.screen };
  if (r.colour.distance) r.colour.distance = { color: '#ffffff', from: 1.2, to: 4, steps: 0, amount: 1, ...r.colour.distance };
  if (r.light.highlight) r.light.highlight = { color: '#ffffff', size: 0.5, amount: 1, ...r.light.highlight };
  if (r.light.rim) r.light.rim = { color: '#ffffff', width: 0.35, amount: 0.6, ...r.light.rim };
  if (r.print.glow) r.print.glow = { amount: 0.6, size: 24, from: 0.7, ...r.print.glow };
  if (r.print.frame) r.print.frame = { color: '#f4ead6', width: 18, ragged: 60, ...r.print.frame };
  if (r.surface.relief) r.surface.relief = { amount: 0.4, size: 0.03, ...r.surface.relief };
  return r;
}

/** For slower machines and phones: the same look with fewer steps. */
export function lighten(r) { r.print.paint = 0; if (r.lines) r.lines.repeat = 1; return r; }
/**
 * Watches the frame rate and says when to save work, in four steps: 1 leaves out extra sharpness, 2 the refinements
 * nobody misses, 3 draws at 80% size, 4 at 66%, and only if it would otherwise stay below 40 frames a second. Dots and
 * thin lines suffer from the last two, so they come last. A machine that is far behind skips a step. Only steady drawing
 * counts, twice in a row: pages that draw on demand, background tabs and hiccups are ignored. It never goes back up,
 * so nothing flutters.
 */
export function pace(change) {
  let last = 0, sum = 0, n = 0, level = 0, wait = 25, slow = 0;
  return () => {
    const now = performance.now(), gap = now - last; last = now;
    if (gap > 150 || level > 3) { sum = n = 0; return; }
    if (wait-- > 0) return;
    sum += gap;
    if (++n < 20) return;
    const usual = sum / n; sum = n = 0;
    slow = usual > (level > 2 ? 25 : 18.8) ? slow + 1 : 0;
    if (slow > 1) { slow = 0; wait = 12; level = Math.min(usual > 27 && level < 2 ? level + 2 : level + 1, 4); change(level); }
  };
}
export function pickQuality() { return globalThis.gloQuality || matchMedia('(pointer: coarse)').matches || (navigator.hardwareConcurrency ?? 8) <= 4 ? 'low' : 'high'; }

export const rgb = (hex) => [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16) / 255);
export const linear = (hex) => rgb(hex).map((v) => (v <= 0.04045 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4));

/**
 * How much of each ink reproduces a colour. Inks on paper multiply, so in logarithms they add up, and the
 * amounts are a small least-squares problem. Returns one row per ink: amount = dot(row, -log(colour / paper)).
 * A single ink simply follows darkness. A fourth ink is black and takes over what the other three share.
 */
export function separateInks(inks, paper) {
  const p = rgb(paper), solve = inks.slice(0, 3);
  if (solve.length === 1) return [[0, 0, 0]];
  const A = solve.map((ink) => rgb(ink).map((v, i) => -Math.log(Math.max(0.02, Math.min(1, v / Math.max(p[i], 0.02))))));
  const n = A.length, dot = (a, b) => a.reduce((s, v, i) => s + v * b[i], 0);
  const M = A.map((a, i) => [...A.map((b, j) => dot(a, b) + (i === j ? 1e-3 : 0)), ...A.map((_, j) => +(i === j))]);
  for (let i = 0; i < n; i++) { // Gauss-Jordan
    const d = M[i][i];
    M[i] = M[i].map((v) => v / d);
    for (let k = 0; k < n; k++) if (k !== i) { const f = M[k][i]; M[k] = M[k].map((v, c) => v - f * M[i][c]); }
  }
  return M.map((row) => [0, 1, 2].map((c) => row.slice(n).reduce((s, v, j) => s + v * A[j][c], 0)));
}

/** Each plate slips in its own direction; the last and darkest one stays, because it carries the drawing. */
export function plateOffsets(count, shift) {
  return Array.from({ length: count }, (_, i) => (i === count - 1 && count > 1 ? [0, 0] : [Math.cos(i * 2.4 + 2.6) * shift, Math.sin(i * 2.4 + 2.6) * shift]));
}

/** The tone of an evenly lit surface, for things that need no light. Brighter tones are for pools of lamplight. */
export const plainTone = (tones) => tones.filter((t) => t.at <= 0.6).at(-1);
/** How bright a tone is, for things that keep their own colour. */
export const toneLevel = (t) => { const c = linear(t.replace), m = linear(t.multiply), luma = (v) => 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2]; return luma(m) * (1 - t.amount) + luma(c) * t.amount; };

/** The middle of the scene, half its size, and how far the camera is from it. Skies and endless grounds do not count. */
export function measure(scene, camera) {
  scene.updateMatrixWorld(true); camera.updateMatrixWorld();
  const boxes = [], size = new Vector3(), box = new Box3(), small = new Box3();
  scene.traverseVisible((o) => {
    if (!o.isMesh || o.userData.effect || o.userData.style?.skip || !o.geometry?.attributes?.position) return;
    const b = new Box3().setFromObject(o); if (!b.isEmpty()) boxes.push({ o, b, span: b.getSize(size).length() });
  });
  const spans = boxes.map((x) => x.span).sort((a, b) => a - b), usual = spans[Math.floor(spans.length * 0.75)] ?? 1;
  const real = boxes.filter((x) => x.span < usual * 25);
  for (const x of real) box.union(x.b);
  const wide = Math.max(...(box.isEmpty() ? [1] : box.getSize(size).toArray())) || 1;
  for (const x of real) { x.huge = real.length >= 4 && Math.max(...x.b.getSize(size).toArray()) > wide * 0.55; if (!x.huge) small.union(x.b); }
  if (small.isEmpty()) small.copy(box.isEmpty() ? new Box3(new Vector3(-1, -1, -1), new Vector3(1, 1, 1)) : box);
  const centre = small.getCenter(new Vector3()), eye = new Vector3().setFromMatrixPosition(camera.matrixWorld);
  return { boxes: real, centre, radius: small.getSize(size).length() / 2, reach: Math.max(1e-3, centre.distanceTo(eye)), inside: box.containsPoint(eye) };
}

/** The strongest light decides where form comes from. Returns its direction or position, and its level at `centre`. */
export function findKeyLight(scene, centre) {
  let best = null;
  scene.traverseVisible((o) => {
    if (!o.isDirectionalLight && !o.isSpotLight && !o.isPointLight) return;
    const e = o.matrixWorld.elements, at = [e[12], e[13], e[14]];
    const far = Math.hypot(at[0] - centre.x, at[1] - centre.y, at[2] - centre.z);
    const c = o.color, luma = 0.2126 * c.r + 0.7152 * c.g + 0.0722 * c.b;
    const level = o.intensity * luma / (o.isDirectionalLight ? 1 : Math.max(0.05, far) ** (o.decay ?? 2));
    const score = level * (o.castShadow ? 2 : 1) * (o.userData.key ? 1000 : 1);
    if (!best || score > best.score) best = { light: o, level, score };
  });
  return best;
}

/** Which objects take part. `object.userData.style = { skip, lines, group, marks, shadow }` overrides the guesses. */
export function sortObject(o) {
  const own = o.userData.style ?? {};
  const mats = [o.material].flat().filter(Boolean);
  const solid = o.isMesh && mats.some((m) => !m.transparent || m.alphaTest > 0 || m.opacity > 0.9) && mats.every((m) => m.depthWrite !== false);
  const sky = mats.length > 0 && mats.every((m) => m.side === 1 && !m.isMeshStandardMaterial);
  // Things without lines still cover the lines behind them, so they take part as `solid`.
  const cut = mats.some((m) => m.alphaTest > 0 || (m.transparent && (m.map || m.alphaMap)));
  return { skip: !!own.skip, cut, solid: own.lines ?? (solid && !sky && !own.skip) ? true : solid && !sky, lines: own.lines ?? (solid && !sky && !own.skip), group: own.group ?? null };
}
export const MUTE = 1 / 255; // the number of everything that hides lines but has none itself
export function lineId(o, { lines, group }) {
  if (!lines) return MUTE;
  let n = o.id;
  if (group !== null) { n = 7; for (const ch of String(group)) n = (n * 31 + ch.charCodeAt(0)) % 65521; }
  return ((n * 47) % 251 + 3) / 255; // neighbours in the scene graph land far apart
}

/** Repaint by name or colour, and remember how to undo it. */
export function repaint(material, meshName, table) {
  if (!table || !material.color) return null;
  const hex = `#${material.color.getHexString()}`;
  const next = table[material.name] ?? table[meshName] ?? table[hex] ?? table[hex.toUpperCase()];
  if (!next) return null;
  const was = material.color.clone();
  material.color.set(next);
  return () => material.color.copy(was);
}
export const kept = (material, meshName, keep) => keep.some((k) => k === material.name || k === meshName || (material.color && k.toLowerCase() === `#${material.color.getHexString()}`));
