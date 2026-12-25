/**
 * webgl.js - the style engine for WebGLRenderer (three r160 and later).
 *
 *   import { createStyle } from './stylized/webgl.js';
 *   const style = createStyle({ renderer, scene, camera, recipe });
 *   renderer.setAnimationLoop(() => style.render());          // replaces renderer.render(scene, camera)
 *   addEventListener('resize', () => { ...camera, renderer.setSize()...; style.resize(); });
 *   style.set(otherRecipe);  style.dispose();                 // dispose() gives the scene back as it was
 *
 * Order: surfaces (tones, marks) -> dabs of paint -> lines and distance -> inks, palette, paper.
 * Materials are extended in place, so code that changes a colour or a texture later keeps working.
 * New objects are picked up by themselves.
 */
import {
  CanvasTexture, Color, DataTexture, DepthTexture, DirectionalLight, DoubleSide, LinearFilter, Matrix4, Mesh, NearestFilter,
  NoBlending, OrthographicCamera, PlaneGeometry, REVISION, RepeatWrapping, ShaderChunk, ShaderMaterial, SRGBColorSpace, UnsignedIntType,
  Vector2, Vector3, Vector4, WebGLRenderTarget,
} from 'three';
import { findKeyLight, kept, lighten, lineId, linear, measure, pace, plainTone, plateOffsets, readRecipe, repaint, rgb, separateInks, sortObject, toneLevel } from './recipe.js';
import { gradientCanvas, markCanvas, noiseData, paperCanvas, TILE } from './painter.js';

const LINE_LAYER = 30, CUT_LAYER = 29;
const f = (n) => { const s = String(+(+n).toFixed(5)); return /[.e]/.test(s) ? s : `${s}.0`; };
const v2 = (a) => `vec2(${a.map(f).join(', ')})`;
const v3 = (a) => `vec3(${a.map(f).join(', ')})`;
const rad = (deg) => deg * Math.PI / 180;

const NOISE = /* glsl */`
  float sHash(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
  float sNoise(vec2 p) {
    vec2 i = floor(p), u = fract(p); u = u * u * (3.0 - 2.0 * u);
    return mix(mix(sHash(i), sHash(i + vec2(1, 0)), u.x), mix(sHash(i + vec2(0, 1)), sHash(i + vec2(1, 1)), u.x), u.y);
  }
  uniform sampler2D uNoise; // one lookup in place of eight hashes
  float sNoise3(vec3 p) {
    vec3 i = floor(p), u = fract(p); u = u * u * (3.0 - 2.0 * u);
    vec2 v = textureLod(uNoise, (mod(i.xy + vec2(37.0, 239.0) * i.z, 256.0) + u.xy + 0.5) / 256.0, 0.0).rg;
    return mix(v.x, v.y, u.z);
  }
  // A pattern stuck to a surface would shrink with distance; one stuck to the screen would slide over the
  // surface. This picks the power-of-two scale nearest to the wanted pixel size and fades between two of them.
  // Both have to read the same pattern, or a seam shows where one scale hands over to the next.
  vec2 sLevel(float unitsPerPixel, float size) { float l = log2(max(unitsPerPixel * size, 1e-7)); return vec2(exp2(floor(l)), smoothstep(0.15, 0.85, fract(l))); }
  float sStick(vec3 p, float unitsPerPixel, float size) {
    vec2 l = sLevel(unitsPerPixel, size);
    return mix(sNoise3(p / l.x), sNoise3(p / (l.x * 2.0)), l.y);
  }
`;

// ---------------------------------------------------------------- marks, drawn on surfaces

const MARK_CODE = /* glsl */`
  // Read a mark tile from three sides and blend by which way the surface faces. The derivatives are passed in,
  // because the scale jumps by two between levels and the graphics card would blur the tile along every jump.
  float sTile(sampler2D t, vec3 p, vec3 gx, vec3 gy, vec3 w, float k, mat2 turn) {
    float v = 0.0; turn /= k;
    if (w.x > 0.02) v += w.x * textureGrad(t, turn * p.zy, turn * gx.zy, turn * gy.zy).r;
    if (w.y > 0.02) v += w.y * textureGrad(t, turn * p.xz, turn * gx.xz, turn * gy.xz).r;
    if (w.z > 0.02) v += w.z * textureGrad(t, turn * p.xy, turn * gx.xy, turn * gy.xy).r;
    return v;
  }
  float sSwap(float a, float b, float t) { return mix(a, b, smoothstep(a - 0.04, a + 0.04, t * 1.1 - 0.05)); } // dab by dab, so dabs stay crisp
  float sCover(float d) { d = clamp(d, 0.0, 1.0); return mix(0.783 * sqrt(d), 1.0, smoothstep(0.7, 1.0, d)); } // half dark means half covered by dots
  float sInk(float tile, float dark, float soft) { return smoothstep(tile - soft, tile + soft, dark) * smoothstep(0.0, 0.04, dark); }
`;
const KINDS = ['dots', 'hatch', 'cross', 'stipple', 'strokes', 'wash', 'custom'];

function markCode(m, i) {
  if (!KINDS.includes(m.kind)) throw new Error(`stylized-3d: marks[${i}].kind is "${m.kind}". Use ${KINDS.join(', ')}.`);
  const where = {
    shade: `1.0 - (1.0 - smoothstep(${f(m.reach)}, 0.0, sLight)) * (1.0 - ${f(m.own)} * (1.0 - pow(dot(base, vec3(0.2126, 0.7152, 0.0722)), 0.45)))`,
    light: `smoothstep(${f(1 - m.reach)}, 1.0, sLight)`, all: f(m.density),
  }[m.on];
  if (!where) throw new Error(`stylized-3d: marks[${i}].on is "${m.on}". Use shade, light or all.`);
  const paint = m.kind === 'strokes' || m.kind === 'wash', size = m.kind === 'wash' ? m.size * 1.6 : m.size, cells = m.cells ?? TILE[m.kind], soft = `(${f(Math.min(0.3, (m.kind === 'dots' ? 1.0 : 1.2) / size))} / max(uDpr, 0.8))`, dark = (d) => (m.kind === 'dots' ? `sCover(${d})` : d);
  const turn = (deg) => `mat2(${[Math.cos(rad(deg)), -Math.sin(rad(deg)), Math.sin(rad(deg)), Math.cos(rad(deg))].map((v) => f(v / cells)).join(', ')})`;
  const read = (deg) => (m.anchor === 'page' ? `texture2D(uMark${i}, ${turn(deg)} * gl_FragCoord.xy / (uDpr * ${f(size)})).r`
    : `${m.kind === 'strokes' ? 'sSwap' : 'mix'}(sTile(uMark${i}, sP + sSeed, sGx, sGy, sW, l.x, ${turn(deg)}), sTile(uMark${i}, sP + sSeed, sGx, sGy, sW, l.x * 2.0, ${turn(deg)}), l.y)`);
  const ink = paint ? 'v' : m.kind === 'cross' ? `max(sInk(v, min(1.0, d * 1.35), ${soft}), sInk(${read(m.angle + 68)}, d * 2.0 - 1.0, ${soft}))` : `sInk(v, ${dark('d')}, ${soft})`;
  const colour = m.color ? v3(linear(m.color)) : m.on === 'light' ? 'mix(c, vec3(1.0), 0.6)' : 'c * c * 0.35';
  return `if (uMarks > 0.5) { float d = ${where}; vec2 l = sLevel(sUnits, ${f(size)}); float v = ${read(m.angle)}; ${
    paint && m.color === null // paint gets lighter as well as darker
      ? `float t = (v - 0.5) * 2.0 * ${f(m.amount)} * ${m.on === 'all' ? '1.0' : 'd'}; c = t < 0.0 ? mix(c, c * mix(vec3(0.42), c, 0.6), -t) : mix(c, sqrt(max(c, 0.0)), t * 0.42);`
      : `c = mix(c, ${colour}, ${paint ? `smoothstep(0.42, 0.6, v + (d - 0.5) * 0.8)` : ink} * ${f(m.amount)});`} }`;
}

