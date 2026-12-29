// main.js: the night itself. Max talks, DOOS talks back, and now and then Claude rebuilds DOOS while you watch.
import * as T from 'three';
import { createStyle } from '../kit/webgl.js';
import { keyLight } from '../kit/light.js';
import { pickQuality } from '../kit/recipe.js';
import { canvas, asTexture } from '../kit/painter.js';
import { kamer, Max } from './kamer.js';
import { Lichaam } from './lichaam.js';
import { Breinen, START_CODE } from './breinen.js';
import { Stem, kaalTekst } from './stem.js';
import { film as draaiboek } from './trailer.js';
import { Natuur } from './natuur.js';
import { opSite, siteClaude, sleutel as mijnLink } from './site.js';
import { look } from './look.js';
import { DELEN, deel, licht } from './dag.js';
const $ = (id) => document.getElementById(id), wait = (ms) => new Promise((r) => setTimeout(r, ms)), clamp = (x, a, b) => Math.min(b, Math.max(a, x));
const R = new T.WebGLRenderer({ canvas: $('beeld'), antialias: false }), laagQ = pickQuality() === 'low', scene = new T.Scene(), cam = new T.PerspectiveCamera(32, 1, .1, 40); R.setPixelRatio(Math.min(devicePixelRatio || 1, laagQ ? 1.5 : 2));
const K = kamer(scene), max = new Max(scene), stem = new Stem(), plek = new T.Group(); plek.scale.setScalar(.38); scene.add(plek);
// the alarm clock on the desk is the only clock
const kc = canvas(256, 112), kg = kc.getContext('2d'), kt = asTexture(kc), wekker = new T.Group(); scene.add(wekker); const N = new Natuur(scene, K); { const o = N.voeg(wekker, new N.w.bodies[0].shapes[0].constructor(new N.w.gravity.constructor(.125, .0625, .045)), .35, [.12, .82, .47]); o.b.quaternion.setFromEuler(0, -.12, 0); } { const b = new T.Mesh(new T.BoxGeometry(.25, .125, .09), new T.MeshStandardMaterial({ color: '#e2553d', roughness: .8 })); const s = new T.Mesh(new T.PlaneGeometry(.215, .09), new T.MeshBasicMaterial({ map: kt })); s.position.set(0, 0, .047); wekker.add(b, s); }
let klokOud = '', dagdeel = '', nepUur = null, ronde = 0; const RONDES = 24;
/** hours as a number, from the real clock */
const nu = () => { if (nepUur !== null) return nepUur; const d = new Date(); return d.getHours() + d.getMinutes() / 60; }, uur = () => { const u = nu(), h = Math.floor(u + 1e-6); return `${String(h).padStart(2, '0')}:${String(Math.floor((u - h) * 60 + 1e-3)).padStart(2, '0')}`; }, gek = () => clamp(ronde / RONDES, 0, 1), dag0 = { muur: new T.Color('#6b5a94'), dag: new T.Color('#a58fc4'), v: 0 };
function klok() { const s = uur(), u = nu(); if (s !== klokOud) { klokOud = s; kg.fillStyle = '#2a0f18'; kg.fillRect(0, 0, 256, 112); kg.fillStyle = '#ff6a4a'; kg.font = '700 84px "JetBrains Mono",ui-monospace,monospace'; kg.textAlign = 'center'; kg.fillText(s, 128, 86); kt.needsUpdate = true; dag0.v = licht(u); K.lucht(dag0.v); }
  max.laat = Math.max(gek() * .7, deel(u) === 'ochtend' ? .85 : .15);
  const d = deel(u); if (d === dagdeel) return false; dagdeel = d; const D = DELEN[d]; max.naarBed(D.bed); N.ligt(D.bed); max.slaap = D.slaap; K.deken.visible = D.bed; K.prop.visible = !D.bed; max.actie(D.bed ? 'slapen' : 'typen', t); return true; }
