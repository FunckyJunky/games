// The test version of the self-built phone: one side button, one voice. Claude (src/foon.js) picks the tools, this page is the phone that
// runs them. Calls and messages are only acted out. Contacts, notes and settings stay in this browser.
"use strict";
{
const $ = (i) => document.getElementById(i), B = document.body, wait = (ms) => new Promise((r) => setTimeout(r, ms));
const store = (k, v) => { try { if (v === undefined) return JSON.parse(localStorage.getItem("foon." + k)); localStorage.setItem("foon." + k, JSON.stringify(v)); } catch (e) { return null; } };
const key = (/^#([a-z0-9]{20,})$/.exec(location.hash) || [])[1] || store("sleutel") || ""; if (key) store("sleutel", key);
const T = Object.assign({ volume: 80, helderheid: 100, stil: false, taal: "nl", contacten: [{ naam: "Proefpersoon", nummer: "0600000000" }], notities: [], berichten: [] }, store("telefoon") || {});
T.timers = []; T.gesprek = null;
const keep = () => store("telefoon", { volume: T.volume, helderheid: T.helderheid, stil: T.stil, taal: T.taal, contacten: T.contacten, notities: T.notities, berichten: T.berichten.slice(-20) });
let pas = "", M = [], stand = "rust", beurt = 0, peil = 0, laatst = "";
const zet = (s) => { stand = s; B.className = (s === "rust" ? (M.length ? "praat" : "") : "praat " + s); };

// ---- klok, timers, golf
const twee = (n) => String(n).padStart(2, "0"), duur = (s) => (s >= 3600 ? Math.floor(s / 3600) + ":" + twee(Math.floor(s / 60) % 60) : Math.floor(s / 60)) + ":" + twee(s % 60);
const teken = () => {
  const d = new Date(); $("klok").textContent = twee(d.getHours()) + ":" + twee(d.getMinutes());
  $("dag").textContent = d.toLocaleDateString("nl-NL", { weekday: "long", day: "numeric", month: "long" });
  for (const t of [...T.timers]) if (Date.now() >= t.eind) { T.timers.splice(T.timers.indexOf(t), 1); klaar(t); }
  const L = $("lopend"), rij = [...(T.gesprek ? [["g", "Nagespeeld gesprek met " + T.gesprek.wie, duur(Math.floor((Date.now() - T.gesprek.at) / 1000)), "Hang op"]] : []), ...T.timers.map((t) => ["t" + t.id, t.naam, duur(Math.max(0, Math.ceil((t.eind - Date.now()) / 1000))), "Stop"])], k = rij.map((r) => r[0]).join();
  if (L.dataset.k !== k) { L.dataset.k = k; L.replaceChildren(...rij.map((r) => { const e = document.createElement("div"), a = document.createElement("span"), b = document.createElement("b"), c = document.createElement("button"); a.textContent = r[1]; c.type = "button"; c.textContent = r[3]; c.onclick = () => { if (r[0] === "g") T.gesprek = null; else T.timers = T.timers.filter((t) => "t" + t.id !== r[0]); teken(); }; e.append(a, b, c); return e; })); }
  rij.forEach((r, i) => { L.children[i].children[1].textContent = r[2]; });
};
const klaar = (t) => { gedaan("Timer klaar", t.naam); piep(3); if (stand === "rust") { zet("praat"); toon(t.naam + " is klaar."); zeg(t.naam + " is klaar.").then(() => zet("rust")); } };
{ const c = $("golf"), g = c.getContext("2d"), N = 41, h = new Float32Array(N), stil = matchMedia("(prefers-reduced-motion:reduce)").matches; let t = 0;
  const lus = () => {
    const r = Math.min(3, devicePixelRatio || 1), w = c.clientWidth, hh = c.clientHeight; if (c.width !== Math.round(w * r)) c.width = Math.round(w * r); if (c.height !== Math.round(hh * r)) c.height = Math.round(hh * r);
    g.setTransform(r, 0, 0, r, 0, 0); g.clearRect(0, 0, w, hh); t += .05;
    const st = w / N, b = Math.min(5, st * .5); g.lineCap = "round"; g.lineWidth = b;
    for (let i = 0; i < N; i++) {
      const m = 1 - Math.abs(i - (N - 1) / 2) / (N / 2), ruis = .5 + .5 * Math.sin(i * 1.9 + t * 2.3) * Math.sin(i * .7 - t * 1.7);
      const doel = stand === "luister" ? .05 + peil * m * (.45 + .75 * ruis) : stand === "spreek" ? .1 + m * ruis * .75 : stand === "denk" ? .06 + .3 * Math.max(0, Math.cos((i / N) * 6.28 - t * 2)) ** 6 : .03;
      h[i] += (Math.min(1, doel) - h[i]) * (stil ? 1 : .22);
      const y = Math.max(.5, h[i] * (hh - b) / 2), x = (i + .5) * st; g.strokeStyle = stand === "rust" ? "#3a1d14" : stand === "luister" ? "#f3dccb" : "#d98f6c"; g.beginPath(); g.moveTo(x, hh / 2 - y); g.lineTo(x, hh / 2 + y); g.stroke();
    } requestAnimationFrame(lus); }; lus(); }

// ---- wat er op het scherm staat
const toon = (t) => { const e = $("claude"); e.textContent = t; e.classList.toggle("lang", t.length > 130); $("midden").scrollTop = 0; };
const gedaan = (t, klein) => { const l = document.createElement("li"); l.textContent = t; if (klein) { const s = document.createElement("small"); s.textContent = klein; l.append(s); } $("gedaan").append(l); while ($("gedaan").children.length > 4) $("gedaan").firstChild.remove(); };
const FOUT = { key: "Er is nog geen sleutel voor Claude.", day: "Genoeg voor vandaag. Morgen kan het weer.", credit: "Het tegoed bij Claude is op.", busy: "Claude is even niet bereikbaar. Druk nog eens op de zijknop.", net: "Geen internet. Zonder internet kan ik niet denken." };

// ---- geluid: horen en spreken
let AC = null, mic = null;
const piep = (n = 1, f = 660) => { if (!AC) return; for (let i = 0; i < n; i++) { const o = AC.createOscillator(), v = AC.createGain(), t = AC.currentTime + i * .32; o.frequency.value = f; v.gain.setValueAtTime(.0001, t); v.gain.exponentialRampToValueAtTime(.18 * Math.max(.05, T.volume / 100), t + .02); v.gain.exponentialRampToValueAtTime(.0001, t + .24); o.connect(v).connect(AC.destination); o.start(t); o.stop(t + .26); } };
const sessie = (s) => { try { if (navigator.audioSession) navigator.audioSession.type = s; } catch (e) {} };
const micUit = () => { if (!mic) return; mic.node.onaudioprocess = null; try { mic.bron.disconnect(); mic.node.disconnect(); } catch (e) {} mic.stroom.getTracks().forEach((t) => t.stop()); mic = null; peil = 0; };
const wav = (delen, van) => { const n = delen.reduce((a, d) => a + d.length, 0), in_ = new Float32Array(n); let o = 0; for (const d of delen) { in_.set(d, o); o += d.length; } const q = van / 16000, m = Math.floor(n / q), b = new DataView(new ArrayBuffer(44 + m * 2)), z = (p, s) => [...s].forEach((c, i) => b.setUint8(p + i, c.charCodeAt(0)));
  z(0, "RIFF"); b.setUint32(4, 36 + m * 2, true); z(8, "WAVEfmt "); b.setUint32(16, 16, true); b.setUint16(20, 1, true); b.setUint16(22, 1, true); b.setUint32(24, 16000, true); b.setUint32(28, 32000, true); b.setUint16(32, 2, true); b.setUint16(34, 16, true); z(36, "data"); b.setUint32(40, m * 2, true);
  for (let i = 0; i < m; i++) { const s0 = Math.floor(i * q), s1 = Math.min(n, Math.max(s0 + 1, Math.floor((i + 1) * q))); let s = 0; for (let j = s0; j < s1; j++) s += in_[j]; b.setInt16(44 + i * 2, Math.max(-1, Math.min(1, s / (s1 - s0))) * 32767, true); } return b.buffer; };
// luistert tot je klaar bent met praten: een stilte van bijna een seconde. null = er is niets gezegd
const hoor = async (b) => {
  sessie("play-and-record"); const stroom = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: true, noiseSuppression: true, autoGainControl: true } });
  if (b !== beurt) { stroom.getTracks().forEach((t) => t.stop()); return null; }
  await AC.resume(); const bron = AC.createMediaStreamSource(stroom), node = AC.createScriptProcessor(4096, 1, 1), delen = [], stuk = 4096 / AC.sampleRate; mic = { stroom, bron, node };
  let ruis = .008, praat = 0, stilte = 0, tijd = 0; bron.connect(node); node.connect(AC.destination);
  const goed = await new Promise((af) => { mic.af = af; node.onaudioprocess = (e) => {
    const d = e.inputBuffer.getChannelData(0); let s = 0; for (let i = 0; i < d.length; i += 4) s += d[i] * d[i]; const v = Math.sqrt(s / (d.length / 4)), hard = v > Math.max(.012, ruis * 2.6);
    peil = Math.min(1, v * 9); tijd += stuk; delen.push(new Float32Array(d));
    if (hard) { praat += stuk; stilte = 0; } else { stilte += stuk; if (!praat) ruis = ruis * .9 + v * .1; }
    if (praat < .15 && delen.length > Math.ceil(.6 / stuk)) delen.shift();
    if (praat >= .15 && stilte > .9 || tijd > 25) af(praat >= .15); else if (praat < .15 && tijd > 7) af(false); }; });
  const van = AC.sampleRate; micUit(); if (!goed || b !== beurt) return null;
  const r = await fetch("/api/stt?id=FOON" + (T.taal === "auto" ? "" : "&lang=" + T.taal), { method: "POST", headers: { "content-type": "audio/wav" }, body: wav(delen, van) }); if (!r.ok) throw new Error(r.status === 429 ? "day" : "busy");
  return (await r.json()).text || null;
};
let stemmen = []; const laadStem = () => { stemmen = window.speechSynthesis ? speechSynthesis.getVoices() : []; }; laadStem(); if (window.speechSynthesis) speechSynthesis.addEventListener?.("voiceschanged", laadStem);
const taalVan = (t) => /[іїєґ]/i.test(t) ? "uk" : /[а-я]/i.test(t) ? "ru" : /\b(the|you|is|your|and|what|it's|i'm)\b/i.test(t) && !/\b(de|het|een|je|ik|niet|van)\b/i.test(t) ? "en" : "nl";
const zeg = (t) => new Promise((af) => {
  if (T.stil || !window.speechSynthesis || !t) return af(); sessie("playback"); speechSynthesis.cancel();
  const u = new SpeechSynthesisUtterance(t), l = taalVan(t), V = stemmen.filter((v) => v.lang.toLowerCase().startsWith(l)); u.lang = { nl: "nl-NL", en: "en-GB", uk: "uk-UA", ru: "ru-RU" }[l]; u.voice = V.find((v) => /premium|enhanced|verbeterd/i.test(v.name + v.voiceURI)) || V.find((v) => v.lang.replace("_", "-") === u.lang) || V[0] || null; u.volume = T.volume / 100; u.rate = 1.05;
  const k = setTimeout(af, 4000 + t.length * 110), eind = () => { clearTimeout(k); af(); }; u.onend = eind; u.onerror = eind; speechSynthesis.speak(u); });

