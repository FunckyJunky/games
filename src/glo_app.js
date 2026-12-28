// glo_app.js: the server side of error.blue/glovia (public/glovia), the main screen and the settings of Glovia on the FunKey S. With the person's own code, through src/glo.js.
//   GET  /api/glo/app              -> {ok, pub: {version, date, at}, hut: {save, at, got, fk, day}, film, replies, work, clip}
//   POST /api/glo/app {opt, klm, bt, nie, wis} -> the same. Changes settings: opt {number: value} (app.c opt/setopt), klm 0..2 (small talk), bt [tempo, height, loudness, what, how often] (stuur.h)
// The settings live in the hut's own save (src/online.js), marked with "wo <seconds since 2000>": of two saves the one with the highest mark has the settings (stand.js), so what he chose
// here is not lost when the FunKey was used after it and before the next sync. The FunKey writes the mark back (state.h), and from then on the newest one counts again.
import { json_ as json, news, readRow } from "./glo.js";
import { hut } from "./online.js";
import { num, table as filmTable } from "./glo_film.js";
import { table as replyTable } from "./glo_reply.js";
import { ahead } from "./glo_bell.js";
import { noteSync, syncLog } from "./glo_sync.js";
import { good } from "../public/error.online/stand.js";
const Y2K = Date.UTC(2000, 0, 1), HI = "éëïöüèáóçêàÉ€íúñ", dec = (s) => String(s || "").replace(/[\x80-\x8f]/g, (c) => HI[c.charCodeAt(0) - 128]);
export const MAX = [7, 4, 8, 4, 6, 5, 3, 2, 2, 2, 3, 2, 0, 2, 2, 11, 11, 11, 11, 11];   // how many values each setting has; 12 is the counter of the opening gags, not a setting
const FIRST = [0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 8, 8, 6, 9, 5];
const line = (t, k) => (new RegExp(`^${k} (.*)$`, "m").exec(t || "") || [])[1];
/** the save with other settings, or null when nothing in the wish is a setting */
export function change(save, b, now = Date.now()) {
  let t = good(save) ? save : "eo1\nlast 0\n", n = 0; const o = (line(t, "opt") || "").split(" ").filter(Boolean).map(Number), O = FIRST.map((v, i) => (Number.isInteger(o[i]) ? o[i] : v));
  for (const [i, v] of Object.entries(b.opt && typeof b.opt === "object" ? b.opt : {})) if (/^\d{1,2}$/.test(i) && Number.isInteger(v) && v >= 0 && v < (MAX[+i] || 0)) { O[+i] = v; n++; }
  const put = (k, v) => { const r = new RegExp(`^${k} .*$`, "m"); t = r.test(t) ? t.replace(r, `${k} ${v}`) : t.replace(/^eo1\n/, `eo1\n${k} ${v}\n`); };
  if (Number.isInteger(b.klm) && b.klm >= 0 && b.klm < 3) { put("klm", `${b.klm} ${(line(t, "klm") || "0 0").split(" ")[1] || 0}`); n++; }
  if (Array.isArray(b.bt) && b.bt.length === 5 && b.bt.every((v, i) => Number.isInteger(v) && v >= 0 && v < [3, 3, 11, 3, 3][i])) { put("bt", `${b.bt.join(" ")} ${(line(t, "bt") || "").split(" ")[5] || 0}`); n++; }   // the sound link (tools/erroroffline/stuur.h)
  for (const k of ["nie", "wis"]) if (Array.isArray(b[k])) { put(k, [0, ...new Set(b[k].filter((v) => Number.isInteger(v) && v > 0 && v < 2 ** 32))].slice(0, 41).join(" ")); n++; }   // songs that stay at home (not on the FunKey) and songs that are thrown away, by the hash of their name (leven.h mhash)
  if (!n) return null; put("opt", O.join(" ")); put("wo", Math.max(Math.floor((now - Y2K) / 1000), (+line(t, "wo") || 0) + 1)); return t;
}
export async function look(env, k, H) {
  const now = Date.now(), today = num(new Date(now + ahead("Europe/Amsterdam")).toISOString().slice(0, 10)), safe = (p, z) => p.catch((e) => { console.log("glo app", String(e && e.message || e).slice(0, 120)); return z; });
  const [day, made, row, F, R] = await Promise.all([safe((async () => { const r = await env.ASSETS.fetch(new Request("https://error.blue/error.online/day.json")); return r.ok ? r.json() : {}; })(), {}), safe(news(env), []), safe(readRow(env, k), {}),
    safe((async () => { await filmTable(env); return env.DB.prepare(`SELECT day, at, x FROM glo_film WHERE k = ?`).bind(k).first(); })(), null), safe((async () => { await replyTable(env); return env.DB.prepare(`SELECT at, x FROM glo_reply WHERE k = ?`).bind(k).first(); })(), null)]);
  const put = made.find((c) => day.version && c.x.startsWith("funkey: erroroffline " + day.version) && !/^[.\d]/.test(c.x.slice(21 + day.version.length))), pub = { version: day.version || "", date: day.date || "", at: Date.parse(day.at || "") || (put && put.t) || 0 };
  const fx = F ? F.x : "", wf = /^wf (\d+) (\d) (.*)$/m.exec(fx), film = wf ? { today: F.day === today && !/^#/.test(fx), at: F.at, title: dec(wf[3]), week: wf[2] === "1", x: [...fx.matchAll(/^ws \d+ (\d+) \d (.*)$/gm)].map((m) => dec(m[2])) } : null;
  const ra = +line(H.save, "ra") || 0, replies = R ? [...R.x.matchAll(/^wr (\d+) /gm)].filter((m) => +m[1] > ra).length : 0;
  const P = ((row.data && row.data.projects) || []).filter((p) => p && !p.del && p.t).sort((a, b) => b.t - a.t), say = (p) => (p ? { name: p.name, x: p.x, t: p.t } : null);
  return { ok: true, pub, hut: { save: H.save || "", at: H.at || 0, got: H.got || 0, fk: H.funkey || 0, day: +(line(H.card, "today") || "").split(" ")[0] || 0 }, film, replies, work: say(P.find((p) => /error\.offline/i.test(p.name) || /glovia.*funkey|funkey.*glovia/i.test(p.name))),
    clip: say(P.find((p) => now - p.t < 3 * 864e5 && (/\b(video|muziek)?clip/i.test(p.name) || /\b(muziek|video)clip\b/i.test(p.x)))), clips: Array.isArray(day.clips) ? day.clips.map(String).slice(0, 20) : null, now };
}
export async function syncs(env, k) { return json({ ok: true, items: await syncLog(env, k, (await readRow(env, k)).data) }); }
export async function app(env, k, method, b, take) {
  let H = await hut(env, k, "", "phone"); if (method === "POST") {
    if (!(await take("app", 400, 4000))) return json({ ok: false, error: "enough" }, 429); const s = change(H.save, b); if (!s) return json({ ok: false, error: "nothing to change" }, 400);
    const at = +line(s, "wo"); H = await hut(env, k, s, "phone"); if (!H.ok || +line(H.save, "wo") < at) return json({ ok: false, error: "busy" }, 503);
    await noteSync(env, k, "app", { set: [...Object.keys(b.opt || {}), ...(b.klm === undefined ? [] : ["klm"]), ...(b.bt ? ["bt"] : []), ...(b.nie || b.wis ? ["media"] : [])] }); }
  return json(await look(env, k, H));
}
