/* play.h - the rules.  Twelve chapters, five ways to play, one button that is always the same: A is a heartbeat.
 *   GM_MARK    beat when a mark reaches the heart (A, sometimes B; a hollow mark means: do NOT beat)
 *   GM_ZONE    no marks: your own speed is what counts, and the band follows you
 *   GM_VEIN    marks and steering, in 3D
 *   GM_DIVE    swim in the dark; a beat is light, and costs air
 *   GM_SEND    everybody in the body wants blood: an arrow is a beat to that place
 * now_() is the guide: what to do at this moment.  The test player knows nothing else. */
enum { GM_MARK, GM_ZONE, GM_VEIN, GM_DIVE, GM_SEND };
enum { C_WOMB, C_GOOSE, C_AIR, C_POEM, C_VERA, C_WED, C_SMALL, C_ICE, C_ROAD, C_SONG, C_STAIRS, C_BENCH, NCH, C_NIGHT = NCH };
typedef struct { const char *age, *name, *goal, *help; int gm, set, song; float bpm; } Chap;
static const Chap CP[NCH + 1] = {
    { "Before", "The first beat", "Beat with your mother's heart", "You are a heart. Red marks come from the right. When a mark is on your heart, press A. That is one beat. Good beats make you strong and bright. Take your time: you can not lose.", GM_MARK, ST_WOMB, SG_WOMB, 92 },
    { "Age 6", "The goose", "Run away from the goose", "Now there are no marks. YOU make the speed. Every time you press A, Emil makes a step. Look at the bar below: keep the heart inside the green part. Too slow: press A faster. Too fast: wait a little longer. When you see B, press B to jump.", GM_ZONE, ST_FIELD, SG_GOOSE, 120 },
    { "Age 10", "Air, please", "Bring 30 bubbles of air", "You ride with the blood to the Brain. Move with the arrows and catch the blue bubbles. A door is in the way? Fly through its hole. Press A on the marks: every good beat pushes you forward.", GM_VEIN, 0, SG_VEIN, 104 },
    { "Age 10", "The poem", "Calm down, step by step", "Emil is afraid and you beat too fast. Slow down. Look at the bar: keep the heart inside the green part until the ring is full. Then the green part moves down again. Do not listen to the Brain!", GM_ZONE, ST_STAGE, SG_STAGE, 150 },
    { "Age 19", "Vera", "Dance to the song", "Red marks: press A. Yellow marks: press B. A hollow white mark means: she looks at him. Then do NOT press. Miss one beat for her. Listen to the music, it helps.", GM_MARK, ST_RIVER, SG_DANCE, 92 },
    { "Age 26", "The wedding", "Send blood to who asks", "Everybody wants blood today. A place that asks gets a bubble with an arrow. Press that arrow: one beat goes there. The number says how many beats it needs. The ring says how much time is left. Help the one with the shortest time first.", GM_SEND, 0, SG_WED, 112 },
    { "Age 30", "The small one", "Answer her small heart", "First the baby's heart beats: small white marks. You only listen. Then it is your turn: the same beats, in red and yellow. Press A for red and B for yellow. In the end she will sleep.", GM_MARK, ST_NURSERY, SG_LULL, 72 },
    { "Age 39", "The ice", "Find Pudding the dog", "Swim with the arrows. It is dark. Press A to beat: your light shows the way. But every beat costs air. Air is the blue bar. Bubbles under the ice give you new air. Follow the yellow arrow.", GM_DIVE, ST_DIVE, SG_ICE, 60 },
    { "Age 52", "The closed road", "Open the closed road", "Fly through the blood to the closed road. Move with the arrows. Do not touch the yellow cheese on the wall, and go through the holes in the doors. Press A on the marks. At the end, beat the cheese away with A and B.", GM_VEIN, 0, SG_FAT, 108 },
    { "Age 61", "Our song", "Dance once more", "Red marks: press A. Yellow marks: press B. It is slow and easy. Only keep going.", GM_MARK, ST_KITCHEN, SG_RADIO, 76 },
    { "Later", "Five floors", "Climb to the top", "You are new here. YOU make the speed again: every A is a step. Keep the heart inside the green part of the bar. This body is slow to answer, so be patient. When you see B, press B to jump.", GM_ZONE, ST_STAIRS, SG_STAIRS, 90 },
    { "Autumn", "The bench", "Play the song for her", "Red marks: press A. Yellow marks: press B. Hollow white marks: do not press. You know this song.", GM_MARK, ST_PARK, SG_END, 84 },
    { "Any night", "Night shift", "How far can you go?", "Ride with the blood as far as you can. Catch bubbles, go through the holes, do not touch the cheese. A mistake costs strength; bubbles and good beats give it back. No strength left: the night is over.", GM_VEIN, 0, SG_VEIN, 104 } };
/* the charts: one string for each bar, eight eighths.  A, B: press.  s: do not press.  a, b: the small heart does it */
static const char *BAR0[] = { "A...A...", "A...A...", "A...A...", "A...A...", "A.A.A...", "A.A.A...", "A.A.A.A.", "A.A.A.A.", "A...A...", "A.A.A.A.", "A.A.A.A.", "A.A.A.A.", "A.A.A...", "A.A.A.A.", "A.A.A.A.", "A.......", 0 };
static const char *BAR4[] = { "A...A...", "A...A...", "A.A.A.A.", "A.A.A...", "A...B...", "A...B...", "A.A.B...", "A.A.B...", "A.A.s.A.", "A.A.B...", "A.A.s.A.", "A.B.A...", "A..B..A.", "A..B..A.", "A..B..A.", "A...s...",
    "A..B..A.", "A..B..A.", "A.A.B.B.", "A.A.s.A.", "A..B..A.", "A..B..s.", "A..B..A.", "A.B.A.B.", "A..B..A.", "A..B..A.", "A.s.A.B.", "A.B.A.B.", "A..B..A.", "A..B..A.", "A.B.A.B.", "A.......", 0 };