// ---- wat de telefoon kan
const vind = (w) => T.contacten.find((c) => c.naam.toLowerCase() === String(w).toLowerCase()) || T.contacten.find((c) => c.naam.toLowerCase().includes(String(w).toLowerCase()));
const NOOD = "Kan niet: deze testtelefoon kan 112 niet bellen. Zeg meteen dat de gebruiker 112 moet bellen met een echte telefoon.", isNood = (w) => /^\+?(0{0,2}31)?112$|^911$|^999$/.test(String(w).replace(/[^\d+]/g, "") || "x");
const foto = async (kant) => {
  const s = await navigator.mediaDevices.getUserMedia({ video: { facingMode: kant === "voor" ? "user" : "environment", width: { ideal: 1280 } } }), v = document.createElement("video"); v.muted = true; v.playsInline = true; v.srcObject = s;
  try { await v.play(); await wait(700); const q = Math.min(1, 1000 / Math.max(v.videoWidth, v.videoHeight)), c = document.createElement("canvas"); c.width = Math.round(v.videoWidth * q); c.height = Math.round(v.videoHeight * q); c.getContext("2d").drawImage(v, 0, 0, c.width, c.height); return c.toDataURL("image/jpeg", .78); } finally { s.getTracks().forEach((t) => t.stop()); } };
