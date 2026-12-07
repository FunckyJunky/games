'use strict';
/* =====================================================================
   THE RUBBER MAN — the story: people, names, history cards and every
   scene's logic (hotspots, ghosts, cutscenes). Art lives in art.js,
   the engine and the script API (say, choose, goScene ...) in core.js.
   ===================================================================== */

/* ---------- who talks, and how they sound ---------- */
const CHARS = {
  n:      { name: '',               voice: { sex: 'm', slot: 0, pitch: 0.80, rate: 0.93 } },   // Jack's narration
  jack:   { name: 'JACK QUILL',     voice: { sex: 'm', slot: 0, pitch: 0.84, rate: 0.97 } },
  rosa:   { name: 'ROSA GREY',      voice: { sex: 'f', slot: 0, pitch: 1.00, rate: 0.94 } },
  otto:   { name: 'OTTO SILBER',    voice: { sex: 'm', slot: 2, pitch: 1.30, rate: 1.06 } },
  widow:  { name: 'NEIGHBOUR',      voice: { sex: 'f', slot: 1, pitch: 0.80, rate: 0.90 } },
  ida:    { name: 'IDA BRANDT',     voice: { sex: 'f', slot: 1, pitch: 0.78, rate: 0.86 } },
  mira:   { name: 'MIRA',           voice: { sex: 'f', slot: 2, pitch: 1.35, rate: 1.05 } },
  prim:   { name: 'MR. PRIM',       voice: { sex: 'm', slot: 3, pitch: 1.20, rate: 1.10 } },
  vic:    { name: 'VIC VELVET',     voice: { sex: 'm', slot: 1, pitch: 0.95, rate: 0.98 } },
  clerk:  { name: 'CLERK',          voice: { sex: 'm', slot: 3, pitch: 0.55, rate: 0.85 } },
  tab:    { name: 'MR. TABULUS',    voice: { sex: 'm', slot: 2, pitch: 1.15, rate: 1.12 } },
  felix:  { name: 'FELIX GREY',     voice: { sex: 'm', slot: 3, pitch: 1.05, rate: 0.92 } },
  rubber: { name: 'THE RUBBER MAN', voice: { sex: 'm', slot: 1, pitch: 0.15, rate: 0.76 } },
  record: { name: 'THE REAL RECORD',voice: { sex: 'f', slot: 0, pitch: 0.95, rate: 0.95 } },
  radio:  { name: 'THE RECORD PLAYER', voice: { sex: 'm', slot: 1, pitch: 0.95, rate: 0.96 } },
};

/* ---------- the names you can win back (order = the ledger's order) ---------- */
const NAMES = {
  felix:   { n: 'FELIX GREY',           d: 'Clerk at the Hall of Records. Round glasses, ink on his fingers. Laughed at his own jokes before he got to the end.' },
  stern:   { n: 'DR. ABEL STERN',       d: 'Dentist, third floor. Hummed opera while he pulled teeth, and gave the children sugar afterwards. Nobody could explain it.' },
  twins:   { n: 'LENA AND PIM MARKOWSKI', d: 'Nine years old, twins. Chalked a hopscotch on the landing. The chalk is still there. Nobody can say who drew it.' },
  winter:  { n: 'SAUL WINTER',          d: 'Sold newspapers on the corner of Canal and Ninth. Shouted the headlines like a foghorn. Sold the last paper that still printed letters from its readers.' },
  bloom:   { n: 'AUGUST BLOOM',         d: 'Shoe repairer and union man. Said "we" more than "I". Watered his geraniums every evening at six.' },
  voss:    { n: 'COMMISSIONER EZRA VOSS', d: 'Chief of the Ministry\'s Finders. Brought the lists every Tuesday for six years. This week, the list brought him.' },
  otto:    { n: 'OTTO SILBER',          d: 'Photographer. Fixed pictures for the Ministry. Kept the originals under the floor, together with his courage.' },
  klein:   { n: 'ADA KLEIN',            d: 'Seamstress. Sewed a secret pocket into every coat she made, for love letters.' },
  vega:    { n: 'TOMAS VEGA',           d: 'Accordion player at the Blue Anchor. Played sad songs fast, so nobody would notice they were sad.' },
  haas:    { n: 'BENNO HAAS',           d: 'Schoolteacher. Asked his class "why?" until the Ministry asked him the same question.' },
  ida:     { n: 'IDA BRANDT',           d: 'Bookseller. Read the last page first, "so I\'m not afraid". Never once charged a child.' },
  ode:     { n: 'JOSEPHINE ODE',        d: 'Head librarian. Stamped a little star in the books of children who read past their bedtime.' },
  dusek:   { n: 'KAREL DUSEK',          d: 'Radio repairman. Could fix any set. Quietly fitted a second dial to the sets of people he trusted.' },
  lederer: { n: 'HANNA LEDERER',        d: 'Cellist in the radio orchestra. Played one wrong note on purpose every night, so listeners would know a human was playing.' },
  vic:     { n: 'VIC VELVET',           d: 'Radio announcer. The warmest voice in Inkwell. Used it, at the very end, to say something true.' },
  roos:    { n: 'MAGDA ROOS',           d: 'Night cleaner at the Hall of Records. Hummed while she mopped. Knew everyone\'s birthday from the cards, and baked for them.' },
  sander:  { n: 'LEO SANDER',           d: 'Forger. Made false identity cards for people who needed to stop being findable. Very untidy work. Very beautiful.' },
  archer:  { n: 'NELL ARCHER',          d: 'Ministry typist. Typed one deliberate mistake into every list. Seven people were never found.' },
  rosa:    { n: 'ROSA GREY',            d: 'Set out two cups every morning. Hired a detective to find a man nobody remembered.' },
};
const NAME_ORDER = ['felix', 'stern', 'twins', 'winter', 'bloom', 'voss', 'otto', 'klein', 'vega', 'haas', 'ida', 'ode', 'dusek', 'lederer', 'vic', 'roos', 'sander', 'archer'];

