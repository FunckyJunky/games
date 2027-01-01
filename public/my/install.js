// install.js: puts error.dos HOME on a FunKey from the browser (error.blue/my and error.blue/dock/flash). The FunKey is in MOUNT USB; the file goes to the
// top of its drive, and the FunKey itself installs it at EJECT USB. Every part is checked against its SHA-256 before it counts, and the file only gets its
// name when it is whole (Chrome writes next to it first), so a half one can never be installed.
import { folder, text, get, sha, miss } from './card.js';
export const canPick = 'showDirectoryPicker' in window;
export const home = async () => (await (await fetch('/funkey/home.json', { cache: 'no-store' })).json()).firmware[0];
/** what is on the chosen drive: {funkey, own: another error.dos (the maker's own), linked: it has a page already} */
export async function look(card) {
  const has = async (p) => { try { await folder(card, p); return true; } catch (e) { return !!miss(e); } };
  const linked = !!(await text(card, 'FunKey/.errorlink/link.txt')), dos = !!(await text(card, 'FunKey/.errordos/release.txt'));
  return { funkey: linked || dos || (await has('FunKey')) || ((await has('Emulators')) && (await has('Game Boy'))), own: dos && !linked, linked };
}
/** fresh: for a new owner, so it starts with the welcome and a new code */
export async function install(card, { fresh }, ui) {
  const fw = await home(), old = []; for await (const n of card.keys()) if (/\.fwu$/i.test(n)) old.push(n);
  for (const n of old) await card.removeEntry(n);
  if (fresh) for (const n of ['.errorlink', '.errorsync']) await folder(card, 'FunKey').then((d) => d.removeEntry(n, { recursive: true })).catch((e) => miss(e));
  const w = await (await card.getFileHandle(fw.file, { create: true })).createWritable(); let at = 0; const mb = (n) => Math.round(n / 1048576);
  try {
    for (const p of fw.parts) {
      let b; for (let i = 0; ; i++) try { b = await get('/funkey/' + p.path, (n) => { ui.bar((at + n) / fw.size); ui.now(`${mb(at + n)} of ${mb(fw.size)} MB`); }); if (b.byteLength !== p.size || (await sha(b)) !== p.sha256) throw new Error('A part came over wrong.'); break; } catch (e) { if (i > 1) throw e; }
      await w.write(b); at += p.size;
    }
    if (at !== fw.size) throw new Error('It is not complete.'); ui.now('Almost there: writing the last bit. Leave the cable in.'); await w.close();
  } catch (e) { await w.abort().catch(() => {}); await card.removeEntry(fw.file).catch(() => {}); throw new Error(e.name === 'QuotaExceededError' ? `The FunKey is too full. Make ${mb(fw.size)} MB free on it and try again.` : `It stopped: ${e.message} Nothing was changed on the FunKey. Check the cable and the internet, then try again.`); }
  return fw;
}
