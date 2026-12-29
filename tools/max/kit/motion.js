/**
 * motion.js - movement that fits a drawing. Only for things that already move; the camera and the controls stay smooth.
 *
 *   const held = holdPoses([hero, bird], 12);        // 12 drawings a second: "on twos", the classic rhythm of drawn animation
 *   const trail = ghosts(hero, { colors: ['#00d8e8', '#ff1f8f'] });
 *   renderer.setAnimationLoop((ms) => { moveThings(ms); trail.update(ms); held.before(ms); style.render(); held.after(); });
 *
 * People who ask their system for less motion get no ghosts; `calm` tells you, so you can hold back too.
 */
import { DoubleSide, Matrix4, Mesh, MeshBasicMaterial, Vector3 } from 'three';

export const calm = matchMedia('(prefers-reduced-motion: reduce)').matches;

/** Shows each pose for a moment instead of gliding, without touching the code that animates it. */
export function holdPoses(objects, fps = 12) {
  let nodes = null, beat = -1;
  const read = (o) => [o.position.clone(), o.quaternion.clone(), o.scale.clone()];
  const write = (o, [p, q, s]) => { o.position.copy(p); o.quaternion.copy(q); o.scale.copy(s); };
  return {
    before(ms = performance.now()) {
      if (!nodes) { nodes = []; for (const root of objects) root.traverse((o) => nodes.push({ o })); }
      const now = Math.floor(ms / 1000 * fps), tick = now !== beat; beat = now;
      for (const n of nodes) { n.live = read(n.o); if (tick || !n.held) n.held = n.live; else write(n.o, n.held); }
    },
    after() { for (const n of nodes ?? []) write(n.o, n.live); },
  };
}

/** Flat colour copies that trail behind a fast object, in place of motion blur. They vanish when it slows down. */
export function ghosts(object, { colors = ['#00cfe6', '#ff2a8a'], delay = 70, speed = 1.2 } = {}) {
  const parts = []; object.traverse((o) => { if (o.isMesh && !o.isSkinnedMesh) parts.push(o); });
  let root = object; while (root.parent) root = root.parent;
  const sets = colors.map((color) => {
    const material = new MeshBasicMaterial({ color, side: DoubleSide, transparent: true, depthWrite: false, polygonOffset: true, polygonOffsetFactor: 6, polygonOffsetUnits: 600 });
    return parts.map((o) => { const m = new Mesh(o.geometry, material); m.matrixAutoUpdate = false; m.visible = false; m.userData = { style: { skip: true }, effect: true }; m.renderOrder = -1; root.add(m); return m; });
  });
  const past = [], at = new Vector3();
  return {
    update(ms = performance.now()) {
      object.updateWorldMatrix(true, true);
      past.push({ ms, at: at.setFromMatrixPosition(object.matrixWorld).clone(), poses: parts.map((o) => new Matrix4().copy(o.matrixWorld)) });
      while (past.length > 2 && ms - past[0].ms > delay * (colors.length + 1)) past.shift();
      const last = past.at(-1), before = past.find((p) => last.ms - p.ms < 90) ?? past[0], pace = last.at.distanceTo(before.at) / Math.max(0.016, (last.ms - before.ms) / 1000);
      sets.forEach((set, i) => {
        const pose = [...past].reverse().find((p) => ms - p.ms >= delay * (i + 1)) ?? past[0], shown = !calm && pace > speed;
        set.forEach((m, k) => { m.visible = shown && parts[k].visible; if (shown) { m.geometry = parts[k].geometry; m.matrix.copy(pose.poses[k]); m.matrixWorldNeedsUpdate = true; } });
      });
    },
    dispose() { for (const set of sets) { set[0]?.material.dispose(); set.forEach((m) => m.removeFromParent()); } },
  };
}