function surfaceCode(r) {
  const { light: L, marks, surface, colour } = r, tones = L.tones;
  const tone = (t, i) => `(uTonesOn > 1.5 ? diffuseColor.rgb * ${f(toneLevel(t))} : uTonesOn > 0.5 ? uTones[${i}] : mix(base * ${v3(linear(t.multiply))}, ${v3(linear(t.replace))}${L.own ? ' * sOwn' : ''}, ${f(t.amount)}))`;
  return /* glsl */`
    {
      vec3 sSeed = vec3(uSeed * 17.13, uSeed * 5.71, uSeed * 11.37);
      vec3 sP = vRest, sN = vRestNormal;
      if (dot(sN, sN) < 1e-6) sN = cross(dFdx(vRest), dFdy(vRest));
      sN = normalize(sN + 1e-7);
      float sUnits = uUnits * (isOrthographic ? 1.0 : max(vViewPosition.z, 1e-4));
      vec3 lamp = reflectedLight.directDiffuse * PI / uKey;
      float sLight = clamp(dot(lamp, vec3(0.2126, 0.7152, 0.0722)) * ${f(L.exposure)}, 0.0, 1.0);
      ${L.fill ? `sLight = max(sLight, (dot(normal, uUp) * 0.5 + 0.5) * ${f(L.fill)});` : ''}
      // The noise is limited by how fast the light changes, or flat walls near a tone's threshold would come out in blotches.
      ${L.ragged ? `float sEdge = sLight + min(1.0, fwidth(sLight) * ${f(L.raggedSize * 0.9)} * uDpr) * (sStick(sP + sSeed, sUnits, ${f(L.raggedSize)}) * 0.65 + sStick(sP + sSeed + 5.0, sUnits, ${f(L.raggedSize * 0.3)}) * 0.35 - 0.5) * ${f(L.ragged * 0.7)};` : 'float sEdge = sLight;'}
      vec3 base = diffuseColor.rgb;
      vec3 glow = totalEmissiveRadiance / max(1.0, max(totalEmissiveRadiance.r, max(totalEmissiveRadiance.g, totalEmissiveRadiance.b)));
      ${colour.saturation !== 1 ? `base = max(mix(vec3(dot(base, vec3(0.2126, 0.7152, 0.0722))), base, ${f(colour.saturation)}), 0.0); glow = max(mix(vec3(dot(glow, vec3(0.2126, 0.7152, 0.0722))), glow, ${f(colour.saturation)}), 0.0);` : ''}
      ${colour.lift ? `{ float top = max(base.r, max(base.g, base.b)); base = mix(base, vec3(1.0), ${f(colour.lift)} * smoothstep(0.0, 0.05, top) * (1.0 - sqrt(top) * 0.6)); }` : ''}
      ${L.own ? `float sOwn = mix(1.0, smoothstep(0.0, 0.18, dot(base, vec3(0.2126, 0.7152, 0.0722))), ${f(L.own)});` : ''}
      float sAa = min(fwidth(sEdge), 0.25);
      vec3 c = ${tone(tones[0], 0)};
      ${tones.slice(1).map((t, i) => `c = mix(c, ${tone(t, i + 1)}, smoothstep(${f(t.at)} - ${f(L.soft / 2)} - sAa * 0.5, ${f(t.at)} + ${f(L.soft / 2)} + sAa * 0.5, sEdge));`).join('\n      ')}
      c *= mix(vec3(1.0), lamp / max(max(lamp.r, max(lamp.g, lamp.b)), 1e-4), ${f(L.stain)} * smoothstep(0.0, 0.25, sLight));
      vec3 sEye = normalize(vViewPosition);
      ${marks.length ? 'vec3 sGx = dFdx(sP), sGy = dFdy(sP), sW = pow(abs(sN), vec3(6.0)); sW /= sW.x + sW.y + sW.z;' : ''}
      ${marks.map(markCode).join('\n      ')}
      ${L.highlight ? `if (uShine > 0.0) {
        vec3 toLamp = normalize(uLamp.xyz + vViewPosition * uLamp.w);
        float h = pow(max(dot(normal, normalize(toLamp + sEye)), 0.0), mix(400.0, 6.0, sqrt(${f(L.highlight.size)} * uShine))), ha = fwidth(h) + 0.01;
        c = mix(c, ${v3(linear(L.highlight.color))}, smoothstep(0.55 - ha, 0.55 + ha, h) * smoothstep(0.02, 0.12, sLight) * ${f(L.highlight.amount)});
      }` : ''}
      ${L.rim ? `{ float rim = 1.0 - abs(dot(normal, sEye)), ra = fwidth(rim) + ${f(L.soft / 2)};
        c = mix(c, ${v3(linear(L.rim.color))}, smoothstep(${f(1 - L.rim.width)} - ra, ${f(1 - L.rim.width)} + ra, rim) * ${f(L.rim.amount)} * mix(0.25, 1.0, sLight)); }` : ''}
      outgoingLight = c + glow;
    }`;
}

/** Windows, screens and signs that glow by themselves: no light to simplify, but the same colours. */
function dressUnlit(material, r, key) {
  const own = ['onBeforeCompile', 'customProgramCacheKey'].map((k) => [k, Object.hasOwn(material, k), material[k]]), before = material.onBeforeCompile, oldKey = material.customProgramCacheKey();
  const top = plainTone(r.light.tones), { saturation, lift } = r.colour;
  material.customProgramCacheKey = () => `${key}|unlit|${oldKey}`;
  material.onBeforeCompile = function (shader, renderer) {
    before.call(this, shader, renderer);
    shader.fragmentShader = shader.fragmentShader.replace('#include <opaque_fragment>', /* glsl */`{
        vec3 base = max(mix(vec3(dot(outgoingLight, vec3(0.2126, 0.7152, 0.0722))), outgoingLight, ${f(saturation)}), 0.0);
        base = mix(base, vec3(1.0), ${f(lift)} * 0.6 * (1.0 - max(base.r, max(base.g, base.b))));
        outgoingLight = mix(base * ${v3(linear(top.multiply))}, ${v3(linear(top.replace))}, ${f(top.amount)});
      }
      #include <opaque_fragment>`);
  };
  material.needsUpdate = true;
  return () => { for (const [k, mine, value] of own) { if (mine) material[k] = value; else delete material[k]; } material.dispose(); };
}