/* ---------- THE REAL RECORD: the history behind each chapter ---------- */
const CARDS = {
  ch1: {
    title: 'THE COMMISSAR VANISHES', place: 'Moscow, 1937 · Rome, 211 AD',
    paras: [
      'April 1937. Four men stroll beside the new Moscow–Volga Canal: Kliment Voroshilov, Vyacheslav Molotov, Joseph Stalin, and Nikolai Yezhov, chief of the secret police.',
      'Yezhov ran the worst of Stalin\'s Great Purge. On his orders, hundreds of thousands of people were arrested and shot.',
      'Then the machine turned on him. He was arrested in 1939 and shot in February 1940. Retouchers took him out of the photograph and painted canal water where he had stood. Stalin\'s censors did the same to scores of fallen officials.',
      'It is an old trick. In 211 AD the Roman emperor Caracalla had his brother and co-emperor Geta murdered, and Geta\'s memory was condemned. On a painted family portrait, his face was scraped away. That panel hangs in a Berlin museum today, the gap still there.',
    ],
    lesson: 'Those who erase people from pictures rarely stop at pictures. And no erasure is ever clean: the gap itself becomes the evidence.',
  },
  ch2: {
    title: 'WHERE THEY BURN BOOKS', place: 'Germany, 10 May 1933',
    paras: [
      'Three and a half months after Hitler came to power, students all over Germany lit bonfires "against the un-German spirit". In more than twenty university towns, they threw books into the flames.',
      'In Berlin, on the Opernplatz, tens of thousands watched as some 20,000 books burned: Heinrich Heine, Albert Einstein, Erich Maria Remarque, Erich Kästner. Kästner stood in the crowd and watched his own books burn.',
      'More than a hundred years earlier, in his play Almansor, Heinrich Heine had written: "That was only a prelude. Where they burn books, they will in the end burn people too."',
      'The square is called Bebelplatz now. Set into the cobblestones is a pane of glass. Beneath it lies an empty white library, with shelves for about 20,000 books. Micha Ullman\'s memorial shows what is missing.',
    ],
    lesson: 'It wasn\'t soldiers who lit those fires. It was students, cheered on by their neighbours, on a festive night. Cruelty often arrives dressed as a party.',
  },
  ch3: {
    title: 'THE PEOPLE\'S RECEIVER', place: 'Germany, 1933 – 1945',
    paras: [
      'In August 1933 Nazi Germany launched the Volksempfänger, the People\'s Receiver. It cost 76 Reichsmarks, about half the price of other radios, and could be paid off in instalments. Its model number, VE 301, honoured 30 January, the day Hitler took power.',
      'The slogan was: all of Germany listens to the Führer. By 1941 about two thirds of German households owned one. Propaganda minister Joseph Goebbels saw radio as the most effective way to steer the masses.',
      'Its dial showed German cities, not frequencies. When the war began in 1939, listening to foreign stations became a crime. Punishments ran from fines and confiscation to prison, camps and, later in the war, death.',
      'Still, people listened in secret, volume low, ear against the cloth of the speaker. Some paid for it dearly.',
      'The secret police were fewer than people imagined. Even at its peak in 1944, the Gestapo had about 16,000 officers for some 66 million people. Historians such as Robert Gellately found that much of what it knew came from ordinary people denouncing their neighbours.',
    ],
    lesson: 'Propaganda doesn\'t need you to believe it. It works when you are too tired, too scared or too alone to check. And a police state needs very few police when neighbours do the watching.',
  },
  ch4: {
    title: 'THE REGISTER', place: 'Amsterdam, 1941 – 1943',
    paras: [
      'The Netherlands kept one of the most thorough population registers in Europe. From 1941 every Dutch person aged 15 and over had to carry an identity card designed by a Dutch civil servant, Jacob Lentz, who was proud that it was almost impossible to forge. Jewish people\'s cards were stamped with a black J.',
      'Counting people had become the work of machines. Hollerith punch-card machines, made by Dehomag, the German subsidiary of the American company IBM, processed the German censuses of 1933 and 1939. During the war the SS used them to manage the prisoners moved in and out of the concentration camps.',
      'For the occupiers and the Dutch police, the registers and cards became tools for hunting down Jews, resistance fighters and people hiding from forced labour. About three in four Dutch Jews were murdered, the highest share in Western Europe.',
      'On the night of 27 March 1943, resistance fighters dressed as policemen, among them the artist Willem Arondéus and the sculptor Gerrit van der Veen, set fire to the Amsterdam population register. Only part of the archive burned, far less than they had hoped. Van der Veen\'s forgers also made tens of thousands of false papers.',
      'The group was betrayed. Twelve of them were executed on 1 July 1943. Before he died, Arondéus asked his lawyer to tell the world that homosexuals are not cowards.',
    ],
    lesson: 'A record is never neutral. The same list can be a memorial, or a map for hunters. What matters is who holds it, and why.',
  },
  ch5: {
    title: 'ORDINARY MEN', place: 'Józefów, Poland, 13 July 1942',
    paras: [
      'Reserve Police Battalion 101 was made up of middle-aged family men from Hamburg: dockworkers, drivers, salesmen, clerks. They had not been chosen for being fanatics.',
      'At dawn on 13 July 1942, outside the village of Józefów, their commander, Major Wilhelm Trapp, told them their task: to shoot the village\'s Jews. Then he made an offer. Any of the older men who did not feel up to it could step out.',
      'Out of roughly 500 men, about a dozen stepped out. That day the battalion murdered around 1,500 people. Historian Christopher Browning later described how most went along: not wanting to look weak, not wanting to leave the dirty work to their comrades, not wanting to stand apart.',
      'After the war, the Nuremberg principles put it plainly: acting on orders does not free a person from responsibility, if a moral choice was in fact possible.',
    ],
    lesson: 'Huge evil is built out of many small yeses. A moral choice is almost always possible. And some people do step out.',
  },
  ch6: {
    title: 'STUMBLING STONES', place: 'Cologne, 1992 – today',
    paras: [
      'On 16 December 1992 the artist Gunter Demnig set a brass-topped stone in front of Cologne\'s city hall, fifty years after Heinrich Himmler ordered the deportation of the Sinti and Roma. Soon he began laying stones for single victims of the Nazis, in the pavement in front of the last home each of them chose freely.',
      'Each stone begins with "Here lived", then a name, a year of birth and a fate. In May 2023 the 100,000th stone was laid. They lie in more than twenty countries: the largest decentralised memorial in the world.',
      'They are small on purpose. You don\'t fall over them. You stumble, look down and read. An old saying is often quoted beside them: a person is only forgotten when their name is forgotten.',
    ],
    lesson: 'Erasing people starts with small, tidy acts by ordinary people. A record is power: it matters who keeps it, and why. Remembering is not only about the past. It is how we protect the living.',
  },
};
const CARD_ORDER = ['ch1', 'ch2', 'ch3', 'ch4', 'ch5', 'ch6'];

const CHAPTERS = [
  { id: 'pro', title: 'PROLOGUE', sub: 'The Two Cups' },
  { id: 'ch1', title: 'CHAPTER ONE', sub: 'Retouched' },
  { id: 'ch2', title: 'CHAPTER TWO', sub: 'The Clean Pages Festival' },
  { id: 'ch3', title: 'CHAPTER THREE', sub: 'The Voice in Every Kitchen' },
  { id: 'ch4', title: 'CHAPTER FOUR', sub: 'The Hall of Records' },
  { id: 'ch5', title: 'CHAPTER FIVE', sub: 'The Ministry of Clean Pages' },
];

const ENDINGS = {
  stones: { n: 'SAY THEIR NAMES', d: 'You remembered enough, and the city remembered with you.' },
  cup:    { n: 'THE SECOND CUP', d: 'The Rubber Man fell. But a list you left in the hunter\'s hands found Rosa on Tuesday.' },
  back:   { n: 'HE\'LL BE BACK', d: 'You refused, but you were alone, and the list was too short.' },
  clean:  { n: 'A CLEAN PAGE', d: 'You signed. It was easy. It is always easy.' },
};

/* how strong the remembering is at the end */
function strength() {
  let s = NAME_ORDER.filter(hasName).length;
  if (F.broadcast) s += 3;
  if (F.mira) s += 2;
  if (F.negatives) s += 2;
  return s;
}
const GOOD_AT = 15;

/* =====================================================================
   SCENE LOGIC
   hot:    hotspots  {id, x, y, r, label, icon, when(), run()}
   ghosts: erased things the lens reveals {id(name id or tag), x, y, kind, when()}
   actors: characters standing in the scene {id, x, face, when()}
   ===================================================================== */
const LOGIC = {};

