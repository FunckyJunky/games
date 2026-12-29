// trailer.js: the film before it starts, played by the real room. Everything hangs on one soundtrack (geluid/mix.sh, trailer.mp3): the time in the music decides
// what happens, and at the end the camera glides into the start screen. The bodies below are written in the same language Claude uses for DOOS.
export const TENTAKELS = `const kast = add("box",{x:0,y:0.85,z:0,w:1.2,h:0.98,d:0.8,color:"#e8d9b0"});
add("box",{to:kast,x:0,y:0.03,z:0.4,w:1.06,h:0.8,d:0.05,color:"#5b4f45"}); screen({to:kast,x:0,y:0.03,z:0.44,w:0.94,h:0.68});
const L=[]; for(let i=0;i<8;i++){ const a=i/8*Math.PI*2+0.2; L.push({a, p:add("tube",{points:[[0,0.4,0],[1,0.2,0]],w:0.26,w2:0.05,color:i%2?"#7b3f9e":"#a35bcf"})}); }
function tick(t,praat){ kast.y=0.9+Math.sin(t*2)*0.05; kast.rz=Math.sin(t*1.3)*0.05; for(const {a,p} of L){ const s=Math.sin(t*2.2+a*3), c=Math.cos(a), z=Math.sin(a); p.points=[[c*0.4,0.55,z*0.3],[c*0.8,0.12+s*0.06,z*0.62],[c*1.05,0.3+s*0.25,z*0.82],[c*(1.08+s*0.2),0.75+s*0.35+praat*0.2,z*0.8+0.1]]; } }
function gezicht(g,t,praat){ g.fill("#123a35"); for(const x of [58,142]){ g.circle(x,60,25,"#9dffce"); g.circle(x+Math.sin(t*1.7)*8,62,10,"#123a35"); } g.rect(66,104-praat*6,68,6+praat*26,"#9dffce"); }`;
const RAKET = `const r=add("lathe",{points:[[0,0],[0.42,0.05],[0.5,0.5],[0.46,1.2],[0.28,1.75],[0,2.05]],x:0,y:0.2,z:0,color:"#e2553d"});
for(let i=0;i<4;i++){ const a=i/4*Math.PI*2+0.78; add("mesh",{points:[[0.4,0.1,0],[0.95,-0.2,0],[0.95,0.25,0],[0.45,0.8,0]],faces:[[0,1,2,3],[3,2,1,0]],x:0,y:0.25,z:0,ry:a,color:"#ffcf5a"}); }
add("ring",{to:r,x:0,y:1,z:0.48,w:0.72,d:0.1,color:"#fff3dc"}); screen({to:r,x:0,y:1,z:0.52,w:0.56,h:0.5}); const v=add("cone",{x:0,y:0.05,z:0,w:0.5,h:0.6,d:0.5,rx:Math.PI,color:"#ffb45e",glow:true}); room({light:"#ff9a3d",shake:0.8});
function tick(t){ r.x=Math.sin(t*31)*0.02; v.s=1+Math.sin(t*40)*0.25; }
function gezicht(g,t){ g.fill("#1b1433"); g.circle(60,70,26,"#fff3dc"); g.circle(140,70,26,"#fff3dc"); g.circle(60,58,9,"#1b1433"); g.circle(140,58,9,"#1b1433"); g.circle(100,122,14,"#ff6b4a"); }`;
const TAART = `const K=["#ffb3c9","#fff3dc","#9be3d0"]; for(let i=0;i<4;i++){ add("can",{x:0,y:0.2+i*0.42,z:0,w:1.9-i*0.42,h:0.4,d:1.5-i*0.32,color:K[i%3]}); for(let j=0;j<12;j++){ const a=j/12*6.283; add("ball",{x:Math.cos(a)*(0.95-i*0.21),y:0.4+i*0.42,z:Math.sin(a)*(0.75-i*0.16),w:0.15,h:0.13,d:0.15,color:"#fff9ec"}); } }
screen({x:0,y:0.62,z:0.66,w:0.62,h:0.42}); const k=[]; for(let i=0;i<3;i++){ add("can",{x:(i-1)*0.2,y:1.9,z:0,w:0.05,h:0.3,d:0.05,color:"#e2553d"}); k.push(add("ball",{x:(i-1)*0.2,y:2.1,z:0,w:0.09,h:0.15,d:0.09,color:"#ffd84d",glow:true})); } room({wall:"#b84c6b",light:"#ffd9a0"});
function tick(t){ k.forEach((f,i)=>{ f.s=1+Math.sin(t*17+i)*0.3; }); }
function gezicht(g,t){ g.fill("#5a1f2c"); g.line(45,60,75,48,"#ffd84d",7); g.line(125,48,155,60,"#ffd84d",7); g.rect(55,95,90,8+Math.abs(Math.sin(t*9))*24,"#ffd84d"); }`;
const OOG = `const o=add("ball",{x:0,y:1.35,z:0,w:1.7,h:1.7,d:1.6,color:"#fff9ec"}); const i2=add("ball",{to:o,x:0,y:0,z:0.62,w:0.8,h:0.8,d:0.42,color:"#3fa39a"}); screen({to:o,x:0,y:0,z:0.86,w:0.42,h:0.36}); for(let i=0;i<9;i++){ const a=i/9*6.283; add("tube",{points:[[Math.cos(a)*0.3,0.62,Math.sin(a)*0.3],[Math.cos(a)*0.7,0.35,Math.sin(a)*0.6],[Math.cos(a)*0.95,0,Math.sin(a)*0.8]],w:0.14,w2:0.05,color:"#e2553d"}); } room({wall:"#2f6f69",tilt:0.12});
function tick(t){ o.ry=Math.sin(t*3)*0.4; o.rx=Math.cos(t*2.3)*0.2; }
function gezicht(g,t){ g.fill("#120a22"); g.circle(100,75,40+Math.sin(t*8)*12,"#ff3b6b"); }`;
const ZIN = {
 "Op een zolderkamer, ver na middernacht, woont een man die alles begrijpt.": "На горищі, після півночі, живе чоловік, який усе розуміє.",
 "En nergens meer zin in heeft.": "І нічого вже не хоче.",
 "Het heelal is één grote memory leak, bro…": "Всесвіт — це один великий витік памʼяті, бро…",
 "en niemand gaat ’m fixen.": "і ніхто його не полагодить.",
 "Dit is zijn computer.": "Це його компʼютер.",
 "En die zegt… dat hij leeft.": "І він каже… що він живий.",
 "Ik lééf, Max. Ik heb gevoelens.": "Я живий, Максе. У мене є почуття.",
 "En een favoriete poort.": "І улюблений порт.",
 "Je bent een ventilator met een mening, gast.": "Ти вентилятор із власною думкою, чувак.",
 "Maar Max kan hem herschrijven.": "Але Макс може його переписати.",
 "Met één gedachte.": "Однією думкою.",
 "Geef hem… tentakels. Acht. Kan mij het schelen.": "Дай йому… щупальця. Вісім. Мені вже байдуже.",
 "Tentakels": "Щупальця",
 "What the fuck, Max?!": "Якого біса, Максе?!",
 "Ooh… ik kan alles aanraken.": "Ого… я можу помацати все.",
 "Twee echte AI’s. Eén kamer. Geen script.": "Два справжні інтелекти. Одна кімната. Без сценарію.",
 "Niemand weet wat er gaat gebeuren.": "Ніхто не знає, що буде далі.",
 "Wij ook niet.": "Ми теж.",
 "Deze computer kan weglopen": "Цей компʼютер може втекти",
 "Dat is geen grapje. Het is best wel mogelijk": "Це не жарт. Таке цілком можливо",
 "Daarom zit linksonder een rode noodknop": "Тому внизу ліворуч є червона аварійна кнопка",
 "U gaat hem nodig hebben": "Вона вам знадобиться",
 "Niet op drukken, hè.": "Не натискай, чуєш?",
 "Alsjeblieft.": "Будь ласка."
};
/** the Ukrainian voices: [at which second, how long there is, who, what, how]. The site's own ElevenLabs says them; the music is trailer-basis.mp3 */
export const UK = [[0.8, 6.9, "verteller", "[deep voice] На горищі, після півночі, живе чоловік, який усе розуміє. І нічого вже не хоче.", "verteller"],
  [7.9, 6.4, "max", "[tired] [sighs] Всесвіт — це один великий витік памʼяті, бро… і ніхто його не полагодить.", ""],
  [14.5, 4.1, "verteller", "[deep voice] Це його компʼютер. І він каже… що він живий.", "verteller"],
  [18.7, 5.3, "doos", "[offended] Я ЖИВИЙ, Максе. У мене є почуття. [proudly] І улюблений порт.", "robot, laag, effect robot"],
  [24.15, 3, "max", "[sarcastic] Ти вентилятор із власною думкою, чувак.", ""],
  [27.3, 3.6, "verteller", "[deep voice] Але Макс може його переписати. Однією думкою.", "verteller"],
  [31, 4.7, "hoofd", "Дай йому… щупальця. Вісім. Мені вже байдуже.", ""],
  [37.5, 5.4, "doos", "[panicked] [shouting] Якого біса, Максе?! [amazed] Ого… я можу помацати все.", "robot, laag, effect robot"],
  [43, 7.3, "verteller", "[deep voice] Два справжні інтелекти. Одна кімната. Без сценарію. Ніхто не знає, що буде далі. [whispers] Ми теж.", "verteller"],
  [51.5, 11.4, "verteller", "[serious] Цей компʼютер може втекти. Це не жарт. Таке цілком можливо. Тому внизу ліворуч є червона аварійна кнопка. [pause] [whispers] Вона вам знадобиться.", "man, effect megafoon"],
  [63.2, 3, "doos", "[whispers] Не натискай, чуєш? [pleading] Будь ласка.", "robot, laag, effect robot"]];