/** Ground that shows nothing but shadows, common under products: give it the style's edge, and its dots or hatching. */
function dressShadow(material, r, shared, key) {
  const own = ['onBeforeCompile', 'customProgramCacheKey'].map((k) => [k, Object.hasOwn(material, k), material[k]]), i = r.marks.findIndex((m) => m.on === 'shade' && m.kind !== 'strokes' && m.kind !== 'wash'), m = r.marks[i], s = f(Math.max(0.04, r.light.soft / 2));
  const cells = m && (m.cells ?? TILE[m.kind]), a = m && rad(m.angle), k = m && 1 / cells, was = material.opacity;
  if (m) material.opacity = Math.max(was, 0.85); // dots are solid ink; it is their spacing that makes them light
  material.customProgramCacheKey = () => `${key}|shadow`;
  material.onBeforeCompile = (shader) => {
    Object.assign(shader.uniforms, shared);
    shader.fragmentShader = shader.fragmentShader
      .replace('#include <common>', `#include <common>\nuniform float uDpr; ${m ? `uniform sampler2D uMark${i};` : ''}`)
      .replace('opacity * ( 1.0 - getShadowMask() ) );', /* glsl */`opacity * smoothstep(0.5 - ${s}, 0.5 + ${s}, 1.0 - getShadowMask()) );
        ${m ? `{ float t = texture2D(uMark${i}, mat2(${[Math.cos(a) * k, -Math.sin(a) * k, Math.sin(a) * k, Math.cos(a) * k].map(f).join(', ')}) * gl_FragCoord.xy / (uDpr * ${f(m.size)})).r, e = ${f(1.1 / m.size)} / max(uDpr, 0.8); gl_FragColor = vec4(${v3(linear(m.color ?? (r.lines && r.lines.color) ?? '#1b1620'))}, gl_FragColor.a * smoothstep(t - e, t + e, ${m.kind === 'dots' ? '0.6' : '0.5'})); }` : ''}`);
  };
  material.needsUpdate = true;
  return () => { for (const [n, mine, value] of own) { if (mine) material[n] = value; else delete material[n]; } material.opacity = was; material.dispose(); };
}

/** Extend one lit material. Returns a function that undoes it. */
function dress(material, r, shared, key, keep, marks) {
  const own = ['onBeforeCompile', 'customProgramCacheKey'].map((k) => [k, Object.hasOwn(material, k), material[k]]);
  const was = { transmission: material.transmission, transparent: material.transparent, opacity: material.opacity };
  if (material.transmission > 0) Object.assign(material, { transmission: 0, transparent: true, opacity: 0.35 }); // glass, as an illustrator would paint it
  const custom = material.userData.tones, count = r.light.tones.length;
  const uniforms = {
    ...shared,
    uMarks: { value: marks ? 1 : 0 },
    uTonesOn: { value: custom ? 1 : keep ? 2 : 0 },
    uTones: { value: Array.from({ length: count }, (_, i) => new Color(custom?.[Math.min(i, custom.length - 1)] ?? '#000000')) },
    uShine: { value: material.userData.shine ?? (material.roughness === undefined ? (material.isMeshPhongMaterial ? 0.5 : 0) : Math.min(1, Math.max(0, (0.75 - material.roughness) / 0.55))) },
  };
  const before = material.onBeforeCompile, oldKey = material.customProgramCacheKey();
  const relief = r.surface.relief;
  material.customProgramCacheKey = () => `${key}|${oldKey}`;
  material.onBeforeCompile = function (shader, renderer) {
    before.call(this, shader, renderer);
    Object.assign(shader.uniforms, uniforms);
    shader.vertexShader = shader.vertexShader
      .replace('#include <common>', '#include <common>\nvarying vec3 vRest, vRestNormal; uniform vec2 uGrid;')
      .replace('#include <begin_vertex>', /* glsl */`#include <begin_vertex>
        {
          vec3 s = vec3(length(modelMatrix[0].xyz), length(modelMatrix[1].xyz), length(modelMatrix[2].xyz)), o = vec3(0.0);
          #ifdef USE_INSTANCING
            s *= vec3(length(instanceMatrix[0].xyz), length(instanceMatrix[1].xyz), length(instanceMatrix[2].xyz)); o = instanceMatrix[3].xyz;
          #endif
          vRest = position * s + o; vRestNormal = normal;
        }`)
      .replace('#include <project_vertex>', `#include <project_vertex>${r.print.pixel && r.print.jitter ? SNAP : ''}`);
    shader.fragmentShader = shader.fragmentShader
      .replace('#include <common>', `#include <common>
        varying vec3 vRest, vRestNormal; uniform vec4 uLamp; uniform vec3 uUp; uniform float uKey, uUnits, uDpr, uSeed, uShine, uTonesOn, uReach, uMarks; uniform vec3 uTones[${count}];
        ${r.marks.map((_, i) => `uniform sampler2D uMark${i};`).join(' ')}
        ${NOISE}${r.marks.length ? MARK_CODE : ''}`)
      .replace('#include <normal_fragment_maps>', `#include <normal_fragment_maps>${relief ? /* glsl */`
        {
          float h = (sNoise3(vRest / (uReach * ${f(relief.size)})) + sNoise3(vRest / (uReach * ${f(relief.size * 1.7)}) + 9.0)) * uReach * ${f(relief.amount * relief.size * 0.32)};
          vec3 sx = dFdx(vViewPosition), sy = dFdy(vViewPosition), r1 = cross(sy, normal), r2 = cross(normal, sx);
          float det = dot(sx, r1);
          normal = normalize(abs(det) * normal - sign(det) * (dFdx(h) * r1 + dFdy(h) * r2));
        }` : ''}`)
      // Lighting is worked out on white, so that brightness can be simplified before colour comes in.
      .replace(/#include <lights_(physical|lambert|phong|toon)_fragment>/, (chunk) => `${chunk}\nmaterial.diffuseColor = vec3(1.0);${
        /diffuseContribution/.test(ShaderChunk.lights_physical_pars_fragment) && chunk.includes('physical') ? ' material.diffuseContribution = vec3(1.0);' : ''}`)
      .replace('#include <opaque_fragment>', `${surfaceCode(r)}\n#include <opaque_fragment>`);
  };
  material.needsUpdate = true;
  return () => {
    for (const [k, mine, value] of own) { if (mine) material[k] = value; else delete material[k]; }
    if (was.transmission > 0) Object.assign(material, was);
    material.dispose(); // frees its shaders; without this, going back to an earlier style would run it with stale values
  };
}
const SNAP = '\n  if (gl_Position.w > 0.0) gl_Position.xy = floor(gl_Position.xy / gl_Position.w * uGrid + 0.5) / uGrid * gl_Position.w;';

// ---------------------------------------------------------------- the pass that knows what is where

/**
 * Normal in rgb, object number in alpha. Works on any material, skinned, morphed or instanced. A geometry may carry a
 * `piece` attribute (1, 2, 3... per corner) to get lines between flat parts of one object: tiles, planks, patches.
 */