/* ---------------- PROLOGUE: the office ---------------- */
LOGIC.office = {
  w: 1150, bounds: [150, 1060], ground: 470, music: 'noir', rain: 0.55, indoor: true,
  actors: [{ id: 'rosa', x: 600, face: -1, when: () => F.rosa_in && !F.rosa_left }],
  ghosts: [
    { id: 'felix', x: 660, y: 470, kind: 'man', glasses: true, when: () => F.rosa_in && !F.rosa_left, after: async () => {
      F.felix_seen = 1;
      await say('rosa', 'You see something. Don\'t you. Tell me.');
      await J('Round glasses. Ink on his fingers. He\'s laughing at something you said.');
      await wait(500);
      await say('rosa', 'Then it was a terrible joke. It always was.');
      await say('rosa', '...Why do I know that?');
    } },
    { id: 'badge', x: 945, y: 330, kind: 'badge', noname: true, when: () => F.has_lens, after: async () => {
      await N('Something was here once. A badge, maybe, pinned to the side of the cabinet. Too rubbed out to read.');
      await N('Funny thing. My hand knew the shape of it.');
    } },
  ],
  hot: [
    { id: 'coat', x: 230, y: 250, r: 80, label: 'COAT RACK', icon: 'hand', when: () => !F.has_lens, run: async () => {
      sfx('cloth');
      await N('My coat, my hat, and in the inside pocket, my old lens.');
      await N('Ground from the bottom of an inkwell. My father said it could see what had been written, even after someone tried to unwrite it.');
      F.has_lens = 1; item('lens');
      await tutorial('lens');
    } },
    { id: 'window', x: 420, y: 230, r: 110, label: 'WINDOW', icon: 'eye', run: async () => {
      await N('Across the street the Ministry\'s sign glowed all night: A TIDY CITY IS A HAPPY CITY.');
      await N('The neon hummed like a lie that had learned to whistle.');
    } },
    { id: 'desk', x: 700, y: 330, r: 90, label: 'PHOTOGRAPH', icon: 'eye', when: () => F.rosa_in, run: async () => {
      if (!F.photo_back) {
        await N('The wedding photograph. Rosa in white, laughing. Beside her, holding her arm, a pink smudge in the shape of a man.');
        await N('On the back, a stamp: STUDIO LUMEN, CANAL STREET. And under it, in pencil: retouched, by order.');
        F.photo_back = 1;
        if (!F.has_lens) await N('If I wanted to see what was under that smudge, I\'d need my old lens. It was in my coat.');
        else if (!F.felix_seen) await hint('Hold the LENS near Rosa. Something is standing next to her.');
      } else if (!F.felix_seen) {
        await N(F.has_lens ? 'The smudge in the picture stood where a man would stand. Next to her. I raised the lens and looked beside her chair.' : 'The smudge. I needed my lens. It was in my coat, on the rack.');
      } else {
        await N('Retouched, by order. Studio Lumen, Canal Street. That was where the trail started.');
      }
    } },
    { id: 'radio', x: 900, y: 300, r: 60, label: 'RADIO', icon: 'hand', run: async () => {
      sfx('static');
      await N('The People\'s Receiver. The Ministry gave one to every flat. One station, no dial. Very generous. Very tidy.');
      await N('I turned it off. It took a while for the silence to come back.');
    } },
    { id: 'cabinet', x: 970, y: 330, r: 70, label: 'FILING CABINET', icon: 'eye', run: async () => {
      await N('My old case files. Half the folders are empty.');
      await N('I don\'t remember emptying them. I don\'t remember much about the years before I hung out my sign. I never thought that was strange. That\'s the strange part.');
    } },
    { id: 'rosa', x: 600, y: 270, r: 70, label: 'ROSA GREY', icon: 'talk', when: () => F.rosa_in && !F.rosa_left, run: async () => {
      if (!(F.felix_seen && F.photo_back)) {
        const l = ['Please, Mister Quill. Look at the photograph.', 'The cup knows. I keep telling myself the cup knows.', 'Everyone says I\'m tired. I\'m not tired. I\'m missing something.'];
        await say('rosa', l[(F.rosa_talk = (F.rosa_talk || 0) + 1) % l.length]);
        return;
      }
      await say('rosa', 'Will you take the case? I can pay. Not much.');
      const c = await choose(['"Keep your money. Keep the cup, too."', '"Fifteen a day, plus expenses."']);
      if (c === 0) { F.kind = 1; await say('rosa', 'Thank you. Nobody has been kind to me in a while. Nobody remembers why they should be.'); }
      else { await say('rosa', 'Fifteen. Yes. Fine. Find him, and I\'ll pay you thirty.'); }
      await J('The stamp on the back says Studio Lumen. I\'ll start with whoever held the brush.');
      await say('rosa', 'He worked at the Hall of Records, the girls at the bakery say. Then they forget they said it.');
      await say('rosa', 'I\'ll go home now. I\'ll set out two cups. Find out who the second one is for.');
      await walkTo('rosa', 1090); sfx('door'); F.rosa_left = 1;
      await N('She left. The office smelled of rain and of something else. Developer fluid. Like a photographer\'s.');
    } },
    { id: 'door', x: 1060, y: 280, r: 60, label: 'DOOR', icon: 'door', run: async () => {
      if (!F.rosa_left) { await N(F.rosa_in ? 'Not yet. I had a client, and a photograph that didn\'t add up.' : 'Nowhere to go at this hour.'); return; }
      await goScene('hall', 90, 1);
    } },
  ],
  enter: async () => {
    if (F.pro_intro) return;
    F.pro_intro = 1;
    music('noir');
    await N('Inkwell City. The rain falls black here, the gutters run like fountain pens, and the neon bleeds pink into all of it.');
    await N('Last spring the Ministry wired the whole city. A cable to every lamp post, an eye on every corner, every eye plugged into the Hall of Records.');
    await N('My name is Jack Quill. Private eye. I find what people lose. Wallets. Cats. Their nerve.');
    await N('Lately the city had been losing something else. Nobody could say what. That was the trouble.');
    sfx('static'); await wait(300);
    await say('radio', 'Good evening, Inkwell. This is the Ministry of Clean Pages. Nothing happened today. Nothing is missing. Sleep tight.', { radio: 1 });
    await N('Same broadcast every night. Same smile in the voice. You could set your watch by it, if you still trusted watches.');
    await wait(600); sfx('knock'); await wait(900);
    await N('At midnight, somebody knocked. In this town, nobody knocks at midnight with good news.');
    sfx('door'); setActor('rosa', { x: 1090, face: -1 }); F.rosa_in = 1;
    await walkTo('rosa', 600);
    await say('rosa', 'Mister Quill? They say you find people.');
    await J('They say a lot of things. Sit down, before the rain finishes the job on your coat.');
    await say('rosa', 'My name is Rosa Grey. I want you to find my husband.');
    await J('His name?');
    await say('rosa', 'Felix. Felix Grey. I... think.');
    await J('You think.');
    await say('rosa', 'Every morning I set two cups on the table. Two. I live alone, Mister Quill. I don\'t know who the second cup is for.');
    await say('rosa', 'And then I found this. In a drawer I don\'t remember filling.');
    sfx('paper');
    await N('She laid a photograph on my desk. A wedding. Her, in white, laughing at something.');
    await N('And beside her, holding her arm, nothing. A pink smudge, in the shape of a man.');
    await say('rosa', 'Everyone says I was never married. The registry says so. The radio says so. But the cup, Mister Quill. The cup knows.');
    await N('When they rub somebody out, the air skips. Like a bad frame at the picture house: a flicker, a stutter, a little static. Then the city closes over the gap.');
    await N('I\'d seen smudges like that before. On posters. On doorplates. In the eyes of people on the tram who stopped in the middle of a sentence and couldn\'t remember who they\'d been talking about.');
    await J('In this town, Mrs. Grey, people don\'t go missing. They get corrected.');
    await hint('Tap the floor to walk. Tap things, or walk up and press E or A, to look at them.');
  },
};

/* ---------------- PROLOGUE: the hallway ---------------- */
LOGIC.hall = {
  w: 1400, bounds: [70, 1330], ground: 470, music: 'noir', rain: 0.35, indoor: true,
  ghosts: [
    { id: 'stern', x: 470, y: 470, kind: 'man', hat: 'none' },
    { id: 'twins', x: 820, y: 470, kind: 'kids' },
  ],
  hot: [
    { id: 'doors', x: 470, y: 260, r: 120, label: 'DOORS', icon: 'eye', run: async () => {
      await N('Twelve doors on this floor. Last spring, four of them had names on. Now there\'s only mine.');
      await N('The others are just brass plates with nothing on them, polished by somebody who doesn\'t know why.');
    } },
    { id: 'chalk', x: 820, y: 440, r: 90, label: 'CHALK', icon: 'eye', run: async () => {
      await N('A hopscotch, chalked on the landing. One to ten, and HOME at the end.');
      await N('Nobody in this building has children. Nobody remembers having children.');
      if (!hasName('twins')) await hint('Erased things leave pink smudges. Hold the LENS near them.');
    } },
    { id: 'stairs', x: 1300, y: 280, r: 70, label: 'STAIRS', icon: 'door', run: async () => {
      sfx('steps');
      await N('Canal Street was four blocks away. The rain had all night, and so did I.');
      await startChapter('ch1');
    } },
  ],
  enter: async () => {
    if (F.hall_intro) return;
    F.hall_intro = 1;
    await N('The hallway outside my office. The lights buzz. The wallpaper peels in long, polite curls.');
    await hint('Every erasure leaves a smudge. Look for pink marks and use the LENS.');
  },
};

/* ---------------- CHAPTER ONE: Canal Street ---------------- */
LOGIC.street = {
  w: 2500, bounds: [80, 2420], ground: 480, music: 'noir', rain: 1, danger: 1,
  ghosts: [
    { id: 'winter', x: 700, y: 480, kind: 'man', hat: 'cap', when: () => F.ch === 'ch1' },
    { id: 'bloom', x: 1440, y: 300, kind: 'bust', when: () => F.ch === 'ch1' },
  ],
  hot: [
    { id: 'mascot', x: 390, y: 280, r: 90, label: 'POSTER', icon: 'eye', when: () => F.ch === 'ch1', run: async () => {
      await N('The Ministry\'s mascot. A cheerful little eraser with a bow tie and a wink. RUBBY SAYS: A CLEAN PAGE IS A HAPPY PAGE.');
      await N('The kids loved him. Kids love anything that smiles at them.');
    } },
    { id: 'news', x: 700, y: 330, r: 80, label: 'NEWSSTAND', icon: 'eye', when: () => F.ch === 'ch1', run: async () => {
      await N('A newsstand. Empty racks. A tin cup for coins, with no one to hold it out.');
      await N('Somebody used to shout here. You could still feel it in the air, like a ringing after a bell.');
    } },
    { id: 'report', x: 980, y: 280, r: 80, label: 'POSTER', icon: 'eye', when: () => F.ch === 'ch1', run: async () => {
      await N('SEEN A SMUDGE? REPORT IT TO YOUR BLOCK WARDEN.');
      await N('Report a smudge. Meaning: report anybody who remembers.');
    } },
    { id: 'widow', x: 1250, y: 300, r: 80, label: 'NEIGHBOUR', icon: 'talk', when: () => F.ch === 'ch1', run: async () => {
      const t = F.widow = (F.widow || 0) + 1;
      if (t === 1) {
        await say('widow', 'Evening, detective. Lovely weather for ink.');
        await J('Evening. Who lives next door to you?');
        await say('widow', 'Next door? Nobody. That flat has been empty for years.');
        await say('widow', 'But somebody waters the geraniums. Every evening, at six. Isn\'t that strange?');
        await J('Is it you?');
        await say('widow', '...I suppose it must be. My hands just do it. Like they\'re remembering for me.');
      } else if (t === 2) {
        await J('Studio Lumen. Is it still open?');
        await say('widow', 'Lumen? I thought... no. No, I\'m thinking of something else. Good night, detective.');
      } else await say('widow', 'Good night, detective. Mind the puddles. Some of them are deeper than they look.');
    } },
    { id: 'canal', x: 1800, y: 380, r: 110, label: 'CANAL', icon: 'eye', when: () => F.ch === 'ch1', run: async () => {
      await N('The canal. Black water, slow as an old argument.');
      await N('In the photographs they print these days, there\'s a lot more water than there used to be.');
    } },
    { id: 'lumen', x: 2200, y: 300, r: 80, label: 'STUDIO LUMEN', icon: 'door', when: () => F.ch === 'ch1' && !F.ch1_done, run: async () => {
      sfx('bell');
      await goScene('studio', 120, 1);
    } },
    { id: 'tower', x: 1000, y: 300, r: 100, label: 'GO ON', icon: 'door', when: () => F.ch === 'ch3x', run: async () => {} },
  ],
  enter: async () => {
    if (F.ch === 'ch1' && !F.street_intro) {
      F.street_intro = 1;
      await N('Canal Street. Wet cobbles, shut shops, and a wind that went through you looking for something to take.');
      await N('Above the canal the Ministry\'s hologram smiled at nobody: Rubby, fifty feet of blue light, winking every nine seconds.');
      await N('Studio Lumen was at the far end, past the bridge. The street lamps made little islands of light, and I went from one to the next like a man crossing a river on stones.');
    }
  },
};