static const char *BAR5[] = { "a...a...", "A...A...", "a.a.a...", "A.A.A...", "a...a.a.", "A...A.A.", "a...b...", "A...B...", "a.a.b...", "A.A.B...", "a..b..a.", "A..B..A.", "a.b.a.b.", "A.B.A.B.", "a..b..a.", "A..B..A.", "a...b...", "A...B...", "a.......", "A.......", 0 };
static const char *BAR8[] = { "A...A...", "A...B...", "A...B...", "A.A.B...", "A..B..A.", "A..B..A.", "A.A.B...", "A...B...", "A..B..A.", "A...B...", "A...A...", "A.......", 0 };
static const char *BAR8B[] = { "A...A...", "A...A...", "A...A...", "A...A...", "A...A...", "A...A...", "A...A...", "A...A...", "A...A...", "A.......", "A.......", "A.......", 0 };
static const char *BAR10[] = { "A...A...", "A...B...", "A..B..A.", "A..B..A.", "A..B..A.", "A...s...", "A..B..A.", "A.B.A.B.", "A..B..A.", "A..B..A.", "A.A.B...", "A..B..s.", "A..B..A.", "A.B.A.B.", "A..B..A.", "A...s...", "A..B..A.", "A..B..A.", "A.B.A.B.", "A..B..A.", "A.B.A.B.", "A..B..A.", "A...B...", "A.......", 0 };
static const char *BARV[] = { "A.A.A.A.", "A.A.A.A.", "A.A.A.A.", "A.A.A...", 0 };
static const char *BARX[] = { "A.A.B...", "A.A.B...", "A..B..A.", "A.B.A.B.", 0 };
typedef struct { float b; char k; uint8_t st; } Mark;               /* st: 0 waiting, 1 good, 2 on the dot, 3 missed */
static Mark mk[420]; static int nmk, loopbars;
static struct {
    int ch, seg, won, assist, fails, mi, hits, miss, perf, combo, gold, jump, step, items, tgt, hurt, bark, pock; uint32_t marks_;
    float t, winT, str, prog, ph, beat, ring, est, lastT, cen, half, hold, dist, gap, tired, jumpT, obst, stepT, segT, goldT, gx, gy, z, px, py, vx, vy, spd, hp, air, glow, x, y, dx, dy, face, foot, bumpT, warnT, lookT, low, lubs, tilt;
    struct { int need, all; float t, T, joy; } dm[4]; struct { float u; int to; } dr[8]; float spawnT; int done;
} S;
#define ENDST (NCH * 3)
static struct { int stage, guide, vol, voice, seen_trailer, finished, night; unsigned kept, beats; int stars[NCH]; } G;       /* stage = chapter * 3 + (0 story before, 1 the chapter, 2 story after); ENDST = the end */
static char toastS[120]; static float toastT; static void toast(const char *s, float t) { snprintf(toastS, sizeof toastS, "%s", s); toastT = t; }
static int barkQ = -1; static float barkT; static int barkv; static void bark(int v) { if (VX_.on) { barkQ = v; barkT = 0; return; } barkv = v; barkT = VO[v].len / 16000.f + 1.0f; vox(v); }
static const struct { const char *n, *t; } KEPT[NCH * 2] = {
    { "A song", "She sang. We did not know the words." }, { "A hand", "Somebody put a hand on the wall. From the outside." }, { "A red kite", "It flew over the church. Nobody held it." }, { "Wet grass", "He fell. It smelled of summer." }, { "One deep breath", "The best kind. And it was free." }, { "Music", "From in here, music looks like waves." },
    { "The paper moon", "Painted by the smallest girl in the class." }, { "Row two", "His mother. Her lips said every word with him." }, { "Her hand", "Cold fingers. Warm hand." }, { "One lamp", "It was broken. It blinked in time with us." }, { "The ring", "It did not fit. She laughed until it did." }, { "Rain", "Four drops. Nobody went inside." }, { "Ten fingers", "He counted them. Eleven times." }, { "First snow", "At four in the morning. Only we saw it." },
    { "Green light", "The sun, from the wrong side of the ice." }, { "A red mitten", "Lost last winter. A small fish lives in it." }, { "An echo", "An old beat came back. From when he was young." }, { "A scar", "The goose was here." }, { "Flour", "On her nose. He did not tell her." }, { "Her hand, again", "She did not let go." },
    { "A window", "She looked out of it for nineteen years." }, { "New shoes", "She never needed them before." }, { "The same song", "She hums it. She does not know why." }, { "Now", "This one. Right here." } };

static void chart(const char **bars, int loop)
{
    int b, i; nmk = 0; for (b = 0; bars[b]; b++) for (i = 0; i < 8; i++) if (bars[b][i] != '.' && nmk < 418) { mk[nmk].b = b * 4 + i * .5f; mk[nmk].k = bars[b][i]; mk[nmk].st = 0; nmk++; } loopbars = loop ? b : 0; if (loop) { int n = nmk; for (i = 0; i < n; i++) { mk[nmk] = mk[i]; mk[nmk++].b += b * 4; } } S.mi = 0;      /* a chart that repeats is there twice, so that the next marks are always in sight */
}
static float barsT(void) { return nmk ? mk[nmk - 1].b : 1; }
/* ---- the veins: things along the way, from a list that never ends but is always the same ---- */
enum { IT_NONE, IT_AIR, IT_DOOR, IT_FAT };
typedef struct { int k; float z, x, y, a; } Item;
#define IGAP 3.0f
static Item item_at(int i)
{
    Item it = { 0, 10 + i * IGAP, 0, 0, 0 }; int ch = S.ch, h = (int)(hsh(i, 31 + ch) & 255); float a = rnd(i / (ch == C_AIR ? 4 : 3), 5 + ch) * 6.2832f + (i % 4) * .35f; it.a = a; if (i < 0) return it;
    if (i % 9 == 8 || (ch == C_NIGHT && i > 40 && i % 5 == 4)) { it.k = IT_DOOR; it.a = rnd(i, 77 + ch) * 6.2832f; it.x = cs(it.a) * .42f; it.y = sn(it.a) * .42f; return it; }
    if (i % 9 == 7 || i % 9 == 0) return it; /* room before and after a door */
    if (ch == C_AIR) { it.k = IT_AIR; it.x = cs(a) * .46f; it.y = sn(a) * .46f; return it; }
    if (h & 1) { it.k = IT_FAT; it.x = cs(a) * .62f; it.y = sn(a) * .62f; } else { it.k = IT_AIR; it.x = cs(a + 2.4f) * .40f; it.y = sn(a + 2.4f) * .40f; } return it;
}
static uint8_t taken[64];                              /* the last 64 things: caught or passed */
/* ---- under the ice: a map of 20 x 15 rooms.  # rock, . water, o a bubble of air under the ice ---- */
static const char *DM[15] = {
    "####################",
    "#..H...o#...o....###",
    "#.......#..........#",
    "#...#...#...##.....#",
    "##..##.....####..o.#",
    "##...###...####....#",
    "#.....##...###...###",
    "#..#...##...##...###",
    "#..##..o#........###",
    "#...##..##...#....##",
    "##...#......###....#",
    "##.o.##....#####...#",
    "#.....###..####..o.#",
    "#..........###.....#",
    "####################" };
