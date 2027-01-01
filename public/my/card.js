// card.js: SYNC NOW on error.blue/my: what the error.sync dock does (esp32/DockInstaller/main/sync.c), from the browser, on the FunKey's drive.
// The same rules and the same notes on the card (FunKey/.errorsync/dock.txt), so dock and page can take turns: everything is checked against its
// SHA-256 before it takes the place of anything, nothing is deleted but the old version of an app, and an app taken off the FunKey stays off
// until it is turned on again on the page. Chrome writes to a file of its own first and swaps it in at close(), so nothing half-copied shows.
const hex = (b) => [...new Uint8Array(b)].map((x) => x.toString(16).padStart(2, '0')).join('');
const sha = async (b) => hex(await crypto.subtle.digest('SHA-256', b));
export const newer = (a, b) => { const x = String(a).split(/[^0-9]+/).map(Number), y = String(b).split(/[^0-9]+/).map(Number); for (let i = 0; i < Math.max(x.length, y.length); i++) if ((x[i] || 0) !== (y[i] || 0)) return (x[i] || 0) > (y[i] || 0); return false; };
const folder = (d, p, make) => p.split('/').reduce(async (a, n) => (await a).getDirectoryHandle(n, { create: !!make }), Promise.resolve(d));
const miss = (e) => { if (e.name === 'NotFoundError' || e.name === 'TypeMismatchError') return null; throw e; };
async function file(d, p) { const i = p.lastIndexOf('/'); try { return await (await (i < 0 ? d : await folder(d, p.slice(0, i))).getFileHandle(p.slice(i + 1))).getFile(); } catch (e) { return miss(e); } }
const text = async (d, p) => { const f = await file(d, p); return f ? f.text() : null; };
async function write(d, p, data) { const i = p.lastIndexOf('/'), w = await (await (i < 0 ? d : await folder(d, p.slice(0, i), true)).getFileHandle(p.slice(i + 1), { create: true })).createWritable(); try { await w.write(data); await w.close(); } catch (e) { await w.abort().catch(() => {}); throw e; } }
export { folder, file, text, write, get, sha, miss };
async function get(u, tick) { const r = await fetch(u, { cache: 'no-store' }); if (!r.ok) throw new Error(`error.blue answered ${r.status}`); if (!tick) return r.arrayBuffer(); const rd = r.body.getReader(), L = []; let n = 0; for (;;) { const { done, value } = await rd.read(); if (done) break; L.push(value); n += value.length; tick(n); } return new Blob(L).arrayBuffer(); }

export function notes(t) {
  const o = { rec: [], gone: [], fw: '', again: 0, front: 0 };
  for (const l of String(t || '').split(/\r?\n/)) { const m = /^(app|gone|fw|again|front)=(.*)$/.exec(l); if (!m) continue; if (m[1] === 'app') { const [i, ver, s, rel, size, mt] = m[2].split('|'); if (size) o.rec.push({ id: i, ver, sha: s, rel, size: +size, mt: +mt || 0 }); } else if (m[1] === 'gone') o.gone.push(m[2]); else if (m[1] === 'fw') o.fw = m[2]; else o[m[1]] = +m[2] || 0; }
  return o;
}
export const unnotes = (o) => '# error.sync dock: what it put on this FunKey (do not edit)\n' + o.rec.map((r) => `app=${r.id}|${r.ver}|${r.sha}|${r.rel}|${r.size}|${r.mt}\n`).join('') + o.gone.map((g) => `gone=${g}\n`).join('') + (o.fw ? `fw=${o.fw}\n` : '') + (o.again ? `again=${o.again}\n` : '') + (o.front ? `front=${o.front}\n` : '');

