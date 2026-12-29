// haper.js: when it stays silent too long, the picture itself gets stuck. First it frays, then whole pieces shove aside and smear, until hardly anything is left but
//   the sign that DOOS is buffering. The moment a voice begins, everything snaps back. So waiting is never a still picture, and never looks like a mistake of ours.
import { w } from './taal.js';
const $ = (id) => document.getElementById(id), R = Math.random, clamp = (x, a, b) => Math.min(b, Math.max(a, x)), NA = 2.6, VOL = 4.6;   // seconds: when it starts, and how long until it is at its worst
export class Haper {
  constructor(bron, stem, rustig) { this.el = $('haper'); this.g = this.el.getContext('2d'); this.b = bron; this.stem = stem; this.rustig = rustig; this.k = 0; this.stil = 0; this.tot = 0; this.weg = 0; this.pc = 0; this.tekst = ''; this.klein = document.createElement('canvas'); this.kg = this.klein.getContext('2d'); }
  /** leeft: a voice sounds, or something is being typed. mag: the show is running */
  frame(t, dt, leeft, mag) {
    if (!mag || leeft) { if (this.k > 0) this.los(mag); this.stil = 0; if (this.weg > 0) { this.weg -= dt; if (this.weg <= 0) this.leeg(); } return; }
    this.stil += dt; const s = this.stil - NA; if (s <= 0) return; if (!this.k) this.begin();
    // at its worst it breathes a little, so that a long wait does not become one solid wall
    const k = this.k = s < VOL ? Math.max(.02, (s / VOL) ** 1.35) : .9 + .1 * Math.sin((s - VOL) * 1.1); this.logo(t, s, k); if (t < this.tot) return; this.tot = t + (this.rustig ? .5 : .05 + R() * .07); this.teken(k);
  }
  begin() { this.weg = 0; this.pc = 0; this.el.classList.remove('dicht'); this.el.hidden = false; this.el.style.filter = getComputedStyle(this.b).filter; const e = $('buffer'); e.classList.remove('klaar'); }
  leeg() { this.el.hidden = true; $('buffer').hidden = true; this.g.clearRect(0, 0, this.el.width, this.el.height); }
  los(mag) { const veel = this.k > .22; this.k = 0; this.tot = 0; if (!mag || !veel) { this.leeg(); return; } this.weg = .3; $('buffer').classList.add('klaar'); this.zeg(100); this.el.classList.add('dicht'); this.stem().toon(180, .16, .05, 'square', 1500); }
  zeg(n) { const x = `${w('buffer')} ${n}%`; if (x !== this.tekst) { this.tekst = x; $('buftekst').textContent = x; } }
  /** he always gets stuck at 99 */
  logo(t, s, k) { const e = $('buffer'); if (k < .16) return; e.hidden = false; this.zeg(Math.min(99, Math.floor(99 * (1 - Math.exp(-(s - 1) * .62)) + 1))); if (!this.rustig) e.style.transform = `translate(-50%,-50%) translate(${R() < k * .07 ? (R() - .5) * 26 : 0}px,0)`; }
  teken(k) {
    const { el, g, b, klein, kg } = this, W = Math.min(720, Math.max(360, b.width >> 1)), H = Math.round(W * b.height / b.width); if (el.width !== W || el.height !== H) { el.width = W; el.height = H; }
    if (this.rustig) { g.clearRect(0, 0, W, H); g.fillStyle = `rgba(33,23,58,${.75 * k})`; g.fillRect(0, 0, W, H); return; }
    // the picture in blocks: the longer it takes, the bigger they are
    const px = 1 + Math.round(k * k * 15), kw = Math.ceil(W / px), kh = Math.ceil(H / px); klein.width = kw; klein.height = kh; kg.drawImage(b, 0, 0, kw, kh); g.imageSmoothingEnabled = false; const sx = kw / W, sy = kh / H;
    if (k < .3) g.clearRect(0, 0, W, H);                                                   // only tears yet; later the old picture stays and smears
    else { g.globalAlpha = 1 - k * .45; g.drawImage(klein, 0, 0, kw, kh, 0, 0, W, H); g.globalAlpha = 1; }
    const stuk = (y, h, o, van) => g.drawImage(klein, 0, clamp(van, 0, H - h) * sy, kw, Math.max(1, h * sy), o, y, W, h);
    for (let i = 0, n = 3 + k * 26; i < n; i++) { const h = (4 + R() * R() * 90 * (.25 + k)) * H / 400, y = R() * H, o = (R() - .5) * W * (.08 + k * .95); stuk(y, h, o, y + (R() < k * .55 ? (R() - .5) * H * .9 : 0)); if (R() < .3 + k * .3) { g.globalCompositeOperation = 'lighter'; g.globalAlpha = .28 + k * .2; g.fillStyle = ['#ff2b5e', '#15c9ff', '#2fffa0', '#7a3dff'][R() * 4 | 0]; g.fillRect(R() < .5 ? 0 : W * R(), y, W * (.2 + R() * .8), R() < .4 ? h : Math.max(1.5, h * .2)); g.globalAlpha = 1; g.globalCompositeOperation = 'source-over'; } }
    // lost blocks, as in a film that arrives with holes in it
    const c = Math.round(W / 34); for (let i = 0, n = k * k * 95; i < n; i++) { const x = (R() * 34 | 0) * c, y = (R() * (H / c) | 0) * c, l = c * (1 + (R() * 5 | 0)); if (R() < .55) g.drawImage(el, R() * (W - l), R() * (H - c), l, c, x, y, l, c); else { g.fillStyle = ['#21173a', '#1f1433', '#3a2a63', '#9dffce', '#e6382c'][R() * (R() < .7 ? 3 : 5) | 0]; g.globalAlpha = .85; g.fillRect(x, y, l, c); g.globalAlpha = 1; } }
    g.fillStyle = 'rgba(255,243,220,.55)'; for (let i = 0; i < k * 420; i++) g.fillRect(R() * W, R() * H, 1 + R() * 7, 1.3); if (R() < k * .16) this.stem().toon(70 + R() * 1500, .03 + R() * .04, .012 + k * .016, 'square', 60 + R() * 500);
  }
}
