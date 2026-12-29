// looks.js: the three drawing styles that were chosen, made with the stylized-3d kit (kit/)
import { riso, pencil } from './kit/recipes.js';
const room = (S, wall, panel, floor) => S.scene.traverse((o) => { if (o.name === 'wall') o.material.color.set(wall); if (o.name === 'panel' || o.name === 'rail') o.material.color.set(panel); if (o.name === 'floor') o.material.color.set(floor); });
const lampPower = (S, k, glow = 1) => { S.spot.intensity *= k; S.glow.intensity *= glow; };
const grey = (S, f) => { const seen = new Set(); S.scene.traverse((o) => { if (!o.isMesh) return; for (const m of [o.material].flat()) { if (seen.has(m)) continue; seen.add(m); if (!m.vertexColors && m.color && !m.map) f(m, o.name); } }); };
export const looks = {
  // pencil: every tone is made of hatching
  potlood: { from: [.42, .72, .95], tone: { iris: '#8f8b90', paper: '#f6f2e8', ink: '#2e2b30', screen: ['#ffffff', '#dcd8ce'], photo: 'grayscale(1) contrast(1.25)' }, before(S) { room(S, '#e9e6dd', '#cfcac0', '#bdb7ab'); lampPower(S, .2, .2); }, recipe: { ...pencil, lines: { ...pencil.lines, color: '#2e2b30', width: 1.15 } } },
  // film noir in ink: black, white and one yellow
  noir: { from: [.80, .75, .80], tone: { iris: '#8d8a86', paper: '#f8f3e8', ink: '#0d0c10', screen: ['#ffffff', '#cfcac0'], photo: 'grayscale(1) contrast(1.35)' }, before(S) { room(S, '#3a3a3e', '#2a2a2d', '#1c1c1e'); lampPower(S, .3, .2); grey(S, (m, n) => { const h = {}; m.color.getHSL(h); if (!/pencil|seal|clip/.test(n)) m.color.setHSL(0, 0, h.l); }); },
    recipe: { name: 'Film noir', light: { tones: [{ replace: '#0d0c10', amount: .97 }, { at: .12, replace: '#a8a49e', amount: .6 }, { at: .42, replace: '#f8f3e8', amount: .72 }], soft: .015, ragged: .35, raggedSize: 22, fill: .22, stain: 0, own: .5, rim: { color: '#f6f1e6', width: .2, amount: .9 } }, colour: { saturation: 0, contrast: 1.12, keep: ['cardigan'], background: '#2a2a2d' }, lines: { color: '#0d0c10', width: 2.2, vary: .85, dry: .2, crease: .5 }, marks: [{ kind: 'hatch', on: 'shade', size: 6, angle: 52, reach: .5, color: '#0d0c10', amount: .75 }], surface: { kind: 'paper', amount: .25, color: '#fbf6ea' } } },
  // risograph: three inks with grain on cream paper
  riso: { tone: { iris: '#7ea0cf', mouth: '#4a1c33', paper: '#f8f1e2', ink: '#2b50a1', screen: ['#dfe9f2', '#9db6dc'], photo: 'contrast(1.1)' }, before(S) { room(S, '#f0d9c6', '#e7a89c', '#d98f86'); lampPower(S, .2, .2); }, recipe: { ...riso, print: { ...riso.print, screen: { kind: 'grain', size: 3.2, amount: .75 }, shift: 1.6 } } },
};
