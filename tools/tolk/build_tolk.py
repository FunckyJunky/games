#!/usr/bin/env python3
"""build_tolk.py: TOLK-CUBE's dictionary (Dutch <-> Ukrainian, with English) for the cube's SD card.

  TOLK_RAW=/tmp/tolkraw python3 tools/tolk/build_tolk.py        (first: tools/tolk/fetch_sources.sh)

Writes public/tolk/data/: the files TOLK-CUBE downloads into A:\\TOLK\\ (manifest.json lists them with md5).

Where the words come from (see fetch_sources.sh): Wiktionary (Dutch and Ukrainian words with English meanings,
Dutch words with Dutch meanings, word forms, Ukrainian stress), dmklinger/ukrainian (more Ukrainian meanings,
stressed forms, how common a word is), FreeDict nld-eng / eng-nld, Open Dutch WordNet and mythes-uk (synonyms),
Tatoeba (Dutch-Ukrainian sentence pairs), and our own military glossary and phrasebook (military.tsv,
phrases.tsv, the phrases of the game Tussen de Linies).
Dutch <-> Ukrainian: the open sources have almost no direct pairs, so words are matched through the English
meanings both sides share ("soldaat" = soldier = "солдат"), weighted by how specific that meaning is. The curated
glossary and phrasebook are direct.

The files
  ent{N}.dat   the entries in chunks: each chunk is zlib-compressed and holds, inflated (at most 8192 bytes),
               entries one after another: u16 length + UTF-8 text (format below). Parts of at most 16 MB.
  ent.chk      per chunk: u32 first entry id, u32 where (part << 24 | offset), u16 compressed size, u16 size
  idx{N}.dat   the search keys, sorted, in blocks of at most 4096 bytes (zlib-compressed each):
               [u8 keylen][key][u24 entry][u8 flags][u8 score]... (until the block's end)
  idx.dir      per block: u32 where (part << 24 | offset), u16 compressed size, u8 keylen, its first key
               (the cube keeps this in memory)
  topics.txt   the glossary's and phrasebook's topics: "#code<TAB>NL<TAB>UA<TAB>EN<TAB>kind" + a line of entry ids
  info.json    version, counts, the sources
  manifest.json  {ver, files: [{name, size, md5}], total}; manifest.txt the same for the cube
Keys are normalised like the cube does it (norm()): lower case, no stress marks or accents, apostrophes as ',
only letters, digits, space, - and '.
flags: bits 0-2 the kind (0 Dutch, 1 Ukrainian, 2 English, 3 glossary card, 4 phrase card, 5 swear word), bit 3 a word form
(not the headword), bit 4 has a translation. score: higher = more common / more useful (results are ranked by it).

Entry text: lines. The first: "<kind>\t<headword>\t<short answer>" (what a list row shows). Then, by first char:
  h headword (Ukrainian: with stress)       t transliteration (Ukrainian in Latin letters)     i IPA
  p part of speech + grammar ("noun · pl. soldaten")
  T translations: "<meaning>\t<w1>|<w2>|..." (into the other language; the cube makes them tappable)
  e English meaning          n Dutch meaning (Dutch words)
  f forms: "<label>\t<text>"   s synonyms: "w1|w2|..."   x example: "<sentence>\t<translation>"
  m glossary card: "<id>\t<NL>\t<UA>"   q a card with this word in it: "<id>\t<NL>\t<UA>\t<kind>"
  Cards (kind 3/4): c "<topic code>\t<topic title>", N Dutch, U Ukrainian, G English, o note
  Swear words (kind 5, swear.tsv): c topic, W "<nl|uk>\t<the word>", L "<lang>\t<word for word>",
    R "<lang>\t<what you'd really say>", G English, S coarseness (1 mild .. 4 hurtful slur), o note
"""
import os, re, sys, json, gzip, zlib, math, struct, sqlite3, hashlib, unicodedata, collections, html, time

RAW = os.environ.get('TOLK_RAW', '/tmp/tolkraw')
HERE = os.path.dirname(os.path.abspath(__file__))
GAMES = os.path.abspath(os.path.join(HERE, '..', '..'))
OUT = os.environ.get('TOLK_OUT', os.path.join(GAMES, 'public', 'tolk', 'data'))
VERSION = time.strftime('%Y.%m.%d')
K_NL, K_UK, K_EN, K_MIL, K_PHR, K_SWR = 0, 1, 2, 3, 4, 5
KIND_NAME = {K_NL: 'nl', K_UK: 'uk', K_EN: 'en', K_MIL: 'mil', K_PHR: 'phr', K_SWR: 'swear'}
PART = 1 << 24
CHUNK = 8192                  # an entry chunk's size before compression (the cube's buffer)
ENT_MAX = 8000
t0 = time.time()
def log(*a): print('[%5.1fs]' % (time.time() - t0), *a, flush=True)

# ---------------------------------------------------------------------------------------------- text helpers
APOS = set("'’ʼ`´‘ʹ′")
CYR_FOLD = {'ё': 'е', 'ѐ': 'е', 'ѝ': 'и', 'ъ': 'ъ'}
def norm(s):
    """the search key: what the cube makes of what you type (keep in step with tolkNorm() in tolk.cpp)"""
    out = []
    for ch in s.lower():
        o = ord(ch)
        if ch in APOS: out.append("'"); continue
        if ch in '‐‑‒–—-': out.append('-'); continue
        if 0x300 <= o <= 0x36F: continue                     # stress marks and other combining marks
        if 0x400 <= o <= 0x4FF: out.append(CYR_FOLD.get(ch, ch)); continue
        if ch == 'ĳ': out.append('ij'); continue
        if o > 0x7F and ch.isalpha():
            d = unicodedata.normalize('NFD', ch)
            out.append(''.join(c for c in d if not unicodedata.combining(c))); continue
        if ch.isalnum() or ch == ' ': out.append(ch); continue
        out.append(' ')
    s = ''.join(out)
    s = re.sub(r"\s+", ' ', s).strip(" -'")
    return s

STRESS = '\u0301'
def unstress(s): return s.replace(STRESS, '').replace('\u0300', '')
def is_cyr(s): return bool(re.search('[\u0400-\u04ff]', s))
UK_VOWELS = 'аеєиіїоуюя'

TRANSLIT = {'а': 'a', 'б': 'b', 'в': 'v', 'г': 'h', 'ґ': 'g', 'д': 'd', 'е': 'e', 'є': 'ie', 'ж': 'zh', 'з': 'z',
            'и': 'y', 'і': 'i', 'ї': 'i', 'й': 'i', 'к': 'k', 'л': 'l', 'м': 'm', 'н': 'n', 'о': 'o', 'п': 'p',
            'р': 'r', 'с': 's', 'т': 't', 'у': 'u', 'ф': 'f', 'х': 'kh', 'ц': 'ts', 'ч': 'ch', 'ш': 'sh',
            'щ': 'shch', 'ь': '', "'": '', 'ю': 'iu', 'я': 'ia'}
