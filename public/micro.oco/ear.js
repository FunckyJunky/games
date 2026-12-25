// ear.js: the camera's sound in a page (error.blue/micro.oco and Glovia). A piece = "OCOA", number, loudness, 4000 bytes mu-law, 16 kHz.
window.OcoEar = {
  is(buf) { return buf instanceof ArrayBuffer && buf.byteLength > 8 && new DataView(buf).getUint32(0) === 0x4f434f41; },
  level(buf) { return new DataView(buf).getUint16(6, true); },
  pcm(buf) {                                       // -1..1
    const b = new Uint8Array(buf, 8), o = new Float32Array(b.length);
    for (let i = 0; i < b.length; i++) { const u = ~b[i] & 255, v = (((u & 15) << 3) + 132 << (u >> 4 & 7)) - 132; o[i] = (u & 128 ? -v : v) / 32768; }
    return o;
  },
  wav(parts) {                                     // for /api/stt
    const n = parts.reduce((s, p) => s + p.length, 0), d = new DataView(new ArrayBuffer(44 + n * 2)), t = (o, s) => [...s].forEach((c, i) => d.setUint8(o + i, c.charCodeAt(0)));
    t(0, 'RIFF'); d.setUint32(4, 36 + n * 2, true); t(8, 'WAVEfmt '); d.setUint32(16, 16, true); d.setUint16(20, 1, true); d.setUint16(22, 1, true); d.setUint32(24, 16000, true); d.setUint32(28, 32000, true); d.setUint16(32, 2, true); d.setUint16(34, 16, true); t(36, 'data'); d.setUint32(40, n * 2, true);
    let o = 44; for (const p of parts) for (const v of p) { d.setInt16(o, Math.max(-32768, Math.min(32767, v * 32767)), true); o += 2; } return d.buffer;
  },
  player() {                                       // plays the pieces one after the other, about a third of a second behind
    const ac = new (window.AudioContext || window.webkitAudioContext)(); let at = 0; ac.resume();
    return { add(f) { const b = ac.createBuffer(1, f.length, 16000); b.copyToChannel(f, 0); const s = ac.createBufferSource(); s.buffer = b; s.connect(ac.destination); if (at < ac.currentTime + .02 || at > ac.currentTime + 1.5) at = ac.currentTime + .3; s.start(at); at += b.duration; }, stop() { ac.close(); } };
  },
};
