/**
 * webgpu.js - the style engine for WebGPURenderer (three r188 and later; falls back to WebGL 2 by itself).
 * Same recipes, same calls and the same order of work as webgl.js:
 *
 *   await renderer.init();
 *   const style = createStyle({ renderer, scene, camera, recipe });
 *   renderer.setAnimationLoop(() => style.render());          // replaces renderer.render(scene, camera)
 *   addEventListener('resize', () => { ...camera, renderer.setSize()...; style.resize(); });
 *   style.set(otherRecipe);  style.dispose();
 */
import {
  CanvasTexture, Color, DataTexture, DepthTexture, DirectionalLight, LightingModel, LinearFilter, LinearSRGBColorSpace, Matrix4,
  NearestFilter, NoBlending, NodeMaterial, NoToneMapping, QuadMesh, RenderTarget, RepeatWrapping, SRGBColorSpace, Vector2, Vector3, Vector4,
} from 'three/webgpu';
import {
  Fn, If, abs, attribute, clamp, cos, cross, dFdx, dFdy, diffuseColor, dot, emissive, exp2, float, floor, fract, fwidth, getViewPosition, length, log, log2, max, min, mix, mod, modelScale, mrt,
  normalGeometry, normalLocal, normalView, normalize, positionGeometry, positionLocal, positionView, positionViewDirection, pow, screenUV, select, sign, smoothstep, sqrt, step, texture, uniform, userData, vec2, vec3, vec4,
} from 'three/tsl';
import { findKeyLight, kept, lighten, lineId, linear, measure, pace, plainTone, plateOffsets, readRecipe, repaint, rgb, separateInks, sortObject, toneLevel } from './recipe.js';
import { gradientCanvas, markCanvas, noiseData, paperCanvas, TILE } from './painter.js';

const LINE_LAYER = 30;
const rad = (deg) => deg * Math.PI / 180;
const LUMA = vec3(0.2126, 0.7152, 0.0722), EYE = vec3(0.299, 0.587, 0.114);
const flat = (hex) => vec3(...linear(hex));
const spin = (p, deg, k = 1) => { const c = Math.cos(rad(deg)) * k, s = Math.sin(rad(deg)) * k; return vec2(p.x.mul(c).add(p.y.mul(s)), p.y.mul(c).sub(p.x.mul(s))); };

const hash2 = Fn(([p]) => { const q = fract(p.xyx.mul(0.1031)).toVar(); q.addAssign(dot(q, q.yzx.add(33.33))); return fract(q.x.add(q.y).mul(q.z)); });
const noise2 = Fn(([p]) => {
  const i = floor(p).toVar(), f = fract(p).toVar(), u = f.mul(f).mul(f.mul(-2).add(3)).toVar();
  return mix(mix(hash2(i), hash2(i.add(vec2(1, 0))), u.x), mix(hash2(i.add(vec2(0, 1))), hash2(i.add(vec2(1, 1))), u.x), u.y);
});
const noiseMap = new DataTexture(noiseData(), 256, 256); noiseMap.wrapS = noiseMap.wrapT = RepeatWrapping; noiseMap.minFilter = noiseMap.magFilter = LinearFilter; noiseMap.needsUpdate = true;
const noise3 = Fn(([p]) => { // one lookup in place of eight hashes
  const i = floor(p).toVar(), f = fract(p).toVar(), u = f.mul(f).mul(f.mul(-2).add(3)).toVar();
  const v = texture(noiseMap, mod(i.xy.add(vec2(37, 239).mul(i.z)), 256).add(u.xy).add(0.5).div(256)).level(0).rg;
  return mix(v.x, v.y, u.z);
});
// A pattern stuck to a surface would shrink with distance; one stuck to the screen would slide over the surface.
// This picks the power-of-two scale nearest to the wanted pixel size and fades between two of them.
// Both have to read the same pattern, or a seam shows where one scale hands over to the next.
const level = Fn(([units, size]) => { const l = log2(max(units.mul(size), 1e-7)).toVar(); return vec2(exp2(floor(l)), smoothstep(0.15, 0.85, fract(l))); });
const stick = Fn(([p, units, size]) => { const l = level(units, size).toVar(); return mix(noise3(p.div(l.x)), noise3(p.div(l.x.mul(2))), l.y); });

// ---------------------------------------------------------------- surfaces

const KINDS = ['dots', 'hatch', 'cross', 'stipple', 'strokes', 'wash', 'custom'];
const ink = (tile, dark, soft) => smoothstep(tile.sub(soft), tile.add(soft), dark).mul(smoothstep(0, 0.04, dark));

/** Adds up plain light on a white surface, so that brightness can be simplified before colour comes in. */
class PlainLight extends LightingModel {
  isRequired() { return true; }
  direct({ lightDirection, lightColor, reflectedLight }) { reflectedLight.directDiffuse.addAssign(clamp(dot(normalView, lightDirection), 0, 1).mul(lightColor)); }
  indirect() {}
  finish(builder) { builder.context.outgoingLight.assign(builder.context.reflectedLight.directDiffuse); }
}