TR_START = {'є': 'ye', 'ї': 'yi', 'й': 'y', 'ю': 'yu', 'я': 'ya'}
def translit(s):
    """Ukrainian in Latin letters, the official way (KMU 2010)"""
    s = unstress(s); out = []; start = True
    for ch in s:
        lo = ch.lower(); up = ch != lo
        if lo in APOS: lo = "'"
        if lo in TRANSLIT:
            r = TR_START[lo] if start and lo in TR_START else TRANSLIT[lo]
            if lo == 'г' and out and out[-1].lower().endswith('z'): r = 'gh'   # зг -> zgh
            out.append(r.capitalize() if up else r); start = False
        else:
            out.append(ch); start = not ch.isalpha()
    return ''.join(out)

def stress_from_ipa(word, ipa):
    """put the stress mark on a Ukrainian word from its IPA ([sɔɫˈdat] -> солда́т)"""
    if not ipa or 'ˈ' not in ipa or STRESS in word: return None
    nv = sum(1 for c in word.lower() if c in UK_VOWELS)
    if nv < 2: return None
    body = ipa.strip('[]/ ').split(' ')[0]
    pre = body.split('ˈ')[0]
    k = len(re.findall(r'[aeiouɑɐɛɪɔʊɨʉæəɤ]+', pre))          # vowels before the stress
    seen = 0
    for i, c in enumerate(word):
        if c.lower() in UK_VOWELS:
            if seen == k: return word[:i + 1] + STRESS + word[i + 1:]
            seen += 1
    return None

POS_MAP = {'noun': 'noun', 'name': 'name', 'verb': 'verb', 'adj': 'adj', 'adjective': 'adj', 'adv': 'adv',
           'adverb': 'adv', 'pron': 'pron', 'pronoun': 'pron', 'prep': 'prep', 'preposition': 'prep',
           'conj': 'conj', 'conjunction': 'conj', 'intj': 'intj', 'interjection': 'intj', 'num': 'num',
           'numeral': 'num', 'phrase': 'phrase', 'proverb': 'phrase', 'particle': 'particle', 'det': 'det',
           'article': 'det', 'participle': 'verb', 'prep_phrase': 'phrase', 'abbrev': 'abbr', 'symbol': 'symbol'}
def posn(p): return POS_MAP.get((p or '').lower(), (p or '').lower() or 'word')
def pos_ok(a, b):
    if not a or not b or a == b: return True
    loose = {'particle', 'phrase', 'word', 'prep', 'conj', 'intj', 'det'}
    return a in loose and b in loose

def clean(s):
    s = html.unescape(s or '').replace('\n', ' ').replace('\t', ' ')
    return re.sub(r'\s+', ' ', s).strip()

def split_top(s, seps=',;'):
    out, depth, cur = [], 0, ''
    for ch in s:
        if ch in '([': depth += 1
        elif ch in ')]': depth = max(0, depth - 1)
        if ch in seps and depth == 0: out.append(cur); cur = ''
        else: cur += ch
    out.append(cur)
    return [x.strip() for x in out if x.strip()]

LABEL_RE = re.compile(r'^\(([^)]*)\)\s*')
def gloss_terms(g):
    """the English words a meaning is about: 'to shoot, to fire' -> ['shoot', 'fire'] (+ the topic labels)"""
    g = clean(g); labels = []
    while True:
        m = LABEL_RE.match(g)
        if not m: break
        labels += [x.strip().lower() for x in m.group(1).split(',')]
        g = g[m.end():]
    terms = []
    for piece in split_top(g):
        quals = re.findall(r'\(([^)]*)\)', piece)
        t = re.sub(r'\([^)]*\)', '', piece).strip().rstrip('.').strip().lower()
        t = re.sub(r'^(to|a|an|the|be)\s+', '', t)
        t = re.sub(r'^(to|a|an|the)\s+', '', t)
        t = t.strip(' "\'')
        if not t or len(t) > 40 or len(t.split()) > 4: continue
        if not re.match(r"^[a-z][a-z \-'.]*$", t): continue
        terms.append((t, ' '.join(quals).lower()))
    return terms, labels

WEAK_LABELS = {'archaic', 'obsolete', 'dated', 'derogatory', 'pejorative', 'offensive', 'rare', 'dialectal', 'dialect',
               'historical', 'vulgar', 'ethnic slur', 'slur', 'nonstandard', 'humorous', 'ironic', 'poetic', 'surzhyk',
               'colloquial, derogatory', 'regional'}
MIL_LABELS = {'military', 'weaponry', 'army', 'navy', 'warfare', 'firearms', 'weapons', 'artillery', 'nautical, military'}

# ---------------------------------------------------------------------------------------------- the words
class Word:
    __slots__ = ('kind', 'word', 'disp', 'ipa', 'blocks', 'syn', 'freq', 'tr', 'ex', 'cards', 'phr', 'forms', 'mil',
                 'score', 'id', 'key')
    def __init__(self, kind, word):
        self.kind, self.word, self.disp = kind, word, word
        self.ipa = ''; self.blocks = collections.OrderedDict(); self.syn = []; self.freq = 0; self.tr = []
        self.ex = []; self.cards = []; self.phr = []; self.forms = set(); self.mil = False; self.score = 0
        self.id = -1; self.key = norm(word)
    def block(self, pos):
        pos = posn(pos)
        if pos not in self.blocks: self.blocks[pos] = {'en': [], 'nl': [], 'gram': [], 'ex': [], 'f': []}
        return self.blocks[pos]

NL, UK = {}, {}
def get(d, kind, w):
    w = clean(w)
    if w not in d: d[w] = Word(kind, w)
    return d[w]
def add_unique(lst, v, cap=40):
    if v and v not in lst and len(lst) < cap: lst.append(v)

def load_proficiency(name, d, kind, defs_key):
    p = os.path.join(RAW, 'proficiency', name, 'wiktionary_%s_v1.db' % name)
    c = sqlite3.connect(p)
    forms = collections.defaultdict(list)
    for f, g in c.execute('select form, form_group_id from forms'): forms[g].append(f)
    n = 0
    for lemma, pos, sd, fd, ex, ipa, fg in c.execute(
            'select s.lemma, s.pos, s.short_def, s.full_def, s.example, so.ipa, s.form_group_id from senses s '
            'left join sounds so on so.id = s.sound_id order by s.id'):
        if not lemma or len(lemma) > 60: continue
        w = get(d, kind, lemma); b = w.block(pos)
        add_unique(b[defs_key], clean(fd or sd))
        if ex: add_unique(b['ex'], clean(ex), 4)
        if ipa and not w.ipa: w.ipa = clean(ipa)
        if fg is not None:
            for f in forms.get(fg, []): add_unique(b['f'], clean(f), 80)
        n += 1
    log(name, n, 'senses,', len(d), 'words')

