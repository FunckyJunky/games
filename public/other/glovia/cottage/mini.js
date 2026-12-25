// mini.js: Glovia's own small programming language. She writes a few lines, this turns them into a program that can only move her body, her dots and her room.
// It is read by this file, never run as JavaScript: it knows no memory, no network and no other part of the app, it always ends, and every number is kept within bounds.
export const BODY = { lean: [-.35, .6], nod: [-.6, .7], turn: [-1.2, 1.2], tilt: [-.5, .5], twist: [-1.2, 1.2], roll: [-.35, .35], shrug: [-.03, .07], hop: [-.12, .22], x: [-.3, .3], z: [-.2, .35], foot: [-.4, .5] };
export const ARM = { up: [0, 2], out: [-1, 1], bend: [0, 1] }, ROOMV = { lamp: [0, 2], fire: [.2, 2], curtain: [0, 1], hue: [0, 360], glow: [.4, 1.8] };
export const THINGS = { lamp: [0, 2], fire: [.2, 2], curtain: [0, 1], door: [0, 1], table: [-.35, .15], basket: [-.3, .3], rughue: [-180, 180], chairhue: [-180, 180], curtainhue: [-180, 180] };
export const ACTS = ['puff', 'crown', 'ripple', 'sparks', 'poke', 'click', 'creak', 'tune', 'react', 'set', 'swarm'];
const cl = (v, a, b) => v < a ? a : v > b ? b : v === v ? v : a, sm = x => { x = cl(x, 0, 1); return x * x * (3 - 2 * x); }, hash = n => { const s = Math.sin(n * 127.1 + 311.7) * 43758.5453; return s - Math.floor(s); };
const noise = x => { const i = Math.floor(x), f = sm(x - i); return (hash(i) * (1 - f) + hash(i + 1) * f) * 2 - 1; };
const FN = { sin: [1, Math.sin], cos: [1, Math.cos], abs: [1, Math.abs], floor: [1, Math.floor], round: [1, Math.round], sqrt: [1, x => Math.sqrt(Math.max(0, x))], sign: [1, Math.sign], ease: [1, sm], noise: [1, noise], rnd: [1, hash], tri: [1, x => 1 - Math.abs(((x % 2) + 2) % 2 - 1)],
  min: [2, Math.min], max: [2, Math.max], pow: [2, (a, b) => cl(Math.pow(a, b), -1e6, 1e6)], mod: [2, (a, b) => b ? ((a % b) + b) % b : 0], step: [2, (a, b) => b >= a ? 1 : 0], clamp: [3, (x, a, b) => cl(x, a, b)], mix: [3, (a, b, k) => a + (b - a) * k], bump: [3, (x, a, b) => { const e = Math.min(.6, (b - a) / 2.5); return sm((x - a) / e) * (1 - sm((x - b + e) / e)); }], if: [3, (c, a, b) => c ? a : b] };