const KAN = {
  bel({ wie }) { if (isNood(wie)) { gedaan("112 werkt niet op deze testtelefoon", "Bel met een echte telefoon"); return NOOD; } const c = vind(wie); if (!c && !/^[+\d][\d\s-]{2,}$/.test(wie)) return `Er is geen contact met de naam ${wie}. Vraag het nummer.`; T.gesprek = { wie: c ? c.naam : wie, at: Date.now() }; gedaan("Belt " + T.gesprek.wie, "Nagespeeld, er wordt niet echt gebeld"); return "Het nagespeelde gesprek loopt."; },
  ophangen() { if (!T.gesprek) return "Er loopt geen gesprek."; gedaan("Opgehangen", T.gesprek.wie); T.gesprek = null; return "Opgehangen."; },
  bericht({ aan, tekst }) { if (isNood(aan)) return NOOD; const c = vind(aan); if (!c && !/^[+\d][\d\s-]{2,}$/.test(aan)) return `Er is geen contact met de naam ${aan}. Vraag het nummer.`; T.berichten.push({ aan: c ? c.naam : aan, tekst }); gedaan("Bericht aan " + (c ? c.naam : aan), tekst + " (nagespeeld)"); return "Nagespeeld: het bericht staat in de telefoon, er is niets echt verstuurd."; },
  async camera({ kant }) { let d; try { d = await foto(kant); } catch (e) { return "De camera mag of kan niet. Vraag de gebruiker de camera toe te staan."; } $("foto").src = d; $("foto").hidden = false; return [{ type: "image", source: { type: "base64", media_type: "image/jpeg", data: d.split(",")[1] } }]; },
  instelling({ wat, waarde }) { const w = String(waarde).toLowerCase().trim();
    if (wat === "volume" || wat === "helderheid") { const n = parseInt(w, 10); if (!(n >= 0 && n <= 100)) return "Geef een getal van 0 tot 100."; T[wat] = n; $("dim").style.opacity = (100 - Math.max(12, T.helderheid)) / 100; gedaan((wat === "volume" ? "Volume " : "Helderheid ") + n); }
    else if (wat === "stil") { T.stil = w === "aan"; gedaan("Stil staat " + (T.stil ? "aan" : "uit")); }
    else if (wat === "taal") { if (!["nl", "en", "uk", "ru", "auto"].includes(w)) return "Die taal kan niet."; T.taal = w; gedaan("Luistert nu naar " + { nl: "Nederlands", en: "Engels", uk: "Oekraïens", ru: "Russisch", auto: "elke taal" }[w]); } else return "Die instelling is er niet."; return "Gedaan."; },
  timer({ seconden, naam }) { const s = Math.round(seconden); if (!(s > 0 && s <= 86400)) return "Een timer kan van 1 seconde tot 24 uur."; T.timers.push({ id: Date.now() + Math.random(), naam, eind: Date.now() + s * 1000 }); gedaan("Timer van " + duur(s), naam); return "De timer loopt, zolang dit scherm open blijft."; },
  timer_stop({ naam }) { const n = T.timers.length; T.timers = /^alles$/i.test(naam) ? [] : T.timers.filter((t) => !t.naam.toLowerCase().includes(naam.toLowerCase())); if (n === T.timers.length) return "Die timer is er niet."; gedaan("Timer gestopt", naam); return "Gestopt."; },
  notitie({ tekst }) { T.notities.push(tekst); gedaan("Notitie bewaard", tekst); return "Bewaard."; },
  notitie_weg({ nummer }) { const x = T.notities.splice(nummer - 1, 1)[0]; if (!x) return "Die notitie is er niet."; gedaan("Notitie weg", x); return "Verwijderd."; },
  contact({ naam, nummer }) { const c = T.contacten.find((x) => x.naam.toLowerCase() === naam.toLowerCase()); if (c) c.nummer = nummer; else T.contacten.push({ naam, nummer }); gedaan("Contact bewaard", naam); return "Bewaard."; },
};
const toestand = () => ({ nu: new Date().toLocaleString("nl-NL", { dateStyle: "full", timeStyle: "short" }), volume: T.volume, helderheid: T.helderheid, stil: T.stil, luistert_naar: T.taal, contacten: T.contacten.map((c) => c.naam), notities: T.notities.map((t, i) => i + 1 + ". " + t), timers: T.timers.map((t) => t.naam + ", nog " + duur(Math.max(0, Math.round((t.eind - Date.now()) / 1000)))), gesprek: T.gesprek?.wie || null, laatste_berichten: T.berichten.slice(-5) });