function drawMark(m, i, k) {
  const { c, base, light, units, rest, gx, gy, w, seed, tiles, page, U } = k;
  if (!KINDS.includes(m.kind)) throw new Error(`stylized-3d: marks[${i}].kind is "${m.kind}". Use ${KINDS.join(', ')}.`);
  const where = {
    shade: () => float(1).sub(float(1).sub(smoothstep(0, m.reach, light).oneMinus()).mul(float(1).sub(float(1).sub(pow(dot(base, LUMA), 0.45)).mul(m.own)))),
    light: () => smoothstep(1 - m.reach, 1, light), all: () => float(m.density),
  }[m.on];
  if (!where) throw new Error(`stylized-3d: marks[${i}].on is "${m.on}". Use shade, light or all.`);
  const paint = m.kind === 'strokes' || m.kind === 'wash', size = m.kind === 'wash' ? m.size * 1.6 : m.size, cells = m.cells ?? TILE[m.kind], soft = float(Math.min(0.3, (m.kind === 'dots' ? 1 : 1.2) / size)).div(max(U.dpr, 0.8));
  const covered = (v) => (m.kind === 'dots' ? mix(sqrt(v).mul(0.783), 1, smoothstep(0.7, 1, v)) : v); // half dark means half covered by dots
  const d = clamp(where(), 0, 1).toVar(), l = level(units, size).toVar(), p = rest.add(seed).toVar();
  // The derivatives are passed in, because the scale jumps by two between levels and the tile would blur along every jump.
  const tile = (scale, deg) => {
    const side = (axes) => { const t = (v) => spin(v[axes], deg, 1 / cells).div(scale); return texture(tiles[i], t(p)).grad(t(gx), t(gy)).r; };
    return side('zy').mul(w.x).add(side('xz').mul(w.y)).add(side('xy').mul(w.z));
  };
  const read = (deg) => {
    if (m.anchor === 'page') return texture(tiles[i], spin(page, deg, 1 / (size * cells))).r;
    const a = tile(l.x, deg).toVar(), b = tile(l.x.mul(2), deg).toVar();
    return m.kind === 'strokes' ? mix(a, b, smoothstep(a.sub(0.04), a.add(0.04), l.y.mul(1.1).sub(0.05))) : mix(a, b, l.y); // dab by dab, so dabs stay crisp
  };
  const v = read(m.angle).toVar();
  if (paint && m.color === null) { // paint gets lighter as well as darker
    const t = v.sub(0.5).mul(2 * m.amount).mul(m.on === 'all' ? 1 : d).toVar();
    c.assign(select(t.lessThan(0), mix(c, c.mul(mix(vec3(0.42), c, 0.6)), t.negate()), mix(c, sqrt(max(c, 0)), t.mul(0.42))));
    return;
  }
  const cover = paint ? smoothstep(0.42, 0.6, v.add(d.sub(0.5).mul(0.8))) : m.kind === 'cross' ? max(ink(v, min(1, d.mul(1.35)), soft), ink(read(m.angle + 68), d.mul(2).sub(1), soft)) : ink(v, covered(d), soft);
  c.assign(mix(c, m.color ? flat(m.color) : m.on === 'light' ? mix(c, vec3(1), 0.6) : c.mul(c).mul(0.35), cover.mul(m.amount)));
}

const surface = (r, lit, own, U, tiles, object) => Fn(() => {
  const { light: L, colour } = r, still = !(object.isSkinnedMesh || object.morphTargetInfluences);
  const rest = (still ? positionLocal : positionGeometry).mul(modelScale).toVertexStage().toVar(), facing = (still ? normalLocal : normalGeometry).toVertexStage();
  const seed = vec3(U.seed.mul(17.13), U.seed.mul(5.71), U.seed.mul(11.37)), units = U.units.mul(select(U.ortho.greaterThan(0.5), float(1), max(positionView.z.negate(), 1e-4))).toVar();
  const gx = dFdx(rest).toVar(), gy = dFdy(rest).toVar(), lamp = lit.sub(emissive).div(U.key).max(0).toVar();
  const light = clamp(dot(lamp, LUMA).mul(L.exposure), 0, 1).toVar();
  if (L.fill) light.assign(max(light, dot(normalView, U.up).mul(0.5).add(0.5).mul(L.fill)));
  const edge = light.toVar(), change = fwidth(light).toVar();
  // The noise is limited by how fast the light changes, or flat walls near a tone's threshold would come out in blotches.
  if (L.ragged) edge.addAssign(stick(rest.add(seed), units, L.raggedSize).mul(0.65).add(stick(rest.add(seed).add(5), units, L.raggedSize * 0.3).mul(0.35)).sub(0.5).mul(L.ragged * 0.7).mul(min(1, change.mul(U.dpr).mul(L.raggedSize * 0.9))));
  const base = diffuseColor.rgb.toVar(), glow = emissive.div(max(1, max(emissive.r, max(emissive.g, emissive.b)))).toVar();
  if (colour.saturation !== 1) { base.assign(mix(vec3(dot(base, LUMA)), base, colour.saturation).max(0)); glow.assign(mix(vec3(dot(glow, LUMA)), glow, colour.saturation).max(0)); }
  if (colour.lift) { const top = max(base.r, max(base.g, base.b)); base.assign(mix(base, vec3(1), smoothstep(0, 0.05, top).mul(sqrt(top).mul(-0.6).add(1)).mul(colour.lift))); }
  const tone = (t, i) => (own.keep ? diffuseColor.rgb.mul(toneLevel(t)) : own.tones ? flat(own.tones[Math.min(i, own.tones.length - 1)]) : mix(base.mul(flat(t.multiply)), L.own ? flat(t.replace).mul(mix(1, smoothstep(0, 0.18, dot(base, LUMA)), L.own)) : flat(t.replace), t.amount));
  const aa = min(fwidth(edge), 0.25).mul(0.5).toVar(), c = tone(L.tones[0], 0).toVar();
  L.tones.slice(1).forEach((t, i) => c.assign(mix(c, tone(t, i + 1), smoothstep(aa.negate().add(t.at - L.soft / 2), aa.add(t.at + L.soft / 2), edge))));
  c.mulAssign(mix(vec3(1), lamp.div(max(max(lamp.r, max(lamp.g, lamp.b)), 1e-4)), smoothstep(0, 0.25, light).mul(L.stain)));
  if (r.marks.length && own.marks) {
    const n = pow(abs(select(dot(facing, facing).lessThan(1e-6), normalize(cross(gx, gy).add(1e-9)), normalize(facing.add(1e-7)))), vec3(6)).toVar();
    const w = n.div(n.x.add(n.y).add(n.z)).toVar(), page = screenUV.mul(U.size).div(U.dpr);
    r.marks.forEach((m, i) => drawMark(m, i, { c, base, light, units, rest, gx, gy, w, seed, tiles, page, U }));
  }
  if (L.highlight && own.shine > 0) {
    const toLamp = normalize(U.lamp.xyz.sub(positionView.mul(U.lamp.w))), h = pow(max(dot(normalView, normalize(toLamp.add(positionViewDirection))), 0), 400 + (6 - 400) * Math.sqrt(L.highlight.size * own.shine)).toVar(), ha = fwidth(h).add(0.01).toVar();
    c.assign(mix(c, flat(L.highlight.color), smoothstep(ha.negate().add(0.55), ha.add(0.55), h).mul(smoothstep(0.02, 0.12, light)).mul(L.highlight.amount)));
  }
  if (L.rim) {
    const rim = float(1).sub(abs(dot(normalView, positionViewDirection))).toVar(), ra = fwidth(rim).add(L.soft / 2).toVar();
    c.assign(mix(c, flat(L.rim.color), smoothstep(ra.negate().add(1 - L.rim.width), ra.add(1 - L.rim.width), rim).mul(L.rim.amount).mul(mix(0.25, 1, light))));
  }
  return c.add(glow);
})();

