// index.js: she knows whose voice it is. It listens along with the microphone that her talk has open anyway (it never opens one itself),
// and learns their voice by itself: the voice that talks most on this phone is theirs. The profile stays in this phone.
/** o: {get(), put(P), tell(m)} */
export function createVox(o) {
  let w = null, ready = false, on = false, node = null, ac = null, src = null, st = null; const send = (m, t) => w?.postMessage(m, t || []);
  function open() {
    if (w) return; w = new Worker(new URL('worker.js?1', import.meta.url), { type: 'module' }); w.onerror = e => { e.preventDefault?.(); o.tell({ t: 'fail', e: e.message || 'worker' }); close(); };
    w.onmessage = ({ data: m }) => { if (m.t == 'ready') { ready = true; send({ t: 'on', on }); } if (m.t == 'fail') close(); if (m.t == 'keep') return o.put(m.P); o.tell(m); }; send({ t: 'open', save: o.get(), on });
  }
  function close() { w?.terminate(); w = null; ready = false; }
  const untap = () => { try { src?.disconnect(); node?.disconnect(); } catch {} node?.port && (node.port.onmessage = null); src = node = null; ac?.close().catch(() => {}); ac = null; st = null; };
  async function tap(stream) {
    if (st == stream) return; untap(); st = stream; const a = ac = new AudioContext(); try { await a.audioWorklet.addModule(new URL('tap.js?1', import.meta.url)); if (ac != a) return; src = a.createMediaStreamSource(stream); node = new AudioWorkletNode(a, 'glo-tap', { numberOfOutputs: 1 }); const g = a.createGain(); g.gain.value = 0; src.connect(node).connect(g).connect(a.destination); if (a.state == 'suspended') a.resume().catch(() => {});
      node.port.onmessage = e => { if (ready && on) send({ t: 'pcm', x: e.data, rate: a.sampleRate }, [e.data.buffer]); }; } catch (e) { o.tell({ t: 'fail', e: 'tap ' + (e?.message || e) }); untap(); }
  }
  return { open, close, tap, untap, listen(v) { if (v != on) { on = v; send({ t: 'on', on }); } }, mine: () => send({ t: 'mine' }), forget() { if (w) send({ t: 'forget' }); else { o.put({ me: [], others: [] }); } }, get ready() { return ready; }, get stream() { return st; } };
}
