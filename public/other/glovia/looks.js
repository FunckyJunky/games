// looks.js: everything about how Glovia looks, in one panel over the lower half of the screen, so that the change is seen at once above it.
// The list below is the whole panel: one line per setting. app.js gives apply(), which passes the values on to the drawings in look/.
import { STYLES } from './look/styles.js';
const styles = Object.entries(STYLES).map(([k, s]) => [k, s.n, s.c]);
// key, kind, name, default, then: range [min, max, step, how it is written] | choices [[value, name, colours]]
const pct = v => Math.round(v * 100) + '%', pc = [0, 2, .05, pct];
export const TABS = [
  ['her', 'Glovia', 'talkv', [
    ['scene', 'pick', 'Behind her', 'stars', [['night', 'Night', ['#07060b', '#120f1a']], ['stars', 'Stars', ['#080a16', '#c9d6ff']], ['aurora', 'Aurora', ['#0a4a38', '#4b2a8a']], ['mist', 'Mist', ['#2a2833', '#77706a']], ['dawn', 'Dawn', ['#1b1a3a', '#c4684a']], ['embers', 'Embers', ['#1a0a05', '#ff7a2a']]]],
    ['sceneK', 'range', 'How strong', 1, pc], ['sceneV', 'range', 'How fast it moves', 1, [0, 3, .05, pct]], ['water', 'on', 'Still water below her', true],
    ['finish', 'pick', 'Her dots are made of', 'pearl', [['pearl', 'Pearl', ['#fff', '#b8a48c']], ['glass', 'Glass', ['#eaf6ff', '#4a6a8a']], ['metal', 'Metal', ['#fff3d0', '#6a4a20']], ['wax', 'Wax', ['#ffdca0', '#d08a4a']], ['clay', 'Clay', ['#d8a888', '#8a5a48']], ['light', 'Light', ['#fff', '#ffcf80']]]],
    ['beadSize', 'range', 'Size of the dots', 1, [.5, 1.8, .05, pct]], ['figure', 'range', 'Size of her figure', 1, [.6, 1.3, .05, pct]], ['glow', 'range', 'Glow', 1, [0, 2.5, .05, pct]], ['move', 'range', 'How lively she moves', 1, [.2, 2.5, .05, pct]],
    ['ownHue', 'on', 'My own colour, not the hour of the day', false], ['hue', 'hue', 'Colour', 35, [0, 360, 1, v => '']], ['sat', 'range', 'How colourful', .8, [0, 1, .05, pct]], ['px', 'range', 'Big pixels', 0, [0, 6, 1, v => v ? String(v) : 'Off']], ['halo', 'on', 'Ring while she listens', true]]],
  ['cot', 'Cottage', 'talkv', [
    ['cottage', 'on', 'You see her at home', false], ['house', 'pick', 'Her home', 'cabin', [['cabin', 'Log cabin', ['#8a5a30', '#d9a23c']], ['cottage', 'Irish cottage', ['#6a7a5a', '#b5382a']]]], ['cstyle', 'pick', 'Irish cottage drawn as', 'real', styles], ['fireK', 'range', 'How high the fire burns', 1, [.3, 1.8, .05, pct]], ['voiceK', 'range', 'How much the fire follows her voice', 1, [0, 2, .05, pct]], ['sparkK', 'range', 'Sparks', 1, [0, 3, .1, pct]],
    ['lampK', 'range', 'Lamp and candle', 1, [0, 2, .05, pct]], ['loose', 'range', 'Dots that drift away', 1, [0, 4, .1, pct]], ['selfmove', 'on', 'She moves by herself when it is quiet', true]]],
  ['people', 'People', 'peoplev', [
    ['style', 'pick', 'Drawn as', 'real', styles], ['count', 'range', 'Lanterns on the water', 24, [3, 24, 1, v => String(v)]], ['light', 'range', 'Candlelight', 1, [.3, 1.8, .05, pct]], ['mirror', 'range', 'Reflections', 1, [0, 1.6, .05, pct]], ['ripple', 'range', 'Ripples', 1, [0, 2.5, .05, pct]], ['sway', 'range', 'Bobbing', 1, [0, 3, .05, pct]], ['fog', 'range', 'Mist', 1, [0, 3, .05, pct]], ['names', 'on', 'Names on the water', true], ['sparks', 'on', 'Sparks: one for every day together', true]]],
  ['journal', 'Journal', 'lifev', [
    ['when', 'pick', 'Light on the desk', 'auto', [['auto', 'By the hour', ['#fff0d6', '#2a1a4a']], ['day', 'Daylight', ['#fff6e0', '#f0d8a8']], ['lamp', 'Lamp', ['#ffb468', '#3a1a08']]]], ['lamp', 'range', 'Brightness', 1, [.5, 1.6, .05, pct]],
    ['cover', 'pick', 'Leather', '#8a2a1c', [['#8a2a1c', 'Red', ['#8a2a1c']], ['#5a3a22', 'Brown', ['#5a3a22']], ['#1f3f5a', 'Sea blue', ['#1f3f5a']], ['#274a34', 'Green', ['#274a34']], ['#4a2a58', 'Plum', ['#4a2a58']], ['#26242a', 'Black', ['#26242a']]]],
    ['desk', 'pick', 'Desk', '#7a5236', [['#7a5236', 'Oak', ['#7a5236']], ['#4a2c1c', 'Walnut', ['#4a2c1c']], ['#b08a60', 'Pine', ['#b08a60']], ['#6a6a6c', 'Grey wood', ['#6a6a6c']], ['#2a2224', 'Ebony', ['#2a2224']]]],
    ['paper', 'pick', 'Paper', '#fbe3ae', [['#fbe3ae', 'Old', ['#fbe3ae']], ['#fff3da', 'Cream', ['#fff3da']], ['#ffffff', 'White', ['#ffffff']], ['#f6d8c4', 'Rose', ['#f6d8c4']], ['#dbe8ea', 'Blue', ['#dbe8ea']]]]]],
  ['map', 'Star map', 'placesv', [['starSize', 'range', 'Size of your stars', 1, [.4, 2, .05, pct]], ['twinkle', 'range', 'Twinkling', 1, [0, 4, .1, pct]], ['far', 'range', 'Far stars', 1, pc], ['air', 'range', 'Air around the earth', 1, [0, 3, .05, pct]], ['links', 'on', 'Lines between your places', true]]],
  ['picture', 'Picture', '', [
    ['bright', 'range', 'Brightness', 1, [.6, 1.5, .02, pct]], ['contrast', 'range', 'Contrast', 1, [.6, 1.5, .02, pct]], ['colour', 'range', 'Colour', 1, [0, 2, .05, pct]], ['warm', 'range', 'Warmth', 0, [0, 1, .05, pct]], ['turn', 'range', 'Turn all colours', 0, [-180, 180, 5, v => v + '°']],
    ['vignette', 'range', 'Darker edges', .15, [0, 1, .05, pct]], ['grain', 'range', 'Film grain', 0, [0, 1, .05, pct]],
    ['subSize', 'range', 'Size of the subtitles', 18, [14, 30, 1, v => String(v)]], ['subBack', 'on', 'Dark plate behind the subtitles', false], ['round', 'range', 'Round corners', 12, [0, 24, 1, v => String(v)]], ['accent', 'hue', 'Colour of buttons and marks', 8, [0, 360, 1, v => '']],
    ['quality', 'pick', 'Drawing quality, from the next time you open the app', 'auto', [['auto', 'Automatic', ['#7a7284', '#d6cfe0']], ['high', 'Best', ['#e9d9ff', '#8a5ad0']], ['low', 'Save battery', ['#274a34', '#7ac08a']]]]]]
];
export const LOOK = Object.fromEntries(TABS.flatMap(t => t[3].map(([k, , , d]) => [k, d])));
// one tap changes a lot at once; everything it does not name goes back to normal
export const SETS = [
  ['Natural', ['#0d1626', '#ffcf82', '#c9d6ff'], {}],
  ['Storybook', ['#33508a', '#e39a86', '#ffe9a0'], { style: 'painted', scene: 'dawn', finish: 'wax', glow: 1.3, paper: '#fff3da', cover: '#1f3f5a', warm: .1 }],
  ['Anime night', ['#27378f', '#ff8f7a', '#a7a8ee'], { style: 'anime', scene: 'aurora', finish: 'glass', glow: 1.5, colour: 1.15, cover: '#4a2a58', twinkle: 2 }],
  ['Old Japan', ['#16305a', '#efc9a0', '#c23b2a'], { style: 'woodblock', scene: 'mist', finish: 'clay', ownHue: true, hue: 28, sat: .7, paper: '#fff3da', cover: '#1f3f5a', desk: '#4a2c1c', grain: .25 }],
  ['Ink and paper', ['#efe8d8', '#2a2829', '#c23b2a'], { style: 'ink', scene: 'mist', finish: 'light', ownHue: true, hue: 40, sat: .18, glow: .5, paper: '#ffffff', cover: '#26242a', desk: '#6a6a6c', colour: .8, grain: .2 }],
  ['Arcade', ['#2f3a8c', '#e0563f', '#ffd873'], { style: 'pixel', px: 3, scene: 'stars', finish: 'clay', beadSize: 1.4, colour: 1.25, starSize: 1.3, cover: '#4a2a58', round: 0 }],
  ['Pop', ['#ff3f8e', '#ffd84d', '#3b2fa0'], { style: 'comic', scene: 'dawn', finish: 'metal', ownHue: true, hue: 330, sat: 1, beadSize: 1.2, colour: 1.3, contrast: 1.08, accent: 330 }],
  ['Clay stage', ['#544f8c', '#f0a070', '#ffe0a0'], { style: 'clay', scene: 'mist', finish: 'clay', beadSize: 1.5, glow: .5, cover: '#5a3a22', desk: '#b08a60', round: 22 }],
  ['Embers', ['#1a0a05', '#ff7a2a', '#ffd28a'], { scene: 'embers', finish: 'wax', ownHue: true, hue: 22, sat: .95, glow: 1.6, when: 'lamp', light: 1.25, warm: .2, desk: '#4a2c1c' }],
  ['Northern ice', ['#0a4a38', '#8ad8ff', '#eaf6ff'], { scene: 'aurora', finish: 'glass', ownHue: true, hue: 200, sat: .7, glow: 1.4, cover: '#1f3f5a', desk: '#6a6a6c', paper: '#dbe8ea', air: 1.8, accent: 200 }],
  ['Blueprint', ['#1d4f91', '#eaf4ff', '#6fa0d8'], { style: 'blueprint', scene: 'night', finish: 'light', ownHue: true, hue: 212, sat: .8, beadSize: .7, glow: .7, cover: '#1f3f5a', paper: '#dbe8ea', accent: 212 }]
];
const clean = o => Object.fromEntries(Object.entries(o || {}).filter(([k, v]) => k in LOOK && typeof v == typeof LOOK[k] && v !== LOOK[k]));
/** saved: only what differs. api: {get, save(o), apply(all, key), show(view), closed()} */
export function createLooks(box, api) {
  let mine = clean(api.get()), tab = 0, saveT = 0; const all = () => ({ ...LOOK, ...mine }), el = (t, c, x) => { const e = document.createElement(t); if (c) e.className = c; if (x != null) e.textContent = x; return e; };
  const store = () => { clearTimeout(saveT); saveT = setTimeout(() => api.save(clean(mine)), 250); }, put = (k, v) => { mine[k] = v; api.apply(all(), k); store(); };
  const swatch = c => { const s = el('i'); s.style.background = c.length > 1 ? `linear-gradient(135deg,${c.map((q, i) => `${q} ${i / c.length * 100}% ${(i + 1) / c.length * 100}%`).join()})` : c[0]; return s; };
  const head = el('div', 'lkh'), h = el('h2', '', 'Looks'), more = el('div', 'lkb'), body = el('div', 'lkbody'), tabs = el('div', 'lkt'); tabs.setAttribute('role', 'tablist');
  const btn = (x, f, c = '') => { const q = el('button', c, x); q.type = 'button'; q.onclick = f; return q; };
  more.append(btn('Surprise me', () => { const R = a => a[Math.random() * a.length | 0], o = {}; for (const t of TABS) for (const [k, kind, , d, c] of t[3]) { if (['bright', 'contrast', 'turn', 'colour', 'grain', 'quality', 'subSize', 'subBack', 'names', 'halo', 'round', 'figure', 'count', 'px', 'lamp', 'warm', 'vignette'].includes(k)) continue; if (kind == 'pick') o[k] = R(c)[0]; else if (kind == 'hue') o[k] = Math.random() * 360 | 0; else if (kind == 'range') o[k] = +(d * (.75 + Math.random() * .6)).toFixed(2); } o.ownHue = Math.random() < .5; for (const t of TABS) for (const [k, kind, , , c] of t[3]) if (kind == 'range' && k in o) o[k] = Math.min(c[1], Math.max(c[0], o[k])); all_(o); }), btn('Done', () => close(), 'go')); head.append(h, more); box.replaceChildren(head, tabs, body);
  const all_ = o => { mine = clean({ ...o, cottage: all().cottage, house: all().house, cstyle: o.cstyle || o.style || 'real' }); api.apply(all()); store(); draw(); };
  function row([k, kind, name, d, c]) {
    const v = all()[k]; if (kind == 'on') { const l = el('label', 'lks'), i = el('input'); i.type = 'checkbox'; i.setAttribute('role', 'switch'); i.checked = v; i.id = 'lk-' + k; i.onchange = () => { put(k, i.checked); if (k == 'ownHue') draw(true); }; l.append(el('span', '', name), i); return l; }
    if (kind == 'pick') { const f = el('fieldset'), g = el('div', 'lkp'); f.append(el('legend', '', name), g); for (const [val, n, col] of c) { const q = btn('', () => { put(k, val); for (const z of g.children) z.setAttribute('aria-pressed', z == q); q.scrollIntoView({ block: 'nearest', inline: 'center', behavior: 'smooth' }); }); q.append(swatch(col), el('span', '', n)); q.setAttribute('aria-pressed', val === v); g.append(q); } setTimeout(() => { const a = g.querySelector('[aria-pressed=true]'); if (a) g.scrollLeft = a.offsetLeft - g.clientWidth / 2 + a.offsetWidth / 2; }); return f; }
    const l = el('label', 'lkr'), t = el('span', '', name), o = el('output', '', c[3](v)), i = el('input', kind == 'hue' ? 'hue' : ''); i.type = 'range'; i.id = 'lk-' + k; [i.min, i.max, i.step] = c; i.value = v; const fill = () => i.style.setProperty('--p', (i.value - c[0]) / (c[1] - c[0]) * 100 + '%'); fill(); i.oninput = () => { const n = +i.value; o.textContent = c[3](n); fill(); put(k, n); if (k == 'hue' && !all().ownHue) { put('ownHue', true); const w = document.getElementById('lk-ownHue'); if (w) w.checked = true; } }; l.append(t, o, i); return l;
  }
  function draw(keep) {
    const at = body.scrollTop; tabs.replaceChildren(...[['', 'Whole looks'], ...TABS].map((t, i) => { const q = btn(t[1], () => { tab = i; draw(); if (t[2]) api.show(t[2]); q.scrollIntoView; tabs.children[i].scrollIntoView({ inline: 'center', block: 'nearest', behavior: 'smooth' }); }); q.setAttribute('role', 'tab'); q.setAttribute('aria-selected', i == tab); return q; }));
    if (!tab) { const g = el('div', 'lkg'), now = JSON.stringify(clean(mine)); for (const [n, c, o] of SETS) { const q = btn('', () => all_(o)); q.append(swatch(c), el('span', '', n)); q.setAttribute('aria-pressed', JSON.stringify(clean({ ...o })) == now || JSON.stringify(Object.entries(clean({ ...o, cstyle: o.style || 'real' })).sort()) == JSON.stringify(Object.entries(clean({ ...mine, cottage: false, house: 'cabin' })).sort())); g.append(q); } body.replaceChildren(el('p', 'soft', 'One tap changes everything. The other pages let you fine-tune it.'), g); }
    else body.replaceChildren(...TABS[tab - 1][3].map(row), btn('Put this page back to normal', () => { for (const [k] of TABS[tab - 1][3]) delete mine[k]; api.apply(all()); store(); draw(); }, 'back'));
    body.scrollTop = keep ? at : 0;
  }
  const close = () => { if (box.hidden) return; box.hidden = true; document.documentElement.classList.remove('tuning'); api.closed?.(); };
  addEventListener('keydown', e => { if (e.key == 'Escape' && !box.hidden) { e.stopImmediatePropagation(); close(); } }, true);
  return { open(v) { const i = TABS.findIndex(t => t[2] && t[2] == v); tab = v && i >= 0 ? i + 1 : 0; box.hidden = false; document.documentElement.classList.add('tuning'); draw(); box.querySelector('[aria-selected=true]').focus({ preventScroll: true }); }, close, set: o => { mine = clean({ ...mine, ...o }); api.apply(all()); store(); if (!box.hidden) draw(true); }, get all() { return all(); }, get isOpen() { return !box.hidden; } };
}
