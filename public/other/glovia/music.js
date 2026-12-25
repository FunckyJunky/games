// music.js: their own music in Glovia. The songs are on error.blue (src/glo_music.js), put there by error.sync on Windows or from this phone.
// She plays them by title, artist or mood (playSong in app.js asks find() first); this file has the queue, the small player and the Music page.
export const MOODS = ['happy', 'calm', 'sad', 'energetic', 'party', 'dreamy', 'focus', 'love', 'dark'];
// what somebody may call a mood, in the languages she speaks
const WORDS = { happy: 'happy cheerful blij vrolijk веселе радісне веселый', calm: 'calm chill relax relaxed quiet soft rustig kalm ontspannen спокійне спокойное', sad: 'sad melancholic verdrietig droevig сумне грустное', energetic: 'energetic energy sport workout running fast energiek hardlopen енергійне', party: 'party dance feest dansen вечірка танці', dreamy: 'dreamy sleep night dromerig slapen мрійливе', focus: 'focus work study concentrate werken concentratie робота', love: 'love romantic liefde romantisch любов романтичне', dark: 'dark heavy donker темне' };
const plain = s => String(s || '').toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '').replace(/[^\p{L}\p{N} ]+/gu, ' ').split(' ').filter(Boolean), mix = a => { a = [...a]; for (let i = a.length - 1; i > 0; i--) { const j = Math.random() * (i + 1) | 0; [a[i], a[j]] = [a[j], a[i]]; } return a; };
const min = s => s > 0 ? `${s / 60 | 0}:${String(Math.round(s) % 60).padStart(2, '0')}` : '', mb = n => n > 1e9 ? (n / 1e9).toFixed(1) + ' GB' : Math.round(n / 1e6) + ' MB';

/** the names inside an MP3 (ID3v2: TIT2, TPE1, TALB), or else from the file's name */
export function namesOf(u8, file) {
  const o = {}, W = { TIT2: 't', TPE1: 'a', TALB: 'al' }; try {
    if (u8[0] == 73 && u8[1] == 68 && u8[2] == 51) { const v = u8[3], syn = i => u8[i] << 21 | u8[i + 1] << 14 | u8[i + 2] << 7 | u8[i + 3], big = i => (u8[i] << 24 | u8[i + 1] << 16 | u8[i + 2] << 8 | u8[i + 3]) >>> 0, end = Math.min(u8.length, 10 + syn(6)); let i = 10;
      while (v >= 3 && i + 10 < end) { const id = String.fromCharCode(...u8.subarray(i, i + 4)), n = v == 4 ? syn(i + 4) : big(i + 4); if (!/^[A-Z0-9]{4}$/.test(id) || !n || i + 10 + n > end) break; if (W[id]) { const e = u8[i + 10], b = u8.subarray(i + 11, i + 10 + n); o[W[id]] = new TextDecoder(e == 1 ? (b[0] == 254 ? 'utf-16be' : 'utf-16le') : e == 2 ? 'utf-16be' : e == 3 ? 'utf-8' : 'windows-1252').decode(b).replace(/^\ufeff/, '').replace(/\0+/g, ' ').trim(); } i += 10 + n; } }
  } catch {}
  let f = file.replace(/\.\w{2,4}$/, '').replace(/_/g, ' ').replace(/^(y2mate|yt1s|ytmp3|savefrom)[\w.]*\s*-+\s*/i, '').replace(/\s*[([][^)\]]*(official|lyric|audio|video|visuali|kbps)[^)\]]*[)\]]|\s*\d{2,3}\s?k(bps)?$/gi, '').trim(); const p = f.split(/ [-–—] /);
  if (!o.t) { o.t = p.length > 1 ? p.slice(1).join(' - ') : f; if (!o.a && p.length > 1) o.a = p[0]; } return { t: o.t || file, a: o.a || '', al: o.al || '' };
}