def load_freedict_nld_eng():
    s = open(os.path.join(RAW, 'freedict', 'nld-eng.tei'), encoding='utf-8').read()
    n = 0
    for m in re.finditer(r'<entry>(.*?)</entry>', s, re.S):
        e = m.group(1)
        orth = re.search(r'<orth>(.*?)</orth>', e)
        if not orth: continue
        word = clean(orth.group(1)).replace('‐', '-')
        quotes = [clean(q) for q in re.findall(r'<quote>(.*?)</quote>', e)]
        if not quotes: continue
        pos = re.search(r'<pos>(.*?)</pos>', e)
        w = get(NL, K_NL, word); b = w.block(pos.group(1) if pos else ('verb' if word.endswith('en') and w.blocks.get('verb') else (next(iter(w.blocks)) if w.blocks else 'word')))
        b.setdefault('fd', [])
        for q in quotes: add_unique(b['fd'], q, 12)
        pron = re.search(r'<pron>(.*?)</pron>', e)
        if pron and not w.ipa: w.ipa = '/' + clean(pron.group(1)) + '/'
        n += 1
    log('freedict nld-eng', n)

EN_NL = collections.defaultdict(list)      # English word -> Dutch words (FreeDict eng-nld)
def load_freedict_eng_nld():
    s = open(os.path.join(RAW, 'freedict', 'eng-nld.tei'), encoding='utf-8').read()
    for m in re.finditer(r'<entry>(.*?)</entry>', s, re.S):
        e = m.group(1)
        orth = re.search(r'<orth>(.*?)</orth>', e)
        if not orth: continue
        en = clean(orth.group(1)).lower()
        for q in re.findall(r'<quote>(.*?)</quote>', e):
            add_unique(EN_NL[en], clean(q), 12)
    log('freedict eng-nld', len(EN_NL))

def flat(v):
    if isinstance(v, dict):
        for x in v.values(): yield from flat(x)
    elif isinstance(v, list):
        for x in v: yield from flat(x)
    elif isinstance(v, str): yield v

def load_dmklinger():
    W = json.load(open(os.path.join(RAW, 'dmklinger', 'words.json'), encoding='utf-8'))
    for x in W:
        w = get(UK, K_UK, x['word']); b = w.block(x['pos'])
        for dd in x['defs']:
            dd = re.sub(r'\s*\((preposition|interjection|conjunction|particle|adverb|pronoun|numeral)\)$', '', clean(dd))
            add_unique(b['en'], dd)
        if x.get('info'): add_unique(b['gram'], x['info'])
        if x.get('freq'): w.freq = x['freq'] if not w.freq else min(w.freq, x['freq'])
        fs = x.get('forms') or {}
        if fs: b['tagged'] = fs
        for f in flat(fs): add_unique(b['f'], f, 80)
        if 'inf' in fs and fs['inf']: b['inf'] = fs['inf'][0]
    log('dmklinger', len(W), '->', len(UK), 'Ukrainian words')

def load_odwn():
    """Dutch synonyms: Dutch words in the same WordNet synset (only the ones a person or Wiktionary made)"""
    syn = collections.defaultdict(set)
    cur = None
    with gzip.open(os.path.join(RAW, 'odwn', 'odwn_orbn_gwg-LMF_1.5.xml.gz'), 'rt', encoding='utf-8') as f:
        for line in f:
            if '<Lemma ' in line:
                m = re.search(r'writtenForm="([^"]*)"', line); cur = html.unescape(m.group(1)) if m else None
            elif '<Sense ' in line and cur:
                m = re.search(r'synset="([^"]*)"', line); pv = re.search(r'provenance="([^"]*)"', line)
                pv = pv.group(1) if pv else ''
                if m and m.group(1) and any(k in pv for k in ('cdb', 'wiktionary', 'pwn', 'manual', 'Manual', 'omegawiki')):
                    syn[m.group(1)].add(cur)
    n = 0
    for ss, words in syn.items():
        if len(words) < 2 or len(words) > 12: continue
        for w in words:
            if w in NL:
                for o in sorted(words):
                    if o != w: add_unique(NL[w].syn, o, 24); n += 1
    log('odwn synonyms', n)

def load_mythes():
    lines = open(os.path.join(RAW, 'mythes', 'th_uk_UA_v2.dat'), encoding='utf-8').read().split('\n')[1:]
    i = n = 0
    while i < len(lines):
        if not lines[i] or '|' not in lines[i]: i += 1; continue
        word, cnt = lines[i].rsplit('|', 1)
        try: cnt = int(cnt)
        except ValueError: i += 1; continue
        syns = []
        for l in lines[i + 1:i + 1 + cnt]:
            for s in l.split('|')[1:]:
                s = re.sub(r'\s+', ' ', re.sub(r'\([^)]*\)', '', s)).strip()
                if s and s != word: syns.append(s)
        i += 1 + cnt
        if word in UK:
            for s in syns: add_unique(UK[word].syn, s, 24); n += 1
    log('mythes-uk synonyms', n)

def merge_same(d):
    byk = {}
    for w in sorted(d.values(), key=lambda w: (w.word != w.word.lower(), -len(w.blocks))):
        k = w.key
        if k not in byk: byk[k] = w; continue
        m = byk[k]
        for pos, b in w.blocks.items():
            mb = m.block(pos)
            for f in ('en', 'nl', 'gram', 'ex', 'f'):
                for v in b[f]: add_unique(mb[f], v, 80 if f == 'f' else 40)
            for v in b.get('fd', []): mb.setdefault('fd', []); add_unique(mb['fd'], v, 12)
            if b.get('tagged') and not mb.get('tagged'): mb['tagged'] = b['tagged']
        m.ipa = m.ipa or w.ipa
        m.freq = min(x for x in (m.freq, w.freq) if x) if (m.freq or w.freq) else 0
        del d[w.word]
    log('merged to', len(d))

# ---------------------------------------------------------------------------------------------- Ukrainian stress
UK_STRESSED = {}
def find_stress():
    for w in UK.values():
        best = None
        for b in w.blocks.values():
            tg = b.get('tagged') or {}
            for k in ('nom ns', 'nom ms', 'infinitive', 'inf', 'nom m'):
                for f in tg.get(k, []):
                    if unstress(f) == w.word and STRESS in f: best = best or f
            for f in b['f']:
                if STRESS in f and unstress(f) == w.word: best = best or f
        if not best: best = stress_from_ipa(w.word, w.ipa)
        if best: w.disp = best; UK_STRESSED[w.word] = best