let t = 0, doos = null, oud = null, plop = 1, glitch = 0, stoot = 0, kamerNu = {}, praat = 0;
const zw = new T.Vector3(), qi = new T.Quaternion();
function zet(L, bureau) { if (oud) oud.dispose(); oud = doos; doos = L; L.group.visible = true; plek.add(L.group); L.group.position.x = -L.midden[0]; L.group.position.z = -L.midden[1]; L.zwaai = (i) => { const z = L === doos ? N.zwaai(i) : null; if (!z) return null; zw.set(...z).applyQuaternion(qi.copy(plek.quaternion).invert()); return [zw.x, zw.y, zw.z]; }; N.lijf(plek, L.maat.map((x) => x * .38), L.leden, bureau); plop = 0; if (oud) oud.weg = 0; kamerNu = L.kamer; }
klok(); zet(new Lichaam(START_CODE), true); plop = 1; { const u = nu(), n = 9 + Math.round((u >= 22 ? u - 22 : u < 14 ? u + 2 : 6) * 1.1); K.plekken.slice(0, n).forEach(([a, b, c], i) => N.blik(i, a, b, c)); for (let i = 0; i < 90; i++) N.stap(1 / 60); }
N.klank = (v, zwaar) => { if (zwaar) stem.klap(); else stem.tik(v); };
cam.position.set(.2, 1.5, 4.6); cam.lookAt(.2, 1.1, 0); const sleutel = keyLight({ renderer: R, scene, camera: cam, from: [.55, .8, .75], color: '#ffe9cf', intensity: 2.6, mapSize: laagQ ? 1024 : 2048 });
const style = createStyle({ renderer: R, scene, camera: cam, recipe: look, quality: laagQ ? 'low' : 'auto' });
// camera: a few fixed shots, framed for the shape of the window
const kijk = new T.Vector3(.2, 1.1, 0), oog = cam.position.clone(), kDoel = kijk.clone(), oDoel = oog.clone(); const HOE = { snel: 2.6 }; let volg = null, shot = 'ruim', staand = false, sinds = 0;
function film(naam, hard) { shot = naam; const a = cam.aspect, vloer = Math.max(0, N.doos.position.y - N.half[1]), top = vloer + Math.max(.5, doos.top) * .38; staand = a < .8; if (staand && max.bed && (naam === 'ruim' || naam === 'samen')) naam = shot = 'doos';
  const bed = max.bed, S = { ruim: [[.22, 1.12, 0], staand ? 2.25 : 3.1, 2.3, [.04, .13, 1]], samen: [[-.06, 1.08, 0], staand ? 1.95 : 2.35, 1.45, [-.08, .07, 1]], max: [[-.68, 1.14, .06], .92, 1.08, [.42, .05, 1]], doos: [[.6, (top + vloer) / 2 + .03, 0], 1.12 * Math.max(1, (top - vloer) / .95), top - vloer + .34, [-.34, .1, 1]], over: [[.35, (top + vloer) / 2, 0], 1.5, top - vloer + .3, [-.62, .24, 1]] }[naam];
 if (naam === 'doos' || naam === 'over') { S[0][0] += N.doos.position.x - .6; S[0][2] += N.doos.position.z; } else if (naam !== 'max' && !N.waar().op) { const x = N.doos.position.x; S[0][0] = (S[0][0] + x) / 2; S[0][1] = .9; S[1] = Math.max(S[1], Math.abs(x + .86) + 1.2); S[2] = 1.9; }
  const [c, w, h, d] = !bed || naam === 'doos' || naam === 'over' ? S : naam === 'max' ? [[staand ? -2.74 : -2.35, .84, -.45], staand ? 1.02 : 1.25, 1.05, [.3, .3, 1]] : [[staand ? -.95 : -.85, 1.0, -.2], staand ? 3 : 4, 1.6, [.05, .16, 1]], tan = Math.tan(cam.fov * Math.PI / 360), D = Math.max(h / 2 / tan, w / 2 / tan / a) + .35, hoog = 2 * D * tan; kDoel.set(c[0], c[1] - hoog * (staand ? .13 : .075), c[2]); volg = N.doos.position.clone(); oDoel.set(...d).normalize().multiplyScalar(D).add(kDoel); if (hard) { kijk.copy(kDoel); oog.copy(oDoel); } sinds = 0; }