export function createMusic({ req, bar, page, ico, el, ask, changed }) {
  let S = [], info = { on: false, bytes: 0, max: 0 }, ticket = '', got = 0, wait = null, Q = [], at = -1, seen = '', tone = '', show = 80, up = null, bad = 0;
  const A = new Audio(); A.preload = 'auto'; const now = () => Q[at], src = s => `/api/glo/music/play/${ticket}/${s.id}`;
  /** the list; asked again after a quarter of an hour, or when the ticket for playing gets old */
  async function load(force) { if (!force && Date.now() - got < 15 * 6e4) return S; return wait ||= (async () => { try { const r = await req('music'), j = await r.json(); if (r.ok && j.ok) { S = j.songs || []; info = j; ticket = j.ticket; got = Date.now(); } } catch {} wait = null; return S; })(); }
  const look = () => { const s = now(); bar.hidden = !s; if (s) { bar.querySelector('b').textContent = s.t; bar.querySelector('span').textContent = s.a || 'Your music'; const p = bar.querySelector('.pl'); p.replaceChildren(ico(A.paused ? 'play' : 'pause')); p.setAttribute('aria-label', A.paused ? 'Play' : 'Pause'); } if (!page.hidden) mark(); changed?.(); };
  async function go(i, d = 1) { if (!Q.length) return false; at = (i + Q.length) % Q.length; const s = Q[at]; await load(Date.now() - got > 10 * 36e5); A.src = src(s); look(); if ('mediaSession' in navigator) navigator.mediaSession.metadata = new MediaMetadata({ title: s.t, artist: s.a || '', album: s.al || 'Glovia', artwork: [{ src: 'icon-192.png', sizes: '192x192', type: 'image/png' }] }); try { await A.play(); bad = 0; return true; } catch { look(); return false; } }
  A.onended = () => go(at + 1); A.onplay = A.onpause = look; A.ontimeupdate = () => bar.style.setProperty('--at', (A.duration ? A.currentTime / A.duration * 100 : 0) + '%'); A.onerror = () => { if (now() && ++bad < 4) { got = 0; go(at + (bad > 1 ? 1 : 0)); } };
  A.onloadedmetadata = () => { const s = now(); if (s && !s.d) s.d = Math.round(A.duration); };
  const M = {
    load, get playing() { return !!now() && !A.paused; }, get any() { return S.length; }, get on() { return info.on; }, now,
    play(list, i = 0) { Q = list; return go(i); }, pause() { A.pause(); }, resume() { return now() ? A.play().then(() => true, () => false) : Promise.resolve(false); }, next: () => go(at + 1), prev: () => A.currentTime > 5 ? (A.currentTime = 0, true) : go(at - 1), stop() { Q = []; at = -1; A.pause(); A.removeAttribute('src'); look(); },
    /** what they mean: a title, an artist, a mood, or just music. -> {list, why} or null */
    async find(q, artist) {
      await load(); if (!S.length) return null; const T = plain(q), AR = plain(artist), all = T.join(' '), mood = MOODS.find(m => T.some(w => w == m || WORDS[m].split(' ').includes(w))); 
      if (!T.length || /^((play|some|my|own|any|random|shuffle|mix|mijn|eigen|wat|speel|моя|мою|музика|музику|музыка|something|music|muziek|songs?|liedjes?|anything) ?)+$/.test(all)) { if (!AR.length) return { list: mix(S), why: 'a mix of all their music' }; }
      const score = s => { const t = plain(s.t), a = plain(s.a), has = (l, w) => l.includes(w) || (w.length > 3 && l.some(x => x.startsWith(w) || (x.length > 3 && w.startsWith(x)))); let n = 0; const h = T.filter(w => has(t, w)).length, ha = T.filter(w => has(a, w)).length; if (T.length && h + ha >= T.length * .75) n += (h * 2 + ha) / T.length + (h == T.length && t.length == T.length ? 2 : 0); if (AR.length) n = AR.filter(w => has(a, w)).length >= AR.length * .6 ? n + 1 : T.length ? n * .4 : 0; return n; };
      const hit = S.map(s => [score(s), s]).filter(x => x[0] > .9).sort((x, y) => y[0] - x[0]); if (hit.length) { const first = hit[0][1], by = hit.filter(x => x[0] > hit[0][0] - .6).map(x => x[1]), rest = mix(S.filter(s => s != first && !by.includes(s) && (s.m == first.m))); return { list: [first, ...mix(by.slice(1)), ...rest].slice(0, 200), why: '' }; }
      if (mood && !AR.length) { const l = S.filter(s => s.m == mood); if (l.length) return { list: mix(l), why: mood + ' music' }; } return null;
    },
    async drawPage() { await load(Date.now() - got > 60e3); draw(); }, moodsLeft: () => S.filter(s => !s.m).length
  };
  if ('mediaSession' in navigator) for (const [k, f] of [['play', () => M.resume()], ['pause', () => M.pause()], ['nexttrack', () => M.next()], ['previoustrack', () => M.prev()]]) try { navigator.mediaSession.setActionHandler(k, f); } catch {}
  bar.querySelector('.pl').onclick = () => A.paused ? M.resume() : M.pause(); bar.querySelector('.nx').onclick = M.next; bar.querySelector('.pv').onclick = M.prev; bar.querySelector('.st').onclick = M.stop;

  /* the page */
  const $ = c => page.querySelector(c); const list = () => { const w = plain(seen); return S.filter(s => (!tone || s.m == tone) && (!w.length || w.every(x => plain(`${s.t} ${s.a} ${s.al}`).some(y => y.includes(x))))); };
  const mark = () => { for (const li of page.querySelectorAll('#tunes li[data-id]')) li.classList.toggle('now', li.dataset.id == now()?.id); };
  function draw() {
    const l = list(), some = S.length > 0; $('#mhave').textContent = some ? `${S.length} songs, ${mb(info.bytes)} of ${mb(info.max)}` : ''; $('#mtools').hidden = !some; $('#mnone').hidden = some; $('#moff').hidden = info.on; $('#mup').hidden = !info.on;
    const c = MOODS.filter(m => S.some(s => s.m == m)); $('#mmood').replaceChildren(...['', ...c].map(m => { const q = el('button', '', m || 'All'); q.type = 'button'; q.setAttribute('aria-pressed', m == tone); q.onclick = () => { tone = m; show = 80; draw(); }; return q; }));
    $('#tunes').replaceChildren(...l.slice(0, show).map((s, i) => { const li = el('li'), q = el('button', 'tn'), x = el('button', 'x'); li.dataset.id = s.id; q.append(el('b', '', s.t), el('span', '', [s.a, s.m, min(s.d)].filter(Boolean).join(', '))); q.onclick = () => M.play(l, i); x.append(ico('more')); x.setAttribute('aria-label', 'Change ' + s.t); x.onclick = () => edit(s); li.append(q, x); return li; }));
    if (l.length > show) { const li = el('li'), q = el('button', 'btn quiet', `Show more (${l.length - show})`); q.onclick = () => { show += 200; draw(); }; li.append(q); $('#tunes').append(li); } if (some && !l.length) $('#tunes').append(el('li', 'soft', 'Nothing found.')); mark();
  }
  $('#mfind').oninput = () => { seen = $('#mfind').value; show = 80; draw(); }; $('#mplay').onclick = () => { const l = list(); if (l.length) M.play(l); }; $('#mmix').onclick = () => { const l = list(); if (l.length) M.play(mix(l)); };
  const D = $('#mdlg'); let who = null; $('#mdm').append(...MOODS.map(m => new Option(m[0].toUpperCase() + m.slice(1), m)));
  function edit(s) { who = s; $('#mdt').value = s.t; $('#mda').value = s.a || ''; $('#mdm').value = s.m || 'calm'; D.returnValue = ''; D.showModal(); }
  D.onclose = async () => { const s = who, v = D.returnValue; who = null; if (!s) return; if (v == 'save') { Object.assign(s, { t: $('#mdt').value.trim() || s.t, a: $('#mda').value.trim(), m: $('#mdm').value }); draw(); look(); await req('music', { method: 'POST', body: JSON.stringify({ set: [{ id: s.id, t: s.t, a: s.a, m: s.m }] }) }).catch(() => {}); }
    else if (v == 'drop' && await ask(`Remove "${s.t}"?`, 'It goes away from Glovia and from error.blue. The file on your computer or phone stays.', 'Remove')) { if (now()?.id == s.id) M.stop(); const r = await req('music', { method: 'POST', body: JSON.stringify({ drop: [s.id] }) }).catch(() => null); if (r?.ok) { S = S.filter(x => x.id != s.id); info.bytes -= s.n; Q = Q.filter(x => x.id != s.id); draw(); } } };
  /** from this phone: files picked in Files. One after the other, what is there already is skipped */
  $('#mfiles').onchange = async () => { const F = [...$('#mfiles').files]; $('#mfiles').value = ''; if (!F.length || up) return; up = { n: 0 }; const st = $('#mst'), no = []; let done = 0; await load(true);
    for (const f of F) { up.n++; st.textContent = `${up.n} of ${F.length}: ${f.name}`; try { if (!/\.mp3$/i.test(f.name)) throw new Error('only MP3 files work from the phone'); if (f.size > 95e6) throw new Error('too big'); const b = await f.arrayBuffer(), id = [...new Uint8Array(await crypto.subtle.digest('SHA-256', b))].map(x => x.toString(16).padStart(2, '0')).join(''); if (S.some(s => s.id == id)) continue; const m = namesOf(new Uint8Array(b, 0, Math.min(b.byteLength, 400000)), f.name), r = await req('music/file?' + new URLSearchParams({ id, ...m, at: f.lastModified || Date.now() }), { method: 'PUT', body: b, raw: true }), j = await r.json(); if (!r.ok) throw new Error(j.error == 'full' ? 'the storage is full' : j.error || 'error.blue did not take it'); done++; } catch (e) { no.push(`${f.name}: ${e.message}`); if (/full|switched on/.test(e.message)) break; } }
    up = null; st.textContent = `${done} new ${done == 1 ? 'song' : 'songs'}.${no.length ? ` ${no.length} did not work: ${no[0]}` : ''}`; if (done) { await load(true); draw(); for (let i = 0; i < 40; i++) { const j = await req('music', { method: 'POST', body: '{"moods":1}' }).then(r => r.json()).catch(() => null); if (!j?.ok || !j.left) break; } await load(true); draw(); } };
  return M;
}
