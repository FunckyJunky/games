// tolk.js: online translation for TOLK-CUBE (esp32/TolkCube), the dictionary's "Translate online" for sentences and
// words that aren't in it. Workers AI: Llama 3.3 70B told to translate like a military interpreter; if that fails,
// m2m100 (a plain translation model).
//   GET /api/tolk/tr?q=TEXT&from=nl|uk|en&to=nl|uk|en   -> {text, from, to}   or {error} (400, 502, 503)
// Answers are cached (the same sentence again costs nothing). Nothing is stored.

const SMART = "@cf/meta/llama-3.3-70b-instruct-fp8-fast";
const PLAIN = "@cf/meta/m2m100-1.2b";
const LANGS = { nl: "Dutch", uk: "Ukrainian", en: "English" };
const MAX_CHARS = 500;

function json(data, status = 200, cacheSecs = 0) {
  return new Response(JSON.stringify(data), {
    status,
    headers: {
      "content-type": "application/json; charset=utf-8",
      "cache-control": cacheSecs ? `public, max-age=${cacheSecs}` : "no-store",
      "access-control-allow-origin": "*",
    },
  });
}

function clean(t) {
  t = String(t || "").trim();
  t = t.replace(/^(translation|переклад|vertaling)\s*:\s*/i, "");       // a model that still says what it is
  if (/^".*"$/s.test(t) || /^«.*»$/s.test(t)) t = t.slice(1, -1).trim();
  return t;
}

async function translate(env, q, from, to) {
  try {
    const r = await env.AI.run(SMART, {
      messages: [
        { role: "system", content: `You are a professional ${LANGS[from]}-${LANGS[to]} interpreter working with the military ` +
            `(Dutch instructors, Ukrainian soldiers). Translate the user's text from ${LANGS[from]} to ${LANGS[to]}. ` +
            `Keep the meaning, the tone and correct military terms (Dutch Defensie / Ukrainian ЗСУ usage). ` +
            `Write Ukrainian in Cyrillic. Output only the translation: no notes, no quotes, no explanations.` },
        { role: "user", content: q },
      ],
      max_tokens: 300, temperature: 0.2,
    });
    const t = clean(r && (r.response ?? r.result?.response));
    if (t) return t;
  } catch (e) { /* the plain model then */ }
  const r = await env.AI.run(PLAIN, { text: q, source_lang: from, target_lang: to });
  return clean(r && (r.translated_text ?? r.result?.translated_text));
}

export async function handleTolk(request, env, url, ctx) {
  if (url.pathname !== "/api/tolk/tr") return json({ error: "not found" }, 404);
  const q = (url.searchParams.get("q") || "").trim().slice(0, MAX_CHARS);
  const from = url.searchParams.get("from") || "nl", to = url.searchParams.get("to") || "uk";
  if (!q || !LANGS[from] || !LANGS[to] || from === to) return json({ error: "q, from and to (nl, uk, en) please" }, 400);
  if (!env.AI) return json({ error: "translation is not set up on this site" }, 503);
  const key = new Request(`https://tolk.cache/tr?from=${from}&to=${to}&q=${encodeURIComponent(q.toLowerCase())}`);
  const cache = caches.default;
  const hit = await cache.match(key);
  if (hit) return hit;
  let text = "";
  try { text = await translate(env, q, from, to); } catch (e) { return json({ error: "the translation failed" }, 502); }
  if (!text) return json({ error: "no translation came back" }, 502);
  const res = json({ text, from, to }, 200, 86400 * 30);
  ctx.waitUntil(cache.put(key, res.clone()));
  return res;
}
