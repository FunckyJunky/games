/* Ten Thousand Summers - a game for the FunKey S (SDL 1.2, 240x240) */
#include <SDL/SDL.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "gfx.h"
#include "audio.h"
#include "world.h"
#include "draw.h"
#include "scene.h"
#define APP "summers"
enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_X, B_Y, B_L, B_R, B_START, B_FN, B_MENU, NBTN };
static int btn[NBTN], pressed[NBTN], running = 1;
static int key_to_btn(SDLKey k)
{
    switch (k) {
    case SDLK_u: case SDLK_UP: return B_UP; case SDLK_d: case SDLK_DOWN: return B_DOWN; case SDLK_l: case SDLK_LEFT: return B_LEFT; case SDLK_r: case SDLK_RIGHT: return B_RIGHT;
    case SDLK_a: return B_A; case SDLK_b: case SDLK_SPACE: return B_B; case SDLK_x: return B_X; case SDLK_y: return B_Y; case SDLK_m: return B_L; case SDLK_n: return B_R;
    case SDLK_s: case SDLK_RETURN: return B_START; case SDLK_k: return B_FN; case SDLK_q: case SDLK_ESCAPE: return B_MENU; default: return -1; }
}
/* ---- state ---- */
enum { M_TITLE, M_PLAY, M_BOOK, M_PAUSE, M_END };
static int mode, page, bookc, menu_i, has_save, vol = 2, confirm;
static float walk, air, detent, spin, idle, run, fade, eraA, toastA, listenA, flash, endt, camwx, camwy, swimt, land_sq, mt; static int era = -1, erashow;
static uint8_t eraseen[NERA]; static char toastS[96], toastB[64]; static const char *dq[10]; static int dn, di; static float dc; static int after;
static int guide_on = 1; static float goalA; static const char *goal_last;
static const char *VN[NV] = { "THE SINGER", "THE MOONBIRD", "THE FIRST FIRE", "THE FOUNDER", "THE GIRL ON THE ROOF", "THE ONE WHO STAYED", "THE TWIN" };
static const char *VL[NV] = { "I was here.", "I looked up.", "I was warm once.", "I made something.", "I asked the sky a question.", "I stayed.", "I waited with you." };
static const float VX[NV] = { 1700, 1276, 2118, 2420, 2590, 3230, 662 }, VT0[NV] = { 40, 1300, 2830, 4190, 5800, 6500, 7180 }, VT1[NV] = { 740, 2250, 3270, 4440, 6160, 6610, 8300 };
static void toast(const char *a, const char *b) { snprintf(toastS, sizeof toastS, "%s", a); snprintf(toastB, sizeof toastB, "%s", b ? b : ""); toastA = 4.5f; }
static void say(int n, ...) { va_list v; int i; va_start(v, n); for (i = 0; i < n; i++) dq[i] = va_arg(v, const char *); va_end(v); dn = n; di = 0; dc = 0; G.vel = 0; }

/* ---- saving ---- */
static char sdir[400], spath[460];
static void save_state(void)
{
    char tmp[480]; FILE *f; int i, j; if (!G.intro || mode == M_TITLE || mode == M_END) return;
    mkdir(sdir, 0755); snprintf(tmp, sizeof tmp, "%s.new", spath); f = fopen(tmp, "w"); if (!f) return;
    fprintf(f, "v1 %f %f %f %d %d %d %f %d %f %f %d %d %d\n", G.x, G.y, G.T, G.voices, G.seen, G.item, G.itemT, G.treeset, G.treeX, G.treeT, G.done ? 1 : 0, G.asked, vol);
    for (i = 0; i < 52; i++) for (j = 0; j < 13; j++) fprintf(f, "%02x", G.vis[i][j]);
    fprintf(f, "\n"); for (i = 0; i < NERA; i++) fprintf(f, "%d", eraseen[i]); fprintf(f, "\ng %d %d\n", guide_on, G.track); fclose(f); remove(spath); rename(tmp, spath);
}
static int load_state(void)
{
    FILE *f = fopen(spath, "r"); int i, j; unsigned v; Game g; if (!f) return 0; memset(&g, 0, sizeof g);
    if (fscanf(f, "v1 %f %f %f %d %d %d %f %d %f %f %d %d %d", &g.x, &g.y, &g.T, &g.voices, &g.seen, &g.item, &g.itemT, &g.treeset, &g.treeX, &g.treeT, &g.done, &g.asked, &vol) != 13) { fclose(f); return 0; }
    for (i = 0; i < 52; i++) for (j = 0; j < 13; j++) { if (fscanf(f, "%2x", &v) != 1) v = 0; g.vis[i][j] = v; }
    for (i = 0; i < NERA; i++) { if (fscanf(f, "%1d", &j) != 1) j = 0; eraseen[i] = j; }
    if (fscanf(f, " g %d %d", &i, &j) == 2) { guide_on = i != 0; g.track = j; }
    fclose(f); g.x = clf(g.x, 24, WW - 24); g.T = clf(g.T, 0, 10400); g.y = clf(g.y, -100, 900); vol = vol < 0 ? 0 : vol > 3 ? 3 : vol; g.intro = 1; g.dir = 1; G = g; return 1;
}
static void new_game(void)
{
    int k = G.intro; (void)k; memset(&G, 0, sizeof G); memset(eraseen, 0, sizeof eraseen); G.x = 150; G.T = 10000; G.y = ground(G.x, G.T); G.dir = 1; G.ground = 1; G.intro = 1; G.treeX = -9999; era = -1; fade = 1; eraseen[9] = 0;
    say(6, "The year ten thousand. The sun is old and the valley is empty.", "You were left here to wait until somebody comes.", "Nobody came.", "But this valley was full of voices once. Seven of them. Find them in their own years, and bring them back to this hill.", "There is a wheel in your chest that turns the years. L turns them back, R turns them forward.", "The words at the bottom always say what to do next. Press Y when you want to know more.");
}
static void cam_snap(void) { camwx = G.x; camwy = G.y; }