/* ---------------- CHAPTER ONE: Studio Lumen ---------------- */
LOGIC.studio = {
  w: 1150, bounds: [90, 1060], ground: 470, music: 'tense', rain: 0.35, indoor: true,
  actors: [{ id: 'otto', x: 620, face: -1, behind: 1, when: () => !F.otto_dark }],
  hot: [
    { id: 'portraits', x: 300, y: 240, r: 120, label: 'PORTRAITS', icon: 'eye', run: async () => {
      await N('Weddings, christenings, Ministry dinners. Every third picture has a little too much wallpaper in it.');
      await N('People standing a polite distance from nobody.');
    } },
    { id: 'camera', x: 850, y: 300, r: 70, label: 'CAMERA', icon: 'eye', run: async () => {
      await N('A big old box camera on a tripod, black cloth hanging off the back like a mourning veil.');
      await N('Cameras don\'t lie. That\'s what people used to say. Cameras never lied. They didn\'t have to. Somebody did it for them afterwards.');
    } },
    { id: 'otto', x: 620, y: 260, r: 70, label: 'OTTO SILBER', icon: 'talk', when: () => !F.otto_dark, run: async () => {
      const l = ['The darkroom is through the curtain. Don\'t touch the trays. Don\'t touch anything. Don\'t look at anything too long.',
        'Just paper, detective. I keep telling myself. Just paper and silver and a little brush.',
        'Please hurry. Tuesday is close. Tuesday is always close.'];
      await say('otto', l[(F.otto_t = (F.otto_t || 0) + 1) % l.length]);
    } },
    { id: 'dark', x: 1030, y: 280, r: 60, label: 'DARKROOM', icon: 'door', when: () => F.otto_talked, run: async () => {
      await goScene('darkroom', 100, 1);
    } },
    { id: 'exit', x: 110, y: 280, r: 50, label: 'STREET', icon: 'door', run: async () => {
      await N('Not yet. Whatever this place knew, it hadn\'t told me.');
    } },
  ],
  enter: async () => {
    if (F.otto_talked) return;
    F.otto_talked = 1;
    music('tense');
    await say('otto', 'We\'re closed! Closed. Unless it\'s a portrait. Is it a portrait? Ministry rates, very reasonable.');
    await J('It\'s a question. About this.');
    sfx('paper');
    await say('otto', 'Ah. Hm. A lovely bride. Lovely... composition. Plenty of space on the left. Very modern.');
    await J('The stamp says Studio Lumen. The pencil says retouched, by order. Whose order, Mister...?');
    await say('otto', 'Silber. Otto Silber. It\'s a Ministry form, detective. They send a list. I fix the pictures.');
    await say('otto', 'A stray hair. A double chin. A man who shouldn\'t be there. It\'s just paper.');
    const c = await choose(['"A man who shouldn\'t be there?"', '"Show me the list, Otto."']);
    if (c === 0) {
      await say('otto', 'Some people don\'t fit the picture. That\'s what the form says. Does not fit the picture. I don\'t write the forms.');
    } else {
      await say('otto', 'I burn the lists! They tell me to burn them! Every Tuesday, a list, and every Wednesday, a little fire in the sink.');
    }
    await say('otto', 'Look at me. I am a small man with a small studio. If I say no, somebody else holds the brush. What difference does one brush make?');
    const d = await choose(['"To the man in the picture? All of it."', '"Fair enough. Nobody\'s a hero."']);
    if (d === 0) { F.otto_kind = 1; await say('otto', '...'); await say('otto', 'You sound like him. The clerk. He said that too.'); }
    else await say('otto', 'Exactly! Exactly. Nobody. That is what I tell myself at night. It works less and less.');
    await say('otto', 'You want to see the darkroom. Everybody who comes in with that face wants to see the darkroom.');
    await hint('The darkroom is behind the curtain on the right.');
  },
};

/* ---------------- CHAPTER ONE: the darkroom ---------------- */
LOGIC.darkroom = {
  w: 950, bounds: [80, 880], ground: 470, music: 'dread', rain: 0.15, indoor: true, danger: 1, red: 1,
  actors: [{ id: 'otto', x: 130, face: 1, when: () => F.otto_dark }],
  ghosts: [{ id: 'voss', x: 520, y: 360, kind: 'print', when: () => F.saw_print }],
  hot: [
    { id: 'print', x: 520, y: 250, r: 90, label: 'PRINT', icon: 'eye', run: async () => {
      if (!F.saw_print) {
        F.saw_print = 1;
        await N('Two prints, side by side, still wet. THE CANAL OPENING. The papers ran it last spring: four Ministry men walking by the water.');
        await N('Tonight\'s version has three men. And a little more water.');
        await hint('Use the LENS on the new print.');
      } else if (!hasName('voss')) await N('Three men, and a little more water than there should be. The lens would show me who used to be standing in it.');
      else await N('Three men. One of them is smiling, and he shouldn\'t be.');
    } },
    { id: 'trays', x: 300, y: 380, r: 70, label: 'TRAYS', icon: 'eye', run: async () => {
      await N('Developer, stop bath, fixer. In the last tray, a face floats up out of nothing, slowly, the way a memory does.');
      await N('Then it stops halfway, and stays like that. Half a face. Waiting for somebody to finish it.');
    } },
    { id: 'lines', x: 760, y: 200, r: 110, label: 'PRINTS', icon: 'eye', run: async () => {
      await N('Dozens of prints on the lines, pegged up like washing. In every one of them there\'s a gap.');
      await N('Some gaps are big as a man. Some are small. Too small.');
    } },
    { id: 'back', x: 100, y: 280, r: 50, label: 'BACK', icon: 'door', run: async () => {
      if (!hasName('voss')) await N('Not before I knew who was missing from that print.');
      else await N('Otto was standing in the doorway. He wasn\'t going to let me leave without saying something. I could tell by his hands.');
    } },
  ],
  onName: async (id) => {
    if (id !== 'voss') return;
    await wait(400);
    F.otto_dark = 1; setActor('otto', { x: 90, face: 1 }); await walkTo('otto', 200);
    await say('otto', 'Voss. You found Voss.');
    await say('otto', 'He brought the lists. Every Tuesday for six years, with a smile like a shut door. And this Tuesday, the list had his name on it.');
    await say('otto', 'And I took him out. With my little brush. So who brings the lists now, detective? Who is left to bring them?');
    await N('Even the hand that holds the eraser gets erased. The machine doesn\'t love the people who feed it. It just gets hungry again.');
    await wait(500);
    music('none'); sfx('rustle'); await wait(700);
    PROPS.prints_turn = 1; sfx('rustle');
    await N('Then the prints on the lines turned. All of them. Every pegged-up face, turning on its paper, to look at me.');
    PROPS.rm_print = 1; sfx('squeak'); await wait(300); await scare(0.5);
    await N('And in the canal print, between the three men, someone tall was standing. Someone with a head the colour of a pencil\'s end.');
    PROPS.rm_print = 0; PROPS.prints_turn = 0; flash('#f7a8c4', 0.25); shake(8, 0.4);
    await wait(500); music('tense');
    await say('otto', 'You saw. You saw him. Sometimes he is in the prints. I tell myself it\'s the chemicals.');
    await say('otto', 'Your clerk. Felix Grey. He came here, a week ago. With ink on his fingers.');
    await say('otto', 'He asked for copies. Of everything I ever retouched. All the originals. He said, Otto, somebody has to keep a second ledger.');
    await say('otto', 'I said no. I said no, detective. And then at night I made the copies anyway. My hands did it. My hands are better than me.');
    await say('otto', 'He hid them in library books. He said books are the last place they look, because they\'re too busy burning them.');
    await say('otto', 'The Clean Pages Festival is tomorrow. The library goes on the fire.');
    await say('otto', 'I still have the negatives. The originals. Under the floor. What do I do with them?');
    const c = await choose(['"Keep them hidden, Otto. Some day somebody will need to see what was there."', '"Burn them. It\'s safer for you."']);
    if (c === 0) {
      F.negatives = 1;
      await say('otto', 'Hide them. Under the floor. Under the floor, with my courage. Yes. There is room down there. There is a lot of room.');
      await say('otto', 'Here. The wedding negative. The original. Give it to her. Tell her he was laughing.');
      item('negative');
    } else {
      F.negatives = 0;
      await say('otto', 'Yes. Yes, safer. Everything is safer when it is ash.');
    }
    await J('Lock the door tonight, Otto.');
    await say('otto', 'I lock it every night. It has never once kept anything out.');
    F.ch1_done = 1;
    await goScene('street', 2150, -1);
    await wait(600);
    sfx('squeak'); PROPS.lumen_blank = 1; await wait(400);
    await N('Halfway to the bridge, I looked back. The sign over the studio was blank.');
    if (F.negatives) {
      await N('I tried to remember the photographer\'s name. Otto. Otto Silber. I said it out loud, twice, like a man hammering in a tent peg in a storm.');
      await getName('otto');
    } else {
      await N('I tried to remember the photographer\'s name. It took me three tries. On the third, I wasn\'t sure any more.');
    }
    await card('ch1');
    await startChapter('ch2');
  },
};

