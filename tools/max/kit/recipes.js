/**
 * recipes.js - twelve worked examples. They are starting points, not a menu: a style that is not here is made from
 * the same parts, and one that is here should still be bent to fit the scene. Recipe settings: see recipe.js.
 * Each entry also says what the recipe alone cannot do, which is usually where a style is won or lost.
 */

/** Hand-painted animation. Also needs: a painted sky (paintSky), greener or bluer shadows than you expect, tufts and dabs instead of flat lawns. */
export const painted = {
  name: 'Hand-painted',
  light: { tones: [{ multiply: '#6f7fb4' }, { at: 0.1, multiply: '#c9c6de' }, { at: 0.42 }], soft: 0.05, ragged: 0.45, raggedSize: 30, fill: 0.2, stain: 0.35, rim: { color: '#fff4cf', width: 0.22, amount: 0.35 } },
  colour: { saturation: 1.12, background: ['#4d8fd0', '#a9d8ee', '#f5efd6'], distance: { color: '#cfe6ee', from: 1.5, to: 6, amount: 0.6 } },
  lines: { color: null, width: 1.2, vary: 0.6, crease: 0.35, amount: 0.8 },
  marks: [{ kind: 'strokes', on: 'all', size: 15, angle: 35, amount: 0.38 }],
  print: { paint: 2 },
};

/** Ink wash. Also needs: a great deal of empty paper, one accent colour at most, soft layered hills far away. Repaint most things to greys. */
export const inkWash = {
  name: 'Ink wash',
  light: { tones: [{ replace: '#2a2829', amount: 0.86 }, { at: 0.12, replace: '#837d74', amount: 0.8 }, { at: 0.5, replace: '#e9e1cf', amount: 0.86 }], soft: 0.22, ragged: 0.9, raggedSize: 46, fill: 0.34, own: 0.8, stain: 0 },
  colour: { saturation: 0.55, background: '#efe8d8', distance: { color: '#efe8d8', from: 0.95, to: 2.6 } },
  lines: { color: '#171517', width: 2.6, vary: 0.95, varySize: 60, dry: 0.75, wobble: 1.6, crease: 0.45 },
  marks: [{ kind: 'wash', on: 'all', size: 34, amount: 0.4 }],
  surface: { kind: 'paper', amount: 0.45, color: '#fdf8ea', bleed: 1.4, edge: 0.25 },
};

/** Printed comic. Also needs: bold flat colours, a graphic backdrop, lettering or speed lines if the scene has action. */
export const comic = {
  name: 'Comic print',
  light: { tones: [{ multiply: '#5b3a94' }, { at: 0.1, multiply: '#e58aa6' }, { at: 0.42 }], soft: 0.012, stain: 0.1, highlight: { size: 0.45 } },
  colour: { saturation: 1.45, contrast: 1.08, background: ['#ff3f8e', '#ff9a3d', '#ffd84d'] },
  lines: { color: '#1a0f2e', width: 3, vary: 0.55, crease: 0.9 },
  marks: [{ kind: 'dots', on: 'shade', size: 5.5, angle: 25, reach: 0.62, amount: 0.55 }, { kind: 'hatch', on: 'shade', size: 5, reach: 0.16, color: '#1a0f2e', amount: 0.75, angle: 50 }],
  print: { inks: ['#00b3e6', '#f0147f', '#ffe11a', '#1a0f2e'], paper: '#fff8e8', shift: 1.6 },
};

/** Watercolour. Also needs: light, clean colours and white left showing. Dark, heavy scenes have to be repainted first. */
export const watercolour = {
  name: 'Watercolour',
  light: { tones: [{ multiply: '#93a3cf' }, { at: 0.12, multiply: '#dde3f2' }, { at: 0.55 }], soft: 0.12, ragged: 0.9, raggedSize: 38, fill: 0.3, stain: 0.2 },
  colour: { saturation: 1.2, lift: 0.5, background: '#fbf8f0', distance: { color: '#fbf8f0', from: 1.1, to: 4, amount: 0.9 } },
  lines: { color: '#4b4650', width: 1, vary: 0.8, dry: 0.45, wobble: 1.2, crease: 0.4, amount: 0.7 },
  marks: [{ kind: 'wash', on: 'all', size: 34, amount: 0.42 }],
  surface: { kind: 'paper', amount: 0.42, color: '#fffdf6', bleed: 3, edge: 0.75 },
};

/** Pencil. All tone comes from the hatching, so `own` lets dark objects be drawn dark. */
export const pencil = {
  name: 'Pencil sketch',
  light: { tones: [{ replace: '#f6f2e8', amount: 1 }, { at: 0.5, replace: '#f6f2e8', amount: 1 }], stain: 0 },
  colour: { saturation: 0, background: '#f6f2e8' },
  lines: { color: '#38353a', width: 1.1, vary: 0.7, wobble: 1.6, repeat: 2, dry: 0.35, crease: 0.8 },
  marks: [{ kind: 'cross', on: 'shade', size: 4.6, angle: 38, reach: 0.66, own: 0.55, color: '#3b383d', amount: 0.86 }],
  surface: { kind: 'paper', amount: 0.7 },
  movement: { boil: 0 },
};

