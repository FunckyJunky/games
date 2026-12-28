// stem-werk.js: the two small workers of her voice (stem.js), on the thread of the sound itself. "oor" turns the microphone into 16,000 samples a second; "mond" plays her words without gaps
class Oor extends AudioWorkletProcessor {
  constructor() { super(); this.n = 0; this.sum = 0; this.c = 0; this.f = 0; this.buf = new Int16Array(1600); this.i = 0; this.dood = false; this.port.onmessage = () => { this.dood = true; }; }
  process(inp) { if (this.dood) return false; const x = inp[0][0]; if (!x) return true; const k = 16000 / sampleRate;
    for (let j = 0; j < x.length; j++) { this.sum += x[j]; this.c++; this.f += k; if (this.f >= 1) { this.f -= 1; const v = this.sum / this.c; this.sum = this.c = 0; this.buf[this.i++] = Math.max(-1, Math.min(1, v)) * 32767; if (this.i == this.buf.length) { this.port.postMessage(this.buf.buffer, [this.buf.buffer]); this.buf = new Int16Array(1600); this.i = 0; } } } return true; }
}
class Mond extends AudioWorkletProcessor {
  constructor() { super(); this.q = []; this.at = 0; this.rate = 16000; this.on = false; this.g = 1; this.out = 0; this.wait = 0; this.h = [0, 0, 0, 0]; this.fr = 0; this.dood = false;
    this.port.onmessage = e => { const m = e.data; if (m.rate) this.rate = m.rate; if (m.rust && !this.on) this.wait = Math.max(1, Math.round(sampleRate * m.rust)); if (m.pcm) { if (this.out) { this.out = 0; this.q = []; this.at = 0; } this.q.push(new Int16Array(m.pcm)); if (!this.on && !this.wait) this.wait = Math.round(sampleRate * .06); } if (m.stil) this.out = 1; if (m.klaar) this.dood = true; }; }
  next() { while (this.q.length && this.at >= this.q[0].length) { this.q.shift(); this.at = 0; } return this.q.length ? this.q[0][this.at++] / 32768 : null; }
  process(_, outp) { if (this.dood) return false; const y = outp[0][0], k = this.rate / sampleRate, h = this.h;
    for (let j = 0; j < y.length; j++) { if (this.wait > 1) { this.wait--; y[j] = 0; continue; } if (this.wait == 1 && !this.on && !this.q.length) this.wait = 0;
      this.fr += k; while (this.fr >= 1) { this.fr -= 1; const v = this.next(); if (v === null) { if (this.on && !this.leeg) this.leeg = 1; } else { this.leeg = 0; if (!this.on) { this.on = true; this.wait = 0; this.port.postMessage(1); } } h.shift(); h.push(v ?? 0); }
      const t = this.fr, a = h[0], b = h[1], c = h[2], d = h[3]; let v = b + .5 * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
      if (this.out) { this.g -= 1 / (sampleRate * .12); if (this.g <= 0) { this.g = 1; this.out = 0; this.q = []; this.at = 0; h.fill(0); v = 0; this.leeg = 1e9; } else v *= this.g; } y[j] = v; }
    if (this.on && this.leeg && !this.q.length) { this.leeg += y.length; if (this.leeg > sampleRate * .25) { this.on = false; this.leeg = 0; this.wait = 0; this.port.postMessage(0); } } return true; }
}
registerProcessor('oor', Oor); registerProcessor('mond', Mond);