/* ---------------- CHAPTER TWO: the square ---------------- */
LOGIC.square = {
  w: 2700, bounds: [80, 2600], ground: 485, music: 'festival', rain: 0.25, danger: 1, fire: 1,
  actors: [
    { id: 'ida', x: 380, face: 1, when: () => !F.pages },
    { id: 'mira', x: 980, face: -1, when: () => true },
    { id: 'prim', x: 1640, face: -1, when: () => true, podium: 1 },
    { id: 'rubber', x: 2050, face: -1, when: () => PROPS.rm_square },
  ],
  ghosts: [
    { id: 'ida', x: 380, y: 485, kind: 'woman', when: () => F.pages },
    { id: 'ode', x: 2380, y: 485, kind: 'woman', glasses: true },
  ],
  hot: [
    { id: 'ida', x: 380, y: 270, r: 70, label: 'IDA BRANDT', icon: 'talk', when: () => !F.pages, run: async () => {
      if (!F.ida_talk) {
        F.ida_talk = 1;
        await say('ida', 'They emptied my shop this morning. Very polite boys. They said thank you. Every single book, they said thank you.');
        await say('ida', 'My grandmother had a saying. She got it from a poet, who got it from the devil, I expect.');
        await say('ida', 'Where they burn books, in the end they burn people too.');
        await J('Who was the poet?');
        await say('ida', 'Nobody remembers. They burned him first.');
        await J('I\'m looking for a clerk. Felix Grey.');
        await say('ida', 'The one with ink on his fingers. Yes. He hid pages in my books. Library books, borrowed and never brought back. He said a bookworm is the best safe in the world.');
        await say('ida', 'They\'re all in the fire now. If you want his pages, detective, you\'ll have to catch them.');
        await hint('Go to the bonfire.');
      } else {
        const l = ['Catch them before they land. Paper that lands in there doesn\'t come back.', 'I read the endings first, you know. So I\'m not afraid. I didn\'t read this one first.'];
        await say('ida', l[(F.ida_t = (F.ida_t || 0) + 1) % l.length]);
      }
    } },
    { id: 'band', x: 720, y: 300, r: 100, label: 'BAND', icon: 'eye', run: async () => {
      await N('A brass band in Ministry caps, playing a tune so cheerful it went round the back of your head and tapped you on the other shoulder.');
    } },
    { id: 'mira', x: 980, y: 280, r: 70, label: 'STUDENT', icon: 'talk', run: async () => {
      if (F.mira_done) {
        await say('mira', F.mira ? 'It\'s buttoned. It\'s staying buttoned. Stop looking at my coat.' : 'What? It\'s just paper, mister. Everyone\'s doing it.');
        return;
      }
      F.mira_done = 1;
      await say('mira', 'You here to burn or to watch? Watching\'s allowed. Burning\'s more fun.');
      await J('What are you burning?');
      await say('mira', 'Dunno. Whatever\'s on the list. This one\'s poems. This one\'s about... frogs? Why would a book about frogs be dangerous?');
      await J('Then why burn it?');
      await say('mira', 'Because everybody is. Because the Ministry says. Because if I don\'t, Hilde will tell everybody I didn\'t. It\'s just paper, mister.');
      const c = await choose(['"Paper remembers what people forget. Keep the frog book."', '"Suit yourself."']);
      if (c === 0) {
        F.mira = 1;
        await say('mira', 'Keep it? Where would I even... fine. Fine! It\'s going in my coat. Don\'t look at me like that.');
        await N('She buttoned her coat over the frog book and looked around as if the whole square had heard. Nobody had. That\'s how it starts, both ways.');
      } else {
        F.mira = 0; sfx('whoosh');
        await N('She threw it in. The frogs went up in a puff of sparks, and she cheered, a little late, a little too loud.');
      }
    } },
    { id: 'fire', x: 1340, y: 330, r: 120, label: 'BONFIRE', icon: 'hand', when: () => !F.pages, run: async () => {
      if (!F.ida_talk) { await N('A fire the size of a house. Everybody was laughing. I didn\'t like the way it was looking at me.'); return; }
      await N('Felix\'s pages were riding the heat. Up, up, and then down again, like sparrows that couldn\'t make up their minds.');
      await hint('Catch the pages with handwriting on them. Stay away from the embers.');
      await G_catchPages();
      await afterPages();
    } },
    { id: 'prim', x: 1640, y: 230, r: 90, label: 'MR. PRIM', icon: 'talk', run: async () => {
      const l = ['Tidy evening, sir! Have you brought something for the flames? A diary? A letter? Grandmother\'s recipes? Everything goes!',
        'Against untidiness! Against sadness! Against remembering things that make us sad!',
        'Smile, sir, you\'re in the front row of history!'];
      await say('prim', l[(F.prim_t = (F.prim_t || 0) + 1) % l.length]);
    } },
    { id: 'library', x: 2400, y: 280, r: 90, label: 'LIBRARY', icon: 'eye', run: async () => {
      await N('The library steps. The doors stand open. Inside, the shelves are bare, all the way up, like a mouth with no teeth.');
    } },
    { id: 'leave', x: 2580, y: 300, r: 70, label: 'TO THE RADIO TOWER', icon: 'door', when: () => F.rm_seen, run: async () => {
      await card('ch2');
      await startChapter('ch3');
    } },
  ],
  enter: async () => {
    if (F.square_intro) return;
    F.square_intro = 1;
    music('festival');
    await N('The Clean Pages Festival. The whole city came out, like it did every year now. There was a band. There were sausages. There was a fire the size of a house.');
    focus(1480);
    await say('prim', 'Citizens of Inkwell! Tonight, we tidy!', { far: 1 });
    sfx('cheer');
    await say('prim', 'Against books that ask too many questions: into the flames! Against stories that make us sad: into the flames! Against names nobody needs to remember: into the flames!', { far: 1 });
    sfx('cheer');
    focus(null);
    await N('They weren\'t soldiers. That was what got under my collar. They were students. Shopkeepers. Kids I\'d seen buying ice cream. They were having a lovely time.');
    await hint('Ida Brandt, the bookseller, is by her empty stall on the left.');
  },
};

async function afterPages() {
  F.pages = 1; music('dread');
  await N('Six pages. Felix\'s handwriting, small and neat, like a man trying not to take up too much room.');
  await say('felix', 'THE SECOND LEDGER. The people they took out of the world. Written down, so that somebody remembers.', { written: 1 });
  await N('Under it, names. The first one: Ada Klein.');
  await getName('klein'); await getName('vega'); await getName('haas');
  await say('felix', 'I know how they find them. They find them with my cards. My beautiful, tidy cards. God forgive me, Rosa. I made them so neat.', { written: 1 });
  await N('So the clerk had a guilty conscience. In my experience that\'s the only kind worth having.');
  sfx('squeak'); await wait(500);
  await N('When I turned round, Ida\'s stall was empty. Her chair was still rocking.');
  focus(jack.x + 330); await wait(600);
  PROPS.rm_square = 1; setActor('rubber', { x: jack.x + 620, face: -1 }); sfx('sting'); shake(5, 0.4);
  await N('And across the square, through the smoke, I saw him for the first time.');
  await N('Tall. A good suit. White gloves gone grey at the fingertips. And where his head should be, a block of pink rubber, worn down at the top from use.');
  await say('rubber', 'Good evening, detective. Lovely fire.', { far: 1 });
  await N('He tipped his hat to me. Like we were old friends.');
  sfx('squeak'); PROPS.rm_square = 0; flash('#f7a8c4', 0.2);
  await wait(500); focus(null);
  if (F.mira) {
    setActor('mira', { x: jack.x + 160, face: -1 });
    await say('mira', 'Mister! The tall man. He looked at my coat. He looked right at the frog book.');
    await J('Then keep it buttoned. And keep it.');
  }
  F.rm_seen = 1; music('noir');
  await hint('Felix\'s ledger mentions a Tuesday broadcast. The radio tower is to the right.');
}