// ---- een beurt: vraag, hulpmiddelen, antwoord
const vraag = async () => { let r; try { r = await fetch("/api/foon/ask", { method: "POST", headers: { "content-type": "application/json", "x-foon": pas }, body: JSON.stringify({ messages: M, state: toestand() }) }); } catch (e) { throw new Error("net"); } const d = await r.json().catch(() => ({})); if (!r.ok) throw new Error(d.error || "busy"); return d; };
const kort = () => { // oude beurten weg, altijd vanaf iets dat jij zei; van oude foto's blijft alleen dat er een was
  while (M.length > 30) { M.shift(); while (M.length && !(M[0].role === "user" && M[0].content[0].type === "text")) M.shift(); }
  let beeld = 0; for (let i = M.length - 1; i >= 0; i--) for (const c of M[i].content) if (c.type === "tool_result" && Array.isArray(c.content) && beeld++) c.content = "(oudere foto, niet meer te zien)"; };
const antwoord = async (t, b) => {
  zet("denk"); $("jij").textContent = t; toon(""); $("gedaan").replaceChildren(); $("foto").hidden = true; kort(); const van = M.length; M.push({ role: "user", content: [{ type: "text", text: t }] });
  try {
    for (let i = 0; i < 6; i++) {
      const d = await vraag(); if (b !== beurt) { M.length = van; return null; }
      M.push({ role: "assistant", content: d.content }); const tekst = d.content.filter((c) => c.type === "text").map((c) => c.text).join(" ").trim(), W = d.content.filter((c) => c.type === "tool_use"); if (tekst) toon(tekst);
      if (!W.length) return tekst || "Dat lukte niet. Zeg het nog eens.";
      const uit = []; for (const w of W) { let x; try { x = KAN[w.name] ? await KAN[w.name](w.input || {}) : "Dat hulpmiddel is er niet."; } catch (e) { x = "Dat ging mis."; } uit.push({ type: "tool_result", tool_use_id: w.id, content: x }); }
      keep(); teken(); M.push({ role: "user", content: uit }); if (b !== beurt) { M.length = van; return null; }
    }
    M.length = van; return "Dat werd te ingewikkeld. Probeer het in kleinere stukjes.";
  } catch (e) { M.length = van; throw e; } };
