// XREAL One / One Pro: the head turns the view. The glasses send their gyroscope and accelerometer over their USB cable to a little program on this computer
// (Start XREAL VR.bat, or /voyage/xreal-bridge.py), which passes them on at ws://localhost:8765/ws. The same bridge, the same readings (28 bytes: seconds, gyro xyz in rad/s,
// accelerometer xyz in m/s2) and the same calibration (localStorage lv-xr-cal) as Leviathan Voyage: whoever has calibrated there is ready here.
import { SET, keepSet } from './settings.js';
export function makeXreal({ me, note, full, menu }) {
  const V3 = {
    dot: (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2],
    cross: (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]],
    len: (a) => Math.hypot(a[0], a[1], a[2]),
    scale: (a, k) => [a[0] * k, a[1] * k, a[2] * k],
    sub: (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]],
    norm: (a) => { const l = Math.hypot(a[0], a[1], a[2]) || 1; return [a[0] / l, a[1] / l, a[2] / l]; },
    perp: (a, n) => { const d = a[0] * n[0] + a[1] * n[1] + a[2] * n[2]; return [a[0] - d * n[0], a[1] - d * n[1], a[2] - d * n[2]]; },
  };
  const wrapPi = (a) => a - 2 * Math.PI * Math.floor((a + Math.PI) / (2 * Math.PI));

  const CAL_GUESS = { ex: [0, 0, 1], ey: [0, -1, 0], ez: [1, 0, 0], sg: 1, bias: [0, 0, 0], guess: 1 };
  const head = { ws: null, open: false, bridge: '', retry: 0, lastData: 0, n: 0, nT: 0, rate: 0, cal: { ...CAL_GUESS }, q: [1, 0, 0, 0], ki: [0, 0, 0], boost: 1, yawPrev: null, yawU: 0, sy: 0, sp: 0, sr: 0, sent: 0, pOff: 0, rOff: 0, live: false, upFixed: false, still: { n: 0, g: [0, 0, 0], g2: 0, a: [0, 0, 0] } };
  try { const c = JSON.parse(localStorage.getItem('lv-xr-cal') || 'null'); if (c && c.ex && c.ey && c.ez && c.bias) head.cal = c; } catch { }
  const vrStatus = () => { };
  const box = document.createElement('div'); box.id = 'xcal'; box.hidden = true; box.innerHTML = '<p>XREAL glasses</p><b data-vc="step"></b><span data-vc="sub"></span><i><u data-vc="bar"></u></i><small>Esc stops</small>'; document.body.append(box);
  /* one reading: dt seconds after the last, the gyro (rad/s) and the accelerometer (m/s2), as the glasses give them */
  function headSample(dt, g, a) {
    if (!(dt > 2e-4 && dt < 0.05)) dt = head.rate > 50 ? 1 / head.rate : 0.001;
    head.n++;
    if (calib.on) calib.feed(dt, g, a);
    const C = head.cal, gb = V3.sub(g, C.bias);
    /* the gyro's drift, from the moments the head is still (and its up, before it is calibrated) */
    const S = head.still, m = Math.hypot(gb[0], gb[1], gb[2]);
    if (m > 0.06) { S.n = 0; S.g = [0, 0, 0]; S.a = [0, 0, 0]; S.g2 = 0; }
    else {
      S.n++; S.g = [S.g[0] + g[0], S.g[1] + g[1], S.g[2] + g[2]]; S.a = [S.a[0] + a[0], S.a[1] + a[1], S.a[2] + a[2]]; S.g2 += m * m;
      if (S.n >= 1200 && !calib.on) {
        const mg = V3.scale(S.g, 1 / S.n), sd = Math.sqrt(S.g2 / S.n);
        if (sd < 0.02) {
          C.bias = C.bias.map((b, k) => b + (mg[k] - b) * 0.3);
          if (C.guess && !head.upFixed) {
            /* not calibrated yet: at least up is up (gravity), the rest guessed */
            const up = V3.norm(S.a);
            const ex = V3.norm(V3.perp(C.ex, up)), ez0 = V3.cross(ex, up);
            C.ey = up; C.ex = ex; C.ez = V3.dot(ez0, C.ez) >= 0 ? ez0 : V3.scale(ez0, -1);
            head.upFixed = true; head.boost = 1;
          }
        }
        S.n = 0; S.g = [0, 0, 0]; S.a = [0, 0, 0]; S.g2 = 0;
      }
    }
    const w = V3.scale([V3.dot(gb, C.ex), V3.dot(gb, C.ey), V3.dot(gb, C.ez)], C.sg);
    const ac = [V3.dot(a, C.ex), V3.dot(a, C.ey), V3.dot(a, C.ez)];
    mahony(w, ac, dt);
  }
  function mahony(w, a, dt) {
    let [q0, q1, q2, q3] = head.q;
    let gx = w[0], gy = w[1], gz = w[2];
    const an = Math.hypot(a[0], a[1], a[2]);
    if (an > 7.5 && an < 12.5) {
      const ax = a[0] / an, ay = a[1] / an, az = a[2] / an;
      /* up as the head's frame sees it now; the measured one pulls it over */
      const vx = 2 * (q1 * q2 + q0 * q3), vy = 1 - 2 * (q1 * q1 + q3 * q3), vz = 2 * (q2 * q3 - q0 * q1);
      const ex = ay * vz - az * vy, ey = az * vx - ax * vz, ez = ax * vy - ay * vx;
      const kp = 0.7 + head.boost * 9, ki = head.boost > 0 ? 0 : 0.015;
      head.ki[0] += ki * ex * dt; head.ki[1] += ki * ey * dt; head.ki[2] += ki * ez * dt;
      gx += kp * ex + head.ki[0]; gy += kp * ey + head.ki[1]; gz += kp * ez + head.ki[2];
    }
    head.boost = Math.max(0, head.boost - dt / 1.2);
    const h = 0.5 * dt;
    const d0 = -q1 * gx - q2 * gy - q3 * gz, d1 = q0 * gx + q2 * gz - q3 * gy, d2 = q0 * gy + q3 * gx - q1 * gz, d3 = q0 * gz + q1 * gy - q2 * gx;
    q0 += d0 * h; q1 += d1 * h; q2 += d2 * h; q3 += d3 * h;
    const l = Math.hypot(q0, q1, q2, q3) || 1;
    head.q = [q0 / l, q1 / l, q2 / l, q3 / l];
  }
  /* which way the head points: turned (+ right), up (+), tilted (+ right ear down) */
  function headAngles() {
    const [q0, q1, q2, q3] = head.q;
    const r02 = 2 * (q1 * q3 + q0 * q2), r12 = 2 * (q2 * q3 - q0 * q1), r22 = 1 - 2 * (q1 * q1 + q2 * q2);
    const r10 = 2 * (q1 * q2 + q0 * q3), r11 = 1 - 2 * (q1 * q1 + q3 * q3);
    return [Math.atan2(-r02, r22), Math.asin(Math.max(-1, Math.min(1, -r12))), Math.atan2(-r10, r11)];
  }
  const calib = {
    on: false, step: 0, t: 0, n: 0, g: [0, 0, 0], a: [0, 0, 0], sd: 0, G: [0, 0, 0], aL: null, a0: null, up: null, bias: null, Gn: null, dA: null, Gt: null,
    STEPS: [
      ['Look straight ahead', 'and hold still'],
      ['Slowly look up', 'nod your head up, as far as is easy'],
      ['Back to straight ahead', ''],
      ['Turn your head right', 'slowly, as far as is easy'],
      ['Back to straight ahead', 'and hold still'],
    ],
    start() {
      if (!head.open) { note('Connect the glasses first'); return; }
      Object.assign(this, { on: true, step: 0, t: 0 }); this.reset();
      box.hidden = false; this.show('', 0);
    },
    reset() { this.n = 0; this.g = [0, 0, 0]; this.a = [0, 0, 0]; this.sd = 0; this.G = [0, 0, 0]; this.t = 0; this.aL = null; },
    show(sub, k) {
      const [st, def] = this.STEPS[this.step];
      for (const e of box.querySelectorAll('[data-vc="step"]')) e.textContent = st;
      for (const e of box.querySelectorAll('[data-vc="sub"]')) e.textContent = sub || def;
      for (const e of box.querySelectorAll('[data-vc="bar"]')) e.style.width = Math.round(Math.max(0, Math.min(1, k)) * 100) + '%';
    },
    next() { this.step++; this.reset(); if (this.step >= this.STEPS.length) this.finish(); else this.show('', 0); },
    cancel(msg) { this.on = false; box.hidden = true; if (msg) note(msg); },
    /* still for a while: the readings' average */
    holdStill(dt, g, a, secs) {
      const m = this.bias ? V3.len(V3.sub(g, this.bias)) : 0;
      if (this.n > 50) { const mg = V3.scale(this.g, 1 / this.n); if (V3.len(V3.sub(g, mg)) > 0.08) { this.reset(); this.show('moving: hold still', 0); return false; } }
      this.n++; this.g = this.g.map((v, k) => v + g[k]); this.a = this.a.map((v, k) => v + a[k]); this.t += dt;
      if (Math.round(this.t * 30) !== Math.round((this.t - dt) * 30)) this.show('', this.t / secs);
      return this.t >= secs && m < 0.5;
    },
    feed(dt, g, a) {
      if (!this.on) return;
      this.aL = this.aL ? this.aL.map((v, k) => v + (a[k] - v) * Math.min(1, dt / 0.06)) : a.slice();
      if (this.step === 0 || this.step === 4) {
        if (this.holdStill(dt, g, a, 2)) {
          const mg = V3.scale(this.g, 1 / this.n), ma = V3.scale(this.a, 1 / this.n), gl = V3.len(ma);
          if (gl < 7 || gl > 13) { this.cancel('No gravity in the readings: calibration stopped'); return; }
          if (this.step === 0) { this.bias = mg; this.a0 = ma; } else { this.bias = V3.scale([mg[0] + this.bias[0], mg[1] + this.bias[1], mg[2] + this.bias[2]], 0.5); this.up = V3.norm(ma); }
          this.next();
        }
        return;
      }
      const gb = V3.sub(g, this.bias), up = V3.norm(this.a0);
      this.G = this.G.map((v, k) => v + gb[k] * dt); this.t += dt;
      if (this.step === 1) {
        const ang = V3.len(V3.perp(this.G, up));
        this.show('', ang / 0.4);
        if (ang >= 0.4) { this.Gn = this.G.slice(); this.dA = V3.sub(this.aL, this.a0); this.next(); }
        else if (this.t > 12) { this.reset(); this.show('no nod seen: look up slowly', 0); }
      } else if (this.step === 2) {
        this.show('', this.t / 2);
        if (this.t > 2) this.next();
      } else if (this.step === 3) {
        const ang = Math.abs(V3.dot(this.G, up));
        this.show('', ang / 0.5);
        if (ang >= 0.5) { this.Gt = this.G.slice(); this.next(); }
        else if (this.t > 12) { this.reset(); this.show('no turn seen: turn slowly to the right', 0); }
      }
    },
    finish() {
      this.on = false; box.hidden = true;
      const ey = this.up || V3.norm(this.a0);
      const sg = V3.dot(this.Gt, ey) < 0 ? 1 : -1;        /* a turn right goes round up the other way */
      const xp = V3.perp(V3.scale(this.Gn, sg), ey);
      if (V3.len(xp) < 0.2) { note('Calibration: the nod was not clear, try again'); return; }
      const ex = V3.norm(xp), ez0 = V3.cross(ex, ey), back = V3.scale(V3.perp(this.dA, ey), -1);
      /* looking up, gravity swings toward the face: ahead is where it went (back the other way) */
      const ez = V3.len(back) > 1 && V3.dot(ez0, back) < 0 ? V3.scale(ez0, -1) : ez0;
      head.cal = { ex, ey, ez, sg, bias: this.bias };
      try { localStorage.setItem('lv-xr-cal', JSON.stringify(head.cal)); } catch (e) {}
      head.q = [1, 0, 0, 0]; head.ki = [0, 0, 0]; head.boost = 1; head.pOff = 0; head.rOff = 0; head.yawPrev = null; head.upFixed = true;
      note('Glasses calibrated');
      vrStatus();
    },
  };


  function connect() {
    if (head.ws || !SET.xr) return; let ws; try { ws = new WebSocket('ws://localhost:8765/ws'); } catch { head.bridge = 'blocked'; return; }
    ws.binaryType = 'arraybuffer'; head.ws = ws; ws.onopen = () => { head.open = true; head.bridge = 'running'; head.boost = 1; };
    ws.onmessage = e => { if (typeof e.data === 'string') { try { head.bridge = JSON.parse(e.data).status || head.bridge; } catch { } return; } const d = new DataView(e.data), f = o => d.getFloat32(o, true); for (let o = 0; o + 28 <= d.byteLength; o += 28) headSample(f(o), [f(o + 4), f(o + 8), f(o + 12)], [f(o + 16), f(o + 20), f(o + 24)]); head.lastData = performance.now(); };
    ws.onclose = () => { const was = head.open; head.ws = null; head.open = false; if (!was) head.bridge = 'none'; clearTimeout(head.retry); if (SET.xr) head.retry = setTimeout(connect, was ? 1000 : 3000); }; ws.onerror = () => { };
  }
  function disconnect() { clearTimeout(head.retry); const w = head.ws; head.ws = null; head.open = head.live = false; if (w) { w.onclose = null; try { w.close(); } catch { } } if (calib.on) calib.cancel(''); }
  const recenter = () => { const [y, p, r] = headAngles(); head.pOff = head.sp = p; head.rOff = head.sr = r; head.yawPrev = y; head.yawU = head.sy = head.sent = 0; me.pitch = 0; P.off = 0; P.last = 0; note('Straight ahead is here'); };
  // only the horizon and the look up and down: what lies ahead stays where it is
  const level = () => { const [, p, r] = headAngles(); head.pOff = head.sp = p; head.rOff = head.sr = r; if (SET.xrMode != 'half') me.pitch = 0; P.off = 0; P.last = SET.xrMode == 'half' ? null : 0; note('Level'); };
  const MODES = { vr: 'Full VR: the head turns view and body', half: 'Half VR: the head only looks round', screen: 'Only a screen: the head does nothing' };
  // what the head has done since the last picture. y: turned since then, yaw: turned in all, p: up, r: tilted
  const P = { off: 0, last: null, was: false }, X = { get on() { return !!SET.xr; }, get live() { return head.live; }, out: null, head, calib, recenter, level, hang: false };
  X.angles = () => { if (!head.live) return 'nothing yet'; const [, p, r] = headAngles(), d = v => Math.round(v * 57.3); return `turned ${d(wrapPi(head.sy))}°, up ${d(head.sp - head.pOff)}°, tilted ${d(wrapPi(head.sr - head.rOff))}°`; };
  X.frame = now => { const dt = Math.min(.1, Math.max(.001, (now - (X.t || now)) / 1000)); X.t = now; X.out = null; if (!SET.xr) return null; head.live = head.open && now - head.lastData < 400 && head.boost <= 0 && !calib.on;
    if (calib.on && now - head.lastData > 700 && now - (calib.warnT || 0) > 500) { calib.warnT = now; calib.show(head.open ? 'no readings from the glasses: are they plugged in, in Follow mode?' : 'the bridge is not connected', 0); }
    if (now - head.nT > 1000) { head.rate = Math.round(head.n * 1000 / (now - head.nT)); head.n = 0; head.nT = now; } if (!head.live) { head.yawPrev = null; return null; }
    const [y, p, r] = headAngles(); if (head.yawPrev === null) { head.yawPrev = y; head.yawU = head.sy = head.sent = 0; head.sp = p; head.sr = r; if (!P.was) { P.was = true; note('The glasses turn the view now. R: straight ahead is here'); } }
    head.yawU += wrapPi(y - head.yawPrev); head.yawPrev = y; const k = 1 - Math.exp(-dt / Math.max(.001, SET.xrSmooth / 1000)); head.sy += (head.yawU - head.sy) * k; head.sp += (p - head.sp) * k; head.sr += wrapPi(r - head.sr) * k; const dy = head.sy - head.sent; head.sent = head.sy;
    const g = SET.xrGain || 1; X.raw = { yaw: head.sy, p: head.sp - head.pOff }; if (SET.xrMode == 'screen') return null; return X.out = { y: dy * g, yaw: head.sy * g, p: (head.sp - head.pOff) * g, r: SET.xrRoll ? wrapPi(head.sr - head.rOff) : 0 }; };
  // on foot: the body turns with the head, one walks where one looks. What the mouse adds to the look up and down stays
  X.walk = () => { const o = X.out; if (!o || SET.xrMode == 'half' || X.hang) { P.last = null; if (o && SET.xrMode == 'half' && SET.xrTurn && !X.hang) { const a = Math.abs(o.yaw) - .45; if (a > 0) me.yaw += Math.sign(o.yaw) * Math.min(1.4, a * 2.2) * .016; } return; } me.yaw += o.y; if (P.last == null) P.off = 0; else P.off += me.pitch - P.last; P.off = Math.max(-1.2, Math.min(1.2, P.off)); me.pitch = Math.max(-1.45, Math.min(1.45, o.p + P.off)); P.last = me.pitch; };
  // the finished camera. free: a camera that is led by the story, by a person or by the drone; the head looks round from there
  X.camera = (cam, free) => { if (!SET.xr || SET.xrMode == 'screen') return; if (Math.abs(cam.fov - SET.xrFov) > .01) { cam.fov = SET.xrFov; cam.updateProjectionMatrix(); } const o = X.out; if (!o || X.hang) return; if (free) { cam.rotation.order = 'YXZ'; cam.rotation.setFromQuaternion(cam.quaternion, 'YXZ'); cam.rotation.set(Math.max(-1.5, Math.min(1.5, cam.rotation.x + o.p)), cam.rotation.y - o.yaw, cam.rotation.z); } if (o.r) cam.rotateZ(-o.r); };
  // one picture for each eye, side by side (3D mode of the glasses): the one half of the page is copied to the other
  X.stereo = () => !!(SET.xr && SET.xr3d); const L = document.createElement('div'), R = document.createElement('div'); L.id = 'eyeL'; R.id = 'eyeR'; R.setAttribute('aria-hidden', 'true'); R.inert = true; let copyT = 0; const MOVE = ['#srv', '#vinfo', '#voy', '#tip', '#do', '#way', '#mis', '#keys', '#wait', '#board', '#set', '#xcal', '#sail', '#vfin', '#start', '#xdot'];
  X.width = () => X.stereo() && SET.xr3d == 1 ? innerWidth / 2 : innerWidth;
  X.page = dt => { const on = X.stereo(); if (on != !!L.parentNode) { if (on) { document.body.prepend(L); document.body.append(R); } else { document.body.append(...L.childNodes); L.remove(); R.remove(); R.textContent = ''; } document.body.classList.toggle('xr3d', on); } if (!on) return; document.body.classList.toggle('xrhalf', SET.xr3d == 2); for (const q of MOVE) for (const e of document.querySelectorAll(q)) if (!L.contains(e) && !R.contains(e)) L.append(e);
    if ((copyT -= dt) < 0) { copyT = .14; const Q = [...L.children].filter(e => !e.hidden).map(e => e.cloneNode(true)); R.replaceChildren(...Q); const a = L.querySelector('#board main, #set form'), b = R.querySelector('#board main, #set form'); if (a && b) b.scrollTop = a.scrollTop; } else for (const q of ['#srv .sm', '#srv .sw', '#srv .sd', '#srv .sq', '#board>div', '#set>div', '#start .paper', '#vfin>div']) { const a = L.querySelector(q), b = R.querySelector(q); if (a && b) { b.style.cssText = a.style.cssText; b.hidden = a.hidden; } } };
  /* the dot in the middle is the cursor. A window of the game hangs in front of the player: the head moves over it, and what lies under the dot is pressed */
  const dot = document.createElement('div'); dot.id = 'xdot'; dot.hidden = true; document.body.append(dot); const SHEETS = '#board>*,#set>*,#start .paper,#srv .sq,#vfin>div'; let H0 = null, hot = null, sheets = [], uT = 0;
  const under = () => { const w = X.width(), half = X.stereo() && SET.xr3d == 2, x = (half ? innerWidth : w) / (half ? 4 : 2); return document.elementFromPoint(x, innerHeight / 2); }, press1 = '#board button,#set button,#start button,#srv .sq button,#vfin button,input,a,select,label';
  X.press = () => { if (!X.hang) return false; const e = under(), b = e?.closest(press1); if (!b) return true; if (b.type == 'range') { const q = b.getBoundingClientRect(), k = Math.max(0, Math.min(1, ((X.stereo() ? innerWidth / 4 : innerWidth / 2) - q.left) / q.width)); b.value = +b.min + k * (b.max - b.min); b.dispatchEvent(new Event('input', { bubbles: true })); } else b.click(); return true; };
  const ui = now => { requestAnimationFrame(ui); const dt = Math.min(.1, (now - uT) / 1000); uT = now; const live = SET.xr && SET.xrDot && SET.xrMode != 'screen'; if (live && now - (X.t || 0) > 60) X.frame(performance.now()); const Q = live && head.live && !calib.on ? [...document.querySelectorAll(SHEETS)].filter(e => !e.closest('#eyeR') && e.offsetParent !== null || e.matches('.sq:not([hidden])') && !e.closest('#eyeR') && !document.querySelector('#srv')?.hidden).filter(e => e.offsetWidth) : [], on = Q.length > 0;
    if (on != X.hang) { X.hang = on; dot.hidden = !on; document.body.classList.toggle('xhang', on); if (on) H0 = { y: head.sy, p: head.sp }; } for (const e of sheets) if (!Q.includes(e)) e.style.translate = ''; sheets = Q; if (!on) { hot?.classList.remove('xhot'); hot = null; return; }
    const half = X.stereo() && SET.xr3d == 2, k = innerHeight / 2 / Math.tan(SET.xrFov * Math.PI / 360) * (SET.xrGain || 1), W = (half ? innerWidth : X.width()) / 2, lim = (v, m) => Math.max(-m, Math.min(m, v)); /* it cannot be lost: at the rim it goes along with the head */ let dx = -(head.sy - H0.y) * k, dy = (head.sp - H0.p) * k; const mx = W * .98, my = innerHeight * .49; if (Math.abs(dx) > mx) { H0.y += (dx - lim(dx, mx)) / k; dx = lim(dx, mx); } if (Math.abs(dy) > my) { H0.p -= (dy - lim(dy, my)) / k; dy = lim(dy, my); } for (const e of Q) e.style.translate = `${dx.toFixed(1)}px ${dy.toFixed(1)}px`;
    const e = under(), b = e?.closest(press1) || null; if (b != hot) { hot?.classList.remove('xhot'); hot = b; b?.classList.add('xhot'); } /* near the upper or lower rim of a long page it scrolls */ let m = e; while (m && m != document.body && !(m.scrollHeight > m.clientHeight + 4 && /auto|scroll/.test(getComputedStyle(m).overflowY))) m = m.parentElement; if (m && m != document.body) { const q = m.getBoundingClientRect(), y = (innerHeight / 2 - q.top) / q.height; if (y > .86) m.scrollTop += (y - .86) * 7000 * dt; if (y < .12) m.scrollTop -= (.12 - y) * 7000 * dt; } };
  requestAnimationFrame(ui); for (const t of ['pointerdown', 'mousedown', 'pointerup', 'mouseup', 'click']) addEventListener(t, e => { if (!X.hang || !e.isTrusted || e.pointerType == 'touch') return; e.preventDefault(); e.stopImmediatePropagation(); if (t == 'click' && e.button == 0) X.press(); }, true);
  X.eyes = () => { const s = .063 * SET.xrDepth, d = SET.xrDist; return [-1, 1].map(k => ({ e: k * s / 2, d })); };
  // the glasses' own screen, if the browser may see it
  X.full = async () => { try { const D = await window.getScreenDetails?.(), s = D?.screens.find(q => /xreal|nreal|air|one/i.test(q.label)) || D?.screens.find(q => !q.isPrimary && !q.isInternal) || D?.screens.find(q => q != D.currentScreen); if (s) return await document.documentElement.requestFullscreen({ screen: s }); } catch { } full(true); };
  X.status = () => !SET.xr ? 'Off' : head.bridge == 'blocked' ? 'The browser does not allow the connection to this computer. Allow it when it asks, or in the site settings.' : !head.open ? 'Looking for the bridge on this computer. Is “Start XREAL VR.bat” running?' : head.rate < 50 ? 'The bridge runs' + (head.bridge && head.bridge != 'running' ? ': ' + head.bridge : ', and waits for the glasses') : `The glasses are connected, ${head.rate} readings a second, ${head.cal.guess ? 'not calibrated yet' : 'calibrated'}`;
  X.set = () => { if (SET.xr) connect(); else { disconnect(); P.was = false; P.last = null; } }; X.key = e => { if (calib.on && e.code == 'Escape') { calib.cancel('Stopped'); return true; } if (!SET.xr || e.repeat) return false; if (X.hang && /^(KeyE|Enter|Space)$/.test(e.code)) { e.preventDefault(); return X.press(); } if (e.code == 'KeyY') { if (head.open) level(); return true; } if (e.code == 'KeyU') { const K = Object.keys(MODES); SET.xrMode = K[(K.indexOf(SET.xrMode) + 1) % 3]; keepSet(); X.mode(); note(MODES[SET.xrMode]); return true; } if (e.code == 'KeyR') { if (e.shiftKey) calib.start(); else if (head.open) recenter(); return true; } if (e.code == 'KeyL') { SET.xr3d = SET.xr3d ? 0 : X.was3 || (innerWidth / innerHeight > 2.6 ? 1 : 2); if (SET.xr3d) X.was3 = SET.xr3d; keepSet(); note(SET.xr3d ? '3D on' : '3D off'); return true; } return false; };
  X.mode = () => { P.last = null; P.off = 0; head.yawPrev = null; }; X.sample = headSample; X.set(); return X;
}