export async function syncCard(card, id, ui) {
  const link = await text(card, 'FunKey/.errorlink/link.txt'), its = link && (/^id=(\w{16})\s*$/m.exec(link) || [])[1];
  if (!its) { let fk = true; try { await folder(card, 'FunKey'); } catch (e) { fk = !!miss(e); } throw new Error(fk ? 'This FunKey has no page yet. Start error.dos HOME on it first: it shows a QR.' : "That doesn't look like a FunKey. Pick its drive itself, not a folder in it."); }
  if (its !== id) throw new Error('This is another FunKey: it has its own page. Open that one with its QR.');
  ui.now('Asking error.blue…'); const cat = JSON.parse(new TextDecoder().decode(await get(`/api/fk/cat/${id}?by=web`))), my = cat.my, P = 'FunKey/.errorsync/dock.txt', N = notes(await text(card, P)), keep = () => write(card, P, unnotes(N)), lines = []; let ok = true;
  // what the FunKey's own screen shows while it is on the cable (tools/myfunkey/usb.h): the same file as the dock writes, always 1024 bytes
  const PR = 'FunKey/.errorsync/progress.txt', seq = (+(/^seq=(\d+)/m.exec(await text(card, PR) || '') || [])[1] || 0) + 1; let pct = 0;
  const tell = (state, title, detail = '') => write(card, PR, `errorsync-progress 1\nseq=${seq}\nstate=${state}\npct=${Math.round(pct)}\nstep=1\nsteps=1\ntitle=${title}\ndetail=${detail.replace(/[^ -~]/g, '')}\nby=web\n`.padEnd(1024, '\n')).catch(() => {});
  await tell('syncing', 'Starting');

  if (my.front && my.frontAt > N.front) { await write(card, 'FunKey/.frontend', my.front + '\n'); N.front = my.frontAt; await keep(); lines.push('Start screen: changed'); }
  if (my.news) {
    ui.now('News and weather…');
    try { const t = new TextDecoder().decode(await get('/api/news/funkey')), h = await text(card, 'News/edition.txt'), num = (x, k) => +((new RegExp(`^${k}=(\\d+)`, 'm').exec(x || '') || [])[1] || 0); if (!/\nunix=/.test(t)) throw new Error('not a paper'); if (!h || num(h, 'unix') < num(t, 'unix') || (num(h, 'unix') === num(t, 'unix') && num(t, 'fetched') - num(h, 'fetched') >= 3600)) await write(card, 'News/edition.txt', t); lines.push("News: today's paper and the weather"); } catch (e) { ok = false; lines.push('News: ' + e.message); }
  }

  // the apps on the card: the top folder and the folders in it
  const opk = []; const look = async (d, rel) => { for await (const [n, h] of d.entries()) if (h.kind === 'file' && !n.startsWith('.') && /\.opk$/i.test(n)) opk.push({ name: n.toLowerCase(), rel: rel + n }); };
  ui.now('Looking at the FunKey…'); await look(card, ''); for await (const [n, h] of card.entries()) if (h.kind === 'directory' && !n.startsWith('.') && n !== 'System Volume Information') await look(h, n + '/');
  const have = new Set(opk.map((o) => o.rel.toLowerCase())), there = (r) => have.has(r.rel.toLowerCase()); let again = N.again, fresh = 0, upd = 0, same = 0, left = 0, bad = 0;
  for (const p of cat.programs) if (p.again > N.again) { N.gone = N.gone.filter((g) => g !== p.id); N.rec = N.rec.filter((r) => r.id !== p.id || there(r)); again = Math.max(again, p.again); } N.again = again;
  const list = cat.programs, total = list.reduce((a, p) => a + p.size, 0) || 1; let done = 0; const note = (p, rel, mt) => { N.rec = N.rec.filter((r) => r.rel.toLowerCase() !== rel.toLowerCase()); N.rec.push({ id: p.id, ver: p.version, sha: p.sha256, rel, size: p.size, mt }); };
  for (const p of list) {
    const mine = opk.filter((o) => o.name === p.id + '.opk'), put = async (rel) => { ui.now(`${p.name}…`); pct = done / total * 90; await tell('syncing', 'Games and apps', p.name); const b = await get('/funkey/' + p.opk, (n) => ui.bar((done + n) / total)); if (b.byteLength !== p.size || (await sha(b)) !== p.sha256) throw new Error('came over wrong'); await write(card, rel, b); note(p, rel, 0); };
    try {
      // the dock knows the apps by name too, and by what it noted
      const moved = N.rec.filter((r) => r.id === p.id && there(r)).map((r) => ({ rel: r.rel })), all = mine.length ? mine : moved; let right = 0;
      for (const o of all) { const f = await file(card, o.rel); if (f && f.size === p.size && (await sha(await f.arrayBuffer())) === p.sha256) { right++; note(p, o.rel, 0); } else if (mine.includes(o)) { await put(o.rel); upd++; } }
      if (right) same++; else if (!all.length) { if (N.gone.includes(p.id) || N.rec.some((r) => r.id === p.id)) { if (!N.gone.includes(p.id)) N.gone.push(p.id); left++; } else { const rel = `${p.folder || 'Applications'}/${p.id}.opk`; await put(rel); have.add(rel.toLowerCase()); fresh++; } }
      await keep();
    } catch (e) { bad++; ok = false; lines.push(`${p.name}: ${e.message}`); if (/^(NoModificationAllowed|QuotaExceeded|NotAllowed|InvalidState)Error$/.test(e.name)) { lines.push('The FunKey is full or went away.'); break; } }
    done += p.size; ui.bar(done / total);
  }
  for (const r of N.rec.filter((q) => !there(q))) if (!N.rec.some((q) => q.id === r.id && there(q)) && !N.gone.includes(r.id)) N.gone.push(r.id); N.rec = N.rec.filter(there); await keep();
  lines.push(`Games and apps: ${fresh} new, ${upd} updated, ${same} already there${left ? `, ${left} you deleted stay off` : ''}${bad ? `, ${bad} failed` : ''}`);

  const fw = my.fw && cat.firmware.find((f) => f.id === 'errordos'), rel = await text(card, 'FunKey/.errordos/release.txt'), val = (k) => (new RegExp(`^${k}="?([^"\\r\\n]*)`, 'm').exec(rel || '') || [])[1] || '';
  if (fw && ok && val('FIRMWARE') && val('MODE').toLowerCase() !== 'opk' && newer(fw.version, val('FIRMWARE')) && N.fw !== fw.version) {
    let waits = false; for await (const n of card.keys()) if (/\.fwu$/i.test(n)) waits = true;
    if (waits) lines.push('error.dos: an update is waiting. EJECT USB installs it.');
    else {
      pct = 92; await tell('syncing', 'error.dos ' + fw.version, 'This takes a few minutes');
      const w = await (await card.getFileHandle(fw.file, { create: true })).createWritable(); let at = 0;
      try { for (const p of fw.parts) { ui.now(`error.dos ${fw.version}… ${Math.round(at / 1048576)} of ${Math.round(fw.size / 1048576)} MB`); const b = await get('/funkey/' + p.path, (n) => ui.bar((at + n) / fw.size)); if (b.byteLength !== p.size || (await sha(b)) !== p.sha256) throw new Error('came over wrong'); await w.write(b); at += p.size; } if (at !== fw.size) throw new Error('not complete'); ui.now('Writing error.dos to the FunKey…'); await w.close(); N.fw = fw.version; await keep(); lines.push(`error.dos ${fw.version} is on it. EJECT USB installs it.`); }
      catch (e) { ok = false; await w.abort().catch(() => {}); await card.removeEntry(fw.file).catch(() => {}); lines.push(`error.dos ${fw.version}: ${e.message}`); }
    }
  }
  pct = ok ? 100 : pct; await tell(ok ? 'done' : 'failed', ok ? 'Synced' : 'Not all'); if (ok) await get(`/api/fk/done/${id}?by=web`).catch(() => {});
  return { ok, lines };
}
