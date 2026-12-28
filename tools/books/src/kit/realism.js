/**
 * realism.js - the parts of the 12 steps that the cinematic-3d files do not cover. WebGLRenderer, Three.js r166+.
 *
 *   const tricks = lightTricks(scene, { rim: {...}, caustics: {...} });   // steps 8 and 9, before bounceLight()
 *   const wax    = waxMaterial({ flame: new Vector3(0, 0.4, 0) });        // step 6
 *   const beam   = lightBeam({ from, axis, length: 2 }); scene.add(beam); // step 10
 *   const pane   = windowShadow(moon, { width: 2.2, height: 1.9 }); scene.add(pane); // step 5
 *   const maps   = mapSwitch(scene);                                      // steps 1-3 on and off without new shaders
 *   each frame: tricks.update(t); beam.update(t);
 */
import {
  AdditiveBlending, BoxGeometry, Color, ConeGeometry, DataTexture, Group, Mesh, MeshBasicMaterial, MeshStandardMaterial, ShaderMaterial, SRGBColorSpace, Vector3,
} from 'three';

const NOISE = /* glsl */`
  float rlHash(vec3 p) { p = fract(p * 0.1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y) * p.z); }
  float rlNoise(vec3 p) { vec3 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(rlHash(i), rlHash(i + vec3(1,0,0)), f.x), mix(rlHash(i + vec3(0,1,0)), rlHash(i + vec3(1,1,0)), f.x), f.y),
               mix(mix(rlHash(i + vec3(0,0,1)), rlHash(i + vec3(1,0,1)), f.x), mix(rlHash(i + vec3(0,1,1)), rlHash(i + vec3(1,1,1)), f.x), f.y), f.z); }`;
const COMMON = '#include <common>', PROJECT = '#include <project_vertex>', EMISSIVE = '#include <emissivemap_fragment>';
const worldPosition = (shader, name) => { shader.vertexShader = shader.vertexShader.replace(COMMON, `${COMMON}\nvarying vec3 ${name};`).replace(PROJECT, `${PROJECT}
  { vec4 rlAt = vec4(transformed, 1.0);
    #ifdef USE_INSTANCING
      rlAt = instanceMatrix * rlAt;
    #endif
    ${name} = (modelMatrix * rlAt).xyz; }`); };

/**
 * Fresnel rim light and water caustics in every MeshStandardMaterial of the scene. Call it once, after the
 * materials exist and before reflectiveFloor() and bounceLight(), which wrap the same hook.
 * rim: { strength, color, from }        from = direction towards the light that makes the rim
 * caustics: { at, strength, color, reach, scale, speed }   at = the water; leave out for no caustics
 */
export function lightTricks(scene, { rim = {}, caustics = null, skip = [] } = {}) {
  const c = caustics ?? {}, uniforms = {
    rlRim: { value: rim.strength ?? 0.85 }, rlRimColor: { value: new Color(rim.color ?? 0x3873ff) }, rlRimFrom: { value: (rim.from ?? new Vector3(0.8, 0.45, -0.35)).clone().normalize() },
    rlWater: { value: caustics ? c.strength ?? 1.5 : 0 }, rlWaterColor: { value: new Color(c.color ?? 0x9ef2ff) }, rlWaterAt: { value: c.at?.clone() ?? new Vector3() },
    rlReach: { value: c.reach ?? 1 }, rlScale: { value: c.scale ?? 5.5 }, rlClock: { value: 0 },
  }, seen = new Set(skip);
  scene.traverse((o) => { for (const m of [o.material].flat()) if (m?.isMeshStandardMaterial && !seen.has(m)) { seen.add(m); patch(m); } });
  function patch(material) {
    const before = material.onBeforeCompile, key = `${material.customProgramCacheKey()}|tricks`;
    material.customProgramCacheKey = () => key;
    material.onBeforeCompile = function (shader, renderer) {
      before.call(this, shader, renderer); Object.assign(shader.uniforms, uniforms); worldPosition(shader, 'rlWorld');
      shader.fragmentShader = shader.fragmentShader.replace(COMMON, `${COMMON}
        varying vec3 rlWorld; uniform float rlRim, rlWater, rlReach, rlScale, rlClock; uniform vec3 rlRimColor, rlRimFrom, rlWaterColor, rlWaterAt; ${NOISE}
        float rlWeb(vec2 p, float t) {                    // two folding sheets of light, bright along the folds
          float a = abs(rlNoise(vec3(p, t)) - 0.5), b = abs(rlNoise(vec3(p.yx * 1.13 + 7.3, t * 1.2 + 4.0)) - 0.5);
          return pow(1.0 - clamp(a * 2.6, 0.0, 1.0), 9.0) + pow(1.0 - clamp(b * 2.6, 0.0, 1.0), 9.0) * 0.8;
        }`).replace(EMISSIVE, `${EMISSIVE}
        {
          vec3 n = inverseTransformDirection(normal, viewMatrix);
          float edge = pow(1.0 - clamp(dot(normalize(vViewPosition), normal), 0.0, 1.0), 3.0), side = clamp(dot(n, rlRimFrom) * 0.6 + 0.4, 0.0, 1.0);
          totalEmissiveRadiance += rlRimColor * edge * side * side * (1.0 - smoothstep(0.8, 0.97, n.y)) * rlRim;   // not on tabletops and floors
          if (rlWater > 0.0) {
            float ring = smoothstep(rlReach, rlReach * 0.25, length((rlWorld - rlWaterAt) * vec3(1.0, 1.3, 1.0)));
            totalEmissiveRadiance += diffuseColor.rgb * rlWaterColor * rlWeb((rlWorld.xz + rlWorld.y * vec2(0.56, 0.78)) * rlScale, rlClock) * ring * ring * mix(0.35, 1.0, clamp(n.y, 0.0, 1.0)) * rlWater;
          }
        }`);
    };
    material.needsUpdate = true;
  }
  return { rim: uniforms.rlRim, caustics: uniforms.rlWater, update(t) { uniforms.rlClock.value = t * (c.speed ?? 0.45); } };
}