# ---------------------------------------------------------------------------------------------- matching NL <-> UK
def word_terms(w):
    """(term, quals, weight, labels) for every English meaning of a word"""
    out = []
    for pos, b in w.blocks.items():
        for si, g in enumerate(b['en']):
            terms, labels = gloss_terms(g)
            lw = 0.3 if WEAK_LABELS & set(labels) else 1.0
            for pi, (t, q) in enumerate(terms):
                out.append((t, q, pos, lw / (1 + 0.45 * si) / (1 + 0.3 * pi), labels, g))
            if labels and MIL_LABELS & set(labels): w.mil = True
        for pi, g in enumerate(b.get('fd', [])):
            for t, q in gloss_terms(g)[0]:
                out.append((t, q, pos, 0.35 / (1 + 0.3 * pi), [], g))
    return out

TAT_NL = collections.Counter(); TAT_UK = collections.Counter()
def tatoeba_counts():
    for line in open(os.path.join(RAW, 'tatoeba', 'nld-ukr.tsv'), encoding='utf-8'):
        f = line.rstrip('\n').split('\t')
        if len(f) < 4: continue
        a, b = (f[2], f[3]) if f[0].startswith('nld') else (f[3], f[2])
        TAT_NL.update(set(tokens(a))); TAT_UK.update(set(tokens(b)))
def common(w):
    """how everyday a word is (1 .. ~2): a common word is the better translation"""
    c = 1.0 + 0.15 * min(4, math.log2(1 + (TAT_NL if w.kind == K_NL else TAT_UK)[w.key]))
    if w.kind == K_NL and any(b.get('fd') for b in w.blocks.values()): c += 0.25
    if w.kind == K_UK and w.freq: c += 0.5 * max(0.0, 1 - math.log10(w.freq) / 4.5)
    return c

def match():
    tatoeba_counts()
    tn = collections.defaultdict(list); tu = collections.defaultdict(list)
    for w in NL.values():
        seen = {}
        for t, q, pos, wt, lab, g in word_terms(w):
            if seen.get((t, pos), 0) < wt: seen[(t, pos)] = wt; tn[t].append((w, pos, wt, q))
    for en, nls in EN_NL.items():                             # FreeDict English -> Dutch adds weak links
        for t, q in gloss_terms(en)[0]:
            for i, nw in enumerate(nls):
                if nw in NL: tn[t].append((NL[nw], None, 0.3 / (1 + 0.3 * i), ''))
    for w in UK.values():
        seen = {}
        for t, q, pos, wt, lab, g in word_terms(w):
            if seen.get((t, pos), 0) < wt: seen[(t, pos)] = wt; tu[t].append((w, pos, wt, q))
    pair = collections.defaultdict(float); why = {}
    cn = {w.word: common(w) for w in NL.values()}; cu = {w.word: common(w) for w in UK.values()}
    shared = 0
    for t in tn.keys() & tu.keys():
        a, b = tn[t], tu[t]
        dn = len({x[0].word for x in a}); du = len({x[0].word for x in b})
        if dn * du > 6000: continue
        idf = 1.0 / (dn * du) ** 0.3
        shared += 1
        for (nw, npos, nwt, nq) in a:
            for (uw, upos, uwt, uq) in b:
                if not pos_ok(npos, upos): continue
                s = nwt * uwt * idf * cn[nw.word] * cu[uw.word]
                if nwt >= 0.99 and uwt >= 0.99: s *= 1.5          # both words' first meaning
                if nq and uq and (nq in uq or uq in nq): s *= 1.6
                k = (nw.word, uw.word)
                if s > 0.01:
                    pair[k] += s
                    if s > why.get(k, (0, ''))[0]: why[k] = (s, t)
    log('shared English meanings', shared, 'word pairs', len(pair))
    byn = collections.defaultdict(list); byu = collections.defaultdict(list)
    for (n, u), s in pair.items():
        byn[n].append((s, u)); byu[u].append((s, n))
    def pick(lst):
        lst.sort(reverse=True)
        top = lst[0][0]
        return [(s, o) for s, o in lst[:10] if s >= 0.22 * top and s >= 0.03]
    for n, lst in byn.items():
        for s, u in pick(lst): NL[n].tr.append((why[(n, u)][1], u, s))
    for u, lst in byu.items():
        for s, n in pick(lst): UK[u].tr.append((why[(n, u)][1], n, s))
    log('translated: Dutch', len(byn), 'Ukrainian', len(byu))
    return tn, tu

# ---------------------------------------------------------------------------------------------- curated cards
TOPICS = []                  # (code, nl, uk, en, kind, [card])
CARDS = []                   # dicts
def variants(s):
    s = re.sub(r'\([^)]*\)', '', s)
    out = []
    for v in s.split(' / '):
        v = v.strip().lstrip('≈').strip().strip('"')
        if v and not v.startswith('('): out.append(v)
    return out

CARD_AT = {}
def add_card(topic, c):
    k = (norm(c['nl']), norm(c['uk']))
    if k in CARD_AT:                                   # the same sentence again (the game's phrases and ours)
        i = CARD_AT[k]
        if not CARDS[i]['en'] and c['en']: CARDS[i]['en'] = c['en']
    else:
        CARDS.append(c); i = CARD_AT[k] = len(CARDS) - 1
    if i not in topic[5]: topic[5].append(i)

def load_cards(path, kind):
    cur = None
    for line in open(path, encoding='utf-8'):
        line = line.rstrip('\n')
        if not line.strip() or line.startswith('# '): continue
        f = line.split('\t')
        if line.startswith('#') and len(f) >= 4:
            cur = (f[0][1:], f[1], f[2], f[3], kind, []); TOPICS.append(cur); continue
        if line.startswith('#') or len(f) < 4 or not cur: continue
        add_card(cur, dict(kind=kind, topic=cur[0], ttl=cur[1], nl=f[1].strip(), uk=f[2].strip(), en=f[3].strip(),
                           note=f[4].strip() if len(f) > 4 else ''))

def load_swear(path):
    cur = None; lang = 'nl'
    for line in open(path, encoding='utf-8'):
        line = line.rstrip('\n')
        if not line.strip() or line.startswith('# '): continue
        f = line.split('\t')
        if line.startswith('#') and len(f) >= 5:
            cur = (f[0][1:], f[1], f[2], f[3], K_SWR, []); TOPICS.append(cur); lang = f[4].strip(); continue
        if line.startswith('#') or len(f) < 6 or not cur: continue
        word, lit, real, en, st = (x.strip() for x in f[1:6])
        c = dict(kind=K_SWR, topic=cur[0], ttl=cur[1], lang=lang, word=word, lit=lit, real=real, en=en,
                 strength=int(st or 2), note=f[6].strip() if len(f) > 6 else '',
                 nl=word if lang == 'nl' else lit, uk=lit if lang == 'nl' else word)
        CARDS.append(c); cur[5].append(len(CARDS) - 1)