function idMaterial(jitter, cutOut = false) {
  const m = new ShaderMaterial({
    side: DoubleSide, blending: NoBlending,
    uniforms: { uId: { value: 0 }, uCut: { value: 0 }, uMap: { value: null }, uAlphaMap: { value: null }, uUse: { value: new Vector2() }, uMapT: { value: new Matrix4() }, uGrid: { value: new Vector2(1, 1) } },
    vertexShader: /* glsl */`
      #include <common>
      #include <batching_pars_vertex>
      #include <morphtarget_pars_vertex>
      #include <skinning_pars_vertex>
      #include <logdepthbuf_pars_vertex>
      attribute float piece; varying float vPiece;
      varying vec3 vN; varying vec2 vMapUv0; uniform vec2 uGrid;
      void main() {
        vMapUv0 = uv; vPiece = piece;
        #include <batching_vertex>
        #include <beginnormal_vertex>
        ${ShaderChunk.morphinstance_vertex ? '#include <morphinstance_vertex>' : ''}
        #include <morphnormal_vertex>
        #include <skinbase_vertex>
        #include <skinnormal_vertex>
        #include <defaultnormal_vertex>
        vN = transformedNormal;
        #include <begin_vertex>
        #include <morphtarget_vertex>
        #include <skinning_vertex>
        #include <project_vertex>
        ${jitter ? SNAP : ''}
        #include <logdepthbuf_vertex>
      }`,
    fragmentShader: /* glsl */`
      #include <common>
      #include <logdepthbuf_pars_fragment>
      varying float vPiece; varying vec3 vN; varying vec2 vMapUv0; uniform float uId, uCut; uniform sampler2D uMap, uAlphaMap; uniform vec2 uUse;
      void main() {
        #include <logdepthbuf_fragment>
        ${cutOut ? `float a = 1.0; // kept apart: a shader that may discard is slower for everything it draws
        if (uUse.x > 0.5) a *= texture2D(uMap, vMapUv0).a;
        if (uUse.y > 0.5) a *= texture2D(uAlphaMap, vMapUv0).g;
        if (a < uCut) discard;` : ''}
        gl_FragColor = vec4(normalize(vN) * (gl_FrontFacing ? 0.5 : -0.5) + 0.5, vPiece > 0.5 ? (mod(floor(uId * 255.0 + 0.5) + floor(vPiece + 0.5) * 47.0, 251.0) + 3.0) / 255.0 : uId);
      }`,
  });
  m.onBeforeRender = (_r, _s, _c, _g, object, group) => {
    const source = Array.isArray(object.material) ? object.material[group?.materialIndex ?? 0] : object.material, u = m.uniforms;
    u.uId.value = object.userData.sId ?? 0;
    const cut = source?.alphaTest || (source?.transparent && (source.map || source.alphaMap) ? 0.5 : 0);
    u.uCut.value = cut; u.uMap.value = cut ? source.map ?? null : null; u.uAlphaMap.value = cut ? source.alphaMap ?? null : null;
    u.uUse.value.set(+!!u.uMap.value, +!!u.uAlphaMap.value);
    m.uniformsNeedUpdate = true;
  };
  return m;
}

// ---------------------------------------------------------------- full-screen passes

const QUAD_VERTEX = 'varying vec2 vUv; void main() { vUv = uv; gl_Position = vec4(position.xy, 0.0, 1.0); }';
const screenPass = (uniforms, fragmentShader) => new ShaderMaterial({ uniforms, vertexShader: QUAD_VERTEX, fragmentShader, depthTest: false, depthWrite: false, blending: NoBlending });

/** Flat dabs: of eight wedges around a pixel, the calmest one sets the colour, so edges stay and detail goes. */
const paintPass = (size) => screenPass({ tColor: { value: null }, uRes: { value: new Vector2() }, uDpr: { value: 1 } }, /* glsl */`
  uniform sampler2D tColor; uniform vec2 uRes; uniform float uDpr; varying vec2 vUv;
  void main() {
    vec4 middle = texture2D(tColor, vUv); vec4 sum = vec4(0.0); float total = 0.0;
    for (int k = 0; k < 8; k++) {
      vec4 mean = middle; vec3 sq = middle.rgb * middle.rgb; float n = 1.0;
      for (int j = 0; j < 5; j++) {
        float a = float(k) * 0.785398 + (mod(float(j), 2.0) - 0.5) * 0.42, r = (float(j) + 1.0) / 5.0 * ${f(size)} * uDpr;
        vec4 s = texture2D(tColor, vUv + vec2(cos(a), sin(a)) * r / uRes);
        mean += s; sq += s.rgb * s.rgb; n += 1.0;
      }
      mean /= n; vec3 spread = abs(sq / n - mean.rgb * mean.rgb);
      float w = 1.0 / (1e-5 + pow(spread.r + spread.g + spread.b, 2.0));
      sum += mean * w; total += w;
    }
    gl_FragColor = sum / total;
  }`);