/** Subsurface scattering for wax, soap, skin-like or jade things with a light source inside or close by. `size` = roughly how far light gets, in metres. */
export function waxMaterial({ color = 0xefe0c4, flame = new Vector3(), size = 0.3, strength = 1, roughness = 0.45, tint = [2.3, 1.55, 0.9] } = {}) {
  const material = new MeshStandardMaterial({ color, roughness }), uniforms = { rlFlame: { value: flame }, rlWax: { value: strength }, rlSize: { value: size } };
  material.userData.wax = uniforms;                       // material.userData.wax.rlWax.value = flicker
  material.customProgramCacheKey = () => `wax|${tint}`;
  material.onBeforeCompile = (shader) => {
    Object.assign(shader.uniforms, uniforms); worldPosition(shader, 'rlWaxAt');
    shader.fragmentShader = shader.fragmentShader.replace(COMMON, `${COMMON}\nvarying vec3 rlWaxAt; uniform vec3 rlFlame; uniform float rlWax, rlSize;`).replace(EMISSIVE, `${EMISSIVE}
      { float path = distance(rlWaxAt, rlFlame) / rlSize, thin = 1.0 - clamp(dot(normalize(vViewPosition), normal), 0.0, 1.0);
        totalEmissiveRadiance += exp(-path * vec3(1.0, 2.2, 5.0)) * vec3(${tint.map((v) => v.toFixed(3)).join(', ')}) * (0.75 + 0.6 * thin * thin) * rlWax; }   // red travels furthest`);
  };
  return material;
}

/**
 * Volumetric fog inside one light cone, marched step by step. `from` = the bulb, `axis` = where it points,
 * `mouth` = radius of the shade at the bulb. The camera should stay outside the cone. Pair it with a real SpotLight.
 */
