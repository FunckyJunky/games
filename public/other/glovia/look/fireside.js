// fireside.js: she tells the story of a day by the fire. A page of paper lies over the bottom of the screen: her words are written on it while she says them, the
// places and people of that day appear as little drawings, and at the end she writes its title. const f = createFireside(box); f.open({date, sky}); f.lines([...]);
// f.at(i, u): she is in line i, u of it said; f.show(drawing); f.title(text); f.close()
const el = (t, c, x) => { const e = document.createElement(t); if (c) e.className = c; if (x != null) e.textContent = x; return e; };
export function createFireside(box, still) {
  let L = [], on = -1, T = null, arts = null, ink = null, head = null;
  return {
    get on() { return !box.hidden; },
    open({ date, sky, wait }) { box.replaceChildren(); const p = el('div', 'fpage'); head = el('p', 'fhead'); if (sky) { const i = el('img'); i.src = sky; i.alt = ''; head.append(i); } head.append(el('span', '', date)); T = el('h2', 'ftitle'); arts = el('div', 'farts'); ink = el('div', 'fink'); ink.append(el('p', 'fwait', wait)); p.append(head, T, arts, ink); box.append(p); box.hidden = false; box.classList.remove('up'); void box.offsetWidth; box.classList.add('up'); L = []; on = -1; },
    lines(l) { L = l.map(x => { const p = el('p'); for (const w of x.split(/(\s+)/)) p.append(/\S/.test(w) ? el('i', '', w) : w); return p; }); ink.replaceChildren(...L); on = -1; },
    at(i, u) { for (let k = 0; k < L.length; k++) { const W = L[k].querySelectorAll('i'), n = k < i ? W.length : k == i ? Math.ceil(u * W.length) : 0; for (let j = L[k].n || 0; j < n; j++) W[j].classList.add('on'); L[k].n = Math.max(L[k].n || 0, n); L[k].classList.toggle('now', k == i); } if (i != on && L[i]) { on = i; const y = L[i].offsetTop + L[i].offsetHeight - ink.clientHeight * .74; ink.scrollTo({ top: Math.max(0, y), behavior: still ? 'auto' : 'smooth' }); } },
    show(node, name, k) { if (arts.children.length > 6 || [...arts.children].some(x => x.dataset.k == k)) return; const f = el('figure'); f.dataset.k = k; f.style.setProperty('--r', [-4, 3, -2, 5][arts.children.length % 4] + 'deg'); f.append(node, el('figcaption', '', name)); arts.append(f); requestAnimationFrame(() => requestAnimationFrame(() => f.classList.add('on'))); },
    title(x) { T.replaceChildren(...[...x].map((c, i) => { const s = el('i', '', c); s.style.transitionDelay = i * 45 + 'ms'; return s; })); T.classList.add('has'); T.style.fontSize = ''; const z = T.scrollWidth / T.clientWidth; if (z > 1) T.style.fontSize = Math.max(18, Math.floor(33 / z)) + 'px'; requestAnimationFrame(() => requestAnimationFrame(() => T.classList.add('on'))); },
    note(x) { ink.replaceChildren(el('p', 'fwait', x)); },
    close() { box.classList.remove('up'); setTimeout(() => { if (!box.classList.contains('up')) box.hidden = true; }, 700); }
  };
}