function linePass(r) {
  const L = r.lines, D = r.colour.distance, crisp = r.print.pixel > 0;
  const line = L && /* glsl */`
    // On a flat surface, depth changes at a constant rate across the screen. So the middle of three points in a row
    // tells whether something overlaps, without working out any positions, and floors seen at a low angle stay clean.
    float edgeAt(vec2 uv, float radius) {
      vec2 map = uRes * uFine, spot = (floor(uv * map) + 0.5) / map;
      vec4 here = textureLod(tIds, spot, 0.0); vec3 n = here.rgb * 2.0 - 1.0;
      float d = textureLod(tDepth, spot, 0.0).r, sum = 0.0, far = uLens.y / (d * 2.0 - 1.0 + uLens.x);
      float pixels = uDpr / uUnits / (radius + 1.0) * (uOrtho > 0.5 ? 2.0 / abs(uLens.x) : 2.0 * abs(far / uLens.y));
      ${[0, 1, 2, 3].map((k) => /* glsl */`{ // written out four times, because graphics drivers handle texture reads in loops badly
        vec2 o = floor(${v2([Math.cos(k * 0.785398), Math.sin(k * 0.785398)])} * radius * uFine + 0.5) / map;
        vec4 one = textureLod(tIds, spot + o, 0.0), two = textureLod(tIds, spot - o, 0.0);
        vec2 free = vec2(abs(one.a - 0.00392) > 0.001 && one.a + here.a > 0.003, abs(two.a - 0.00392) > 0.001 && two.a + here.a > 0.003); // things without lines hide them
        float gap = abs(textureLod(tDepth, spot + o, 0.0).r + textureLod(tDepth, spot - o, 0.0).r - 2.0 * d) * pixels;
        float overlap = smoothstep(6.0, 14.0, gap) * free.x * free.y * ${f(L.depth)};
        vec2 border = step(0.002, abs(vec2(one.a, two.a) - here.a));
        vec2 fold = smoothstep(${f(Math.cos(rad(Math.max(2, L.creaseAngle - 6))))}, ${f(Math.cos(rad(L.creaseAngle + 6)))}, vec2(dot(n, one.rgb * 2.0 - 1.0), dot(n, two.rgb * 2.0 - 1.0))) * (1.0 - border);
        sum += dot(max(border * ${f(L.outline)}, max(vec2(overlap), fold * ${f(L.crease)})), free);
      }`).join('')}
      sum *= step(0.001, abs(here.a - 0.00392));
      return ${crisp ? 'step(0.9, sum)' : 'smoothstep(0.3, 2.6, sum)'};
    }`;
  const strokes = L && Array.from({ length: Math.max(1, Math.round(L.repeat)) }, (_, i) => /* glsl */`{
      vec2 uv = vUv${L.wobble || i ? ` + (vec2(sNoise(page / ${f(L.wobbleSize)} + ${f(i * 13.7)} + uSeed * 7.0), sNoise(page / ${f(L.wobbleSize)} + ${f(40 + i * 9.1)} + uSeed * 7.0)) - 0.5) * ${f(2 * Math.max(L.wobble, i ? 2.5 : 0) * (i ? 1.6 : 1))} * uDpr / uRes` : ''};
      ink = max(ink, edgeAt(uv, radius) * ${f(i ? 0.75 : 1)});
    }`).join('\n');
  return screenPass({
    uNoise: { value: null }, tColor: { value: null }, tIds: { value: null }, tDepth: { value: null }, uRes: { value: new Vector2() }, uUnproject: { value: new Matrix4() },
    uToWorld: { value: new Matrix4() }, uUnits: { value: 0 }, uOrtho: { value: 0 }, uDpr: { value: 1 }, uSeed: { value: 0 }, uReach: { value: 1 }, uFine: { value: 1 }, uLens: { value: new Vector2() },
  }, /* glsl */`
    uniform vec2 uLens; uniform float uFine; uniform sampler2D tColor, tIds, tDepth; uniform vec2 uRes; uniform mat4 uUnproject, uToWorld; uniform float uUnits, uOrtho, uDpr, uSeed, uReach; varying vec2 vUv;
    ${NOISE}
    vec3 viewPos(vec2 uv) { vec4 p = uUnproject * vec4(vec3(uv, texture2D(tDepth, uv).r) * 2.0 - 1.0, 1.0); return p.xyz / p.w; }
    float uUnitsAt(vec3 p) { return uUnits / uDpr * (uOrtho > 0.5 ? 1.0 : max(-p.z, 1e-4)); }
    ${line || ''}
    void main() {
      vec4 c = texture2D(tColor, vUv${L && r.print.shift && !r.print.inks ? ` + vec2(-0.8, 0.6) * ${f(r.print.shift)} * uDpr / uRes` : ''});
      vec3 p = viewPos(vUv); vec2 page = gl_FragCoord.xy / uDpr;
      float far = 0.0, solid = step(0.002, texture2D(tIds, vUv).a);
      ${D ? `far = smoothstep(${f(D.from)}, ${f(D.to)}, length(p) / uReach) * solid; ${D.steps ? `far = floor(far * ${f(D.steps)} + 0.5) / ${f(D.steps)};` : ''} far *= ${f(D.amount)};` : ''}
      ${L ? `float ink = 0.0;
      vec3 w = (uToWorld * vec4(p, 1.0)).xyz; float units = uUnitsAt(p) * uDpr;
      float press = solid > 0.5 ? sStick(w + uSeed * 3.0, units, ${f(L.varySize)}) : sNoise(page / ${f(L.varySize)} + uSeed * 3.0);
      float wide = max(0.3, ${f(L.width / 2)} * uDpr * (1.0 + (press - 0.5) * ${f(2.4 * L.vary)}));
      float radius = max(1.0, wide); // thinner than this would skip pixels and break up, so finer lines get fainter instead
      ${strokes}
      ${L.dry ? `float bristle = solid > 0.5 ? sStick(w * 1.0 + 31.0, units, 5.0) : sNoise(page / 5.0); ink *= 1.0 - ${f(L.dry)} * smoothstep(0.42, 0.62, bristle * 0.55 + (1.0 - press) * 0.45);` : ''}
      ink *= ${f(L.amount)} * mix(0.35, 1.0, min(1.0, wide)) * (1.0 - far * 0.85);` : ''}
      ${D ? `c.rgb = mix(c.rgb, ${v3(linear(D.color))} * c.a, far);` : ''}
      ${L ? `c.rgb = mix(c.rgb, ${L.color ? v3(linear(L.color)) : 'c.rgb * c.rgb * 0.3'}, ink); c.a = max(c.a, ink);` : ''}
      gl_FragColor = c;
    }`);
}