export function lightBeam({ from, axis, length = 2, spread = 0.52, mouth = 0.18, color = 0xffad5c, strength = 0.62, steps = 24, floor = 0 } = {}) {
  const dir = axis.clone().normalize(), back = mouth / spread, whole = length + back, top = from.clone().addScaledVector(dir, -back), g = new ConeGeometry(whole * spread, whole, 40);
  g.translate(0, -whole / 2, 0);
  const uniforms = { uTop: { value: top }, uAxis: { value: dir }, uColor: { value: new Color(color) }, uK: { value: strength }, uClock: { value: 0 } };
  const beam = new Mesh(g, new ShaderMaterial({
    transparent: true, depthWrite: false, blending: AdditiveBlending, uniforms,
    vertexShader: 'varying vec3 vAt; void main() { vec4 w = modelMatrix * vec4(position, 1.0); vAt = w.xyz; gl_Position = projectionMatrix * viewMatrix * w; }',
    fragmentShader: `varying vec3 vAt; uniform vec3 uTop, uAxis, uColor; uniform float uK, uClock; ${NOISE}
      void main() {
        vec3 dir = normalize(vAt - cameraPosition); float size = ${(length * 0.95 / steps).toFixed(4)}, sum = 0.0; vec3 p = vAt + dir * size * rlHash(vec3(gl_FragCoord.xy, 1.0));   // jitter hides the steps
        for (int i = 0; i < ${steps}; i++) {
          vec3 d = p - uTop; float along = dot(d, uAxis), off = length(d - uAxis * along) / max(along * ${spread.toFixed(3)}, 0.001);
          if (p.y > ${floor.toFixed(3)} && along > ${back.toFixed(3)}) {
            float cloud = 0.45 + 1.6 * rlNoise(p * 3.2 + vec3(uClock * 0.12, -uClock * 0.05, 0.0)) * rlNoise(p * 7.0 - vec3(0.0, uClock * 0.1, 0.0));
            sum += smoothstep(1.0, 0.25, off) * cloud / (0.25 + along * along * 1.1);
          }
          p += dir * size;
        }
        gl_FragColor = vec4(uColor * sum * size * uK, 1.0);
      }`,
  }));
  beam.position.copy(top); beam.quaternion.setFromUnitVectors(new Vector3(0, -1, 0), dir); beam.renderOrder = 10; beam.name = 'light beam';
  beam.userData.effect = true;                            // keeps it out of the occlusion pass and the bounce light
  beam.strength = uniforms.uK; beam.update = (t) => { uniforms.uClock.value = t; };
  return beam;
}

/** An unseen window frame between a DirectionalLight and its target: only its shadow shows. Set the light's position and target first. */
export function windowShadow(light, { width = 2.2, height = 1.9, bars = 1, near = 0.62, wall = 6 } = {}) {
  const frame = new Group(), unseen = new MeshBasicMaterial({ colorWrite: false, depthWrite: false }), W = width / 2, H = height / 2;
  const parts = [[wall, wall * 2, -W - wall / 2, 0], [wall, wall * 2, W + wall / 2, 0], [width, wall, 0, H + wall / 2], [width, wall, 0, -H - wall / 2], [width, 0.08, 0, 0.1]];
  for (let i = 1; i <= bars; i++) parts.push([0.09, height, -W + width * i / (bars + 1), 0]);
  for (const [w, h, x, y] of parts) { const m = new Mesh(new BoxGeometry(w, h, 0.05), unseen); m.position.set(x, y, 0); m.castShadow = true; m.userData.effect = true; frame.add(m); }
  light.updateWorldMatrix(true, false); light.target.updateWorldMatrix(true, false);
  const from = new Vector3().setFromMatrixPosition(light.matrixWorld), to = new Vector3().setFromMatrixPosition(light.target.matrixWorld);
  frame.position.copy(to).lerp(from, near); frame.lookAt(from); return frame;
}

/** Swap colour, normal and roughness maps for flat 1x1 stand-ins, so steps 1 to 3 can be switched without compiling a new shader. */
export function mapSwitch(scene) {
  const dot = (r, g, b, space) => { const t = new DataTexture(new Uint8Array([r, g, b, 255]), 1, 1); if (space) t.colorSpace = space; t.needsUpdate = true; return t; };
  const flatNormal = dot(128, 128, 255), kept = [], seen = new Set();
  const average = (t, space) => { const d = t?.image?.data; if (!d) return dot(200, 128, 0, space); let r = 0, g = 0, b = 0, n = 0; for (let i = 0; i < d.length; i += 388) { r += d[i]; g += d[i + 1]; b += d[i + 2]; n++; } return dot(r / n, g / n, b / n, space); };
  scene.traverse((o) => { for (const m of [o.material].flat()) if (m?.isMeshStandardMaterial && m.map && m.normalMap && m.roughnessMap && !seen.has(m)) {
    seen.add(m); kept.push({ m, map: m.map, normal: m.normalMap, orm: m.roughnessMap, flat: average(m.map, SRGBColorSpace), even: average(m.roughnessMap), packed: m.metalnessMap === m.roughnessMap, ao: m.aoMap === m.roughnessMap });
  } });
  return {
    noise(on) { for (const k of kept) k.m.map = on ? k.map : k.flat; },
    normal(on) { for (const k of kept) k.m.normalMap = on ? k.normal : flatNormal; },
    rough(on) { for (const k of kept) { const t = on ? k.orm : k.even; k.m.roughnessMap = t; if (k.packed) k.m.metalnessMap = t; if (k.ao) k.m.aoMap = t; } },
  };
}