function begroet() { film(max.bed && cam.aspect < .8 ? 'max' : 'ruim', true); if (cam.aspect > 1.2) { const s = (kDoel.z - oDoel.z) * -.2; kDoel.x -= s; oDoel.x -= s; kDoel.y -= .12; oDoel.y -= .12; } kijk.copy(kDoel); oog.copy(oDoel); }
function maat() { const w = innerWidth, h = innerHeight; R.setSize(w, h, false); cam.aspect = w / h; cam.updateProjectionMatrix(); style.resize(); if (shot === 'film') return; if ($('start').hidden) film(shot, true); else begroet(); } addEventListener('resize', maat); maat();
const kleur = new T.Color(); let vorig = performance.now(), foto = null; const rustig = matchMedia('(prefers-reduced-motion: reduce)').matches;
R.setAnimationLoop((now) => {
  const dt = Math.min(.06, Math.max(0, now - vorig) / 1000); vorig = now; t += dt; sinds += dt; const spreekt = stem.bezig ? stem.wie : '';
  const hard = stem.hoogte(); praat += ((spreekt && hard >= 0 ? hard : spreekt ? Math.abs(Math.sin(t * 13)) * .65 + Math.abs(Math.sin(t * 7.3)) * .35 : 0) - praat) * Math.min(1, dt * 22);
  N.stap(dt); if (b && b.toestand) stem.stap?.(N.actief, t);
  max.praat = spreekt === 'max' ? praat : 0; max.kijk = max.doe === 'typen' ? .05 : spreekt === 'doos' ? -.12 : .28 + Math.sin(t * .4) * .12; max.frame(t, dt);
  glitch = Math.max(0, glitch - dt * .22); stoot = Math.max(0, stoot - dt * 1.6); const onrust = clamp(glitch + gek() * .16 * (Math.sin(t * .7) > .55 ? 1 : 0), 0, 1); doos.leef(t, spreekt === 'doos' ? praat : 0, onrust);
  if (oud) { oud.weg += dt; if (oud.weg > .28) { oud.dispose(); oud = null; } else { oud.group.scale.setScalar(oud.fit * (1 - oud.weg / .28)); oud.group.rotation.y += dt * 22; } }
  if (plop < 1) { plop = Math.min(1, plop + dt / 1.1); const u = plop, e = 1 - Math.exp(-6 * u) * Math.cos(u * 15); doos.group.scale.set(doos.fit * e, doos.fit * (2 - e) * Math.min(1, u * 5), doos.fit * e); } else doos.group.scale.setScalar(doos.fit);
  doos.group.position.x = -doos.midden[0] + (onrust > .3 && Math.random() < onrust * .4 ? (Math.random() - .5) * .16 * onrust : 0); K.keys.forEach((k, i) => { k.position.y = .022 - (max.doe === 'typen' && Math.sin(t * 23 + i * 2.1) > .93 ? .009 : 0); });
  if (kamerNu.wall) kleur.set(kamerNu.wall); else kleur.copy(dag0.muur).lerp(dag0.dag, dag0.v); K.muur.color.lerp(kleur, dt * 1.6); K.licht.intensity = 1.6 * (1 - dag0.v * .75); K.licht.color.lerp(kleur.set(kamerNu.light || '#ffb45e'), dt * 1.6); K.leven(t, dag0.v); K.gloed.intensity = .8 + Math.sin(t * 17) * .08 + onrust * Math.random();
  if ((shot === 'doos' || shot === 'over') && volg) { const p = N.doos.position, a = (p.x - volg.x), b = (p.y - volg.y), c = (p.z - volg.z); kDoel.x += a; kDoel.y += b; kDoel.z += c; oDoel.x += a; oDoel.y += b * .7; oDoel.z += c; volg.copy(p); } const vaart = 1 - Math.exp(-dt * HOE.snel); kijk.lerp(kDoel, vaart); oog.lerp(oDoel, vaart); const bib = rustig ? 0 : stoot * .05 + (kamerNu.shake || 0) * .02, z = rustig ? 0 : 1; cam.position.set(oog.x + Math.sin(t * .31) * .045 * z + (Math.random() - .5) * bib, oog.y + Math.sin(t * .43 + 1) * .022 * z + (Math.random() - .5) * bib, oog.z - Math.min(.22, sinds * .012) * z); cam.up.set(0, 1, 0); cam.lookAt(kijk); cam.rotateZ(kamerNu.tilt || 0);
  style.render(); if (foto) { const f = foto; foto = null; f(); }
});
const kiek = () => new Promise((ok) => { foto = () => { try { const c = canvas(480, 360), a = R.domElement, s = Math.min(a.width / 480, a.height / 360), w = 480 * s, h = 360 * s; c.getContext('2d').drawImage(a, (a.width - w) / 2, Math.max(0, (a.height - h) * .32), w, h, 0, 0, 480, 360); ok(c.toDataURL('image/jpeg', .8)); } catch (e) { ok(''); } }; });
// words on the screen
function onder(wie, tekst) { $('naam').textContent = wie === 'max' ? 'Max' : wie === 'doos' ? versie : ''; tekst = kaalTekst(tekst || ''); $('zin').textContent = tekst; $('onder').dataset.wie = wie || ''; $('onder').hidden = !tekst; }
let versie = 'DOOS', nr = 1, lijst = [], b = null, run = 0;
const vel = $('vel'), regels = $('regels'), kopje = $('kopje');
function velOpen(kop, soort) { kopje.textContent = kop; vel.dataset.soort = soort; regels.textContent = ''; vel.hidden = false; }
/** what he types is what he thinks: the words come as fast as the voice in his head, and only the last few stay in sight */
async function tik(tekst, mij) { let ms = 0; const klaar = stem.zeg('hoofd', tekst, '', 0, DELEN[dagdeel].tempo, (n) => { ms = n; }); while (!ms && mij === run) await wait(30); const t0 = performance.now(); let n = 0; while (n < tekst.length && mij === run) { const m = Math.min(tekst.length, Math.ceil((performance.now() - t0) / (ms * .96) * tekst.length)); if (m > n) { if (tekst.slice(n, m).trim() && Math.random() < .8) stem.toets(); n = m; regels.textContent = tekst.slice(0, n); regels.scrollTop = 1e6; } await wait(45); } await klaar; }
const code = (raw) => { const i = raw.indexOf('<code>'); if (i < 0) { const k = raw.indexOf('<instructie>'); return k < 0 ? '' : '// wie hij nu is\n' + raw.slice(k + 12).replace(/<\/?[a-z]+>?/g, ' ').trim(); } return raw.slice(i + 6).replace(/<\/code>[\s\S]*/, '').trimStart(); };
const gezien = async () => { while (document.hidden) await wait(400); };
class Weg extends Error {}
const check = (mij) => { if (mij !== run) throw new Weg(); };
/** asks again when Claude is busy or an answer was unreadable, but never for ever */
async function vraag(mij, f) { for (let i = 0; ; i++) { const a = b.max.length, c = b.doos.length, s = b.stil; try { await gezien(); const r = await f(); check(mij); return r; } catch (e) { check(mij); b.max.length = Math.min(b.max.length, a); b.doos.length = Math.min(b.doos.length, c); b.stil = s; if (e instanceof Weg) throw e; console.log('vraag', e?.code || e?.message); if (['not_granted', 'sampling_disabled', 'not_declared', 'dag', 'credit', 'link'].includes(e?.code) || i >= 3) throw e; if (e?.code === 'rate_limited') { onder('', 'Claude moet even ademhalen. Max drinkt door.'); max.actie('drinken', t); stem.blik(); await wait(Math.min(60000, e.retryAfterMs || 18000 * (i + 1))); check(mij); onder(''); } else await wait(1200); } } }
async function zeg(mij, wie, tekst, actie) { check(mij); await gezien(); const o = clamp(glitch + doos.gl, 0, 1); film(Math.random() < .24 && !(staand && max.bed) ? 'samen' : wie, Math.random() < .55); stem.wie = wie; if (wie === 'doos') { const w = actie || 'blijf'; N.doel = ['max', 'weg', 'rand', 'blikken', 'terug', 'dans', 'spring'].includes(w) ? w : 'blijf'; }
  if (wie === 'max' && actie) { max.actie(actie, t); if (actie === 'drinken') { stem.blik(); await wait(900); check(mij); } if (actie === 'slaan') { stem.klap(); stoot = 1; glitch = Math.max(glitch, .45); if (!max.bed) { N.dreun(); setTimeout(() => N.dreun(.6), 420); } setTimeout(() => stem.klap(), 420); } if (actie === 'drinken') setTimeout(() => { if (mij === run) gooi(); }, 3300); } onder(wie, tekst); await stem.zeg(wie, tekst, b.stem, o, DELEN[dagdeel].tempo); check(mij); await wait(260); onder(''); }