#define DW 640
#define DH 480
static u16 dmap[DW * DH]; static uint8_t dsol[60 * 80]; static int dmade;
#define NDOG 6
static const uint8_t DOGAT[NDOG][2] = { { 3, 6 }, { 5, 13 }, { 10, 12 }, { 17, 11 }, { 16, 2 }, { 10, 3 } };
static uint8_t dist_[15][20]; static int dist_for = -1;
static int dcell(int x, int y) { return x < 0 || y < 0 || x > 19 || y > 14 || DM[y][x] == '#'; }
static void dbfs(int tx, int ty) { int i, ch = 1, x, y; if (dist_for == ty * 20 + tx) return; dist_for = ty * 20 + tx; memset(dist_, 255, sizeof dist_); dist_[ty][tx] = 0; for (i = 0; i < 90 && ch; i++) { ch = 0; for (y = 0; y < 15; y++) for (x = 0; x < 20; x++) if (dist_[y][x] == i) { static const int8_t D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }; int k; for (k = 0; k < 4; k++) { int X = x + D[k][0], Y = y + D[k][1]; if (!dcell(X, Y) && dist_[Y][X] == 255) { dist_[Y][X] = i + 1; ch = 1; } } } } }
static int dsolid(float x, float y) { int X = (int)x >> 3, Y = (int)y >> 3; return X < 0 || Y < 0 || X >= 80 || Y >= 60 || dsol[Y * 80 + X]; }
static void near_pocket(int *px_, int *py) { int x, y, b = 9999; static int lx = -1, ly = -1, rx = 3, ry = 1; int cx = (int)S.x / 32, cy = (int)S.y / 32; if (cx == lx && cy == ly) { *px_ = rx; *py = ry; return; } lx = cx; ly = cy; for (y = 0; y < 15; y++) for (x = 0; x < 20; x++) if (DM[y][x] == 'o' || DM[y][x] == 'H') { dbfs(x, y); if (!dcell(cx, cy) && dist_[cy][cx] < b) { b = dist_[cy][cx]; rx = x; ry = y; } } *px_ = rx; *py = ry; }
/* ---- the guide ---- */
enum { ACT_NONE, ACT_MARK, ACT_FAST, ACT_SLOW, ACT_KEEP, ACT_JUMP, ACT_STEER, ACT_SWIM, ACT_LIGHT, ACT_FIRST, ACT_REST, ACT_SEND };
typedef struct { int act; char s[64]; float tx, ty; char key; } Now_;
static void dive_target(int *tx, int *ty) { if (S.air < .30f || (S.air < .8f && S.pock)) near_pocket(tx, ty); else if (S.step < NDOG) { *tx = DOGAT[S.step][0]; *ty = DOGAT[S.step][1]; } else { *tx = 3; *ty = 1; } }
static void now_(Now_ *n)
{
    int i; memset(n, 0, sizeof *n); if (S.won) { snprintf(n->s, 64, "Well done!"); return; }
    if (S.ch == C_WOMB && S.seg == 0) { n->act = ACT_FIRST; n->key = 'A'; snprintf(n->s, 64, S.step == 0 ? "Press A" : S.step < 5 ? "Again! Press A" : "Good..."); return; }
    if (CP[S.ch].gm == GM_MARK || (S.ch == C_ROAD && S.seg == 1)) {
        n->act = ACT_MARK; for (i = S.mi; i < nmk; i++) if (mk[i].st == 0) break; if (i >= nmk) { snprintf(n->s, 64, "..."); n->act = ACT_NONE; return; } n->key = mk[i].k;
        if (S.ch == C_SONG && S.seg == 1) snprintf(n->s, 64, "Keep going. Press A"); else if (mk[i].k == 'a' || mk[i].k == 'b') snprintf(n->s, 64, "Listen to her heart"); else if (mk[i].k == 's') snprintf(n->s, 64, "Hollow: do NOT press!"); else if (mk[i].k == 'B') snprintf(n->s, 64, "Yellow mark: press B"); else snprintf(n->s, 64, "On your heart: press A"); return; }
    if (CP[S.ch].gm == GM_ZONE) { float lo = S.cen - S.half, hi = S.cen + S.half; if (S.obst > 0 && S.obst < 62 && S.jumpT <= 0) { n->act = ACT_JUMP; n->key = 'B'; snprintf(n->s, 64, "Jump! Press B"); return; }
        if (S.est < lo) { n->act = ACT_FAST; n->key = 'A'; snprintf(n->s, 64, "Too slow: press A faster"); } else if (S.est > hi) { n->act = ACT_SLOW; n->key = 'A'; snprintf(n->s, 64, "Too fast: wait longer"); } else { n->act = ACT_KEEP; n->key = 'A'; snprintf(n->s, 64, "Good! Keep this speed"); } return; }
    if (CP[S.ch].gm == GM_VEIN) { int k = (int)((S.z - 10) / IGAP) - 1; n->act = ACT_STEER; n->tx = 0; n->ty = 0; snprintf(n->s, 64, "On your heart: press A");
        for (i = k < 0 ? 0 : k; i < k + 5; i++) { Item it = item_at(i); if (!it.k || it.z < S.z - .1f || it.z > S.z + 9 || (taken[i & 63])) continue; n->tx = it.x; n->ty = it.y; if (it.k == IT_AIR) snprintf(n->s, 64, "Catch the blue bubble"); else if (it.k == IT_DOOR) snprintf(n->s, 64, "Fly through the hole"); else { n->tx = -it.x * .6f; n->ty = -it.y * .6f; snprintf(n->s, 64, "Avoid the cheese"); } break; } return; }
    if (CP[S.ch].gm == GM_SEND) { static const char *P_[4] = { "Up: blood for the Brain", "Left: blood for the hand", "Right: for the Stomach", "Down: blood for the legs" }; int b = -1; float bt = 9; for (i = 0; i < 4; i++) if (S.dm[i].need > 0 && S.dm[i].t / S.dm[i].T < bt) { bt = S.dm[i].t / S.dm[i].T; b = i; } if (b < 0) { snprintf(n->s, 64, "Wait. Who asks next?"); return; } n->act = ACT_SEND; n->tx = b; snprintf(n->s, 64, "%s", P_[b]); return; }
    { int tx, ty, cx = (int)S.x / 32, cy = (int)S.y / 32, k; static const int8_t D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }; float bx, by; dive_target(&tx, &ty); dbfs(tx, ty); bx = tx * 32 + 16; by = ty * 32 + 16; if (!dcell(cx, cy) && dist_[cy][cx] > 0 && dist_[cy][cx] < 255) for (k = 0; k < 4; k++) { int X = cx + D[k][0], Y = cy + D[k][1]; if (!dcell(X, Y) && dist_[Y][X] == dist_[cy][cx] - 1) { bx = X * 32 + 16; by = Y * 32 + 16; break; } }
      n->tx = bx; n->ty = by; if (S.glow < .22f && S.air > .10f) { n->act = ACT_LIGHT; n->key = 'A'; snprintf(n->s, 64, "Dark! Press A for light"); } else { n->act = ACT_SWIM; if (S.air < .30f || (S.air < .8f && S.pock)) snprintf(n->s, 64, S.pock ? "Breathe! Wait here" : "Air! Go to the bubbles"); else snprintf(n->s, 64, S.step < NDOG ? "Swim: follow the arrow" : "Got him! Back to the hole"); if (S.pock && S.air < .8f) { n->tx = S.x; n->ty = S.y; } } }
}
/* ---- starting ---- */
static void seg_start(void);
static void play_start(int ch) { memset(&S, 0, sizeof S); S.ch = ch; S.str = .6f; S.face = 1; S.obst = -1; S.gap = 45; S.air = 1; S.ring = -1; S.goldT = -1; memset(taken, 0, sizeof taken); barkQ = -1; barkT = 0; dist_for = -1; seg_start(); }
static void seg_start(void)
{
    const Chap *c = &CP[S.ch]; float bpm = c->bpm; S.segT = 0; S.mi = 0; nmk = 0; mu_layers = .6f; A.muf = 1; A.wind = A.water = 0; if (c->gm != GM_VEIN && c->gm != GM_DIVE && c->gm != GM_SEND) set_go(c->set);
    switch (S.ch) {
    case C_WOMB: A.muf = .42f; A.water = .10f; if (S.seg == 0) { song(SG_NONE, 60, 0); return; } chart(BAR0, 0); break;
    case C_GOOSE: S.cen = 118; S.half = 17; S.est = 0; song(SG_GOOSE, 118, .8f); A.lim = 0; A.wind = .05f; return;
    case C_POEM: S.cen = 142; S.half = 15; S.est = 150; song(SG_STAGE, 150, .8f); A.lim = 0; S.step = 0; return;
    case C_STAIRS: if (S.seg == 0) { S.cen = 88; S.half = 16; S.est = 0; S.step = 0; song(SG_STAIRS, 88, .8f); } else { set_go(ST_PARK); S.cen = 126; S.half = 18; S.est = 0; S.gap = 40; S.dist = 0; song(SG_GOOSE, 126, .8f); A.wind = .05f; } A.lim = 0; return;
    case C_AIR: case C_NIGHT: chart(BARV, 1); S.spd = 3; S.z = 0; tseed = S.ch; break;
    case C_ROAD: if (S.seg == 0) { chart(BARV, 1); S.spd = 3; S.z = 0; tseed = 4; } else { chart(BARX, 1); S.hp = 26; } break;
    case C_VERA: chart(BAR4, 0); A.water = .03f; break; case C_SMALL: chart(BAR5, 0); break; case C_BENCH: chart(BAR10, 0); A.wind = .04f; break;
    case C_SONG: if (S.seg == 0) { chart(BAR8, 0); A.muf = .8f; } else { set_go(ST_HOSP); chart(BAR8B, 0); song(SG_ALONE, 60, .8f); song_at(-4); S.ph = -4; return; } break;
    case C_WED: S.spawnT = 1.2f; break;
    case C_ICE: S.x = 3.5f * 32; S.y = 1.6f * 32; S.glow = 1; S.step = 0; A.water = .22f; song(SG_ICE, 60, .8f); return;
    default: break; }
    song(c->song, bpm, .8f); song_at(-4); S.ph = -4;
}
static void beat_fx(float v) { S.beat = 1; S.ring = 0; S.glow = 1; S.lubs++; G.beats++; snd_lub(v); { int i, b = 0; for (i = 1; i < 3; i++) if (twave[i] > twave[b] || twave[i] == 0) b = i; for (i = 0; i < 3; i++) if (twave[i] <= 0) b = i; twave[b] = 1.4f; } }
static void go_seg(int s) { S.seg = s; seg_start(); }
static void win(void) { if (S.won) return; S.won = 1; S.winT = 0; S.str = 1; A.lim = 1e9f; ding(1, .13f); ding(3, .13f); ding(5, .13f); }
static void hurt(float d) { S.str -= d; S.low = 1; if (S.ch == C_SONG || S.ch == C_BENCH) S.str = maxf(S.str, .2f); }
/* too weak: a short faint, a few bars back, and it gets easier each time.  You can not lose */
static void faint(void)
{
    int i; float back; S.fails++; S.assist = S.assist < 4 ? S.assist + 1 : 4; S.str = .5f; S.warnT = 2.6f; if (CP[S.ch].gm != GM_MARK) return; back = (fli(S.ph / 16)) * 16.f; if (S.ph - back < 4 && back >= 16) back -= 16; if (back < 0) back = 0; for (i = 0; i < nmk; i++) if (mk[i].b >= back) mk[i].st = 0; for (i = 0; i < nmk && mk[i].b < back; i++) { } S.mi = i; song_at(back - 4); S.ph = back - 4; A.bpm = CP[S.ch].bpm * (1 - .05f * S.assist);
}
static float win_s(void) { return .17f + .025f * S.assist; }      /* half the time window, seconds */
/* ---- pressing on the marks ---- */
static void mark_press(char key)
{
    int i, b = -1; float sp = 60 / A.bpm, best = 9; for (i = S.mi; i < nmk; i++) { float d = (mk[i].b - S.ph) * sp; if (d > .4f) break; if (mk[i].st || mk[i].k == 'a' || mk[i].k == 'b') continue; if (absf(d) < absf(best)) { best = d; b = i; } }
    if (key == 'A') beat_fx(b >= 0 && absf(best) < win_s() ? .9f : .55f); else { S.beat = maxf(S.beat, .6f); S.ring = 0; snd_dub(.9f); G.beats++; }
    if (b < 0 || absf(best) > win_s()) { if (S.ph > 0 && S.ch != C_WOMB && b >= 0) S.str = maxf(.1f, S.str - .012f); return; }
    if (mk[b].k == 's') { mk[b].st = 3; S.miss++; hurt(.05f); S.combo = 0; toast("She looks: do not press", 1.2f); return; }
    if (mk[b].k != key) { mk[b].st = 3; S.miss++; hurt(.05f); S.combo = 0; toast(mk[b].k == 'A' ? "Red is A" : "Yellow is B", 1.2f); return; }
    { int pf = absf(best) < .075f; mk[b].st = pf ? 2 : 1; S.hits++; S.perf += pf; S.combo++; S.str = minf(1, S.str + (pf ? .05f : .035f)); S.hurt = 0; if (CP[S.ch].gm == GM_VEIN) S.spd = minf(6.4f, S.spd + .9f); if (S.ch == C_ROAD && S.seg == 1) { S.hp -= 1; S.bumpT = .3f; hiss(.16f, .12f, .4f, .2f); } if (S.combo && S.combo % 16 == 0) ding(2 + (S.combo / 16) % 4, .10f); }
}
static void marks_step(void)
{
    int i; float sp = 60 / A.bpm; if (loopbars && S.ph >= loopbars * 4) { SDL_LockAudio(); A.ph -= loopbars * 4; mu_i -= loopbars * 8; SDL_UnlockAudio(); S.ph -= loopbars * 4; { int n = nmk / 2; for (i = 0; i < n; i++) { mk[i].st = mk[i + n].st; mk[i + n].st = 0; } S.mi = S.mi > n ? S.mi - n : 0; } }
    for (i = S.mi; i < nmk; i++) { float d = (mk[i].b - S.ph) * sp; if (d > 0) break; if (mk[i].st == 0) {
            if (mk[i].k == 'a' || mk[i].k == 'b') { mk[i].st = 1; S.lookT = 1; if (mk[i].k == 'a') snd_small(1); else LOCKED((swp_raw(820, 460, .06f, .20f, 1), bell_raw(560, .12f, .08f, 1.5f, 1.2f))); }
            else if (mk[i].k == 's') { if (d < -win_s()) { mk[i].st = 2; S.hits++; S.str = minf(1, S.str + .05f); S.lookT = 1; sfx(mf[84], .07f, .8f, 3.98f, .4f); } }
            else if (d < -win_s()) { if (S.assist >= 4) { mk[i].st = 1; beat_fx(.5f); } else { mk[i].st = 3; S.miss++; S.combo = 0; hurt(S.ch == C_WOMB ? .04f : .07f); } } } if (i == S.mi && mk[i].st) S.mi++; }
}
/* ---- one step of the game ---- */
#define BARK(n_, cond, v_) if (S.bark == n_ && (cond)) { S.bark++; bark(v_); }
static void step_zone(float dt)
{
    int A_ = pressed[B_A]; float lag = S.ch == C_STAIRS ? .30f : .5f; S.lastT += dt;
    if (A_) { float inst = 60 / clf(S.lastT, .22f, 2); if (S.lastT > 2.2f) inst = 60; S.est = S.est < 20 ? 70 : mixf(S.est, inst, lag); S.lastT = 0; beat_fx(.8f); S.foot += 1; SDL_LockAudio(); A.lim = fli((float)A.lim + .001f) + 1; if (A.lim - A.ph > 2) A.ph = A.lim - 2; SDL_UnlockAudio(); if (S.ch != C_POEM) hiss(.05f, .04f, .35f, .1f); }
    if (S.lastT > .25f) { float q = 60 / S.lastT * 1.12f; if (S.est > q) S.est = q; } A.bpm = clf(S.est * 1.08f, 40, 200);
    { int in = S.est >= S.cen - S.half && S.est <= S.cen + S.half; mu_layers = mixf(mu_layers, in ? 1 : .35f, dt * 2); S.str = clf(S.str + (in ? .10f : -.05f) * dt, .15f, 1); if (in) S.hits++; else S.miss++;
        if (S.ch == C_POEM) {
            static const float CE[7] = { 142, 128, 114, 102, 90, 80, 72 }; if (in) S.hold += dt; else S.hold = maxf(0, S.hold - dt * .5f); S.stepT += dt; S.half = 15 + minf(12, maxf(0, S.stepT - 14) * .6f); S.prog = (S.step + minf(1, S.hold / 5.5f)) / 7;
            if (S.hold > 5.5f) { S.hold = 0; S.stepT = 0; S.step++; ding(S.step % 6, .12f); if (S.step >= 7) { win(); return; } S.cen = CE[S.step]; }
            BARK(0, S.step == 1 && S.hold > .4f, V_d3); BARK(1, S.step == 3 && S.hold > .4f, V_d4); BARK(2, S.step == 4 && S.hold > .3f, V_d5); BARK(3, S.step == 5 && S.hold > .3f, V_d6); BARK(4, S.step == 6 && S.hold > .3f, V_d7); return; }
        if (S.ch == C_STAIRS && S.seg == 0) { float v = S.est / 60 * (in ? 1 : .6f); static const float CF[5] = { 88, 96, 106, 114, 122 }; S.dist += v * dt; S.stepT += dt; S.half = 16 + minf(10, S.stepT * .1f); S.cen = CF[S.step > 4 ? 4 : S.step]; S.prog = S.dist / 80 * .6f; if (S.dist > (S.step + 1) * 16) { S.step++; S.stepT = 0; ding(S.step % 6, .13f); if (S.step >= 5) { bark(V_j9); S.seg = 2; S.segT = 0; S.obst = -1; A.lim = 1e9f; A.bpm = 96; return; } { static const char *F_[5] = { "", "Floor one!", "Floor two!", "Floor three!", "Floor four!" }; toast(F_[S.step], 1.6f); } } return; }
        /* the goose */
        { float v = S.est / 60, tot = S.ch == C_GOOSE ? 170 : 90, u = S.dist / tot; S.dist += v * dt; S.prog = S.ch == C_GOOSE ? u : .6f + .4f * u; S.half = 17 + minf(10, S.fails * 3);
            if (S.ch == C_GOOSE) { S.step = u < .25f ? 0 : u < .45f ? 1 : u < .62f ? 2 : u < .82f ? 0 : 3; S.cen += (((float[4]){ 118, 140, 104, 148 })[S.step] - S.cen) * minf(1, dt * 1.2f); if (S.step != S.mi) { static const char *H_[4] = { "Flat road. Keep going.", "Uphill! Beat faster.", "Downhill! Slower now.", "The gate! As fast as you can!" }; S.mi = S.step; toast(H_[S.step], 2.2f); } S.low = 0; S.tilt += (((float[4]){ 0, .13f, -.11f, .05f })[S.step] - S.tilt) * minf(1, dt * 1.6f); } else S.cen = 126 + 12 * u;
            if (S.est < S.cen - S.half) S.gap -= S.segT > 7 ? dt * 9 : 0; else if (S.est > S.cen + S.half) { S.tired += dt * .22f; S.gap += dt * 2; } else { S.gap += dt * 4.5f; S.tired = maxf(0, S.tired - dt * .3f); } S.gap = minf(S.gap, 74);
            if (S.tired > 1) { S.tired = .3f; S.est *= .6f; S.gap -= 10; toast("Out of breath! Slower.", 1.8f); if (S.ch == C_GOOSE) bark(V_b5); }
            if (S.gap <= 0) { S.gap = 42; S.fails++; S.bumpT = 1.2f; snd_honk(); toast("The goose got us! Run on.", 2.2f); if (S.fails == 1 && S.ch == C_GOOSE) bark(V_b6); }
            /* puddles */
            { int k = (int)(S.dist / 21); float x = (k * 21 + 14 - S.dist) * 34; if (S.jumpT > 0) S.jumpT -= dt; if (S.dist < tot - 10 && S.dist > 8) S.obst = x > -20 ? x : -1; else S.obst = -1; if (pressed[B_B] && S.jumpT <= 0) { S.jumpT = .62f; sweep(300, 720, .16f, .14f, 0); } if (S.obst > -8 && S.obst < 4 && S.jump != k + 1) { S.jump = k + 1; if (S.jumpT > 0) { S.gap += 5; S.str = minf(1, S.str + .08f); ding(4, .10f); } else { S.gap -= 7; S.est *= .8f; hiss(.3f, .3f, .3f, .1f); toast("Splash! Press B to jump", 1.6f); } } }
            { static float ht; ht -= dt; if (ht < 0) { ht = 2.6f + 3 * rnd((int)(rt * 7), 3); if (S.gap < 55) snd_honk(); } }
            if (S.ch == C_GOOSE) { BARK(0, S.est > 20 && S.est < S.cen - S.half - 4 && S.segT > 7, V_b4); BARK(0, u > .5f, V_b4); } if (S.dist >= tot) { snd_honk(); win(); } } }
}
static void bump(const char *s) { hurt(.10f); S.bumpT = .5f; S.spd = maxf(1.6f, S.spd * .45f); S.combo = 0; S.miss++; hiss(.25f, .14f, .25f, .1f); sweep(200, 90, .15f, .3f, 1); if (S.ch == C_NIGHT) S.str -= .10f; toast(s, 1.1f); }
static void step_vein(float dt)
{
    int k, i; float fx = (btn[B_RIGHT] ? 1 : 0) - (btn[B_LEFT] ? 1 : 0), fy = (btn[B_DOWN] ? 1 : 0) - (btn[B_UP] ? 1 : 0), r, base = 3.3f; S.vx += (fx * 1.55f - S.vx) * minf(1, dt * 7); S.vy += (fy * 1.55f - S.vy) * minf(1, dt * 7); S.px += S.vx * dt; S.py += S.vy * dt; r = sqrtf(S.px * S.px + S.py * S.py); if (r > .64f) { S.px *= .64f / r; S.py *= .64f / r; }
    S.spd += (base - S.spd) * minf(1, dt * .9f); if (S.ch == C_ROAD && S.seg == 1) { S.spd = 0; S.prog = .75f + .25f * (1 - S.hp / 26); if (S.hp <= 0) { win(); return; } if (S.hp < 13 && S.segT > 12 && !(S.marks_ & 2)) { S.marks_ |= 2; } return; }
    k = (int)((S.z - 10) / IGAP); S.z += S.spd * (S.ch == C_NIGHT ? 1 + minf(1.5f, S.z * .0011f) : 1) * dt; if (S.ch == C_NIGHT) { S.str -= dt * (.012f + minf(.07f, S.z * .00007f)); S.assist = 0; }
    for (i = k - 1; i <= k + 2; i++) if (i >= 0) { Item it = item_at(i); float dz = it.z - S.z, dx = it.x - S.px, dy = it.y - S.py, d = sqrtf(dx * dx + dy * dy); if (dz > 6) taken[i & 63] = 0; if (taken[(i + 6) & 63]) taken[(i + 6) & 63] = 0; if (!it.k || taken[i & 63] || dz > .35f || dz < -1.2f) continue;
        if (it.k == IT_AIR) { if (d < .36f + .04f * S.assist) { taken[i & 63] = 1; S.items++; S.hits++; S.str = minf(1, S.str + .05f); sfx(mf[chord_now()[1 + S.items % 3] + 24], .11f, .4f, 2, .5f); } else if (dz < -.2f) taken[i & 63] = 2; }
        else if (it.k == IT_DOOR) { if (dz < .05f) { taken[i & 63] = 1; if (d < .44f + .05f * S.assist) { S.str = minf(1, S.str + .06f); S.hits++; sweep(500, 900, .14f, .10f, 0); } else { bump("Go through the hole!"); S.px = mixf(S.px, it.x, .5f); S.py = mixf(S.py, it.y, .5f); S.assist = S.assist < 4 ? S.assist + 1 : 4; } } }
        else if (dz < .15f) { taken[i & 63] = 1; if (d < .44f - .04f * S.assist) bump("Ouch! Not the cheese."); } }
    if (S.ch == C_AIR) { S.prog = S.items / 30.f; BARK(0, S.items >= 12, V_c3); if (S.items >= 30) win(); } else if (S.ch == C_ROAD) { S.prog = S.z / 210 * .75f; if (S.z > 210) { S.bark = 0; go_seg(1); S.px = 0; S.py = .3f; bark(V_h4); return; } } else { S.prog = 0; if (S.str <= .02f) { S.won = 1; S.winT = 0; } }
}
static void step_dive(float dt)
{
    float fx = (btn[B_RIGHT] ? 1 : 0) - (btn[B_LEFT] ? 1 : 0), fy = (btn[B_DOWN] ? 1 : 0) - (btn[B_UP] ? 1 : 0), sp = 62 + 34 * S.glow, nx, ny, r = 8; int cx, cy, k; if (fx && fy) sp *= .72f;
    if (pressed[B_A]) { beat_fx(.9f); S.air -= .030f; } S.glow = maxf(0, S.glow - dt * .36f); S.air -= dt * .006f; S.vx += (fx * sp - S.vx) * minf(1, dt * 3.2f); S.vy += (fy * sp - S.vy) * minf(1, dt * 3.2f); if (absf(S.vx) > 4) S.face = S.vx > 0 ? 1 : -1; S.foot += dt * (.5f + (absf(S.vx) + absf(S.vy)) * .012f);
    nx = S.x + S.vx * dt; if (dsolid(nx + (S.vx > 0 ? r : -r), S.y - 5) || dsolid(nx + (S.vx > 0 ? r : -r), S.y + 5)) S.vx = 0; else S.x = nx; ny = S.y + S.vy * dt; if (dsolid(S.x - 5, ny + (S.vy > 0 ? r : -r)) || dsolid(S.x + 5, ny + (S.vy > 0 ? r : -r))) S.vy = 0; else S.y = ny;
    cx = (int)S.x / 32; cy = (int)S.y / 32; k = DM[cy][cx] == 'o' || DM[cy][cx] == 'H'; if (k) { if (!S.pock) { sweep(300, 900, .3f, .10f, 0); hiss(.12f, .5f, .2f, .1f); } S.air = minf(1, S.air + dt * .55f); } S.pock = k; S.str = .3f + .7f * S.air; mu_layers = .5f + .5f * S.glow;
    if (S.air <= 0) { int px_, py; near_pocket(&px_, &py); S.x = px_ * 32 + 16; S.y = py * 32 + 18; S.vx = S.vy = 0; S.air = .6f; S.warnT = 2.6f; S.glow = 1; S.fails++; }
    if (S.step < NDOG) { float dx = DOGAT[S.step][0] * 32 + 16 - S.x, dy = DOGAT[S.step][1] * 32 + 16 - S.y; if (dx * dx + dy * dy < 30 * 30) { S.step++; ding(S.step, .13f); sweep(700, 1100, .1f, .12f, 1); sweep(600, 1000, .12f, .12f, 1); if (S.step < NDOG) { static const char *T_[NDOG] = { "", "Pudding is afraid! He swims on.", "Wrong way, Pudding!", "He thinks this is a game.", "Pudding! Stop! Sit!", "Nearly! One more time." }; toast(T_[S.step], 2.4f); } else { bark(V_g6); toast("Got him!", 2); } } } else if (cx == 3 && cy == 1 && S.y < 60) win();
    { int tx, ty; float d0 = 60; dive_target(&tx, &ty); (void)tx; (void)ty; (void)d0; S.prog = S.step / 7.f + (S.step == NDOG ? .14f * (1 - S.y / 480) : 0); } BARK(0, S.air < .45f, V_g5);
}
#define NWISH 60
static void step_send(float dt)
{
    static const int KY[4] = { B_UP, B_LEFT, B_RIGHT, B_DOWN }; int i, k, act = 0; S.prog = S.done / (float)NWISH; for (i = 0; i < 4; i++) { S.dm[i].joy = maxf(0, S.dm[i].joy - dt); if (S.dm[i].need > 0) { act++; S.dm[i].t -= dt; if (S.dm[i].t <= 0) { S.dm[i].need = 0; S.miss++; hurt(.13f); S.bumpT = .4f; S.combo = 0; sweep(300, 160, .3f, .16f, 1); toast(i == 0 ? "Too late! The Brain forgot a word." : i == 1 ? "Too late! He dropped the glass." : i == 2 ? "Too late! The Stomach is sad." : "Too late! He stepped on her foot.", 1.8f); } } }
    for (i = 0; i < 4; i++) if (pressed[KY[i]]) { beat_fx(.9f); for (k = 0; k < 7 && S.dr[k].u > 0; k++) { } S.dr[k].u = .01f; S.dr[k].to = i; if (S.dm[i].need > 0) { S.hits++; S.combo++; sfx(mf[chord_now()[1 + i % 3] + 12], .09f, .3f, 2, .8f); if (--S.dm[i].need == 0) { S.done++; S.dm[i].joy = 1; S.str = minf(1, S.str + .05f); ding(3 + S.done % 3, .10f); S.hold = maxf(S.hold, .25f); } } else { S.miss++; S.str = maxf(.05f, S.str - .03f); } }
    if (pressed[B_A] || pressed[B_B]) toast("Press an arrow: up, down, left, right", 1.4f);
    for (k = 0; k < 8; k++) if (S.dr[k].u > 0) { S.dr[k].u += dt * 4; if (S.dr[k].u >= 1) S.dr[k].u = 0; }
    if (S.done >= NWISH) { win(); return; } S.spawnT -= dt; { int mx = S.done < 5 ? 1 : S.done < 20 ? 2 : S.done < 42 ? 3 : 4; if (S.spawnT <= 0 && act < mx) { u32 h = hsh(S.lubs * 7 + S.done, (int)(S.t * 10)); for (i = h & 3, k = 0; k < 4 && (S.dm[i].need > 0 || S.dm[i].joy > .5f); k++) i = (i + 1) & 3; if (S.dm[i].need <= 0) { S.dm[i].need = S.dm[i].all = S.done < 3 ? 1 : 1 + ((h >> 5) % (S.done < 14 ? 2 : 3)); S.dm[i].T = S.dm[i].t = (S.done < 8 ? 6.5f : S.done < 34 ? 5.4f : 4.8f) + .7f * S.assist; S.spawnT = S.done < 6 ? 1.0f : S.done < 20 ? .75f : .55f; sfx(mf[76 + i * 3], .06f, .2f, 2, .6f); } } }
    if (S.str <= 0) { S.str = .5f; S.assist = S.assist < 4 ? S.assist + 1 : 4; S.fails++; S.warnT = 2.4f; for (i = 0; i < 4; i++) S.dm[i].need = 0; S.spawnT = 2; } BARK(0, S.done >= 16, V_w4); BARK(1, S.done >= 36, V_w5); mu_layers = .5f + .5f * S.str;
}
static void step_play(float dt)
{
    int gm = CP[S.ch].gm; if (A.bpm < 20) A.bpm = CP[S.ch].bpm;      /* whatever happened: the clock never stands still while you play */
    S.t += dt; S.segT += dt; S.beat = maxf(0, S.beat - dt * 3.2f); if (S.ring >= 0) { S.ring += dt * 1.9f; if (S.ring > 1) S.ring = -1; } S.bumpT = maxf(0, S.bumpT - dt); S.warnT = maxf(0, S.warnT - dt); S.lookT = maxf(0, S.lookT - dt * 1.2f); S.low = maxf(0, S.low - dt * 3); { int i; for (i = 0; i < 3; i++) if (twave[i] > 0) { twave[i] += dt * 15; if (twave[i] > 17) twave[i] = 0; } }
    if (barkQ >= 0 && !VX_.on && barkT < .5f) { int q = barkQ; barkQ = -1; bark(q); } if (barkT > 0) barkT -= dt;
    if (S.won) { S.winT += dt; return; }
    if (S.ch == C_WOMB && S.seg == 0) { if (pressed[B_A] && S.step < 5) { S.step++; S.hits++; beat_fx(1); if (S.step == 1) bark(V_a2); if (S.step == 5) { bark(V_a3); S.segT = 0; } } if (S.step >= 5 && S.segT > 4.2f) { go_seg(1); } return; }
    if (S.ch == C_STAIRS && S.seg == 2) { S.beat = maxf(S.beat, .3f); if (S.segT > 6.5f) { S.bark = 0; go_seg(1); bark(V_j10); barkQ = V_j11; } return; }
    if (gm == GM_MARK || gm == GM_VEIN) { float p = (float)A.ph - .03f * A.bpm / 60; S.ph += dt * A.bpm / 60; S.ph += (p - S.ph) * minf(1, absf(p - S.ph) > .5f ? 1 : dt * 5); marks_step(); if (pressed[B_A]) mark_press('A'); if (pressed[B_B]) mark_press('B'); mu_layers = mixf(mu_layers, S.str, dt * 2); }
    if (gm == GM_MARK) { S.prog = clf(S.ph / (barsT() + 2), 0, 1); if (S.str <= 0) faint();
        if (S.ch == C_WOMB) { static int lm; int q = fli(S.ph / 2); if (q != lm && S.ph > -4) { lm = q; snd_mum(1); S.lookT = 1; } BARK(0, S.ph > 6, V_a4); }
        if (S.ch == C_SONG) { if (S.seg == 0) { S.prog *= .5f; BARK(0, S.ph > 41, V_i2); } else { S.prog = .5f + .5f * S.prog; BARK(1, S.ph > 1, V_i3); BARK(2, S.ph > 9, V_i4); BARK(3, S.ph > 21, V_i5); BARK(4, S.ph > 29, V_i6); } if (S.seg == 0 && S.ph > barsT() + 2) { S.bark = 1; go_seg(1); return; } }
        if (S.ch == C_VERA) { BARK(0, S.ph > 34.5f, V_e4); }
        if (S.ch == C_SMALL) A.bpm = (72 - 14 * S.prog) * (1 - .05f * S.assist); if (S.ph > barsT() + 3) win(); }
    else if (gm == GM_ZONE) step_zone(dt); else if (gm == GM_VEIN) { step_vein(dt); if (S.str <= 0 && S.ch != C_NIGHT) { S.str = .4f; S.assist = S.assist < 4 ? S.assist + 1 : 4; S.fails++; } } else if (gm == GM_SEND) step_send(dt); else step_dive(dt);
    /* a golden moment floats by: X keeps it */
    if (S.ch < NCH) { static const float GA[2] = { .30f, .70f }; int k = S.gold & 3; if (S.goldT < 0 && k < 2 && S.prog > GA[k]) { S.goldT = 0; sfx(mf[88], .05f, 1.4f, 3.98f, .5f); sfx(mf[93], .04f, 1.6f, 3.98f, .5f); }
        if (S.goldT >= 0) { S.goldT += dt; S.gx = 214 - 21 * S.goldT; S.gy = 62 + 20 * sn(S.goldT * 1.7f + k); if (pressed[B_X]) { int id = S.ch * 2 + k; char b[120]; G.kept |= 1u << id; S.gold = (S.gold | (4 << k)) + 1; S.goldT = -1; snprintf(b, sizeof b, "%s. %s", KEPT[id].n, KEPT[id].t); toast(b, 4.5f); sfx(mf[81], .10f, .9f, 3.98f, .5f); sfx(mf[86], .10f, 1.2f, 3.98f, .5f); sfx(mf[93], .08f, 1.6f, 3.98f, .5f); } else if (S.goldT > 9) { S.gold++; S.goldT = -1; } } }
}