/** Windows, screens and signs that glow by themselves: no light to simplify, but the same colours. */
function dressUnlit(material, r, key) {
  const names = ['setupLighting', 'customProgramCacheKey'], before = names.map((k) => [k, Object.hasOwn(material, k), material[k]]), full = `${key}|unlit|${material.customProgramCacheKey()}`;
  const top = plainTone(r.light.tones), { saturation, lift } = r.colour;
  material.customProgramCacheKey = () => full;
  material.setupLighting = () => Fn(() => {
    const own = diffuseColor.rgb, base = mix(vec3(dot(own, LUMA)), own, saturation).max(0).toVar();
    base.assign(mix(base, vec3(1), float(1).sub(max(base.r, max(base.g, base.b))).mul(lift * 0.6)));
    return mix(base.mul(flat(top.multiply)), flat(top.replace), top.amount);
  })();
  material.needsUpdate = true;
  return () => { for (const [k, mine, value] of before) { if (mine) material[k] = value; else delete material[k]; } material.dispose(); };
}

/** Ground that shows nothing but shadows, common under products: give it the style's edge, and its dots or hatching. */
function dressShadow(material, r, U, tiles, key) {
  const names = ['setupLighting', 'customProgramCacheKey'], before = names.map((k) => [k, Object.hasOwn(material, k), material[k]]), was = material.opacity;
  const i = r.marks.findIndex((m) => m.on === 'shade' && m.kind !== 'strokes' && m.kind !== 'wash'), m = r.marks[i], s = Math.max(0.04, r.light.soft / 2);
  if (m) material.opacity = Math.max(was, 0.85); // dots are solid ink; it is their spacing that makes them light
  material.customProgramCacheKey = () => `${key}|shadow`;
  material.setupLighting = function (builder) {
    const plain = Object.getPrototypeOf(this).setupLighting.call(this, builder), strength = uniform(material.opacity);
    return Fn(() => {
      const c = plain.toVar(), a = smoothstep(0.5 - s, 0.5 + s, diffuseColor.a.div(strength)).toVar();
      if (m) {
        const t = texture(tiles[i], spin(screenUV.mul(U.size).div(U.dpr), m.angle, 1 / (m.size * (m.cells ?? TILE[m.kind])))).r, e = float(1.1 / m.size).div(max(U.dpr, 0.8)), at = float(m.kind === 'dots' ? 0.6 : 0.5);
        a.mulAssign(smoothstep(t.sub(e), t.add(e), at)); c.assign(flat(m.color ?? (r.lines && r.lines.color) ?? '#1b1620'));
      }
      diffuseColor.a.assign(a.mul(strength));
      return c;
    })();
  };
  material.needsUpdate = true;
  return () => { for (const [k, mine, value] of before) { if (mine) material[k] = value; else delete material[k]; } material.opacity = was; material.dispose(); };
}

/** Extend one lit material in place. Its node version is built from these properties. Returns a function that undoes it. */
function dress(material, r, U, tiles, key, keep, marks) {
  const names = ['setupLightingModel', 'setupLighting', 'customProgramCacheKey', ...(r.surface.relief ? ['normalNode'] : [])];
  const before = names.map((k) => [k, Object.hasOwn(material, k), material[k]]);
  const was = { transmission: material.transmission, transparent: material.transparent, opacity: material.opacity };
  if (material.transmission > 0) Object.assign(material, { transmission: 0, transparent: true, opacity: 0.35 }); // glass, as an illustrator would paint it
  const own = {
    keep, marks, tones: material.userData.tones ?? null,
    shine: material.userData.shine ?? (material.roughness === undefined ? (material.isMeshPhongMaterial ? 0.5 : 0) : Math.min(1, Math.max(0, (0.75 - material.roughness) / 0.55))),
  };
  const full = `${key}|${JSON.stringify(own)}|${material.customProgramCacheKey()}`;
  material.customProgramCacheKey = () => full;
  material.setupLightingModel = () => new PlainLight();
  material.setupLighting = function (builder) { return surface(r, Object.getPrototypeOf(this).setupLighting.call(this, builder).toVar(), own, U, tiles, builder.object); };
  if (r.surface.relief) {
    const { amount, size } = r.surface.relief;
    material.normalNode = Fn(() => {
      const p = positionLocal.mul(modelScale).toVertexStage(), h = noise3(p.div(U.reach.mul(size))).add(noise3(p.div(U.reach.mul(size * 1.7)).add(9))).mul(U.reach.mul(amount * size * 0.32)).toVar();
      const n = normalView.toVar(), sx = dFdx(positionView).toVar(), sy = dFdy(positionView).toVar(), r1 = cross(sy, n), r2 = cross(n, sx), det = dot(sx, r1).toVar();
      return normalize(abs(det).mul(n).sub(sign(det).mul(dFdx(h).mul(r1).add(dFdy(h).mul(r2)))));
    })();
  }
  material.needsUpdate = true;
  return () => {
    for (const [k, mine, value] of before) { if (mine) material[k] = value; else delete material[k]; }
    if (was.transmission > 0) Object.assign(material, was);
    material.dispose(); // frees its shaders; without this, going back to an earlier style would run it with stale values
  };
}

