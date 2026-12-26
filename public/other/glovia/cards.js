// cards.js: small cards that Glovia puts on the three dots herself, so that somebody can answer her without talking or typing.
// kinds: yes_no, slider, swipe (left or right, a few rounds), quick (short answers she thought of), emoji, thumbs, photo
const h = (t, c, x) => { const e = document.createElement(t); if (c) e.className = c; if (x != null) e.textContent = x; return e; }, cut = (x, n) => String(x ?? '').replace(/\s+/g, ' ').trim().slice(0, n);
/** what she asked for, made safe: a card, or a sentence that tells her what is wrong */
export function plan({ kind, question, options, low, high, min, max } = {}) {
  const q = cut(question, 140), list = (s, n = 40) => String(s || '').split('|').map(x => cut(x, n)).filter(Boolean), o = String(options || ''); if (!q) return 'The card needs a question.'; kind = String(kind || '').replace(/[- ]/g, '_');
  if (kind == 'yes_no') { const l = list(o, 24); return { kind, q, o: l.length == 2 ? l : null }; }
  if (kind == 'slider') { let a = Number(min ?? 1), b = Number(max ?? 10); if (!(b > a)) { a = 1; b = 10; } return { kind, q, a, b, low: cut(low, 24), high: cut(high, 24) }; }
  if (kind == 'swipe') { const r = o.split(';').map(x => list(x, 32)).filter(x => x.length == 2).slice(0, 8); return r.length ? { kind, q, r } : 'A swipe card needs pairs, as left | right, with ; between the rounds.'; }
  if (kind == 'quick') { const l = [...new Set(list(o, 44))].slice(0, 5); return l.length > 1 ? { kind, q, o: l } : 'Quick answers need two to five options with | between them.'; }
  if (kind == 'emoji') { const l = list(o, 12).filter(x => /\p{Extended_Pictographic}/u.test(x)).slice(0, 6); return { kind, q, o: l.length > 1 ? l : ['😄', '🙂', '😐', '😔', '😴'] }; }
  if (kind == 'thumbs') return { kind, q }; if (kind == 'photo') return { kind, q }; return 'That kind of card does not exist. Choose yes_no, slider, swipe, quick, emoji, thumbs or photo.';
}
/** T: the words on the card in their language. done(answer | null), photo(which) */
export function card(c, T, still, done, photo) {
  const box = h('div'), head = h('div', 'kh'), q = h('p', 'kq', c.q); box.id = 'minik'; box.setAttribute('role', 'group'); q.id = 'minikq'; box.setAttribute('aria-labelledby', 'minikq'); let over = false; const end = (x, ms = 0) => { if (over) return; over = true; box.classList.add('bye'); setTimeout(() => done(x), still ? 0 : ms || 160); };
  const b = (t, go, cls = '') => { const e = h('button', 'kb ' + cls, t); e.type = 'button'; e.onclick = go; return e; }, x = b('', () => end(null), 'kx'); x.setAttribute('aria-label', T.close); x.innerHTML = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M6 6l12 12M18 6L6 18"/></svg>'; head.append(q, x); box.append(head); box.onclick = e => e.stopPropagation(); box.addEventListener('pointerdown', e => e.stopPropagation());
  const pick = (e, x) => { e.classList.add('on'); end(x, 260); };
  if (c.kind == 'yes_no') { const r = h('div', 'k2'), [y, n] = c.o || [T.yes, T.no], Y = b(y, () => pick(Y, y), 'main'), N = b(n, () => pick(N, n)); r.append(Y, N); box.append(r); }
  if (c.kind == 'quick') { const r = h('div', 'kl'); for (const o of c.o) { const e = b(o, () => pick(e, o)); r.append(e); } box.append(r); }
  if (c.kind == 'emoji') { const r = h('div', 'ke'); for (const o of c.o) { const e = b(o, () => pick(e, o)); r.append(e); } box.append(r); }
  if (c.kind == 'thumbs') { const r = h('div', 'ke'); for (const [o, n] of [['👍', 'up'], ['👎', 'down']]) { const e = b(o, () => pick(e, `${o} (thumb ${n})`)); e.setAttribute('aria-label', 'Thumb ' + n); r.append(e); } box.append(r); }
  if (c.kind == 'photo') { const r = h('div', 'k2'); r.append(b(T.camera, () => { end('', 1); photo('cam'); }, 'main'), b(T.library, () => { end('', 1); photo('pick'); })); box.append(r); }
  if (c.kind == 'slider') {
    const whole = c.b - c.a >= 4, i = h('input'), v = h('output', 'kv'), l = h('div', 'ks'); i.type = 'range'; i.min = c.a; i.max = c.b; i.step = whole ? 1 : (c.b - c.a) / 10; i.value = (c.a + c.b) / 2; i.setAttribute('aria-labelledby', 'minikq'); const show = () => { v.textContent = +(+i.value).toFixed(2); i.style.setProperty('--p', (i.value - c.a) / (c.b - c.a) * 100 + '%'); v.style.setProperty('--z', .8 + .5 * (i.value - c.a) / (c.b - c.a)); }; i.oninput = show; show();
    l.append(h('span', '', c.low || String(c.a)), h('span', '', c.high || String(c.b))); box.append(v, i, l, b(T.ok, e => pick(e.currentTarget, `${+(+i.value).toFixed(2)} (from ${c.a}${c.low ? ' = ' + c.low : ''} to ${c.b}${c.high ? ' = ' + c.high : ''})`), 'main wide'));
  }
  if (c.kind == 'swipe') {
    let n = 0; const got = [], st = h('div', 'kw'), lab = h('div', 'k2'), cnt = h('p', 'kn'); box.append(st, lab, cnt);
    const next = () => {
      const [L, R] = c.r[n]; st.replaceChildren(); const d = h('div', 'kc'), a = h('span', 'l', L), z = h('span', 'r', R); d.append(a, h('i', '', '↔'), z); st.append(d); cnt.textContent = c.r.length > 1 ? `${n + 1} / ${c.r.length}` : ''; let gone = false, p = null, dx = 0;
      const go = s => { if (gone || over) return; gone = true; got.push(s < 0 ? L : R); d.style.transition = still ? 'none' : 'transform .26s ease-in,opacity .26s'; d.style.transform = `translateX(${s * 130}%) rotate(${s * 16}deg)`; d.style.opacity = 0; setTimeout(() => { if (++n < c.r.length) next(); else end(got.map((g, i) => c.r.length > 1 ? `${i + 1}. ${g} (not ${c.r[i].find(x => x != g) || ''})` : g).join(', ')); }, still ? 0 : 230); };
      const lean = () => { d.style.transform = `translateX(${dx}px) rotate(${dx / 16}deg)`; const k = Math.max(-1, Math.min(1, dx / 90)); a.style.opacity = .55 - k * .45; z.style.opacity = .55 + k * .45; };
      d.onpointerdown = e => { p = e.clientX; d.setPointerCapture?.(e.pointerId); d.style.transition = 'none'; }; d.onpointermove = e => { if (p == null || gone) return; dx = e.clientX - p; lean(); }; d.onpointerup = d.onpointercancel = () => { if (p == null || gone) return; p = null; if (Math.abs(dx) > 70) return go(Math.sign(dx)); dx = 0; d.style.transition = 'transform .25s'; lean(); };
      lab.replaceChildren(b('‹ ' + L, () => go(-1)), b(R + ' ›', () => go(1)));
    }; next();
  }
  return box;
}
