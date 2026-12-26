// worker.js: whose voice is it, away from the page so that nothing stutters. The model runs here, on the phone; no sound leaves it.
import * as ort from './ort.wasm.bundle.min.mjs';
import { createHear, resampler } from './hear.js?1';
const say = (o) => postMessage(o); let H = null, rs = null, rate = 0;
async function file(name) {   // kept on the phone after the first time
  const u = new URL(name, import.meta.url).href; try { const c = await caches.open('glovia-vox-1'), hit = await c.match(u); if (hit) return hit.arrayBuffer(); const r = await fetch(u); if (!r.ok) throw Error(name + ' ' + r.status); await c.put(u, r.clone()).catch(() => {}); return r.arrayBuffer(); } catch (e) { const r = await fetch(u); if (!r.ok) throw e; return r.arrayBuffer(); }
}
onmessage = async ({ data: m }) => {
  if (m.t == 'open') try {
    ort.env.wasm.numThreads = 1; ort.env.wasm.wasmBinary = await file('ort-wasm-simd-threaded.wasm'); const s = await ort.InferenceSession.create(new Uint8Array(await file('voice.onnx')), { executionProviders: ['wasm'], enableCpuMemArena: false, enableMemPattern: false });
    const embed = async ({ data, T }) => { const r = await s.run({ [s.inputNames[0]]: new ort.Tensor('float32', data, [1, T, 80]) }); return r[s.outputNames[0]].data; };
    H = createHear({ embed, tell: say, save: m.save, keep: P => say({ t: 'keep', P }) }); H.listen(!!m.on); say({ t: 'ready', ...H.state() });
  } catch (e) { say({ t: 'fail', e: String(e?.message || e) }); }
  else if (!H) return; else if (m.t == 'pcm') { if (m.rate != rate) rs = resampler(rate = m.rate); H.push(rate == 16000 ? m.x : rs(m.x)); } else if (m.t == 'on') H.listen(m.on); else if (m.t == 'mine') say({ t: 'mine', ok: H.mine() }); else if (m.t == 'forget') H.forget();
};
