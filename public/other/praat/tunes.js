// tunes.js: old Ukrainian tunes that the secretary hums. [note, length, note, length ...]; 60 = middle C, 0 = rest, length in beats.
// kozak: Pratsch's collection, in Grove's Dictionary of Music (1889). kin, zhentsi, bandura: folk songs, notes on uk.wikisource.org. shchedryk: the old carol of four notes
const T = {
  kozak: [118, [69,1,69,1,69,1,69,1, 69,1,72,1,71,1,69,1, 68,1,68,1,68,1,68,1, 68,1,71,1,69,1,68,1, 69,1,69,1,69,1,69,1, 69,1,72,1,71,1,69,1, 68,1,76,1,64,1,68,1, 69,3]],
  kin: [168, [61,1,66,1,68,1,69,2,68,1,66,2.4, 61,1,66,1,68,1,69,2,68,1,66,2.6, 66,1,71,1,71,1,71,2,69,1,68,1, 66,.5,68,.5,69,1,69,1,69,2,68,1,66,1, 61,1,66,1,68,1,69,2,68,1.2,66,4]],
  zhentsi: [100, [77,1,72,1, 73,.5,72,.5,70,.5,68,.5, 67,.5,65,.5,68,.5,67,.5, 65,1.5,0,.5, 77,1,72,.5,75,.5,73,.5,72,.5,70,.5,68,.5, 67,.5,65,.5,72,1, 65,2,
    68,.5,68,.5,68,.5,70,.5, 68,1.5,63,.5, 68,.5,70,.5,72,.5,73,.5, 75,1,77,.5,73,.5, 72,.5,71,.5,68,.5,67,.5, 65,3]],     // one tone lower than in the book
  bandura: [132, [62,2,62,1, 62,1,66,1,69,1, 67,2,69,1, 70,1,69,1,67,1, 69,2,72,1, 70,2,69,1, 67,4,0,1, 75,2,77,1, 79,1,77,1,75,1, 74,3, 74,1,72,1,70,1, 69,2,72,1, 70,2,69,1, 67,5]],
  shchedryk: [150, [...Array(7)].flatMap(() => [70,1,69,.5,70,.5,67,1]).concat([70,1.1,69,.6,70,.7,67,3.5])],
};
/** hums a tune, as a sound file: a soft closed mouth, a little lazy, sliding from note to note */
export async function hum(id) {
  const t = T[id], AC = window.OfflineAudioContext || window.webkitOfflineAudioContext; if (!t || !AC) return "";
  const beat = 60 / t[0], n = t[1], rate = 24000; let long = .5; for (let i = 1; i < n.length; i += 2) long += n[i] * beat;
  const c = new AC(1, Math.ceil(long * rate), rate), o = c.createOscillator(), o2 = c.createOscillator(), g = c.createGain(), mix = c.createGain(), half = c.createGain(), vib = c.createOscillator(), depth = c.createGain();
  o.setPeriodicWave(c.createPeriodicWave(new Float32Array(9), new Float32Array([0, 1, .62, .34, .2, .16, .1, .07, .04]))); o2.type = "sine"; half.gain.value = .25;
  const f = (type, hz, q, gain = 0) => { const b = c.createBiquadFilter(); b.type = type; b.frequency.value = hz; b.Q.value = q; b.gain.value = gain; return b; };
  const low = f("lowpass", 1100, .5), nose = f("peaking", 280, 1.1, 9), hollow = f("peaking", 760, 2, -9), ring = f("peaking", 1050, 2, 4);
  o.connect(mix); o2.connect(half).connect(mix); mix.connect(nose).connect(hollow).connect(ring).connect(low).connect(g).connect(c.destination);
  vib.frequency.value = 5.1; vib.connect(depth); depth.connect(o.detune); depth.connect(o2.detune); depth.gain.value = 0; g.gain.value = 0;
  let at = .08, was = 0;
  for (let i = 0; i < n.length; i += 2) {
    const d = n[i + 1] * beat, hz = 440 * 2 ** ((n[i] - 69) / 12); if (!n[i]) { was = 0; at += d; continue; }
    for (const x of [o, o2]) { if (!was) { x.frequency.setValueAtTime(hz * .955, at); x.frequency.setTargetAtTime(hz, at, .05); } else x.frequency.setTargetAtTime(hz, at - .02, .028); }
    g.gain.setTargetAtTime(.34, at, was ? .04 : .06); depth.gain.setTargetAtTime(0, at, .03); if (d > .5) depth.gain.setTargetAtTime(20, at + .25, .15);
    g.gain.setTargetAtTime(was === n[i] || n[i] === n[i + 2] ? .10 : .22, at + d - .09, .025); if (!n[i + 2]) g.gain.setTargetAtTime(0, at + d - .22, .09);   // small "m" between the notes
    was = n[i]; at += d;
  }
  for (const x of [o, o2, vib]) x.start(); const a = (await c.startRendering()).getChannelData(0), w = new DataView(new ArrayBuffer(44 + a.length * 2)), s = (p, v) => [...v].forEach((k, i) => w.setUint8(p + i, k.charCodeAt(0)));
  let top = .01; for (const v of a) top = Math.max(top, Math.abs(v)); s(0, "RIFF"); w.setUint32(4, 36 + a.length * 2, true); s(8, "WAVEfmt "); w.setUint32(16, 16, true); w.setUint16(20, 1, true); w.setUint16(22, 1, true); w.setUint32(24, rate, true); w.setUint32(28, rate * 2, true); w.setUint16(32, 2, true); w.setUint16(34, 16, true); s(36, "data"); w.setUint32(40, a.length * 2, true);
  for (let i = 0; i < a.length; i++) w.setInt16(44 + i * 2, a[i] / top * 20000, true);
  return URL.createObjectURL(new Blob([w], { type: "audio/wav" }));
}
