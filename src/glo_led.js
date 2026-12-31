// glo_led.js: Glovia works his LED matrix (31 December 2026, his wish). The panel shows small scripts (src/c3.js, tools/c3-script.md); the ones he kept are in c3_saved. In her app she puts
// one of those on, says what is on, keeps what is on under a name, or makes it dark. New pictures are made in a chat with Claude, never here: only what is already kept can run.
//   GET  /api/glo/led       {ok, mine, on, why, now, kept: [names]}
//   POST /api/glo/led {x}   "on NAME", "off", "now", "list", "keep as NAME", "replace NAME"  ->  {ok, say, now, kept}
// There is one panel and it is the owner's: only with the code of his own Glovia (settings "kast.owner", as in src/kast.js).
const CHAN = "launch", DARK = "wiring(0)\n-- dark\nfunction draw(t) cls() end\n";
const json = (o, status = 200) => new Response(JSON.stringify(o), { status, headers: { "content-type": "application/json", "cache-control": "no-store" } });
const sha = async (s) => [...new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(s)))].map((b) => b.toString(16).padStart(2, "0")).join("");
export const plain = (s) => String(s || "").normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase().replace(/[^a-z0-9]+/g, " ").trim();
const FILL = new Set("the a an my our your de het een mijn jouw onze picture plaatje animatie animation script saved bewaarde look scene weer again".split(" "));
const far = (a, b) => { let p = Array.from({ length: b.length + 1 }, (_, i) => i); for (let i = 1; i <= a.length; i++) { const q = [i]; for (let j = 1; j <= b.length; j++) q[j] = Math.min(p[j] + 1, q[j - 1] + 1, p[j - 1] + (a[i - 1] === b[j - 1] ? 0 : 1)); p = q; } return p[b.length]; };
// what people call them in another language, or in other words
const ALSO = { fire: "vuur", fireplace: "vuur", haard: "vuur", haardvuur: "vuur", sea: "zee", train: "trein", trains: "trein", treinen: "trein", lantern: "lantaarn", lanterns: "lantaarns", "northern lights": "noorderlicht", aurora: "noorderlicht", "lava lamp": "lavalamp", lava: "lavalamp", fish: "aquarium", vissen: "aquarium", with: "met", "status report": "sitrep" };
/** the kept name that is meant: exact, then the same words, then nearly the same. null: none; several that fit as well: {many} */
export function match(names, said) {
  let s = " " + plain(said) + " "; for (const [a, b] of Object.entries(ALSO)) s = s.replaceAll(` ${a} `, ` ${b} `); s = s.trim(); if (!s) return null;
  const w = s.split(" ").filter((x) => !FILL.has(x)), t = w.join(" ") || s, hit = names.find((n) => plain(n) === s) || names.find((n) => plain(n) === t); if (hit) return { name: hit };
  const near = names.filter((n) => far(plain(n), t) <= Math.floor(Math.max(plain(n).length, t.length) / 5)); if (near.length === 1) return { name: near[0] };
  const all = names.filter((n) => { const q = plain(n).split(" "); return w.length && w.every((x) => q.some((y) => far(x, y) <= (x.length > 5 ? 1 : 0))); }); return all.length === 1 ? { name: all[0] } : all.length ? { many: all } : null;
}
/** her words -> what to do */
export function read(x) {
  const t = String(x || "").trim().replace(/^\s*(the\s+|de\s+)?(led[\s-]*)?(matrix|panel|paneel)\b[\s:,.-]*/i, "").replace(/["'.!?]+/g, " ").trim(); let m;
  if ((m = /^(replace|overwrite|vervang)\s+(.+)$/i.exec(t))) return { do: "keep", name: m[2].trim(), over: true };
  if ((m = /^(keep|save|bewaar)\b(?:\s+(?:this|it|deze|dit|hem))?(?:\s+(?:as|als|under|onder))?\s*(.*)$/i.exec(t))) return { do: "keep", name: m[2].trim() };
  if (/^(off|dark|black|uit|donker|zwart|turn off|switch off)$/i.test(t)) return { do: "off" };
  if (!t || /^(now|what|status|wat|nu)\b/i.test(t)) return { do: "now" };
  if (/^(list|which|names|lijst|welke)\b/i.test(t)) return { do: "list" };
  return { do: "on", name: t.replace(/^(put\s+on|turn\s+on|switch\s+on|show|on|zet|toon|aan|play)\s+/i, "").replace(/\s+(on|aan)$/i, "").trim() };
}
const wait = (ms) => new Promise((r) => setTimeout(r, ms));
export async function led(request, env, k, b, take, ms = 1000) {
  const own = await env.DB.prepare("SELECT v FROM settings WHERE k = 'kast.owner'").first(); if (!own || own.v !== await sha(k)) return json({ ok: true, mine: false });
  const now = () => env.DB.prepare("SELECT rev, name, src, state FROM c3_script WHERE chan = ?1").bind(CHAN).first();
  const names = async () => ((await env.DB.prepare("SELECT name FROM c3_saved ORDER BY at DESC").all()).results || []).map((r) => r.name);
  const st = (await env.DB.prepare("SELECT at, data FROM c3_status ORDER BY at DESC LIMIT 12").all()).results.map((r) => ({ at: r.at, ...JSON.parse(r.data) })).find((r) => r.chan === CHAN);
  const why = !st || Date.now() - st.at > 100000 ? "away" : st.app !== "PLAYER" ? "busy" : "", cur = await now(), kept = await names(), nice = (n) => kept.find((q) => plain(q) === plain(n)) || String(n || "").toLowerCase();
  const out = (ok, say, c = cur, l = kept) => json({ ok, mine: true, on: !why, why, now: c ? nice(c.name) : "", kept: l, say });
  if (request.method === "GET") return out(true, "");
  if (request.method !== "POST") return json({ error: "no such thing" }, 405);
  if (!(await take("led", 400, 2000))) return out(false, "That was enough for today.");
  const w = read(String(b.x || "").slice(0, 120));
  if (w.do === "list") return out(true, kept.length ? `Kept for the panel: ${kept.join(", ")}. Name three or four of them, not all.` : "Nothing is kept for the panel yet.");
  if (w.do === "now") return out(!why, why === "away" ? "The panel does not answer now: it is off, or without WiFi." : why ? "The panel runs another app now, not the pictures." : `On the panel now: ${cur ? nice(cur.name) : "nothing"}.`);
  if (w.do === "keep") {
    if (!cur || cur.src === DARK) return out(false, "The panel is dark, so there is nothing to keep.");
    if (cur.state && cur.state !== "OK") return out(false, "What is on the panel now does not run well, so you did not keep it.");
    const n = String(w.name || nice(cur.name)).toLowerCase().replace(/\s+/g, " ").replace(/[^\p{L}\p{N} -]/gu, "").trim().slice(0, 40); if (!n) return out(false, "Ask under which name.");
    const same = await env.DB.prepare("SELECT name, src FROM c3_saved WHERE lower(name) = ?1").bind(n).first();
    if (same && same.src === cur.src) return out(true, `This one is already kept, as "${same.name}".`);
    if (same && !w.over) return out(false, `There is already another picture kept as "${same.name}". You changed nothing. Ask if it may be replaced (then: matrix replace ${same.name}), or for another name.`);
    if (!same && kept.length >= 200) return out(false, "There is no room for more pictures.");
    await env.DB.prepare("INSERT INTO c3_saved (name, src, at) VALUES (?1, ?2, unixepoch()) ON CONFLICT(name) DO UPDATE SET src = excluded.src, at = excluded.at").bind(same ? same.name : n, cur.src).run();
    return out(true, `Kept, as "${same ? same.name : n}".`, cur, await names());
  }
  let name = "dark", src = DARK;
  if (w.do === "on") {
    const m = match(kept, w.name); if (!m) return out(false, `There is no "${w.name}" among the kept pictures: ${kept.slice(0, 14).join(", ")}. New pictures are made in a chat with Claude.`);
    if (m.many) return out(false, `More than one fits: ${m.many.join(", ")}. Ask which one.`); name = m.name;
    src = (await env.DB.prepare("SELECT src FROM c3_saved WHERE name = ?1").bind(name).first()).src; if (!/^\s*wiring\(/.test(src)) src = "wiring(0)\n" + src;
  }
  if (cur && cur.src === src && cur.state === "OK" && !why) return out(true, name === "dark" ? "The panel is dark already." : `"${name}" is on the panel already.`);
  const put = (n, s) => env.DB.prepare("INSERT INTO c3_script (chan, rev, name, src, state) VALUES (?1, unixepoch(), ?2, ?3, NULL) ON CONFLICT(chan) DO UPDATE SET rev = max(rev + 1, unixepoch()), name = excluded.name, src = excluded.src, state = NULL").bind(CHAN, n, s).run();
  await put(name, src); const what = name === "dark" ? "The panel goes dark" : `"${name}" goes on the panel`;
  if (why === "away") return out(false, `The panel does not answer now: it is off, or without WiFi. ${what} as soon as it is back.`, await now());
  if (why) return out(false, `The panel runs another app now. ${what} when it shows pictures again.`, await now());
  let q = null; for (let i = 0; i < 5; i++) { await wait(ms); q = await now(); if (q.state || q.src !== src) break; }     // the board asks every five seconds, and says after two seconds how it went. Her tool waits eight seconds at most
  if (q.state && q.state !== "OK" && q.src === src) { if (cur) await put(cur.name, cur.src); return out(false, "That picture did not run on the panel, so the one from before is back."); }
  return out(true, q.state === "OK" ? (name === "dark" ? "The panel is dark now." : `"${name}" is on the panel now.`) : `${what} within a few seconds.`, q);
}