const gesprek = async (eerste) => { // blijft luisteren na elk antwoord, tot je niets meer zegt
  const b = ++beurt; micUit(); if (window.speechSynthesis) speechSynthesis.cancel(); let t = eerste, stem = !eerste;
  try {
    for (;;) {
      if (!t) { zet("luister"); $("jij").textContent = ""; toon("Ik luister."); $("gedaan").replaceChildren(); $("foto").hidden = true; piep(1, 880); t = await hoor(b); if (b !== beurt) return; if (!t) { toon(laatst || "Druk op de zijknop."); break; } }
      const a = await antwoord(t, b); if (b !== beurt || a === null) return; t = null; laatst = a; toon(a); zet("spreek"); await zeg(a); if (b !== beurt) return; if (!stem) break;
    }
  } catch (e) { if (b !== beurt) return; micUit(); toon(e.name === "NotAllowedError" ? "De microfoon staat uit. Sta hem toe, of typ hieronder." : FOUT[e.message] || FOUT.busy); }
  zet("rust"); };
const stop = () => { beurt++; if (mic) mic.af(false); micUit(); if (window.speechSynthesis) speechSynthesis.cancel(); zet("rust"); };
$("knop").addEventListener("click", () => { if (stand === "luister" || stand === "denk") stop(); else gesprek(); });
$("typ").addEventListener("submit", (e) => { e.preventDefault(); const t = $("tekst").value.trim(); if (!t) return; $("tekst").value = ""; $("tekst").blur(); gesprek(t); });
document.addEventListener("visibilitychange", () => { if (document.hidden && (stand === "luister" || stand === "spreek")) stop(); });