/* ---- hot spots: what A does here ---- */
enum { H_NONE, H_SEED, H_PLANT, H_EMBER, H_STAR, H_BLOSSOM, H_V0, H_BELL = H_V0 + NV, H_FRAME, H_SOIL, H_PAINT, H_STONE, H_BONES, H_NEST };
static int near_(float x, float y, float rx, float ry) { return absf(G.x - x) < rx && absf(G.y - y) < ry; }
static int plantable(void) { return G.ground && G.plat == P_NONE && G.T >= 3640 && iceT(G.T) < .05f && ground(G.x, G.T) > sea(G.T) && !(G.x > 200 && G.x < 360) && !(G.x > 540 && G.x < 780) && !(G.x > 2380 && G.x < 3040) && G.x > 60 && G.x < WW - 60 && !(G.T > 8700 && G.T < 10050); }
static int hot(float *hx, float *hy)
{
    float T = G.T, gy; int v;
#define HOT(id, X, Y) do { *hx = X; *hy = Y; return id; } while (0)
    if (T > 9900 && T < 10010 && near_(280, 176, 34, 40) && !G.done) { if (G.voices == 127) HOT(H_BELL, 280, 206); if (!HAS(V_FOUNDER)) HOT(H_FRAME, 280, 206); }
    for (v = 0; v < NV; v++) if (T >= VT0[v] && T <= VT1[v] && !HAS(v)) {
        if (v == V_SINGER) { float wx = 1700 + sn(rt * .16f) * 130, al = minf(196 + sn(rt * .23f) * 22, sea(T) - 36); if (near_(wx, al - 10, 74, 58)) HOT(H_V0 + v, wx, al + 38); continue; }
        gy = v == V_BIRD ? 382 : v == V_FIRE ? 240 : v == V_GIRL ? 128 + tower_h(T) : ground(VX[v], T);
        if (near_(VX[v], gy, v == V_FIRE ? 46 : 26, 20)) HOT(H_V0 + v, VX[v] + (v == V_FIRE ? 0 : v == V_TWIN ? 0 : v == V_BIRD ? 4 : -4), gy + (v == V_BIRD ? 62 : 32)); }
    if (T > 950 && T < 2250 && G.item != IT_SEED && near_(1010, ground(1010, T), 20, 22)) HOT(H_SEED, 1010, ground(1010, T) + 46);
    if (T > 1960 && T < 2620 && G.item != IT_EMBER && near_(2970, ground(2970, T), 46, 40)) HOT(H_EMBER, 2970, ground(2970, T) + 40);
    if (T > 1241 && T < 1740 && G.item != IT_STAR && !HAS(V_FOUNDER) && near_(3290, ground(3290, T), 24, 22)) HOT(H_STAR, 3290, ground(3290, T) + 34);
    if (tree_blossom(T) && G.plat == P_TREE && G.item != IT_BLOSSOM) HOT(H_BLOSSOM, G.x, G.y + 38);
    if (G.item == IT_SEED && plantable()) HOT(H_PLANT, G.x, G.y + 36);
    if (HAS(V_FIRE) && T > 3300 && near_(2118, 240, 46, 12)) HOT(H_PAINT, 2136, 286);
    if (G.item != IT_SEED && tree_grow(T) <= 0 && T > 900 && iceT(T) < .1f && near_(1200, ground(1200, T), 22, 14) && ground(1200, T) > sea(T)) HOT(H_SOIL, 1200, ground(1200, T) + 32);
    if (HAS(V_FIRE) && T > 3900 && T < 9900 && near_(2478, ground(2478, T), 14, 14)) HOT(H_STONE, 2478, ground(2478, T) + 48);
    if (T > 900 && near_(1650, ground(1650, T), 30, 14) && iceT(T) < .2f && sea(T) < 100) HOT(H_BONES, 1622, ground(1650, T) + 44);
    return 0;
}
static void give_voice(int v) { char b[64]; G.voices |= 1 << v; G.item = v == V_FIRE || v == V_FOUNDER || v == V_STAY ? IT_NONE : G.item; snprintf(b, sizeof b, "\"%s\"", VL[v]); toast(b, VN[v]); toastA = 7; flash = .35f; ringme(v, .55f); sfx(NOTE[v] * 2, .2f, 2.5f, 2.01f, .3f); save_state(); }
static void act(int h)
{
    switch (h) {
    case H_SEED: G.item = IT_SEED; G.itemT = 0; sfx(880, .2f, .6f, 2, .2f); sfx(1320, .15f, .8f, 2, .2f); say(1, "A seed of the year-tree. Plant it after the ice, in soft soil. In two thousand summers it grows as high as a tower, and lifts whoever stands on it."); break;
    case H_PLANT: if (G.T < 3640) { toast("Not yet: the ice would kill it.", "plant it after the year 3,640"); sfx(200, .2f, .3f, 1.2f, .5f); break; } G.item = 0; G.treeset = 1; G.treeX = G.x; G.treeT = G.T; sfx(330, .25f, .7f, 1.5f, .2f); toast("Planted. Now hold R.", "stand on it while it grows"); toastA = 2.2f; break;
    case H_EMBER: G.item = IT_EMBER; G.itemT = 0; sfx(200, .3f, .5f, 1.2f, .8f); say(2, "A piece of the mountain's fire. It is warm like a small animal.", "It will not live long: five hundred years, no more."); break;
    case H_STAR: G.item = IT_STAR; G.itemT = 0; sfx(1760, .25f, 2.5f, 2.76f, .4f); say(1, "Star iron. When you tap it, it hums the same note as you."); break;
    case H_BLOSSOM: G.item = IT_BLOSSOM; G.itemT = 0; sfx(1174, .2f, 1.2f, 2, .2f); toast("A blossom. It keeps for nine hundred years.", ""); break;
    case H_FRAME: say(2, "A frame for a bell. The bell is not here. There never was one.", "The wind goes through it anyway, just to try."); break;
    case H_SOIL: say(2, "Good soft soil, right below the needle rock. Something tall could grow here.", "Not before the ice, though. The ice eats everything."); break;
    case H_PAINT: say(2, "Seven thousand hands have touched this wall.", "Five people, dancing. And something small and round. It has legs."); break;
    case H_STONE: say(1, "A standing stone. Someone has carved you into it, and got your legs wrong."); break;
    case H_BONES: say(2, "A song used to live in these.", "If you put your ear against a rib, it is still thinking about the last note."); break;
    case H_V0 + V_SINGER: say(3, "She is older than the land. She has been singing alone since the first rain.", "You ring, once. It is very small, down here.", "She stops. In all her years, nothing has ever answered."); after = 1 + V_SINGER; break;
    case H_V0 + V_BIRD: say(3, "The last moonbird sits on her last egg. The cold is coming; she can smell it.", "She does not fly away. She looks at the moon until it is finished.", "Then she looks at you, and moves over a little, so there is room."); after = 1 + V_BIRD; break;
    case H_V0 + V_FIRE: if (G.item == IT_EMBER) { say(4, "The ember goes from your hand to theirs. The whole cave turns to gold.", "Nobody speaks. They are listening to their own fingers.", "The smallest one laughs, puts her thumb in the ash,", "and draws something round on the wall. She gives it legs."); after = 1 + V_FIRE; } else { G.asked |= 1; say(3, "Five people in a hole in the ice. Their fire died three nights ago.", "They have never learned to make it. They only ever learned to keep it.", "The mountain in the east was burning, a few hundred years back."); } break;
    case H_V0 + V_FOUNDER: if (G.item == IT_STAR) { say(6, "He drops the star into the pot. It melts like butter, and sings while it does.", "He pours one great bell, as big as a house, for the hill in the west.", "There are two cupfuls left. He shrugs, and pours those too.", "Two little bells. He gives them legs, as a joke.", "He holds one to his ear and frowns. Then he looks at you.", "Then he looks at it. Then he looks at you."); after = 1 + V_FOUNDER; } else { G.asked |= 2; say(3, "'Every bell I pour is deaf,' says the founder. 'Hill iron. Good for pots.'", "'My grandmother had a song. A star fell at the east end of the valley, back when everything was green.'", "'Bring me THAT, and I will give your hill a voice.'"); } break;
    case H_V0 + V_GIRL: say(4, "She built the radio out of an oven. Every night she asks it the same thing:", "'Hello? Is anybody there?'", "You ring. She drops her sandwich off the roof.", "'I KNEW it,' she says."); after = 1 + V_GIRL; break;
    case H_V0 + V_STAY: if (G.item == IT_BLOSSOM) { say(4, "She holds it for a long time without saying anything.", "'They will come back,' she says. 'People always forget something.'", "'So somebody has to leave a light on.'", "Then she kneels down, very slowly, and puts the blossom in the ground."); after = 1 + V_STAY; } else { G.asked |= 4; say(3, "Everybody in the valley got a seat on the ship. She gave hers away.", "'I would have missed the trees,' she says. 'Then they cut down the trees. Typical.'", G.treeset ? "'They say one year-tree still flowers. My knees are too old. I would like to smell it once more.'" : "'If only someone had planted a year-tree, two thousand years ago. I would like to smell one once more.'"); } break;
    case H_V0 + V_TWIN: say(4, "Down here sits another one like you. Same metal. Same legs. Its spring ran out long ago.", "You find the key in its back and turn it. One. Two. Three.", "It looks at you for a whole minute.", "Then it rings, very badly, and you both fall over."); after = 1 + V_TWIN; break;
    case H_BELL: say(4, "Seven voices, and the great bell is still silent.", "You look inside. There is a hook, and nothing on it.", "So that is why he gave you a ring on your head.", "You were never waiting for someone to ring the bell."); after = 100; break;
    }
}
#include "guide.h"
/* ---- listening: Y explains the next step ---- */
static void listen(void)
{
    Goal g; ringme(G.x > 1700 ? 4 : 0, .4f); listenA = 9; if (G.done) { toast("The valley hums along.", ""); return; }
    g = goal(); say(1, g.help);
}
/* ---- one step of the world ---- */
static void step_time(float dt)
{
    float want = 0, T0 = G.T, T1, dT, x0, x1, y0, y1; int i;
    if (detent > 0) { detent -= dt; }
    if (!dn && detent <= 0) { if (btn[B_L]) want = -1; if (btn[B_R]) want += 1; }
    if (want) { if (G.vel * want < 0) G.vel = 0; G.best += dt; { float ac = 60 + G.best * 900; G.vel += want * ac * dt; } if (absf(G.vel) < 24) G.vel = want * 24; G.vel = clf(G.vel, -1500, 1500); } else { G.best = 0; G.vel *= 1 - minf(1, dt * 11); if (absf(G.vel) < 4) G.vel = 0; }
    still += ((absf(G.vel) < 110 ? 1.f : 0.f) - still) * minf(1, dt * 7);
    if (G.vel == 0) return;
    T1 = clf(T0 + G.vel * dt, 0, TMAX); if (T1 == 0 || T1 == TMAX) G.vel = 0;
    /* the wheel catches on moments that matter */
    for (i = 0; i < NV; i++) if (!HAS(i) && absf(G.x - VX[i]) < 230) { float c = VT0[i] + 25, z = VT1[i] - 25; if (T0 < c && T1 >= c) { T1 = c; goto catch_; } if (T0 > z && T1 <= z) { T1 = z; goto catch_; } }
    for (i = 0; i < NWON; i++) if (!(G.seen >> i & 1) && G.x > WON[i].x0 && G.x < WON[i].x1 && (WON[i].need < 0 || HAS(WON[i].need))) { float c = WON[i].t0 + minf(12, (WON[i].t1 - WON[i].t0) * .4f), z = WON[i].t1 - minf(12, (WON[i].t1 - WON[i].t0) * .4f); if (T0 < c && T1 >= c) { T1 = c; goto catch_; } if (T0 > z && T1 <= z) { T1 = z; goto catch_; } }
    goto free_;
catch_: G.vel = 0; G.best = 0; detent = .9f; sfx(700, .25f, .12f, 1.41f, .9f); sfx(1400, .12f, .5f, 2, .2f);
free_:
    dT = T1 - T0; G.T = T1; spin += dT * .012f;
    if (G.item) { G.itemT += absf(dT); if (G.item == IT_EMBER && G.itemT > 500) { G.item = 0; toast("The ember went out.", "too many years"); sfx(160, .3f, .5f, 1.1f, .6f); } if (G.item == IT_BLOSSOM && G.itemT > 900) { G.item = 0; toast("The blossom is dust.", "too many years"); sfx(240, .2f, .5f, 1.1f, .4f); } }
    if (G.plat && plat(G.plat, G.T, &x0, &x1, &y1) && G.x >= x0 - 2 && G.x <= x1 + 2) { G.y = y1; }
    else { G.plat = 0; if (G.ground) G.y = ground(G.x, G.T); else G.y = maxf(G.y, ground(G.x, G.T));
        for (i = P_NEEDLE; i <= P_BRIDGE; i++) if (plat(i, G.T, &x0, &x1, &y1) && G.x >= x0 && G.x <= x1) { if (!plat(i, T0, &x0, &x1, &y0)) y0 = ground(G.x, T0); if (y1 >= G.y - 1 && y0 <= G.y + 4 && y1 - y0 > 0 && (i == P_TOWER || i == P_TREE) && G.ground) { G.plat = i; G.y = y1; } } }
}
static void step_body(float dt)
{
    float S = sea(G.T), g, nx, ny, x0, x1, py, mv = 0, sp; int i, wet = G.y + 9 < S; static float stp;
    if (!dn) { if (btn[B_LEFT]) mv = -1; if (btn[B_RIGHT]) mv += 1; }
    if (mv) { G.dir = mv > 0 ? 1 : -1; run = minf(run + dt, 2); } else run = 0;
    sp = (62 + 40 * sst(.7f, 1.7f, run)) * (wet ? .8f : 1);
    if (mv) { float d = mv * sp * dt, gn; nx = clf(G.x + d, 24, WW - 24); gn = ground(nx, G.T); if (gn > G.y + 1.5f + 2.4f * absf(d)) { nx = G.x; run = 0; } G.x = nx; walk += dt * sp * .17f; stp += dt * sp; if (stp > 19 && G.ground) { stp = 0; sfx(1900 + 300 * rnd((int)(rt * 10), 4), .018f, .03f, 1.4f, .3f); } } else walk = 0;
    swimt -= dt;
    if (!dn && (pressed[B_B] || (wet && btn[B_B] && swimt < 0))) {
        if (btn[B_DOWN] && G.plat) { G.plat = 0; G.ground = 0; G.y -= 3; G.vy = -20; }
        else if (wet) { G.vy = 92; G.ground = 0; G.plat = 0; swimt = .42f; sfx(420, .06f, .12f, .7f, .8f); }
        else if (G.ground) { G.vy = 178; G.ground = 0; G.plat = 0; sfx(520, .09f, .16f, 1.5f, .3f); } }
    g = ground(G.x, G.T);
    if (G.ground) {
        if (G.plat) { if (plat(G.plat, G.T, &x0, &x1, &py) && G.x >= x0 - 2 && G.x <= x1 + 2) G.y = py; else { G.plat = 0; G.ground = 0; G.vy = 0; } }
        else if (plat(P_BRIDGE, G.T, &x0, &x1, &py) && G.x >= x0 && G.x <= x1 && G.y >= py - 9 && G.y <= py + 6) { G.plat = P_BRIDGE; G.y = py; }
        else if (G.y - g < 3 * sp * dt + 2) G.y = g; else { G.ground = 0; G.vy = 0; }
    } else {
        G.vy -= (wet ? 92 : 420) * dt; if (wet) G.vy *= 1 - 1.6f * dt; if (wet && G.vy < -60) G.vy = -60; if (G.vy < -340) G.vy = -340;
        ny = G.y + G.vy * dt;
        if (G.vy <= 0) for (i = P_NEEDLE; i <= P_BRIDGE; i++) if (plat(i, G.T, &x0, &x1, &py) && G.x >= x0 - 2 && G.x <= x1 + 2 && G.y >= py - .5f && ny <= py) { G.plat = i; ny = py; break; }
        if (G.plat || ny <= g) { if (ny < g) ny = g; if (G.vy < -120) { land_sq = 1; sfx(300, .10f, .1f, 1.3f, .5f); } G.ground = 1; G.vy = 0; }
        G.y = ny; }
    air += ((G.ground ? 0.f : 1.f) - air) * minf(1, dt * 14); land_sq *= 1 - minf(1, dt * 9);
}
static void camera(float dt)
{
    float tx = G.x + G.dir * 16, ty = G.y + (btn[B_UP] && !dn ? 60 : btn[B_DOWN] && !dn ? -50 : 0); camwx += (tx - camwx) * minf(1, dt * 3.2f); camwy += (ty - camwy) * minf(1, dt * (absf(G.vel) > 100 ? 9 : 4.5f));
    camx = clf(camwx - 120, 0, WW - W); camt = maxf(camwy, 40) + 152;
}
static void set_audio(void)
{
    float T = G.T, d; A.T = T; A.vel = mode == M_PLAY ? G.vel : 0; A.voices = mode == M_END || G.done ? 127 : G.voices; A.full = mode == M_END || G.done; A.bright = 1 - E.night * .6f; A.music = .8f * still + .2f; A.master = vol * .333f;
    A.wind = (T > 2400 && T < 3600 ? .35f : T > 8600 && T < 10040 ? .3f : .08f) + .1f * sst(300, 460, G.y); A.water = G.y < sea(T) ? .5f : T > 6540 && T < 6900 ? .5f : .05f; A.hum = T > 5300 && T < 6500 ? .7f : 0;
    d = 1e9f; if (HAS(V_FIRE) && T > 2800 && T < 3400) d = absf(G.x - 2118); if (T > 4170 && T < 4470) d = absf(G.x - 2430); if (T > 1950 && T < 2600) d = absf(G.x - 2970); A.fire = d < 260 ? 1 - d / 260 : 0;
}
static void mark(void) { int r = (int)(G.T / 200), c = (int)(G.x / 34), i, j; for (j = -1; j < 2; j++) for (i = -3; i < 4; i++) if (r + j >= 0 && r + j < 52 && c + i >= 0 && c + i < 100 && !(j && (i < -2 || i > 2))) G.vis[r + j][(c + i) >> 3] |= 1 << ((c + i) & 7); }
static void play(float dt)
{
    int h, i; float hx, hy;
    step_time(dt); step_body(dt); camera(dt); mark();
    if (absf(G.vel) > 1 || btn[B_LEFT] || btn[B_RIGHT]) idle = 0; else idle += dt;
    i = era_of(G.T); if (i != era) { if (era >= 0 || i != 9) { eraA = eraseen[i] ? 1.6f : 4; erashow = i; } era = i; if (absf(G.vel) < 500) eraseen[i] = 1; }
    if (still > .6f) for (i = 0; i < NWON; i++) if (!(G.seen >> i & 1) && G.T >= WON[i].t0 && G.T <= WON[i].t1 && G.x > WON[i].x0 && G.x < WON[i].x1 && (WON[i].need < 0 || HAS(WON[i].need)) && !dn) { G.seen |= 1 << i; toast(WON[i].n, "noted in your almanac"); sfx(1046, .12f, 1, 2, .2f); sfx(1568, .1f, 1.4f, 2, .2f); break; }
    if (dn) { dc += dt * 38; if (pressed[B_A] || pressed[B_B]) { if (dc < strlen(dq[di])) dc = 999; else { di++; dc = 0; sfx(990, .05f, .1f, 2, .2f); if (di >= dn) { dn = 0; pressed[B_A] = pressed[B_B] = 0; if (after == 100) { mode = M_END; endt = 0; } else if (after) give_voice(after - 1); after = 0; } } } }
    else { h = hot(&hx, &hy); if (h && pressed[B_A]) act(h); else if (pressed[B_A]) ringme((int)(G.T / 1430), .25f); if (pressed[B_Y]) listen(); if (pressed[B_X] && G.item) { G.item = 0; toast("Put down.", ""); }
        if (pressed[B_START]) { mode = M_BOOK; bookc = 0; page = 0; save_state(); } if (pressed[B_MENU]) { mode = M_PAUSE; menu_i = 0; confirm = 0; } }
}
/* ---- drawing on top ---- */
static void wrap(const char *s, int y, int chars, u32 c, float a)
{
    char ln[80]; int n = 0, x0 = 16, i, w = 0; const char *p = s; ln[0] = 0;
    while (*p) { char wd[40]; int k = 0, ww; while (*p == ' ') p++; while (*p && *p != ' ' && k < 38) wd[k++] = *p++; wd[k] = 0; ww = tw(0, wd, 0); if (w + ww + 5 > 210 && n) { text(0, x0, y, ln, c, a, 0); y += 16; n = 0; w = 0; } if (n) ln[n++] = ' '; for (i = 0; i < k && n < 78; i++) ln[n++] = wd[i]; ln[n] = 0; w = tw(0, ln, 0); chars -= k + 1; if (chars <= 0) { ln[n + chars > 0 ? n + chars : 0] = 0; break; } }
    text(0, x0, y, ln, c, a, 0);
}
static int lines(const char *s) { int w = 0, n = 1; char wd[40]; while (*s) { int k = 0, ww; while (*s == ' ') s++; while (*s && *s != ' ' && k < 38) wd[k++] = *s++; wd[k] = 0; ww = tw(0, wd, 0); if (w && w + ww + 5 > 210) { n++; w = 0; } w += ww + (w ? 5 : 0); } return n; }
static void dialog(const char *s, float ch)
{
    int n = lines(s), h = n * 16 + 12, y0 = 236 - h, y; for (y = y0; y < 236; y++) span(y, 7, 233, C(0x0c0a14), .80f); span(y0, 7, 233, C(0xffe0a0), .5f); wrap(s, y0 + 5, (int)ch, C(0xfff4e0), 1);
    if (ch > strlen(s) && sn(rt * 6) > -.3f) tri(222, y0 + h - 8, 228, y0 + h - 8, 225, y0 + h - 4, C(0xffe0a0), 1);
}
static void yearstr(char *b, float T) { int t = (int)T; if (t >= 10000 && !G.done) t = 10000; if (t >= 1000) sprintf(b, "%d,%03d", t / 1000, t % 1000); else sprintf(b, "%d", t); }
static float guideT = -1;
static void dial(void)
{
    char b[24]; float a = .45f + .55f * minf(1, maxf(absf(G.vel) / 60, guideT >= 0 ? 1 : 0)) , T = G.T; int i, x; if (idle > 6) a *= .4f;
    yearstr(b, T); textc(1, -1, b, C(0xfff4dc), a, 1);
    for (i = -7; i < 8; i++) { float t = (fli(T / 100) + i) * 100.f, sx = 120 + (t - T) * .11f, f = a * (1 - absf(sx - 120) / 80); if (f <= 0 || t < 0 || t > TMAX) continue; rect(sx, 25, 1, ((int)t % 500) ? 3 : 6, C(0xfff4dc), f * .8f); } tri(117, 34, 123, 34, 120, 30, C(0xffc860), a);
    if (guideT >= 0) { float d = guideT - T, sx = 120 + clf(d * .11f, -88, 88); disc(sx, 27, 2.4f + sn(rt * 6), C(0x90ffe0), .95f); if (absf(d) > 800) { x = d < 0 ? 24 : 216; tri(x, 22, x, 32, x + (d < 0 ? -7 : 7), 27, C(0x90ffe0), .95f); } }
}
static void hud(void)
{
    float hx, hy; int h, show = !G.done && (guide_on || listenA > 0), i; Goal g; Step st; memset(&st, 0, sizeof st); memset(&g, 0, sizeof g);
    guideT = -1; if (show) { g = goal(); step_of(&g, &st); if (st.wind) guideT = st.T; if (g.t != goal_last) { if (goal_last && mode == M_PLAY) sfx(784, .08f, .5f, 2, .15f); goal_last = g.t; goalA = 3; } }
    dial();
    if (!G.done) for (i = 0; i < NV; i++) { float vx = 8, vy = 48 + i * 9; if (HAS(ORDER[i])) { disc(vx, vy, 3.2f, C(0x2a1420), .8f); disc(vx, vy, 2.3f, C(0xffd060), 1); } else ring(vx, vy, 2.4f, 1, C(0xfff0d8), .5f); }
    if (eraA > 0) { float a = minf(1, eraA) * minf(1, 4.2f - minf(eraA, 4.2f) + .3f); const Era *e = &ERA[erashow]; if (!dn) { textc(1, 62, e->n, C(0xffffff), a, 2); textc(0, 90, e->s, C(0xffe8c0), a * .9f, 0); } }
    if (show && !dn) {
        if (st.dir) for (i = 0; i < 3; i++) { float q = rt * .9f + i / 3.f, X; q -= fli(q); X = SX(G.x) + st.dir * (18 + q * 44); tri(X, SY(G.y) - 17, X, SY(G.y) - 7, X + st.dir * 6, SY(G.y) - 12, C(0x90ffe0), .85f * (1 - q) * minf(1, q * 5)); }
        if (!st.wind && absf(SX(g.x) - 120) < 112 && !g.jump) { float bx = SX(g.x), by = SY(g.y > NOY ? g.y : ground(g.x, G.T)); for (i = 0; i < 2; i++) { float q = rt * .6f + i * .5f; q -= fli(q); ring(bx, by - 8, 5 + q * 20, 1.5f, C(0x90ffe0), .75f * (1 - q)); } }
        if (st.wind) { float cx = SX(G.x), cy = SY(G.y) - 12, a0 = rt * 2.4f * st.wind; for (i = 0; i < 9; i++) { float a = a0 - i * .16f * st.wind; disc(cx + cs(a) * 19, cy + sn(a) * 19, 2.1f - i * .18f, C(0x90ffe0), .85f - i * .09f); } } }
    if (dn) { dialog(dq[di], dc); return; }
    h = hot(&hx, &hy); if (h && still > .5f) adv_text(SX(hx), SY(hy) + sn(rt * 3) * 1.5f, "A");
    if (toastA > 0) { float a = minf(1, toastA); int l = lines(toastS), y = 208 - (l > 1) * 16 - (toastB[0] ? 0 : -6) - (show ? 36 : 0), i; for (i = -4; i < 26 + (l > 1) * 16 + (toastB[0] ? 4 : -8); i++) if (y + i >= 0) span(y + i, 0, 240, C(0x080610), .55f * a); if (l > 1) wrap(toastS, y, 999, C(0xfff4e0), a); else textc(0, y, toastS, C(0xfff4e0), a, 0); if (toastB[0]) textc(2, y + 14 + (l > 1) * 16, toastB, C(0xffd080), a * .9f, 0); if (!show) return; }
    if (show) { int y; for (y = 207; y < 240; y++) span(y, 0, 240, C(0x080610), .60f); textc(0, 205, g.t, mixc(C(0xfff4e0), C(0xffd060), minf(1, goalA)), 1, 0); textc(2, 222, st.s, C(0x90ffe0), 1, 0); }
    else if (idle > 6 && !G.done) textc(2, 222, "Y : what now?", C(0xffe8c0), .7f, 0);
}
static u32 bookmap[52][100]; static int bsel;
static void book(void)
{
    int i, j, y; if (!bookc) { bookc = 1; for (j = 0; j < 52; j++) { float t = j * 200 + 100; Key k = pal(t); for (i = 0; i < 100; i++) { float x = i * 34 + 17, g = ground(x, t), s = sea(t); bookmap[j][i] = g < s ? mixc(k.c[K_WA], k.c[K_WB], (s - g) / 160) : scl(k.c[K_TOP], .62f + minf(.6f, maxf(0, g - 60) / 330)); } } }
    for (i = 0; i < W * H; i++) fb[i] = C(0x120e1a);
    for (i = 0; i < 40; i++) px((int)(rnd(i, 1) * 240), (int)(rnd(i, 2) * 240), C(0xffffff), .2f);
    if (page == 0) {
        int rows = G.done ? 52 : 50, nv = 0; char b[48]; textc(1, 0, "ALMANAC", C(0xffe0a0), 1, 3);
        for (j = 0; j < rows; j++) for (i = 0; i < 100; i++) { int v = G.vis[j][i >> 3] >> (i & 7) & 1; rect(20 + i * 2, 32 + j * 3.4f, 2, 3.4f, v ? bookmap[j][i] : ((i + j) & 1 ? C(0x1c1626) : C(0x181222)), 1); }
#define MX(x) (20 + (x) / 17.f)
#define MY(t) (32 + (t) * .017f)
        for (i = 0; i < NWON; i++) if (G.seen >> i & 1) { float mx = WON[i].x1 - WON[i].x0 > 2500 ? 200 : MX((WON[i].x0 + WON[i].x1) / 2); disc(mx, MY((WON[i].t0 + WON[i].t1) / 2), 1.5f, C(0xffffff), .9f); }
        for (i = 0; i < NV; i++) if (HAS(i)) { nv++; disc(MX(VX[i]), MY((VT0[i] + VT1[i]) / 2), 4, C(0x2a1420), 1); disc(MX(VX[i]), MY((VT0[i] + VT1[i]) / 2), 2.9f, C(0xffd060), 1); }
        ring(MX(G.x), MY(G.T), 4 + sn(rt * 5), 1.4f, C(0xff6080), 1); disc(MX(G.x), MY(G.T), 1.4f, C(0xffffff), 1);
        text(2, 20, 209, "west", C(0xa090a8), 1, 0); text(2, 220 - tw(2, "east", 0), 209, "east", C(0xa090a8), 1, 0); for (i = 0, j = 0; i < NWON; i++) j += G.seen >> i & 1; snprintf(b, sizeof b, "%d/7 voices   %d/%d sights", nv, j, NWON); textc(2, 222, b, C(0xfff0d8), 1, 0); tri(228, 120, 228, 130, 234, 125, C(0xffe0a0), 1);
    } else if (page == 1) { int cur = tracked(); textc(1, -2, "VOICES", C(0xffe0a0), 1, 3); if (pressed[B_DOWN]) bsel = (bsel + 1) % NV; if (pressed[B_UP]) bsel = (bsel + NV - 1) % NV; if (pressed[B_A] && !HAS(ORDER[bsel])) { G.track = ORDER[bsel] + 1; cur = tracked(); sfx(784, .2f, .6f, 2, .2f); }
        for (i = 0, y = 32; i < NV; i++, y += 26) { int v = ORDER[i]; if (i == bsel) rect(4, y - 3, 232, 25, C(0x3a2c48), 1); if (HAS(v)) { text(0, 22, y - 4, VL[v], C(0xfff4e0), 1, 0); text(2, 22, y + 8, VN[v], C(0xc89860), 1, 0); disc(12, y + 8, 3, C(0xffd060), 1); } else { text(0, 22, y - 4, VQ[v], v == cur ? C(0x90ffe0) : C(0xb0a4b8), 1, 0); text(2, 22, y + 8, v == cur ? "looking for this one" : "not found yet", C(0x8a7c94), 1, 0); ring(12, y + 8, 3, 1, v == cur ? C(0x90ffe0) : C(0x807088), 1); } }
        textc(2, 220, "up/down + A : look for this one next", C(0xffe0a0), .9f, 0);
    } else { int n = 0; textc(1, 2, "SIGHTS", C(0xffe0a0), 1, 3); for (i = (page - 2) * 10; i < (page - 1) * 10; i++, n++) { y = 36 + n * 19; if (G.seen >> i & 1) { disc(14, y + 8, 2, C(0xffffff), 1); text(0, 24, y - 1, WON[i].n, C(0xfff4e0), 1, 0); } else { ring(14, y + 8, 2, 1, C(0x605468), 1); for (j = 0; j < 7; j++) disc(27 + j * 7, y + 8, .9f, C(0x605468), 1); } } }
    if (pressed[B_RIGHT] || pressed[B_R]) page = (page + 1) & 3; if (pressed[B_LEFT] || pressed[B_L]) page = (page + 3) & 3;
    if (pressed[B_START] || pressed[B_B] || pressed[B_MENU]) { mode = M_PLAY; pressed[B_B] = 0; }
}
/* ---- the last chapter ---- */
static void ending(float dt)
{
    static const int ORD[7] = { V_TWIN, V_STAY, V_GIRL, V_FOUNDER, V_FIRE, V_BIRD, V_SINGER }; static int last; float t = endt, y; int i, k; const char *cap_ = 0; endt += dt; still = 1; G.vel = 0;
    if (t < 7) { float up = sst(1, 4, t); last = -1; G.T = 10000; G.x += (280 - G.x) * minf(1, dt * 3); camx = 160; camt = maxf(ground(280, 10000), 40) + 152 + 22 * sst(0, 3, t); scene(G.T); y = mixf(SY(176), SY(212), up); if (t < 4.2f) keeper(SX(G.x), y, 1, 0, up, rt * 4 * up, 0, 0, 0); bellframe(G.T); if (t < 1.2f) keeper(SX(G.x), y, 1, 0, up, 0, 0, 0, 0);
        if (t >= 4.4f && t - dt < 4.4f) { flash = 1; for (i = 0; i < 4; i++) sfx(146.83f * (1 + i) * (i == 2 ? .99f : 1), .5f, 7, 1.41f + i * .6f, .5f); } if (t > 4.4f) for (i = 0; i < 4; i++) ring(SX(280), SY(230), (t - 4.4f) * 150 - i * 34, 5, C(0xffe8b0), .8f * (1 - (t - 4.4f) / 2.6f)); if (t > 4.4f) glow(SX(280), SY(230), 200, C(0xffd080), 2 * (1 - (t - 4.4f) / 2.6f)); light_apply(flash); if (t > 4.8f) textc(1, 40, "Come home.", C(0xffffff), minf(1, t - 4.8f), 1); return; }
    if (t < 7 + 7 * 3.1f) { float q = t - 7, f; k = (int)(q / 3.1f); f = q - k * 3.1f; i = ORD[k]; if (last != k) { last = k; ringme(i, .55f); sfx(NOTE[i] / 2, .3f, 4, 3.5f, .4f); } G.T = (VT0[i] + VT1[i]) / 2; if (i == V_STAY) G.T = 6560; camx = clf((i == V_SINGER ? 1700 + sn(rt * .16f) * 130 : VX[i]) - 120 + (f - 1.5f) * 5, 0, WW - W); y = i == V_BIRD ? 382 : i == V_FIRE ? 240 : i == V_GIRL ? 128 + tower_h(G.T) : i == V_SINGER ? 170 : ground(VX[i], G.T); camt = y + 148; G.x = -500; scene(G.T); weather(G.T); water(G.T, 1); ring(120, 100, f * 130, 7, C(0xffe8b0), .7f * (1 - f / 3.1f)); glow(120, 100, 60 + f * 60, C(0xffe0a0), .3f * (1 - f / 3.1f)); light_apply(maxf(0, .5f - f * 1.6f)); textc(0, 200, VL[i], C(0xfff4e0), minf(1, f * 2) * minf(1, (3.1f - f) * 3), 0); return; }
    t -= 7 + 7 * 3.1f; G.done = 2; G.x = 280;
    { float s = sst(5, 15, t), land_; G.T = 10000 + 400 * sst(9, 24, t) * .55f; camx = 150; camt = 176 + 160 - 6; scene(G.T);
        for (i = 0; i < 34; i++) { float d = rnd(i, 901) * 5, a = cl01((t - 4 - d) * .5f), q = sst(5 + d, 17 + d * .8f, t), tx = rnd(i, 902) * 260 - 10, dep = rnd(i, 903), y0 = 14 + rnd(i, 904) * 90, y1 = 118 + dep * 30, sz = (1.f + 5 * q) * (.4f + dep * .8f); y = mixf(y0, y1, q); if (a <= 0) continue; if (i == 0) a = cl01((t - 2.4f)); { u32 c = i % 3 ? C(0xfff0c0) : C(0xa0f0ff); if (q > .1f) { ell(tx, y, sz * 2.2f, sz * .8f, lit(C(0xe0e8f0)), a); half(tx, y, sz * 1.1f, sz * 1.1f, c, a); } disc(tx, y + sz * .5f, minf(2, sz * .4f + .5f), c, a); glow(tx, y, 10 + sz * 4, c, a * .5f * (1 - q * .82f)); } }
        land_ = cl01((t - 19) / 5); if (t > 18) { static const u32 RC[6] = { 0xc84840, 0x3878a8, 0xe0a030, 0x508850, 0x884890, 0xd8d0c0 }; for (i = 0; i < 9; i++) { float hx = i < 5 ? 100 + i * 19 + land_ * 58 : 505 - (i - 5) * 21 - land_ * 118; man(SX(hx), SY(ground(hx, G.T)) + 1, i == 4 ? .62f : 1, i < 5 ? 1 : -1, land_ < 1 ? rt * 8 + i : 0, lit(C(RC[i % 6])), lit(C(i & 1 ? 0xe8b890 : 0x8a5a40)), 1, i & 1 ? 3 : 1); } }
        { float dn_ = sst(15, 18, t); y = mixf(SY(212), SY(ground(280, G.T)), dn_); if (t > 14.5f) keeper(SX(280), y, -1, 0, 0, t > 27 ? rt * 3 : 0, 0, t > 27 ? 0 : 1, 0); if (t < 18) bellframe(G.T); }
        if (HAS(V_TWIN)) { patina = 1; keeper(SX(236), SY(ground(236, G.T)) + 1, 1, 0, 0, rt, 0, 0, 0); patina = 0; }
        A.wind = .1f; weather(G.T); (void)s; light_apply(maxf(0, .5f - t));
        if (t < 3.4f) cap_ = "For a while, nothing."; else if (t < 8) cap_ = "Then one star moves."; else if (t > 24.5f && t < 28.5f) cap_ = "'Look,' says a child. 'It has legs.'";
        if (cap_) textc(0, 206, cap_, C(0xfff4e0), 1, 0);
        if (t > 30) { float a = minf(1, (t - 30) * .5f); textc(1, 34, "TEN THOUSAND", C(0xffffff), a, 2); textc(1, 60, "SUMMERS", C(0xffffff), a, 4); if (t > 33) textc(0, 92, "and one more", C(0xffe0a0), minf(1, (t - 33) * .7f), 0); }
        if (t > 37) { G.done = 1; G.y = ground(280, G.T); G.ground = 1; G.plat = 0; G.item = 0; mode = M_PLAY; era = -1; cam_snap(); toast("The wheel turns further now.", "stay as long as you like"); toastA = 8; save_state(); } }
}
static void title(float dt)
{
    static float tt; tt += dt; G.vel = 0; still = 1; if (!has_save) G.T = 10000;
    { Game keep = G; camwx = 2300 + sn(tt * .03f) * 500; camx = clf(camwx - 120, 0, WW - W); camt = 330; G.vel = 0; scene(G.T); weather(G.T); foreground(G.T); water(G.T, 1); G = keep; } light_apply(0);
    { int y; for (y = 34; y < 116; y++) span(y, 0, 240, C(0x080610), .34f * sn((y - 34) / 82.f * 3.14f)); } textc(1, 44, "TEN THOUSAND", C(0xfff4dc), 1, 2); textc(1, 72, "SUMMERS", C(0xffd890), 1, 6);
    if (has_save) { textc(0, 172, "A  continue", C(0xfff4e0), .95f, 0); textc(0, 190, "X  start again", C(0xfff4e0), .7f, 0); } else if (sn(rt * 3) > -.6f) textc(0, 180, "press A", C(0xfff4e0), .95f, 1);
    if (pressed[B_A] || pressed[B_START]) { sfx(587, .3f, 2.5f, 3.5f, .3f); still = 1; if (has_save && load_state()) { mode = M_PLAY; G.ground = 0; G.vy = 0; } else { mode = M_PLAY; new_game(); } cam_snap(); camera(0); fade = 1; }
    else if (pressed[B_X] && has_save) { mode = M_PLAY; new_game(); cam_snap(); fade = 1; }
    if (pressed[B_MENU]) running = 0;
}
static void pause_(void)
{
    static const char *I[5] = { "continue", "sound", "start again", "quit", "" }; int i; char b[40]; for (i = 0; i < H; i++) span(i, 0, 240, C(0x0a0812), .62f); textc(1, 40, "STILL", C(0xffe0a0), 1, 4);
    for (i = 0; i < 5; i++) { snprintf(b, sizeof b, i == 4 ? "< guide %s >" : "sure? press A again", guide_on ? "on" : "off"); if (i == 1) snprintf(b, sizeof b, "< sound %s >", vol == 0 ? "off" : vol == 1 ? "soft" : vol == 2 ? "normal" : "loud"); else if (i < 4 && !(i == 2 && confirm)) snprintf(b, sizeof b, "%s", I[i]); textc(0, 82 + i * 22, b, i == menu_i ? C(0xffffff) : C(0x9a8ca0), 1, 0); if (i == menu_i) disc(120 - tw(0, b, 0) / 2 - 10, 91 + i * 22, 2.4f, C(0xffc860), 1); }
    textc(2, 206, "L R years   B jump   A touch   Y what now?", C(0xa898a8), 1, 0); textc(2, 220, "up/down look   down+B drop", C(0xa898a8), 1, 0);
    if (pressed[B_DOWN]) { menu_i = (menu_i + 1) % 5; confirm = 0; } if (pressed[B_UP]) { menu_i = (menu_i + 4) % 5; confirm = 0; }
    if (menu_i == 1) { if (pressed[B_RIGHT] || pressed[B_A]) vol = (vol + 1) & 3; if (pressed[B_LEFT]) vol = (vol + 3) & 3; if (pressed[B_RIGHT] || pressed[B_LEFT] || pressed[B_A]) { A.master = vol * .333f; ringme(2, .3f); } }
    else if (menu_i == 4) { if (pressed[B_LEFT] || pressed[B_RIGHT] || pressed[B_A]) guide_on = !guide_on; }
    else if (pressed[B_A]) { if (menu_i == 0) mode = M_PLAY; if (menu_i == 2) { if (confirm) { mode = M_PLAY; new_game(); cam_snap(); } else confirm = 1; } if (menu_i == 3) { save_state(); running = 0; } }
    if (pressed[B_B] || pressed[B_MENU] || pressed[B_START]) mode = M_PLAY; pressed[B_A] = pressed[B_B] = 0;
}
static void render_play(void)
{
    int bad; scene(G.T); bad = absf(G.vel) > 40; keeper(SX(G.x), SY(G.y) + 1, G.dir, btn[B_LEFT] || btn[B_RIGHT] ? walk : 0, air, spin, G.item, 0, land_sq);
    if (bad) { float k = minf(1, absf(G.vel) / 700); int i; ring(SX(G.x), SY(G.y) - 11, 19, 2, C(0xffe0a0), .5f * k); for (i = 0; i < 12; i++) { float a = spin * .5f + i * .5236f; cap(SX(G.x) + cs(a) * 21, SY(G.y) - 11 + sn(a) * 21, .6f, SX(G.x) + cs(a) * 25, SY(G.y) - 11 + sn(a) * 25, .6f, C(0xffe0a0), .7f * k); } glow(SX(G.x), SY(G.y) - 11, 56, C(0xffd890), k * .35f); }
    water(G.T, 1); weather(G.T); foreground(G.T); light_apply(flash); hud();
}
static uint16_t out[W * H]; static SDL_Surface *screen; static int scale = 1;
static void present(void)
{
    int y, x; if (SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
    for (y = 0; y < H * scale; y++) { uint16_t *r = (uint16_t *)((uint8_t *)screen->pixels + y * screen->pitch); const uint16_t *s = out + (y / scale) * W; if (scale == 1) memcpy(r, s, W * 2); else for (x = 0; x < W * scale; x++) r[x] = s[x / scale]; }
    if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen);
    SDL_Flip(screen);
}
static void frame(float dt)
{
    rt += dt; toastA -= mode == M_PLAY ? dt : 0; eraA -= dt; listenA -= dt; goalA = maxf(0, goalA - dt); flash = maxf(0, flash - dt * 1.4f); fade = maxf(0, fade - dt * .8f); mt += dt;
    if (mode == M_TITLE) title(dt); else if (mode == M_PLAY) { play(dt); if (mode != M_END) render_play(); else ending(0); } else if (mode == M_BOOK) book(); else if (mode == M_PAUSE) { scene(G.T); water(G.T, 1); light_apply(0); pause_(); } else ending(dt);
    if (fade > 0) { int i, a = (int)(fade * 256); for (i = 0; i < W * H; i++) fb[i] = mix(fb[i], C(0), a); }
    set_audio(); if (mode == M_TITLE) A.master = vol * .333f; to565(out);
}
#ifdef TEST
#include "test.h"
#endif
static volatile sig_atomic_t lid; static char **g_argv; static void on_usr1(int s) { (void)s; lid = 1; }
static void quit_for_lid(void)
{
#ifdef FUNKEY
    if (system("powerdown handle")) { }
#endif
    save_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if (mode != M_TITLE && mode != M_END && (f = fopen(p, "w"))) fclose(f); } SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
    execlp("instant_play", "instant_play", "save", g_argv[0], (char *)NULL); execlp("powerdown", "powerdown", "now", (char *)NULL);
