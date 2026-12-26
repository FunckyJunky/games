// wardrobe.js: Glovia's bodies and what can be coloured on each. A new body: add a line here, its model as cabin/body/<key>.bin (locked) and its line in KIND of cabin/puppet.js.
// A new look (a set of colours) is one line in LOOKS. The settings under "Glovia's appearance" are made from this list.
export const BODIES = {
  grace: { n: 'Doll with a skirt', parts: [['skirt', 'Skirt', '#74494f'], ['under', 'Under part', '#4a3036'], ['top', 'Top', '#74494f']] },
  doll: { n: 'Doll in a suit', parts: [['suit', 'Suit', '#4f6f74'], ['legs', 'Legs', '#3f565f']] }
};
export const LOOKS = { grace: {}, doll: {} };   // e.g. grace: { night: { n: 'Night', c: { skirt: '#1f2a44', under: '#10141f', top: '#1f2a44' } } }
export const colours = (body, own = {}) => Object.fromEntries(BODIES[body].parts.map(([k, , d]) => [k, /^#[\da-f]{6}$/i.test(own?.[k]) ? own[k] : d]));
/** a colour in plain words, for what she knows about herself */
export function colourName(h) { const [r, g, b] = [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16) / 255), M = Math.max(r, g, b), m = Math.min(r, g, b), d = M - m, l = (M + m) / 2; if (d < .07) return l < .16 ? 'black' : l > .86 ? 'white' : l < .45 ? 'dark grey' : 'grey'; const q = ((M == r ? (g - b) / d : M == g ? 2 + (b - r) / d : 4 + (r - g) / d) * 60 + 360) % 360, n = q < 12 || q > 342 ? (l < .4 ? 'wine red' : l > .72 ? 'pink' : 'red') : q < 42 ? (l < .4 ? 'brown' : 'orange') : q < 68 ? 'yellow' : q < 165 ? 'green' : q < 195 ? 'teal' : q < 255 ? 'blue' : q < 292 ? 'purple' : 'pink'; return (n == 'wine red' ? l < .2 ? 'dark ' : '' : l < .32 ? 'dark ' : l > .72 && n != 'pink' ? 'light ' : '') + n; }
// her hair: the styles themselves are made in cabin/hair.js (MAKE)
export const HAIRS = { long: 'Long', wavy: 'Long waves', curly: 'Curls', bob: 'Bob', pixie: 'Short', tail: 'Ponytail', braids: 'Two braids', bun: 'Bun', none: 'No hair' }, HAIR0 = { style: 'wavy', color: '#7a3b22', tips: '#a85a30', len: 1, move: 1 };
export const hairOf = (o = {}) => { const h = { ...HAIR0 }, c = /^#[\da-f]{6}$/i; if (HAIRS[o?.style]) h.style = o.style; for (const k of ['color', 'tips']) if (c.test(o?.[k])) h[k] = o[k]; for (const k of ['len', 'move']) if (o?.[k] >= 0 && o[k] <= 2) h[k] = +o[k]; return h; };
