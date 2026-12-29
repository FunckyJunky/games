// bak.js: runs the code that Claude writes for the computer's body, without ever handing it to the browser.
// acorn reads the text, this file walks through it. The code knows only the names it is given, and it has a budget of steps.
import { parse } from 'acorn';
const BAD = new Set(['__proto__', 'constructor', 'prototype', '__defineGetter__', '__defineSetter__', '__lookupGetter__', '__lookupSetter__']);
const LIST = new Set(['push', 'pop', 'map', 'forEach', 'filter', 'slice', 'concat', 'indexOf', 'includes', 'join', 'reverse', 'some', 'every', 'find', 'reduce', 'shift', 'unshift']);
const TEXT = new Set(['slice', 'toUpperCase', 'toLowerCase', 'charAt', 'charCodeAt', 'split', 'indexOf', 'includes', 'trim', 'substring']);
const RET = Symbol(), BRK = Symbol(), CON = Symbol(), FN = new WeakSet();
export class Crash extends Error {}
export function makeBak(source, host) {
  let ast; try { ast = parse(source, { ecmaVersion: 2020 }); } catch (e) { throw new Crash('SYNTAXFOUT: ' + e.message); }
  let left = 0, depth = 0, ret; const stop = (m) => { throw new Crash(m); };
  const scope = (up) => ({ v: new Map(), up });
  const find = (s, n) => { for (; s; s = s.up) if (s.v.has(n)) return s; return null; };
  const root = scope(null); for (const k in host) root.v.set(k, host[k]);
  const ok = (v) => { if (typeof v === 'string' && v.length > 4000) stop('TEKST TE LANG'); if (Array.isArray(v) && v.length > 3000) stop('LIJST TE LANG'); return v; };
  const key = (k) => { k = typeof k === 'number' ? k : String(k); if (BAD.has(k)) stop('VERBODEN DEUR: ' + k); return k; };
  const get = (o, k) => {
    k = key(k); if (o == null) stop(`${k} VAN NIETS`);
    if (typeof o === 'string') return k === 'length' ? o.length : typeof k === 'number' || /^\d+$/.test(k) ? o[k] : TEXT.has(k) ? (...a) => ok(o[k](...a)) : undefined;
    if (Array.isArray(o)) return k === 'length' ? o.length : typeof k === 'number' || /^\d+$/.test(k) ? o[k] : LIST.has(k) ? (...a) => ok(o[k](...a)) : undefined;
    if (typeof o === 'number') return k === 'toFixed' ? (n) => o.toFixed(Math.min(9, n | 0)) : undefined;
    if (typeof o === 'object') return Object.prototype.hasOwnProperty.call(o, k) ? o[k] : undefined;
    return undefined;
  };
  const put = (o, k, v) => {
    k = key(k); if (o === null || typeof o !== 'object' || Object.isFrozen(o)) stop(`KAN ${k} NIET ZETTEN`);
    if (Array.isArray(o)) { if (k === 'length') { o.length = Math.min(3000, v | 0); return v; } if (!/^\d+$/.test(k) || +k > 3000) stop('RARE LIJSTPLEK'); }
    o[k] = v; return v;
  };
  const bind = (p, v, s) => {
    if (p.type === 'Identifier') s.v.set(p.name, v);
    else if (p.type === 'AssignmentPattern') bind(p.left, v === undefined ? ev(p.right, s) : v, s);
    else if (p.type === 'ArrayPattern') p.elements.forEach((e, i) => e && (e.type === 'RestElement' ? bind(e.argument, v.slice(i), s) : bind(e, get(v, i), s)));
    else if (p.type === 'ObjectPattern') p.properties.forEach((q) => q.type === 'RestElement' ? stop('REST KAN NIET') : bind(q.value, get(v, q.computed ? ev(q.key, s) : q.key.name ?? q.key.value), s));
    else stop(p.type);
  };
  const func = (n, s) => { const f = (...a) => {
    if (++depth > 60) { depth = 0; stop('STACK OVERFLOW'); }
    const q = scope(s); n.params.forEach((p, i) => p.type === 'RestElement' ? bind(p.argument, a.slice(i), q) : bind(p, a[i], q));
    let out; if (n.expression) out = ev(n.body, q); else if (block(n.body.body, q) === RET) { out = ret; ret = undefined; } depth--; return out; }; FN.add(f); return f; };
  const block = (list, s) => { for (const n of list) if (n.type === 'FunctionDeclaration') s.v.set(n.id.name, func(n, s)); for (const n of list) { const r = run(n, s); if (r) return r; } };
  const loop = (body, s) => { const r = run(body, s); return r === BRK || r === RET ? r : 0; };
  function run(n, s) {
    if (--left < 0) stop('ONEINDIGE LUS'); let r;
    switch (n.type) {
      case 'ExpressionStatement': ev(n.expression, s); return;
      case 'VariableDeclaration': for (const d of n.declarations) bind(d.id, d.init ? ev(d.init, s) : undefined, s); return;
      case 'FunctionDeclaration': case 'EmptyStatement': return;
      case 'BlockStatement': return block(n.body, scope(s));
      case 'ReturnStatement': ret = n.argument ? ev(n.argument, s) : undefined; return RET;
      case 'IfStatement': return ev(n.test, s) ? run(n.consequent, s) : n.alternate ? run(n.alternate, s) : undefined;
      case 'ForStatement': { let q = scope(s); if (n.init) n.init.type === 'VariableDeclaration' ? run(n.init, q) : ev(n.init, q);
        while (!n.test || ev(n.test, q)) { if ((r = loop(n.body, q))) { if (r === RET) return r; break; } const next = scope(s); next.v = new Map(q.v); q = next; if (n.update) ev(n.update, q); if (--left < 0) stop('ONEINDIGE LUS'); } return; }
      case 'ForOfStatement': { const L = ev(n.right, s); if (!Array.isArray(L) && typeof L !== 'string') stop('GEEN LIJST'); for (const v of [...L]) { const q = scope(s); n.left.type === 'VariableDeclaration' ? bind(n.left.declarations[0].id, v, q) : assign(n.left, v, q); if ((r = loop(n.body, q))) { if (r === RET) return r; break; } } return; }
      case 'WhileStatement': while (ev(n.test, s)) { if (--left < 0) stop('ONEINDIGE LUS'); if ((r = loop(n.body, s))) { if (r === RET) return r; break; } } return;
      case 'BreakStatement': return BRK; case 'ContinueStatement': return CON;
      default: stop('DIT KEN IK NIET: ' + n.type);
    }
  }
  const assign = (t, v, s) => { if (t.type === 'Identifier') { const q = find(s, t.name) || root; if (q === root && t.name in host) stop('AFBLIJVEN: ' + t.name); q.v.set(t.name, v); } else if (t.type === 'MemberExpression') put(ev(t.object, s), t.computed ? ev(t.property, s) : t.property.name, v); else bind(t, v, s); return v; };
  const calc = (o, a, b) => { switch (o) { case '+': return typeof a === 'string' || typeof b === 'string' ? ok(String(a) + String(b)) : a + b; case '-': return a - b; case '*': return a * b; case '/': return a / b; case '%': return a % b; case '**': return a ** b;
    case '<': return a < b; case '>': return a > b; case '<=': return a <= b; case '>=': return a >= b; case '==': case '===': return a === b; case '!=': case '!==': return a !== b; case '|': return a | b; case '&': return a & b; case '^': return a ^ b; case '<<': return a << b; case '>>': return a >> b; default: stop('TEKEN ' + o); } };
  function args(list, s) { const a = []; for (const x of list) x.type === 'SpreadElement' ? a.push(...ev(x.argument, s)) : a.push(ev(x, s)); return a; }
  function ev(n, s) {
    if (--left < 0) stop('ONEINDIGE LUS');
    switch (n.type) {
      case 'Literal': if (n.regex) stop('GEEN REGEX'); return n.value;
      case 'Identifier': { if (n.name === 'undefined') return undefined; const q = find(s, n.name); if (!q) stop(`${n.name} BESTAAT NIET`); return q.v.get(n.name); }
      case 'BinaryExpression': return calc(n.operator, ev(n.left, s), ev(n.right, s));
      case 'LogicalExpression': { const a = ev(n.left, s); return n.operator === '&&' ? a && ev(n.right, s) : n.operator === '||' ? a || ev(n.right, s) : a ?? ev(n.right, s); }
      case 'UnaryExpression': { const a = ev(n.argument, s); return n.operator === '-' ? -a : n.operator === '+' ? +a : n.operator === '!' ? !a : n.operator === 'typeof' ? typeof a : n.operator === '~' ? ~a : stop('TEKEN ' + n.operator); }
      case 'ConditionalExpression': return ev(n.test, s) ? ev(n.consequent, s) : ev(n.alternate, s);
      case 'AssignmentExpression': { if (n.operator === '=') return assign(n.left, ev(n.right, s), s); const a = ev(n.left, s), o = n.operator.slice(0, -1); return assign(n.left, calc(o, a, ev(n.right, s)), s); }
      case 'UpdateExpression': { const a = +ev(n.argument, s), b = n.operator === '++' ? a + 1 : a - 1; assign(n.argument, b, s); return n.prefix ? b : a; }
      case 'ArrayExpression': return ok(args(n.elements.map((x) => x || { type: 'Literal', value: undefined }), s));
      case 'ObjectExpression': { const o = {}; for (const p of n.properties) p.type === 'SpreadElement' ? Object.entries(ev(p.argument, s) || {}).forEach(([k, v]) => { o[key(k)] = v; }) : o[key(p.computed ? ev(p.key, s) : p.key.name ?? p.key.value)] = ev(p.value, s); return o; }
      case 'TemplateLiteral': return ok(n.quasis.map((q, i) => q.value.cooked + (i < n.expressions.length ? String(ev(n.expressions[i], s)) : '')).join(''));
      case 'MemberExpression': { const o = ev(n.object, s); return n.optional && o == null ? undefined : get(o, n.computed ? ev(n.property, s) : n.property.name); }
      case 'ChainExpression': return ev(n.expression, s);
      case 'SequenceExpression': return n.expressions.map((x) => ev(x, s)).at(-1);
      case 'ArrowFunctionExpression': case 'FunctionExpression': return func(n, s);
      case 'CallExpression': { const f = ev(n.callee, s); if (n.optional && f == null) return undefined; if (typeof f !== 'function') stop(`${source.slice(n.callee.start, n.callee.end).slice(0, 24)} IS GEEN FUNCTIE`); return f(...args(n.arguments, s)); }
      default: stop('DIT KEN IK NIET: ' + n.type);
    }
  }
  const guard = (steps, f) => { left = steps; depth = 0; try { return f(); } catch (e) { throw e instanceof Crash ? e : new Crash(String(e && e.message).toUpperCase().slice(0, 80)); } };
  guard(150000, () => block(ast.body, root));
  return { has: (n) => FN.has(root.v.get(n)), call: (n, steps, ...a) => guard(steps, () => root.v.get(n)(...a)) };
}