#endif
    exit(0);
}
int main(int argc, char **argv)
{
    uint32_t last; g_argv = argv; (void)argc;
#ifdef FUNKEY
    { char c[64]; snprintf(c, sizeof c, "pid record %d", (int)getpid()); if (system(c)) { } } snprintf(sdir, sizeof sdir, "/mnt/FunKey/.%s", APP);
    if (getenv("TS_DIR")) snprintf(sdir, sizeof sdir, "%s", getenv("TS_DIR"));
#else
    scale = getenv("SDL_VIDEODRIVER") ? 1 : 3; snprintf(sdir, sizeof sdir, "%s", getenv("TS_DIR") ? getenv("TS_DIR") : ".summers");
#endif
    snprintf(spath, sizeof spath, "%s/save.txt", sdir); signal(SIGUSR1, on_usr1);
    sin_init(); noise_init(); vig_init(); sprites_init(); world_init(); G.treeX = -9999; G.T = 10000; E = pal(10000);
#ifdef TEST
    return test_main(argc, argv);
#endif
    has_save = load_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if ((f = fopen(p, "r"))) { fclose(f); remove(p); if (has_save) { mode = M_PLAY; cam_snap(); fade = 1; } } } G.vel = 0;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
#ifdef FUNKEY
    screen = SDL_SetVideoMode(240, 240, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
#else
    screen = SDL_SetVideoMode(240 * scale, 240 * scale, 16, SDL_SWSURFACE); SDL_WM_SetCaption("Ten Thousand Summers", NULL);
#endif
    if (!screen) return 1;
    SDL_ShowCursor(SDL_DISABLE); { SDL_AudioSpec w; memset(&w, 0, sizeof w); w.freq = SR; w.format = AUDIO_S16SYS; w.channels = 1; w.samples = 512; w.callback = audio_cb; if (SDL_OpenAudio(&w, NULL) == 0) SDL_PauseAudio(0); }
    last = SDL_GetTicks();
    { int maxf_ = getenv("TS_FRAMES") ? atoi(getenv("TS_FRAMES")) : 0, n = 0;
    while (running) {
        uint32_t now = SDL_GetTicks(); float dt = (now - last) * .001f; SDL_Event e; last = now; if (dt > .08f) dt = .08f; if (dt < .001f) dt = .001f; memset(pressed, 0, sizeof pressed);
        while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) running = 0; else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) { int b = key_to_btn(e.key.keysym.sym); if (b >= 0) { if (e.type == SDL_KEYDOWN && !btn[b]) pressed[b] = 1; btn[b] = e.type == SDL_KEYDOWN; } } }
        if (lid) quit_for_lid();
        frame(dt); present(); if (maxf_ && ++n >= maxf_) running = 0;
        { uint32_t sp_ = SDL_GetTicks() - now; if (sp_ < 30) SDL_Delay(30 - sp_); } } }
    save_state(); SDL_CloseAudio(); SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
#endif
    return 0;
}