/* ---------------- CHAPTER THREE: radio tower lobby ---------------- */
LOGIC.lobby = {
  w: 1200, bounds: [80, 1120], ground: 470, music: 'radio', rain: 0.3, indoor: true, danger: 1,
  ghosts: [{ id: 'dusek', x: 380, y: 470, kind: 'man', hat: 'cap' }],
  actors: [{ id: 'clerk', x: 700, face: -1, desk: 1 }],
  hot: [
    { id: 'radios', x: 330, y: 260, r: 110, label: 'DISPLAY', icon: 'eye', run: async () => {
      await N('A pyramid of People\'s Receivers, all glowing, all playing the same station at the same moment. ONE CITY. ONE VOICE.');
      await N('Cheap as a sandwich. Every set the same: one station, one voice, no dial to turn.');
    } },
    { id: 'clerk', x: 700, y: 280, r: 70, label: 'RECEPTIONIST', icon: 'talk', run: async () => {
      const l = ['Do you have an appointment? Nobody has an appointment. Go up. Everyone goes up eventually.', 'The elevator is out of order. It has been out of order since it learned to go down.', 'I don\'t listen to the radio. I don\'t need to. I know what it says.'];
      await say('clerk', l[(F.clerk_t = (F.clerk_t || 0) + 1) % l.length]);
    } },
    { id: 'lift', x: 900, y: 280, r: 60, label: 'ELEVATOR', icon: 'eye', run: async () => {
      await N('OUT OF ORDER, by order.');
    } },
    { id: 'stairs', x: 1100, y: 280, r: 60, label: 'STAIRS UP', icon: 'door', run: async () => {
      sfx('steps'); await goScene('booth', 120, 1);
    } },
  ],
  enter: async () => {
    if (F.lobby_intro) return;
    F.lobby_intro = 1;
    await N('Every flat in Inkwell had a People\'s Receiver. The Ministry called it a gift. I\'d started calling it a leash.');
    await N('Felix had written in the margin of his ledger: Tuesday broadcast. They read the names out before. Before what, he didn\'t say. I had a feeling I didn\'t want to find out.');
  },
};

/* ---------------- CHAPTER THREE: the broadcast studio ---------------- */
LOGIC.booth = {
  w: 1250, bounds: [90, 1170], ground: 470, music: 'radio', rain: 0.2, indoor: true, danger: 1,
  actors: [{ id: 'vic', x: 760, face: -1, when: () => !F.vic_gone }],
  ghosts: [{ id: 'lederer', x: 300, y: 470, kind: 'cello' }],
  hot: [
    { id: 'vic', x: 760, y: 260, r: 70, label: 'VIC VELVET', icon: 'talk', when: () => !F.vic_gone, run: async () => {
      if (!F.vic_talk) {
        F.vic_talk = 1;
        await J('You read the evening news.');
        await say('vic', 'I read the evening nothing. Nothing happened today. Took me six years to say it that smooth.');
        await J('Do you believe it?');
        await say('vic', 'Believe it? Pal, nobody has to believe it. That\'s the trick nobody gets.');
        await say('vic', 'You don\'t make them believe the lie. You make them too tired to carry the truth. Say a thing every night, nice and warm, and after a while, checking feels rude.');
        await say('vic', 'And the ones who check anyway? Well. They stop having names.');
        await J('Tuesday\'s broadcast. What\'s on it?');
        await say('vic', 'Pre-recorded. Ministry seal. I don\'t even read it any more. Some things are too important for a human voice. It\'s on the turntable, if you\'re nosy.');
      } else {
        await say('vic', F.heard_record ? 'Go home, pal. Make some coffee. You won\'t even notice.' : 'Go on, play it. It\'s a real toe-tapper.');
      }
    } },
    { id: 'record', x: 520, y: 320, r: 70, label: 'TURNTABLE', icon: 'hand', run: async () => {
      if (F.heard_record) { await N('Tuesday\'s record. I didn\'t need to hear it twice. Once was more than enough.'); return; }
      F.heard_record = 1; sfx('needle'); await wait(500);
      await say('radio', 'Citizens. Some names have been found to be untidy. The following persons never existed.', { radio: 1 });
      await say('radio', 'Felix Grey. Rosa Grey.', { radio: 1 });
      await wait(700);
      await say('radio', 'Jack Quill.', { radio: 1 });
      sfx('needle_off'); shake(3, 0.3);
      await N('There it was. My own name, in that warm, buttery voice. Never existed. Scheduled for Tuesday.');
      await say('vic', 'Ah. Hm. That\'s... awkward. Nothing personal, pal. I just read the cards.');
      await say('vic', 'Can I give you some advice? Go home. Make a cup of coffee. When it happens, you won\'t even notice. Nobody ever notices. That\'s the beauty of it.');
      await N('The clock over the booth said three minutes to the nightly broadcast. The microphone was right there, shining like a promise.');
      await hint('The microphone is in the booth.');
    } },
    { id: 'mic', x: 900, y: 280, r: 70, label: 'MICROPHONE', icon: 'talk', when: () => F.heard_record && !F.mic_done, run: async () => {
      F.mic_done = 1;
      const c = await choose(['"Get out of the chair, Vic. Tonight the news has something in it."', '"Not my station." (leave quietly)']);
      if (c === 0) {
        F.broadcast = 1;
        await say('vic', 'You\'re crazy. You know that?');
        await wait(400);
        await say('vic', '...Here. The red switch. Press it hard, it sticks.');
        sfx('switch'); PROPS.on_air = 1; music('none'); await wait(500);
        await J('Good evening, Inkwell. This isn\'t the Ministry. My name is Jack Quill, and tonight, something happened.');
        await J('These people lived.');
        for (const id of NAME_ORDER) if (hasName(id)) { await J(NAMES[id].n.replace(/^DR\. /, 'Doctor ') + '.', { quick: 1 }); }
        await J('Remember them.');
        await wait(600); PROPS.on_air = 0;
        await N('In a thousand kitchens, a thousand People\'s Receivers said the names. Soup spoons stopped halfway to mouths.');
        await N('Somewhere, a woman set down a second cup, and for the first time in a year, she knew why.');
        await wait(400);
        sfx('squeak'); await wait(200); sfx('squeak'); PROPS.flicker = 1;
        await say('vic', 'He\'s coming up the stairs. He never takes the elevator. He likes the stairs.');
        await say('vic', 'Go, pal. Out the back. Go!');
      } else {
        F.broadcast = 0;
        await say('vic', 'Smart. Smart man. Smart men live longer. Not better. Just longer.');
        await wait(400); sfx('squeak'); PROPS.flicker = 1;
        await say('vic', 'Uh oh. You hear that? He\'s on the stairs. Didn\'t take him long. Back way, pal. Go.');
      }
      PROPS.flicker = 0;
      await N('The back corridor ran the whole length of the building: storerooms, wardrobes, curtains. Behind me, slow and patient, came the squeak.');
      await tutorial('chase');
      await G_chase({ scene: 'corridor' });
      await afterChase3();
    } },
    { id: 'clock', x: 640, y: 150, r: 60, label: 'CLOCK', icon: 'eye', run: async () => {
      await N('The studio clock. No numbers on it, just the word NOW, twelve times.');
    } },
    { id: 'back', x: 110, y: 280, r: 50, label: 'STAIRS', icon: 'door', run: async () => {
      await N(F.heard_record ? 'The stairs. He\'d be coming up those. I wasn\'t going down them.' : 'I came up here for a reason. I wasn\'t leaving without it.');
    } },
  ],
  enter: async () => {
    if (F.booth_intro) return;
    F.booth_intro = 1;
    await N('The broadcast studio. Soundproof walls, padded like a cell. A glass booth, a microphone, a red light that says ON AIR, and a man with hair like a fresh-poured record.');
    await say('vic', 'Well, well. A real live listener. We don\'t get many. Mostly they just... listen.');
  },
};

async function afterChase3() {
  await goScene('street', 1050, 1, { dawnless: 1 });
  await N('I came out onto Canal Street, three blocks from where I\'d started. My lungs were full of rain.');
  if (F.broadcast) {
    sfx('static');
    await say('vic', 'This is Vic Velvet. That was the news. That was... the first real news in six years. Good night, Inkw...', { radio: 1, far: 1 });
    sfx('static'); await wait(700);
    await N('Every radio on the street went quiet in the middle of the word.');
    await N('Later I found his name in a smudge on the tower\'s sign. The warmest voice in Inkwell. I wrote it in the ledger with the others.');
    await getName('vic');
  } else {
    sfx('static');
    await say('radio', 'Good evening, Inkwell. Nothing happened today. Nothing is missing.', { radio: 1, far: 1 });
    await N('From every window, the same warm voice, saying the same warm nothing. Vic was still on the air. Smart men live longer.');
  }
  await card('ch3');
  await startChapter('ch4');
}