// ---- aanzetten
const start = (kop, L, knop, doe) => { const D = $("startin"); D.replaceChildren(); const h = document.createElement("h1"); h.textContent = kop; D.append(h); for (const [t, k] of L) { const p = document.createElement("p"); p.textContent = t; if (k) p.className = k; D.append(p); } if (knop) { const b = document.createElement("button"); b.type = "button"; b.textContent = knop; b.onclick = doe; D.append(b); } };
(async () => {
  $("dim").style.opacity = (100 - Math.max(12, T.helderheid)) / 100; teken(); setInterval(teken, 500); zet("rust");
  if (!key) return start("Deze link is niet compleet", [["Open de telefoon met de hele link uit de Workshop."]]);
  pas = [...new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode("foon:" + key)))].map((x) => x.toString(16).padStart(2, "0")).join("");
  let d = null; try { const r = await fetch("/api/foon", { headers: { "x-foon": pas } }); d = await r.json(); if (r.status === 404) return start("Deze link klopt niet", [["Open de telefoon met de link uit de Workshop."]]); } catch (e) {}
  start("Druk op de koperen knop aan de rechterkant en praat", [["Vraag bijvoorbeeld een timer, een notitie, of wat ik zie door de camera."], ["Dit is een test. Bellen en berichten worden nagespeeld. Voor 112 heb je een echte telefoon nodig.", "let"], ...(d && !d.key ? [["Er is nog geen sleutel voor Claude. Je kunt rondkijken, maar nog niet praten.", "let"]] : [])], "Zet aan", () => { AC = AC || new (window.AudioContext || window.webkitAudioContext)(); AC.resume(); if (window.speechSynthesis) { const u = new SpeechSynthesisUtterance(" "); u.volume = 0; speechSynthesis.speak(u); } navigator.wakeLock?.request("screen").catch(() => {}); $("start").hidden = true; toon("Druk op de zijknop."); });
})();
}