const VARS = ['t', 'u', 'len', 'voice', 'hour', 'i', 'n'], CONST = { pi: Math.PI, tau: Math.PI * 2 };
const NOTE = /^([A-G])(#|b)?([2-6])(?::(\d*\.?\d+))?$/i, SEMI = { c: 0, d: 2, e: 4, f: 5, g: 7, a: 9, b: 11 };
export function notes(words, where) {
  if (!words.length || words.length > 64) throw Error(`${where}: a tune has 1 to 64 notes, such as: tune C4 E4 G4:2 - E4`);
  return words.map(w => { if (/^[-r](:[\d.]+)?$/i.test(w)) return [0, cl(+w.split(':')[1] || 1, .25, 8)]; const m = NOTE.exec(w); if (!m) throw Error(`${where}: "${w}" is not a note. Write C4, F#3, Bb4:2 (two beats) or - for a rest`); return [440 * 2 ** ((SEMI[m[1].toLowerCase()] + (m[2] == '#' ? 1 : m[2] ? -1 : 0) + (+m[3] - 4) * 12 - 9) / 12), cl(+m[4] || 1, .25, 8)]; });
}
export function compile(src) {
  src = String(src || '').replace(/\r/g, '').replace(/\\n/g, '\n'); if (src.length > 3000) throw Error('Too long: at most 3000 characters');
  const P = { len: 6, stand: null, set: [], at: [], every: [], shape: null, uses: new Set() }, own = new Map(); let nodes = 0;
  const parse = (s, where) => {
    const T = s.match(/\d+\.?\d*|\.\d+|[A-Za-z_][\w.]*|<=|>=|==|!=|&&|\|\||[-+*\/%^()<>,!?:]|\S/g) || []; let p = 0; const bad = x => { throw Error(`${where}: ${x} in "${s.trim().slice(0, 60)}"`); }, eat = c => { if (T[p] !== c) bad(T[p] ? `expected ${c} but found ${T[p]}` : `${c} is missing at the end`); p++; };
    const node = f => { if (++nodes > 900) bad('the program is too big'); return f; };
    const lvl = [['||'], ['&&'], ['<', '>', '<=', '>=', '==', '!='], ['+', '-'], ['*', '/', '%']], op = { '||': (a, b) => e => a(e) || b(e) ? 1 : 0, '&&': (a, b) => e => a(e) && b(e) ? 1 : 0, '<': (a, b) => e => a(e) < b(e) ? 1 : 0, '>': (a, b) => e => a(e) > b(e) ? 1 : 0, '<=': (a, b) => e => a(e) <= b(e) ? 1 : 0, '>=': (a, b) => e => a(e) >= b(e) ? 1 : 0, '==': (a, b) => e => Math.abs(a(e) - b(e)) < 1e-6 ? 1 : 0, '!=': (a, b) => e => Math.abs(a(e) - b(e)) < 1e-6 ? 0 : 1, '+': (a, b) => e => a(e) + b(e), '-': (a, b) => e => a(e) - b(e), '*': (a, b) => e => a(e) * b(e), '/': (a, b) => e => { const d = b(e); return d ? a(e) / d : 0; }, '%': (a, b) => e => FN.mod[1](a(e), b(e)) };
    let deep = 0; const top = () => { if (++deep > 40) bad('too many brackets'); const c = bin(0); deep--; if (T[p] == '?') { p++; const a = top(); eat(':'); const b = top(); return node(e => c(e) ? a(e) : b(e)); } return c; };
    const bin = n => { if (n == lvl.length) return un(); let a = bin(n + 1); while (lvl[n].includes(T[p])) { const o = op[T[p++]], b = bin(n + 1); a = node(o(a, b)); } return a; };
    const un = () => { if (T[p] == '-') { p++; const a = un(); return node(e => -a(e)); } if (T[p] == '+') { p++; return un(); } if (T[p] == '!') { p++; const a = un(); return node(e => a(e) ? 0 : 1); } let a = atom(); if (T[p] == '^') { p++; const b = un(), q = a; a = node(e => FN.pow[1](q(e), b(e))); } return a; };
    const atom = () => { const w = T[p++]; if (w === undefined) bad('something is missing at the end'); if (/^[\d.]/.test(w)) { const v = +w; if (v !== v) bad(`${w} is not a number`); return node(() => v); } if (w == '(') { const a = top(); eat(')'); return a; }
      const k = w.toLowerCase(); if (T[p] == '(') { const f = Object.hasOwn(FN, k) && FN[k]; if (!f) bad(`there is no function ${w}(). There are: ${Object.keys(FN).join(', ')}`); p++; const A = []; if (T[p] != ')') { A.push(top()); while (T[p] == ',') { p++; A.push(top()); } } eat(')'); if (A.length != f[0]) bad(`${w}() takes ${f[0]} number${f[0] > 1 ? 's' : ''}`); const g = f[1], [a, b, c] = A; return node(f[0] == 1 ? e => g(a(e)) : f[0] == 2 ? e => g(a(e), b(e)) : e => g(a(e), b(e), c(e))); }
      if (Object.hasOwn(CONST, k)) { const v = CONST[k]; return node(() => v); } if (VARS.includes(k)) return node(e => e[k]); if (own.has(k)) return node(e => e['$' + k]); return bad(`"${w}" is not known here. Known: ${[...VARS, 'pi', 'tau', ...own.keys()].join(', ')}`); };
    const r = top(); if (p < T.length) bad(`"${T[p]}" does not belong there`); return r;
  };
  const act = (s, where) => { const w = s.trim().split(/\s+/), k = w.shift().toLowerCase(); if (!ACTS.includes(k)) throw Error(`${where}: "${k}" is not something you can do. There are: ${ACTS.join(', ')}`); if (k == 'tune') { let bpm = 96; if (/^bpm/i.test(w[0] || '')) { bpm = cl(+(w[0].slice(3) || w.splice(1, 1)[0]) || 96, 40, 220); w.shift(); } return { k, notes: notes(w, where), bpm }; } if (k == 'set') { const q = (w[0] || '').toLowerCase(), v = +w[1]; if (!Object.hasOwn(THINGS, q) || v !== v) throw Error(`${where}: write "set thing number". Things: ${Object.entries(THINGS).map(([a, [b, c]]) => `${a} (${b} to ${c})`).join(', ')}`); return { k, q, v: cl(v, ...THINGS[q]) }; } if (k == 'react') return { k, q: (w[0] || '').toLowerCase() }; return { k, v: cl(w[0] === undefined ? .4 : +w[0] || 0, 0, 1) }; };
  const names = () => [...Object.keys(BODY), 'left.up', 'left.out', 'left.bend', 'right.up', 'right.out', 'right.bend', ...Object.keys(ROOMV)];
  // a picture may also be written over more lines: "shape 300:" and then x = .., y = .., z = .. below it
  src = src.replace(/^([ \t]*shape[ \t]+\d+[ \t]*:?)[ \t]*((?:x|y|z)[ \t]*=[^\n;]*;?)?[ \t]*((?:\n[ \t]*[xyz][ \t]*=[^\n]*)+)/gim, (m, a, b, c) => a.replace(/:?$/, ': ') + [b, ...c.trim().split('\n')].filter(Boolean).map(q => q.trim().replace(/;$/, '')).join('; '));
  src.split('\n').forEach((raw, ln) => {
    const s = raw.replace(/(#(?![0-9a-g]*\d)|\/\/).*$/i, '').trim().replace(/;$/, ''), where = `Line ${ln + 1}`; if (!s) return; let m;
    if (m = /^time\s+([\d.]+)$/i.exec(s)) { P.len = cl(+m[1] || 6, 1, 40); return; }
    if (/^(stand|sit)$/i.test(s)) { P.stand = /stand/i.test(s); return; }
    if (m = /^at\s+([\d.]+)\s*:\s*(.+)$/i.exec(s)) { if (P.at.length > 60) throw Error(`${where}: too many "at" lines`); P.at.push({ t: +m[1], ...act(m[2], where) }); return; }
    if (m = /^every\s+([\d.]+)\s*:\s*(.+)$/i.exec(s)) { const a = act(m[2], where); if (a.k == 'tune' || a.k == 'react') throw Error(`${where}: ${a.k} works with "at", not with "every"`); P.every.push({ d: Math.max(.2, +m[1]), n: 0, ...a }); return; }
    if (m = /^shape\s+(\d+)\s*:\s*(.+)$/i.exec(s)) { const q = {}; for (const part of m[2].split(';')) { if (!part.trim()) continue; const k = /^\s*([xyz])\s*=(.+)$/i.exec(part); if (!k) throw Error(`${where}: a shape is written as: shape 500: x = cos(i*tau)*0.3; y = sin(i*tau)*0.3; z = 0`); q[k[1].toLowerCase()] = parse(k[2], where); } const o = () => 0; P.shape = { n: cl(+m[1], 20, 900) | 0, x: q.x || o, y: q.y || o, z: q.z || o }; return; }
    if (m = /^([A-Za-z_][\w.]*)\s*=(?!=)\s*(.+)$/.exec(s)) { const k = m[1].toLowerCase(), f = parse(m[2], where), arm = /^(left|right)\.(\w+)$/.exec(k), lim = arm ? ARM[arm[2]] : BODY[k] || ROOMV[k];
      if (lim) { P.set.push({ k, f, lim, arm: arm && [arm[1] == 'left' ? 0 : 1, arm[2]] }); P.uses.add(k); return; } if (k.includes('.')) throw Error(`${where}: "${k}" does not exist. Parts: ${names().join(', ')}`); if (VARS.includes(k) || k in CONST || Object.hasOwn(FN, k)) throw Error(`${where}: "${k}" already means something else, choose another name`); own.set(k, 1); P.set.push({ k: '$' + k, f, own: 1 }); return; }
    if (ACTS.includes(s.split(/\s/)[0].toLowerCase())) { P.at.push({ t: 0, ...act(s, where) }); return; }
    throw Error(`${where}: "${s.slice(0, 50)}" is not understood. Lines look like: time 8 / stand / lean = 0.3*sin(t) / at 2: puff 0.5 / every 1: poke / tune C4 E4 / shape 400: x=..; y=..; z=.. / set lamp 0.3`);
  });
  if (!P.set.length && !P.at.length && !P.every.length && !P.shape) throw Error('The program is empty. Write lines such as: lean = 0.5*bump(t,0.5,2.5)');
  for (const a of P.at) if (a.k == 'tune') P.len = Math.min(40, Math.max(P.len, a.t + a.notes.reduce((n, q) => n + q[1], 0) * 60 / a.bpm + .3)); P.at.sort((a, b) => a.t - b.t); return P;
}
/** One moment of a program: fills o with the values of every line. */
export function run(P, env, o = {}) { for (const s of P.set) { const v = s.f(env); if (s.own) env[s.k] = v === v ? cl(v, -1e6, 1e6) : 0; else o[s.k] = cl(v, ...s.lim); } return o; }
