// hours.js: opening hours the way OpenStreetMap writes them ("Mo-Fr 08:00-20:00; Sa 09:00-18:00; Su off"), read for one moment.
// GloHours.at(text, date) -> { open, till | next } in words like "20:00" or "tomorrow at 09:00"; null when the text is too special to be sure
(function (root) {
  const D = ['su', 'mo', 'tu', 'we', 'th', 'fr', 'sa'], NAMES = ['Sunday', 'Monday', 'Tuesday', 'Wednesday', 'Thursday', 'Friday', 'Saturday'], two = n => String(n).padStart(2, '0'), hm = m => `${two((m / 60 | 0) % 24)}:${two(m % 60)}`;
  function week(x) {   // for each day of the week a list of [from, to] in minutes
    x = String(x || '').toLowerCase().replace(/\s*([-,;:])\s*/g, '$1').replace(/;$/, '').trim(); if (!x) return null; const W = Array.from({ length: 7 }, () => []); if (/^24\/7$/.test(x)) return W.map(() => [[0, 1440]]);
    for (let r of x.replace(/(\d\d:\d\d|off|closed),(?=[a-z])/g, '$1;').split(';')) {
      r = r.trim(); if (!r || /^(ph|sh)\b/.test(r) && !/^ph,(mo|tu|we|th|fr|sa|su)/.test(r)) continue; r = r.replace(/,ph\b|\bph,/g, ''); const m = /^((?:(?:mo|tu|we|th|fr|sa|su)(?:-(?:mo|tu|we|th|fr|sa|su))?,?)+)?\s*(.*)$/.exec(r), days = new Set(), t = m[2].trim();
      if (m[1]) for (const p of m[1].split(',').filter(Boolean)) { const [a, b] = p.split('-').map(q => D.indexOf(q)); for (let i = a, n = 0; n < 7; i = (i + 1) % 7, n++) { days.add(i); if (i == (b ?? a)) break; } } else for (let i = 0; i < 7; i++) days.add(i);
      let l; if (/^(off|closed)$/.test(t)) l = []; else if (/^(24\/7|00:00-24:00)$/.test(t)) l = [[0, 1440]]; else { l = []; for (const p of t.split(',')) { const q = /^(\d\d?):(\d\d)-(\d\d?):(\d\d)$/.exec(p); if (!q) return null; const a = q[1] * 60 + +q[2]; let b = q[3] * 60 + +q[4]; if (b <= a) b += 1440; l.push([a, b]); } }
      for (const d of days) W[d] = l; }
    return W; }
  const at = (x, now = new Date()) => { const W = week(x); if (!W) return null; const d = now.getDay(), m = now.getHours() * 60 + now.getMinutes();
    if (W.every(l => l.some(([a, b]) => a == 0 && b >= 1440))) return { open: true, till: 'day and night' };
    for (const [a, b] of W[d]) if (m >= a && m < b) return { open: true, till: hm(b) }; for (const [a, b] of W[(d + 6) % 7]) if (b > 1440 && m < b - 1440) return { open: true, till: hm(b) };
    for (let i = 0; i < 8; i++) { const q = W[(d + i) % 7].map(z => z[0]).filter(a => i || a > m).sort((a, b) => a - b)[0]; if (q != null) return { open: false, next: `${i == 0 ? 'today' : i == 1 ? 'tomorrow' : 'on ' + NAMES[(d + i) % 7]} at ${hm(q)}` }; } return { open: false }; };
  // days on which many Dutch shops keep other hours
  const holiday = (d = new Date()) => { const k = `${d.getMonth() + 1}-${d.getDate()}`, y = d.getFullYear(), a = y % 19, b = y / 100 | 0, c = y % 100, h = (19 * a + b - (b >> 2) - ((b - ((b + 8) / 25 | 0) + 1) / 3 | 0) + 15) % 30, l = (32 + 2 * (b % 4) + 2 * (c >> 2) - h - c % 4) % 7, q = (a + 11 * h + 22 * l) / 451 | 0, n = h + l - 7 * q + 114, E = new Date(y, (n / 31 | 0) - 1, n % 31 + 1), off = Math.round((new Date(y, d.getMonth(), d.getDate()) - E) / 864e5); return { '1-1': "New Year's Day", '4-27': "King's Day", '12-25': 'Christmas Day', '12-26': 'Second Christmas Day' }[k] || { 0: 'Easter', 1: 'Easter Monday', 39: 'Ascension Day', 49: 'Whit Sunday', 50: 'Whit Monday' }[off] || ''; };
  root.GloHours = { at, week, holiday };
})(typeof globalThis != 'undefined' ? globalThis : this);