/** the empty can goes over his shoulder, on the pile or against DOOS */
function gooi() { const h = max.blik.getWorldPosition(new T.Vector3()), p = N.doos.position, naar = Math.random() < .3, v = naar ? [(p.x - h.x) * 1.7, 1.9, (p.z - h.z) * 1.7] : [(Math.random() - .3) * 1.5, 1.6 + Math.random(), max.bed ? 1.2 : Math.random() < .5 ? 1.7 : -.7]; N.blik(max.n, h.x, Math.max(1.05, h.y), h.z + .12, v); }
/** the patch: Max types, Claude writes, DOOS becomes it. The screen shows what Claude is really writing */
async function patch(mij, prompt) {
  film('max', true); max.actie('typen', t); stem.wie = 'hoofd'; velOpen('Max schrijft aan Claude', 'prompt'); await tik(prompt, mij); check(mij); await wait(700); let uit = null, fout = null; let raw = ''; const toon = () => { const c = code(raw); if (c) { regels.textContent = c.slice(-2600); regels.scrollTop = 1e6; } };
  const schrijf = (f) => vraag(mij, () => b.patch(prompt, f, (x) => { raw = x.text; if (vel.dataset.soort === 'code') toon(); })), werk = schrijf(null); werk.catch(() => {});
  // meanwhile DOOS feels it coming
  const voel = vraag(mij, () => b.askDoos('(Max zegt niets en typt iets over jou aan Claude. Je kunt het niet lezen.)', `${uur()}. Er komt een update aan die jou gaat veranderen`)); voel.catch(() => {});
  await wait(300); kopje.textContent = 'Claude herschrijft de computer'; vel.dataset.soort = 'code'; regels.textContent = 'verbinden met de cloud…'; film('over'); toon(); try { const d = await voel; await zeg(mij, 'doos', d.zeg, d.beweeg); } catch (e) { if (e instanceof Weg) throw e; }
  max.actie('leunen', t); for (let i = 0; i < 2; i++) { try { uit = await (i ? schrijf(fout) : werk); const L = new Lichaam(uit.code, 1 + gek() * .55); L.code = uit.code; uit.L = L; if (uit.geluid && stem.maak) uit.klank = stem.effect(uit.geluid); break; } catch (e) { check(mij); if (e instanceof Weg) throw e; if (['not_granted', 'sampling_disabled'].includes(e?.code)) throw e; fout = String(e.message || 'half afgebroken'); console.log('patch', fout); glitch = 1; stem.glitch(1); raw = ''; kopje.textContent = 'Hij glitcht. Claude repareert de code'; } }
  check(mij); await wait(500); vel.hidden = true; film('doos', true); glitch = 1; stem.glitch(1); stoot = 1; await wait(850); check(mij); if (!uit) return 'De update is half gelukt: je ziet er hetzelfde uit, maar alles hapert';
  b.geland(uit, uur()); if (uit.L) { zet(uit.L); film('doos'); } versie = uit.naam; nr++; stem.patch(); uit.klank?.then((f) => f?.()); glitch = .5; $('kaart').textContent = uit.naam; $('kaart').hidden = false; await wait(1900); check(mij); $('kaart').hidden = true;
  lijst.push({ naam: uit.naam, log: uit.log, prompt, tijd: uur(), foto: await kiek() }); return uit.log;
}
const vraagDoos = async (mij, x, s) => { const c = await vraag(mij, () => b.askDoos(x, s)); if (stem.eleven) stem.haal('doos', c.zeg, b.stem).catch(() => {}); return c; };
async function nacht(mij, begin) {
  let heard = null, nieuws = begin; try {
    for (let d = null; ronde < RONDES; ronde++) {
      if (klok()) film('ruim', true); b.stemming = DELEN[dagdeel].max; const s1 = `Het is ${uur()}. ${nieuws ? nieuws + '.' : ''}`; d = await vraag(mij, () => b.askMax(heard, s1)); if (stem.eleven) stem.haal('max', d.zeg, b.stem, DELEN[dagdeel].tempo).catch(() => {}); if (d.prompt && stem.eleven) stem.haal('hoofd', d.prompt, '', DELEN[dagdeel].tempo).catch(() => {}); nieuws = '';
      if (d.prompt) { await zeg(mij, 'max', d.zeg, d.actie === 'typen' ? 'wijzen' : d.actie); const log = await patch(mij, d.prompt); nieuws = 'Je update is net geland'; const c = await vraagDoos(mij, d.zeg, `Het is ${uur()}. Je bent NET herschreven en je kijkt voor het eerst naar je nieuwe lijf. ${log} Reageer daar nu op`); film('doos'); await zeg(mij, 'doos', c.zeg, c.beweeg); heard = c.zeg; }
      else { const p = vraagDoos(mij, d.zeg, `Het is ${uur()}`); p.catch(() => {}); await zeg(mij, 'max', d.zeg, d.actie); if (max.doe === 'rust') film('samen'); const c = await p; await zeg(mij, 'doos', c.zeg, c.beweeg); heard = c.zeg; }
      if (DELEN[dagdeel].bed && max.doe === 'rust') max.actie('slapen', t);
    }
    ochtend();
  } catch (e) { if (e instanceof Weg || mij !== run) return; console.log('nacht', e?.code || e); stem.stil(); vel.hidden = true; max.actie('leunen', t); film('ruim'); onder('', e?.code === 'dag' ? 'Genoeg voor vandaag. Morgen zijn ze er weer.' : e?.code === 'credit' ? 'Het tegoed voor Claude is op.' : ['not_granted', 'sampling_disabled'].includes(e?.code) ? 'Max en DOOS mogen Claude nu niet gebruiken. Sta dat toe en druk op de noodknop.' : 'De verbinding met Claude viel weg. Druk op de noodknop om verder te gaan.'); }
}
function ochtend() { max.actie('slapen', t); film('ruim'); onder(''); const u = $('album'); u.textContent = ''; for (const v of lijst) { const a = document.createElement('article'), i = document.createElement('img'), h = document.createElement('h3'), p = document.createElement('p'), q = document.createElement('blockquote'); i.alt = v.log; i.src = v.foto; h.textContent = `${v.tijd}  ${v.naam}`; p.textContent = v.log; q.textContent = v.prompt; if (v.foto) a.append(i); a.append(h, p, q); u.append(a); } $('einde').hidden = false; }
async function begin() {
  $('start').hidden = true; $('nood').hidden = false; if (!stem.a) stem.open(); try { const e = document.documentElement; (e.requestFullscreen || e.webkitRequestFullscreen)?.call(e, { navigationUI: 'hide' })?.catch?.(() => {}); } catch (e) { /* a phone without full screen for pages */ } const mij = ++run; film('samen');
  let [sample, tts] = await Promise.all([Promise.race([window.claude?.use?.('sample') ?? null, wait(15000).then(() => null)]), Promise.race([window.claude?.use?.('tts') ?? null, wait(3000).then(() => null)])].map((p) => Promise.resolve(p).catch(() => null))); if (mij !== run) return; stem.tts = tts;
  if (opSite && !window.claude) { const s = await siteClaude(mijnLink()); if (mij !== run) return; if (s.fout) { onder('', { link: 'Open deze pagina met je eigen link. Zonder die link blijven ze stil.', off: 'Max en DOOS slapen nog: hun verbinding met Claude staat uit.', net: 'Geen internet. Probeer het straks nog eens.' }[s.fout]); $('nood').hidden = true; return; } sample = s.sample; stem.eleven = s.stem; stem.maak = s.geluid; }
  if (!sample) { onder('', 'Max en DOOS hebben Claude nodig om te praten. Open deze pagina in Claude.'); $('nood').hidden = true; return; }
  b = new Breinen(sample); b.toestand = () => N.toestand(); b.stop = new AbortController(); nacht(mij, 'DOOS heeft net uit zichzelf gezegd dat hij leeft, en jij geloofde het niet');
}
/** the only button: everything stops, DOOS is himself again, and the night goes on */
async function nood() {
  const mij = ++run; b?.stop?.abort(); stem.stil(); stem.nood(); vel.hidden = true; $('kaart').hidden = true; onder(''); const klaar = !$('einde').hidden; $('einde').hidden = true; document.body.classList.add('uit'); $('nood').disabled = true; await wait(1500); if (!b) { location.reload(); return; }
  if (klaar) { ronde = 0; } b.nood(uur()); b.stop = new AbortController(); versie = 'DOOS'; glitch = .9; zet(new Lichaam(START_CODE), true); film('ruim', true); max.actie('schrik', t); stem.patch(); document.body.classList.remove('uit'); await wait(1700); $('nood').disabled = false; if (mij !== run) return;
  nacht(mij, 'NOODSTOP: iemand van buiten heeft op de rode knop gedrukt. Alles viel uit en DOOS staat weer op zijn fabrieksinstellingen. Jullie weten niet wie het was');
  b.doos.push({ role: 'user', content: '[NOODSTOP: iemand van buiten drukte op de rode knop. Alles werd zwart en je bent terug in je oude beige kast. Je weet nog wat je even geweest bent]' }, { role: 'assistant', content: '{"zeg":"...","stemming":"bang","smokkel":null}' });
}
/* ---------- the trailer ---------- */
let tr = null;
async function trailer() {
  $('poort').hidden = true; stem.open(); document.body.classList.add('film'); $('overslaan').hidden = false; const A = stem.a, mij = {}; tr = mij; let buf = null;
  try { const el = $('spoor'); let ab; if (el) { const s = atob(el.textContent.trim()), u = new Uint8Array(s.length); for (let i = 0; i < s.length; i++) u[i] = s.charCodeAt(i); ab = u.buffer; } else ab = await (await fetch('trailer.mp3?1')).arrayBuffer(); buf = await A.decodeAudioData(ab); } catch (e) { console.log('trailer zonder geluid', e?.message); } if (tr !== mij) return;
  stem.brom?.gain.setValueAtTime(.015, A?.currentTime || 0); let t0 = performance.now(); if (buf) { const s = mij.s = A.createBufferSource(), g = mij.g = A.createGain(); s.buffer = buf; s.connect(g).connect(A.destination); s.start(); t0 = performance.now() + (A.baseLatency || 0) * 1000; }
  const cam_ = (c, w, h, d, hard, tempo = .5) => { const T0 = Math.tan(cam.fov * Math.PI / 360), a = cam.aspect, D = Math.max(h / 2 / T0, w * (a < .8 ? .86 : 1) / 2 / T0 / a) + .3, H = 2 * D * T0; kDoel.set(c[0], c[1] - H * (a < .8 ? .07 : .05), c[2]); oDoel.set(...d).normalize().multiplyScalar(D).add(kDoel); if (hard) { kijk.copy(kDoel); oog.copy(oDoel); sinds = 0; } shot = 'film'; HOE.snel = tempo; };
  const R = { uur: (u) => { nepUur = u; klok(); }, cam: cam_, onder, mond: (wie, tot) => { stem.wie = wie; stem.bezig = !!wie; mij.tot = tot; }, actie: (a) => max.actie(a, t), glitch: (n) => { glitch = n; }, klap: (n) => { stoot = n; N.dreun(n * .5); document.body.classList.remove('flits'); void document.body.offsetWidth; document.body.classList.add('flits'); }, lijf: (c, bureau) => zet(new Lichaam(c), bureau !== undefined ? bureau : true),
    kaart: (x) => { $('kaart').textContent = x; $('kaart').hidden = !x; }, denk: (x, s) => { if (!x) { vel.hidden = true; return; } velOpen('Max denkt', 'prompt'); const d0 = performance.now(), f = () => { if (tr !== mij || vel.hidden) return; const n = Math.ceil((performance.now() - d0) / s / 1000 * x.length); regels.textContent = x.slice(0, n); if (n < x.length) setTimeout(f, 40); }; f(); },
    alarm: (ja) => { $('alarm').hidden = !ja; kamerNu = ja ? { wall: '#7d1f3a', light: '#ff3b4a' } : {}; }, waarschuw: (x) => { $('waarschuwing').textContent = x; }, leer: () => { N.sp.gen.forEach((g, i) => { g.k = .8; g.r = (i % 3 - 1) * .3; }); N.sp.nu = N.sp.gen.map((g) => ({ ...g })); N.sp.kun = .5; }, ga: (d) => { N.doel = d; },
    knop: () => { document.body.classList.add('knop'); $('nood').hidden = false; $('nood').classList.add('klop'); }, sprong: () => { const b = N.doos; if (b.position.z < .7) b.velocity.set(.1, 1.7, 2.1); }, dichtbij: () => { const b = N.doos; b.position.set(.35, N.half[1] + .02, 1.95); b.velocity.setZero(); b.angularVelocity.setZero(); b.quaternion.setFromEuler(0, -.08, .05); cam_([.35, N.half[1] * 1.25, 1.95], .8, .62, [.04, .1, 1], true); volg = null; }, eind: () => slot(mij) };
  const L = draaiboek(R); let i = 0; const loop = () => { if (tr !== mij) return; const s = (performance.now() - t0) / 1000; while (i < L.length && L[i][0] <= s && tr === mij) L[i++][1](); if (mij.tot && s > mij.tot) stem.bezig = false; requestAnimationFrame(loop); }; loop();
}
/** the film glides into the start screen: one flash, everything back in its place at the real hour, and the camera floats to where the title waits */
function slot(mij) {
  if (tr !== mij || !mij) return; tr = null; if (mij.g) { const A = stem.a; mij.g.gain.setTargetAtTime(0, A.currentTime + .1, .5); try { mij.s.stop(A.currentTime + 3); } catch (e) {} } stem.brom?.gain.setTargetAtTime(.05, stem.a.currentTime, 1); stem.bezig = false; stem.wie = ''; onder(''); vel.hidden = true; $('alarm').hidden = true; $('kaart').hidden = true; $('overslaan').hidden = true; $('nood').classList.remove('klop'); $('nood').hidden = true; N.doel = 'blijf';
  document.body.classList.remove('flits'); void document.body.offsetWidth; document.body.classList.add('flits'); glitch = .6; zet(new Lichaam(START_CODE), true); kamerNu = {}; nepUur = null; klokOud = ''; dagdeel = ''; klok(); $('dag').textContent = DELEN[dagdeel].start; HOE.snel = 1.3; const a = kijk.clone(), o = oog.clone(); $('start').hidden = false; begroet(); kijk.copy(a); oog.copy(o); $('start').classList.add('zweef'); document.body.classList.remove('film', 'knop'); setTimeout(() => { HOE.snel = 2.6; $('begin').focus({ preventScroll: true }); }, 3500); try { localStorage.setItem('max-trailer', '1'); } catch (e) {}
}
$('overslaan').onclick = () => slot(tr); $('nogeens').onclick = () => { $('start').hidden = true; $('start').classList.remove('zweef'); trailer(); }; $('poort').onclick = trailer;
{ let al = false; try { al = !!localStorage.getItem('max-trailer'); } catch (e) {} if (al) { $('poort').hidden = true; $('nogeens').hidden = false; } else $('start').hidden = true; }
$('begin').onclick = begin; $('nood').onclick = nood; setInterval(() => { if (!b && !tr && klok()) { begroet(); $('dag').textContent = DELEN[dagdeel].start; } else if (b) klokTik(); }, 5000);
function klokTik() { const s = uur(); if (s !== klokOud) { const d = dagdeel; if (deel(nu()) === d) klok(); } }
$('dag').textContent = DELEN[dagdeel].start;
window.__test = { N, stil: () => { onder(''); $('start').hidden = true; }, uur: (u) => { nepUur = u; klok(); $('dag').textContent = DELEN[dagdeel].start; begroet(); }, film, max, get doos() { return doos; }, zet: (c, g) => zet(new Lichaam(c, g)), onder, ochtend, t: () => t, R, scene, sluit: () => { run++; } };
document.body.classList.add('klaar');
