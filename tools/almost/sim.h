/* sim.h - one second, cut into ticks.  A small, exact rule machine on a grid: what rolls, falls, slides, bumps.
 * The same function plays the scene, checks the answer and lets the solver (tools in test.h) prove that a case can be solved. */
#define BW 11
#define BH 10
#define MAXE 18
#define MAXT 72
enum { E_NONE, I_CRATE, I_BED, I_TRAMP, I_FAN, I_WEDGE, I_RAMP, I_SAUS, I_SOAP, I_PLANK, I_LAST, E_MAN, E_BALL, E_CART, E_DOG, E_FALL, E_FRAG };
enum { F_FIX = 1, F_PREC = 2, F_WALK = 4, F_BLIND = 8, F_SOFT = 16, F_SAFE = 32, F_TOY = 64 };   /* bolted down | must not break | walks | does not look where he goes | soft inside | may be hit */
enum { S_LIVE, S_REST, S_OUT, S_AIR, S_SPLASH, S_BROKE, S_HIT, S_BUMP };
enum { V_HIT, V_BREAK, V_WET, V_BUMP, V_SMASH, V_SOFT, V_BOUNCE, V_KNOCK, V_TURN, V_JUMP, V_EAT, V_SLIP, V_SPLASH, V_CATCH, V_CRASH, V_HOLE };
static const int DX[4] = { 1, 0, -1, 0 }, DY[4] = { 0, 1, 0, -1 };
typedef struct { int8_t t, x, y, z, d, p, var; uint8_t f; const char *say, *who; } Ent;       /* z: metres up; p: ticks for one tile */
typedef struct { int8_t t, k, a, b, x, y, bad; } Ev;
typedef struct { int8_t x, y, d, st, slide, hop, hopn, cool; float z; } Mv;
typedef struct { int nt, nev, bad, bump, ok; Ev ev[40]; float px[MAXT + 1][MAXE], py[MAXT + 1][MAXE], pz[MAXT + 1][MAXE]; int8_t pd[MAXT + 1][MAXE], ps[MAXT + 1][MAXE]; } Rec;
typedef struct { int w, h, n, need; char m[BH][BW + 1]; Ent e[MAXE]; } Board;       /* need: 0 nobody gets hurt, 1 the two must bump */
static inline int inb(const Board *b, int x, int y) { return x >= 0 && y >= 0 && x < b->w && y < b->h; }
static inline int hgt(const Board *b, int x, int y) { char c = b->m[y][x]; return c >= '2' && c <= '9' ? c - '0' : c == 'T' || c == 'L' ? 2 : c == 'K' ? 1 : c == '=' ? 1 : 0; }
static inline int solidc(const Board *b, int x, int y) { char c = b->m[y][x]; return (c >= '2' && c <= '9') || c == 'T' || c == 'L' || c == 'K'; }
static inline int liquid(const Board *b, int x, int y) { char c = b->m[y][x]; return c == '~' || c == 'O'; }
static inline int is_item(int t) { return t > 0 && t < I_LAST; }
static inline int has_dir(int t) { return t == I_TRAMP || t == I_FAN || t == I_WEDGE || t == I_RAMP; }
static int item_at(const Board *b, int x, int y) { int i; for (i = 0; i < b->n; i++) if (is_item(b->e[i].t) && b->e[i].x == x && b->e[i].y == y) return i; return -1; }
static int can_put(const Board *b, int it, int x, int y)      /* 1 yes, 0 taken, -1 too close to somebody, -2 only a plank goes on water */
{
    int i; if (!inb(b, x, y) || solidc(b, x, y)) return 0;
    if (liquid(b, x, y) && b->e[it].t != I_PLANK) return -2;
    for (i = 0; i < b->n; i++) { const Ent *e = &b->e[i]; if (i == it || e->t == E_NONE) continue;
        if (e->t == E_MAN && abs(e->x - x) <= 1 && abs(e->y - y) <= 1) return -1;
        if (e->x == x && e->y == y && !(e->t == E_FALL && e->z > 1)) return 0; }
    return 1;
}
static void sim(const Board *b, Rec *r, int rec)
{
    static const int8_t WA[4] = { 3, 2, 1, 0 }, WB[4] = { 1, 0, 3, 2 };      /* '/' and '\' */
    Mv m[MAXE]; int8_t grid[BH][BW]; int i, j, t, n = b->n, quiet = 0; memset(grid, -1, sizeof grid); r->nev = 0; r->bad = r->bump = 0;
    for (i = 0; i < n; i++) { const Ent *e = &b->e[i]; m[i].x = e->x; m[i].y = e->y; m[i].z = e->z; m[i].d = e->d; m[i].slide = m[i].hop = m[i].hopn = m[i].cool = 0;
        m[i].st = e->t == E_FALL ? S_AIR : e->t == E_BALL || e->t == E_CART || e->t == E_DOG || (e->t == E_MAN && e->f & F_WALK) ? S_LIVE : S_REST; if (is_item(e->t)) grid[(int)e->y][(int)e->x] = i; else if (e->t != E_FALL) m[i].z = hgt(b, e->x, e->y); }
#define EV(K, A, B, X, Y, BAD) do { if (r->nev < 40) { Ev *v_ = &r->ev[r->nev++]; v_->t = t; v_->k = K; v_->a = A; v_->b = B; v_->x = X; v_->y = Y; v_->bad = BAD; } if (BAD) r->bad++; } while (0)
#define REC(T) do { if (rec) for (j = 0; j < n; j++) { r->px[T][j] = m[j].x; r->py[T][j] = m[j].y; r->pz[T][j] = m[j].z; r->pd[T][j] = m[j].d; r->ps[T][j] = m[j].st; } } while (0)
    t = 0; REC(0);
    for (t = 1; t <= MAXT; t++) {
        int8_t ox[MAXE], oy[MAXE]; int moved = 0; for (i = 0; i < n; i++) { ox[i] = m[i].x; oy[i] = m[i].y; }
        for (i = 0; i < n; i++) {
            const Ent *e = &b->e[i]; Mv *q = &m[i]; int roll = e->t == E_BALL || e->t == E_CART || e->t == E_DOG, man = e->t == E_MAN, land = 0, nx, ny, g, k;
            if (q->st != S_LIVE && q->st != S_AIR) continue;
            moved = 1;
            if (q->st == S_AIR) {
                if (q->hopn) {                                   /* flying: off a ramp (2 tiles) or a trampoline (3 tiles) */
                    nx = q->x + DX[(int)q->d]; ny = q->y + DY[(int)q->d]; q->hop++;
                    if (!inb(b, nx, ny)) { q->x = nx; q->y = ny; q->st = S_OUT; if (e->f & F_PREC || man) EV(V_BREAK, i, -1, q->x, q->y, 1); continue; }
                    if (solidc(b, nx, ny) && hgt(b, nx, ny) >= 2) { q->hop = q->hopn; q->cool = 9; EV(V_KNOCK, i, -1, q->x, q->y, 0); } else { q->x = nx; q->y = ny; }
                    if (q->hop >= q->hopn) land = 1; else q->z = hgt(b, q->x, q->y) + (q->hopn == 3 ? 2.2f : 1.3f);
                } else {
                    for (k = 0; k < n; k++) if (b->e[k].t == I_FAN) { const Ent *f = &b->e[k]; int s, fx = f->x, fy = f->y, in = 0; for (s = 1; s <= 3; s++) { fx += DX[(int)f->d]; fy += DY[(int)f->d]; if (!inb(b, fx, fy) || (solidc(b, fx, fy) && hgt(b, fx, fy) >= 2)) break; if (fx == q->x && fy == q->y) in = 1; }
                            if (in) { nx = q->x + DX[(int)f->d]; ny = q->y + DY[(int)f->d]; if (inb(b, nx, ny) && !(solidc(b, nx, ny) && hgt(b, nx, ny) > q->z - 1)) { q->x = nx; q->y = ny; q->cool = 1; } break; } }
                    q->z -= 1; if (q->z <= hgt(b, q->x, q->y)) land = 1;
                }
                if (land) {
                    int w = q->hopn; g = grid[(int)q->y][(int)q->x]; q->hop = q->hopn = 0; q->z = hgt(b, q->x, q->y); q->st = w && (roll || (man && e->f & F_WALK)) ? S_LIVE : S_REST;
                    for (k = 0; k < n; k++) if (k != i && m[k].x == q->x && m[k].y == q->y && m[k].st != S_OUT && m[k].st != S_SPLASH && m[k].st != S_AIR && m[k].st != S_BROKE && !is_item(b->e[k].t)) {
                        int kt = b->e[k].t; if (kt == E_CART && b->e[k].f & F_SOFT) { EV(V_CATCH, i, k, q->x, q->y, 0); q->st = S_REST; q->z = 1; q->cool = k + 1; goto landed; }
                        if (kt == E_MAN) { if (man) { EV(V_BUMP, i, k, q->x, q->y, b->need != 1); r->bump = 1; q->st = m[k].st = S_BUMP; } else { EV(V_HIT, i, k, q->x, q->y, 1); m[k].st = S_HIT; q->st = S_REST; } goto landed; }
                        if (kt == E_FRAG || (b->e[k].f & F_PREC)) { EV(V_BREAK, k, i, q->x, q->y, 1); m[k].st = S_BROKE; q->st = S_REST; goto landed; } }
                    if (g >= 0 && b->e[g].t == I_TRAMP && q->cool != 9) { q->d = b->e[g].d; q->st = S_AIR; q->hopn = 3; q->hop = 0; EV(V_BOUNCE, i, g, q->x, q->y, 0); goto landed; }
                    if (g >= 0 && b->e[g].t == I_BED) { EV(V_SOFT, i, g, q->x, q->y, 0); q->st = S_REST; q->z += .3f; goto landed; }
                    if (liquid(b, q->x, q->y) && !(g >= 0 && b->e[g].t == I_PLANK)) { EV(b->m[(int)q->y][(int)q->x] == 'O' ? V_HOLE : V_SPLASH, i, -1, q->x, q->y, (e->f & F_PREC) || man); q->st = S_SPLASH; goto landed; }
                    if (man) goto landed;
                    if (g >= 0 && b->e[g].t == I_CRATE) { EV(e->f & F_PREC ? V_BREAK : V_SMASH, i, g, q->x, q->y, !!(e->f & F_PREC)); q->st = e->t == E_BALL ? S_REST : S_BROKE; q->z += 1; goto landed; }
                    if (e->t == E_FALL) { EV(e->f & F_PREC ? V_BREAK : V_SMASH, i, -1, q->x, q->y, !!(e->f & F_PREC)); q->st = S_BROKE; }
                    else if (e->t == E_CART && e->f & F_PREC) { EV(V_CRASH, i, -1, q->x, q->y, 0); }
                    landed:;
                }
                continue;
            }
            if (e->t == E_DOG) { int bd = 99, bk = -1; for (k = 0; k < n; k++) if (b->e[k].t == I_SAUS) { int dx = b->e[k].x - q->x, dy = b->e[k].y - q->y, s, L_ = abs(dx) + abs(dy), dd = dx > 0 ? 0 : dx < 0 ? 2 : dy > 0 ? 1 : 3, clear = 1; if ((dx && dy) || L_ >= bd) continue; for (s = 1; s < L_; s++) { int cx = q->x + DX[dd] * s, cy = q->y + DY[dd] * s, gg = grid[cy][cx]; if (solidc(b, cx, cy) || (gg >= 0 && b->e[gg].t == I_CRATE)) clear = 0; } if (clear) { bd = L_; bk = dd; } } if (bk >= 0 && bk != q->d) { q->d = bk; EV(V_TURN, i, -1, q->x, q->y, 0); } }
            if (t % (q->slide ? 1 : e->p)) continue;
            nx = q->x + DX[(int)q->d]; ny = q->y + DY[(int)q->d];
            if (!inb(b, nx, ny)) { q->x = nx; q->y = ny; q->st = S_OUT; continue; }
            g = grid[ny][nx];
            if ((solidc(b, nx, ny)) || hgt(b, nx, ny) > q->z + (man ? 1 : .5f) || (g >= 0 && b->e[g].t == I_CRATE) || (g >= 0 && b->e[g].t == I_RAMP && (man || b->e[g].d != q->d)) || (man && g >= 0 && (b->e[g].t == I_WEDGE || b->e[g].t == I_FAN)) || (!man && g >= 0 && b->e[g].t == I_FAN)) {
                if (e->t == E_BALL) { q->d = (q->d + 2) & 3; if (++q->cool > 3) q->st = S_REST; EV(V_KNOCK, i, g, nx, ny, 0); }
                else if (man) { if (q->slide) { q->slide = 0; q->st = S_REST; EV(V_KNOCK, i, g, nx, ny, 0); } else if (++q->cool > 5) q->st = S_REST; }
                else { q->st = S_REST; EV(V_CRASH, i, g, nx, ny, !!(e->f & F_PREC)); if (e->f & F_PREC) q->st = S_BROKE; }
                continue; }
            if (man) { int st = 0; for (k = 0; k < n; k++) if (k != i && m[k].x == nx && m[k].y == ny && m[k].st != S_OUT && m[k].st != S_AIR && (b->e[k].t == E_MAN || b->e[k].t == E_FRAG || b->e[k].t == E_CART)) {
                        if (b->e[k].t == E_MAN && (q->slide || e->f & F_BLIND)) { EV(V_BUMP, i, k, nx, ny, b->need != 1 || !((e->f | b->e[k].f) & F_BLIND)); r->bump = 1; q->st = m[k].st = S_BUMP; st = 2; }
                        else if (b->e[k].t == E_FRAG && q->slide) { EV(V_BREAK, k, i, nx, ny, 1); m[k].st = S_BROKE; } else st = 1; }
                if (st) { if (st == 1) { if (q->slide) q->st = S_REST; else if (++q->cool > 5) q->st = S_REST; } continue; } }
            q->x = nx; q->y = ny; q->z = hgt(b, nx, ny);
            if (liquid(b, nx, ny) && !(g >= 0 && b->e[g].t == I_PLANK)) { EV(b->m[ny][nx] == 'O' ? V_HOLE : V_SPLASH, i, -1, nx, ny, man || e->f & F_PREC || e->t == E_DOG); q->st = S_SPLASH; continue; }
            if (g >= 0) switch (b->e[g].t) {
                case I_WEDGE: if (roll) { q->d = (b->e[g].d & 1 ? WB : WA)[(int)q->d]; EV(V_TURN, i, g, nx, ny, 0); } break;
                case I_RAMP: q->st = S_AIR; q->hopn = 2; q->hop = 0; q->z += .4f; EV(V_JUMP, i, g, nx, ny, 0); break;
                case I_TRAMP: q->d = b->e[g].d; q->st = S_AIR; q->hopn = 3; q->hop = 0; EV(V_BOUNCE, i, g, nx, ny, 0); break;
                case I_BED: if (roll && e->t != E_DOG) { q->st = S_REST; q->z += .3f; EV(V_SOFT, i, g, nx, ny, 0); } break;
                case I_SAUS: if (e->t == E_DOG) { q->st = S_REST; EV(V_EAT, i, g, nx, ny, 0); } break;
                case I_SOAP: if (man && !q->slide) { q->slide = 1; EV(V_SLIP, i, g, nx, ny, 0); } break;
                default: break; }
        }
        /* who meets whom */
        for (i = 0; i < n; i++) { int it = b->e[i].t; if (!(it == E_BALL || it == E_CART || it == E_DOG) || m[i].st == S_AIR || m[i].st == S_OUT || m[i].st == S_SPLASH) continue; if (m[i].x == ox[i] && m[i].y == oy[i] && m[i].st != S_LIVE) { /* resting things do not hurt */ for (j = 0; j < n; j++) ; continue; }
            for (j = 0; j < n; j++) if (j != i && m[j].st != S_OUT && m[j].st != S_AIR && m[j].st != S_SPLASH && m[j].st != S_HIT && m[j].st != S_BROKE) { int jt = b->e[j].t, same = m[j].x == m[i].x && m[j].y == m[i].y, swap = m[j].x == ox[i] && m[j].y == oy[i] && m[i].x == ox[j] && m[i].y == oy[j] && (ox[i] != m[i].x || oy[i] != m[i].y); if (!same && !swap) continue;
                if (jt == E_MAN) { EV(V_HIT, i, j, m[j].x, m[j].y, 1); m[j].st = S_HIT; m[i].st = S_REST; }
                else if (jt == E_FRAG) { EV(V_BREAK, j, i, m[j].x, m[j].y, 1); m[j].st = S_BROKE; m[i].st = S_REST; }
                else if (j > i && (jt == E_BALL || jt == E_CART || jt == E_DOG)) { int bad = ((b->e[i].f | b->e[j].f) & F_PREC) != 0; EV(V_CRASH, i, j, m[j].x, m[j].y, bad); m[i].st = m[j].st = S_REST; } } }
        for (i = 0; i < n; i++) if (b->e[i].t == E_FALL && m[i].st == S_REST && m[i].cool > 0 && m[i].z == 1) { j = m[i].cool - 1; if (j < n && b->e[j].t == E_CART) { m[i].x = m[j].x; m[i].y = m[j].y; if (m[j].st == S_BROKE || m[j].st == S_SPLASH) { EV(V_BREAK, i, j, m[i].x, m[i].y, 1); m[i].st = S_BROKE; } } }
        REC(t);
        if (!rec && r->bad) break;
        if (!moved && ++quiet > 1) break;
        if (r->bad || r->bump) { if (++quiet > 3) break; }
    }
    r->nt = t > MAXT ? MAXT : t; r->ok = !r->bad && (b->need != 1 || r->bump);
}