// ---------------------------------------------------------------- full-screen passes

function screenPass(build) {
  const m = new NodeMaterial(); m.fragmentNode = Fn(build)(); m.depthTest = m.depthWrite = false; m.blending = NoBlending; m.toneMapped = false;
  return new QuadMesh(m);
}
const ring = (k, by = 0) => vec2(Math.cos(k * 0.785398 + by), Math.sin(k * 0.785398 + by));

/** Flat dabs: of eight wedges around a pixel, the calmest one sets the colour, so edges stay and detail goes. */
const paintPass = (size, src, U) => screenPass(() => {
  const middle = src.sample(screenUV).toVar(), sum = vec4(0).toVar(), total = float(0).toVar(), px = U.dpr.div(U.size);
  for (let k = 0; k < 8; k++) {
    const mean = middle.toVar(), sq = middle.rgb.mul(middle.rgb).toVar();
    for (let j = 0; j < 5; j++) { const s = src.sample(screenUV.add(ring(k, (j % 2 - 0.5) * 0.42).mul((j + 1) / 5 * size).mul(px))).toVar(); mean.addAssign(s); sq.addAssign(s.rgb.mul(s.rgb)); }
    mean.divAssign(6);
    const spread = abs(sq.div(6).sub(mean.rgb.mul(mean.rgb))).toVar(), w = float(1).div(pow(spread.r.add(spread.g).add(spread.b), 2).add(1e-5)).toVar();
    sum.addAssign(mean.mul(w)); total.addAssign(w);
  }
  return sum.div(total);
});

const linePass = (r, src, ids, depth, U) => screenPass(() => {
  const L = r.lines, D = r.colour.distance, crisp = r.print.pixel > 0;
  const viewPos = (uv) => getViewPosition(uv, depth.sample(uv).r, U.unproject), unitsAt = (p) => U.units.mul(select(U.ortho.greaterThan(0.5), float(1), max(p.z.negate(), 1e-4)));
  const slip = L && r.print.shift && !r.print.inks ? vec2(-0.8, -0.6).mul(r.print.shift).mul(U.dpr).div(U.size) : vec2(0);
  const c = src.sample(screenUV.add(slip)).toVar(), p = viewPos(screenUV).toVar(), page = screenUV.mul(U.size).div(U.dpr).toVar(), solid = step(0.002, ids.sample(screenUV).a).toVar(), far = float(0).toVar();
  if (D) { far.assign(smoothstep(D.from, D.to, length(p).div(U.reach)).mul(solid)); if (D.steps) far.assign(floor(far.mul(D.steps).add(0.5)).div(D.steps)); far.mulAssign(D.amount); }
  const drawn = float(0).toVar();
  if (L) {
    const world = U.toWorld.mul(vec4(p, 1)).xyz.toVar(), units = unitsAt(p).toVar();
    const press = select(solid.greaterThan(0.5), stick(world.add(U.seed.mul(3)), units, L.varySize), noise2(page.div(L.varySize).add(U.seed.mul(3)))).toVar();
    const wide = max(0.3, press.sub(0.5).mul(2.4 * L.vary).add(1).mul(U.dpr).mul(L.width / 2)).toVar(), radius = max(1, wide).toVar(); // finer lines get fainter, or they would skip pixels
    for (let i = 0; i < Math.max(1, Math.round(L.repeat)); i++) {
      const sway = 2 * Math.max(L.wobble, i ? 2.5 : 0) * (i ? 1.6 : 1), at = page.div(L.wobbleSize), push = U.seed.mul(7);
      const uv = (sway ? screenUV.add(vec2(noise2(at.add(i * 13.7).add(push)), noise2(at.add(40 + i * 9.1).add(push))).sub(0.5).mul(sway).mul(U.dpr).div(U.size)) : screenUV).toVar();
      // On a flat surface, depth changes at a constant rate across the screen. So the middle of three points in a row
      // tells whether something overlaps, without working out any positions, and floors seen at a low angle stay clean.
      const map = U.size.mul(U.fine), spot = floor(uv.mul(map)).add(0.5).div(map).toVar(), here = ids.sample(spot).toVar(), n = here.rgb.mul(2).sub(1).toVar(), d = depth.sample(spot).r.toVar(), sum = float(0).toVar();
      const away = U.lens.y.div(d.mul(U.lens.z).add(U.lens.w).add(U.lens.x)).toVar(), lined = (v) => step(0.001, abs(v.sub(0.00392))).mul(step(0.003, v.add(here.a))); // things without lines hide them
      const pixels = U.dpr.div(U.units).div(radius.add(1)).mul(U.lens.z).mul(select(U.ortho.greaterThan(0.5), float(1).div(abs(U.lens.x)), abs(away.div(U.lens.y)))).toVar();
      for (let k = 0; k < 4; k++) {
        const o = floor(ring(k).mul(radius).mul(U.fine).add(0.5)).div(map).toVar(), one = ids.sample(spot.add(o)).toVar(), two = ids.sample(spot.sub(o)).toVar(), free = vec2(lined(one.a), lined(two.a)).toVar();
        const gap = abs(depth.sample(spot.add(o)).r.add(depth.sample(spot.sub(o)).r).sub(d.mul(2))).mul(pixels), overlap = smoothstep(6, 14, gap).mul(free.x).mul(free.y).mul(L.depth);
        const border = step(0.002, abs(vec2(one.a, two.a).sub(here.a))).toVar();
        const fold = smoothstep(Math.cos(rad(L.creaseAngle + 6)), Math.cos(rad(Math.max(2, L.creaseAngle - 6))), vec2(dot(n, one.rgb.mul(2).sub(1)), dot(n, two.rgb.mul(2).sub(1)))).oneMinus().mul(border.oneMinus());
        sum.addAssign(dot(max(border.mul(L.outline), max(vec2(overlap), fold.mul(L.crease))), free));
      }
      sum.mulAssign(step(0.001, abs(here.a.sub(0.00392))));
      drawn.assign(max(drawn, (crisp ? step(0.9, sum) : smoothstep(0.3, 2.6, sum)).mul(i ? 0.75 : 1)));
    }
    if (L.dry) {
      const bristle = select(solid.greaterThan(0.5), stick(world.add(31), units, 5), noise2(page.div(5)));
      drawn.mulAssign(float(1).sub(smoothstep(0.42, 0.62, bristle.mul(0.55).add(press.oneMinus().mul(0.45))).mul(L.dry)));
    }
    drawn.mulAssign(mix(0.35, 1, min(1, wide)).mul(far.mul(-0.85).add(1)).mul(L.amount));
  }
  if (D) c.rgb.assign(mix(c.rgb, flat(D.color).mul(c.a), far));
  if (L) { c.rgb.assign(mix(c.rgb, L.color ? flat(L.color) : c.rgb.mul(c.rgb).mul(0.3), drawn)); c.a.assign(max(c.a, drawn)); }
  return c;
});

