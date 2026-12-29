// glo_jam.js: one Glovia, on the phone and on the FM-1 (29 December 2026, his wish). While JAM WITH GLOVIA on the FM-1 synth is on WiFi it tells here how the jam goes and takes
// along what was asked for in the Glovia app: "drop the beat", "something sadder". The app shows her with her guitar in the hut, she knows what sounds, and afterwards the jam is
// in her memory and in the journal.
//   GET  /api/glo/fm1?d=<16 letters>&a=<last wishes done>&s=2.<numbers>&c=<chord>&n=<his notes>&h=<her notes>   the FM-1 itself, over plain http, every 1.3 s (its glo_net.inc)
//                                          (the 17th number: the bar of their own song, 0 not now; without it a firmware from before 1.2.3, that does not know the song)
//                                          -> text: "G <linked> <number to show> <number of the wishes>" and the wishes, one on a line
//   GET  /api/glo/fm1song?d=..&n=<number>   the song it was told to fetch ("v 14 <number>"), written out for its band (src/glo_songs.js)
//   GET  /api/glo/jam                      with the code of the person -> {ok, linked, near, jam: {...}|null, last: {...}|null}
//   POST /api/glo/jam {op: "ask"}          every FM-1 that is not linked shows a number for ten minutes
//   POST /api/glo/jam {op: "link", n}      this is mine: the number on its screen. {op: "mine"}: the one on this same internet address
//   POST /api/glo/jam {op: "unlink"}
//   POST /api/glo/jam {op: "do", x}        a wish in words, or in the small language of wish() -> {ok, say}   say: for her, in English
// One Durable Object for all (GloviaJam): links and the last jam are stored, the rest is only of this moment. The FM-1 has no secret: its name is made from the number of its chip.
import "../public/other/glovia/brain.js";
import { readRow } from "./glo.js";
import { record } from "./glo_log.js";
import { bell } from "./glo_bell.js";
import { index, song as songOf, find as findSong, score as scoreSong, about as aboutSong, VER as SONGS, LL } from "./glo_songs.js";
const { merge } = globalThis.Glo, MIN = 6e4, ID = /^[0-9a-f]{16}$/, J = { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" }, json = (o, s = 200) => new Response(JSON.stringify(o), { status: s, headers: J });
export const KEYS = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"], KIT = ["e-piano", "vibes", "trumpet", "guitar", "piano", "double bass", "Magic Keys", "Magic Flute", "Magic Guitar"], MOOD = ["major", "dorian", "blues", "minor"], BEAT = ["shuffle", "dusty", "lazy", "jazz"];
const NL = { kit: ["elektrische piano", "vibrafoon", "trompet", "gitaar", "piano", "contrabas", "Magic Keys", "Magic Flute", "Magic Guitar"], mood: ["majeur", "dorisch", "blues", "mineur"] };
const clamp = (v, a, b) => Math.min(b, Math.max(a, Math.round(v)));

/** the numbers of the FM-1 -> an object, or null */
export function state(q) {
  const v = String(q.get("s") || "").split(".").map(Number); if (v[0] !== 2 || v.length < 16 || v.some((x) => !(x >= 0 && x < 4e9))) return null;
  const list = (k) => String(q.get(k) || "").split(".").map(Number).filter((x) => x > 0 && x < 128).slice(-8), [, bpm, key, mood, beat, kit, gkit, band, fl, energy, mine, hers, saves, book, up, idle] = v;
  return { bpm: clamp(bpm, 30, 240), key: key % 12, mood: mood % 4, beat: beat % 4, kit: kit % 6, gkit: gkit % 9, band: clamp(band, 0, 10), on: !!(fl & 1) && !(fl & 2), paused: !!(fl & 2), asleep: !!(fl & 4), alone: !!(fl & 8), energy: clamp(energy, 0, 10), mine, hers, saves, book, up, idle, song: v.length > 16 ? v[16] : -1, piece: v[17] || 0, ver: v[18] || 0, chord: String(q.get("c") || "").replace(/[^A-Za-z0-9]/g, "").slice(0, 12), n: list("n"), h: list("h") };
}

/* ---------- a wish -> lines for the FM-1. p <page> <knob> <value>: a knob of its menus (PAGE in menu.inc), r: so many steps further; v <what> <value>: glo_do in glo_net.inc ---------- */
const HAS = (x, r) => r.test(x), NUM = { een: 1, one: 1, two: 2, twee: 2, three: 3, drie: 3, four: 4, vier: 4, five: 5, vijf: 5, six: 6, zes: 6, seven: 7, zeven: 7, eight: 8, acht: 8, nine: 9, negen: 9, ten: 10, tien: 10 };
const INS = [[/\be[- ]?piano|rhodes|electric piano|elektrische piano/, 0], [/vibe|vibra|xylo|marimba/, 1], [/trump|trompet|horn/, 2], [/guitar|gitaar/, 3], [/double bass|contrabas|upright/, 5], [/piano/, 4]];
// every knob by its name: [page, knob, highest, words for its places]. What Glovia is told to say is in public/glovia/jam.js (HOW)
const BAR = ["1", "2", "4", "8"], ONOFF = ["off", "on"], T = {
  "key": [0, 0, 11, KEYS.map((q) => q.toLowerCase())], "scale": [0, 1, 3, MOOD], "chord colour": [0, 2, 2, ["simple", "seventh", "jazz"]], "feel": [0, 3, 2, ["half", "normal", "double"]], "progression": [1, 0, 5, 1], "chord change": [1, 1, 2, BAR.slice(0, 3)], "borrowed": [1, 2, 10], "move up": [1, 3, 10], "chord height": [2, 0, 10], "chord spread": [2, 1, 2, ["close", "open", "wide"]], "walking bass": [2, 2, 2, ["root", "lazy", "walks"]], "roll": [2, 3, 10],
  "glovia volume": [3, 0, 10], "glovia activity": [3, 1, 10], "glovia memory": [3, 2, 10], "daring": [3, 3, 10], "glovia brightness": [4, 0, 10], "glovia swing": [4, 1, 10], "glovia octave": [4, 2, 2, ["low", "middle", "high"]], "glovia length": [4, 3, 10], "mood": [5, 0, 10], "listening": [5, 1, 10], "repeats": [5, 2, 10], "human": [5, 3, 10],
  "player volume": [6, 0, 10], "glide": [6, 1, 10], "timing": [6, 2, 10], "player keys": [6, 3, 2, ["notes", "chords", "runs"]], "player brightness": [7, 0, 10], "player length": [7, 1, 10], "vibrato": [7, 2, 10], "attack": [7, 3, 10], "note help": [8, 0, 2, ["all", "ladder", "chord"]], "sweeter": [8, 1, 10], "chords under": [8, 2, 10], "player echo": [8, 3, 10],
  "swing": [9, 2, 10], "drums": [9, 3, 10], "bass": [10, 0, 10], "drummer": [10, 1, 10], "breaks": [10, 2, 10], "warmth": [11, 0, 10], "wobble": [11, 1, 10], "room": [11, 2, 10], "echo": [12, 0, 10], "filter": [12, 1, 10], "float": [12, 2, 10], "tremolo": [12, 3, 10], "crush": [13, 0, 10], "stutter": [13, 1, 10], "tape stop": [13, 2, 10], "phaser": [13, 3, 10], "crackle": [14, 0, 10], "rain": [14, 1, 10], "fire": [14, 2, 10], "purring": [14, 3, 10],
  "arp speed": [15, 0, 3, 1], "arp way": [15, 1, 3, ["up", "down", "both", "random"]], "arp range": [15, 2, 2, 1], "arp length": [15, 3, 10], "arp swing": [16, 0, 10], "arp accent": [16, 1, 3, ["even", "one", "off", "3-3-2"]], "arp gaps": [16, 2, 10], "arp trills": [16, 3, 10], "arp hold": [17, 0, 1, ONOFF], "arp sound": [17, 1, 4, ["yours", "piano", "harp", "bells", "pluck"]], "arp sweep": [17, 2, 10], "arp glovia": [17, 3, 10],
  "loop length": [18, 0, 3, BAR], "loop shift": [18, 1, 10], "loop vary": [18, 2, 10], "loop volume": [18, 3, 10], "loop way": [19, 0, 1, ["forward", "back"]], "loop glovia": [19, 1, 10] };
export const KNOBS = T; const NAMES = Object.keys(T).sort((a, b) => b.length - a.length);
/** "echo 7", "set arp way random", "more glovia volume" -> [line, words], or null */
export function knob(x) {
  x = x.trim().replace(/^(?:please )?(?:set|turn|put|make|change) /, "").replace(/^the /, "").replace(/^(my|their|his) /, "player ").replace(/^your /, "glovia ").replace(/colou?r/, "colour"); const m0 = /^(more|less|much more|much less|a bit more|a bit less|a little more|a little less|no) (?:of )?(?:the )?(.+)$/.exec(x), rest = m0 ? m0[2] : x, n = NAMES.find((q) => rest === q || rest.startsWith(q + " ")); if (!n) return null;
  const [pg, c, hi, opt] = T[n], v = rest.slice(n.length).replace(/^\s*(to|at|on|is|=|:)?\s+/, " ").trim(), rel = (d, w) => [`r ${pg} ${c} ${Array.isArray(opt) || opt ? Math.sign(d) : d}`, `${n} ${w}`];
  if (m0 && !v) { if (m0[1] === "no") return [`p ${pg} ${c} 0`, `no ${n}`]; const d = (/much/.test(m0[1]) ? 5 : /bit|little/.test(m0[1]) ? 1 : 3) * (/more/.test(m0[1]) ? 1 : -1); return rel(d, d > 0 ? "up" : "down"); }
  if (Array.isArray(opt)) { const i = opt.findIndex((q) => v === q || v.split(" ")[0] === q); if (i >= 0) return [`p ${pg} ${c} ${i}`, `${n}: ${opt[i]}${opt === BAR ? " bars" : ""}`]; } if (/^(up|higher|louder|more)$/.test(v)) return rel(3, "up"); if (/^(down|lower|softer|less)$/.test(v)) return rel(-3, "down"); if (/^(off|out|none|zero)$/.test(v)) return [`p ${pg} ${c} 0`, `${n} off`]; if (/^(full|max|maximum|all the way)$/.test(v)) return [`p ${pg} ${c} ${hi}`, `${n} full`]; if (/^on$/.test(v) && !opt) return [`p ${pg} ${c} 7`, `${n} on`];
  const w = /^\d+$/.test(v) ? +v : NUM[v]; if (w === undefined || Array.isArray(opt)) return null; const q = clamp(opt ? w - 1 : w, 0, hi); return [`p ${pg} ${c} ${q}`, `${n} at ${opt ? q + 1 : q}`];
}
export function wish(text, s) { const L = [], did = []; for (const part of String(text || "").slice(0, 300).split(/\s*;\s*/).slice(0, 6)) { if (!part.trim()) continue; const k = knob(part.toLowerCase().replace(/['"!?.]/g, "").replace(/\s+/g, " ")), w = k ? { lines: [k[0]], did: [k[1]] } : loose(part, s); L.push(...w.lines); did.push(...w.did); } return { lines: L.slice(0, 12), did, old: L.includes("v 13 1") }; }
const SONG = /learning life|\b(our|your|ons|onze|jullie|jouw) (own |eigen |whole |full |hele )?(song|lied|liedje)\b|\b(my|your|her) (own )?tune\b|\b(full|whole|hele) (song|lied|liedje)\b/, PLAY = /\b(play|start|begin|again|sing|speel|opnieuw|zing)\b/;
function loose(text, s) {
  const x = " " + String(text || "").toLowerCase().replace(/['"!?]/g, " ").replace(/\s+/g, " ").trim().slice(0, 200) + " ", L = [], did = [], add = (l, t) => { L.push(l); if (t) did.push(t); };
  const up = HAS(x, /\b(more|harder|louder|up|meer|harder|luider|hoger|higher)\b/), down = HAS(x, /\b(less|softer|quieter|down|minder|zachter|stiller|lager|lower)\b/), off = HAS(x, /\b(no|off|without|geen|uit|zonder)\b/) || HAS(x, /\bstop\b/) && HAS(x, /\b(rain|regen|fire|vuur|haard|crackle|gekraak|echo|purr|spin|arp)/), lot = HAS(x, /\b(much|lot|veel|flink|heel)\b/), bit = HAS(x, /\b(bit|little|beetje|iets|klein)\b/);
  const digit = (/\b(\d{1,3})\b/.exec(x) || [])[1], word = Object.keys(NUM).find((w) => w !== "een" && w !== "one" && x.includes(" " + w + " ")), n = digit ? +digit : word ? NUM[word] : null, step = lot ? 4 : bit ? 1 : 2, turn = (at, dflt) => n !== null && n <= 10 ? `p ${at} ${n}` : off ? `p ${at} 0` : up || down ? `r ${at} ${(up ? 1 : -1) * (lot ? 5 : bit ? 1 : 3)}` : `p ${at} ${dflt}`;
  // their own song, "Learning Life From You" (ourtune.inc on the FM-1), on her instrument
  if ((SONG.test(x) && (!(s.song > 0) || PLAY.test(x) || HAS(x, /\b(stop|off|enough|genoeg|uit|end)\b/)) || PLAY.test(x) && HAS(x, /\b(the|this|dat|het|dit) (song|lied|liedje)\b/) || s.song > 0 && HAS(x, /\bstop (the |our |het |ons )?(song|lied|liedje)\b/)) && !HAS(x, /\b(save|bewaar|onthoud|remember|forget|vergeet|like)\b/)) {
    if (HAS(x, /\b(stop|off|enough|genoeg|uit|end|back)\b/)) return { lines: ["v 13 0"], did: ["the song stops"] };
    const i = INS.find(([r]) => r.test(x)); if (i) add(`v 3 ${i[1]}`); add("v 13 1", `you play "Learning Life From You" on the FM-1, with the band${i ? `, on the ${KIT[i[1]]}` : ""}; after a bar or two your melody comes in`); return { lines: L, did };
  }
  // the record itself
  if (HAS(x, /\b(drop|breakdown)\b/) && !HAS(x, /\b(no|geen)\b/)) add("v 4 1", "a break, and then the beat drops back in");
  else if (HAS(x, /\b(pause|pauze|pauzeer|hold on|wacht even)\b/)) add("v 0 3", "the record is paused");
  else if (HAS(x, /\b(stop|halt|genoeg|klaar)\b/) && !HAS(x, /rain|regen|fire|vuur|haard|crackle|gekraak|echo|purr|spin|arp|loop/)) add("v 0 2", "the record goes out");
  else if (HAS(x, /\b(play|start|begin|go on|resume|speel|ga door|verder|zet aan)\b/) && !s.on && !HAS(x, /\bon the\b/) && !HAS(x, /over|slate/)) add("v 0 1", "the record starts");
  // her three: keys, flute, guitar
  if (s.ver >= SONGS) {
    const his_ = HAS(x, /\b(player|me|mine|i|ik|mij|mijn|they|their|them)\b/), m = [[/\bmagic keys\b|\bkeys\b|\bpiano\b|\bharp\b|\btoetsen\b/, 6], [/\bflutes?\b|\bflight\b|\bfluit\b|\bpanfluit\b|\bhorn\b|\btrumpet\b|\btrompet\b/, 7], [/\bguitar\b|\bgitaar\b|\borgan\b|\borgel\b/, 8]].find(([r]) => r.test(x));
    if (!his_ && m && !HAS(x, /\b(louder|softer|harder|zachter|volume)\b/)) return { lines: [`v 3 ${m[1]}`], did: [`you put down the ${KIT[s.gkit]} and take your ${KIT[m[1]]}`] };
    if (!his_ && HAS(x, /\b(another|other|next|different|switch|change|ander|andere|wissel|verander)\b/) && HAS(x, /\b(instruments?|instrumenten)\b/)) return { lines: ["v 3 99"], did: [`you put down the ${KIT[s.gkit]} and take your ${KIT[s.gkit < 6 ? 6 : 6 + (s.gkit - 5) % 3]}`] };
    if (s.song > 0 && HAS(x, /\b(slower|langzamer|trager|slow down|rustiger|faster|sneller|vlugger|speed up|quicker)\b/)) { const v = clamp(s.bpm * (1 + (HAS(x, /slow|langzam|trager|rustig/) ? -.05 : .05) * step), 30, 230); return { lines: [`v 15 ${v}`], did: [v < s.bpm ? "the song goes slower" : "the song goes faster"] }; }
  }
  // slower, faster, a number
  if (HAS(x, /\b(bpm|tempo|slag|slagen|beats per)\b/) && n > 40) { const v = clamp(n, 62, 94); add(`p 9 0 ${v}`, `the tempo is ${v}`); }
  else if (HAS(x, /\b(slower|langzamer|trager|slow down|rustiger aan)\b/)) { const v = clamp(s.bpm - 3 * step, 62, 94); add(`p 9 0 ${v}`, v === s.bpm ? "it is already as slow as it goes" : `slower: ${v} beats a minute`); }
  else if (HAS(x, /\b(faster|sneller|vlugger|speed up|quicker)\b/)) { const v = clamp(s.bpm + 3 * step, 62, 94); add(`p 9 0 ${v}`, v === s.bpm ? "it is already as fast as it goes" : `faster: ${v} beats a minute`); }
  // how it feels
  if (HAS(x, /\b(sad|sadder|darker|dark|melancholic|droevig|droeviger|verdrietig|donker|donkerder|mineur|minor)\b/)) { add("p 0 1 3", "the minor scale"); if (!HAS(x, /minor|mineur/)) { add("p 5 0 2"); add("p 4 0 3", "your sound is darker"); } }
  else if (HAS(x, /\b(happy|happier|cheerful|bright|brighter|vrolijk|vrolijker|blij|blijer|major|majeur|zonnig)\b/)) { add("p 0 1 0", "the major scale"); if (!HAS(x, /major|majeur/)) { add("p 5 0 8"); add("p 4 0 7", "your sound is brighter"); } }
  else if (HAS(x, /\bblues|bluesy\b/)) add("p 0 1 2", "the blues scale"); else if (HAS(x, /\bdorian|dorisch\b/)) add("p 0 1 1", "the dorian scale");
  const k = /\b(?:in|key|toonsoort|naar|to)\s+(?:of\s+)?([a-g])(?:\s?(sharp|flat|#|b|is|es|kruis|mol))?\b/.exec(x); if (k && !/^ (a|e) (bit|beetje)/.test(x)) { let v = { c: 0, d: 2, e: 4, f: 5, g: 7, a: 9, b: 11 }[k[1]] + (/sharp|#|is|kruis/.test(k[2] || "") ? 1 : k[2] ? -1 : 0); v = (v + 12) % 12; if (!(k[1] === "a" && / a (bit|little|lot|minor|major)/.test(x) && !/(key|toonsoort)/.test(x) && !/ in a (minor|major)/.test(x))) add(`p 0 0 ${v}`, `the key is ${KEYS[v]}`); }
  if (HAS(x, /\b(jazzy|jazzier|jazz)\b/) && !HAS(x, /beat|ritme/)) add("p 0 2 2", "jazz chords"); if (HAS(x, /\b(simple|simpler|simpel|eenvoudig)\b/)) add("p 0 2 0", "simple chords");
  if (HAS(x, /\b(half ?time)\b/)) add("p 0 3 0", "half time"); if (HAS(x, /\b(double ?time|dubbel)\b/) && !HAS(x, /bass|bas/)) add("p 0 3 2", "double time");
  // who plays what: his instrument or hers
  const ins = INS.find(([r]) => r.test(x)); if (ins && !HAS(x, /\b(louder|softer|harder|zachter|volume)\b/)) { const his = HAS(x, /\b(player|me|my|mine|i|ik|mij|mijn|they|their|them|his|him)\b/), t = KIT[ins[1]]; add(`v ${his ? 2 : 3} ${ins[1]}`, his ? `they play the ${t} now` : `you put down the ${KIT[s.gkit]} and take the ${t}`); }
  else if (HAS(x, /\b(glovia|you|your|jij|je|jouw)\b/) && (up || down || HAS(x, /\b(solo|volume|quiet|stil)\b/))) { if (HAS(x, /\b(play|solo|speel|notes|noten|active)\b/)) add(turn("3 1", 8), down || off ? "you play less" : "you play more"); else add(turn("3 0", 5), down || off ? "you play softer" : "you play louder"); }
  // the band
  if (HAS(x, /\b(drums?|drummer|slagwerk)\b/)) add(turn("9 3", 6), off ? "no drums" : down ? "softer drums" : "louder drums"); if (HAS(x, /\b(bass|bas|baslijn)\b/) && !ins) add(turn("10 0", 6), off ? "no bass" : down ? "softer bass" : "louder bass");
  if (HAS(x, /\b(band|music|muziek|everyone|iedereen)\b/) && (up || down || n !== null)) { const v = clamp(n ?? s.band + (up ? step : -step), 1, 10); add(`v 1 ${v}`, `the band is at ${v} of 10`); }
  if (HAS(x, /\b(beat|ritme|rhythm|groove)\b/)) { const b = BEAT.findIndex((q) => x.includes(q)); if (b >= 0) add(`p 9 1 ${b}`, `the beat is ${BEAT[b]}`); else if (HAS(x, /\b(new|other|another|different|nieuw|nieuwe|ander|andere|change|verander)\b/)) add("v 5 1", "another rhythm and other chords"); } if (HAS(x, /\bchords|akkoorden\b/) && HAS(x, /\b(new|other|another|different|nieuwe|andere)\b/) && !L.includes("v 5 1")) add("v 5 1", "other chords, and a fresh rhythm with them");
  if (HAS(x, /\bswing\b/)) add(turn("9 2", 7), down ? "less swing" : "more swing"); if (HAS(x, /\b(warm|warmer|warmth)\b/)) add("p 11 0 8", "a warmer record"); if (HAS(x, /\b(wobble|wobbly|vinyl|tape|zweverig)\b/)) add(turn("11 1", 7), "the tape wobbles"); if (HAS(x, /\b(echo|echos)\b/)) add(turn("12 0", 6), off || down ? "less echo" : "more echo"); if (HAS(x, /\b(room|galm|reverb|ruimte)\b/)) add(turn("11 2", 7), off || down ? "a smaller room" : "a bigger room"); if (HAS(x, /\b(dreamy|dromerig|dromeriger|float)\b/)) { add("p 12 0 6"); add("p 12 2 6", "everything floats, dreamy"); }
  if (HAS(x, /\b(filter|low ?pass|cut ?off|laagdoorlaat)\b|\b(open|close|muffle)\w* (the |up the )?(sound|music|pass)\b/)) { const shut = HAS(x, /\b(clos\w*|shut|dicht|muffle\w*|sluit)\b/), wide = HAS(x, /\b(open|opens|opening|up|off|out|uit|open maken)\b/); add(n !== null && n <= 10 ? `p 12 1 ${n}` : shut ? "p 12 1 3" : wide ? "p 12 1 10" : down ? "r 12 1 -3" : "p 12 1 4", n !== null && n <= 10 ? `the filter is at ${n}` : shut ? "the filter closes: dark, as from another room" : wide ? "the filter is wide open" : "the filter is further closed"); }
  if (HAS(x, /\b(crush|dirty|rough|ruig|vies)\b/)) add(turn("13 0", 5), off || down ? "cleaner" : "rougher"); if (HAS(x, /\b(crackle|gekraak|kraak|krakend)\b/)) add(turn("14 0", 6), off ? "no crackle" : "the crackle of the record"); if (HAS(x, /\b(rain|regen)\b/)) add(turn("14 1", 6), off || HAS(x, /stop/) ? "no rain" : "it rains outside"); if (HAS(x, /\b(fire|vuur|haard)\b/)) add(turn("14 2", 6), off ? "the fire is silent" : "you hear the fire"); if (HAS(x, /\b(purr|spint|spinnen|clover|cat|kat)\b/)) add(turn("14 3", 6), off ? "Clover is quiet" : "Clover purrs");
  if (HAS(x, /\b(arp|arpeggio|arpeggios)\b/)) add(`v 9 ${off || HAS(x, /stop/) ? 0 : 1}`, off || HAS(x, /stop/) ? "no arpeggios" : "their chords roll as arpeggios"); if (HAS(x, /\bloop\b/)) add(`v 10 ${off || HAS(x, /stop/) ? 0 : 1}`, off || HAS(x, /stop/) ? "the loop is gone" : "the loop records from their next note"); const oc = /\boctave\b/.test(x); if (oc) { const v = clamp(/(-|minus )\s?[12]\b/.test(x) ? -(n || 1) : n ?? (up ? 1 : down ? -1 : 0), -2, 2); add(`v 8 ${v}`, `their octave is ${v}`); } if (HAS(x, /\b(forget|vergeet)\b/) && HAS(x, /\b(last|laatste|tune|deuntje)\b/)) add("v 11 1", "you forget the last saved tune"); else if (HAS(x, /\breset\b/)) add("v 12 1", "every knob is as on the first day; your memory stays"); else if (HAS(x, /\b(save|bewaar|onthoud|like this|remember this|like it)\b/)) add("v 7 1", "this tune is in your memory now, and a light on the string for it"); if (HAS(x, /\b(start over|clean slate|from scratch|opnieuw|vergeet alles|schone lei)\b/)) add("v 6 1", "a clean slate");
  return { lines: L.slice(0, 10), did };
}

/* ---------- what was played, in words ---------- */
const mins = (ms) => { const m = Math.round(ms / MIN); return m < 1 ? "een halve minuut" : m === 1 ? "een minuut" : m < 90 ? `${m} minuten` : `${Math.floor(m / 60)} uur en ${m % 60} minuten`; }, top = (o) => Object.entries(o).sort((a, b) => b[1] - a[1]).map(([k]) => +k), and = (l) => l.length < 2 ? l.join("") : l.slice(0, -1).join(", ") + " en " + l.at(-1);
export function report(j) {
  const keys = top(j.keys).slice(0, 2), L = [`Samen met Glovia gejamd op de FM-1, ${mins(j.ms)} lang.`], his = top(j.kit).filter((k) => j.kit[k] > j.ms * .08).slice(0, 3).map((k) => NL.kit[k]), hers = top(j.gkit).filter((k) => j.gkit[k] > j.ms * .08).slice(0, 3).map((k) => NL.kit[k]);
  L.push(`Vooral in ${and(keys.map((k) => `${KEYS[Math.floor(k / 4)]} ${NL.mood[k % 4]}`))}, rond de ${Math.round(j.bt / Math.max(1, j.ms))} slagen per minuut.`); if (his.length) L.push(`Jij speelde ${and(his)} (${j.mine} noten), Glovia ${and(hers)} (${j.hers} noten).`);
  const more = [j.saves ? `${j.saves === 1 ? "een deuntje" : j.saves + " deuntjes"} vonden ze zo mooi dat het in haar geheugen ging` : "", j.drops ? `${j.drops === 1 ? "een keer" : j.drops + " keer"} de beat laten vallen` : "", j.peak >= 8 ? "op het hoogtepunt ging het er wild aan toe" : j.peak <= 4 ? "het bleef de hele tijd rustig en zacht" : ""].filter(Boolean); if (more.length) L.push(and(more)[0].toUpperCase() + and(more).slice(1) + "."); return L.join(" ");
}

export class GloviaJam {
  /** a song out of the library: found by his words, written out, and the FM-1 is told to fetch it */
  async song(v, x) {
    const I = await index(this.env), r = findSong(I, x, v.last || {}); if (!r) return null;
    if (r.miss) return { ok: false, miss: true, say: `You looked in all your ${I.length} old songs and ${r.miss.startsWith("a ") ? `have not got ${r.miss}` : `did not find "${r.miss.slice(0, 60)}"`}. Songs younger than about seventy years you may not play. ${r.near.length ? `Offer one of these: ${r.near.map(aboutSong).join("; ")}.` : ""}` };
    if (r.list) return { ok: true, say: `You know ${r.count} of them by heart. Some: ${r.list.map(aboutSong).join("; ")}. Name two or three and ask which one.` };
    const e = r.e, d = await songOf(this.env, e.n), T = scoreSong(e, d, r.gi ?? (v.gi ? 9 : undefined)), n = v.sn = (v.sn || Math.floor(Date.now() / 1000) % 60000) % 60000 + 1; v.T = { n, x: T }; v.title = aboutSong(e); v.last = { F: r.F || v.last?.F, seen: [e.i, ...(v.last?.seen || [])].slice(0, 25) }; this.push(v, [`v 14 ${n}`]);
    const gi = +T.split("\n")[0].split(" ")[9]; return { ok: true, say: `You looked it up and take your notes to the FM-1: ${aboutSong(e)}${r.loose ? " (not everything they asked for fits, it is the nearest you have)" : ""}. You play the melody${gi < 3 ? ` on your ${["Magic Keys", "Magic Flute", "Magic Guitar"][gi]}` : ""}, the band goes along in its style${e.i === LL ? "; it is your song together" : ""}. It begins in a few seconds. Say its name in a few words, then be quiet and play.` };
  }
  constructor(ctx, env) { this.ctx = ctx; this.env = env; this.dev = new Map(); this.seen = new Map(); this.ask = 0; ctx.blockConcurrencyWhile(async () => { this.link = (await ctx.storage.get("link")) || {}; this.jam = (await ctx.storage.get("jam")) || {}; this.last = (await ctx.storage.get("last")) || {}; }); }   // link: k -> d. jam: d -> the jam that goes on. last: k -> the one before
  owner(d) { return Object.keys(this.link).find((k) => this.link[k] === d) || ""; }
  async fetch(request) { const m = await request.json(); if (m.op === "fm1song") { const v = this.dev.get(m.d); return new Response(v?.T?.n === m.n ? v.T.x : "none", { status: v?.T?.n === m.n ? 200 : 404, headers: { "content-type": "text/plain", "cache-control": "no-store" } }); } if (m.op === "fm1") return new Response(await this.fm1(m), { headers: { "content-type": "text/plain", "cache-control": "no-store" } }); return json(await this.app(m)); }
  async fm1({ d, a, s, ip }) {
    const now = Date.now(), k = this.owner(d); let v = this.dev.get(d); if (!v) { if (this.dev.size > 60) for (const [q, x] of this.dev) if (now - x.t > 5 * MIN) this.dev.delete(q); if (this.dev.size > 200) return "G 0 0 0\n"; this.dev.set(d, v = { q: 0, L: [], n: 0 }); }
    v.gap = now - (v.t || now); v.t = now; v.ip = ip; v.was = v.s; v.s = s; if (!v.q && a) v.q = a; if (a >= v.q) v.L = [];     // a restart of this object counts on from where the FM-1 is
    if (k) await this.follow(d, k, v, now); const code = !k && now < this.ask ? (v.n ||= 1000 + crypto.getRandomValues(new Uint32Array(1))[0] % 9000) : 0;
    return `G ${k ? 1 : 0} ${code} ${v.q}\n${v.L.map((l) => l + "\n").join("")}`;
  }
  /** a jam begins when the record turns or when he plays, goes on over a pause, and is over after two still minutes (alarm) */
  async follow(d, k, v, now) {
    const s = v.s, w = v.was; let j = this.jam[d]; const plays = s.on || (w && s.mine > w.mine && s.up >= w.up); if (!j && !plays) return;
    if (!j) { j = this.jam[d] = { t: now, at: now, ms: 0, bt: 0, keys: {}, kit: {}, gkit: {}, mine: 0, hers: 0, saves: 0, drops: 0, peak: 0, rung: this.last[k]?.end > now - 15 * MIN ? 1 : 0 }; await this.keep(); }
    if (w && s.up >= w.up) { j.mine += Math.max(0, s.mine - w.mine); j.hers += Math.max(0, s.hers - w.hers); j.saves += Math.max(0, s.saves - w.saves); const dt = Math.min(v.gap, 8000); if (plays) { j.ms += dt; j.bt += s.bpm * dt; for (const [o, q] of [[j.keys, s.key * 4 + s.mood], [j.kit, s.kit], [j.gkit, s.gkit]]) o[q] = (o[q] || 0) + dt; } }
    if (plays) j.at = now; j.peak = Math.max(j.peak, s.on ? s.energy : 0);
    if (!j.rung && j.ms > 12000) { j.rung = 1; if (!(now - (this.seen.get(k) || 0) < 25e3)) { const x = `${["We zijn aan het jammen!", "Hoor je ons? We zijn aan het jammen.", "Ik zit bij het vuur met jou te jammen."][Math.floor(now / 1000) % 3]} ${KEYS[s.key]} ${NL.mood[s.mood]}, en ik heb mijn ${NL.kit[s.gkit]}. Tik en kijk mee.`; this.ctx.waitUntil(bell(this.env, k, { op: "jam", x }).catch((e) => console.log("jam bell", String(e).slice(0, 100)))); } }
    if (!(j.saved > now - 20e3)) { j.saved = now; await this.keep(); }
  }
  async keep() { await this.ctx.storage.put("jam", this.jam); if (Object.keys(this.jam).length && !(await this.ctx.storage.getAlarm())) await this.ctx.storage.setAlarm(Date.now() + 30e3); }
  async alarm() {
    const now = Date.now(); for (const [d, j] of Object.entries(this.jam)) { if (now - j.at < 2 * MIN) continue; const k = this.owner(d); if (!k || j.ms < 40e3) { delete this.jam[d]; continue; }
      const x = report(j); let ok = false; try { ok = await this.write(k, j, x); } catch (e) { console.log("jam write", String(e).slice(0, 120)); } if (!ok && (j.tries = (j.tries || 0) + 1) < 6) continue; delete this.jam[d]; this.last[k] = { t: j.t, end: j.at, x, saves: j.saves }; await this.ctx.storage.put("last", this.last); }
    await this.ctx.storage.put("jam", this.jam); if (Object.keys(this.jam).length) await this.ctx.storage.setAlarm(now + 30e3);
  }
  /** into her memory, as a moment; her journal page of the day follows from that (unwritten() in brain.js) */
  async write(k, j, x) {
    for (let i = 0; i < 5; i++) {
      const r = await readRow(this.env, k); if (!r.data) return true; const S = merge(r.data, null), id = "jam-" + j.t; if (S.moments.some((m) => m.id === id)) return true; S.moments.push({ id, t: j.t, x, p: "", jm: 1, at: Date.now() }); S.moments.sort((a, b) => (a.t || 0) - (b.t || 0));
      const w = await this.env.DB.prepare(`UPDATE glo_user SET at = ?, data = ? WHERE k = ? AND at = ?`).bind(Math.max(Date.now(), r.at + 1), JSON.stringify(S), k, r.at).run(); if (w.meta.changes) { await record(this.env, k, S).catch(() => {}); return true; }
    } return false;
  }
  view(k, now) {
    const d = this.link[k], v = d && this.dev.get(d), j = d && this.jam[d], live = v && now - v.t < (v.s.asleep ? 40e3 : 12e3) ? v.s : null;
    return { ok: true, linked: !!d, on: !!live, now: live && { ...live, title: live.song > 0 ? v.title || "" : "" }, jam: live && j ? { ...live, since: j.t, ms: j.ms, kept: j.saves } : null, last: this.last[k] && now - this.last[k].end < 36 * 60 * MIN ? this.last[k] : null };
  }
  async app({ op, k, ip, n, x, eyes }) {
    const now = Date.now(), free = [...this.dev].filter(([d, v]) => now - v.t < 25e3 && !this.owner(d)); if (eyes) this.seen.set(k, now);
    if (op === "clear") { delete this.link[k]; delete this.last[k]; await this.ctx.storage.put({ link: this.link, last: this.last }); return { ok: true }; }
    if (op === "see") return { ...this.view(k, now), ...(this.link[k] ? {} : { near: free.some(([, v]) => v.ip === ip) ? "here" : free.length ? "some" : "" }) };
    if (op === "ask") { this.ask = now + 10 * MIN; for (const [, v] of free) v.n = 0; return { ok: true, there: free.length > 0 }; }
    if (op === "unlink") { const d = this.link[k]; delete this.link[k]; if (d) { delete this.jam[d]; await this.ctx.storage.put("jam", this.jam); } await this.ctx.storage.put("link", this.link); return { ok: true }; }
    if (op === "link" || op === "mine") {
      const hit = op === "mine" ? free.filter(([, v]) => v.ip === ip) : now < this.ask ? free.filter(([, v]) => v.n && v.n === Number(n)) : []; if (hit.length !== 1) return { ok: false, error: op === "mine" ? "which" : "number" };
      this.link[k] = hit[0][0]; await this.ctx.storage.put("link", this.link); this.push(hit[0][1], ["m GLOVIA HI,_IT_IS_ME!"]); return this.view(k, now);
    }
    if (op === "do") {
      const v = this.link[k] && this.dev.get(this.link[k]); if (!this.link[k]) return { ok: false, say: "No FM-1 is linked to you yet. They can do that in the app: Opties, Jammen met de FM-1." }; if (!v || now - v.t > 20e3) return { ok: false, say: "You cannot reach the FM-1 now. JAM WITH GLOVIA has to be on, and on WiFi." };
      if (v.s.ver >= SONGS) { let r = await this.song(v, x); if (r?.miss) { const w = wish(x, v.s); if (w.lines.length && !w.old) r = null; } if (r) return r; }
      const w = wish(x, v.s); if (w.old) return { ok: false, phone: true, say: "Their FM-1 does not know songs yet: it needs the newest JAM WITH GLOVIA, 1.3.0, from error.blue/fm1." }; if (!w.lines.length) return { ok: false, say: "You did not find a knob for that. Say it with one of the names you know, such as set echo 7, more swing, arp way random, glovia takes the trumpet." };
      if (w.lines.includes("v 4 1") && this.jam[this.link[k]]) this.jam[this.link[k]].drops++; if (w.lines.some((l) => l.startsWith("v 3 "))) v.gi = 1; this.push(v, w.lines); return { ok: true, say: `Done${v.s.on ? ", it changes on the next bar" : ""}: ${w.did.join("; ")}.` };
    }
    return { ok: false, error: "no such thing" };
  }
  push(v, lines) { v.L = [...v.L, ...lines].slice(-12); v.q++; }
}

const room = (env) => env.GLOJAM.get(env.GLOJAM.idFromName("one")), call = (env, o) => room(env).fetch("https://jam/", { method: "POST", body: JSON.stringify(o) });
/** the FM-1 */
export async function fm1(request, env, url) {
  const q = url.searchParams, d = q.get("d") || "", s = state(q); if (request.method !== "GET" || !ID.test(d) || !s) return new Response("G 0 0 0\n", { status: 400 });
  const r = await call(env, { op: "fm1", d, s, a: Number(q.get("a")) >>> 0, ip: request.headers.get("cf-connecting-ip") || "" }), t = await r.text(); return new Response(t.slice(0, 410), { headers: { "content-type": "text/plain", "cache-control": "no-store" } });
}
/** and a song for it */
export async function fm1song(request, env, url) { const q = url.searchParams, d = q.get("d") || ""; return request.method === "GET" && ID.test(d) ? call(env, { op: "fm1song", d, n: Number(q.get("n")) || 0 }) : new Response("none", { status: 400 }); }
/** the app of the person */
export async function jam(request, env, k, b, take) {
  const ip = request.headers.get("cf-connecting-ip") || "", eyes = request.headers.get("x-glo-eyes") === "1"; if (request.method === "GET") return (await call(env, { op: "see", k, ip, eyes }));
  if (request.method !== "POST" || !["ask", "link", "mine", "unlink", "do"].includes(b.op)) return json({ error: "no such thing" }, 400); if (b.op !== "do" && !(await take("jl", 40, 2000))) return json({ ok: false, error: "enough" }, 429);
  return await call(env, { op: b.op, k, ip, eyes, n: Number(b.n) || 0, x: String(b.x || "").slice(0, 300) });
}
export const forgetJam = (env, k) => call(env, { op: "clear", k });
