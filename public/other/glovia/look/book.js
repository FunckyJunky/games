// book.js: the journal as a leather book on a desk. The page faces the camera squarely, so the words on it can be ordinary, tappable text
// laid over the drawing; while a page turns they are part of the picture (snap() draws them on the paper) and come back after.
// Nothing is drawn while nothing moves. Units: 1 = 100 px of the screen, the page lies at z = 0.
import * as T from 'three';
import { surface, metresUV } from './surface-maps.js';
import { softShadow, roomLight, pickQuality, pixelRatio } from './light-rig.js';
import { windowShadow } from './realism.js';

export const LINE = 30;                                   // px between the lines; everything on the page is a whole number of lines high
let PAPER = '#fbe3ae'; const RULE = 'rgba(110,80,60,.24)', ease = t => t < .5 ? 4 * t * t * t : 1 - (-2 * t + 2) ** 3 / 2, clamp = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v));

export function createBook(canvas) {
  const low = pickQuality() === 'low', gl = new T.WebGLRenderer({ canvas, antialias: true, powerPreference: 'low-power' });
  gl.shadowMap.enabled = true; gl.shadowMap.type = T.PCFSoftShadowMap; gl.toneMapping = T.ACESFilmicToneMapping;
  const scene = new T.Scene(), cam = new T.PerspectiveCamera(26, 1, .5, 120), book = new T.Group(); scene.add(book); scene.background = new T.Color(0x140b07);
  const S = low ? 256 : 512, leather = surface('plaster', { color: 0x8a2a1c, seed: 4, size: S, relief: 2.4, wear: .5 }), wood = surface('wood', { color: 0x7a5236, seed: 7, size: 512, wear: .25, planks: 3 }), grain = surface('plaster', { color: 0xffffff, seed: 9, size: S, relief: .25, wear: 0 });
  const M = {
    desk: new T.MeshStandardMaterial(wood.props), cover: new T.MeshStandardMaterial({ ...leather.props, roughness: .62, metalness: 0, metalnessMap: null }),
    paper: new T.MeshStandardMaterial({ color: 0xffffff, normalMap: grain.normalMap, roughness: .92 }), stack: new T.MeshStandardMaterial({ color: 0xd9c7a6, roughness: .95 }),
    front: new T.MeshStandardMaterial({ normalMap: grain.normalMap, roughness: .92 }), back: new T.MeshStandardMaterial({ normalMap: grain.normalMap, roughness: .92, side: T.BackSide }),
    ribbon: new T.MeshStandardMaterial({ color: 0xb02a1a, roughness: .5, side: T.DoubleSide }), gold: new T.MeshStandardMaterial({ color: 0xd8a94e, metalness: 1, roughness: .32 }), china: new T.MeshStandardMaterial({ color: 0xf0e4d2, roughness: .28 }), coffee: new T.MeshStandardMaterial({ color: 0x2a130a, roughness: .12 }), black: new T.MeshStandardMaterial({ color: 0x17100e, roughness: .25 })
  };
  const sun = new T.DirectionalLight(0xffffff, 3), fill = new T.DirectionalLight(0xffffff, .6), lamp = new T.SpotLight(0xffd0a0, 0, 60, .62, .9, 0); softShadow(sun, { softness: 7, size: low ? 1024 : 2048, area: 11, far: 60, still: true });
  sun.position.set(-7, 9, 13); fill.position.set(6, -3, 12); lamp.position.set(5, 9, 12); scene.add(sun, sun.target, fill, lamp, lamp.target); let frame = null, pm = new T.PMREMGenerator(gl);
  let W = 0, H = 0, R = null, sheet = null, flat = null, left = null, lid = null, blank = null, D = 1, at = [0, 0], raf = 0, job = null, half = [], lit = [true, false];

  // the bare page: paper, its lines and a margin, as a picture of w x h px
  function paperCanvas(w, h) { const d = Math.min(2, devicePixelRatio || 1), c = document.createElement('canvas'); c.width = w * d; c.height = h * d; const x = c.getContext('2d'); x.scale(d, d); x.fillStyle = PAPER; x.fillRect(0, 0, w, h);
    let s = 7; const r = () => (s = s * 16807 % 2147483647) / 2147483647; for (let i = 0; i < 26; i++) { const a = r() * w, b = r() * h, q = 20 + r() * 90, g = x.createRadialGradient(a, b, 0, a, b, q); g.addColorStop(0, `rgba(176,132,84,${.02 + r() * .035})`); g.addColorStop(1, 'rgba(176,132,84,0)'); x.fillStyle = g; x.fillRect(0, 0, w, h); }
    x.fillStyle = RULE; for (let y = R.top + LINE - 6; y < h - 12; y += LINE) x.fillRect(0, Math.round(y), w, 1); return c; }
  const tex = c => { const t = new T.CanvasTexture(c); t.colorSpace = T.SRGBColorSpace; t.anisotropy = 4; return t; };

  // what is written on the page now, drawn on paper: the same words, on the same spot
  function snap(el) {
    const c = paperCanvas(R.w, R.h), x = c.getContext('2d'), o = { left: canvas.getBoundingClientRect().left + R.x, top: canvas.getBoundingClientRect().top + R.y }, box = el.getBoundingClientRect();
    x.save(); x.beginPath(); x.rect(box.left - o.left - 8, 0, box.width + 16, R.h); x.clip();
    const seen = r => r.width && r.right > box.left - 4 && r.left < box.right + 4;
    for (const e of el.querySelectorAll('*')) {
      const r = e.getBoundingClientRect(); if (!seen(r) || !e.offsetParent) continue; const cs = getComputedStyle(e), a = (+e.dataset.r || 0) * Math.PI / 180;
      if (e.dataset.art && e.complete && e.naturalWidth) { const w = e.offsetWidth, h = e.offsetHeight, q = Math.min(w / e.naturalWidth, h / e.naturalHeight), iw = e.naturalWidth * q, ih = e.naturalHeight * q; x.save(); x.imageSmoothingQuality = 'high'; x.drawImage(e, r.left - o.left + (w - iw) / 2, r.top - o.top + (h - ih) / 2, iw, ih); x.restore(); continue; }
      if (e.tagName == 'IMG' && e.complete && e.naturalWidth) { const w = e.offsetWidth, h = e.offsetHeight, p = parseFloat(cs.paddingLeft) || 0, pb = parseFloat(cs.paddingBottom) || p; x.save(); x.translate(r.left - o.left + r.width / 2, r.top - o.top + r.height / 2); const pa = (+e.closest('[data-r]')?.dataset.r || 0) * Math.PI / 180; x.rotate(pa || a); x.fillStyle = '#fffaf0'; x.shadowColor = 'rgba(60,30,10,.35)'; x.shadowBlur = 4; x.shadowOffsetY = 1; x.fillRect(-w / 2, -h / 2, w, h); x.shadowColor = 'transparent'; x.imageSmoothingEnabled = cs.imageRendering != 'pixelated'; const iw = w - 2 * p, ih = h - p - pb, q = Math.max(iw / e.naturalWidth, ih / e.naturalHeight), cw = iw / q, ch = ih / q; x.drawImage(e, (e.naturalWidth - cw) / 2, (e.naturalHeight - ch) / 2, cw, ch, -w / 2 + p, -h / 2 + p, iw, ih); x.restore(); }
      const bw = parseFloat(cs.borderBottomWidth); if (bw && cs.borderBottomStyle != 'none') { x.fillStyle = cs.borderBottomColor; x.fillRect(r.left - o.left, r.bottom - o.top - bw, r.width, bw); }
    }
    const w = document.createTreeWalker(el, NodeFilter.SHOW_TEXT), g = document.createRange();
    for (let n; n = w.nextNode();) {
      if (!n.data.trim() || !n.parentElement.offsetParent) continue; const cs = getComputedStyle(n.parentElement); x.font = `${cs.fontWeight} ${cs.fontSize} ${cs.fontFamily}`; x.fillStyle = cs.color; x.globalAlpha = +cs.opacity; const up = x.measureText('x').fontBoundingBoxAscent;
      let line = '', lr = null; const put = () => { if (lr && line.trim()) x.fillText(line.replace(/\s+$/, ''), lr.left - o.left, lr.top - o.top + up); };
      for (const m of n.data.matchAll(/\S+\s*/g)) { g.setStart(n, m.index); g.setEnd(n, m.index + m[0].trimEnd().length); const r = g.getClientRects()[0]; if (!r || !seen(r)) continue; if (lr && Math.abs(r.top - lr.top) < 4 && r.left >= lr.left) line += m[0]; else { put(); line = m[0]; lr = r; } }
      put();
    }
    x.restore(); return tex(c);
  }

  // a sheet bent into the gutter; f gives [angle along the sheet] for a turning one
  function bend(geo, p) {
    const A = geo.attributes.position, nx = geo.parameters.widthSegments, ny = geo.parameters.heightSegments, w = R.w / 100, h = R.h / 100, ds = w / nx;
    for (let j = 0; j <= ny; j++) { let x = 0, z = 0; for (let i = 0; i <= nx; i++) { const u = i / nx, k = j * (nx + 1) + i;
      if (i) { const th = p == null ? .85 * Math.exp(-(u * w) / .09) : Math.PI * ease(clamp(p * 1.7 - .7 * (1 - u) + .16 * (j / ny - .5) * Math.sin(Math.PI * p))); x += Math.cos(th) * ds; z += Math.sin(th) * ds; }
      A.setXYZ(k, x, h / 2 - j / ny * h, z); } }
    if (p == null) { const e = A.getZ(nx), sx = w / A.getX(nx); for (let k = 0; k < A.count; k++) { A.setZ(k, A.getZ(k) - e); A.setX(k, A.getX(k) * sx); } } else for (let k = 0; k < A.count; k++) A.setZ(k, A.getZ(k) + .012 + .03 * Math.sin(Math.PI * p));
    A.needsUpdate = true; geo.computeVertexNormals();
  }
  function build() {
    book.traverse(o => o.geometry?.dispose()); book.clear(); const w = R.w / 100, h = R.h / 100, X = -w / 2, m = .11, mesh = (g, mt, x, y, z, cast = true) => { const o = new T.Mesh(g, mt); o.position.set(x, y, z); o.castShadow = cast; o.receiveShadow = true; book.add(o); return o; };
    const desk = mesh(metresUV(new T.PlaneGeometry(60, 60), 7), M.desk, 0, 0, -.52, false); desk.rotation.z = .06;
    mesh(metresUV(new T.BoxGeometry(w + m, h + 2 * m, .09), 2.4), M.cover, m / 2, 0, -.46); half = [mesh(metresUV(new T.BoxGeometry(w + m, h + 2 * m, .09), 2.4), M.cover, -w - m / 2, 0, -.46)];
    for (let i = 0; i < 7; i++) { const q = .006 * (7 - i); mesh(new T.BoxGeometry(w - .03 + q, h - .02 + q, .05), M.stack, q / 2 + .01, -q / 4, -.4 + i * .052); half.push(mesh(new T.BoxGeometry(w - .03 + q, h - .02 + q, .05), M.stack, -w - q / 2 - .01, -q / 4, -.4 + i * .052)); }
    blank?.dispose(); blank = tex(paperCanvas(R.w, R.h)); M.paper.map = M.back.map = blank; M.paper.needsUpdate = M.back.needsUpdate = true;
    const page = new T.PlaneGeometry(w, h, 48, 1); bend(page, null); flat = mesh(page, new T.MeshStandardMaterial({ normalMap: grain.normalMap, roughness: .92, map: blank }), X, 0, 0, false); left = mesh(page.clone(), M.paper, X, 0, 0, false); left.scale.x = -1; left.material = M.paper.clone(); left.material.side = T.DoubleSide; half.push(left);
    const sg = new T.PlaneGeometry(w, h, 44, 6); sheet = new T.Group(); for (const k of ['front', 'back']) { const o = new T.Mesh(sg, M[k]); o.castShadow = k == 'front'; o.receiveShadow = true; sheet.add(o); } sheet.position.x = X; sheet.visible = false; book.add(sheet); M.front.shadowSide = T.DoubleSide;
    const rb = new T.PlaneGeometry(.13, .62, 1, 12), ra = rb.attributes.position; for (let i = 0; i < ra.count; i++) { const v = (ra.getY(i) + .31) / .62; ra.setZ(i, v > .45 ? .012 : -.46 * (1 - v / .45) ** .6); ra.setX(i, ra.getX(i) + .05 * Math.sin(v * 5)); } rb.computeVertexNormals(); mesh(rb, M.ribbon, w / 2 - .5, -h / 2 - .02, .01);
    // the cover that opens: leather outside with gold on it, paper inside
    lid = new T.Group(); lid.position.set(X, 0, .02); const c = new T.Mesh(metresUV(new T.BoxGeometry(w + m, h + 2 * m, .08), 2.4), M.cover); c.position.set((w + m) / 2, 0, .05); c.castShadow = c.receiveShadow = true; lid.add(c);
    const f = document.createElement('canvas'); f.width = 1024; f.height = Math.round(1024 * h / w); const y = f.getContext('2d'); y.strokeStyle = y.fillStyle = '#fff'; y.lineWidth = 6; y.strokeRect(60, 60, 904, f.height - 120); y.lineWidth = 2; y.strokeRect(78, 78, 868, f.height - 156); y.textAlign = 'center'; y.font = '700 190px Caveat, cursive'; y.fillText('Journal', 512, f.height * .36); y.font = '500 84px Caveat, cursive'; y.fillText(String(new Date().getFullYear()), 512, f.height * .36 + 130);
    for (let r = 0; r < 7; r++) for (let k = 0, n = r * 6 || 1; k < n; k++) { const a = k / n * 6.2832 + r * .13; y.beginPath(); y.arc(512 + Math.cos(a) * r * 20, f.height * .68 + Math.sin(a) * r * 20, 5.5 - r * .45, 0, 7); y.fill(); }
    const at = new T.CanvasTexture(f), foil = new T.Mesh(new T.PlaneGeometry(w + m, h + 2 * m), new T.MeshStandardMaterial({ color: 0xe2b45c, metalness: .55, roughness: .3, emissive: 0x6a4a14, alphaMap: at, transparent: true })); foil.position.set((w + m) / 2, 0, .093); lid.add(foil); lid.visible = false; book.add(lid);
    // a pen and a cup, seen while the book opens
    const pen = new T.Group(), rod = (r1, r2, l, y, mt) => { const o = new T.Mesh(new T.CylinderGeometry(r1, r2, l, 24), mt); o.position.y = y; o.castShadow = true; pen.add(o); }; rod(.1, .1, 1.7, .6, M.black); rod(.105, .105, .1, -.26, M.gold); rod(.09, .1, 1, -.8, M.black); rod(.09, .02, .3, -1.45, M.gold); pen.position.set(w / 2 + .75, -h * .12, -.41); pen.rotation.z = .12; book.add(pen);
    const cup = new T.Mesh(new T.LatheGeometry([[0, 0], [.42, 0], [.5, .06], [.62, .5], [.66, .9], [.62, .9], [.57, .5], [.45, .12], [0, .1]].map(q => new T.Vector2(...q)), 48), M.china); cup.rotation.x = Math.PI / 2; cup.position.set(w / 2 + 1.15, h * .36, -.5); cup.castShadow = cup.receiveShadow = true; book.add(cup); const cof = new T.Mesh(new T.CircleGeometry(.6, 40), M.coffee); cof.position.set(w / 2 + 1.15, h * .36, .24); book.add(cof);
    if (frame) scene.remove(frame); sun.target.position.set(0, 0, 0); frame = windowShadow(sun, { width: Math.max(w, 3) * 1.05, height: h * .8, bars: 1, near: .55, wall: 12 }); scene.add(frame);
  }
  const swing = k => { const a = Math.PI * ease(clamp((k - .16) / .62)); lid.rotation.y = -a; for (const o of half) o.visible = a > 1.7; };   // the left half appears behind the lid as it comes over
  const place = (far = 0) => { cam.position.set(at[0] * (1 - far), at[1] * (1 - far) - far * D * .42, D * (1 + far * .62)); cam.rotation.set(Math.atan(far * .42 / (1 + far * .62)), 0, far * -.05); };
  const draw = () => { sun.shadow.needsUpdate = true; gl.render(scene, cam); };

  const LK = { cover: '#8a2a1c', desk: '#7a5236', paper: '#fbe3ae', lamp: 1, when: 'auto' }; let baked = [LK.cover, LK.desk].join();
  const api = {
    /** what is chosen in Looks: leather, desk, paper, how bright, and the light: auto, day or candle */
    look(o) { const was = JSON.stringify(LK); Object.assign(LK, o); if (JSON.stringify(LK) == was) return; if (baked != [LK.cover, LK.desk].join()) { const q = surface('plaster', { color: new T.Color(LK.cover).getHex(), seed: 4, size: S, relief: 2.4, wear: .5 }), w = surface('wood', { color: new T.Color(LK.desk).getHex(), seed: 7, size: 512, wear: .25, planks: 3 }), swap = (m, p) => { for (const k of ['repeat', 'offset']) p.map[k].copy(m.map[k]); m.map = p.map; m.needsUpdate = true; }; swap(M.cover, q.props); swap(M.desk, w.props); baked = [LK.cover, LK.desk].join(); } PAPER = LK.paper; if (R) { job?.end(); build(); place(); } api.light(...lit); },
    /** view size and where the page lies in it, all in px; top: where the first line starts */
    layout(w, h, r) { W = w; H = h; R = r; gl.setPixelRatio(low ? 1.5 : pixelRatio('high')); gl.setSize(w, h, false); cam.aspect = w / h; D = h / 200 / Math.tan(cam.fov * Math.PI / 360); cam.updateProjectionMatrix(); at = [(w / 2 - r.x - r.w / 2) / 100, -(h / 2 - r.y - r.h / 2) / 100]; job?.end(); build(); place(); draw(); },
    /** daylight through the window, or a lamp in the evening */
    light(day, grey) { lit = [day, grey]; if (LK.when != 'auto') { day = LK.when == 'day'; grey = false; }
      sun.color.set(day ? grey ? 0xe8eefc : 0xfff0d6 : 0x8fa4d8); sun.intensity = day ? grey ? 2.1 : 2.7 : .35; sun.shadow.intensity = day ? grey ? .35 : .5 : .6; fill.color.set(day ? 0xdfe8ff : 0xffc890); fill.intensity = day ? .75 : .35; lamp.intensity = day ? 0 : 3; gl.toneMappingExposure = (day ? 1.12 : 1.05) * LK.lamp;
      scene.environment?.dispose(); scene.environment = roomLight(pm, { walls: day ? 0x3a332c : 0x120c09, panels: day ? [{ at: [-9, 9, 9], size: [6, 7], color: 0xfff2dc, power: 5 }] : [{ at: [6, 9, 9], size: [2, 2], color: 0xffb468, power: 16 }] }); scene.environmentIntensity = day ? .55 : .4; if (R) draw();
    },
    snap,
    get busy() { return !!job; },
    /** turn a page. dir 1: on, -1: back. old and next are pictures from snap(). Returns a hand: set(0..1) moves it, end(done) lets go */
    turn(dir, old, next) {
      job?.end(); const F = flat.material; M.front.map = dir > 0 ? old : next; F.map = dir > 0 ? next : old; M.front.needsUpdate = F.needsUpdate = true; sheet.visible = true; let p = 0, over = false;
      const show = q => { p = q; bend(sheet.children[0].geometry, dir > 0 ? q : 1 - q); draw(); }; show(0);
      const fin = () => { if (over) return; over = true; cancelAnimationFrame(raf); job = null; sheet.visible = false; F.map = blank; M.front.map = null; F.needsUpdate = true; old.dispose(); next.dispose(); draw(); };
      return job = { set: show, end: fin, go(done = true, ms = 760) { return new Promise(ok => { const a = p, z = done ? 1 : 0, t0 = performance.now(), T1 = Math.max(180, ms * Math.abs(z - a)); const f = t => { if (over) return ok(); const k = clamp((t - t0) / T1); show(a + (z - a) * (1 - (1 - k) ** 2.2)); if (k < 1) raf = requestAnimationFrame(f); else ok(); }; raf = requestAnimationFrame(f); }); } };
    },
    /** the book lies closed, opens, and the camera comes down to the page */
    open(ms = 1700) { return new Promise(ok => { job?.end(); let over = false; lid.visible = true; const t0 = performance.now(), fin = () => { if (over) return; over = true; job = null; swing(1); lid.visible = false; place(); draw(); ok(); }; job = { end: fin }; const f = t => { if (over) return; const k = clamp((t - t0) / ms); swing(k); place(1 - ease(clamp((k - .22) / .78))); draw(); k < 1 ? raf = requestAnimationFrame(f) : fin(); }; f(t0); }); },
    /** a still moment of the opening, for checks */
    pose(k) { lid.visible = k < 1; swing(k); place(1 - ease(clamp((k - .22) / .78))); draw(); },
    dispose() { job?.end(); gl.dispose(); }
  };
  canvas.addEventListener('webglcontextrestored', () => setTimeout(() => api.light(...lit), 60));   // a phone may take the picture away while the app is in the back
  return api;
}
