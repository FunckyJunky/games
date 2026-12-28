// Funda EYE · Rapport: an honest report on how the sale is going, at the bottom of the page.
// The words, the estimates and the money figures are private. They sit encrypted (AES-GCM) in
// rapport.enc and open only with the key from the owner's own link (#k=...), which is kept on
// this device. Without the key the page shows a locked card and nothing else.
// The live numbers (views, saves, the WOZ of the neighbours) come from the watcher's own API.
const ID = new URLSearchParams(location.search).get("id") || "44666454";
const API = "/api/funda/" + ID;
const host = document.getElementById("rapport");
const KEY = "funda.rk", LOG = "funda.log", TODO = "funda.todo", PREF = "funda.rp";
const $ = (id) => document.getElementById(id);
const esc = (s) => String(s ?? "").replace(/[&<>"]/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]));
const eur = (v) => "€ " + Math.round(v).toLocaleString("nl-NL");
const eur2 = (v) => "€ " + (+v).toLocaleString("nl-NL", { minimumFractionDigits: 2, maximumFractionDigits: 2 });
const keur = (v) => "€ " + Math.round(v / 1000) + "k";
const pct = (v, d = 1) => (v > 0 ? "+" : v < 0 ? "−" : "") + Math.abs(v).toLocaleString("nl-NL", { maximumFractionDigits: d, minimumFractionDigits: d }) + "%";
const nl = (v, d = 0) => (+v).toLocaleString("nl-NL", { maximumFractionDigits: d, minimumFractionDigits: d });
const DAY = 86400000;
const store = { get(k, d) { try { const v = localStorage.getItem(k); return v == null ? d : JSON.parse(v); } catch { return d; } }, set(k, v) { try { localStorage.setItem(k, JSON.stringify(v)); } catch {} } };
const q = (a, p) => { a = [...a].sort((x, y) => x - y); if (!a.length) return NaN; const i = (a.length - 1) * p, f = Math.floor(i); return a[f] + (a[Math.min(f + 1, a.length - 1)] - a[f]) * (i - f); };

let R = null, LIVE = null, BUREN = null;
const S = Object.assign({ price: 0, m2: 122, metric: "m2p", h3: "m2p" }, store.get(PREF, {}));
const saveS = () => store.set(PREF, { m2: S.m2, makelaar: S.makelaar, overig: S.overig });

// ---------- the key ----------
const b64u = (s) => Uint8Array.from(atob(s.replace(/-/g, "+").replace(/_/g, "/").padEnd(Math.ceil(s.length / 4) * 4, "=")), (c) => c.charCodeAt(0));
function takeKeyFromLink() {
  const m = location.hash.match(/(?:^#|&)k=([A-Za-z0-9_-]{43})/);
  if (!m) return;
  try { localStorage.setItem(KEY, m[1]); } catch {}
  history.replaceState(null, "", location.pathname + location.search + "#rapport");
}
async function decrypt(k) {
  const r = await fetch("/other/funda/rapport.enc?v=" + (window.RP_V || 1), { cache: "no-store" });
  if (!r.ok) throw new Error("rapport.enc: HTTP " + r.status);
  const box = await r.json();
  const key = await crypto.subtle.importKey("raw", b64u(k), "AES-GCM", false, ["decrypt"]);
  const pt = await crypto.subtle.decrypt({ name: "AES-GCM", iv: b64u(box.iv) }, key, b64u(box.ct));
  return JSON.parse(new TextDecoder().decode(pt));
}
function locked(msg) {
  host.innerHTML = `<div class="rp-head"><div class="rp-kick">Rapport · privé</div><h2>Hoe gaat de verkoop?</h2></div>
  <div class="rp-lock"><svg viewBox="0 0 24 24" width="28" height="28" aria-hidden="true"><path d="M7 10V7a5 5 0 0 1 10 0v3" fill="none" stroke="currentColor" stroke-width="2"/><rect x="4" y="10" width="16" height="11" rx="2" fill="currentColor"/></svg>
  <div><p>${esc(msg || "Dit rapport is alleen voor de eigenaar. Open het met je eigen link, of plak de sleutel hieronder.")}</p>
  <form id="rpKeyForm" class="rp-keyform"><input id="rpKeyIn" autocomplete="off" spellcheck="false" placeholder="Plak je link of sleutel" aria-label="Sleutel"><button class="btn" type="submit">Open</button></form></div></div>`;
  $("rpKeyForm").onsubmit = (e) => {
    e.preventDefault();
    const v = $("rpKeyIn").value.trim(), m = v.match(/([A-Za-z0-9_-]{43})/);
    if (!m) { $("rpKeyIn").setCustomValidity("Dit lijkt geen sleutel"); $("rpKeyIn").reportValidity(); return; }
    try { localStorage.setItem(KEY, m[1]); } catch {}
    start();
  };
}

// ---------- tooltip ----------
const tip = document.createElement("div");
tip.className = "rp-tip"; tip.hidden = true; document.body.appendChild(tip);
function tipAt(el, x, y) {
  const t = el && el.closest && el.closest("[data-t]");
  if (!t || !host.contains(t)) { tip.hidden = true; return; }
  tip.innerHTML = t.getAttribute("data-t"); tip.hidden = false;
  const w = tip.offsetWidth, h = tip.offsetHeight;
  tip.style.left = Math.max(8, Math.min(innerWidth - w - 8, x - w / 2)) + "px";
  tip.style.top = (y - h - 14 < 8 ? y + 18 : y - h - 14) + "px";
}
host.addEventListener("pointermove", (e) => tipAt(e.target, e.clientX, e.clientY));
host.addEventListener("pointerdown", (e) => tipAt(e.target, e.clientX, e.clientY));
host.addEventListener("pointerleave", () => { tip.hidden = true; });
addEventListener("scroll", () => { tip.hidden = true; }, { passive: true });
const T = (html) => ` data-t="${esc(html)}"`;

// ---------- numbers from the live data ----------
function liveNums() {
  const snaps = (LIVE && LIVE.snaps) || [];
  const pub = LIVE && LIVE.info && LIVE.info.published ? Date.parse(LIVE.info.published) : Date.UTC(2026, 9, 30);
  const last = snaps.at(-1) || [Date.now(), 425000, 450000, 3059, 80];
  const days = Math.floor((Date.now() - pub) / DAY);
  // one value per day: the last reading of each day, then the views added that day
  const byDay = new Map();
  for (const s of snaps) byDay.set(new Date(s[0]).toLocaleDateString("sv-SE", { timeZone: "Europe/Amsterdam" }), s);
  const daysArr = [...byDay.entries()];
  const perDay = [];
  for (let i = 1; i < daysArr.length; i++) perDay.push({ d: daysArr[i][0], v: daysArr[i][1][3] - daysArr[i - 1][1][3], s: daysArr[i][1][4] });
  const first = snaps[0] || last;
  const avg = (a) => a.length ? a.reduce((x, y) => x + y.v, 0) / a.length : NaN;
  return {
    days, pub, price: last[1] || 425000, orig: last[2] || 450000, views: last[3], saves: last[4], perDay, first,
    pre: first[3], preDays: Math.max(1, Math.round((first[0] - pub) / DAY)),
    w1: avg(perDay.slice(0, 7)), wN: avg(perDay.slice(-7)), maxSaves: Math.max(...snaps.map((s) => s[4] || 0), 0),
  };
}
function fill(s, N) {
  return String(s).replace(/\{(\w+)\}/g, (m, k) => ({
    dagen: N.days, w1: Math.round(N.w1), wN: Math.round(N.wN), saves: N.saves, pre: nl(N.pre), preDagen: N.preDays,
  }[k] ?? m));
}
const idx = (ym) => R.index[ym] || R.index[Object.keys(R.index).filter((k) => k <= ym).pop()] || R.index["2026-11"];
const NOW_I = () => R.index[Object.keys(R.index).sort().pop()];
function comps() {
  return R.vergelijk.items.map((c) => {
    const f = NOW_I() / idx(c.tot.slice(0, 7));
    const weeks = Math.max(0.4, (Date.parse(c.tot) - Date.parse(c.van)) / DAY / 7);
    return { ...c, f, m2p: c.ask / c.m2, m2pNow: c.ask / c.m2 * f, weeks, spk: c.views ? c.saves / c.views * 1000 : null };
  });
}
function mine(N) {
  const weeks = N.days / 7;
  return { a: "Jouw huis", me: true, m2: S.m2, plot: (LIVE && LIVE.info && LIVE.info.plot) || 146, label: "B", ask: S.price, m2p: S.price / S.m2, m2pNow: S.price / S.m2, weeks, views: N.views, saves: N.saves, spk: N.views ? N.saves / N.views * 1000 : null, open: true };
}
function estimates(N) {
  const fac = NOW_I() / R.index["2025-01"];
  const self = BUREN && BUREN.self;
  const own = self && self.woz && self.woz.length ? self.woz.filter(Array.isArray).at(-1) : [2025, 367000];
  const out = {};
  out.woz = { mid: own[1] * fac, lo: own[1] * fac, hi: own[1] * fac, n: 1, txt: `WOZ ${eur(own[1])} × ${nl(fac, 3)}` };
  const sa = (self && self.area) || 133;
  const wy = (h) => (h.woz || []).find((r) => Array.isArray(r) && r[0] === own[0]);
  const nb = ((BUREN && BUREN.houses) || []).filter((h) => wy(h) && h.use === "woonfunctie"
    && Math.abs(h.area - sa) <= 15 && Math.abs((h.built || 0) - 1978) <= 2 && /^Rozengaard 1[12]$/.test(h.street || ""))
    .map((h) => wy(h)[1] * fac);
  out.buren = nb.length >= 3 ? { lo: q(nb, 0.25), mid: q(nb, 0.5), hi: q(nb, 0.75), n: nb.length, txt: `${nb.length} huizen van ${sa - 15} tot ${sa + 15} m² aan Rozengaard 11 en 12` } : null;
  const m = comps().map((c) => c.m2pNow);
  out.verkocht = { lo: q(m, 0.25) * 122, mid: q(m, 0.5) * 122, hi: q(m, 0.75) * 122, n: m.length, txt: `${m.length} verkochte huizen, midden ${eur(q(m, 0.5))} per m²` };
  out.markt = { mid: N.price, lo: N.price, hi: N.price, n: 1, txt: `${N.days} dagen zonder koper` };
  return out;
}

// ---------- money ----------
function money() {
  const G = R.geld;
  const inleg = G.inleg.reduce((a, b) => a + b.v, 0);
  const mk = S.makelaar ?? G.makelaar, ov = S.overig ?? G.overig;
  const cost = (p) => p * mk / 100 + ov;
  const net = (p) => p - cost(p);
  const even = (inleg + ov) / (1 - mk / 100);
  return { inleg, mk, ov, cost, net, even, extra: G.extra.per * G.extra.n };
}

// ---------- page ----------
function render() {
  const N = liveNums(); if (!S.price) S.price = N.price;
  const E = estimates(N), M = money();
  const [lo, hi] = R.waarde.conclusie;
  host.innerHTML = `
  <div class="rp-head">
    <div class="rp-kick">Rapport · privé · ${esc(R.datum)}</div>
    <h2>Hoe gaat de verkoop?</h2>
    <p class="rp-lead">${esc(fill(R.oordeel.kop, N))}</p>
  </div>

  <div class="rp-tiles">
    <div class="rp-tile bad"><div class="k">Te koop</div><div class="v">${N.days} dagen</div><div class="d">gemiddeld 31 dagen</div>${meter(N.days / 31 / 3, "rp-m-bad")}</div>
    <div class="rp-tile bad"><div class="k">Bekeken per dag</div><div class="v">${Math.round(N.wN)}</div><div class="d">eind november ${Math.round(N.w1)}</div>${meter(N.wN / Math.max(N.w1, 1), "")}</div>
    <div class="rp-tile good"><div class="k">Bewaard</div><div class="v">${N.saves}×</div><div class="d">meer dan de meeste verkochte buren</div>${meter(N.saves / 100, "rp-m-good")}</div>
    <div class="rp-tile"><div class="k">Waarschijnlijke opbrengst</div><div class="v">€ ${Math.round(lo / 1000)}–${Math.round(hi / 1000)}k</div><div class="d">vraagprijs ${eur(N.price)}</div>${meter((hi - lo) / 100000, "")}</div>
  </div>

  <ol class="rp-points">${R.oordeel.punten.map((p) => `<li>${esc(fill(p, N))}</li>`).join("")}</ol>
  <p class="rp-slot">${esc(R.oordeel.slot)}</p>

  <h3 class="rp-h">1 · Belangstelling</h3>
  <p class="note">${esc(fill(R.belangstelling.tekst, N))}</p>
  <div class="rp-chart" id="rpViews"></div>
  <div class="rp-chart small" id="rpSaves"></div>
  <p class="note">${esc(R.belangstelling.saves)}</p>

  <h3 class="rp-h">2 · Vergeleken met verkochte huizen in de buurt</h3>
  <p class="note">${esc(R.vergelijk.tekst)}</p>
  <div class="rp-ctl">
    <div class="seg small" id="rpMetric" role="group" aria-label="Vergelijk op">
      <button type="button" data-v="m2p">Prijs per m²</button><button type="button" data-v="plot">Tuin (perceel)</button><button type="button" data-v="weeks">Weken te koop</button><button type="button" data-v="spk">Bewaard per 1.000×</button>
    </div>
    <div class="seg small" id="rpM2" role="group" aria-label="Jouw oppervlakte"><button type="button" data-v="122">122 m² (Funda)</button><button type="button" data-v="133">133 m² (BAG)</button></div>
  </div>
  <div class="rp-chart" id="rpComp"></div>
  <p class="rp-les">${esc(R.vergelijk.les)}</p>

  <h3 class="rp-h">3 · De prijsstraat</h3>
  <p class="note">Elk huis uit de vergelijking als papieren huisje. Hoe hoger, hoe duurder per m² (de verschillen zijn uitvergroot). De groene vloer is de tuin. Sleep om te draaien, tik op een huis.</p>
  <div class="rp-ctl"><div class="seg small" id="rpH3" role="group" aria-label="Hoogte"><button type="button" data-v="m2p">Hoogte: prijs per m²</button><button type="button" data-v="ask">Hoogte: vraagprijs</button></div></div>
  <div class="rp-3d" id="rp3d"><div class="rp-3d-msg">De prijsstraat laadt zodra je hier bent…</div></div>
  <div class="rp-3d-info" id="rp3dInfo">Tik op een huis.</div>

  <h3 class="rp-h">4 · Wat is het huis nu waard?</h3>
  <p class="note">${esc(R.waarde.tekst)}</p>
  <div class="rp-chart" id="rpValue"></div>
  <p class="rp-les">${esc(R.waarde.conclusieTekst)}</p>

  <h3 class="rp-h">5 · De markt</h3>
  <p class="note">${esc(R.markt.tekst)}</p>
  <div class="rp-mkt">${R.markt.tegels.map((t) => `<div class="rp-mt"><div class="v">${esc(t.v)}</div><div class="k">${esc(t.k)}</div><div class="d">${esc(fill(t.d, N))}</div><div class="b">${esc(t.b)}</div></div>`).join("")}</div>
  <div class="rp-chart small" id="rpCbs"></div>

  <h3 class="rp-h">6 · Vijf ideeën, en wat ik ervoor bouwde</h3>
  <div class="rp-ideas">${R.ideeen.map((d, i) => `<article class="rp-idea"><div class="n">${i + 1}</div><div><h4>${esc(d.t)}</h4><p><b>Waarom.</b> ${esc(d.waarom)}</p><p><b>Doen.</b> ${esc(d.doen)}</p><button type="button" class="btn rp-go" data-tool="${esc(d.tool)}">${esc(d.knop)} →</button></div></article>`).join("")}</div>

  <section class="rp-tool" id="rpt-prijs"><h4><span class="n">1</span>Prijs-tester</h4>
    <label class="rp-range"><span>Prijs: <b id="rpPv"></b></span><input type="range" id="rpPrice" min="360000" max="460000" step="1000" aria-label="Prijs om te testen"></label>
    <div class="rp-out" id="rpPriceOut"></div>
  </section>

  <section class="rp-tool" id="rpt-log"><h4><span class="n">2</span>Logboek van de makelaar</h4>
    <p class="note">Wat de makelaar vertelt, zet je hier. Het blijft op dit apparaat.</p>
    <form class="rp-logform" id="rpLogForm">
      <input type="date" id="rpLd" aria-label="Datum" required>
      <select id="rpLk" aria-label="Wat"><option value="bez">Bezichtiging</option><option value="tweede">Tweede bezichtiging</option><option value="bod">Bod</option><option value="fb">Wat kijkers zeiden</option></select>
      <input id="rpLb" inputmode="numeric" placeholder="Bedrag (bij een bod)" aria-label="Bedrag">
      <input id="rpLn" placeholder="Notitie" aria-label="Notitie">
      <button class="btn" type="submit">Zet erin</button>
    </form>
    <div class="rp-chart" id="rpFunnel"></div>
    <ul class="rp-loglist" id="rpLogList"></ul>
  </section>

  <section class="rp-tool" id="rpt-m2"><h4><span class="n">3</span>122 of 133 m²</h4>
    <div class="rp-out" id="rpM2Out"></div>
  </section>

  <section class="rp-tool" id="rpt-tekst"><h4><span class="n">4</span>Tekst voor de advertentie</h4>
    <p class="note">Vink aan wat echt nieuw is. Uit je afschriften: werk in ${esc(R.geld.piek)}. Controleer alles voor je het doorstuurt.</p>
    <div class="rp-checks" id="rpChecks"></div>
    <label class="rp-yr">Jaar <input id="rpYr" inputmode="numeric" value="2026" aria-label="Jaar"></label>
    <textarea id="rpText" rows="5" aria-label="Tekst voor de makelaar"></textarea>
    <button class="btn" type="button" id="rpCopy">Kopieer</button>
  </section>

  <section class="rp-tool" id="rpt-bod"><h4><span class="n">5</span>Bod-checker</h4>
    <label class="rp-range"><span>Bod</span><input id="rpBid" inputmode="numeric" placeholder="bijv. 395000" aria-label="Bod in euro"></label>
    <div class="rp-out" id="rpBidOut"></div>
  </section>

  <h3 class="rp-h">7 · Jouw geld</h3>
  <p class="note">${esc(R.geld.intro)}</p>
  <div class="rp-chart" id="rpMoney"></div>
  <div class="rp-mset">
    <label>Makelaar, % incl. btw <input id="rpMk" inputmode="decimal"></label>
    <label>Overige kosten (€) <input id="rpOv" inputmode="numeric"></label>
  </div>
  <div class="rp-out" id="rpMoneyOut"></div>
  <div class="rp-risk">${R.geld.risico.map((r) => `<div class="rp-r ${esc(r.r)}"><span class="chip">${r.r === "hoog" ? "▲ hoog" : r.r === "midden" ? "● midden" : "▼ laag"} risico</span><b>${esc(r.k)}</b><p>${esc(r.t)}</p></div>`).join("")}</div>
  <h4 class="rp-sub">Regel dit vóór de verkoop</h4>
  <ul class="rp-todo" id="rpTodo"></ul>
  <p class="note">${esc(R.geld.let)}</p>

  <h3 class="rp-h">Wat ik niet weet</h3>
  <ul class="rp-dont">${R.weetniet.map((t) => `<li>${esc(t)}</li>`).join("")}</ul>
  <h3 class="rp-h">Bronnen</h3>
  <ul class="rp-src">${R.bronnen.map((b) => `<li><a href="${esc(b.u)}" target="_blank" rel="noopener">${esc(b.t)}</a></li>`).join("")}<li>Funda: de pagina's van de verkochte huizen (tik op een huis in de vergelijking)</li><li>Bekeken en bewaard: de Funda EYE watcher, elke dag</li></ul>
  <p class="rp-foot">Alleen jij ziet dit, met je eigen sleutel. <button type="button" class="linkbtn" id="rpForget">Sleutel van dit apparaat wissen</button></p>`;

  wire(N, E, M);
}

function meter(f, cls) {
  f = Math.max(0.02, Math.min(1, f || 0));
  return `<div class="rp-meter ${cls}"><i style="width:${(f * 100).toFixed(1)}%"></i></div>`;
}

function wire(N, E, M) {
  host.querySelectorAll(".rp-go").forEach((b) => b.onclick = () => {
    const t = b.dataset.tool;
    if (t === "m2") { S.m2 = S.m2 === 133 ? 122 : 133; saveS(); updAll(); }
    const el = $("rpt-" + t); el.scrollIntoView({ behavior: "smooth", block: "start" }); el.classList.remove("flash"); void el.offsetWidth; el.classList.add("flash");
  });
  segWire("rpMetric", () => S.metric, (v) => { S.metric = v; compChart(N); });
  segWire("rpM2", () => String(S.m2), (v) => { S.m2 = +v; saveS(); updAll(); });
  segWire("rpH3", () => S.h3, (v) => { S.h3 = v; if (street) street.set(streetData(N)); });
  const pr = $("rpPrice"); pr.value = S.price;
  pr.oninput = () => { S.price = +pr.value; saveS(); updAll(); };
  $("rpMk").value = nl(M.mk, 1); $("rpOv").value = M.ov;
  $("rpMk").oninput = () => { const v = parseFloat($("rpMk").value.replace(",", ".")); if (v >= 0 && v < 10) { S.makelaar = v; saveS(); updAll(); } };
  $("rpOv").oninput = () => { const v = +$("rpOv").value.replace(/\D/g, ""); if (v >= 0) { S.overig = v; saveS(); updAll(); } };
  $("rpBid").oninput = () => bidOut(N);
  $("rpForget").onclick = () => { try { localStorage.removeItem(KEY); } catch {} locked("De sleutel is van dit apparaat gewist."); };
  logWire(N); textWire(); todoWire();
  function updAll() {
    segSync("rpM2", String(S.m2));
    $("rpPv").textContent = eur(S.price);
    compChart(N); valueChart(N, estimates(N)); priceOut(N, estimates(N)); m2Out(N); moneyChart(N); bidOut(N);
    if (street) street.set(streetData(N));
  }
  viewsChart(N); savesChart(N); cbsChart(); updAll();
  init3d(N);
}
function segWire(id, get, set) {
  const el = $(id);
  segSync(id, get());
  el.onclick = (e) => { const b = e.target.closest("button"); if (!b) return; set(b.dataset.v); segSync(id, b.dataset.v); };
}
function segSync(id, v) { $(id).querySelectorAll("button").forEach((b) => b.setAttribute("aria-pressed", b.dataset.v === v)); }

// ---------- charts (SVG) ----------
const W = (el) => Math.max(280, el.clientWidth || 600);
function viewsChart(N) {
  const el = $("rpViews"), w = W(el), h = 210, p = { l: 34, r: 10, t: 14, b: 26 };
  const d = N.perDay; if (!d.length) { el.innerHTML = `<p class="note">Nog geen dagcijfers.</p>`; return; }
  const max = Math.max(...d.map((x) => x.v), N.pre / N.preDays) * 1.12;
  const bw = (w - p.l - p.r) / d.length, y = (v) => p.t + (h - p.t - p.b) * (1 - v / max);
  const ma = d.map((x, i) => { const s = d.slice(Math.max(0, i - 6), i + 1); return s.reduce((a, b) => a + b.v, 0) / s.length; });
  const preAvg = N.pre / N.preDays;
  let g = "";
  for (let v = 0; v <= max; v += 20) g += `<line x1="${p.l}" x2="${w - p.r}" y1="${y(v)}" y2="${y(v)}" class="grid"/><text x="${p.l - 6}" y="${y(v) + 4}" class="ax" text-anchor="end">${v}</text>`;
  const bars = d.map((x, i) => {
    const dt = new Date(x.d + "T12:00:00");
    const lab = dt.toLocaleDateString("nl-NL", { day: "numeric", month: "short" });
    return `<rect x="${p.l + i * bw + 1}" y="${y(x.v)}" width="${Math.max(1, bw - 2)}" height="${Math.max(0, y(0) - y(x.v))}" rx="2" class="bar"${T(`<b>${lab}</b><br>${x.v} keer bekeken<br>7-daags gemiddelde ${Math.round(ma[i])}`)}/>`
      + `<rect x="${p.l + i * bw}" y="${p.t}" width="${bw}" height="${h - p.t - p.b}" fill="transparent"${T(`<b>${lab}</b><br>${x.v} keer bekeken<br>7-daags gemiddelde ${Math.round(ma[i])}`)}/>`
      + ((i % 7 === 0) ? `<text x="${p.l + i * bw + bw / 2}" y="${h - 8}" class="ax" text-anchor="middle">${lab}</text>` : "");
  }).join("");
  const line = ma.map((v, i) => `${i ? "L" : "M"}${(p.l + i * bw + bw / 2).toFixed(1)} ${y(v).toFixed(1)}`).join("");
  el.innerHTML = `<svg width="${w}" height="${h}" role="img" aria-label="Keer bekeken per dag, met 7-daags gemiddelde">${g}${bars}
    <line x1="${p.l}" x2="${w - p.r}" y1="${y(preAvg)}" y2="${y(preAvg)}" class="ref"/><text x="${w - p.r}" y="${y(preAvg) - 5}" class="ax" text-anchor="end">eerste ${N.preDays} dagen: ${Math.round(preAvg)} per dag</text>
    <path d="${line}" class="ma"/></svg>
    <div class="legend"><span><i class="sq" style="background:var(--nb)"></i>Bekeken per dag</span><span><i class="ln" style="background:var(--s1)"></i>Gemiddelde van 7 dagen</span><span><i class="mark"></i>Gemiddelde vóór 24 november</span></div>`;
}
function savesChart(N) {
  const el = $("rpSaves"), w = W(el), h = 120, p = { l: 34, r: 10, t: 12, b: 22 };
  const s = (LIVE && LIVE.snaps) || []; if (s.length < 2) { el.innerHTML = ""; return; }
  const t0 = N.pub, t1 = s.at(-1)[0], x = (t) => p.l + (w - p.l - p.r) * (t - t0) / (t1 - t0);
  const max = Math.max(...s.map((r) => r[4])) * 1.15, y = (v) => p.t + (h - p.t - p.b) * (1 - v / max);
  let d = `M${x(t0)} ${y(0)}L${x(s[0][0])} ${y(s[0][4])}`;
  for (let i = 1; i < s.length; i++) d += `H${x(s[i][0]).toFixed(1)}V${y(s[i][4]).toFixed(1)}`;
  const dots = s.filter((r, i) => i === 0 || r[4] !== s[i - 1][4]).map((r) => `<circle cx="${x(r[0])}" cy="${y(r[4])}" r="3" class="dot"${T(`<b>${new Date(r[0]).toLocaleDateString("nl-NL", { day: "numeric", month: "short" })}</b><br>${r[4]} keer bewaard`)}/>`).join("");
  el.innerHTML = `<svg width="${w}" height="${h}" role="img" aria-label="Keer bewaard sinds 30 oktober">
    <line x1="${p.l}" x2="${w - p.r}" y1="${y(0)}" y2="${y(0)}" class="axis"/>
    <text x="${p.l - 6}" y="${y(max / 1.15) + 4}" class="ax" text-anchor="end">${Math.round(max / 1.15)}</text><text x="${p.l - 6}" y="${y(0) + 4}" class="ax" text-anchor="end">0</text>
    <path d="${d}" class="step"/>${dots}
    <text x="${x(t0)}" y="${h - 6}" class="ax">30 okt</text><text x="${w - p.r}" y="${h - 6}" class="ax" text-anchor="end">vandaag</text></svg>
    <div class="legend"><span><i class="ln" style="background:var(--s2)"></i>Keer bewaard (de lijn vóór 24 november is een rechte schatting)</span></div>`;
}
function compChart(N) {
  const el = $("rpComp"), w = W(el);
  const me = mine(N), list = [...comps(), me];
  const met = S.metric;
  const val = (c) => met === "m2p" ? c.m2pNow : met === "plot" ? c.plot : met === "weeks" ? c.weeks : c.spk;
  const fmt = (c) => met === "m2p" ? eur(val(c)) : met === "plot" ? val(c) + " m²" : met === "weeks" ? nl(val(c), 1) + " wk" + (c.open ? " (nog te koop)" : "") : (c.spk == null ? "–" : nl(val(c), 1));
  const rows = list.filter((c) => val(c) != null).sort((a, b) => val(b) - val(a));
  const rh = 28, p = { l: Math.min(150, w * 0.36), r: 86, t: 6, b: 24 }, h = p.t + p.b + rows.length * rh;
  const max = Math.max(...rows.map(val)) * 1.05;
  const x = (v) => p.l + (w - p.l - p.r) * v / max;
  const ref = met === "m2p" ? R.vergelijk.buurtM2 : null;
  const bars = rows.map((c, i) => {
    const y = p.t + i * rh;
    const info = `<b>${esc(c.a)}</b>${c.t ? " · " + esc(c.t) : ""}<br>${c.m2} m² wonen · tuin ${c.plot} m² · label ${c.label}<br>vraagprijs ${eur(c.ask)}${c.me ? "" : ` · ${eur(c.m2p)}/m² toen, ${eur(c.m2pNow)}/m² nu`}${c.weeks && !c.me ? `<br>${nl(c.weeks, 1)} weken te koop (${esc(c.van)} → ${esc(c.tot)})` : c.me ? `<br>${nl(c.weeks, 1)} weken te koop, nog niet verkocht` : ""}${c.views ? `<br>${nl(c.views)}× bekeken, ${c.saves}× bewaard` : ""}${c.noot ? `<br><i>${esc(c.noot)}</i>` : ""}`;
    const lab = c.u ? `<a href="${esc(c.u)}" target="_blank" rel="noopener"><text x="${p.l - 8}" y="${y + rh / 2 + 4}" class="lab${c.me ? " me" : ""}" text-anchor="end">${esc(c.a)}</text></a>` : `<text x="${p.l - 8}" y="${y + rh / 2 + 4}" class="lab${c.me ? " me" : ""}" text-anchor="end">${esc(c.a)}</text>`;
    return `<g${T(info)}><rect x="${p.l}" y="${y}" width="${w - p.l}" height="${rh}" fill="transparent"/>${lab}
      <rect x="${p.l}" y="${y + 6}" width="${Math.max(2, x(val(c)) - p.l)}" height="${rh - 12}" rx="3" class="${c.me ? "me" : c.noot ? "nb2" : "nb"}"/>
      <text x="${x(val(c)) + 6}" y="${y + rh / 2 + 4}" class="val${c.me ? " me" : ""}">${fmt(c)}</text></g>`;
  }).join("");
  const refL = ref ? `<line x1="${x(ref)}" x2="${x(ref)}" y1="${p.t}" y2="${h - p.b + 4}" class="ref"/><text x="${x(ref)}" y="${h - 6}" class="ax" text-anchor="middle">buurtgemiddelde ${eur(ref)}</text>` : "";
  const cap = met === "m2p" ? "Vraagprijs per m², omgerekend naar prijzen van nu (CBS-index). Jouw huis: de prijs uit de prijs-tester." : met === "plot" ? "Grootte van het perceel: huis plus tuin." : met === "weeks" ? "Van online tot verkocht. Jouw huis staat er nog." : "Hoe vaak het huis bewaard werd per 1.000 keer bekijken. Hoger is meer echte interesse.";
  el.innerHTML = `<svg width="${w}" height="${h}" role="img" aria-label="Vergelijking met verkochte huizen">${bars}${refL}</svg><p class="note">${cap}</p>`;
}
function valueChart(N, E) {
  const el = $("rpValue"), w = W(el), [clo, chi] = R.waarde.conclusie;
  const rows = [["woz", "Je eigen WOZ, nu"], ["buren", "Buren van dezelfde grootte"], ["verkocht", "Verkochte huizen, per m²"], ["markt", "Wat de markt zegt"]].filter(([k]) => E[k]);
  const rh = 62, p = { l: 14, r: 18, t: 26, b: 30 }, h = p.t + p.b + rows.length * rh;
  const lo = 360000, hi = 470000, x = (v) => p.l + (w - p.l - p.r) * (Math.max(lo, Math.min(hi, v)) - lo) / (hi - lo);
  let g = "";
  const stepL = w < 520 ? 40000 : 20000;
  for (let v = 360000; v <= hi; v += 20000) g += `<line x1="${x(v)}" x2="${x(v)}" y1="${p.t - 6}" y2="${h - p.b}" class="grid"/>` + ((v - 360000) % stepL === 0 ? `<text x="${x(v)}" y="${h - 10}" class="ax" text-anchor="${v === 360000 ? "start" : "middle"}">${keur(v)}</text>` : "");
  const band = `<rect x="${x(clo)}" y="${p.t - 6}" width="${x(chi) - x(clo)}" height="${h - p.b - p.t + 6}" class="band"${T(`<b>Mijn schatting</b><br>${eur(clo)} – ${eur(chi)}`)}/><text x="${(x(clo) + x(chi)) / 2}" y="${p.t - 10}" class="ax strong" text-anchor="middle">schatting</text>`;
  const body = rows.map(([k, name], i) => {
    const e = E[k], y = p.t + i * rh + rh / 2 + 8, txt = R.waarde.uitleg[k] ? fill(R.waarde.uitleg[k], N) : "";
    const info = `<b>${esc(name)}</b><br>${esc(e.txt)}<br>${e.lo !== e.hi ? `${eur(e.lo)} – ${eur(e.hi)}, midden ${eur(e.mid)}` : eur(e.mid)}<br><span class="sm">${esc(txt)}</span>`;
    const mark = k === "markt"
      ? `<path d="M${x(e.mid) - 7} ${y - 7}l14 14m0-14l-14 14" class="xmark"/><path d="M${x(e.mid) - 14} ${y}H${x(e.mid) - 60}" class="arrow" marker-end="url(#rpArr)"/>`
      : e.lo === e.hi ? `<circle cx="${x(e.mid)}" cy="${y}" r="7" class="vdot"/><path d="M${x(e.mid) + 10} ${y}H${x(e.mid) + 52}" class="arrow" marker-end="url(#rpArr)"/>`
      : `<rect x="${x(e.lo)}" y="${y - 7}" width="${Math.max(3, x(e.hi) - x(e.lo))}" height="14" rx="7" class="vband"/><circle cx="${x(e.mid)}" cy="${y}" r="7" class="vdot"/>`;
    return `<g${T(info)}><rect x="0" y="${y - rh / 2 - 8}" width="${w}" height="${rh}" fill="transparent"/><text x="${p.l}" y="${y - 16}" class="lab l">${esc(name)}</text>${mark}
      <text x="${x(e.mid)}" y="${y + 22}" class="ax" text-anchor="middle">${keur(e.mid)}</text></g>`;
  }).join("");
  const test = `<line x1="${x(S.price)}" x2="${x(S.price)}" y1="${p.t - 6}" y2="${h - p.b}" class="test"/>`;
  const ask = `<line x1="${x(N.price)}" x2="${x(N.price)}" y1="${p.t - 6}" y2="${h - p.b}" class="ask"/>`;
  el.innerHTML = `<svg width="${w}" height="${h}" role="img" aria-label="Schattingen van de waarde"><defs><marker id="rpArr" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="7" markerHeight="7" orient="auto"><path d="M0 0L10 5L0 10z" fill="var(--ink-2)"/></marker></defs>${g}${band}${ask}${test}${body}</svg>
  <div class="legend"><span><i class="sq" style="background:var(--s1-soft);outline:1px solid var(--s1)"></i>Mijn schatting</span><span><i class="mark" style="border-color:var(--s2)"></i>Vraagprijs nu</span><span><i class="mark" style="border-left-style:solid;border-color:var(--ink)"></i>Prijs uit de prijs-tester</span><span><i class="sq" style="background:var(--nb)"></i>Middelste helft</span></div>`;
}
function cbsChart() {
  const el = $("rpCbs"), w = W(el), h = 150, p = { l: 34, r: 14, t: 16, b: 24 }, d = R.markt.cbs;
  const max = 7, x = (i) => p.l + (w - p.l - p.r) * i / (d.length - 1), y = (v) => p.t + (h - p.t - p.b) * (1 - v / max);
  let g = ""; for (let v = 0; v <= max; v += 2) g += `<line x1="${p.l}" x2="${w - p.r}" y1="${y(v)}" y2="${y(v)}" class="grid"/><text x="${p.l - 6}" y="${y(v) + 4}" class="ax" text-anchor="end">${v}%</text>`;
  const line = d.map((r, i) => `${i ? "L" : "M"}${x(i)} ${y(r[1])}`).join("");
  const pts = d.map((r, i) => `<circle cx="${x(i)}" cy="${y(r[1])}" r="${i === d.length - 1 ? 5 : 3.5}" class="${i === d.length - 1 ? "dot2" : "dot1"}"${T(`<b>${esc(r[0])}</b><br>${pct(r[1])} t.o.v. een jaar eerder`)}/>` + (i % 3 === 0 || i === d.length - 1 ? `<text x="${x(i)}" y="${h - 6}" class="ax" text-anchor="${i === d.length - 1 ? "end" : i ? "middle" : "start"}">${esc(r[0])}</text>` : "")).join("");
  el.innerHTML = `<svg width="${w}" height="${h}" role="img" aria-label="Prijsstijging van koopwoningen per maand, CBS">${g}<path d="${line}" class="ma"/>${pts}<text x="${x(d.length - 1)}" y="${y(d.at(-1)[1]) - 10}" class="ax strong" text-anchor="end">${pct(d.at(-1)[1])}</text></svg>
  <div class="legend"><span><i class="ln" style="background:var(--s1)"></i>Prijsstijging t.o.v. een jaar eerder, heel Nederland (CBS)</span></div>`;
}

// ---------- tools ----------
function priceOut(N, E) {
  const p = S.price, [clo, chi] = R.waarde.conclusie, M = money(), list = comps();
  const m2a = p / 122, m2b = p / 133, buurt = R.vergelijk.buurtM2;
  const rank = list.filter((c) => c.m2pNow > p / S.m2).length;
  const where = p < clo ? `Onder mijn schatting: dit trekt kopers, maar je geeft misschien geld weg.` : p > chi ? `Boven mijn schatting: verwacht dat het huis blijft staan.` : `Binnen mijn schatting: een prijs waarop kopers waarschijnlijk wel bieden.`;
  const net = M.net(p) - M.inleg;
  $("rpPv").textContent = eur(p);
  $("rpPriceOut").innerHTML = `
    <div class="rp-kv"><span>Ten opzichte van nu</span><b>${pct((p - N.price) / N.price * 100)} (${p >= N.price ? "+" : "−"}${eur(Math.abs(p - N.price)).slice(2)})</b></div>
    <div class="rp-kv"><span>Per m², met 122 / 133 m²</span><b>${eur(m2a)} / ${eur(m2b)}</b></div>
    <div class="rp-kv"><span>Ten opzichte van de buurt (${eur(buurt)}/m²)</span><b>${pct((p / S.m2 - buurt) / buurt * 100)}</b></div>
    <div class="rp-kv"><span>Verkochte huizen die per m² duurder waren</span><b>${rank} van ${list.length}</b></div>
    <div class="rp-kv"><span>Na kosten, boven je inleg</span><b class="${net >= 0 ? "pos" : "neg"}">${net >= 0 ? "+" : "−"} ${eur(Math.abs(net)).slice(2)}</b></div>
    <p class="rp-verdict ${p > chi ? "neg" : p < clo ? "warn" : "pos"}">${where}</p>
    <p class="note">De streep in "Wat is het huis nu waard?" en jouw balk in de vergelijking schuiven mee. Bij "bieden vanaf" zet je de prijs bewust onder de schatting, zodat er meer mensen bieden.</p>`;
}
function m2Out(N) {
  const p = S.price, buurt = R.vergelijk.buurtM2;
  $("rpM2Out").innerHTML = `<div class="rp-twin">
    <div class="${S.m2 === 122 ? "on" : ""}"><div class="k">Met 122 m² (Funda)</div><div class="v">${eur(p / 122)}</div><div class="d">${pct((p / 122 - buurt) / buurt * 100)} t.o.v. de buurt</div></div>
    <div class="${S.m2 === 133 ? "on" : ""}"><div class="k">Met 133 m² (BAG)</div><div class="v">${eur(p / 133)}</div><div class="d">${pct((p / 133 - buurt) / buurt * 100)} t.o.v. de buurt</div></div></div>
    <p class="note">Bij de prijs uit de prijs-tester (${eur(p)}). In de vergelijking hierboven wissel je tussen de twee.</p>`;
}
function bidOut(N) {
  const raw = $("rpBid").value.replace(/\D/g, ""), b = +raw, M = money(), [clo, chi] = R.waarde.conclusie;
  if (!b || b < 100000) { $("rpBidOut").innerHTML = `<p class="note">Vul een bod in. Je ondergrens om niets te verliezen op je inleg: <b>${eur(M.even)}</b>.</p>`; return; }
  const net = M.net(b), over = net - M.inleg;
  const v = b < M.even ? ["neg", "Onder je ondergrens: hiermee verlies je geld op je inleg. Alleen tegenbieden."]
    : b < clo ? ["warn", "Boven je inleg, maar onder wat het huis waarschijnlijk waard is. Tegenbieden, rond " + eur(Math.round((clo + chi) / 2 / 1000) * 1000) + "."]
    : b <= chi ? ["pos", "Een serieus bod, binnen mijn schatting. Na 8 weken is dit het overwegen waard, als de voorwaarden goed zijn."]
    : ["pos", "Boven mijn schatting. Goed bod: kijk wel naar voorbehouden en de datum."];
  $("rpBidOut").innerHTML = `
    <div class="rp-kv"><span>Ten opzichte van de vraagprijs</span><b>${pct((b - N.price) / N.price * 100)}</b></div>
    <div class="rp-kv"><span>Kosten (makelaar ${nl(M.mk, 1)}% + ${eur(M.ov)})</span><b>− ${eur(M.cost(b)).slice(2)}</b></div>
    <div class="rp-kv"><span>Blijft over na kosten</span><b>${eur(net)}</b></div>
    <div class="rp-kv"><span>Ten opzichte van je inleg (${eur(M.inleg)})</span><b class="${over >= 0 ? "pos" : "neg"}">${over >= 0 ? "+" : "−"} ${eur(Math.abs(over)).slice(2)}</b></div>
    <p class="rp-verdict ${v[0]}">${v[1]}</p>
    <p class="note">Let op voorbehoud van financiering en keuring, en de opleverdatum. ${esc(R.geld.eigenaar)} tekent, dus spreek vooraf af wie beslist.</p>`;
}
function moneyChart(N) {
  const el = $("rpMoney"), w = W(el), M = money(), G = R.geld, p = S.price;
  const cost = M.cost(p), net = p - cost, top = Math.max(M.inleg, p) * 1.04;
  const pd = { l: 12, r: 12 }, x = (v) => pd.l + (w - pd.l - pd.r) * v / top, bh = 38;
  const cols = ["var(--s1)", "var(--s7)", "var(--s3)"];
  let acc = 0;
  const segs = G.inleg.map((s, i) => { const x0 = x(acc); acc += s.v; return `<rect x="${x0 + (i ? 1 : 0)}" y="26" width="${Math.max(1, x(acc) - x0 - (i ? 1 : 0))}" height="${bh}" fill="${cols[i]}" rx="3"${T(`<b>${esc(s.k)}</b><br>${eur(s.v)}<br><span class="sm">${esc(s.n)}</span>`)}/>`; }).join("");
  const labs = (() => { let a = 0; return G.inleg.map((s) => { const c = x(a + s.v / 2); a += s.v; return x(a) - x(a - s.v) > 70 ? `<text x="${c}" y="${26 + bh / 2 + 5}" class="inbar" text-anchor="middle">${keur(s.v)}</text>` : ""; }).join(""); })();
  const diff = net - M.inleg;
  el.innerHTML = `<svg width="${w}" height="190" role="img" aria-label="Wat erin ging tegenover wat de verkoop oplevert"><defs><pattern id="rpHatch" width="6" height="6" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="6" height="6" fill="var(--s2-soft)"/><line x1="0" y1="0" x2="0" y2="6" stroke="var(--s2)" stroke-width="2"/></pattern></defs>
    <text x="${pd.l}" y="18" class="lab l">Wat erin ging: ${eur(M.inleg)}</text>${segs}${labs}
    <text x="${pd.l}" y="100" class="lab l">Verkoop voor ${eur(p)}, na kosten ${eur(net)}</text>
    <rect x="${x(0)}" y="108" width="${x(net) - x(0)}" height="${bh}" rx="3" class="me"${T(`<b>Na kosten</b><br>${eur(net)}`)}/>
    <rect x="${x(net) + 1}" y="108" width="${Math.max(1, x(p) - x(net) - 1)}" height="${bh}" rx="3" fill="url(#rpHatch)"${T(`<b>Kosten</b><br>${eur(cost)}<br>makelaar ${nl(M.mk, 1)}% + ${eur(M.ov)} overig`)}/>
    <path d="M${x(M.inleg)} 20V70M${x(M.inleg)} 104V156" class="even"/>
    <text x="${Math.min(w - pd.r, Math.max(pd.l + 60, x(M.inleg)))}" y="176" class="ax strong" text-anchor="${x(M.inleg) > w - 140 ? "end" : "middle"}">${diff >= 0 ? "+" : "−"} ${eur(Math.abs(diff)).slice(2)} ${diff >= 0 ? "boven" : "onder"} je inleg</text>
  </svg>
  <div class="legend">${G.inleg.map((s, i) => `<span><i class="sq" style="background:${cols[i]}"></i>${esc(s.k)}</span>`).join("")}<span><i class="sq" style="background:var(--s2)"></i>Na kosten</span><span><i class="sq hatchsq"></i>Kosten</span></div>`;
  $("rpMoneyOut").innerHTML = `
    <div class="rp-kv"><span>Ondergrens (quitte op je inleg, na kosten)</span><b>${eur(M.even)}</b></div>
    <div class="rp-kv"><span>Ruimte onder de vraagprijs tot die grens</span><b>${pct((M.even - N.price) / N.price * 100)}</b></div>
    <div class="rp-kv"><span>${esc(G.extra.k)} (${G.extra.n} × ${eur2(G.extra.per)})</span><b>+ ${eur(M.extra).slice(2)}</b></div>
    <p class="note">Verschuif de prijs in de prijs-tester. ${esc(G.extra.noot)}</p>`;
}
function logWire(N) {
  $("rpLd").value = new Date().toLocaleDateString("sv-SE", { timeZone: "Europe/Amsterdam" });
  $("rpLk").onchange = () => { $("rpLb").hidden = $("rpLk").value !== "bod"; };
  $("rpLb").hidden = true;
  $("rpLogForm").onsubmit = (e) => {
    e.preventDefault();
    const L = store.get(LOG, []);
    L.push({ d: $("rpLd").value, k: $("rpLk").value, b: +$("rpLb").value.replace(/\D/g, "") || null, n: $("rpLn").value.trim().slice(0, 300) });
    L.sort((a, b) => a.d.localeCompare(b.d)); store.set(LOG, L.slice(-200));
    $("rpLn").value = ""; $("rpLb").value = ""; logDraw(N);
  };
  logDraw(N);
}
function logDraw(N) {
  const L = store.get(LOG, []), cnt = (k) => L.filter((x) => x.k === k).length;
  const steps = [["Bekeken", N.views], ["Bewaard", N.saves], ["Bezichtigingen", cnt("bez")], ["2e bezichtiging", cnt("tweede")], ["Biedingen", cnt("bod")]];
  const el = $("rpFunnel"), w = W(el), rh = 34, pl = Math.min(150, w * 0.38), h = steps.length * rh + 8;
  const lg = (v) => Math.log10(v + 1) / Math.log10(N.views + 1);
  el.innerHTML = `<svg width="${w}" height="${h}" role="img" aria-label="Van bekijken tot bieden">${steps.map(([k, v], i) => {
    const y = i * rh + 4, bw = Math.max(3, (w - pl - 70) * lg(v)), prev = i ? steps[i - 1][1] : null;
    const conv = prev ? (prev ? nl(v / prev * 100, 1) + "% van de stap ervoor" : "–") : "";
    return `<g${T(`<b>${k}</b><br>${nl(v)}${conv ? "<br>" + conv : ""}`)}><text x="${pl - 8}" y="${y + rh / 2 + 4}" class="lab" text-anchor="end">${k}</text>
      <rect x="${pl}" y="${y + 5}" width="${bw}" height="${rh - 10}" rx="3" class="${i < 2 ? "nb" : "me"}"/><text x="${pl + bw + 6}" y="${y + rh / 2 + 4}" class="val">${nl(v)}</text></g>`;
  }).join("")}</svg><p class="note">De balken zijn op een log-schaal, anders zie je de kleine stappen niet. ${!cnt("bez") ? "Nog niets ingevuld: vraag de makelaar om de cijfers." : cnt("bez") && !cnt("bod") ? "Wel kijkers, geen biedingen: er valt iets tegen in het huis of de prijs." : ""}</p>`;
  const kind = { bez: "Bezichtiging", tweede: "Tweede bezichtiging", bod: "Bod", fb: "Kijkers zeiden" };
  $("rpLogList").innerHTML = L.length ? L.slice().reverse().map((x, i) => `<li><span class="d">${esc(x.d)}</span><b>${kind[x.k] || ""}${x.b ? " · " + eur(x.b) : ""}</b>${x.n ? `<span class="t">${esc(x.n)}</span>` : ""}<button type="button" class="linkbtn" data-i="${L.length - 1 - i}" aria-label="Weg">×</button></li>`).join("") : "";
  $("rpLogList").onclick = (e) => { const b = e.target.closest("button[data-i]"); if (!b) return; const L2 = store.get(LOG, []); L2.splice(+b.dataset.i, 1); store.set(LOG, L2); logDraw(N); };
}
function textWire() {
  const items = R.geld.bouw, on = store.get("funda.txt", items.slice(0, 5));
  $("rpChecks").innerHTML = items.map((t) => `<label><input type="checkbox" value="${esc(t)}" ${on.includes(t) ? "checked" : ""}> ${esc(t)}</label>`).join("");
  const make = () => {
    const sel = [...$("rpChecks").querySelectorAll("input:checked")].map((i) => i.value), yr = $("rpYr").value.replace(/\D/g, "").slice(0, 4) || "2026";
    store.set("funda.txt", sel);
    const nieuw = sel.filter((s) => !/bouwbedrijf/.test(s)).map((s) => "nieuwe " + s);
    const list = nieuw.length > 1 ? nieuw.slice(0, -1).join(", ") + " en " + nieuw.at(-1) : nieuw[0] || "";
    $("rpText").value = sel.length ? `In ${yr} grondig vernieuwd${list ? ": " + list : ""}.${sel.some((s) => /bouwbedrijf/.test(s)) ? " Het werk is uitgevoerd door een bouwbedrijf." : ""} U hoeft hier niets meer te doen: de woning is instapklaar.` : "";
  };
  $("rpChecks").onchange = make; $("rpYr").oninput = make; make();
  $("rpCopy").onclick = async () => { try { await navigator.clipboard.writeText($("rpText").value); $("rpCopy").textContent = "Gekopieerd"; } catch { $("rpText").select(); } setTimeout(() => { $("rpCopy").textContent = "Kopieer"; }, 1600); };
}
function todoWire() {
  const done = store.get(TODO, []);
  $("rpTodo").innerHTML = R.geld.todo.map((t, i) => `<li><label><input type="checkbox" data-i="${i}" ${done.includes(i) ? "checked" : ""}> <span>${esc(t)}</span></label></li>`).join("");
  $("rpTodo").onchange = () => store.set(TODO, [...$("rpTodo").querySelectorAll("input:checked")].map((x) => +x.dataset.i));
}

// ---------- the 3D price street (paper houses, toon light, ink lines) ----------
let street = null;
function streetData(N) {
  const list = [...comps(), mine(N)].sort((a, b) => a.m2pNow - b.m2pNow);
  return { mode: S.h3, buurt: R.vergelijk.buurtM2, houses: list.map((c) => ({ name: c.a, me: !!c.me, m2: c.m2, plot: c.plot, v: S.h3 === "ask" ? (c.me ? c.ask : c.ask * c.f) : c.m2pNow, label: S.h3 === "ask" ? keur(c.me ? c.ask : c.ask * c.f) : eur(c.m2pNow), info: `${c.a}${c.t ? " · " + c.t : ""}: ${c.m2} m², tuin ${c.plot} m², ${c.me ? "vraagprijs " + eur(c.ask) : "vraagprijs " + eur(c.ask) + " (" + eur(c.m2pNow) + "/m² naar nu)"}${c.me ? "" : ", " + nl(c.weeks, 1) + " weken"}` })) };
}
function init3d(N) {
  const box = $("rp3d");
  const io = new IntersectionObserver(async (es) => {
    if (!es.some((e) => e.isIntersecting)) return;
    io.disconnect();
    try {
      street = await makeStreet(box, (t) => { $("rp3dInfo").textContent = t; });
      street.set(streetData(N));
    } catch (e) { box.innerHTML = `<div class="rp-3d-msg">De prijsstraat kan hier niet laden (${esc(e.message || e)}).</div>`; }
  }, { rootMargin: "200px" });
  io.observe(box);
}
async function makeStreet(box, onPick) {
  const THREE = await import("three");
  const { OrbitControls } = await import("three/addons/controls/OrbitControls.js");
  // recipe (cut paper): Light: three hard tones, shade turns cool; Colour: cream paper, ink, one orange;
  // Lines: ink outlines on every shape; Marks: none; Surface: paper grain in CSS; Shape: plain boxes and
  // prism roofs; Print/lens: none; Movement: still, only the viewer turns it.
  const W0 = () => box.clientWidth, H0 = () => box.clientHeight;
  const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
  renderer.setPixelRatio(Math.min(2, devicePixelRatio || 1)); renderer.setSize(W0(), H0());
  renderer.shadowMap.enabled = true; renderer.shadowMap.type = THREE.PCFShadowMap;
  renderer.outputColorSpace = THREE.SRGBColorSpace;
  box.innerHTML = ""; box.appendChild(renderer.domElement);
  const labels = document.createElement("div"); labels.className = "rp-3d-labels"; box.appendChild(labels);
  const scene = new THREE.Scene();
  const cam = new THREE.PerspectiveCamera(34, W0() / H0(), 0.5, 400);
  const ctl = new OrbitControls(cam, renderer.domElement);
  ctl.enableDamping = true; ctl.enablePan = false; ctl.minPolarAngle = 0.35; ctl.maxPolarAngle = 1.35; ctl.minDistance = 25; ctl.maxDistance = 140;
  const grad = new THREE.DataTexture(new Uint8Array([70, 70, 70, 255, 160, 160, 160, 255, 255, 255, 255, 255]), 3, 1, THREE.RGBAFormat);
  grad.minFilter = grad.magFilter = THREE.NearestFilter; grad.needsUpdate = true;
  const toon = (c) => new THREE.MeshToonMaterial({ color: c, gradientMap: grad });
  const ink = new THREE.MeshBasicMaterial({ color: 0x1d2433, side: THREE.BackSide });
  scene.add(new THREE.HemisphereLight(0xdfe7ff, 0xc9b89a, 0.9));
  const sun = new THREE.DirectionalLight(0xfff1dc, 2.2); sun.position.set(-30, 55, 40); sun.castShadow = true;
  sun.shadow.mapSize.set(1024, 1024); Object.assign(sun.shadow.camera, { left: -70, right: 70, top: 50, bottom: -50, near: 1, far: 200 }); sun.shadow.bias = -0.0008;
  scene.add(sun);
  const ground = new THREE.Mesh(new THREE.PlaneGeometry(260, 200), toon(0xf1e8d6)); ground.rotation.x = -Math.PI / 2; ground.receiveShadow = true; scene.add(ground);
  const road = new THREE.Mesh(new THREE.PlaneGeometry(240, 7), toon(0xd8cdb8)); road.rotation.x = -Math.PI / 2; road.position.set(0, 0.02, 12); scene.add(road);
  const grp = new THREE.Group(); scene.add(grp);
  let ref = null, picks = [], tags = [], need = true, span = 60, zMid = 0;
  function frame() {
    const vf = cam.fov * Math.PI / 180, hf = 2 * Math.atan(Math.tan(vf / 2) * cam.aspect);
    const one = cam.aspect >= 1.5;
    const dist = Math.max((span / 2 + 5) / Math.tan(hf / 2), 22 / Math.tan(vf / 2)) * (one ? 1.12 : 0.98);
    const dir = new THREE.Vector3(one ? -0.1 : -0.25, 0.55, 1).normalize();
    ctl.target.set(0, 11, zMid + 2); cam.position.copy(ctl.target).addScaledVector(dir, dist);
    ctl.maxDistance = dist * 1.6; ctl.minDistance = dist * 0.35; ctl.update();
  }
  const outline = (mesh, s = 1.045) => { const o = new THREE.Mesh(mesh.geometry, ink); o.scale.setScalar(s); mesh.add(o); return o; };
  function house(w, d, h, color) {
    const g = new THREE.Group();
    const body = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), toon(color)); body.position.y = h / 2; body.castShadow = body.receiveShadow = true; outline(body, 1.035); g.add(body);
    const shape = new THREE.Shape(); shape.moveTo(-w / 2 - 0.5, 0); shape.lineTo(0, Math.min(4, w * 0.45)); shape.lineTo(w / 2 + 0.5, 0); shape.lineTo(-w / 2 - 0.5, 0);
    const roof = new THREE.Mesh(new THREE.ExtrudeGeometry(shape, { depth: d + 1, bevelEnabled: false }), toon(0x6b5b55)); roof.position.set(0, h, -d / 2 - 0.5); roof.castShadow = true; outline(roof, 1.03); g.add(roof);
    for (let y = 2; y < h - 1.2; y += 2.6) for (let x = -w / 2 + 1.4; x < w / 2 - 1; x += 2.4) {
      const win = new THREE.Mesh(new THREE.PlaneGeometry(1.1, 1.3), new THREE.MeshBasicMaterial({ color: 0x2b3446 })); win.position.set(x + 0.4, y, d / 2 + 0.03); g.add(win);
    }
    return { g, body };
  }
  function set(D) {
    grp.clear(); picks = []; tags.forEach((t) => t.el.remove()); tags = [];
    const vs = D.houses.map((h) => h.v), lo = Math.min(...vs), hi = Math.max(...vs);
    const H = (v) => 3 + 21 * (v - lo) / Math.max(1, hi - lo);
    // two rows on a narrow screen (the cheaper half in front), one long row on a wide one
    const rows = cam.aspect < 1.5 ? 2 : 1, per = Math.ceil(D.houses.length / rows), gap = 3.2, items = [];
    let x = 0, widest = 0;
    D.houses.forEach((h, i) => {
      if (i % per === 0) { if (x) widest = Math.max(widest, x - gap); x = 0; }
      const w = Math.max(5, Math.sqrt(h.m2) * 0.9); items.push({ h, w, x: x + w / 2, row: Math.floor(i / per) }); x += w + gap;
    });
    widest = Math.max(widest, x - gap);
    const rowW = (row) => { const its = items.filter((i) => i.row === row); const l = its.at(-1); return l.x + l.w / 2; };
    zMid = rows === 2 ? -13 : 0;
    road.position.z = rows === 2 ? -4.5 : 12;
    for (const it of items) {
      const { h, w } = it, cx = it.x - rowW(it.row) / 2, hh = H(h.v), d = 7.5, z0 = it.row ? -26 : 0;
      const { g, body } = house(w, d, hh, h.me ? 0xf29b2b : 0xfbf7ee);
      g.position.set(cx, 0, z0); grp.add(g);
      const gs = Math.sqrt(h.plot) * 0.55;
      const garden = new THREE.Mesh(new THREE.PlaneGeometry(w, gs), toon(h.me ? 0x9cc98a : 0xb8d6a6)); garden.rotation.x = -Math.PI / 2; garden.position.set(cx, 0.04, z0 + d / 2 + gs / 2 + 0.3); garden.receiveShadow = true; grp.add(garden);
      body.userData = h; picks.push(body);
      const el = document.createElement("div"); el.className = "rp-tag" + (h.me ? " me" : ""); el.innerHTML = h.me ? `<b>${esc(h.label)}</b><span>Jouw huis</span>` : `<b>${esc(h.label)}</b>`; el.title = h.name; labels.appendChild(el);
      tags.push({ el, p: new THREE.Vector3(cx, hh + Math.min(4, w * 0.45) + 1.2, z0), pri: h.me ? 3 : (h.v === lo || h.v === hi) ? 2 : 1 });
    }
    if (D.mode === "m2p") {
      const yb = H(D.buurt);
      ref = new THREE.Mesh(new THREE.PlaneGeometry(widest + 8, rows === 2 ? 36 : 9), new THREE.MeshBasicMaterial({ color: 0x2a78d6, transparent: true, opacity: 0.16, depthWrite: false, side: THREE.DoubleSide }));
      ref.rotation.x = -Math.PI / 2; ref.position.set(0, yb, rows === 2 ? -13 : 0); grp.add(ref);
      const el = document.createElement("div"); el.className = "rp-tag ref"; el.innerHTML = `<b>buurt ${esc(eur(D.buurt))}/m²</b>`; labels.appendChild(el);
      tags.push({ el, p: new THREE.Vector3(-widest / 2 + 8, yb, rows === 2 ? 4 : 0), pri: 2 });
    }
    span = widest; frame();
    need = true;
  }
  const v = new THREE.Vector3();
  function placeTags() {
    const w = W0(), h = H0();
    // labels never cover each other: the one in the way moves up
    const placed = [];
    const order = tags.map((t) => { v.copy(t.p).project(cam); return { t, x: (v.x * 0.5 + 0.5) * w, y: (-v.y * 0.5 + 0.5) * h, vis: v.z < 1, me: t.el.classList.contains("me") }; })
      .sort((a, b) => (b.t.pri - a.t.pri) || (b.y - a.y));
    for (const o of order) {
      o.t.el.style.display = o.vis ? "" : "none"; if (!o.vis) continue;
      const tw = o.t.el.offsetWidth || 60, th = o.t.el.offsetHeight || 20;
      let y = o.y, guard = 0;
      const hit = (yy) => placed.some((p) => Math.abs(p.x - o.x) < (p.w + tw) / 2 + 2 && Math.abs(p.y - yy) < (p.h + th) / 2 + 2);
      while (hit(y) && guard++ < 2) y -= th * 0.6;
      if (hit(y)) { o.t.el.style.display = "none"; continue; }
      placed.push({ x: o.x, y, w: tw, h: th });
      o.t.el.style.transform = `translate(${o.x}px, ${y}px) translate(-50%, -100%)`;
    }
  }
  ctl.addEventListener("change", () => { need = true; });
  const ray = new THREE.Raycaster(), m = new THREE.Vector2();
  renderer.domElement.addEventListener("pointerup", (e) => {
    const r = renderer.domElement.getBoundingClientRect();
    m.set(((e.clientX - r.left) / r.width) * 2 - 1, -((e.clientY - r.top) / r.height) * 2 + 1);
    ray.setFromCamera(m, cam); const hit = ray.intersectObjects(picks, false)[0];
    if (hit) onPick(hit.object.userData.info);
  });
  new ResizeObserver(() => { renderer.setSize(W0(), H0()); cam.aspect = W0() / H0(); cam.updateProjectionMatrix(); frame(); need = true; }).observe(box);
  let vis = true;
  new IntersectionObserver((es) => { vis = es[0].isIntersecting; }).observe(box);
  (function loop() { requestAnimationFrame(loop); if (!vis) return; const moved = ctl.update(); if (need || moved) { renderer.render(scene, cam); placeTags(); need = false; } })();
  return { set };
}

// ---------- start ----------
async function start() {
  takeKeyFromLink();
  let k = null; try { k = localStorage.getItem(KEY); } catch {}
  if (!k) { locked(); return; }
  host.innerHTML = `<div class="rp-head"><div class="rp-kick">Rapport · privé</div><h2>Hoe gaat de verkoop?</h2><p class="note">Het rapport wordt geopend…</p></div>`;
  try { R = await decrypt(k); } catch (e) { locked(e.name === "OperationError" ? "Deze sleutel past niet. Plak de juiste link of sleutel." : "Het rapport kon niet laden: " + (e.message || e)); return; }
  const [a, b] = await Promise.allSettled([
    fetch(API, { cache: "no-store" }).then((r) => r.json()),
    fetch(API + "/buren?n=100", { cache: "no-store" }).then((r) => r.json()),
  ]);
  LIVE = a.status === "fulfilled" ? a.value : null;
  BUREN = b.status === "fulfilled" && !b.value.error ? b.value : null;
  render();
  if (location.hash === "#rapport") host.scrollIntoView();
  let rz; addEventListener("resize", () => { clearTimeout(rz); rz = setTimeout(() => { if (R) { const N = liveNums(); viewsChart(N); savesChart(N); compChart(N); valueChart(N, estimates(N)); cbsChart(); moneyChart(N); logDraw(N); } }, 160); });
}
start();
