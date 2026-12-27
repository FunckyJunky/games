/* solve.h - tries every way to move at most K things.  Used while designing and by the tests, never in the game. */
typedef struct { int8_t it, x, y, d; } Mo;
typedef struct { int n; Mo m[4]; } Sol;
static long sims;
static int dirs_of(int t) { return t == I_WEDGE ? 2 : has_dir(t) ? 4 : 1; }
static void solve_rec(Board *b, int from, int k, Sol *cur, Sol *out, int *cnt, int cap, const uint8_t (*block)[BW])
{
    int i, x, y, d; Rec r;
    if (k == 0) { sims++; sim(b, &r, 0); if (r.ok) { if (*cnt < cap) out[*cnt] = *cur; (*cnt)++; } return; }
    for (i = from; i < b->n; i++) if (is_item(b->e[i].t)) { Ent keep = b->e[i];
        for (y = 0; y < b->h; y++) for (x = 0; x < b->w; x++) { if ((keep.f & F_FIX) && (x != keep.x || y != keep.y)) continue; if (x == keep.x && y == keep.y ? !has_dir(keep.t) : can_put(b, i, x, y) != 1) continue;
            for (d = 0; d < dirs_of(keep.t); d++) { if (x == keep.x && y == keep.y && d == (keep.t == I_WEDGE ? keep.d & 1 : keep.d)) continue; b->e[i].x = x; b->e[i].y = y; b->e[i].d = has_dir(keep.t) ? d : keep.d; cur->m[cur->n].it = i; cur->m[cur->n].x = x; cur->m[cur->n].y = y; cur->m[cur->n].d = b->e[i].d; cur->n++; solve_rec(b, i + 1, k - 1, cur, out, cnt, cap, block); cur->n--; if (*cnt > cap) { b->e[i] = keep; return; } } }
        b->e[i] = keep; }
}
static int solve(const Board *b0, int k, Sol *out, int cap) { Board b = *b0; Sol c; int cnt = 0; memset(&c, 0, sizeof c); solve_rec(&b, 0, k, &c, out, &cnt, cap, 0); return cnt; }
