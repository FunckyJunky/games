/* guide.h - always knows the next step: where, when, and what to press.  Drawn at the bottom of the screen; Y explains it. */
typedef struct { float x, rx, y, T0, T1; int ride, jump; const char *t, *help, *here; } Goal;
static const int ORDER[NV] = { V_SINGER, V_FIRE, V_FOUNDER, V_GIRL, V_BIRD, V_STAY, V_TWIN };
static const char *VQ[NV] = { "Someone sings in the deep sea", "Someone nests on the needle rock", "Someone is cold in a cave", "Someone pours bells in the village", "Someone listens on the tower roof", "Someone did not leave", "Someone sits under the water" };
static int tracked(void)
{
    int i; if (G.voices == 127) return NV; if (G.track > 0 && G.track <= NV && !HAS(G.track - 1)) return G.track - 1;
    for (i = 0; i < NV; i++) if (!HAS(ORDER[i])) return ORDER[i];
    return NV;
}
#define NOY -999.f
static Goal mk(float x, float rx, float y, float a, float b, const char *t, const char *here, const char *help) { Goal g; g.x = x; g.rx = rx; g.y = y; g.T0 = a; g.T1 = b; g.ride = g.jump = 0; g.t = t; g.here = here; g.help = help; return g; }
static Goal ride_tree(const char *t, const char *help)      /* get on the year-tree and grow with it */
{
    Goal g = mk(G.treeX, 6, NOY, G.treeT - 70, G.treeT + 12, t, "", help);
    if (G.plat == P_TREE || (near_(G.treeX, ground(G.treeX, G.T), 6.5f, 14) && G.T >= g.T0 && G.T <= g.T1)) g.ride = 1;
    return g;
}
static Goal goal(void)
{
    int v = tracked(), good = G.treeset && G.treeT >= 3640 && G.treeT < 6700, byrock = good && G.treeX > 1150 && G.treeX < 1385; Goal g; float T = G.T;
    if (v == NV) return mk(280, 26, NOY, 9910, 10000, "Bring all seven voices to the bell", "press A", "You have all seven voices. Take them to the bell on the hill in the west, in the year 10,000.");
    if (v == V_SINGER) return mk(1700 + sn(rt * .16f) * 130, 50, minf(196 + sn(rt * .23f) * 22, sea(T) - 36) - 40, 60, 700, "Meet the singer in the deep sea", "press A", "Turn the wheel back to the deep, around the year 400. Walk along the sea floor to the great singing animal. Hold B to swim up to her, then press A.");
    if (v == V_FIRE) {
        if (G.item == IT_EMBER) return mk(2118, 40, 240, 2840, 3260, "Bring the ember to the cave", "press A", "Carry the ember west to the cave, in the ice, around the year 2,850. Do not turn the wheel more than you need: the ember lives 500 years.");
        if (G.asked & 1) return mk(2970, 40, NOY, 2360, 2600, "Get fire from the burning mountain", "press A", "They need fire. Go east to the top of the mountain in the year 2,500, while it burns, and take an ember with A.");
        return mk(2118, 40, 240, 2840, 3260, "Visit the cave in the ice", "press A", "Go to the ice, around the year 3,000. The ice is so thick that it lifts you up to a cave in the big rock. Jump in and press A."); }
    if (v == V_FOUNDER) {
        if (G.item == IT_STAR) return mk(2420, 20, NOY, 4200, 4430, "Bring the star to the founder", "press A", "Bring the star iron back to the bell founder in the village, around the year 4,300.");
        if (G.asked & 2) return mk(3290, 20, NOY, 1250, 1720, "Find the fallen star in the east", "press A", "The founder needs a fallen star. It fell at the far east end of the valley. Go there around the year 1,500, when everything is green, and take it with A.");
        return mk(2420, 20, NOY, 4200, 4430, "Visit the bell founder", "press A", "Go to the village around the year 4,300. The bell founder works at the big oven. Press A next to him."); }
    if (v == V_GIRL) {
        if (G.plat == P_TOWER) { g = mk(2590, 22, NOY, 5810, 6150, "Meet the girl on the tower roof", "press A", "Stay on the tower and hold R. It carries you up while it is being built. Someone is on the roof around the year 5,900."); if (T < 5800) g.ride = 1; return g; }
        g = mk(2600, 30, NOY, 4600, 4698, "Ride the tower while it is built", "", "There is no stair. Stand where the tower will be, just before the year 4,700. Then hold R and let the builders lift you, all the way to the roof.");
        if (absf(G.x - 2600) < 32 && T >= 4600 && T <= 4700 && G.ground) g.ride = 1;
        return g; }
    if (v == V_BIRD) {
        if (G.plat == P_NEEDLE) return mk(1276, 24, NOY, 1320, 2230, "Meet the bird before the ice", "press A", "You are on the needle rock. Now turn the wheel back to the year 1,800, before the ice. The bird is here.");
        if (byrock) { if ((G.plat == P_TREE && G.y > 368) || (!G.ground && G.y > 325 && absf(G.x - 1268) < 130)) { g = mk(1268, 1, NOY, 0, 10400, "Jump across to the needle rock", "", "The tree is as high as the rock now. Walk to the edge and jump over with B."); g.jump = 1; return g; } return ride_tree("Ride the year-tree up", "Stand on your little tree when it is just planted, then hold R. It grows, and lifts you as high as the needle rock."); }
        if (G.item == IT_SEED) return mk(1205, 18, NOY, 3660, 5200, "Plant the seed by the needle rock", "press A", "Plant the seed in the soft soil just west of the tall needle rock. Do it after the ice, around the year 3,700, or the ice will kill it.");
        return mk(1010, 18, NOY, 960, 2240, "Pick a seed of the year-tree", "press A", "The needle rock is too high to climb, but a tree could lift you. Its seeds hang from the glowing fern in the west, around the year 1,500."); }
    if (v == V_STAY) {
        if (G.item == IT_BLOSSOM) return mk(3230, 20, NOY, 6505, 6605, "Bring her the blossom", "press A", "Bring the blossom to the woman on the bench, far in the east, around the year 6,550. It keeps for 900 years.");
        if (!(G.asked & 4)) return mk(3230, 20, NOY, 6505, 6605, "Visit the one who stayed", "press A", "When the ship has left, around the year 6,550, somebody is still sitting on a bench at the far east end.");
        if (good) { float a = maxf(G.treeT + 1910, 5720); if (G.plat == P_TREE && T >= a && T < 7300) return mk(G.x, 60, NOY, a, 7300, "Pick a blossom", "press A", "You are in the top of the year-tree and it is in flower. Press A."); if (G.plat == P_TREE && T >= 7300) return mk(G.x, 60, NOY, a, 7300, "Pick a blossom", "press A", "Too late in time: turn back until about the year 6,500, then pick a blossom with A."); return ride_tree("Ride the year-tree to its flowers", "She wants a blossom. Stand on your little tree when it is just planted, then hold R. When it is old it flowers, and you are in its top."); }
        if (G.item == IT_SEED) return mk(1205, 18, NOY, 3660, 4500, "Plant the seed after the ice", "press A", "Plant the seed in the soft soil in the west, after the ice, around the year 3,700. The tree needs two thousand years to flower.");
        return mk(1010, 18, NOY, 960, 2240, "Pick a seed of the year-tree", "press A", "She wants a blossom of the year-tree, so somebody has to plant one. The seeds hang from the glowing fern in the west, around the year 1,500."); }
    return mk(662, 20, NOY, 7200, 8290, "Dive to the bottom of the gorge", "press A", "In the quiet years, around 7,600, the gorge in the west is full of water. Walk in and sink to the bottom. Someone is sitting there.");
}
/* the gorge can only be crossed before it is cut, on the ice, or by the bridge */
static int gorge_in_way(const Goal *g) { float in = absf(G.x - 660) < 128; if (absf(g->x - 660) < 60) return 0; return in || (G.x < 660) != (g->x < 660); }
static int gorge_ok(float T) { int deep = absf(G.x - 660) < 122 && G.y < 96 && G.plat != P_BRIDGE; return T < 2100 || (T > 2760 && T < 3300) || (T > 4422 && T < 6615 && !deep); }
typedef struct { int dir, wind; float T; char s[64]; } Step;     /* dir: walk -1/1, wind: turn -1/1 */
static void num(char *b, float v) { int t = (int)(v + .5f); if (t >= 1000) sprintf(b, "%d,%03d", t / 1000, t % 1000); else sprintf(b, "%d", t); }
static void step_of(const Goal *g, Step *s)
{
    float dx = g->x - G.x, T = G.T, m; char n[16]; s->dir = s->wind = 0; s->T = T;
    if (g->ride) { s->wind = 1; s->T = g->T0 > T ? g->T0 : T + 500; strcpy(s->s, "stand still and hold R"); return; }
    if (g->jump) { s->dir = dx > 0 ? 1 : -1; sprintf(s->s, "walk %s and jump with B", dx > 0 ? "east >" : "< west"); return; }
    m = (g->T0 + g->T1) * .5f;
    if (gorge_in_way(g) && absf(dx) > g->rx && (gorge_ok(T) || !gorge_ok(m))) {
        if (!gorge_ok(T)) { s->T = T > 2700 && T < 3500 ? 3000 : T > 3300 && T < 4500 && absf(G.x - 660) > 122 ? 4500 : T > 6500 && absf(G.x - 660) > 122 ? 6500 : T < 2760 ? 2000 : 3200; if (T > 4500 && T < 6500) s->T = 3200; s->wind = s->T > T ? 1 : -1; num(n, s->T); sprintf(s->s, "to cross the gorge: hold %c to %s", s->wind > 0 ? 'R' : 'L', n); return; }
        s->dir = dx > 0 ? 1 : -1; sprintf(s->s, "walk %s", dx > 0 ? "east >" : "< west"); return; }
    if (T < g->T0 || T > g->T1) { m = T < g->T0 ? g->T0 + minf(40, (g->T1 - g->T0) * .3f) : g->T1 - minf(40, (g->T1 - g->T0) * .3f); s->T = m; s->wind = m > T ? 1 : -1; num(n, m); sprintf(s->s, "hold %c to the year %s", s->wind > 0 ? 'R' : 'L', n); return; }
    if (absf(dx) > g->rx) { s->dir = dx > 0 ? 1 : -1; sprintf(s->s, "walk %s", dx > 0 ? "east >" : "< west"); return; }
    if (g->y > NOY && G.y < g->y - 8) { s->dir = 0; strcpy(s->s, G.y + 9 < sea(T) ? "above you: hold B to swim up" : "above you: jump with B"); return; }
    sprintf(s->s, "here! %s", g->here);
}