/* ---------------- CHAPTER FOUR: the Hall of Records ---------------- */
LOGIC.archive = {
  w: 2300, bounds: [80, 2220], ground: 475, music: 'archive', rain: 0.2, indoor: true, danger: 1,
  actors: [{ id: 'tab', x: 620, face: -1, when: () => !F.burn_choice }],
  ghosts: [
    { id: 'roos', x: 1350, y: 475, kind: 'woman' },
    { id: 'sander', x: 2050, y: 475, kind: 'man', glasses: true },
  ],
  hot: [
    { id: 'tab', x: 620, y: 260, r: 70, label: 'MR. TABULUS', icon: 'talk', when: () => !F.burn_choice, run: async () => {
      const l = F.quill_card
        ? ['Your card? Yes, yes, I saw it. Finder, first class. Very distinguished. We all thought you\'d come back one day.', 'Memory corrected, at own request. Very sensible. Very tidy. I\'ve thought about it myself.']
        : ['Four minutes, detective. Anyone in the city, in four minutes. I\'ve done it in three.', 'The drawers are alphabetical. Of course they are. What else would they be?', 'I only make the cards. I don\'t decide anything. Deciding is upstairs.'];
      await say('tab', l[(F.tab_t = (F.tab_t || 0) + 1) % l.length]);
    } },
    { id: 'tabulator', x: 470, y: 300, r: 80, label: 'TABULATOR', icon: 'eye', run: async () => {
      if (!F.tab_machine) {
        F.tab_machine = 1;
        await N('A machine the size of a tram, humming, blinking, eating punch cards and spitting them out sorted. Cables ran from its back up into the dark, toward every lamp post in Inkwell.');
        await say('tab', 'The Tabulator! Isn\'t she lovely? Punch a card for every citizen, and she\'ll sort the whole city by any question you like.');
        await say('tab', 'Bakers. Dreamers. People who ask why. People who hum old songs. Four minutes. She\'s done it in three.');
        await N('A machine doesn\'t hate anybody. That was what made it so good at this.');
      } else await N('The Tabulator hummed and sorted. Somewhere in that hum was everybody I knew.');
    } },
    { id: 'cat', x: 880, y: 300, r: 90, label: 'CARD CATALOGUE', icon: 'hand', run: async () => {
      await G_catalogue();
    } },
    { id: 'ledger', x: 1150, y: 300, r: 70, label: 'GREAT LEDGER', icon: 'eye', run: async () => {
      await N('The Great Ledger. The index of the index. Every column perfectly straight.');
      await N('Like rows of headstones, I thought. Then I wished I hadn\'t.');
    } },
    { id: 'mop', x: 1350, y: 380, r: 70, label: 'MOP AND BUCKET', icon: 'eye', run: async () => {
      await N('A mop and a bucket, the water still warm. Somebody was mopping here a minute ago, humming. I could almost hear the tune.');
    } },
    { id: 'desk', x: 1760, y: 320, r: 80, label: 'FELIX\'S DESK', icon: 'hand', run: async () => {
      if (!F.heard_felix) {
        F.heard_felix = 1;
        await N('Felix\'s desk. Neat as a pin. One locked drawer, and a phonograph with a wax cylinder on it, labelled in his small hand: FOR ROSA.');
        await N('I wound it up. I don\'t know why I held my breath.');
        sfx('needle'); music('none'); await wait(600);
        await say('felix', 'Rosa. If you\'re hearing this, I\'ve been tidied. Don\'t be frightened. Well. Be a little frightened. I always was.', { radio: 1 });
        await say('felix', 'I want you to know what I did. I built the Registry. The cards, the cross-files, the identity cards nobody can forge. I was so proud. I showed you the watermark, remember? You said it looked like a fish.', { radio: 1 });
        await say('felix', 'Then the Ministry asked for a list. Just a list, they said. By category. Bakers. Dreamers. People who ask why. I made it in four minutes. I\'d done it in three.', { radio: 1 });
        await say('felix', 'Every name I put on a list was gone by Tuesday.', { radio: 1 });
        await say('felix', 'I can\'t unmake what I made. But I can do two things. I can write down every name they took. And I can make sure the Rubber Man never reads my cards again.', { radio: 1 });
        await say('felix', 'I\'m sorry I won\'t be home for coffee. Set my cup out anyway. Please.', { radio: 1 });
        sfx('needle_off'); await wait(800); music('archive');
        await N('I stood there a long time after the needle hissed into silence.');
        await N('Under the cylinder was a card in Felix\'s writing. The key is filed where the Ministry never looks: under the first name in my second ledger.');
        F.keynote = 1;
        await hint('The first name in Felix\'s ledger is in your JOURNAL. Look it up in the card catalogue.');
        return;
      }
      if (!F.key) { await N('Locked. The key is filed where the Ministry never looks. Under the first name in Felix\'s ledger.'); return; }
      if (F.burn_choice) { await N('An empty drawer. Felix kept nothing else.'); return; }
      sfx('drawer');
      await N('The key fitted. In the drawer: a thick black book, every page full, and a box of matches with a note tied round it.');
      item('ledger');
      await say('felix', 'If they come for the cards, burn the cards. Keep the ledger. A list in the hunter\'s hand is a map. A list in a friend\'s hand is a memorial.', { written: 1 });
      await N('Felix had worked out something it took me far too long to learn. Remembering and recording aren\'t the same thing.');
      await say('tab', 'Detective? What have you got there? Those are Registry matches. Those are not for... detective?');
      const c = await choose(['Burn the cards.', 'Leave them. Records are records.']);
      F.burn_choice = 1;
      if (c === 0) {
        F.burned = 1; sfx('match'); await wait(400);
        await N('Felix\'s matches were damp at the edges. The third one caught.');
        PROPS.fire = 1; sfx('whoosh'); music('dread');
        await say('tab', 'No! No, no, no! Do you know how long it took to alphabetise the H\'s?!');
        await N('The cards went up like a flock of white birds. Name after name after name, gone where no list could follow. Somewhere a woman with a second cup became very hard to find.');
      } else {
        F.burned = 0;
        await N('I put the matches in my pocket. Paper is paper, I told myself. It was the kind of thing I used to tell myself a lot.');
        await N('Behind me, Tabulus was already straightening the drawers I\'d touched. One card stuck out a little: GREY, ROSA. He pushed it back in, very neatly.');
      }
      sfx('squeak'); await wait(300); sfx('squeak'); shake(4, 0.4);
      await N('And there it was again. The squeak. Patient, like a shoe on a gym floor. He was in the Hall.');
      await tutorial('chase');
      await G_chase({ scene: 'stacks' });
      await afterChase4();
    } },
    { id: 'door', x: 100, y: 280, r: 50, label: 'DOOR', icon: 'door', run: async () => {
      await N('Locked behind me. The Hall of Records keeps what comes in.');
    } },
  ],
  enter: async () => {
    if (F.archive_intro) return;
    F.archive_intro = 1;
    await N('The Hall of Records, where Inkwell kept itself on file. Every soul in the city on a card the size of a playing card: name, address, habits, friends, faith, a little photograph.');
    await N('Felix\'s cards. Felix\'s beautiful, tidy cards.');
    await say('tab', 'A visitor! Wonderful! We so rarely get visitors. Mostly we get requests.');
    await say('tab', 'Tabulus, Head Registrar. Isn\'t it magnificent? Every citizen filed and cross-filed. Ask me for anyone. Anyone! Four minutes. I\'ve done it in three.');
    await J('What do you do with them all?');
    await say('tab', 'Do? We keep them. Perfectly. What other people do with them is not my department. I only make the cards.');
    await say('tab', 'Have you seen the new identity cards? Watermarked. Unforgeable. Felix designed them. Brilliant boy.');
    await J('Felix Grey.');
    await say('tab', 'Who?');
    await wait(600);
    await say('tab', 'I\'m sorry. Who? I had it on the tip of my... how funny. My stamping hand is shaking.');
  },
};

async function afterChase4() {
  PROPS.fire = 0;
  await N('The door at the end of the stacks was gone. Rubbed out. Just a pink wall, still warm.');
  sfx('squeak'); await wait(600); sfx('squeak');
  await N('Behind me, the squeak stopped. A gloved hand settled on my shoulder, light as a librarian\'s.');
  await say('rubber', 'There you are, Jack. I\'ve been looking for you for years. You used to be so much easier to find.');
  await fadeWhite();
  await card('ch4');
  await startChapter('ch5');
}

