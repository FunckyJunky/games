// mc.js: error.blue/other/mc, a page to talk with the MC: Claude with a rapper's voice (an ElevenLabs agent) who runs the band of the CLAUDE
// app on the FM-1 synth. His lines are cut and stretched in the page so that they fall on the beat (tools/mc: flow.js, page.html, build.mjs).
//   GET  /api/mc/conf    -> {agent}
//   GET  /api/mc/kijk    -> what the band does and what he played
//   POST /api/mc/stuur {feel, bpm, cue, ...} -> the same, after the change
// Every call needs header x-mc: his own key, after the # in the link. Secrets: MC_KEY, MC_AGENT, MC_JAM_KEY (the key of the jam, which stays
// here). The jam itself is another worker, fm1-claude, over the service binding JAM. Not linked from anywhere.
const OK = ["band", "feel", "bpm", "key", "drums", "bass", "chords", "drumlevel", "basslevel", "chordlevel", "prog", "bassline", "comp", "var", "cue", "dark", "colour", "busy", "loud", "gedrag", "solo", "scale", "melody", "evolve", "kick", "snare", "clap", "hat", "open", "rim", "shaker", "tom", "ride", "label", "bars", "dense", "met", "ask", "reset"];
const json = (o, status = 200) => new Response(JSON.stringify(o), { status, headers: { "content-type": "application/json", "cache-control": "no-store", "x-robots-tag": "noindex" } });
const hash = async (x) => new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(x)));
const same = async (a, b) => crypto.subtle.timingSafeEqual(await hash(a), await hash(b));

export async function handleMc(request, env, url) {
  const p = url.pathname.replace(/^\/api\/mc\/?/, "");
  if (!env.MC_KEY || !(await same(request.headers.get("x-mc") || "", env.MC_KEY))) return json({ error: "not here" }, 404);
  const jam = async (what, q) => {
    q.set("k", env.MC_JAM_KEY || ""); const r = await env.JAM.fetch("https://error.blue/fm1/claude/" + what + "?" + q);
    if (!r.ok) return json({ error: "jam" }, 502); const o = await r.json(); delete o.can; return json(o);
  };
  if (p === "conf" && request.method === "GET") return json({ agent: env.MC_AGENT });
  if (p === "kijk" && request.method === "GET") return jam("kijk", new URLSearchParams());
  if (p === "stuur" && request.method === "POST") {
    let b; try { const t = await request.text(); if (t.length > 4000) throw 0; b = JSON.parse(t); if (!b || typeof b !== "object") throw 0; } catch (e) { return json({ error: "bad" }, 400); }
    const q = new URLSearchParams(); for (const k of OK) if (b[k] !== undefined && b[k] !== null && b[k] !== "") q.set(k, String(b[k]).slice(0, 160));
    if (![...q].length) return json({ error: "empty" }, 400);
    return jam("stuur", q);
  }
  return json({ error: "not here" }, 404);
}