def load_game_phrases():
    p = os.path.join(GAMES, 'public', 'games', 'tussen-de-linies', 'index.html')
    if not os.path.exists(p): return
    s = open(p, encoding='utf-8').read()
    body = s[s.index('const PHR = ['):]
    body = body[:body.index('\n];')]
    names = {'sb': ('schietbaan', 'Schietbaan', 'Стрільбище', 'Shooting range'),
             'eh': ('ehbo', 'Eerste hulp', 'Перша допомога', 'First aid'),
             'dk': ('dekking', 'Dekking en verplaatsen', 'Укриття та переміщення', 'Cover and movement'),
             'vr': ('voertuig', 'Voertuig en radio', 'Машина та рація', 'Vehicle and radio'),
             '*': ('kazerne', 'Op de kazerne', 'У казармі', 'In the barracks')}
    tops = {}
    for m in re.finditer(r"\[\s*'([^']*)',\s*'([a-z]+)',\s*(['\"])(.*?)\3,\s*(['\"])(.*?)\5", body):
        st, k, nl, uk = m.group(1), m.group(2), m.group(4), m.group(6)
        if st not in names: continue
        if st not in tops:
            code, a, b, c = names[st]
            tops[st] = (code, a, b, c, K_PHR, []); TOPICS.append(tops[st])
        who = 'instructor' if k in ('i', 's', 'p') else 'trainee'
        note = {'s': 'safety: urgent', 'i': 'instruction', 'p': 'small talk', 'q': 'question from a trainee',
                'pq': 'small talk from a trainee'}.get(k, '')
        add_card(tops[st], dict(kind=K_PHR, topic=tops[st][0], ttl=tops[st][1], nl=nl.replace("\\'", "'"),
                                uk=uk.replace("\\'", "'"), en='', note=note))

def stress_cards():
    sm = collections.defaultdict(set)
    for w in UK.values():
        if STRESS in w.disp: sm[norm(w.disp)].add(w.disp.lower())
        for b in w.blocks.values():
            for f in b['f']:
                if STRESS in f and ' ' not in f and is_cyr(f): sm[norm(f)].add(f.lower())
    n = 0
    def fix(m):
        nonlocal n
        t = m.group(0)
        if STRESS in t or sum(1 for c in t.lower() if c in UK_VOWELS) < 2: return t
        v = sm.get(norm(t))
        if not v or len(v) != 1: return t
        st = next(iter(v))
        if unstress(st) != t.lower(): return t
        out, j = [], 0
        for ch in st:                                  # the stress mark into the word as it's written (capitals)
            if ch == STRESS: out.append(ch); continue
            out.append(t[j]); j += 1
        n += 1
        return ''.join(out)
    for c in CARDS:
        c['uk'] = re.sub(r"[\u0400-\u04ff'’ʼ]+", fix, c['uk'])
        if c['kind'] == K_SWR:
            if c['lang'] == 'uk': c['word'] = c['uk']
            else: c['lit'] = c['uk']; c['real'] = re.sub(r"[\u0400-\u04ff'’ʼ]+", fix, c['real'])
    log('stress marks put in the cards', n)

# ---------------------------------------------------------------------------------------------- examples
def tokens(s): return [t for t in norm(s).split(' ') if t]
def load_examples(formmap_nl, formmap_uk):
    pairs = []
    for line in open(os.path.join(RAW, 'tatoeba', 'nld-ukr.tsv'), encoding='utf-8'):
        f = line.rstrip('\n').split('\t')
        if len(f) < 4: continue
        a, b = (f[2], f[3]) if f[0].startswith('nld') else (f[3], f[2])
        if len(a) > 110 or len(b) > 110: continue
        pairs.append((clean(a), clean(b)))
    seen = set(); pairs2 = []
    for a, b in sorted(pairs, key=lambda x: len(x[0]) + len(x[1])):
        if norm(a) in seen: continue
        seen.add(norm(a)); pairs2.append((a, b))
    n = 0
    for a, b in pairs2:
        for t in set(tokens(a)):
            for lem in formmap_nl.get(t, ())[:2]:
                w = NL.get(lem)
                if w and len(w.ex) < 3: w.ex.append((a, b)); n += 1
        for t in set(tokens(b)):
            for lem in formmap_uk.get(t, ())[:2]:
                w = UK.get(lem)
                if w and len(w.ex) < 3: w.ex.append((b, a)); n += 1
    log('tatoeba pairs', len(pairs2), 'examples attached', n)
    return pairs2

# ---------------------------------------------------------------------------------------------- forms for display
def nl_forms_lines(pos, forms, word):
    single = [f for f in forms if ' ' not in f and f != word and not f.startswith('-')]
    if pos == 'noun':
        dim = [f for f in single if re.search(r'(je|jes)$', f) and not word.endswith('je')]
        pl = [f for f in single if f not in dim and f.isalpha() and len(f) >= len(word) and f[:3] == word[:3]][:2]
        out = []
        if pl: out.append(('plural', ', '.join(pl)))
        if dim: out.append(('diminutive', ', '.join(dim[:2])))
        return out
    if pos == 'verb':
        fs = set(f for f in single if f.isalpha())
        part = [f for f in sorted(fs, key=len) if f.startswith(('ge', 'be', 'ver', 'ont', 'her', 'er')) and f.endswith(('en', 'd', 't'))
                and f != word and not f.endswith('end')][:1]
        def shared(f): return next((i for i, (x, y) in enumerate(zip(f, word)) if x != y), min(len(f), len(word)))
        pres = sorted((f for f in fs if f.endswith('t') and f not in part and not f.startswith('ge') and abs(len(f) - len(word)) <= 2),
                      key=lambda f: (-shared(f), len(f)))[:1]
        stem = pres[0][:-1] if pres else word[:-2]
        past = []
        for f in sorted(fs, key=len):
            if f in part or f in pres or f == word: continue
            if f == stem or f.endswith('t') and f[:-1] in fs: continue
            if f + 'en' in fs and not f.endswith('e'): past += [f, f + 'en']
            elif f.endswith(('de', 'te')) and f + 'n' in fs: past += [f, f + 'n']
        past = list(dict.fromkeys(past))[:4]
        out = []
        if pres: out.append(('present', ', '.join(pres)))
        if past: out.append(('past', ', '.join(past)))
        if part: out.append(('participle', ', '.join(part)))
        return out
    if pos == 'adj':
        comp = [f for f in single if f.endswith(('er', 'st', 'ste'))][:3]
        return [('forms', ', '.join(comp))] if comp else []
    return []

CASES = [('nom', 'nominative'), ('gen', 'genitive'), ('dat', 'dative'), ('acc', 'accusative'), ('ins', 'instrumental'),
         ('loc', 'locative'), ('voc', 'vocative')]