/* ---------------- CHAPTER FIVE: the Ministry ---------------- */
LOGIC.ministry = {
  w: 2100, bounds: [80, 1820], ground: 480, music: 'white', rain: 0, indoor: true, white: 1, danger: 1,
  actors: [
    { id: 'clerk', x: 520, face: 1, desk: 1, stamp: 1 },
    { id: 'clerk', x: 820, face: 1, desk: 1, stamp: 1, tag: 'c2' },
    { id: 'clerk', x: 1300, face: -1, desk: 1, stamp: 1, tag: 'c3' },
    { id: 'rubber', x: 1960, face: -1, desk: 1, big: 1 },
  ],
  ghosts: [{ id: 'archer', x: 1060, y: 480, kind: 'typist' }],
  hot: [
    { id: 'c1', x: 520, y: 290, r: 70, label: 'CLERK', icon: 'talk', run: async () => {
      const l = ['Approved.', 'I just stamp. Somebody else decides.', 'If I stop, someone else stamps. So what\'s the difference?'];
      await say('clerk', l[(F.c1 = (F.c1 || 0) + 1) % l.length]); sfx('stamp');
    } },
    { id: 'c2', x: 820, y: 290, r: 70, label: 'CLERK', icon: 'talk', run: async () => {
      const l = ['It\'s not my department.', 'Everybody else is stamping.', 'I have a family. You understand.'];
      await say('clerk', l[(F.c2 = (F.c2 || 0) + 1) % l.length]); sfx('stamp');
    } },
    { id: 'c3', x: 1300, y: 290, r: 70, label: 'CLERK', icon: 'talk', run: async () => {
      const l = ['I don\'t read them. I only stamp them. Reading would slow me down.', 'Orders are orders.', 'Somebody has to do it. Better someone careful, like me.'];
      await say('clerk', l[(F.c3 = (F.c3 || 0) + 1) % l.length]); sfx('stamp');
    } },
    { id: 'desk', x: 1780, y: 280, r: 100, label: 'THE BIG DESK', icon: 'talk', run: async () => { await confrontation(); } },
  ],
  enter: async () => {
    if (F.min_intro) return;
    F.min_intro = 1;
    music('white');
    await N('I woke up somewhere white. Not bright. Just white. Like a page nobody had written on yet.');
    await N('Or a page somebody had worked very, very hard on.');
    await N('Desks in rows, going on further than rows should go. At each desk a clerk with no face, stamping. Stamp. Stamp. Stamp. Like a clock that had found religion.');
    await hint('At the far end, a desk bigger than a house.');
  },
};

async function confrontation() {
  music('dread'); focus(1640);
  await say('rubber', 'Detective Quill. Sit. You look tired. You always looked tired. Even when you worked here.');
  await J('I never worked here.');
  await say('rubber', 'Of course you did. Finder, first class. The best I ever had. You could find anyone in Inkwell in an afternoon.');
  await say('rubber', 'You found the dentist. You found the teacher. You found the twins on the second floor.');
  await say('rubber', 'And then one day you came to me and you said: I can\'t sleep. Take it away. So I did. I\'m very good at taking things away.');
  shake(6, 0.6); sfx('sting');
  await N('And the floor came up to meet me. Because I remembered. Not all of it. Enough.');
  await N('A door on the second floor. Chalk on the landing. Two small faces looking up at the man in the good coat, who had come to take them for a little ride.');
  await J('...Lena and Pim.');
  await say('rubber', 'There, you see? That\'s what remembering gets you. Pain. Untidy, useless pain.');
  await say('rubber', 'Do you know what I am, detective? People think I\'m a monster. I\'m not. I\'m a job.');
  await say('rubber', 'Every clerk who stamps. Every neighbour who looks away. Every photographer who fixes a picture. Every girl who throws a book on the fire. Every man who says: not my department.');
  await say('rubber', 'Each of them rubs out just a little. I\'m what all that rubbing looks like, when you add it up.');
  PROPS.rm_faces = 1; sfx('sting');
  await N('He took off his hat. In the pink rubber of his head, faces were turning, pressed in like fossils. Otto. Tabulus. Vic. The happy crowd at the fire.');
  await N('And mine. Mine most of all.');
  PROPS.rm_faces = 0;
  await say('rubber', 'Here is my offer. Sign, and I\'ll take it all away. Your guilt. Rosa\'s grief. The two cups. Everybody gets a clean page.');
  await say('rubber', 'Isn\'t that kind? Isn\'t that what you asked for, the first time?');
  PROPS.form = 1; sfx('paper');
  await N('He slid a form across the desk. VOLUNTARY CORRECTION. A fountain pen lay on it, already uncapped.');
  const c = await choose(['Sign the form.', '"No. I\'ll carry it."']);
  PROPS.form = 0;
  if (c === 0) { await endingClean(); return; }
  await J('No.');
  await say('rubber', 'No?');
  await J('I found them. Lena and Pim Markowski. They had chalk on their hands. I remember now, and I\'m going to keep remembering, every day, because forgetting is how you got me the first time.');
  await say('rubber', 'That is very... untidy of you.');
  await N('I opened Felix\'s ledger. I didn\'t have a weapon. I had a list.');
  await G_sayNames();
}

/* ---------------- endings ---------------- */
async function endingClean() {
  F.signed = 1;
  sfx('pen'); await wait(800);
  await N('I signed. It was easy. It\'s always easy. That\'s the whole trick.');
  await fadeWhite();
  await goScene('office', 640, -1, { white: 1 });
  music('none'); rainLevel(0);
  await N('Inkwell City. The rain falls clear now. Nothing happened today. Nothing is missing.');
  await N('I have a nice office. A nice view of a nice sign. I sleep fine.');
  await wait(800);
  await sceneCups(1);
  await card('ch5');
  await theEnd('clean');
}

async function endingGood() {
  const cupEnd = !F.burned;
  await N('In the end, he was small. Small enough to fit in a pencil case. He always had been. He just had a lot of help.');
  sfx('pickup');
  await N('I picked him up and put him in my pocket, next to the matches.');
  await fadeWhite();
  await goScene('epilogue', 260, 1);
  music('hope'); rainLevel(0.15);
  await N('They put little brass stones into the pavement in front of the doors where people used to live. A name, a few words. Small enough to trip over. That was the idea. You trip, you look down, you read.');
  await N('Every morning someone polishes them. I don\'t know who. Nobody is on a list for it.');
  if (!cupEnd) {
    await walkTo('jack', 820);
    await say('rosa', 'Mister Quill.');
    await N('Rosa Grey, at the stone in front of number nine. When the registry burned, the Ministry couldn\'t find her on Tuesday. They couldn\'t find anybody.');
    await say('rosa', 'HERE LIVED FELIX GREY. CLERK. HE KEPT THE NAMES. It\'s good. He would have made a joke about it. A terrible one.');
    await say('rosa', 'I set out two cups this morning. I know why, now.');
    await J('Does it help?');
    await say('rosa', 'No.');
    await wait(700);
    await say('rosa', 'Yes. It helps that it hurts.');
    if (hasItem('negative')) {
      await N('I gave her Otto\'s negative. She held it up to the light, and for a second there were two people laughing at a terrible joke.');
    }
    await card('ch5'); await card('ch6');
    await theEnd('stones');
  } else {
    await walkTo('jack', 820);
    await N('Number nine. Felix\'s stone was there. Next to it, the pavement was bare.');
    await N('I hadn\'t burned the cards. On Tuesday morning, while I was in the white, the Ministry looked up GREY, ROSA, and found her in under four minutes.');
    await N('I raised the lens.');
    await getName('rosa');
    await N('I had them lay her stone next to his. ROSA GREY. SET OUT TWO CUPS.');
    await N('Now I set out two cups, every morning, in my office. I know exactly who the second one is for.');
    await card('ch5'); await card('ch6');
    await theEnd('cup');
  }
}

async function endingBack() {
  await N('He was smaller. But not small enough. My voice was the only one in that white room, and the list was short. Lists like that are always too short.');
  await say('rubber', 'Remember me, detective? Of course you will. I\'ll be back. I always come back, whenever people get tired.');
  PROPS.rm_escape = 1; sfx('squeak');
  await N('He folded himself into a crack in the page and was gone.');
  PROPS.rm_escape = 0;
  await fadeWhite();
  await goScene('street', 1100, 1);
  music('noir'); rainLevel(1);
  await N('I walked out into the rain with a short list and a long night. It was a start.');
  await N('Somewhere behind me, very faint, something squeaked. It could have been a shoe on a wet street. It could have been anything.');
  await card('ch5'); await card('ch6');
  await theEnd('back');
}

/* the white office and the cups (bad ending) */
async function sceneCups() {
  await N('Across town, a woman sets one cup on her kitchen table. She stands there a moment, as if she has forgotten something.');
  await N('Then she puts the kettle on, and the moment passes, the way everything passes, when nobody holds on to it.');
}

/* ---------------- chapter starts ---------------- */
const CHAPTER_START = {
  pro: async () => { await goScene('office', 420, -1); },
  ch1: async () => { await goScene('street', 140, 1); },
  ch2: async () => { await goScene('square', 160, 1); },
  ch3: async () => { await goScene('lobby', 120, 1); },
  ch4: async () => { await goScene('archive', 140, 1); },
  ch5: async () => { await goScene('ministry', 140, 1); },
};

/* tutorials shown once */
async function tutorial(k) {
  if (F['tut_' + k]) return;
  F['tut_' + k] = 1;
  if (k === 'lens') await hint('Hold the LENS button (bottom right), or L / Shift, or X on a controller. Erased things show up inside the glass.');
  if (k === 'chase') await hint('Run right, away from him. When his eyes start to glow, HIDE behind a curtain or in a wardrobe (tap it, or E / A).');
}