function printPass(r) {
  const { print: P, surface: S, colour: C } = r, inks = P.inks, paper = rgb(P.paper), pixel = P.pixel;
  const rows = inks && separateInks(inks, P.paper), offsets = inks && plateOffsets(inks.length, P.shift);
  const spread = [0, 30, 60, 45], paperOn = S.kind !== 'none';
  const plate = inks && ((i) => {
    const at = P.shift ? `uv + ${v2(offsets[i])} * uDpr / uRes` : 'uv', a = rad((P.screen?.angle ?? 0) + spread[i]);
    const amount = inks.length === 1 ? '1.0 - dot(s, vec3(0.299, 0.587, 0.114))' : i < 3 ? `dot(a, ${v3(rows[i])})` : '0.0';
    const q = P.screen && `mat2(${f(Math.cos(a))}, ${f(-Math.sin(a))}, ${f(Math.sin(a))}, ${f(Math.cos(a))}) * page / ${f(P.screen.size)}`;
    const cell = P.screen && { dots: `vec2 q = ${q} * 3.14159; float h = 0.5 + 0.25 * (cos(q.x * 2.0) + cos(q.y * 2.0)), soft = ${f(1.3 / P.screen.size)} / uDpr + 0.02;`,
      lines: `vec2 q = ${q}; float h = abs(fract(q.y + (sNoise(q * vec2(0.2, 0.7)) - 0.5) * 0.25) - 0.5) * 2.0, soft = ${f(1.6 / P.screen.size)} / uDpr + 0.02;`,
      grain: `float h = sNoise(page * ${f(3.4 / P.screen.size)} + ${f(i * 37)}) * 0.55 + sHash(floor(page * uDpr) + ${f(i * 91)}) * 0.45, soft = 0.16;` }[P.screen.kind];
    return /* glsl */`{ vec3 s = source(${at}).rgb, a = -log(clamp(s / ${v3(paper.map((v) => Math.max(v, 0.02)))}, 0.02, 1.0)); float k = clamp(${amount}, 0.0, 1.0);
      ${inks.length === 4 ? (i < 3 ? `float dark = smoothstep(0.75, 0.05, max(s.r, max(s.g, s.b))); k *= 1.0 - dark * 0.8;` : `k = smoothstep(0.62, 0.04, max(s.r, max(s.g, s.b)));`) : ''}
      ${P.screen ? `{ ${cell} k = mix(k, smoothstep(h - soft, h + soft, k * 1.06 - 0.03), ${f(P.screen.amount)}); }` : ''}
      out_ *= mix(vec3(1.0), ${v3(rgb(inks[i]).map((v, c) => Math.min(1, v / Math.max(paper[c], 0.02))))}, k); }`;
  });
  const single = inks?.length === 1 && luma(rgb(inks[0])) > luma(paper); // light ink on dark paper cannot multiply
  const palette = C.palette && [...new Set([...C.palette, ...C.keep.filter((k) => /^#/.test(k))])];
  return screenPass({
    uNoise: { value: null }, tColor: { value: null }, tPaper: { value: null }, tGlow: { value: null }, uClear: { value: 0 }, uRes: { value: new Vector2() }, uDpr: { value: 1 }, uSeed: { value: 0 }, uLow: { value: new Vector2() },
  }, /* glsl */`
    uniform sampler2D tColor, tPaper, tGlow; uniform vec2 uRes, uLow; uniform float uDpr, uSeed, uClear; varying vec2 vUv;
    ${NOISE}
    vec3 toScreen(vec3 c) { c = clamp(c, 0.0, 1.0); return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c)); }
    vec4 source(vec2 uv) { vec4 s = texture2D(tColor, uv); return vec4(toScreen(s.a > 0.0 ? s.rgb / s.a : vec3(1.0)), s.a); }
    ${palette ? /* glsl */`
    float bayer(vec2 a) { a = floor(a); return fract(a.x / 2.0 + a.y * a.y * 0.75); }
    vec3 lab(vec3 s) {
      vec3 c = pow(s, vec3(2.2));
      vec3 m = pow(mat3(0.4122, 0.2119, 0.0883, 0.5363, 0.6807, 0.2817, 0.0515, 0.1074, 0.6300) * c + 1e-6, vec3(1.0 / 3.0));
      return mat3(0.2105, 1.9780, 0.0259, 0.7936, -2.4286, 0.7828, -0.0041, 0.4506, -0.8087) * m;
    }` : ''}
    void main() {
      ${pixel ? 'vec2 uv = (floor(vUv * uLow) + 0.5) / uLow, page = floor(vUv * uLow);' : 'vec2 uv = vUv, page = gl_FragCoord.xy / uDpr;'}
      ${S.bleed ? `uv += (vec2(sNoise(page / 22.0), sNoise(page / 22.0 + 51.0)) - 0.5) * ${f(1.4 * S.bleed)} * uDpr / uRes + (vec2(sNoise(page / 5.0), sNoise(page / 5.0 + 17.0)) - 0.5) * ${f(0.6 * S.bleed)} * uDpr / uRes;` : ''}
      vec4 src = source(uv); vec3 c = src.rgb; float alpha = src.a;
      ${P.glow ? `{ vec3 g = toScreen(texture2D(tGlow, uv).rgb); c = 1.0 - (1.0 - c) * (1.0 - g * ${f(P.glow.amount)}); alpha = max(alpha, max(g.r, max(g.g, g.b)) * ${f(P.glow.amount)} * uClear); }` : ''}
      ${S.edge ? /* glsl */`{
        float around = 0.0, own = dot(c, vec3(0.299, 0.587, 0.114));
        for (int k = 0; k < 8; k++) { float a = float(k) * 0.785398; around += dot(source(uv + vec2(cos(a), sin(a)) * 3.2 * uDpr / uRes).rgb, vec3(0.299, 0.587, 0.114)); }
        c *= 1.0 - ${f(S.edge * 0.75)} * smoothstep(0.015, 0.16, around / 8.0 - own);
      }` : ''}
      ${paperOn ? `vec3 fibre = texture2D(tPaper, page / ${f(512 * S.size)}).rgb;` : ''}
      ${inks ? (single
    ? `{ vec3 s = source(uv).rgb; float k = 1.0 - dot(s, vec3(0.299, 0.587, 0.114)); c = mix(${v3(paper)}, ${v3(rgb(inks[0]))}, smoothstep(0.04, 0.8, k)); }`
    : `{ vec3 out_ = ${v3(paper)}; ${inks.map((_, i) => plate(i)).join('\n      ')} c = out_; }`) : ''}
      ${C.contrast !== 1 ? `c = clamp((c - 0.5) * ${f(C.contrast)} + 0.5, 0.0, 1.0);` : ''}
      ${P.wear ? `{ float gone = smoothstep(${f(1.02 - P.wear * 0.36)}, ${f(1.06 - P.wear * 0.36)}, sNoise(page / 1.9) * 0.6 + sNoise(page / 26.0 + 9.0) * 0.5); c = mix(c, ${v3(inks ? paper : rgb(S.color))}, gone); alpha *= 1.0 - gone * uClear; }` : ''}
      ${P.frame ? /* glsl */`{ vec2 all = uRes / uDpr, far = min(page, all - page), side = step(all * 0.5, page) * 40.0; // dry streaks at the ends of the strokes, calmer along them
        float ends = far.x - ${f(P.frame.width)} - ${f(P.frame.ragged)} * (pow(sNoise(vec2(page.y / 6.0, side.x)), 2.0) * 0.75 + pow(sNoise(vec2(page.y / 34.0, side.x + 7.0)), 2.0) * 0.6);
        float along = far.y - ${f(P.frame.width)} - ${f(P.frame.ragged * 0.16)} * sNoise(vec2(page.x / 14.0, side.y));
        c = mix(${v3(rgb(P.frame.color))}, c, smoothstep(0.0, 1.4, min(ends, along))); alpha = max(alpha, 1.0 - smoothstep(0.0, 1.4, min(ends, along))); }` : ''}
      ${paperOn ? `{ float body = 1.0 - min(c.r, min(c.g, c.b)); // paint gathers in the hollows of the paper, so bare paper stays quiet
        c = clamp(c + (fibre.r - 0.5) * ${f(S.amount)} * mix(0.12, 0.5, body) + (fibre.g - 0.5) * ${f(S.amount * 0.35)}, 0.0, 1.0) * ${v3(rgb(S.color))}; }` : ''}
      ${P.grain ? `c += (sHash(page * uDpr + uSeed * 91.0) - 0.5) * ${f(P.grain)};` : ''}
      ${P.vignette ? `c *= 1.0 - smoothstep(0.35, 0.85, length(vUv - 0.5)) * ${f(P.vignette)};` : ''}
      ${palette ? /* glsl */`{
        ${P.dither ? `c = clamp(c + (bayer(page * 0.5) * 0.25 + bayer(page) - 0.47) * ${f(P.dither * 0.28)}, 0.0, 1.0);` : ''}
        vec3 pal[${palette.length}]; ${palette.map((h, i) => `pal[${i}] = ${v3(rgb(h))};`).join(' ')}
        vec3 own = lab(c), pick = c; float best = 1e9;
        for (int i = 0; i < ${palette.length}; i++) { vec3 d = lab(pal[i]) - own; float e = dot(d, d * vec3(1.0, 1.6, 1.6)); if (e < best) { best = e; pick = pal[i]; } }
        c = pick;
      }` : ''}
      gl_FragColor = vec4(clamp(c, 0.0, 1.0) * alpha, alpha);
    }`);
}
/** Bright places, blurred at a quarter of the size: once sideways, once upwards. */
const glowPass = (G, first) => screenPass({ tColor: { value: null }, uStep: { value: new Vector2() }, uPixel: { value: new Vector2() } }, /* glsl */`
  uniform sampler2D tColor; uniform vec2 uStep, uPixel; varying vec2 vUv;
  void main() {
    vec3 sum = vec3(0.0); float total = 0.0;
    for (int i = -6; i <= 6; i++) {
      float x = float(i) / 6.0, w = exp(-x * x * 3.2); vec2 at = vUv + uStep * x; vec3 c = texture2D(tColor, at).rgb;
      ${first ? `c = max(c, max(texture2D(tColor, at + uPixel * vec2(1.4, 1.4)).rgb, texture2D(tColor, at - uPixel * vec2(1.4, 1.4)).rgb)); // or thin lines would slip through
      c = min(c, 1.0); c *= smoothstep(${f(G.from * G.from)}, 1.0, max(c.r, max(c.g, c.b)));` : ''}
      sum += c * w; total += w;
    }
    gl_FragColor = vec4(sum / total, 1.0);
  }`);
const luma = (c) => 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2];

// ---------------------------------------------------------------- putting it together

/** quality: 'auto' draws smaller when the machine cannot keep up, 'high' never does, 'low' is for phones (see pickQuality in recipe.js). */
export function createStyle({ renderer, scene, camera, recipe, quality = 'auto' }) {
  const quad = new Mesh(new PlaneGeometry(2, 2)), quadCamera = new OrthographicCamera(-1, 1, 1, -1, 0, 1);
  quad.frustumCulled = false;
  const still = matchMedia('(prefers-reduced-motion: reduce)').matches;
  const noise = new DataTexture(noiseData(), 256, 256); noise.wrapS = noise.wrapT = RepeatWrapping; noise.minFilter = noise.magFilter = LinearFilter; noise.needsUpdate = true;
  const shared = { uNoise: { value: noise }, uLamp: { value: new Vector4(0, 1, 0, 0) }, uUp: { value: new Vector3(0, 1, 0) }, uKey: { value: 1 }, uUnits: { value: 0.001 }, uDpr: { value: 1 }, uSeed: { value: 0 }, uReach: { value: 1 }, uGrid: { value: new Vector2(1, 1) } };
  const size = new Vector2(), at = new Vector3();
  let r, undo = [], dressed = new Map(), passes = {}, targets = {}, addedLight = null, key = null, checked = 0, view = camera, cuts = false, saving = quality === 'low' ? 2 : 0, paper = null;
  const keepPace = quality === 'auto' ? pace((level) => { saving = level; finish(); resize(); }) : () => {};

  /** The full-screen passes. Built again when the engine has to save work. */
  function finish() {
    for (const k of ['ids', 'idsCut', 'lines', 'paint', 'glowA', 'glowB', 'print']) { passes[k]?.dispose(); delete passes[k]; }
    const s = saving > 1 ? lighten({ ...r, print: { ...r.print }, lines: r.lines && { ...r.lines } }) : r;
    if (s.lines || s.colour.distance) { passes.ids = idMaterial(s.print.pixel && s.print.jitter); passes.idsCut = idMaterial(s.print.pixel && s.print.jitter, true); passes.lines = linePass(s); }
    if (s.print.paint) passes.paint = paintPass(s.print.paint);
    if (s.print.glow) { passes.glowA = glowPass(s.print.glow, true); passes.glowB = glowPass(s.print.glow, false); }
    passes.print = printPass(s);
    for (const p of [passes.lines, passes.print]) if (p) p.uniforms.uNoise.value = noise;
    passes.print.uniforms.tPaper.value = paper;
    scene.userData.stylized = { name: r.name, saving };
  }

  function set(next) {
    clear();
    r = readRecipe(next);
    const surfaceKey = `stylized|${JSON.stringify([r.light, r.marks.map((m) => ({ ...m, tile: null })), r.surface.relief, r.colour.saturation, r.colour.lift, r.print.pixel > 0 && r.print.jitter])}`;
    passes.key = surfaceKey;
    paper = null;
    if (r.surface.kind !== 'none') { paper = new CanvasTexture(paperCanvas(r.surface.kind)); paper.wrapS = paper.wrapT = RepeatWrapping; const t = paper; undo.push(() => t.dispose()); }
    finish();
    r.marks.forEach((m, i) => {
      const t = new CanvasTexture(m.tile ?? markCanvas(m.kind)); t.wrapS = t.wrapT = RepeatWrapping; t.anisotropy = 4;
      shared[`uMark${i}`] = { value: t }; undo.push(() => { t.dispose(); delete shared[`uMark${i}`]; });
    });
    const seeThrough = !scene.background && renderer.getClearAlpha() < 1;
    if (r.colour.background && !seeThrough) {
      const was = scene.background, b = [r.colour.background].flat();
      if (b.length === 1) scene.background = new Color(b[0]);
      else { const t = new CanvasTexture(gradientCanvas(b)); t.colorSpace = SRGBColorSpace; scene.background = t; undo.push(() => t.dispose()); }
      undo.push(() => { scene.background = was; });
    }
    checked = 0;
    resize();
  }

  /** Dress whatever is new, number every object for the line pass, and find the light that gives the form. */
  function survey() {
    cuts = false;
    scene.traverse((o) => {
      if (!o.isMesh) return;
      const part = sortObject(o);
      if (part.solid && passes.ids && o.layers.test(view.layers)) { o.layers.enable(part.cut ? CUT_LAYER : LINE_LAYER); o.userData.sId ??= lineId(o, part); cuts ||= part.cut; } else { o.layers.disable(LINE_LAYER); o.layers.disable(CUT_LAYER); }
      if (part.skip) return;
      for (const m of [o.material].flat()) {
        if (!m || dressed.has(m)) continue;
        if (!(m.isMeshStandardMaterial || m.isMeshLambertMaterial || m.isMeshPhongMaterial || m.isMeshToonMaterial || m.isMeshBasicMaterial || m.isShadowMaterial)) { dressed.set(m, null); continue; }
        const keep = kept(m, o.name, r.colour.keep);
        if (!keep) { const back = repaint(m, o.name, r.colour.repaint); if (back) undo.push(back); }
        dressed.set(m, m.isShadowMaterial ? dressShadow(m, r, shared, passes.key) : m.isMeshBasicMaterial ? dressUnlit(m, r, passes.key) : dress(m, r, shared, passes.key, keep, o.userData.style?.marks !== false && m.userData.style?.marks !== false));
      }
    });
    if (checked++ % 30 === 0) {
      const { centre, reach } = measure(scene, view);
      if (checked === 1) shared.uReach.value = reach; // once, or fades would shift while the camera moves
      key = findKeyLight(scene, centre);
      if (!key) {
        console.warn('stylized-3d: no directional, spot or point light, so there is nothing to shape the tones. Added one from the upper left; put your own in its place.');
        addedLight = new DirectionalLight('#ffffff', 3); addedLight.position.set(-3, 5, 4); scene.add(addedLight); addedLight.updateMatrixWorld();
        key = findKeyLight(scene, centre);
      }
    }
    shared.uUp.value.set(0, 1, 0).transformDirection(view.matrixWorldInverse);
    if (key) {
      shared.uKey.value = Math.max(1e-4, key.level);
      const l = key.light;
      at.setFromMatrixPosition(l.matrixWorld);
      if (l.isDirectionalLight) { at.sub(new Vector3().setFromMatrixPosition(l.target.matrixWorld)).normalize().transformDirection(view.matrixWorldInverse); shared.uLamp.value.set(at.x, at.y, at.z, 0); } else { at.applyMatrix4(view.matrixWorldInverse); shared.uLamp.value.set(at.x, at.y, at.z, 1); }
    }
  }

  function draw(material, target) { quad.material = material; renderer.setRenderTarget(target); renderer.render(quad, quadCamera); }

  function render(which = view) {
    view = which; keepPace();
    if (view.parent === null) view.updateMatrixWorld();
    const now = r.movement.boil && !still ? Math.floor(performance.now() / 1000 * r.movement.boil) % 64 : 0;
    shared.uSeed.value = now;
    survey();
    const h = targets.color.height, dpr = shared.uDpr.value, p11 = view.projectionMatrix.elements[5];
    shared.uUnits.value = 2 / (p11 * h) * dpr; // scene units per CSS pixel, one unit away
    const screen = renderer.getRenderTarget();

    renderer.setRenderTarget(targets.color);
    renderer.render(scene, view);
    let picture = targets.color.texture, spare = 0;
    const next = () => targets.swap[spare++ % 2];

    if (passes.paint) {
      const u = passes.paint.uniforms, out = next();
      u.tColor.value = picture; u.uRes.value.copy(size); u.uDpr.value = dpr;
      draw(passes.paint, out); picture = out.texture;
    }
    if (passes.lines) {
      const was = { override: scene.overrideMaterial, background: scene.background, mask: view.layers.mask, shadows: renderer.shadowMap.autoUpdate, alpha: renderer.getClearAlpha(), color: renderer.getClearColor(new Color()) };
      scene.overrideMaterial = passes.ids; scene.background = null; renderer.shadowMap.autoUpdate = false;
      passes.ids.uniforms.uGrid.value.copy(shared.uGrid.value); passes.idsCut.uniforms.uGrid.value.copy(shared.uGrid.value);
      view.layers.set(LINE_LAYER);
      renderer.setClearColor(new Color(0.5, 0.5, 1), 0);
      renderer.setRenderTarget(targets.ids); renderer.clear(); renderer.render(scene, view);
      if (cuts) { const auto = renderer.autoClear; renderer.autoClear = false; scene.overrideMaterial = passes.idsCut; view.layers.set(CUT_LAYER); renderer.render(scene, view); renderer.autoClear = auto; }
      scene.overrideMaterial = was.override; scene.background = was.background; view.layers.mask = was.mask;
      renderer.shadowMap.autoUpdate = was.shadows; renderer.setClearColor(was.color, was.alpha);
      const u = passes.lines.uniforms, out = next();
      u.tColor.value = picture; u.tIds.value = targets.ids.texture; u.tDepth.value = targets.ids.depthTexture;
      u.uRes.value.copy(size); u.uUnproject.value.copy(view.projectionMatrixInverse); u.uToWorld.value.copy(view.matrixWorld);
      u.uUnits.value = shared.uUnits.value; u.uOrtho.value = view.isOrthographicCamera ? 1 : 0; u.uDpr.value = dpr; u.uSeed.value = now; u.uReach.value = shared.uReach.value;
      u.uFine.value = targets.ids.width / size.x; u.uLens.value.set(view.projectionMatrix.elements[10], view.projectionMatrix.elements[14]);
      draw(passes.lines, out); picture = out.texture;
    }
    if (passes.glowA) {
      const reach = r.print.glow.size * dpr, a = passes.glowA.uniforms, b = passes.glowB.uniforms;
      a.tColor.value = picture; a.uPixel.value.set(1 / size.x, 1 / size.y); a.uStep.value.set(reach / size.x, 0); draw(passes.glowA, targets.glow[0]);
      b.tColor.value = targets.glow[0].texture; b.uStep.value.set(0, reach / size.y); draw(passes.glowB, targets.glow[1]);
      passes.print.uniforms.tGlow.value = targets.glow[1].texture;
    }
    const u = passes.print.uniforms;
    u.uClear.value = !scene.background && renderer.getClearAlpha() < 1 ? 1 : 0;
    u.tColor.value = picture; u.uLow.value.copy(size); u.uSeed.value = now;
    if (r.print.pixel) { u.uRes.value.copy(size); u.uDpr.value = 1; } else { renderer.getDrawingBufferSize(u.uRes.value); u.uDpr.value = renderer.getPixelRatio(); }
    draw(passes.print, screen);
  }

  function free() { for (const t of [targets.color, targets.ids, ...(targets.swap ?? []), ...(targets.glow ?? [])]) t?.dispose(); }
  function resize() {
    free();
    const px = r.print.pixel, css = renderer.getSize(new Vector2()), full = Math.min(renderer.getPixelRatio(), quality === 'low' ? 1.25 : 2);
    const dpr = px ? 1 : saving > 2 ? Math.min(full, saving > 3 ? 0.66 : 0.8) : saving ? Math.min(full, 1.25) : full;
    size.set(Math.max(1, Math.floor(css.x * dpr / (px || 1))), Math.max(1, Math.floor(css.y * dpr / (px || 1))));
    const filter = px ? NearestFilter : LinearFilter, make = (o) => new WebGLRenderTarget(size.x, size.y, { colorSpace: SRGBColorSpace, minFilter: filter, magFilter: filter, depthBuffer: false, ...o });
    targets.color = make({ depthBuffer: true, samples: px || (saving > 1 && r.lines) ? 0 : 4 });
    targets.swap = [make(), make()];
    targets.glow = passes.glowA ? [0, 1].map(() => new WebGLRenderTarget(Math.ceil(size.x / 4), Math.ceil(size.y / 4), { colorSpace: SRGBColorSpace, depthBuffer: false })) : null;
    // On ordinary screens the map of objects is drawn at double size, so that lines can end between two pixels.
    if (passes.lines) {
      const k = !px && !saving && dpr < 1.5 ? 2 : 1;
      targets.ids = new WebGLRenderTarget(size.x * k, size.y * k, { minFilter: NearestFilter, magFilter: NearestFilter });
      targets.ids.depthTexture = new DepthTexture(size.x * k, size.y * k, UnsignedIntType);
    } else targets.ids = null;
    shared.uDpr.value = dpr; shared.uGrid.value.copy(size).multiplyScalar(0.5);
  }

  function clear() {
    for (const back of dressed.values()) back?.();
    dressed = new Map();
    for (const back of undo.reverse()) back();
    undo = [];
    for (const p of Object.values(passes)) p.dispose?.();
    passes = {};
    scene.traverse((o) => { if (o.isMesh) { o.layers.disable(LINE_LAYER); o.layers.disable(CUT_LAYER); delete o.userData.sId; } });
    addedLight?.removeFromParent(); addedLight = null;
  }

  set(recipe);
  return {
    set, render, resize,
    get recipe() { return r; },
    dispose() { clear(); free(); delete scene.userData.stylized; quad.geometry.dispose(); noise.dispose(); },
  };
}
