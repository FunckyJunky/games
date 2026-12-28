// compass.js: which way the phone looks. const c = createCompass(); c.ask() from a touch (an iPhone asks first); c.step(dt) each frame -> degrees, 0 north, 90 east.
// Works upright (the way the back of the phone looks), flat on a table (the top of the screen) and turned on its side. Without a compass the boat swings slowly at anchor.
export function createCompass(home = 232) {
  const rad = Math.PI / 180, wrap = d => ((d + 180) % 360 + 360) % 360 - 180; let raw = null, off = null, at = 0, head = home, pan = home, asked = false, clock = 0;
  function hear(e) {
    if (e.alpha == null || e.beta == null) return; const a = e.alpha * rad, b = e.beta * rad, g = e.gamma * rad, sa = Math.sin(a), ca = Math.cos(a), sb = Math.sin(b), cb = Math.cos(b), sg = Math.sin(g), cg = Math.cos(g);
    // [east, north] of the back of the phone, and of what is up on the screen
    const s = (screen.orientation?.angle ?? window.orientation ?? 0) * rad, back = [-ca * sg - sa * sb * cg, -sa * sg + ca * sb * cg], X = [ca * cg - sa * sb * sg, sa * cg + ca * sb * sg], Y = [-sa * cb, ca * cb], up = [X[0] * Math.sin(s) + Y[0] * Math.cos(s), X[1] * Math.sin(s) + Y[1] * Math.cos(s)], x = back[0] + up[0], y = back[1] + up[1];
    if (x * x + y * y < .02) return; const h = Math.atan2(x, y) / rad;
    if (e.webkitCompassHeading != null && !(e.webkitCompassAccuracy < 0)) { if (cb > .25 || (off == null && cb > 0)) { const o = wrap(e.webkitCompassHeading + e.alpha); off = off == null ? o : off + wrap(o - off) * .04; } } else if (e.absolute || e.type == 'deviceorientationabsolute') off = 0;
    if (off == null) return; raw = h + off; at = performance.now();
  }
  const listen = () => { for (const n of ['deviceorientationabsolute', 'deviceorientation']) addEventListener(n, hear); };
  return {
    get live() { return raw != null && performance.now() - at < 3000; }, get heading() { return ((head % 360) + 360) % 360; }, get pan() { return pan; }, hear,
    /** needs a touch on an iPhone. Asked once */
    ask() { if (asked) return; const D = window.DeviceOrientationEvent; if (!D) { asked = true; return; } if (D.requestPermission) { asked = true; D.requestPermission().then(r => { if (r == 'granted') listen(); }, () => { asked = false; }); } else { asked = true; listen(); } },
    nudge(d) { home = ((home + d) % 360 + 360) % 360; },   // without a compass: turned by the buttons
    step(d, still) { clock += d; const to = this.live ? raw : home + (still ? 0 : 26 * Math.sin(clock * .045)), k = wrap(to - head) * (1 - Math.exp(-d * (this.live ? 9 : .8))); head += k; pan += k; return this.heading; }
  };
}
