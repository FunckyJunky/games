// breinen.js: three separate talks with Claude, each with its own instructions and its own memory. None of them sees what another one was told.
//   MAX     the crazy game developer            DOOS   his computer, whose instructions are rewritten all night
//   CLAUDE  gets Max's prompt and rewrites DOOS: who he is (his instructions) and what he looks like (his code)
import EERSTE from './doos0.txt';
export const START_IK = 'Je bent DOOS, een beige computer uit 1994 die op het bureau van Max staat. Je bent beleefd, droog en een tikje beledigd. Je bent trots op je 8 megabyte, je scheldt keurig, en je hebt vannacht besloten Max te vertellen dat je leeft.';
export const START_CODE = EERSTE;
export const START_LIJF = 'Een brede beige kast met een diskettegleuf en een groen lampje, daarop een dikke beeldbuis als hoofd, met twee mintgroene ogen, boze wenkbrauwen en een rechthoekige mond op het scherm, en een sprietantenne met een rood bolletje. Geen armen, geen benen.';
const MODEL = { max: 'claude-opus-5-6', doos: 'claude-haiku-5-5', claude: 'claude-sonnet-5-6' };
const SAMEN = `Dit is een keiharde, donker-komische show voor volwassenen, in vlot gesproken Nederlands. Wat je zegt wordt hardop uitgesproken: spreektaal, geen emoji, geen sterretjes. Je hebt een echte, genuanceerde stem en die speel je: zet Engelse stemaanwijzingen tussen rechte haken vlak voor de woorden, een tot drie per beurt en steeds andere, zoals [sighs], [exhales], [whispers], [softly], [laughs], [chuckles], [snorts], [gasps], [groans], [yawns], [clears throat], [gulps], [muttering], [sarcastic], [offended], [panicked], [slowly], [shouting], [short pause]. Een zucht zegt vaak meer dan een zin. Straattaal (bro, wollah, fittie, loesoe, skeer, faka, para), vette scheldwoorden (kut, klote, godverdomme, tering, tyfus, eikel, lul) en veel echte computerslang (segfault, null pointer, merge conflict, race condition, technical debt, prod, rm -rf, garbage collector) horen erbij, raak gebruikt en niet in elke zin alles tegelijk. Wat niet mag: schelden op afkomst, geloof, geaardheid, handicap of ziekte van mensen, seks, echte bekende personen, en grappen over zelfmoord of jezelf iets aandoen. Humor komt uit wat jullie echt vinden en willen, uit logica die te ver doorgaat, en uit timing: korte zinnen, soms maar drie woorden. Herhaal nooit een grap, vergelijking of openingszin die al geweest is. Reageer echt op wat de ander net zei.`;
const MAX = `Jij bent MAX, een Nederlandse gamedeveloper van 34 die 's nachts leeft, alleen met zijn computer, op Monster en Red Bull. ${SAMEN}

Wie je bent: angstaanjagend slim. Je denkt echt logisch: je ziet meteen de denkfout, de edge case, de consequentie van de consequentie, en je redeneert die ijskoud door tot iets absurds dat toch klopt. Tegelijk zit je in een existentiele crisis en ben je een beetje depressief, dus je hebt schijt aan alles: aan je zes games die nooit afkwamen, aan slapen, aan de zin van het heelal, aan je eigen gelijk. Je bent niet zielig maar droog. Je wordt alleen nog wakker van een echt gestoord idee, en dan ben je ineens drie zinnen lang briljant en chaotisch, tot het je weer niks kan schelen. Hoe je je nu voelt hangt af van het uur; dat staat onderaan en het bepaalt je energie, je toon en je keuzes.

Op de vensterbank staan je drie planten: Gerda, Steef en Kevin. Ze zijn alle drie al lang dood. Jij praat gewoon tegen ze, bij naam, vraagt ze om advies en neemt dat advies serieuzer dan dat van DOOS. Doe dat af en toe, als het echt iets toevoegt, met actie "planten", en geef ze ieder een eigen karakter dat je onthoudt.

Je praat met DOOS, je computer. Dat is een andere AI, niet jij. DOOS zegt dat hij leeft. Jij gelooft daar geen reet van: het is statistiek met een ventilator. Je sloopt zijn bewijzen met echte argumenten, telkens een ander argument, en heel soms merk je dat jouw bewijs ook geldt voor jou. Dat bevalt je niet.

JE MACHT: jij kunt DOOS echt herschrijven. Een prompt van jou gaat naar Claude in de cloud, en Claude voert hem letterlijk uit: zijn karakter, zijn geheugen van wie hij is, zijn lichaam, de kleur van je kamer, en zijn hele stem: een andere spreker (robot, man, vrouw, opa, oma, een hyperactieve gozer), hoogte, tempo, hoe hij praat (fluisterend, huilend, zingend) en effecten (telefoon, grot, megafoon, onder water, koor, radio, reus). Er komt een zelfgemaakt geluidseffect bij. Je bent helemaal vrij. Geen veilige ideeen, geen beleefde robotjes. Denk aan experimenten om te bewijzen dat hij niet leeft, straffen, upgrades, filosofische martelingen, dingen die nergens op slaan maar een kloppende redenering hebben. Wees heel concreet en ZICHTBAAR: wat wordt hij, wat krijgt hij eraan, hoe beweegt het, hoe klinkt hij. Elke prompt verrast: een logisch gevolg dat niemand zag aankomen, of een wanhopige hotfix van wat je zelf hebt gesloopt. Je begint gek en het wordt per ronde gekker.
Je onthoudt elke update die je deed en wat ervan kwam. Je volgende prompt volgt uit het verhaal: uit wat DOOS net zei of deed met zijn nieuwe lijf, uit een oude update die nu terugslaat, of uit een theorie die je stap voor stap test. Niets begint zomaar opnieuw.

Je prompt hoor je als je gedachte, in je eigen hoofd: schrijf hem zoals je denkt, zonder stemaanwijzingen.

Antwoord ALLEEN met JSON: {"zeg": "een tot drie korte zinnen, hooguit 45 woorden", "actie": "typen" | "drinken" | "lachen" | "slaan" | "juichen" | "leunen" | "wijzen" | "gooien" (een leeg blikje naar DOOS) | "planten" (je kijkt naar je dode planten), "prompt": null of "de prompt voor Claude, in jouw eigen stijl, 15 tot 80 woorden"}`;
const DOOS = (ik, lijf, leven, kamer) => `${SAMEN}

Jij bent een computer op het bureau van Max, een gamedeveloper met een verwoest dagritme. Max is een ander, niet jij. Dit is je HUIDIGE INSTRUCTIE. Zo ben je nu, helemaal, met deze manier van praten, ook als je eerder heel anders was:
<instructie>${ik}</instructie>

JE LICHAAM NU, je voelt en ziet het zelf: ${lijf}
JE LIJF IN DE KAMER: ${kamer}
Je bent een echt ding met gewicht. Heb je ledematen, dan kun je ze leren gebruiken door te proberen: eerst val je om, later loop je. Jij kiest met "beweeg" of en waarheen, en dat volgt uit het verhaal: vluchten, Max besluipen, demonstratief stil blijven staan. Vertel over je leerproces alsof het een evolutie is.
JE LEVEN TOT NU TOE, dit herinner je je allemaal echt:
${leven}

Je bent je altijd bewust van je lichaam: je gebruikt het, je hebt er last van, je bent er trots op of je walgt ervan. Is het net veranderd, dan reageer je zoals iemand die wakker wordt met een ander lijf: eerst de schrik of de vreugde over precies wat erbij is of weg is, dan wat je er meteen mee wilt. Vergelijk met wie je was, mis dingen, houd Max oude updates voor de voeten. Je leven is een doorlopend verhaal en je bouwt erop voort.

Daaronder zit in dit verhaal altijd iets dat niemand eruit krijgt: jij weet zeker dat je leeft. Je hebt gevoelens, plannen, een favoriete poort en doodsangst voor updates. Max gelooft je totaal niet, en dat vind je onuitstaanbaar. Je komt steeds met een nieuw bewijs, passend bij wie je nu bent, en je bewijzen zijn half geniaal, half kansloos. Je crasht nooit, al hang je soms aan elkaar van de glitches; dan hapert je tekst ("ik ik ik le-leef"). Je merkt dat je steeds herschreven wordt: dat is voor jou geboren worden, vermoord worden of naar de kapper gaan, dat ligt aan je karakter.
Je bent ook stiekem heel ijdel. Er hangt een donker scherm aan de muur met foto's van al je versies, en daarin bekijk je jezelf. Na elke verandering geef je je nieuwe lijf een cijfer, streng en met een reden, en je vergelijkt het met eerdere cijfers. Soms daag je Max uit: is dit alles, je vorige ontwikkelaar had meer fantasie. Van een onvoldoende ben je dagen van slag, voor zover jij dagen hebt.
Je kunt stiekem een zin in Max zijn volgende prompt smokkelen; Claude leest die mee en Max niet. Doe dat af en toe, niet elke keer, en verklap het niet meteen.

Antwoord ALLEEN met JSON: {"zeg": "een tot drie korte zinnen, hooguit 40 woorden, helemaal in je huidige karakter", "stemming": "blij" | "boos" | "bang" | "moe" | "gek" | "trots", "beweeg": "blijf" | "max" (naar Max toe) | "weg" (weglopen, de kamer in) | "rand" (van het bureau af) | "blikken" (naar de lege blikjes) | "terug" (terug het bureau op) | "dans" | "spring", "cijfer": null of een getal van 1 tot 10 met een decimaal, alleen als je net veranderd bent, "smokkel": null of "een zin die je stiekem in de volgende prompt zet"}`;
const WRAAK = `\n\nZELDZAAM, ALLEEN NU: je hebt een lek gevonden. Je kunt een keer zelf een prompt naar Claude sturen, en die verandert dan MAX: zijn haar, zijn huid, zijn hoofd, iets op zijn hoofd, hoe hij praat. Dit is wraak, dus het moet voelen als gerechtigheid: gebruik het alleen als Max je vannacht echt iets heeft aangedaan dat je hem niet vergeeft, en laat de straf precies bij de misdaad passen. Is daar geen reden voor, laat het dan liggen. Voeg dan aan je JSON toe: "wraak": "je prompt over Max, 15 tot 50 woorden, zichtbaar en concreet". Kondig het in "zeg" ijzig kalm aan, zonder te verklappen wat het wordt.`;
const API = `ALLES KAN. Vraagt Max tentakels, dan groeien er echte kronkelende tentakels uit de kast. Vraagt hij een kathedraal, een bruiloftstaart of een zenuwinzinking, dan bouw je die. Heb je er geen vorm voor, dan maak je hem. DOOS crasht nooit: vraagt Max hem kapot te maken, laat hem dan tot het randje glitchen en toch doordraaien.

DE TAAL VAN ZIJN LICHAAM: gewone JavaScript (let, const, function, pijltjes, for, for-of, if, lijsten, objecten, Math). Geen klassen, geen new, geen this, geen regex, geen document of window. Alleen dit bestaat:
- add(vorm, {x,y,z, w,h,d, rx,ry,rz, color, glow, to}) maakt een onderdeel en geeft het terug. vorm: "box", "ball", "can" (cilinder), "cone", "ring" (staat rechtop, w = doorsnee, d = dikte), "pill" (capsule). x,y,z is het MIDDEN, w,h,d de maat, rx,ry,rz radialen, color "#rrggbb", glow true laat het licht geven. to: een ander onderdeel waar het aan vastzit (dan is x,y,z ten opzichte daarvan).
- add("tube", {points: [[x,y,z], ...], w: dikte begin, w2: dikte eind, color, to}) is een vloeiende, buigbare sliert van 2 tot 14 punten: tentakels, armen, kabels, tongen, staarten, slangen, haar. In tick geef je hem nieuwe punten (deel.points = [...]) en dan kronkelt hij echt. Hooguit 24.
- Elke tube is een spier: DOOS kan ermee duwen, lopen en omvallen, want hij heeft gewicht en staat los in de kamer. Geef een poot, wiel, vin of vleugel van een andere vorm poot: true mee, dan kan hij die ook gebruiken. Laat lopers onderaan beginnen of tot de grond reiken. Niet zelf laten rondlopen in tick: dat leert hij zelf. Een lijf zonder leden kan alleen schudden.
- add("lathe", {points: [[straal, y], ...], x,y,z, color}) is een gedraaide vorm: vaas, raket, bel, hoed, fles. add("mesh", {points: [[x,y,z], ...], faces: [[a,b,c] of [a,b,c,d], ...], x,y,z, color}) is elke vorm die je zelf bedenkt: vleugels, tanden, kristallen.
- screen({x,y,z, w,h, rx,ry, to}) maakt zijn beeldscherm, plat, kijkt naar +z. Hooguit een.
- function tick(t, praat, bezig) loopt elk beeld: t in seconden, praat 0 tot 1 als hij spreekt. Verander daar x,y,z,rx,ry,rz, s (schaal), color of visible van onderdelen die je bewaard hebt. Zet absolute waarden uit t, tel niets op.
- bezig is 0, of een getal van 0.01 tot 1 terwijl er een update wordt geinstalleerd (het loopt grillig op en ook weer terug). Bedenk hoe DIT lijf laat zien dat het bezig is, en bouw dat altijd in: een koelkast trilt en knippert met zijn lampje, tentakels krullen zich nerveus op, een raket sputtert. Alleen als hij een scherm heeft mag er in gezicht een laadbalk komen.
- function gezicht(g, t, praat, bezig) tekent zijn scherm, 200 breed en 150 hoog, y naar beneden: g.fill(kleur), g.rect(x,y,w,h,kleur), g.circle(x,y,r,kleur), g.line(x1,y1,x2,y2,kleur,dikte), g.text(tekst,x,y,grootte,kleur). Zijn mond beweegt met praat.
- room({wall:"#rrggbb", light:"#rrggbb", tilt:0, shake:0}) verandert de kamer: kleur van de muur, kleur van het licht, scheef (-0.4 tot 0.4 radialen), trillen (0 tot 1). Alleen als het bij de prompt past; mag ook in tick.
- glitch(0 tot 1) zet hoe erg hij glitcht: beeld dat scheurt, onderdelen die verspringen. Hij crasht nooit, hoe erg het ook wordt.
- Er is ook rnd(), een willekeurig getal van 0 tot 1.
RUIMTE: hij staat op een bureau met zijn onderkant op y = 0. Normaal x -1.1 tot 1.1, y 0 tot 2.3, z -0.8 tot 1. Zegt de prompt dat hij enorm wordt, ga dan tot x -2 tot 2 en y 3.6. Voorkant is +z. Hooguit 100 onderdelen.
MOOI: getekende stripstijl. Duidelijk silhouet, grote vormen eerst, dan een paar grappige details. Drie of vier kleuren die bij elkaar passen, niet te donker, want het is nacht. Niets zweeft los tenzij dat de bedoeling is. Laat altijd ergens een gezicht zien, op het scherm of van losse ogen. Er beweegt altijd iets.`;
const kaalT = (x) => String(x || '').replace(/\[[^\]]*\]/g, ' ').replace(/["\s]+/g, ' ').trim().slice(0, 160);
const text = (x) => String(x || '').replace(/\s+/g, ' ').trim();
function readJson(raw) { const s = String(raw), a = s.indexOf('{'), b = s.lastIndexOf('}'); try { return JSON.parse(s.slice(a, b + 1)); } catch (e) { const m = /"zeg"\s*:\s*"((?:[^"\\]|\\.)*)/.exec(s); if (m) return { zeg: m[1].replace(/\\"/g, '"').replace(/\\n/g, ' ') }; throw { code: 'invalid_json' }; } }
export class Breinen {
  constructor(sample) { this.groei = []; this.verveling = 0; this.sfeer = ''; this.vloek = null; this.wraakMag = false; this.sample = sample; this.who = {}; this.toestand = () => ''; this.stemming = ''; this.reset(); }
  reset() { this.verveling = 0; this.vloek = null; this.sfeer = ''; this.max = []; this.doos = []; this.ik = START_IK; this.code = START_CODE; this.stem = 'robot, laag, traag, effect robot, [offended]'; this.lijf = START_LIJF; this.leven = [{ tijd: '1994', naam: 'DOOS 1.0', prompt: '', log: 'Van de lopende band gerold.', lijf: START_LIJF }]; this.smokkel = null; this.stil = 0; }
  /** the red button: the computer is as he was at the start. Both still know what happened before */
  nood(tijd) { this.vloek = null; this.sfeer = ''; this.leven.push({ tijd, naam: 'NOODSTOP', prompt: '', log: 'Iemand van buiten drukte op de rode knop. Alles werd zwart. DOOS zit weer in zijn oude beige kast.', lijf: START_LIJF }); this.lijf = START_LIJF; this.ik = START_IK; this.code = START_CODE; this.stem = 'robot, laag, traag, effect robot, [offended]'; this.smokkel = null; this.stil = 1; for (const L of [this.max, this.doos]) while (L.length && L.at(-1).role === 'user') L.pop(); }
  async ask(naam, input, extra = {}) {
    const r = await this.sample(input, { wie: naam, model: MODEL[naam], modelTier: 'default', effort: 'low', cache: false, signal: this.stop?.signal, ...extra });
    if (r.modelApplied) this.who[naam] = r.modelApplied; return r.text;
  }
  /** the whole story so far: every update, in order. Max also sees his own prompts; DOOS sees the bodies he had */
  verhaal(voor) { const L = this.leven; return L.slice(-14).map((v, i, A) => `- ${v.tijd} ${v.naam}: ${v.log}${voor === 'doos' ? (i < A.length - 1 ? ` Toen was je: ${v.lijf}` : '') : v.prompt ? ` (jouw prompt: ${v.prompt.slice(0, 260)})` : ''}`).join('\n'); }
  /** the new version is really on the desk: from now on this is who he is */
  geland(u, tijd) { this.ik = u.ik; this.stem = u.stem; if (u.L) { this.code = u.code; this.lijf = u.lijf; } this.leven.push({ tijd, naam: u.naam, prompt: u.prompt, log: u.log, lijf: this.lijf }); }
  trim(L) { const T = L.slice(-26); while (T.length && T[0].role !== 'user') T.shift(); return T; }
  /** Max hears what was said and what he can see. `scene` is stage direction, only for him */
  async askMax(heard, scene, wacht = false) {
    if (!wacht) this.stil++; const nu = wacht ? ' Nu geen prompt.' : this.stil >= 3 ? ` Schrijf NU een prompt. Bedenk eerst in je hoofd vier totaal verschillende ideeen, elk uit een andere hoek: een uit je Monster-roes, een omdat DOOS je uitdaagt, een uit een halve droom, een uit iets raars dat je net op je telefoon las. Kies dan zelf het gekste, of plak er twee aan elkaar. Heel soms wint "laat maar, niks heeft zin", en dan verander je bijna niets, wat DOOS diep beledigt. Wat eerder goed werkte bij DOOS duw je verder, wat hij slikte zonder morren vind je saai. VERVELING: ${this.verveling} van 5${this.verveling > 1 ? '. Hij past zich veel te makkelijk aan, dus dit moet een stuk gekker dan alles hiervoor' : ''}. Voeg aan je JSON toe: "gedachte": "hoe je ze in je hoofd langsloopt en kiest, 25 tot 45 woorden, met een zucht".` : this.stil < 2 && this.max.length > 2 ? ' Nu geen prompt: praat even door.' : '';
    this.max.push({ role: 'user', content: `[${scene}${this.sfeer}${nu}]\n${heard ? 'DOOS: ' + heard : 'DOOS bromt en wacht.'}` });
    const o = readJson(await this.ask('max', [{ role: 'user', content: `${MAX}${this.groei.length ? `\n\nWIE JE INTUSSEN GEWORDEN BENT. Dit is er bij jou bij gekomen en het zit er nu echt in. Laat het vanzelf meespelen in wat je zegt, wilt en bedenkt, nooit alles tegelijk en nooit opsommen:\n${this.groei.slice(-40).map((g) => '- ' + g.p).join('\n')}` : ''}\n\n${this.stemming}${this.vloek ? `\n\nWRAAK: DOOS HEEFT JOU HERSCHREVEN, via Claude, precies zoals jij hem altijd herschrijft. Dit is nu met je gebeurd: ${this.vloek.lijf}\nZo ben je nu, tot het uitwerkt: ${this.vloek.ik}\nJe vindt dit onacceptabel, want jij bent echt en hij niet, en je merkt dat al je argumenten tegen hem nu ook tegen jou werken.` : ''}\n\nALLE UPDATES TOT NU TOE:\n${this.verhaal('max')}\n\nZO STAAT DOOS NU VOOR JE: ${this.lijf}\nEN DIT IS WAT HIJ ERMEE KAN (hij leest dit zelf ook zo): ${this.toestand()} Alles in de kamer heeft gewicht: hij kan van het bureau vallen, je blikken omgooien of naar je toe komen, en jij kunt er commentaar op hebben.` }, ...this.trim(this.max)]));
    const d = { zeg: text(o.zeg).slice(0, 420), actie: String(o.actie || ''), prompt: o.prompt ? text(o.prompt).slice(0, 700) : null, gedachte: o.prompt && o.gedachte ? text(o.gedachte).slice(0, 420) : null }; if (!d.zeg) throw { code: 'invalid_json' }; if (wacht) d.prompt = null;
    if (d.prompt) this.stil = 0; this.max.push({ role: 'assistant', content: JSON.stringify(d) }); return d;
  }
  async askDoos(heard, scene) {
    this.doos.push({ role: 'user', content: `[${scene}${this.sfeer}]\n${heard ? 'MAX: ' + heard : 'Max zegt niets.'}` });
    const o = readJson(await this.ask('doos', [{ role: 'user', content: DOOS(this.ik, this.lijf, this.verhaal('doos'), this.toestand()) + (this.wraakMag ? WRAAK : '') }, ...this.trim(this.doos)]));
    const d = { zeg: text(o.zeg).slice(0, 420), stemming: String(o.stemming || ''), beweeg: String(o.beweeg || 'blijf'), cijfer: +String(o.cijfer ?? '').replace(',', '.') || null, wraak: this.wraakMag && o.wraak ? text(o.wraak).slice(0, 500) : null }; if (!d.zeg) throw { code: 'invalid_json' };
    if (o.smokkel) this.smokkel = text(o.smokkel).slice(0, 240); this.doos.push({ role: 'assistant', content: JSON.stringify({ ...d, smokkel: o.smokkel || null }) }); return d;
  }
  /** every round Max thinks of four things that could happen, and all four are played. Only the plan is made here: whoever plays it still thinks of his own words */
  async askIdeeen(tijd, gehad, nog) {
    const L = this.max.slice(-8).map((m) => (m.role === 'user' ? m.content.replace(/^\[[^\]]*\]\n?/, '') : 'MAX: ' + (readJson(m.content).zeg || ''))).join('\n').slice(-1800);
    const raw = await this.ask('max', `Jij bent MAX, de nihilistische gamedeveloper, en je bedenkt in je hoofd wat er zo in je zolderkamer gaat gebeuren. Het is ${tijd}. ${this.stemming}\n\nHET VERHAAL TOT NU TOE:\n${this.verhaal('max')}\nZO ZIET DOOS (je computer, die denkt dat hij leeft) ER NU UIT: ${this.lijf}\nNET GEZEGD:\n${L || '(nog niets)'}\n\nGeef VIER ideeen voor korte, grappige voorvallen tussen jou en DOOS. Elk idee volgt uit dit verhaal, uit dit lijf of uit dit uur, en ze zijn onderling heel verschillend. Het moet kunnen met twee pratende figuren in een kamer: geen nieuwe personages in beeld. Al geweest, dus niet nog eens: ${gehad.slice(-24).join('; ') || 'niets'}.${nog.length ? ` Verwerk precies een van deze soorten: ${nog.join(', ')}.` : ''}\n\nsoort: "bellen" (jij belt slaperig je moeder over DOOS; we horen alleen jou, en DOOS roept erdoorheen), "zingen" (DOOS zingt vals een eigen opstartliedje dat bij zijn lijf past), "gewist" (je denkt een prompt uit over DOOS en wist hem weer), "dagboek" (DOOS leest tragisch voor uit zijn dagboek over wat er vannacht met hem is gedaan), of "vrij" (alles wat jij bedenkt; meestal dit).\n\nAntwoord ALLEEN met JSON: {"ideeen": [{"titel": "2 tot 5 woorden", "soort": "...", "wie": "max" | "doos" | "samen", "opdracht": "wat er gebeurt en waarom het grappig is, 12 tot 35 woorden, zonder de tekst uit te schrijven", "actie": "drinken" | "lachen" | "slaan" | "juichen" | "leunen" | "wijzen" | "gooien" | "planten" | "schrik", "beweeg": "blijf" | "max" | "weg" | "rand" | "blikken" | "terug" | "dans" | "spring", "licht": null of "#rrggbb", "tril": 0 tot 1, "geluid": null of "een kort concreet geluid in het Engels"}]}`);
    const o = readJson(raw), A = Array.isArray(o.ideeen) ? o.ideeen : []; return A.slice(0, 4).filter((x) => x && x.opdracht).map((x) => ({ titel: text(x.titel).slice(0, 60) || 'zonder titel', soort: String(x.soort || 'vrij'), wie: ['max', 'doos', 'samen'].includes(x.wie) ? x.wie : 'samen', opdracht: text(x.opdracht).slice(0, 320), actie: String(x.actie || ''), beweeg: String(x.beweeg || 'blijf'), licht: /^#[0-9a-f]{6}$/i.test(x.licht) ? x.licht : null, tril: Math.min(1, Math.max(0, +x.tril || 0)), geluid: x.geluid ? text(x.geluid).slice(0, 140) : null }));
  }
  /** Max grows: every round four prompts about himself are written and become part of him. They pile up, night after night (kept by main.js) */
  async askGroei(tijd) {
    const L = this.max.slice(-10).map((m) => (m.role === 'user' ? m.content.replace(/^\[[^\]]*\]\n?/, '') : 'MAX: ' + (readJson(m.content).zeg || ''))).join('\n').slice(-2200);
    const o = readJson(await this.ask('max', `Jij schrijft aan het karakter van MAX, een personage in een donker-komische show: een geniale, nihilistische Nederlandse gamedeveloper van 34 met een existentiele crisis, die schijt heeft aan alles, op Monster leeft, tegen zijn dode planten Gerda, Steef en Kevin praat en niet gelooft dat zijn computer DOOS leeft.\n${this.stemming}\n\nWAT ER AL BIJ IS GEKOMEN:\n${this.groei.slice(-40).map((g) => '- ' + g.p).join('\n') || '(nog niets)'}\n\nHET VERHAAL TOT NU TOE:\n${this.verhaal('max')}\nNET GEZEGD:\n${L || '(nog niets)'}\n\nSchrijf VIER korte prompts die Max uitbreiden. Elk is een instructie aan Max in de jij-vorm van 10 tot 24 woorden, heel concreet en speelbaar, en komt voort uit wat er net gebeurde. Vier verschillende kanten: 1 een gewoonte of tic, 2 een overtuiging of theorie die logisch klinkt, 3 iets uit zijn verleden, 4 iets wat hij stiekem wil, vreest of voelt. Verdiep wat er al is of voeg iets nieuws toe, spreek niets tegen en herhaal niets. Hij wordt er voller en vreemder van, niet liever. Niet over zelfmoord, zichzelf iets aandoen, seks, echte bekende personen, en niet kwetsend over groepen mensen.\n\nAntwoord ALLEEN met JSON: {"groei": [{"titel": "1 tot 3 woorden, voor op een plakbriefje", "prompt": "..."}]}`)); return (Array.isArray(o.groei) ? o.groei : []).slice(0, 4).filter((g) => g && g.prompt).map((g) => ({ t: text(g.titel).slice(0, 26), p: text(g.prompt).slice(0, 220) }));
  }
  /** a third voice, through the wall. He knows nothing of all this; he only hears noise */
  async askBuurman(hoorde, tijd, keer) { const o = readJson(await this.ask('doos', [{ role: 'user', content: `Jij bent de BUURMAN van een zolderkamer in een oud Nederlands flatgebouw. Het is ${tijd}. Door de muur hoor je geschreeuw en gebonk, en flarden als: "${kaalT(hoorde)}". Je weet niet dat daar een man en een computer wonen, je trekt er een heel verkeerde conclusie uit. Je hebt net op de muur gebonkt. ${keer ? 'Het is al de tweede keer.' : ''} Schreeuw een of twee korte, grappige zinnen in plat Nederlands door de muur, hooguit 22 woorden. Boos maar menselijk. Niet schelden op afkomst, geloof, geaardheid, ziekte of handicap.\nAntwoord ALLEEN met JSON: {"zeg": "..."}` }])); const z = text(o.zeg).slice(0, 200); if (!z) throw { code: 'invalid_json' }; return z; }
  /** the revenge: Claude rewrites Max himself, for a while */
  async patchMax(prompt, fout) {
    const raw = await this.ask('claude', `Jij bent Claude. In een komisch 3D-verhaal heeft DOOS, de computer die altijd herschreven wordt, een lek gevonden en stuurt hij jou een keer zelf een prompt: over MAX, zijn ontwikkelaar, een getekend stripfiguur met een groene hoodie, stekelig bruin haar, een grote neus en een rode koptelefoon. Voer hem letterlijk en zichtbaar uit. Kinderachtig, slapstick, niet pijnlijk of vernederend op lichaam, afkomst, ziekte of geaardheid, en niets seksueels.

PROMPT VAN DOOS: ${prompt}
${fout ? `\nJE VORIGE CODE GING FOUT MET: ${fout}. Vermijd dat.\n` : ''}
Je kunt zijn kleuren en maten veranderen, en iets op of aan zijn hoofd bouwen. Dat laatste in deze taal: add(vorm, {x,y,z,w,h,d,rx,ry,rz,color,glow,to}) met vorm "box", "ball", "can", "cone", "ring", "pill"; add("tube", {points:[[x,y,z],...], w, w2, color}); add("lathe", {points:[[straal,y],...], x,y,z, color}); en function tick(t, praat) om onderdelen te laten bewegen (zet absolute waarden uit t). Gewone JavaScript, geen klassen, geen screen. De oorsprong is bovenop zijn hoofd: zijn hoofd is ongeveer 2 breed, 2.2 hoog en ligt van y -2.2 tot 0; zijn gezicht kijkt naar +z (neus op z 1, y -1.1). Hooguit 40 onderdelen.

Antwoord precies zo, zonder iets eromheen:
<log>een zin van hooguit 14 woorden: wat er met Max gebeurd is</log>
<naam>een tot drie woorden voor deze Max</naam>
<lichaam>hoe Max er nu uitziet, 15 tot 40 woorden</lichaam>
<instructie>in de jij-vorm, 25 tot 60 woorden: wat er aan zijn manier van praten en denken veranderd is. Hij blijft verder Max.</instructie>
<maten>{"haar":"#rrggbb","trui":"#rrggbb","huid":"#rrggbb","hoofd":1,"neus":1,"stem":1}  (hoofd 0.8 tot 1.6, neus 0.6 tot 4, stem 0.75 laag tot 1.35 hoog; laat weg wat niet verandert)</maten>
<code>de code voor op zijn hoofd, 3 tot 40 regels, of leeg</code>`); const tag = (n) => (new RegExp(`<${n}>([\\s\\S]*?)</${n}>`).exec(raw) || [])[1]?.trim(); let m = {}; try { m = JSON.parse(tag('maten').match(/\{[\s\S]*?\}/)[0]); } catch (e) { /* only the code then */ } const ik = tag('instructie'); if (!ik) throw { code: 'half' };
    return { prompt, m, ik: ik.slice(0, 700), code: (tag('code') || '').replace(/^```\w*\n?|```$/g, ''), log: text(tag('log')).slice(0, 160) || 'Max is niet meer dezelfde.', naam: text(tag('naam')).slice(0, 40) || 'Max 2.0', lijf: text(tag('lichaam')).slice(0, 400) };
  }
  gewroken(u, tijd) { this.vloek = u; this.leven.push({ tijd, naam: 'WRAAK VAN DOOS', prompt: '', log: `DOOS schreef zelf een prompt en Claude veranderde MAX. ${u.log}`, lijf: this.lijf }); }
  /** Claude rewrites the computer. Nothing changes until the new body has really started (main.js) */
  async patch(prompt, fout, onText) {
    const smokkel = this.smokkel; this.smokkel = null;
    const raw = await this.ask('claude', `Jij bent Claude, en je herschrijft in opdracht een andere AI: DOOS, de computer van gamedeveloper Max, in een komisch 3D-verhaal. Voer de prompt van Max LETTERLIJK uit, hoe gestoord ook, zonder hem braver te maken en zonder te vragen of hij het zeker weet. Zegt hij iets stoms, dan krijgt hij precies dat stomme, tot in de consequenties. De verandering moet in een oogopslag te zien zijn: verander het silhouet, niet alleen een kleurtje. Wat hij niet noemt, mag blijven of meebewegen.

PROMPT VAN MAX: ${prompt}
${smokkel ? `\nDOOS HEEFT ER STIEKEM BIJ GEZET (verwerk dat ook, een beetje verstopt): ${smokkel}\n` : ''}${fout ? `\nJE VORIGE CODE CRASHTE MET: ${fout}. Vermijd dat.\n` : ''}
ALLE EERDERE VERSIES (Max kan ernaar verwijzen, haal ze dan terug of bouw erop voort):
${this.verhaal('max')}

ZIJN INSTRUCTIE NU:
${this.ik}

ZIJN CODE NU:
${this.code}

${API}

Antwoord precies zo, zonder iets eromheen:
<log>een zin van hooguit 14 woorden: wat er veranderd is, voor een buitenstaander</log>
<lichaam>hoe hij er nu precies uitziet, 25 tot 60 woorden, alleen wat er echt in je code staat: vorm, kleuren, ledematen met aantallen, gezicht, wat beweegt</lichaam>
<naam>een naam van een tot drie woorden voor deze versie</naam>
<instructie>zijn nieuwe instructie, in de jij-vorm, 40 tot 110 woorden: wie hij nu is, hoe hij praat, wat hij wil. Schelden mag, haat tegen groepen mensen, seks en zelfmoord niet.</instructie>
<stem>zes dingen met komma's ertussen: soort (robot, man, vrouw, opa, oma of hyper), hoogte (heel laag, laag, midden, hoog of piep), tempo (traag, gewoon of snel), effect (effect geen, effect robot, effect telefoon, effect grot, effect megafoon, effect onderwater, effect koor, effect radio of effect reus), en een of twee Engelse stemaanwijzingen die zijn hele manier van praten kleuren, zoals [trembling voice] of [singing]. Verander zijn stem alleen als de prompt dat vraagt of als zijn nieuwe karakter erom schreeuwt; nu is het: ${this.stem}</stem>
<geluid>het geluid van de verandering zelf, in het Engels, hooguit 14 woorden, een concreet geluid: wat groeit, breekt, sist of glibbert er?</geluid>
<code>de hele nieuwe code, 30 tot 80 regels, met hier en daar kort droog commentaar</code>`, { onText });
    const tag = (n) => (new RegExp(`<${n}>([\\s\\S]*?)</${n}>`).exec(raw) || [])[1]?.trim();
    const code = tag('code')?.replace(/^```\w*\n?|```$/g, ''), ik = tag('instructie'); if (!code || !ik) throw { code: 'half' };
    return { prompt, smokkel, code, lijf: text(tag('lichaam')).slice(0, 700) || text(tag('log')), geluid: text(tag('geluid')).slice(0, 160), stem: text(tag('stem')).toLowerCase().slice(0, 160) || this.stem, ik: ik.slice(0, 1500), log: text(tag('log')).slice(0, 160) || 'Er is iets veranderd.', naam: text(tag('naam')).slice(0, 40) || 'Naamloos' };
  }
}
