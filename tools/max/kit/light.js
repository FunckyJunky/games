/**
 * light.js - one clear light, the way an illustrator would choose it. Works with both engines.
 *
 *   const undo = keyLight({ renderer, scene, camera });                        // upper left, a little in front
 *   const undo = keyLight({ renderer, scene, camera, from: [0.8, 0.9, -0.3], color: '#ffd9a0' });
 *
 * Tones come from light and dark, so a scene that is lit evenly from everywhere has nothing to simplify, and one
 * whose only sun is blocked by its own walls falls into the darkest tone as a whole. This puts a strong light where
 * it reaches what the camera sees, fits its shadow to the scene, and switches off the other suns.
 *
 * from    [right, up, towards the camera], seen from the camera. Side light shows form, front light flattens.
 * lamps   true keeps point and spot lights: they make pools of light and stain what they touch.
 * An object with userData.style = { shadow: false } keeps its own shadow settings.
 * walls   true lets very large things (walls, ceilings, ground) block the light. By default they do not when the
 *         camera is among them, so rooms are lit as if the fourth wall were missing, like a stage set.
 */
import { DirectionalLight, PCFShadowMap, Vector3 } from 'three';
import { measure } from './recipe.js';

export function keyLight({ renderer = null, scene, camera, from = [-0.65, 1, 0.6], color = '#ffffff', intensity = 3, lamps = true, walls = false, mapSize = 2048 } = {}) {
  const { boxes, centre, radius, inside } = measure(scene, camera), back = [], reach = radius * 1.08;
  scene.traverseVisible((o) => { if (o.isLight && (o.isDirectionalLight || (!lamps && (o.isSpotLight || o.isPointLight)))) { o.visible = false; back.push(() => { o.visible = true; }); } });
  for (const { o, huge } of boxes) {
    if (huge && inside && !walls && o.castShadow) { o.castShadow = false; back.push(() => { o.castShadow = true; }); }
    if (o.userData.style?.shadow === false) continue;
    if (!o.castShadow && !huge && ![o.material].flat().some((m) => m?.transparent)) { o.castShadow = true; back.push(() => { o.castShadow = false; }); }
    if (!o.receiveShadow) { o.receiveShadow = true; back.push(() => { o.receiveShadow = false; }); }
  }

  const e = camera.matrixWorld.elements, right = new Vector3(e[0], 0, e[2]).normalize(), near = new Vector3(e[8], 0, e[10]);
  if (near.length() < 0.05) near.set(-e[4], 0, -e[6]); near.normalize();
  const light = new DirectionalLight(color, intensity);
  light.position.copy(centre).addScaledVector(new Vector3().addScaledVector(right, from[0]).addScaledVector(near, from[2]).add(new Vector3(0, from[1], 0)).normalize(), reach * 2.5);
  light.target.position.copy(centre); light.name = 'key'; light.userData.key = true; light.castShadow = true;
  Object.assign(light.shadow.camera, { left: -reach, right: reach, top: reach, bottom: -reach, near: reach * 0.2, far: reach * 6 });
  light.shadow.mapSize.set(mapSize, mapSize); light.shadow.bias = -0.0004; light.shadow.normalBias = reach / mapSize * 5; light.shadow.radius = 2.5;
  scene.add(light, light.target);
  back.push(() => { light.removeFromParent(); light.target.removeFromParent(); light.shadow.dispose(); });
  if (renderer) { const was = [renderer.shadowMap.enabled, renderer.shadowMap.type]; renderer.shadowMap.enabled = true; renderer.shadowMap.type = PCFShadowMap; back.push(() => { [renderer.shadowMap.enabled, renderer.shadowMap.type] = was; }); }
  return Object.assign(() => back.reverse().forEach((f) => f()), { light });
}
