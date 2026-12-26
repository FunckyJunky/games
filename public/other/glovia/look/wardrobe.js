// wardrobe.js: Glovia's bodies and what can be coloured on each. A new body: add a line here, its model as cabin/body/<key>.bin (locked) and its line in KIND of cabin/puppet.js.
// A new look (a set of colours) is one line in LOOKS. The settings under "Glovia's appearance" are made from this list.
// Every body has a few outfits: what can be coloured on each, with its first colours. 'hero' and 'swim' are painted on in cabin/suits.js.
const SKIN = ['skin', 'Body colour', '#ffffff'];   // white: as she was made
const HERO = { n: 'Superhero', parts: [['a', 'Suit', '#e8808f'], ['b', 'Collar, gloves and boots', '#fff1e0'], ['c', 'Hearts, belt and edges', '#f2b84b'], SKIN] }, SWIM = { n: 'Swimsuit', parts: [['a', 'Swimsuit', '#6fbfb4'], ['b', 'Dots', '#fff6e6'], ['c', 'Bow and edges', '#f08a78'], SKIN] };

export const BODIES = {
  grace: { n: 'Doll with a skirt', fits: { skirt: { n: 'Top and skirt', parts: [['skirt', 'Skirt', '#74494f'], ['under', 'Under part', '#4a3036'], ['top', 'Top', '#74494f'], SKIN] }, hero: HERO, swim: SWIM } },
  doll: { n: 'Doll in a suit', fits: { suit: { n: 'Suit', parts: [['suit', 'Suit', '#4f6f74'], ['legs', 'Legs', '#3f565f'], SKIN] }, hero: HERO, swim: SWIM } },
  tory: { n: 'Tory', fits: {
    magic: { n: 'Magic dress of light', parts: [['a', 'Dots of light', '#ff93d4'], ['b', 'Other dots', '#8fa8ff'], SKIN] },
    swing: { n: 'Pink swing dress', parts: [['a', 'Dress', '#dd9294'], ['b', 'Shorts under it', '#fff5ea'], SKIN] },
    ruffle: { n: 'Dress with frills', parts: [['a', 'Dress', '#eda9cc'], ['b', 'Shorts under it', '#fff5fa'], ['c', 'Buttons', '#fbe3ef'], SKIN] },
    frill: { n: 'Dress with a frilled collar', parts: [['a', 'Dress', '#eb9fb6'], ['b', 'Shorts under it', '#fff5f8'], SKIN] },
    dress: { n: 'Dress with daisies', parts: [['a', 'Dress', '#8fb8d8'], ['b', 'Daisies and lace', '#fffaf0'], ['c', 'Ribbon', '#f2b84b'], SKIN] },
    cardigan: { n: 'Cardigan with hearts', parts: [['a', 'Cardigan', '#e79aa6'], ['b', 'Hearts and edges', '#fff3e4'], ['c', 'Shirt', '#fff8ee'], ['d', 'Trousers', '#8ea9c9'], SKIN] },
    dungarees: { n: 'Dungarees and jumper', parts: [['a', 'Dungarees', '#6d93bf'], ['b', 'Jumper', '#fff2dd'], ['c', 'Stripes and heart', '#ea8b86'], ['d', 'Stitches', '#f4c75c'], SKIN] } } }
};
export const fitOf = (body, own = {}) => BODIES[body].fits[own?.outfit] ? own.outfit : (body == 'tory' ? 'swing' : Object.keys(BODIES[body].fits)[0]), partsOf = (body, own) => BODIES[body].fits[fitOf(body, own)].parts;
// a look is a set of colours: { outfit: 'hero', hero_a: '#rrggbb', ... } with a name, as a button in the settings
export const LOOKS = { grace: {}, doll: {}, tory: {} };
// outfits with loose cloth, for the test with thin fabric
export const LOOSE = { grace: ['skirt', 'hero'], doll: [], tory: ['swing', 'ruffle', 'frill'] };
// the painted outfits keep their colours apart (hero.a, swim.a), so that a change in one leaves the other alone
export const keyOf = (fit, k) => k.length == 1 ? fit + '_' + k : k;
export const colours = (body, own = {}) => { const fit = fitOf(body, own); return { outfit: fit, lit: own?.[fit + '_lit'] ? 1 : 0, ...Object.fromEntries(partsOf(body, own).map(([k, , d]) => { const v = own?.[keyOf(fit, k)]; return [k, /^#[\da-f]{6}$/i.test(v) ? v : d]; })) }; };
/** a colour in plain words, for what she knows about herself */
export function colourName(h) { const [r, g, b] = [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16) / 255), M = Math.max(r, g, b), m = Math.min(r, g, b), d = M - m, l = (M + m) / 2; if (d < .07) return l < .16 ? 'black' : l > .86 ? 'white' : l < .45 ? 'dark grey' : 'grey'; const q = ((M == r ? (g - b) / d : M == g ? 2 + (b - r) / d : 4 + (r - g) / d) * 60 + 360) % 360, n = q < 12 || q > 342 ? (l < .4 ? 'wine red' : l > .72 ? 'pink' : 'red') : q < 42 ? (l < .4 ? 'brown' : 'orange') : q < 68 ? 'yellow' : q < 165 ? 'green' : q < 195 ? 'teal' : q < 255 ? 'blue' : q < 292 ? 'purple' : 'pink'; return (n == 'wine red' ? l < .2 ? 'dark ' : '' : l < .32 ? 'dark ' : l > .72 && n != 'pink' ? 'light ' : '') + n; }
// her hair: the styles themselves are made in cabin/hair.js (MAKE)
export const HAIRS = { long: 'Long', wavy: 'Long waves', curly: 'Curls', bob: 'Bob', pixie: 'Short', tail: 'Ponytail', braids: 'Two braids', bun: 'Bun', none: 'No hair' }, HAIRLOOK = { smooth: "Doll's hair", fine: 'Fine hair' }, HAIR0 = { look: 'smooth', style: 'wavy', color: '#7a3b22', tips: '#a85a30', len: 1, move: 1 };
// Tory has hair of her own besides (kept apart as tlook, so that the dolls keep theirs)
export const hairLooks = body => body == 'tory' ? { own: 'Her own hair', ...HAIRLOOK } : HAIRLOOK;
export const hairOf = (o = {}, body = '') => { const h = { ...HAIR0 }, c = /^#[\da-f]{6}$/i; if (HAIRS[o?.style]) h.style = o.style; if (HAIRLOOK[o?.look]) h.look = o.look; if (body == 'tory') h.look = hairLooks(body)[o?.tlook] ? o.tlook : 'own'; for (const k of ['color', 'tips']) if (c.test(o?.[k])) h[k] = o[k]; for (const k of ['len', 'move']) if (o?.[k] >= 0 && o[k] <= 2) h[k] = +o[k]; return h; };
// her eyes (cabin/eyes.js)
export const EYES0 = { on: 1, color: '#5f7f52', lash: 1, blink: 1, open: 1 }, eyesOf = (o = {}) => { const e = { ...EYES0 }; if (/^#[\da-f]{6}$/i.test(o?.color)) e.color = o.color; for (const k of ['on', 'lash']) if (o?.[k] != null) e[k] = o[k] ? 1 : 0; if (o?.blink >= 0 && o.blink <= 2) e.blink = +o.blink; if (o?.open >= .4 && o.open <= 1) e.open = +o.open; return e; };