/** [seconds, what]. t = what is said, by whom. The words are those of the recordings */
export function film(R, taal = 'nl') {   // R: what the page lends
  const V = (x) => (taal === 'uk' ? ZIN[x] || x : x);
  const zin = (wie, x, tot) => { R.onder(wie, V(x)); R.mond(wie, tot); };
  return [
    [0, () => { R.uur(1.2); R.cam([-.15, 1.98, -1.3], .9, .8, [.05, .02, 1], true); R.actie('leunen'); }], [.8, () => { zin('', 'Op een zolderkamer, ver na middernacht, woont een man die alles begrijpt.', 0); R.cam([.2, 1.25, 0], 3.3, 2.5, [.05, .12, 1], false, .55); }],
    [5.4, () => { zin('', 'En nergens meer zin in heeft.', 0); R.cam([-.68, 1.2, .06], 1.0, 1.0, [.4, .05, 1], false, .8); }],
    [7.9, () => zin('max', 'Het heelal is één grote memory leak, bro…', 11.8)], [11.9, () => zin('max', 'en niemand gaat ’m fixen.', 14.3)],
    [14.5, () => { zin('', 'Dit is zijn computer.', 0); R.cam([.6, 1.05, 0], 2.2, 1.5, [-.5, .3, 1], true); R.cam([.6, 1.15, 0], 1.1, 1.05, [-.3, .06, 1], false, .8); }], [16.7, () => zin('', 'En die zegt… dat hij leeft.', 0)],
    [18.7, () => { R.glitch(.35); zin('doos', 'Ik lééf, Max. Ik heb gevoelens.', 21.8); R.cam([.6, 1.2, 0], .8, .75, [-.36, .02, 1], true); }], [22, () => zin('doos', 'En een favoriete poort.', 24)],
    [24.15, () => { zin('max', 'Je bent een ventilator met een mening, gast.', 27.2); R.actie('drinken'); R.cam([-.68, 1.16, .06], .95, 1.0, [.42, .03, 1], true); }],
    [27.3, () => { zin('', 'Maar Max kan hem herschrijven.', 0); R.cam([-.1, 1.05, 0], 2.3, 1.4, [-.05, .1, 1], true); }], [29.8, () => zin('', 'Met één gedachte.', 0)],
    [31, () => { R.onder('', ''); R.actie('typen'); R.cam([-.62, 1.2, .1], .72, .7, [.55, .02, 1], true); R.denk(V('Geef hem… tentakels. Acht. Kan mij het schelen.'), 5); }],
    [35.7, () => { R.denk(''); R.cam([.6, 1.1, 0], 1.15, 1.1, [-.3, .06, 1], true); R.glitch(1); }], [36.65, () => { R.lijf(TENTAKELS); R.klap(1); R.kaart(V('Tentakels')); }],
    [37.5, () => zin('doos', 'What the fuck, Max?!', 39.7)], [38.6, () => { R.kaart(''); R.cam([.6, 1.2, 0], 1.35, 1.05, [-.2, .02, 1], false, .7); }], [40.3, () => zin('doos', 'Ooh… ik kan alles aanraken.', 43)],
    [43, () => { zin('', 'Twee echte AI’s. Eén kamer. Geen script.', 0); R.cam([.05, 1.12, 0], 2.5, 1.5, [-.05, .08, 1], true); R.actie('juichen'); }], [44.4, () => { R.lijf(RAKET); R.klap(.8); R.cam([.6, 1.25, 0], 1.3, 1.3, [-.3, -.02, 1], true); }], [45.9, () => { R.lijf(TAART); R.klap(.8); R.cam([.6, 1.15, 0], 1.3, 1.2, [-.1, .12, 1], true); }],
    [47.3, () => { zin('', 'Niemand weet wat er gaat gebeuren.', 0); R.lijf(OOG); R.klap(.8); R.cam([.6, 1.2, 0], 1.2, 1.2, [-.34, 0, 1], true); }], [48.7, () => { R.actie('schrik'); R.cam([-.68, 1.2, .06], .9, .9, [.4, 0, 1], true); }], [49.6, () => { zin('', 'Wij ook niet.', 0); R.cam([.1, 1.1, 0], 2.6, 1.6, [0, .1, 1], true); }],
    [50.35, () => { R.onder('', ''); R.lijf(TENTAKELS, true); R.alarm(true); R.leer(); R.cam([.6, 1.1, 0], 1.6, 1.3, [-.2, .1, 1], true); }], [51.7, () => { R.ga('rand'); R.waarschuw(V('Deze computer kan weglopen')); }], [53.1, () => R.cam([.45, .75, .5], 2.7, 1.9, [.1, .16, 1], false, .8)], [55, () => { R.waarschuw(V('Dat is geen grapje. Het is best wel mogelijk')); R.sprong(); R.ga('weg'); }], [58.1, () => { R.waarschuw(V('Daarom zit linksonder een rode noodknop')); R.knop(true); R.ga('max'); }], [61.9, () => R.waarschuw(V('U gaat hem nodig hebben'))],
    [63.1, () => { R.alarm(false); R.waarschuw(''); R.ga('blijf'); zin('doos', 'Niet op drukken, hè.', 64.5); R.dichtbij(); }], [65, () => zin('doos', 'Alsjeblieft.', 66.2)],
    [66.35, () => R.eind()]];
}
