// glo_funkey.js: what they did with the small Glovia on their FunKey S (error.offline, tools/erroroffline) comes home. The FunKey has no internet:
// it writes on its card, and error.sync on their PC sends that on, after every sync (its glodiary.go), with their private code.
//   POST /api/glo/funkey {ahead, files: [{app, name, at, x}]}   -> {ok, days, news}   ahead: ms their clock is ahead of UTC. at: when the file was last written
// The files are read here, not in error.sync, so a new kind of file needs no new error.sync. Two kinds, both one line for each thing:
//   *.csv         a first line with names. "datum" is the day (2026-12-26), "tijd" (09:05) may be there. Then either "vraag" and "antwoord", or a column for every question
//   glovia.tsv    day [time] TAB question TAB answer, or day [time] TAB something they did. Any FunKey app may write one, in its own folder FunKey/.<app>/
// Every day becomes a few moments in her log (ids fk-<app>-<day>-<n>), so sending the same file again changes nothing, and what they threw away stays away.
// Her journal pages follow by themselves (unwritten() in brain.js).
import { noteSync, pieces } from "./glo_sync.js";
import "../public/other/glovia/brain.js";
import { readRow } from "./glo.js";
import { fromCard } from "./online.js";
import { record } from "./glo_log.js";
import { used } from "../public/error.online/stand.js";
const { merge } = globalThis.Glo, DAY = 864e5, one = (x, n) => String(x ?? "").replace(/[\u0000-\u001f\u007f<>]+/g, " ").replace(/\s+/g, " ").trim().slice(0, n), D_ = /^\d{4}-\d\d-\d\d$/, T_ = /^(\d\d?):(\d\d)/;
const NAME = { erroroffline: "error.offline" }, FROM = { erroronline: "On their phone (error.online)", gloviamini: "On the mini board with the touch screen (GLOVIA.EXE)" };   // error.online: the same hut on the phone, public/error.online

