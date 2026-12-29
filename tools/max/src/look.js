// look.js: how it is drawn. A night illustration in gouache and brush ink, like the cover of an adult comic.
// Light: three tones with a slightly ragged brush step; the shade is violet, never black. Colour: plum room, orange lamp, mint screen, one red.
// Lines: dark plum brush, thick and thin. Marks: a few dry strokes. Print: a soft glow from lamp, screen and window. Movement: lines breathe.
export const look = { name: 'Nachtgouache',
  light: { tones: [{ multiply: '#5a4f9a' }, { at: .16, multiply: '#a99bd0' }, { at: .43, multiply: '#f3e6ea' }, { at: .74, multiply: '#fff3d6' }], soft: .035, ragged: .35, raggedSize: 34, fill: .3, stain: .5, exposure: .78, rim: { color: '#9dffce', width: .2, amount: .22 } },
  colour: { saturation: 1.16, contrast: 1.04, background: '#2a2050' },
  lines: { color: '#1f1433', width: 2.1, vary: .65, varySize: 46, crease: .5, wobble: .3 },
  marks: [{ kind: 'strokes', on: 'all', size: 17, angle: 32, amount: .22 }],
  print: { glow: { amount: .5, size: 26, from: .8 }, vignette: .3 }, movement: { boil: 0 } };