def uk_forms_lines(pos, b, word):
    tg = b.get('tagged') or {}
    out = []
    if tg and any(k.startswith('nom') for k in tg):
        for c, name in CASES:
            sg = tg.get(c + ' ns') or tg.get(c + ' ms') or []
            pl = tg.get(c + ' np') or tg.get(c + ' mp') or []
            if sg or pl: out.append((name, '%s  ·  %s' % ('/'.join(sg[:2]) or '—', '/'.join(pl[:2]) or '—')))
        return out
    if tg and isinstance(tg.get('pres') or tg.get('past') or tg.get('fut'), dict):
        def g(d, *ks):
            for k in ks:
                v = (d or {}).get(k)
                if isinstance(v, list) and v: return v[0]
            return ''
        pr = tg.get('pres') or {}; pa = tg.get('past') or {}; fu = tg.get('fut') or {}; im = tg.get('imp') or {}
        if pr: out.append(('present', ', '.join(x for x in (g(pr, '1s'), g(pr, '2s'), g(pr, '3s'), g(pr, '3p')) if x)))
        if fu and not pr: out.append(('future', ', '.join(x for x in (g(fu, '1s'), g(fu, '2s'), g(fu, '3s'), g(fu, '3p')) if x)))
        if pa: out.append(('past', ', '.join(x for x in (g(pa, 'ms'), g(pa, 'fs'), g(pa, 'ns'), g(pa, 'p')) if x)))
        if im: out.append(('imperative', ', '.join(x for x in (g(im, '2s'), g(im, '2p')) if x)))
        return out
    if tg and 'nom am' in tg:
        return [('m · f · n · pl', ' · '.join('/'.join(tg.get('nom a' + x, [])[:1]) for x in 'mfnp'))]
    fs = [f for f in b['f'] if is_cyr(f)]
    if pos == 'verb':
        aspect = [f for f in fs if ':' not in f and unstress(f).endswith(('ти', 'тися', 'ть', 'тись')) and unstress(f) != word
                  and not unstress(f).startswith(('буду', 'будеш', 'буде', 'будемо', 'будете', 'будуть'))]
        pres = [f for f in fs if unstress(f).endswith(('ю', 'у', 'єш', 'иш', 'ять', 'ють', 'уть', 'ать')) and ' ' not in f][:4]
        past = [f for f in fs if unstress(f).endswith(('в', 'ла', 'ло', 'ли')) and ' ' not in f][:4]
        if aspect: out.append(('aspect pair', ', '.join(sorted(set(aspect), key=len)[:2])))
        if pres: out.append(('present', ', '.join(pres)))
        if past: out.append(('past', ', '.join(past)))
        return out
    st = [f for f in fs if STRESS in f and ' ' not in f and ':' not in f]
    if st: out.append(('forms', ', '.join(st[:8])))
    return out

# ---------------------------------------------------------------------------------------------- writing entries
def joinw(ws): return '|'.join(w.replace('|', '/') for w in ws)

def uk_disp(u): return UK_STRESSED.get(u, u)

def entry_text(w, other, cards_of):
    L = []
    if w.kind == K_NL:
        short = ', '.join(dict.fromkeys(uk_disp(u) for _, u, _ in w.tr[:4]))
    else:
        short = ', '.join(dict.fromkeys(n for _, n, _ in w.tr[:4]))
    if not short:
        for b in w.blocks.values():
            g = (b['en'] or b.get('fd') or b['nl'] or [''])[0]
            if g: short = '(' + re.sub(r'\s+', ' ', g)[:60] + ')'; break
    for ci in w.cards[:1]:
        c = CARDS[ci]
        short = short or (c['uk'] if w.kind == K_NL else c['nl'])
    L.append('%d\t%s\t%s' % (w.kind, w.disp, short[:90]))
    if w.disp != w.word: L.append('h' + w.disp)
    if w.kind == K_UK: L.append('t' + translit(w.word))
    if w.ipa: L.append('i' + w.ipa)
    # curated cards first: they're checked
    for ci in w.cards[:6]:
        c = CARDS[ci]; L.append('m%d\t%s\t%s' % (c['id'], c['nl'], c['uk']))
    # translations, grouped by the English meaning that matched
    groups = collections.OrderedDict()
    for t, o, s in w.tr:
        groups.setdefault(t, [])
        od = uk_disp(o) if w.kind == K_NL else o
        if od not in groups[t]: groups[t].append(od)
    for t, os_ in list(groups.items())[:8]: L.append('T%s\t%s' % (t, joinw(os_[:6])))
    for pos, b in w.blocks.items():
        gram = [pos] + b['gram'][:2]
        L.append('p' + ' · '.join(g for g in gram if g))
        for g in b['en'][:10]: L.append('e' + g)
        if not b['en']:
            for g in b.get('fd', [])[:6]: L.append('e' + g)
        for g in b['nl'][:6]: L.append('n' + g)
        fl = nl_forms_lines(pos, b['f'], w.word) if w.kind == K_NL else uk_forms_lines(pos, b, w.word)
        for lab, txt in fl[:8]:
            if txt: L.append('f%s\t%s' % (lab, txt))
        for x in b['ex'][:2]: L.append('x%s\t' % x)
    for a, b in w.ex[:3]: L.append('x%s\t%s' % (a, b))
    for ci in sorted(w.phr, key=lambda ci: (CARDS[ci]['kind'] != K_SWR, CARDS[ci]['kind'] != K_PHR))[:5]:
        c = CARDS[ci]
        if c['kind'] == K_SWR: L.append('q%d\t%s\t%s\t%d' % (c['id'], c['word'], c['real'], c['kind']))   # the swear word, what you'd really say
        else: L.append('q%d\t%s\t%s\t%d' % (c['id'], c['nl'], c['uk'], c['kind']))
    if w.syn: L.append('s' + joinw(w.syn[:16]))
    return '\n'.join(L)

def card_text(c):
    kind = c['kind']
    L = ['%d\t%s\t%s' % (kind, c['nl'] if c['nl'] and not c['nl'].startswith('(') else c['uk'], c['uk'] if not c['nl'].startswith('(') else c['en'])]
    L.append('c%s\t%s' % (c['topic'], c['ttl']))
    L.append('N' + c['nl']); L.append('U' + c['uk'])
    if c['en']: L.append('G' + c['en'])
    if c['note']: L.append('o' + c['note'])
    return '\n'.join(L)

def swear_text(c):
    other = 'uk' if c['lang'] == 'nl' else 'nl'
    short = c['lit'] + ' · ' + c['real']
    L = ['%d\t%s\t%s' % (K_SWR, c['word'], short[:90])]
    L.append('c%s\t%s' % (c['topic'], c['ttl']))
    L.append('W%s\t%s' % (c['lang'], c['word']))
    L.append('L%s\t%s' % (other, c['lit']))
    L.append('R%s\t%s' % (other, c['real']))
    if c['en']: L.append('G' + c['en'])
    L.append('S%d' % c['strength'])
    if c['note']: L.append('o' + c['note'])
    return '\n'.join(L)