const cells = (l) => { const o = []; let c = "", q = false; for (let i = 0; i < l.length; i++) { const h = l[i]; if (q) { if (h === '"' && l[i + 1] === '"') { c += h; i++; } else if (h === '"') q = false; else c += h; } else if (h === '"' && !c) q = true; else if (h === ",") { o.push(c); c = ""; } else c += h; } return [...o, c]; };
const said = (q, a) => { q = one(q, 160); a = one(a, 160); return !a ? "" : /[?!.:]$/.test(q) ? `${q} ${a}` : `${q}: ${a}`; };
/** a file -> [{d: day, h: time or "", x}] */
export function lines(name, x) {
  const L = String(x || "").replace(/^\ufeff/, "").split(/\r?\n/).filter((l) => l.trim()), o = []; let stand = ""; if (!L.length) return o; for (let i = L.length - 1; i >= 0; i--) if (/^[^\t]*\t#/.test(L[i])) stand ||= (/^[^\t]*\t#stand\t(.+)$/.exec(L.splice(i, 1)[0]) || [])[1] || "";   // "#stand": how the hut stands, for the phone (src/online.js), not for her journal
  if (!L.length && !stand) return o;
  if (stand) { const s = stand.replace(/~/g, "\n"); for (const m of new Set([...s.matchAll(/^use (\d+) /gm)].map((q) => +q[1]))) { const x_ = used(s, m, 0); if (x_) o.push({ d: new Date(Date.UTC(2000, 0, 1) + m * DAY).toISOString().slice(0, 10), h: "", x: `Hoe lang: ${x_}` }); } }
  if (/\.tsv$/i.test(name)) { for (const l of L) { const [w, ...r] = l.split("\t"), [d, h = ""] = String(w).trim().split(/[ T]/); if (D_.test(d) && r.length) o.push({ d, h, x: r.length > 1 && r[1].trim() ? said(r[0], r.slice(1).join(" ")) : one(r[0], 300) }); } return o; }
  const H = cells(L[0]).map((s) => s.trim().toLowerCase()), at = (...n) => H.findIndex((h) => n.includes(h)), d_ = at("datum", "dag", "date"), t_ = at("tijd", "time"), q_ = at("vraag", "question"), a_ = at("antwoord", "answer"); if (d_ < 0) return o;
  // the morning questions of error.offline have short column names
  const ASK = { slaap: "Slaap", droom: "Droom", hoofd: "Het weer in hun hoofd", lampje: "Hoe vol het lampje is (energie)", buiten: "Naar buiten vandaag", zin_in: "Zin in", vraag_van_de_dag: "Antwoord op de vraag van de dag" };
  for (const l of L.slice(1)) {
    let c = cells(l).reduce((r, v) => { if (r.length && /^\s\S/.test(v)) r[r.length - 1] += "," + v; else r.push(v); return r; }, []);   // "nee, binnen": a comma with a space behind it belongs to the answer
    if (c.length > H.length) c = [...c.slice(0, H.length - 1), c.slice(H.length - 1).join(",")]; const d = String(c[d_] || "").trim(), h = t_ < 0 ? "" : String(c[t_] || "").trim(); if (!D_.test(d)) continue;
    if (q_ >= 0 && a_ >= 0) { o.push({ d, h, x: said(c[q_], c[a_]) }); continue; }
    H.forEach((n, i) => { if (i !== d_ && i !== t_ && n && String(c[i] ?? "").trim()) o.push({ d, h, x: said(ASK[n] || n.replace(/_/g, " "), n === "slaap" ? c[i] + " van de 10" : c[i]) }); });
  }
  return o.filter((q) => q.x);
}

/** puts them in her log. -> the days that changed */
export function home(S, files, ahead, now = Date.now(), how = "", fresh = []) {
  const days = new Set(), today = Math.floor((now + ahead) / DAY) * DAY - ahead;
  for (const f of files) {
    const app = one(f.app, 30).toLowerCase().replace(/[^a-z0-9]/g, ""), by = new Map(); if (!app) continue;
    for (const q of lines(String(f.name || ""), String(f.x || "").slice(-60000))) { const s = Date.parse(q.d + "T00:00:00Z") - ahead; if (!(s <= today + 36e5 && s > now - 60 * DAY)) continue; if (!by.has(q.d)) by.set(q.d, { s, h: q.h, L: [] }); const e = by.get(q.d); if (!e.L.includes(q.x)) e.L.push(q.x); }
    for (const [d, e] of by) {
      const P = [""]; for (const x of e.L) { if (P.at(-1).length + x.length > 640) P.push(""); P[P.length - 1] += (P.at(-1) ? "; " : "") + x; }
      const w = T_.exec(e.h), a = Number(f.at) || 0, t = Math.min(now, w ? e.s + (+w[1] * 60 + +w[2]) * 6e4 : a >= e.s && a < e.s + DAY ? a : e.s + DAY / 2);   // no time in the file: when it was written, or else noon
      P.slice(0, 12).forEach((p, i) => {
        const id = `fk-${app}-${d}-${i}`, x = `${FROM[app] || `On their FunKey (${NAME[app] || app})`}, to the small Glovia: ${p}`, k = S.moments.findIndex((m) => m.id === id), old = S.moments[k];
        if (old && (old.del || old.x === x)) return; const m = { id, t: old ? old.t : t + i, x, p: "", fk: 1, at: Math.max(now, (old?.at || 0) + 1), ...(how ? { via: how } : {}) }; { const had = new Set(old ? pieces(old.x) : []); fresh.push(...pieces(x).filter((q) => !had.has(q))); } if (old) S.moments[k] = m; else S.moments.push(m); days.add(d);
      });
    }
  }
  S.moments.sort((x, y) => (x.t || 0) - (y.t || 0)); return [...days].sort();
}

export async function funkey(env, k, b) {
  const files = (Array.isArray(b.files) ? b.files : []).filter((f) => f && typeof f.x === "string").slice(0, 20), ahead = Math.abs(Number(b.ahead)) <= 14 * 36e5 ? Number(b.ahead) : 0;
  const how = b.by === "geluid" ? "geluid" : "kabel", mine = files.some((f) => f.app === "erroroffline"), log = (days, came) => (mine ? noteSync(env, k, how, { days, came }) : null);   // the sound link sends the same file (tools/erroroffline/toon.h)
  await fromCard(env, k, files).catch((e) => console.log("hut card", String(e).slice(0, 100))); let r = await readRow(env, k); if (!r.data) return { s: 404, o: { error: "Glovia does not know this code. Copy it from the app: More, Your private code." } };
  for (let i = 0; i < 5; i++) {
    const S = merge(r.data, null), came = [], days = home(S, files, ahead, Date.now(), mine ? how : "", came); if (!days.length) await log([], []); if (!days.length) return { o: { ok: true, days: [], news: 0 } };
    const w = await env.DB.prepare(`UPDATE glo_user SET at = ?, data = ? WHERE k = ? AND at = ?`).bind(Math.max(Date.now(), r.at + 1), JSON.stringify(S), k, r.at).run(); if (w.meta.changes) { await record(env, k, S).catch((e) => console.log("glo log", String(e).slice(0, 100))); await log(days, came); return { o: { ok: true, days, news: days.length } }; }
    r = await readRow(env, k); if (!r.data) return { s: 404, o: { error: "Her memory was erased in the meantime." } };
  }
  return { s: 503, o: { error: "Her memory was busy. It is sent again later." } };
}