/** Low-poly. The look is in the shapes: run facet() from shapes.js on everything first. */
export const lowPoly = {
  name: 'Low-poly',
  light: { tones: [{ multiply: '#6d6fae' }, { at: 0.22, multiply: '#a7a4cc' }, { at: 0.5, multiply: '#dcd5e2' }, { at: 0.78 }], soft: 0.3, stain: 0.5 },
  colour: { saturation: 1.12, background: ['#7cc3e8', '#f7e3c4'], distance: { color: '#d9e6ea', from: 1.4, to: 6 } },
  shape: { facet: 0.35 },
};

/** Risograph: two or three spot inks, grain, plates that miss. Choose inks so that one of them is the brand or subject colour. */
export const riso = {
  name: 'Risograph',
  light: { tones: [{ multiply: '#5a5f8c' }, { at: 0.1, multiply: '#b4b0c6' }, { at: 0.45 }], soft: 0.16, stain: 0 },
  colour: { background: '#f8eeda' },
  print: { inks: ['#ff5f52', '#ffb511', '#2b50a1'], paper: '#f8f1e2', screen: { kind: 'grain', size: 4.5, amount: 0.85 }, shift: 2 },
  surface: { kind: 'paper', amount: 0.35 },
};

/** Early console. Also needs: few, large shapes; movement stepped to 12 frames a second; a palette chosen for this scene. */
export const pixel = {
  name: 'Fat pixels',
  light: { tones: [{ multiply: '#574b86' }, { at: 0.12, multiply: '#b792ad' }, { at: 0.5 }], soft: 0.02 },
  colour: { saturation: 1.15, palette: ['#1a1c2c', '#5d275d', '#b13e53', '#ef7d57', '#ffcd75', '#a7f070', '#38b764', '#257179', '#29366f', '#3b5dc9', '#41a6f6', '#73eff7', '#f4f4f4', '#94b0c2', '#566c86', '#333c57'], background: ['#29366f', '#3b5dc9'] },
  lines: { color: null, width: 1, vary: 0, crease: 0.4 },
  print: { pixel: 4, dither: 0.55, jitter: true },
};

/** Clay. Run lumpy() from shapes.js on the models, use soft shadows, and move everything on twos. */
export const clay = {
  name: 'Clay',
  light: { tones: [{ multiply: '#6b5a72' }, { at: 0.3, multiply: '#b9a3ad' }, { at: 0.62 }], soft: 0.5, stain: 0.6, rim: { color: '#ffe9d2', width: 0.45, amount: 0.22 } },
  colour: { saturation: 1.1, background: ['#f0c9a4', '#e79a7c'] },
  surface: { relief: { amount: 0.5, size: 0.035 } },
  shape: { lumpy: 0.02 },
};

/** Cut paper. White cut edges, no outlines inside, real shadows between layers. Flat, layered scenery suits it best. */
export const cutPaper = {
  name: 'Cut paper',
  light: { tones: [{ multiply: '#8379a3' }, { at: 0.16 }], soft: 0.05, stain: 0.15 },
  colour: { saturation: 0.95, background: ['#f4d9b8', '#e8a98c'] },
  lines: { color: '#fffaf0', width: 2.4, vary: 0.25, crease: 0, depth: 0.6 },
  surface: { kind: 'paper', amount: 1, size: 1.3 },
};

/** Voxel. The look is in the shapes: run voxelize() from shapes.js. */
export const voxel = {
  name: 'Voxel',
  light: { tones: [{ multiply: '#6a68a4' }, { at: 0.15, multiply: '#b6b1d2' }, { at: 0.5, multiply: '#e6e0ea' }, { at: 0.8 }], soft: 0.03, stain: 0.35 },
  colour: { saturation: 1.15, background: ['#8fd3f0', '#e8f6f3'] },
  lines: { color: null, width: 1, vary: 0, outline: 0.5, crease: 0.35, amount: 0.55 },
  shape: { voxelize: 0.08 },
};

/** Blueprint. Everything becomes line, so what matters is which edges are drawn: raise or lower creaseAngle until it reads. */
export const blueprint = {
  name: 'Blueprint',
  light: { tones: [{ replace: '#d9d9d9', amount: 1 }, { at: 0.12, replace: '#ffffff', amount: 1 }], soft: 0.01, stain: 0 },
  colour: { saturation: 0, background: '#ffffff' },
  lines: { color: '#000000', width: 1.3, vary: 0.15, crease: 1, creaseAngle: 25 },
  marks: [{ kind: 'hatch', on: 'shade', size: 7, angle: 45, reach: 0.12, color: '#6a6a6a', amount: 0.7 }],
  print: { inks: ['#eaf4ff'], paper: '#1d4f91', grain: 0.03 },
  surface: { kind: 'paper', amount: 0.5 },
};
