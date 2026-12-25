// looks.js: the Looks panel of the Glovia app, with pages for the cottage. One line per setting; index.html gives apply().
import { STYLES } from '../look/styles.js';
const pct = v => Math.round(v * 100) + '%';
export const TABS = [
  ['her', 'Glovia', '', [
    ['beadSize', 'range', 'Size of the dots', 1, [.5, 1.8, .05, pct]], ['glow', 'range', 'Glow', 1, [.3, 2, .05, pct]], ['move', 'range', 'How lively she moves', 1, [.2, 2, .05, pct]], ['loose', 'range', 'Dots that drift away', 1, [0, 4, .1, pct]],
    ['self', 'on', 'She moves and reacts by herself', true], ['ownHue', 'on', 'My own colour, not the hour of the day', false], ['hue', 'hue', 'Colour', 35, [0, 360, 1, v => '']], ['sat', 'range', 'How colourful', .8, [0, 1, .05, pct]]]],
  ['fire', 'Fire', '', [
    ['fireK', 'range', 'How high it burns', 1, [.3, 1.8, .05, pct]], ['voiceK', 'range', 'How much it follows her voice', 1, [0, 2, .05, pct]], ['sparkK', 'range', 'Sparks', 1, [0, 3, .1, pct]]]],
  ['room', 'Room', '', [
    ['when', 'pick', 'Time of day', 'auto', [['auto', 'By the clock', ['#7fb4d8', '#16245a']], ['morning', 'Morning', ['#7fb4d8', '#ffe2b0']], ['evening', 'Evening', ['#1d2745', '#d9764a']], ['night', 'Night', ['#050914', '#8fb0ff']]]],
    ['rain', 'on', 'Rain outside', false], ['lampK', 'range', 'Lamp and candle', 1, [0, 2, .05, pct]],
    ['fine', 'on', 'Contact shadows and bloom, only in Real (heavier)', false], ['rim', 'range', 'Rim of light, only in Real', 1, [0, 3, .1, pct]], ['beam', 'on', 'Dusty sunbeam in the morning', true]]],
  ['picture', 'Picture', '', [
    ['bright', 'range', 'Brightness', 1, [.6, 1.5, .02, pct]], ['contrast', 'range', 'Contrast', 1, [.6, 1.5, .02, pct]], ['colour', 'range', 'Colour', 1, [0, 2, .05, pct]], ['warm', 'range', 'Warmth', 0, [0, 1, .05, pct]], ['vignette', 'range', 'Darker edges', .5, [0, 1, .05, pct]]]]
];
export const LOOK = { style: 'real', ...Object.fromEntries(TABS.flatMap(t => t[3].map(([k, , , d]) => [k, d]))) };
export const SETS = Object.entries(STYLES).map(([k, s]) => [s.n, s.c, { style: k }]);
const clean = o => Object.fromEntries(Object.entries(o || {}).filter(([k, v]) => k in LOOK && typeof v == typeof LOOK[k] && v !== LOOK[k]));
/** saved: only what differs. api: {get, save(o), apply(all, key), show(view), closed()} */
export function createLooks(box, api) {
  let mine = clean(api.get()), tab = 0, saveT = 0; const all = () => ({ ...LOOK, ...mine }), el = (t, c, x) => { const e = document.createElement(t); if (c) e.className = c; if (x != null) e.textContent = x; return e; };
  const store = () => { clearTimeout(saveT); saveT = setTimeout(() => api.save(clean(mine)), 250); }, put = (k, v) => { mine[k] = v; api.apply(all(), k); store(); };
  const swatch = c => { const s = el('i'); s.style.background = c.length > 1 ? `linear-gradient(135deg,${c.map((q, i) => `${q} ${i / c.length * 100}% ${(i + 1) / c.length * 100}%`).join()})` : c[0]; return s; };
  const head = el('div', 'lkh'), h = el('h2', '', 'Looks'), more = el('div', 'lkb'), body = el('div', 'lkbody'), tabs = el('div', 'lkt'); tabs.setAttribute('role', 'tablist');
  const btn = (x, f, c = '') => { const q = el('button', c, x); q.type = 'button'; q.onclick = f; return q; };
  more.append(btn('Surprise me', () => { const R = a => a[Math.random() * a.length | 0], o = {}; for (const t of TABS) for (const [k, kind, , d, c] of t[3]) { if (['bright', 'contrast', 'turn', 'colour', 'grain', 'quality', 'subSize', 'subBack', 'names', 'halo', 'round', 'figure', 'count', 'px', 'lamp', 'warm', 'vignette', 'fine', 'self', 'when'].includes(k)) continue; if (kind == 'pick') o[k] = R(c)[0]; else if (kind == 'hue') o[k] = Math.random() * 360 | 0; else if (kind == 'range') o[k] = +(d * (.75 + Math.random() * .6)).toFixed(2); } o.style = R(SETS)[2].style; o.ownHue = Math.random() < .4; for (const t of TABS) for (const [k, kind, , , c] of t[3]) if (kind == 'range' && k in o) o[k] = Math.min(c[1], Math.max(c[0], o[k])); all_(o); }), btn('Done', () => close(), 'go')); head.append(h, more); box.replaceChildren(head, tabs, body);
  const all_ = o => { mine = clean(o); api.apply(all()); store(); draw(); };
  function row([k, kind, name, d, c]) {
    const v = all()[k]; if (kind == 'on') { const l = el('label', 'lks'), i = el('input'); i.type = 'checkbox'; i.setAttribute('role', 'switch'); i.checked = v; i.id = 'lk-' + k; i.onchange = () => { put(k, i.checked); if (k == 'ownHue') draw(true); }; l.append(el('span', '', name), i); return l; }
    if (kind == 'pick') { const f = el('fieldset'), g = el('div', 'lkp'); f.append(el('legend', '', name), g); for (const [val, n, col] of c) { const q = btn('', () => { put(k, val); for (const z of g.children) z.setAttribute('aria-pressed', z == q); q.scrollIntoView({ block: 'nearest', inline: 'center', behavior: 'smooth' }); }); q.append(swatch(col), el('span', '', n)); q.setAttribute('aria-pressed', val === v); g.append(q); } setTimeout(() => { const a = g.querySelector('[aria-pressed=true]'); if (a) g.scrollLeft = a.offsetLeft - g.clientWidth / 2 + a.offsetWidth / 2; }); return f; }
    const l = el('label', 'lkr'), t = el('span', '', name), o = el('output', '', c[3](v)), i = el('input', kind == 'hue' ? 'hue' : ''); i.type = 'range'; i.id = 'lk-' + k; [i.min, i.max, i.step] = c; i.value = v; const fill = () => i.style.setProperty('--p', (i.value - c[0]) / (c[1] - c[0]) * 100 + '%'); fill(); i.oninput = () => { const n = +i.value; o.textContent = c[3](n); fill(); put(k, n); if (k == 'hue' && !all().ownHue) { put('ownHue', true); const w = document.getElementById('lk-ownHue'); if (w) w.checked = true; } }; l.append(t, o, i); return l;
  }
  function draw(keep) {
    const at = body.scrollTop; tabs.replaceChildren(...[['', 'Styles'], ...TABS].map((t, i) => { const q = btn(t[1], () => { tab = i; draw(); if (t[2]) api.show(t[2]); q.scrollIntoView; tabs.children[i].scrollIntoView({ inline: 'center', block: 'nearest', behavior: 'smooth' }); }); q.setAttribute('role', 'tab'); q.setAttribute('aria-selected', i == tab); return q; }));
    if (!tab) { const g = el('div', 'lkg'); for (const [n, c, o] of SETS) { const q = btn('', () => { put('style', o.style); for (const z of g.children) z.setAttribute('aria-pressed', z == q); }); q.append(swatch(c), el('span', '', n)); q.setAttribute('aria-pressed', all().style == o.style); g.append(q); } body.replaceChildren(el('p', 'soft', 'How the whole cottage is drawn. The other pages change Glovia, the fire and the room.'), g); }
    else body.replaceChildren(...TABS[tab - 1][3].map(row), btn('Put this page back to normal', () => { for (const [k] of TABS[tab - 1][3]) delete mine[k]; api.apply(all()); store(); draw(); }, 'back'));
    body.scrollTop = keep ? at : 0;
  }
  const close = () => { if (box.hidden) return; box.hidden = true; document.documentElement.classList.remove('tuning'); api.closed?.(); };
  addEventListener('keydown', e => { if (e.key == 'Escape' && !box.hidden) { e.stopImmediatePropagation(); close(); } }, true);
  return { open(v) { const i = TABS.findIndex(t => t[2] && t[2] == v); tab = v && i >= 0 ? i + 1 : 0; box.hidden = false; document.documentElement.classList.add('tuning'); draw(); box.querySelector('[aria-selected=true]').focus({ preventScroll: true }); }, close, set: o => { mine = clean({ ...mine, ...o }); api.apply(all()); store(); if (!box.hidden) draw(true); }, get all() { return all(); }, get isOpen() { return !box.hidden; } };
}