def en_text(t, nls, uks):
    short = ', '.join(nls[:2]) + ' · ' + ', '.join(uk_disp(u) for u in uks[:2])
    L = ['%d\t%s\t%s' % (K_EN, t, short)]
    L.append('TNL\t' + joinw(nls[:10]))
    L.append('TUA\t' + joinw([uk_disp(u) for u in uks[:10]]))
    return '\n'.join(L)

# ---------------------------------------------------------------------------------------------- main
def main():
    load_proficiency('nl_en', NL, K_NL, 'en')
    load_proficiency('nl_nl', NL, K_NL, 'nl')
    load_freedict_nld_eng()
    load_freedict_eng_nld()
    load_proficiency('uk_en', UK, K_UK, 'en')
    load_dmklinger()
    for d in (NL, UK):                                       # drop odd headwords
        for k in [k for k in d if not k or len(k) > 48 or k.startswith('-') or k.endswith('-') or not norm(k)]: del d[k]
    for d in (NL, UK): merge_same(d)
    find_stress()
    load_odwn(); load_mythes()
    tn, tu = match()

    # word forms -> headword (search finds "liep" -> lopen, "танка" -> танк)
    fm_nl = collections.defaultdict(list); fm_uk = collections.defaultdict(list)
    for w in NL.values():
        fm_nl[w.key].insert(0, w.word)
        for b in w.blocks.values():
            for f in b['f']:
                if ' ' in f or ':' in f or is_cyr(f) or len(f) > 40: continue
                k = norm(f)
                if k and k != w.key and w.word not in fm_nl[k]: fm_nl[k].append(w.word); w.forms.add(k)
    for w in UK.values():
        fm_uk[w.key].insert(0, w.word)
        for b in w.blocks.values():
            for f in b['f']:
                if ' ' in f or ':' in f or not is_cyr(f) or len(f) > 40: continue
                k = norm(f)
                if k and k != w.key and w.word not in fm_uk[k]: fm_uk[k].append(w.word); w.forms.add(k)
    load_examples(fm_nl, fm_uk)

    # curated
    load_cards(os.path.join(HERE, 'military.tsv'), K_MIL)
    load_cards(os.path.join(HERE, 'phrases.tsv'), K_PHR)
    load_game_phrases()
    load_swear(os.path.join(HERE, 'swear.tsv'))
    kn = {w.key: w for w in NL.values()}; ku = {w.key: w for w in UK.values()}
    def plain(v): return re.match(r"^[^\W\d_][\w'’ʼ-]*$", v) and v == v.lower()
    for i, c in enumerate(CARDS):
        if c['kind'] != K_MIL: continue
        for v in variants(c['nl']):
            k = norm(v); w = kn.get(k)
            if w is None and plain(v) and len(k) < 30: w = get(NL, K_NL, v); kn[k] = w
            if w is not None and i not in w.cards: w.cards.append(i); w.mil = True
        for v in variants(c['uk']):
            k = norm(v); w = ku.get(k)
            if w is None and plain(v) and is_cyr(v) and len(k) < 30: w = get(UK, K_UK, v); ku[k] = w
            if w is not None and i not in w.cards: w.cards.append(i); w.mil = True
    for i, c in enumerate(CARDS):
        # words inside a phrase (or a longer glossary line) point to it
        if c['kind'] == K_SWR:                         # a swear word: only from its own word (not the word for word)
            fm, D = (fm_nl, NL) if c['lang'] == 'nl' else (fm_uk, UK)
            for v in variants(c['word']):
                ts = tokens(v)
                for t in set(ts):
                    if len(t) < 3 or (len(ts) > 1 and len(t) < 4): continue
                    for lem in fm.get(t, ())[:1]:
                        w = D.get(lem)
                        if w and i not in w.phr and len(w.phr) < 8: w.phr.append(i)
            continue
        for v in variants(c['nl']):
            for t in set(tokens(v)):
                if len(t) < 4: continue
                for lem in fm_nl.get(t, ())[:1]:
                    w = NL.get(lem)
                    if w and i not in w.cards and i not in w.phr and len(w.phr) < 8: w.phr.append(i)
        for v in variants(c['uk']):
            for t in set(tokens(v)):
                if len(t) < 4: continue
                for lem in fm_uk.get(t, ())[:1]:
                    w = UK.get(lem)
                    if w and i not in w.cards and i not in w.phr and len(w.phr) < 8: w.phr.append(i)
    stress_cards()
    log('cards', len(CARDS), 'topics', len(TOPICS))

    # how common / useful (the ranking of search results)
    tat_nl = collections.Counter(); tat_uk = collections.Counter()
    for w in NL.values(): tat_nl[w.word] = len(w.ex)
    for w in NL.values():
        s = 40
        if w.tr: s += 70
        if any(b['en'] for b in w.blocks.values()): s += 35
        if any(b.get('fd') for b in w.blocks.values()): s += 15
        s += 15 * len(w.ex)
        if w.cards: s += 60
        if w.mil: s += 10
        s -= min(30, max(0, len(w.word) - 8) * 2)
        w.score = max(1, min(255, s))
    for w in UK.values():
        s = 40
        if w.tr: s += 70
        if w.freq: s += max(0, 90 - int(18 * math.log10(w.freq)))
        s += 10 * len(w.ex)
        if w.cards: s += 60
        if w.mil: s += 10
        w.score = max(1, min(255, s))

    # English entries: an English word -> the Dutch and Ukrainian words that mean it
    en = {}
    for t in tn.keys() & tu.keys():
        if len(t.split()) > 3: continue
        a = list(dict.fromkeys(w for _, w in sorted(((x[2], x[0].word) for x in tn[t]), reverse=True)))
        b = list(dict.fromkeys(w for _, w in sorted(((x[2], x[0].word) for x in tu[t]), reverse=True)))
        if len(a) > 40 or len(b) > 40: continue
        en[t] = (a[:10], b[:10], 1.0 / (1 + 0.1 * (len(a) + len(b))) + 0.2 * (t in EN_NL))
    for c in CARDS:
        if c['kind'] != K_MIL: continue
        for v in variants(c['en']):
            t = norm(v)
            if t and t not in en and len(t.split()) <= 3:
                en[t] = (variants(c['nl'])[:3], [unstress(x) for x in variants(c['uk'])[:3]], 1.0)
    log('English entries', len(en))

    # ---- number the entries: cards, then Dutch, Ukrainian, English
    texts = []
    for i, c in enumerate(CARDS): c['id'] = len(texts); texts.append(None)
    order_nl = sorted(NL.values(), key=lambda w: w.key); order_uk = sorted(UK.values(), key=lambda w: w.key)
    for w in order_nl + order_uk: w.id = len(texts); texts.append(None)
    en_ids = {}
    for t in sorted(en): en_ids[t] = len(texts); texts.append(None)
    for c in CARDS: texts[c['id']] = swear_text(c) if c['kind'] == K_SWR else card_text(c)
    for w in order_nl + order_uk: texts[w.id] = entry_text(w, None, None)
    for t, (a, b, s) in en.items(): texts[en_ids[t]] = en_text(t, a, b)

    # ---- the keys
    keys = []      # (key, id, flags, score)
    def addk(k, i, flags, score):
        k = k[:60]
        if k: keys.append((k.encode('utf-8')[:120], i, flags, score))
    for c in CARDS:
        if c['kind'] == K_SWR:                         # by its word, in its own language
            for v in variants(c['word']): addk(norm(v), c['id'], K_SWR | 16, 185)
            continue
        sc = 190 if c['kind'] == K_MIL else 170
        for v in variants(c['nl']): addk(norm(v), c['id'], c['kind'] | 16, sc)
        for v in variants(c['uk']): addk(norm(v), c['id'], c['kind'] | 16, sc)
        for v in variants(c['en']): addk(norm(v), c['id'], c['kind'] | 16, sc - 40)
    for w in order_nl + order_uk:
        fl = w.kind | (16 if (w.tr or w.cards) else 0)
        addk(w.key, w.id, fl, w.score)
        for f in w.forms: addk(f, w.id, fl | 8, max(1, w.score - 30))
    for t, i in en_ids.items(): addk(norm(t), i, K_EN | 16, min(255, 60 + int(40 * en[t][2])))
    keys.sort(key=lambda x: (x[0], -x[3], x[1]))
    # the same key to the same entry once
    ded = []; last = None
    for k in keys:
        if last and k[0] == last[0] and k[1] == last[1]: continue
        ded.append(k); last = k
    keys = ded
    log('entries', len(texts), 'keys', len(keys))

    # ---- write
    os.makedirs(OUT, exist_ok=True)
    for f in os.listdir(OUT):
        if re.match(r'(ent\d*\.dat|idx\d*\.dat|ent\.ofs|ent\.chk|idx\.dir|topics\.txt|info\.json|manifest\.json|manifest\.txt)$', f): os.remove(os.path.join(OUT, f))
    files = []
    # entries: in chunks of up to 8 KB, each zlib-compressed (the cube inflates one chunk to read an entry)
    data_parts = [bytearray()]; chk = []; buf = bytearray(); first = 0
    def flush_chunk(nxt):
        nonlocal buf, first
        if not buf: return
        z = zlib.compress(bytes(buf), 9)
        if len(data_parts[-1]) + len(z) > PART: data_parts.append(bytearray())
        pos = ((len(data_parts) - 1) << 24) | len(data_parts[-1])
        data_parts[-1] += z
        chk.append(struct.pack('<IIHH', first, pos, len(z), len(buf)))
        buf = bytearray(); first = nxt
    for i, t in enumerate(texts):
        b = t.encode('utf-8')
        if len(b) > ENT_MAX: b = b[:ENT_MAX].decode('utf-8', 'ignore').encode('utf-8')
        rec = struct.pack('<H', len(b)) + b
        if len(buf) + len(rec) > CHUNK: flush_chunk(i)
        buf += rec
    flush_chunk(len(texts))
    for i, p in enumerate(data_parts): files.append(('ent%d.dat' % i, bytes(p)))
    files.append(('ent.chk', b''.join(chk)))
    # index: sorted keys in 4096-byte blocks, each zlib-compressed; idx.dir = where every block is + its first key
    blocks = []; dirk = []; blk = bytearray(); fk = None
    for k, i, fl, sc in keys:
        rec = bytes([len(k)]) + k + struct.pack('<I', i)[:3] + bytes([fl, sc])
        if len(blk) + len(rec) > 4096: blocks.append((fk, bytes(blk))); blk = bytearray(); fk = None
        if fk is None: fk = k
        blk += rec
    if blk: blocks.append((fk, bytes(blk)))
    ip = [bytearray()]; dl = []
    for fk, bb in blocks:
        z = zlib.compress(bb, 9)
        if len(ip[-1]) + len(z) > PART: ip.append(bytearray())
        dl.append(struct.pack('<IHB', ((len(ip) - 1) << 24) | len(ip[-1]), len(z), len(fk)) + fk)
        ip[-1] += z
    for i, p in enumerate(ip): files.append(('idx%d.dat' % i, bytes(p)))
    files.append(('idx.dir', b''.join(dl)))
    # topics
    tl = []
    for code, a, b, c, kind, ids in TOPICS:
        tl.append('#%s\t%s\t%s\t%s\t%d' % (code, a, b, c, kind))
        tl.append(' '.join(str(CARDS[i]['id']) for i in ids))
    files.append(('topics.txt', ('\n'.join(tl) + '\n').encode('utf-8')))
    info = dict(name='TOLK-CUBE dictionary', ver=VERSION, entries=len(texts), keys=len(keys), dutch=len(NL),
                ukrainian=len(UK), english=len(en), cards=len(CARDS), swear=sum(1 for c in CARDS if c['kind'] == K_SWR),
                translated_nl=sum(1 for w in NL.values() if w.tr), translated_uk=sum(1 for w in UK.values() if w.tr),
                sources=['Wiktionary (CC BY-SA) via kaikki.org/wiktextract and xxyzz/Proficiency',
                         'dmklinger/ukrainian (Wiktionary + DBnary, CC BY-SA)', 'FreeDict nld-eng, eng-nld (GPL)',
                         'Open Dutch WordNet (CC BY-SA 4.0)', 'mythes-uk thesaurus (LibreOffice)',
                         'Tatoeba sentences (CC BY 2.0 FR)', 'TOLK-CUBE military glossary, phrasebook and swear words'])
    files.append(('info.json', json.dumps(info, ensure_ascii=False, indent=1).encode('utf-8')))
    man = dict(ver=VERSION, files=[], total=0)
    for name, data in files:
        open(os.path.join(OUT, name), 'wb').write(data)
        man['files'].append(dict(name=name, size=len(data), md5=hashlib.md5(data).hexdigest()))
        man['total'] += len(data)
    open(os.path.join(OUT, 'manifest.json'), 'w').write(json.dumps(man, indent=1))
    # the same for the cube (no JSON parser needed): "ver<TAB>total" then "name<TAB>size<TAB>md5" per file
    open(os.path.join(OUT, 'manifest.txt'), 'w').write('%s\t%d\n' % (VERSION, man['total']) +
        ''.join('%s\t%d\t%s\n' % (f['name'], f['size'], f['md5']) for f in man['files']))
    log('wrote', OUT, '%.1f MB' % (man['total'] / 1e6), [(f['name'], f['size']) for f in man['files']])
    log(json.dumps(info, ensure_ascii=False))

if __name__ == '__main__':
    main()