/** Bright places, blurred at a quarter of the size: once sideways, once upwards. */
const glowPass = (G, src, first, U) => screenPass(() => {
  const sum = vec3(0).toVar(); let total = 0;
  for (let i = -6; i <= 6; i++) {
    const x = i / 6, w = Math.exp(-x * x * 3.2), c = src.sample(screenUV.add((first ? vec2(x, 0) : vec2(0, x)).mul(G.size).mul(U.dpr).div(U.size))).rgb.toVar();
    if (first) { // thin lines would slip between the samples
      const at = screenUV.add(vec2(x, 0).mul(G.size).mul(U.dpr).div(U.size)), near = vec2(1.4).div(U.size); c.assign(max(c, max(src.sample(at.add(near)).rgb, src.sample(at.sub(near)).rgb))); c.assign(min(c, 1)); c.mulAssign(smoothstep(G.from * G.from, 1, max(c.r, max(c.g, c.b)))); }
    sum.addAssign(c.mul(w)); total += w;
  }
  return vec4(sum.div(total), 1);
});

const printPass = (r, src, fibreMap, U, glow) => screenPass(() => {
  const { print: P, surface: S, colour: C } = r, paper = rgb(P.paper), luma = (c) => 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2];
  const toScreen = (c0) => { const c = clamp(c0, 0, 1); return mix(c.mul(12.92), pow(c, vec3(1 / 2.4)).mul(1.055).sub(0.055), step(vec3(0.0031308), c)); };
  const source = Fn(([uv]) => { const s = src.sample(uv).toVar(); return vec4(toScreen(select(s.a.greaterThan(0), s.rgb.div(max(s.a, 1e-5)), vec3(1))), s.a); });
  const px = U.dpr.div(U.size), cell = floor(screenUV.mul(U.size));
  const page = (P.pixel ? cell : screenUV.mul(U.size).div(U.dpr)).toVar(), uv = (P.pixel ? cell.add(0.5).div(U.size) : screenUV).toVar();
  if (S.bleed) uv.addAssign(vec2(noise2(page.div(22)), noise2(page.div(22).add(51))).sub(0.5).mul(1.4 * S.bleed).add(vec2(noise2(page.div(5)), noise2(page.div(5).add(17))).sub(0.5).mul(0.6 * S.bleed)).mul(px));
  const first = source(uv).toVar(), c = first.rgb.toVar(), alpha = first.a.toVar();
  if (glow) { const g = toScreen(glow.sample(uv).rgb).toVar(); c.assign(c.oneMinus().mul(g.mul(P.glow.amount).oneMinus()).oneMinus()); alpha.assign(max(alpha, max(g.r, max(g.g, g.b)).mul(P.glow.amount).mul(U.clear))); }
  if (S.edge) {
    const around = float(0).toVar(), own = dot(c, EYE).toVar();
    for (let k = 0; k < 8; k++) around.addAssign(dot(source(uv.add(ring(k).mul(3.2).mul(px))).rgb, EYE));
    c.mulAssign(float(1).sub(smoothstep(0.015, 0.16, around.div(8).sub(own)).mul(S.edge * 0.75)));
  }
  if (P.inks) {
    const inks = P.inks, rows = separateInks(inks, P.paper), offsets = plateOffsets(inks.length, P.shift), turn = [0, 30, 60, 45];
    if (inks.length === 1 && luma(rgb(inks[0])) > luma(paper)) c.assign(mix(vec3(...paper), vec3(...rgb(inks[0])), smoothstep(0.04, 0.8, dot(source(uv).rgb, EYE).oneMinus()))); // light ink on dark paper cannot multiply
    else {
      const out = vec3(...paper).toVar();
      inks.forEach((hex, i) => {
        const s = source(P.shift ? uv.add(vec2(...offsets[i]).mul(px)) : uv).rgb.toVar(), a = log(clamp(s.div(vec3(...paper.map((v) => Math.max(v, 0.02)))), 0.02, 1)).negate(), top = max(s.r, max(s.g, s.b));
        const k = clamp(inks.length === 1 ? dot(s, EYE).oneMinus() : i < 3 ? dot(a, vec3(...rows[i])) : float(0), 0, 1).toVar();
        if (inks.length === 4) { if (i < 3) k.mulAssign(float(1).sub(smoothstep(0.05, 0.75, top).oneMinus().mul(0.8))); else k.assign(smoothstep(0.04, 0.62, top).oneMinus()); }
        if (P.screen) {
          const z = P.screen.size, q = spin(page, P.screen.angle + turn[i], 1 / z).toVar();
          const [h, soft] = {
            dots: () => [cos(q.x.mul(Math.PI * 2)).add(cos(q.y.mul(Math.PI * 2))).mul(0.25).add(0.5), float(1.3 / z).div(U.dpr).add(0.02)],
            lines: () => [abs(fract(q.y.add(noise2(q.mul(vec2(0.2, 0.7))).sub(0.5).mul(0.25))).sub(0.5)).mul(2), float(1.6 / z).div(U.dpr).add(0.02)],
            grain: () => [noise2(page.mul(3.4 / z).add(i * 37)).mul(0.55).add(hash2(floor(page.mul(U.dpr)).add(i * 91)).mul(0.45)), float(0.16)],
          }[P.screen.kind]();
          k.assign(mix(k, smoothstep(h.sub(soft), h.add(soft), k.mul(1.06).sub(0.03)), P.screen.amount));
        }
        out.mulAssign(mix(vec3(1), vec3(...rgb(hex).map((v, j) => Math.min(1, v / Math.max(paper[j], 0.02)))), k));
      });
      c.assign(out);
    }
  }
  if (C.contrast !== 1) c.assign(clamp(c.sub(0.5).mul(C.contrast).add(0.5), 0, 1));
  if (P.wear) {
    const gone = smoothstep(1.02 - P.wear * 0.36, 1.06 - P.wear * 0.36, noise2(page.div(1.9)).mul(0.6).add(noise2(page.div(26).add(9)).mul(0.5))).toVar();
    c.assign(mix(c, vec3(...(P.inks ? paper : rgb(S.color))), gone)); alpha.mulAssign(gone.mul(U.clear).oneMinus());
  }
  if (P.frame) { // dry streaks at the ends of the strokes, calmer along them
    const F = P.frame, all = U.size.div(U.dpr), away = min(page, all.sub(page)), side = step(all.mul(0.5), page).mul(40).toVar();
    const ends = away.x.sub(F.width).sub(pow(noise2(vec2(page.y.div(6), side.x)), 2).mul(0.75).add(pow(noise2(vec2(page.y.div(34), side.x.add(7))), 2).mul(0.6)).mul(F.ragged));
    const inside = smoothstep(0, 1.4, min(ends, away.y.sub(F.width).sub(noise2(vec2(page.x.div(14), side.y)).mul(F.ragged * 0.16)))).toVar();
    c.assign(mix(vec3(...rgb(F.color)), c, inside)); alpha.assign(max(alpha, inside.oneMinus()));
  }
  if (S.kind !== 'none') { // paint gathers in the hollows of the paper, so bare paper stays quiet
    const fibre = texture(fibreMap, page.div(512 * S.size)).rgb.toVar(), body = float(1).sub(min(c.r, min(c.g, c.b)));
    c.assign(clamp(c.add(fibre.r.sub(0.5).mul(S.amount).mul(mix(0.12, 0.5, body))).add(fibre.g.sub(0.5).mul(S.amount * 0.35)), 0, 1).mul(vec3(...rgb(S.color))));
  }
  if (P.grain) c.addAssign(hash2(page.mul(U.dpr).add(U.seed.mul(91))).sub(0.5).mul(P.grain));
  if (P.vignette) c.mulAssign(float(1).sub(smoothstep(0.35, 0.85, length(screenUV.sub(0.5))).mul(P.vignette)));
  if (C.palette) {
    if (P.dither) {
      const bayer = (v) => { const a = floor(v); return fract(a.x.div(2).add(a.y.mul(a.y).mul(0.75))); };
      c.assign(clamp(c.add(bayer(page.mul(0.5)).mul(0.25).add(bayer(page)).sub(0.47).mul(P.dither * 0.28)), 0, 1));
    }
    const colours = [...new Set([...C.palette, ...C.keep.filter((k) => /^#/.test(k))])], cube = (v) => pow(v.add(1e-6), 1 / 3);
    const lab = (s) => { const v = pow(s, vec3(2.2)).toVar(), a = cube(dot(v, vec3(0.4122, 0.5363, 0.0515))).toVar(), b = cube(dot(v, vec3(0.2119, 0.6807, 0.1074))).toVar(), d = cube(dot(v, vec3(0.0883, 0.2817, 0.6300))).toVar(); return vec3(a.mul(0.2105).add(b.mul(0.7936)).sub(d.mul(0.0041)), a.mul(1.9780).sub(b.mul(2.4286)).add(d.mul(0.4506)), a.mul(0.0259).add(b.mul(0.7828)).sub(d.mul(0.8087))); };
    const own = lab(c).toVar(), pick = vec3(0).toVar(), best = float(1e9).toVar();
    for (const hex of colours) { const d = lab(vec3(...rgb(hex))).sub(own).toVar(), e = dot(d, d.mul(vec3(1, 1.6, 1.6))).toVar(); If(e.lessThan(best), () => { best.assign(e); pick.assign(vec3(...rgb(hex))); }); }
    c.assign(pick);
  }
  return vec4(clamp(c, 0, 1).mul(alpha), alpha);
});

// ---------------------------------------------------------------- putting it together

let count = 0;
/** quality: 'auto' draws smaller when the machine cannot keep up, 'high' never does, 'low' is for phones (see pickQuality in recipe.js). */
export function createStyle({ renderer, scene, camera, recipe, quality = 'auto' }) {
  const still = matchMedia('(prefers-reduced-motion: reduce)').matches, id = ++count;
  const U = {
    lamp: uniform(new Vector4(0, 1, 0, 0)), up: uniform(new Vector3(0, 1, 0)), key: uniform(1), units: uniform(0.001), dpr: uniform(1), seed: uniform(0), reach: uniform(1), clear: uniform(0), fine: uniform(1), lens: uniform(new Vector4()), size: uniform(new Vector2(1, 1)), pageSize: uniform(new Vector2(1, 1)), pageDpr: uniform(1), ortho: uniform(0),
    unproject: uniform(new Matrix4()), toWorld: uniform(new Matrix4()),
  };
  const at = new Vector3();
  // A geometry may carry a `piece` attribute (1, 2, 3... per corner) to get lines between flat parts of one object: tiles, planks, patches.
  const number = Fn((_, { geometry }) => {
    const own = userData('sId', 'float');
    if (!geometry?.hasAttribute('piece')) return own;
    const piece = attribute('piece', 'float').toVarying().add(0.5).floor();
    return select(piece.greaterThan(0.5), mod(own.mul(255).add(0.5).floor().add(piece.mul(47)), 251).add(3).div(255), own);
  })();
  const idOutput = mrt({ output: vec4(normalView.mul(0.5).add(0.5), number) });
  let r, undo = [], dressed = new Map(), passes = [], targets = {}, tiles = [], fibre = null, addedLight = null, key = null, checked = 0, view = camera, dressKey = '', saving = quality === 'low' ? 2 : 0;
  const keepPace = quality === 'auto' ? pace((level) => { saving = level; resize(); }) : () => {};

  function set(next) {
    clear();
    r = readRecipe(next);
    dressKey = `stylized${id}|${JSON.stringify([r.light, r.marks.map((m) => ({ ...m, tile: null })), r.surface.relief, r.colour.saturation, r.colour.lift])}|${++count}`;
    const repeat = (canvas) => { const t = new CanvasTexture(canvas); t.wrapS = t.wrapT = RepeatWrapping; t.generateMipmaps = true; undo.push(() => t.dispose()); return t; };
    tiles = r.marks.map((m) => { const t = repeat(m.tile ?? markCanvas(m.kind)); t.anisotropy = 4; return t; });
    fibre = r.surface.kind !== 'none' ? repeat(paperCanvas(r.surface.kind)) : null;
    const seeThrough = !scene.background && renderer.getClearAlpha() < 1;
    if (r.colour.background && !seeThrough) {
      const was = scene.background, b = [r.colour.background].flat();
      if (b.length === 1) scene.background = new Color(b[0]);
      else { const t = new CanvasTexture(gradientCanvas(b)); t.colorSpace = SRGBColorSpace; scene.background = t; undo.push(() => t.dispose()); }
      undo.push(() => { scene.background = was; });
    }
    if (r.print.jitter) console.warn('stylized-3d: print.jitter only works with the WebGL engine.');
    checked = 0;
    resize();
  }

  /** Dress whatever is new, number every object for the line pass, and find the light that gives the form. */
  function survey() {
    scene.traverse((o) => {
      if (!o.isMesh) return;
      const part = sortObject(o);
      if (part.solid && targets.ids && o.layers.test(view.layers)) { o.layers.enable(LINE_LAYER); o.userData.sId ??= lineId(o, part); } else if (o.layers.isEnabled(LINE_LAYER)) o.layers.disable(LINE_LAYER);
      if (part.skip) return;
      for (const m of [o.material].flat()) {
        if (!m || dressed.has(m)) continue;
        if (!(m.isMeshStandardMaterial || m.isMeshLambertMaterial || m.isMeshPhongMaterial || m.isMeshToonMaterial || m.isMeshStandardNodeMaterial || m.isMeshLambertNodeMaterial || m.isMeshPhongNodeMaterial || m.isMeshToonNodeMaterial || m.isMeshBasicMaterial || m.isMeshBasicNodeMaterial || m.isShadowMaterial || m.isShadowNodeMaterial)) { dressed.set(m, null); continue; }
        const keep = kept(m, o.name, r.colour.keep);
        if (!keep) { const back = repaint(m, o.name, r.colour.repaint); if (back) undo.push(back); }
        dressed.set(m, m.isShadowMaterial || m.isShadowNodeMaterial ? dressShadow(m, r, U, tiles, dressKey) : m.isMeshBasicMaterial || m.isMeshBasicNodeMaterial ? dressUnlit(m, r, dressKey) : dress(m, r, U, tiles, dressKey, keep, o.userData.style?.marks !== false && m.userData.style?.marks !== false));
      }
    });
    if (checked++ % 30 === 0) {
      const { centre, reach } = measure(scene, view);
      if (checked === 1) U.reach.value = reach; // once, or fades would shift while the camera moves
      key = findKeyLight(scene, centre);
      if (!key) {
        console.warn('stylized-3d: no directional, spot or point light, so there is nothing to shape the tones. Added one from the upper left; put your own in its place.');
        addedLight = new DirectionalLight('#ffffff', 3); addedLight.position.set(-3, 5, 4); scene.add(addedLight); addedLight.updateMatrixWorld();
        key = findKeyLight(scene, centre);
      }
    }
    U.up.value.set(0, 1, 0).transformDirection(view.matrixWorldInverse);
    if (key) {
      U.key.value = Math.max(1e-4, key.level);
      const l = key.light;
      at.setFromMatrixPosition(l.matrixWorld);
      if (l.isDirectionalLight) { at.sub(new Vector3().setFromMatrixPosition(l.target.matrixWorld)).normalize().transformDirection(view.matrixWorldInverse); U.lamp.value.set(at.x, at.y, at.z, 0); } else { at.applyMatrix4(view.matrixWorldInverse); U.lamp.value.set(at.x, at.y, at.z, 1); }
    }
  }

  function render(which = view) {
    view = which; keepPace();
    if (view.parent === null) view.updateMatrixWorld();
    U.seed.value = r.movement.boil && !still ? Math.floor(performance.now() / 1000 * r.movement.boil) % 64 : 0;
    U.units.value = 2 / (view.projectionMatrix.elements[5] * U.size.value.y) * U.dpr.value; // scene units per CSS pixel, one unit away
    U.ortho.value = view.isOrthographicCamera ? 1 : 0;
    { const e = view.projectionMatrix.elements, gl = !renderer.backend.isWebGPUBackend; U.lens.value.set(e[10], e[14], gl ? 2 : 1, gl ? -1 : 0); } // depth runs from -1 on WebGL and from 0 on WebGPU
    U.fine.value = targets.ids ? targets.ids.width / U.size.value.x : 1;
    U.unproject.value.copy(view.projectionMatrixInverse); U.toWorld.value.copy(view.matrixWorld);
    survey();
    U.clear.value = !scene.background && renderer.getClearAlpha() < 1 ? 1 : 0;
    const screen = renderer.getRenderTarget(), was = { tone: renderer.toneMapping, space: renderer.outputColorSpace };
    renderer.toneMapping = NoToneMapping; renderer.outputColorSpace = LinearSRGBColorSpace; // the last pass writes finished screen colours itself
    renderer.setRenderTarget(targets.color); renderer.render(scene, view);
    if (targets.ids) {
      const bg = scene.background, mask = view.layers.mask, alpha = renderer.getClearAlpha(), color = renderer.getClearColor(new Color()).clone();
      scene.background = null; view.layers.set(LINE_LAYER); renderer.setClearColor(new Color(0.5, 0.5, 1), 0);
      renderer.setMRT(idOutput); renderer.setRenderTarget(targets.ids); renderer.render(scene, view); renderer.setMRT(null);
      scene.background = bg; view.layers.mask = mask; renderer.setClearColor(color, alpha);
    }
    for (const { quad, to } of passes) { renderer.setRenderTarget(to ?? screen); quad.render(renderer); }
    renderer.setRenderTarget(screen); renderer.toneMapping = was.tone; renderer.outputColorSpace = was.space;
  }

  function resize() {
    drop();
    const now = saving > 1 ? lighten({ ...r, print: { ...r.print }, lines: r.lines && { ...r.lines } }) : r, px = r.print.pixel, css = renderer.getSize(new Vector2()), full = Math.min(renderer.getPixelRatio(), quality === 'low' ? 1.25 : 2);
    const dpr = px ? 1 : saving > 2 ? Math.min(full, saving > 3 ? 0.66 : 0.8) : saving ? Math.min(full, 1.25) : full, low = U.size.value;
    low.set(Math.max(1, Math.floor(css.x * dpr / (px || 1))), Math.max(1, Math.floor(css.y * dpr / (px || 1)))); U.dpr.value = dpr;
    if (px) { U.pageSize.value.copy(low); U.pageDpr.value = 1; } else { U.pageDpr.value = renderer.getPixelRatio(); U.pageSize.value.copy(css).multiplyScalar(U.pageDpr.value).floor(); }
    const filter = px ? NearestFilter : LinearFilter, make = (o, k = 1) => new RenderTarget(Math.ceil(low.x * k), Math.ceil(low.y * k), { colorSpace: SRGBColorSpace, minFilter: filter, magFilter: filter, depthBuffer: false, ...o });
    targets.color = make({ depthBuffer: true, samples: px || (saving > 1 && r.lines) ? 0 : 4 });
    let picture = targets.color.texture;
    const through = (build, k = 1) => { const to = make({}, k); targets[`swap${passes.length}`] = to; passes.push({ quad: build(texture(picture)), to }); picture = to.texture; };
    if (now.print.paint) through((src) => paintPass(now.print.paint, src, U));
    if (now.lines || now.colour.distance) {
      const k = !px && !saving && dpr < 1.5 ? 2 : 1; // on ordinary screens at double size, so that lines can end between two pixels
      targets.ids = new RenderTarget(low.x * k, low.y * k, { minFilter: NearestFilter, magFilter: NearestFilter }); targets.ids.texture.name = 'output';
      targets.ids.depthTexture = new DepthTexture(low.x * k, low.y * k);
      through((src) => linePass(now, src, texture(targets.ids.texture), texture(targets.ids.depthTexture), U));
    }
    const drawn = picture; let glow = null;
    if (now.print.glow) { through((src) => glowPass(now.print.glow, src, true, U), 0.25); through((src) => glowPass(now.print.glow, src, false, U), 0.25); glow = texture(picture); }
    passes.push({ quad: printPass(now, texture(drawn), fibre, { ...U, size: U.pageSize, dpr: U.pageDpr }, glow), to: null });
    scene.userData.stylized = { name: r.name, saving };
  }

  function drop() { for (const p of passes) p.quad.material.dispose(); passes = []; for (const t of Object.values(targets)) t?.dispose(); targets = {}; }
  function clear() {
    for (const back of dressed.values()) back?.();
    dressed = new Map();
    for (const back of undo.reverse()) back();
    undo = [];
    drop();
    scene.traverse((o) => { if (o.isMesh) { o.layers.disable(LINE_LAYER); delete o.userData.sId; } });
    addedLight?.removeFromParent(); addedLight = null;
  }

  set(recipe);
  return { set, render, resize, get recipe() { return r; }, dispose() { clear(); delete scene.userData.stylized; } };
}
