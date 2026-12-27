/* models.h - paper-model people, the nine things you may move, what rolls and falls, trees, lamps, houses */
enum { W_YOU, W_IDA, W_ANTON, W_BLOOM, W_ODA, W_DORA, W_MAYOR, W_FIG, W_NILS, W_PIM, W_ROSA, W_VANE, W_GUS, W_YOUNGV, W_THEO, W_BAKER, W_CLERK, W_OLDT, NWHO };
enum { H_NONE, H_BOWL, H_CAP, H_SCARF, H_TOP, H_BUN, H_CHEF, H_HELM, H_SAILOR, H_CURLS, H_BOB, H_LONG };
enum { PR_NONE, PR_CAKES, PR_LETTER, PR_TRAY, PR_BOOK, PR_CANE, PR_BAG, PR_UMB, PR_LAMP, PR_BASKET, PR_TOOL };
enum { P_STAND, P_WALK, P_OUCH, P_SLIP, P_JOY, P_SHOCK, P_FLY, P_SIT, P_CARRY };
typedef struct { u32 skin, hair, top, low; int hat; u32 hatc; float k, fat; int skirt, prop, beard; const char *n; } Who;
static const Who WH[NWHO] = {
    { 0xf6efe0, 0xf6efe0, 0x2a62b8, 0x1c3f7c, H_BOWL, 0x1c3f7c, .92f, 1.0f, 1, PR_LAMP, 0, "you" },
    { 0xf0c09a, 0x7a3a22, 0xe8a830, 0xf4ece0, H_SCARF, 0xd8402c, 1, 1, 1, PR_CAKES, 0, "Ida, baker" },
    { 0xd89a70, 0x2c2430, 0x35569c, 0x2a3050, H_CAP, 0x35569c, 1.04f, .95f, 0, PR_LETTER, 0, "Anton, postman" },
    { 0xe8c0a0, 0x504848, 0x3a3844, 0x2a2830, H_NONE, 0, 1.12f, .85f, 0, PR_TOOL, 0, "Mr Bloom, piano tuner" },
    { 0xd8a080, 0xf0ece4, 0x24406c, 0xe8e4dc, H_SAILOR, 0xf4f0e8, 1.02f, 1.25f, 0, PR_NONE, 1, "Captain Oda" },
    { 0x9a6242, 0x201820, 0xf4f0e8, 0x303848, H_BUN, 0x201820, 1, .95f, 1, PR_TRAY, 0, "Dora, waitress" },
    { 0xf0b898, 0xb8b0a8, 0x5a3050, 0x3a3040, H_TOP, 0x2c2430, .98f, 1.45f, 0, PR_CANE, 0, "the Mayor" },
    { 0xe8c4a8, 0xe8e4e0, 0x8a5a90, 0x5a4468, H_BUN, 0xe8e4e0, .86f, 1.2f, 1, PR_BASKET, 0, "Mrs Fig" },
    { 0xe0b090, 0x8a6a40, 0x9a7848, 0x5a5048, H_NONE, 0, 1.05f, .95f, 0, PR_BOOK, 0, "Professor Nils" },
    { 0xf0c4a0, 0xc87030, 0x48a070, 0x5a4a38, H_CAP, 0xd8a040, .68f, 1.05f, 0, PR_NONE, 0, "Pim, aged six" },
    { 0xc08058, 0x2a1818, 0xc02840, 0xa01c38, H_LONG, 0x2a1818, 1.03f, .92f, 1, PR_NONE, 0, "Rosa, actress" },
    { 0xead0bc, 0xd8d8dc, 0x2f6b52, 0x24523f, H_BUN, 0xd8d8dc, 1.02f, .95f, 1, PR_NONE, 0, "Director Vane" },
    { 0xc89070, 0x3a2820, 0xe08030, 0x3a4860, H_HELM, 0xf0c040, 1.05f, 1.2f, 0, PR_NONE, 0, "Gus, builder" },
    { 0xf0d4c0, 0x6a3a24, 0x2f7a5a, 0x24604a, H_BOB, 0x6a3a24, 1, .9f, 1, PR_BOOK, 0, "a young woman in green" },
    { 0xd8a888, 0x342820, 0x8a5a38, 0x483830, H_BOWL, 0x483830, 1.05f, .95f, 0, PR_UMB, 0, "a young man with an umbrella" },
    { 0xf0c4a8, 0x8a5a30, 0xf4f0ea, 0xd8d4cc, H_CHEF, 0xf8f6f0, 1.04f, 1.35f, 0, PR_NONE, 1, "the head baker" },
    { 0xe8dcc8, 0x48424c, 0x6a7088, 0x484c60, H_NONE, 0, .95f, 1, 0, PR_BOOK, 0, "a clerk" },
    { 0xe8bc9c, 0xf4f0ec, 0x8a5a38, 0x584438, H_NONE, 0, 1.02f, 1.0f, 0, PR_CANE, 1, "an old man with an umbrella" },
};
static void cake(float z, float k, int tiers, int candles)
{
    static const u32 IC[4] = { 0xf8f0e4, 0xf6b8c0, 0xf8f0e4, 0xf0d890 }; int i, j; for (i = 0; i < tiers; i++) { float r = (.34f - i * .075f) * k, h = .17f * k; limb(v3(0, 0, z), v3(0, 0, z + h), r, r, 8, IC[i & 3]); for (j = 0; j < 6; j++) { float a = j * 1.047f + i; box(cs(a) * r - .03f * k, sn(a) * r - .03f * k, z + h * .55f, cs(a) * r + .03f * k, sn(a) * r + .03f * k, z + h * .9f, i & 1 ? 0xffffff : 0xd83848); } z += h; } if (candles) blob3(0, 0, z + .05f * k, .06f * k, .06f * k, .06f * k, 5, 0xd82838);
}
/* who, pose, phase in turns; colours already chosen; twelve poses a second is done by the caller (it steps the phase) */
static void person(int who, float x, float y, float z, float yaw, int pose, float ph, int prop)
{
    const Who *w = &WH[who]; float f = w->fat, s = sn(ph * 6.2832f), c = cs(ph * 6.2832f), lh = .46f, bob = 0, armL = -.25f, armR = -.25f, ll = 0, lr = 0, headt = 0, up = 0; u32 shoe = 0x2a2024;
    model(x, y, z, yaw, w->k);
    switch (pose) {
    case P_WALK: ll = s * .24f; lr = -s * .24f; bob = absf(c) * .035f; armL = -s * .5f; armR = s * .5f; lean(.06f, 0); break;
    case P_SLIP: ll = .34f; lr = .20f + s * .1f; up = 1.0f + s * .3f; lean(-.38f, s * .16f); bob = .05f; break;
    case P_FLY: ll = -.2f + s * .14f; lr = .22f - s * .14f; up = 1.2f + s * .25f; lean(.35f, s * .2f); break;
    case P_JOY: up = 1.3f + s * .15f; bob = absf(s) * .10f; break;
    case P_SHOCK: up = .75f; lean(-.12f, 0); headt = .02f; break;
    case P_OUCH: case P_SIT: ll = .36f; lr = .36f; lh = .14f; up = pose == P_OUCH ? .4f : 0; lean(-.12f, s * .05f); break;
    default: break; }
    /* legs */
    if (w->skirt && pose != P_OUCH && pose != P_SIT) { limb(v3(ll * .6f, .07f, .10f), v3(0, .07f, lh), .05f, .05f, 4, shoe); limb(v3(lr * .6f, -.07f, .10f), v3(0, -.07f, lh), .05f, .05f, 4, shoe); limb(v3(ll * .2f, 0, .13f), v3(0, 0, lh + .1f + bob), .25f * f, .15f * f, 7, w->low); }
    else { float q = pose == P_OUCH || pose == P_SIT ? .10f : .05f; limb(v3(ll, .09f, q), v3(0, .08f, lh + bob), .06f, .09f * f, 5, w->low); limb(v3(lr, -.09f, q), v3(0, -.08f, lh + bob), .06f, .09f * f, 5, w->low); box(ll - .06f, .03f, 0, ll + .12f, .15f, .08f, shoe); box(lr - .06f, -.15f, 0, lr + .12f, -.03f, .08f, shoe); }
    /* body, arms */
    { float b = lh + bob, sh = b + .42f; V3 hl, hr; limb(v3(0, 0, b), v3(0, 0, sh), .17f * f, .14f * f, 7, w->top); if (who == W_IDA) box(.10f, -.10f, b - .22f, .185f, .10f, b + .22f, 0xfbf6ec); if (who == W_MAYOR) limb(v3(.12f, .20f, b + .04f), v3(.10f, -.17f, sh - .03f), .045f, .045f, 4, 0xe8b830); if (who == W_VANE || who == W_YOUNGV) { box(.13f, -.02f, b + .08f, .16f, .02f, b + .12f, 0xf0d070); box(.13f, -.02f, b + .24f, .16f, .02f, b + .28f, 0xf0d070); }
        if (prop == PR_CAKES || prop == PR_TRAY || prop == PR_LETTER || prop == PR_BOOK || pose == P_CARRY) { hl = v3(.30f, .12f, b + .22f); hr = v3(.30f, -.12f, b + .22f); if (prop == PR_TRAY) hl = v3(.22f, .22f, sh + .12f); }
        else { hl = v3(armL * .45f + .04f, .21f * f, b + .08f); hr = v3(armR * .45f + .04f, -.21f * f, b + .08f); if (prop == PR_LAMP || prop == PR_UMB || prop == PR_CANE) hr = v3(.24f, -.18f, b + .20f); }
        if (up > 0) { hl = v3(.06f + .05f * s, .30f, sh + .30f * (up - .3f)); hr = v3(.06f - .05f * s, -.30f, sh + .30f * (up - .3f)); }
        limb(v3(0, .15f * f, sh - .06f), hl, .055f, .045f, 5, w->top); limb(v3(0, -.15f * f, sh - .06f), hr, .055f, .045f, 5, w->top); blob3(hl.x, hl.y, hl.z, .05f, .05f, .05f, 4, w->skin); blob3(hr.x, hr.y, hr.z, .05f, .05f, .05f, 4, w->skin);
        /* head */
        { float hz = sh + .19f, hx = .02f + headt; limb(v3(0, 0, sh - .02f), v3(hx, 0, hz - .1f), .05f, .05f, 5, w->skin); blob3(hx, 0, hz, .155f, .15f, .175f, 8, w->skin); box(hx + .135f, -.022f, hz - .045f, hx + .19f, .022f, hz + .01f, w->skin);
          { uint8_t ns = noshadow; noshadow = 1; if (pose == P_OUCH) { box(hx + .13f, .035f, hz + .015f, hx + .162f, .085f, hz + .030f, 0x201820); box(hx + .13f, -.085f, hz + .015f, hx + .162f, -.035f, hz + .030f, 0x201820); } else { float e = pose == P_SHOCK || pose == P_SLIP || pose == P_FLY ? .034f : .022f; box(hx + .12f, .06f - e * .8f, hz + .02f - e, hx + .158f, .06f + e * .8f, hz + .02f + e, 0x201820); box(hx + .12f, -.06f - e * .8f, hz + .02f - e, hx + .158f, -.06f + e * .8f, hz + .02f + e, 0x201820); }
            if (pose == P_SHOCK || pose == P_FLY || pose == P_SLIP) box(hx + .12f, -.028f, hz - .115f, hx + .158f, .028f, hz - .06f, 0x7a2028); else if (pose == P_JOY) box(hx + .11f, -.05f, hz - .105f, hx + .156f, .05f, hz - .07f, 0x9a2830); noshadow = ns; }
          if (w->beard) blob3(hx + .05f, 0, hz - .12f, .12f, .12f, .12f, 6, w->hair);
          if (who == W_NILS || who == W_CLERK) { box(hx + .14f, .03f, hz + .0f, hx + .168f, .10f, hz + .055f, 0xf0f4ff); box(hx + .14f, -.10f, hz + .0f, hx + .168f, -.03f, hz + .055f, 0xf0f4ff); }
          switch (w->hat) {
          case H_BOWL: limb(v3(hx, 0, hz + .10f), v3(hx, 0, hz + .13f), .22f, .22f, 8, w->hatc); limb(v3(hx, 0, hz + .12f), v3(hx, 0, hz + .27f), .155f, .11f, 8, w->hatc); limb(v3(hx, 0, hz + .13f), v3(hx, 0, hz + .165f), .163f, .16f, 8, who == W_YOU ? 0xffd060 : 0x201820); break;
          case H_CAP: limb(v3(hx - .01f, 0, hz + .08f), v3(hx - .02f, 0, hz + .20f), .165f, .15f, 8, w->hatc); box(hx + .08f, -.11f, hz + .085f, hx + .25f, .11f, hz + .115f, who == W_ANTON ? 0x1c2038 : w->hatc); if (who == W_ANTON) box(hx + .13f, -.03f, hz + .125f, hx + .165f, .03f, hz + .18f, 0xf0c850); break;
          case H_SCARF: blob3(hx - .025f, 0, hz + .045f, .165f, .165f, .16f, 8, w->hatc); limb(v3(hx - .13f, 0, hz - .03f), v3(hx - .24f, .03f, hz - .12f), .05f, .02f, 4, w->hatc); limb(v3(hx + .06f, .11f, hz + .08f), v3(hx + .1f, -.11f, hz + .08f), .05f, .05f, 4, w->hair); break;
          case H_TOP: limb(v3(hx, 0, hz + .11f), v3(hx, 0, hz + .14f), .235f, .235f, 8, w->hatc); limb(v3(hx, 0, hz + .13f), v3(hx, 0, hz + .43f), .145f, .16f, 8, w->hatc); limb(v3(hx, 0, hz + .14f), v3(hx, 0, hz + .19f), .155f, .155f, 8, 0xc04050); break;
          case H_BUN: blob3(hx - .03f, 0, hz + .06f, .16f, .162f, .15f, 8, w->hair); blob3(hx - .10f, 0, hz + .22f, .085f, .085f, .08f, 6, w->hair); break;
          case H_CHEF: limb(v3(hx, 0, hz + .09f), v3(hx, 0, hz + .22f), .145f, .145f, 8, w->hatc); blob3(hx, 0, hz + .30f, .21f, .21f, .11f, 8, w->hatc); break;
          case H_HELM: blob3(hx, 0, hz + .08f, .185f, .185f, .15f, 8, w->hatc); limb(v3(hx + .03f, 0, hz + .07f), v3(hx + .03f, 0, hz + .095f), .22f, .22f, 8, w->hatc); break;
          case H_SAILOR: limb(v3(hx, 0, hz + .10f), v3(hx, 0, hz + .15f), .15f, .16f, 8, 0x24406c); limb(v3(hx, 0, hz + .15f), v3(hx, 0, hz + .23f), .20f, .19f, 8, w->hatc); box(hx + .10f, -.09f, hz + .09f, hx + .23f, .09f, hz + .115f, 0x181c28); break;
          case H_BOB: case H_LONG: blob3(hx - .03f, 0, hz + .035f, .175f, .175f, .17f, 8, w->hair); limb(v3(hx - .06f, 0, hz + .02f), v3(hx - (w->hat == H_LONG ? .12f : .05f), 0, hz - (w->hat == H_LONG ? .34f : .15f)), .16f, w->hat == H_LONG ? .09f : .15f, 7, w->hair); break;
          default: blob3(hx - .035f, 0, hz + .055f, .16f, .16f, .15f, 8, w->hair); break; }
          /* what they carry */
          switch (prop) {
          case PR_CAKES: if (up > 0) break; { V3 o = MM.o; box(.18f, -.2f, b + .24f, .58f, .2f, b + .27f, 0xb08040); MM.o = M(.38f, 0, 0); MM.o.z = o.z; cake(b + .27f, .62f, 4, 1); MM.o = o; } break;
          case PR_LETTER: box(.30f, -.10f, b + .22f, .34f, .10f, b + .38f, 0xfffaf0); box(-.12f, .13f * f, b - .06f, .10f, .25f * f, b + .14f, 0xa06a38); break;
          case PR_TRAY: limb(v3(.22f, .22f, sh + .15f), v3(.22f, .22f, sh + .17f), .16f, .16f, 7, 0xd8dce0); limb(v3(.18f, .20f, sh + .17f), v3(.18f, .20f, sh + .30f), .03f, .04f, 5, 0xf0d090); limb(v3(.28f, .26f, sh + .17f), v3(.28f, .26f, sh + .26f), .035f, .04f, 5, 0xe08070); break;
          case PR_BOOK: box(.28f, -.12f, b + .20f, .32f, .12f, b + .36f, 0xb04038); box(.26f, -.10f, b + .21f, .285f, .10f, b + .35f, 0xfaf4e4); break;
          case PR_CANE: if (who == W_OLDT) { limb(v3(.24f, -.2f, .02f), v3(.24f, -.18f, b + .10f), .012f, .06f, 6, 0x3c9470); limb(v3(.24f, -.18f, b + .10f), v3(.24f, -.18f, b + .26f), .014f, .018f, 4, 0x6a4024); } else limb(v3(.24f, -.2f, 0), v3(.24f, -.18f, b + .24f), .018f, .02f, 4, 0x6a4024); break;
          case PR_UMB: limb(v3(.24f, -.18f, b + .1f), v3(.14f, -.08f, sh + .62f), .014f, .014f, 4, 0x3a2a20); { V3 t = v3(.13f, -.07f, sh + .70f); int i; for (i = 0; i < 8; i++) { float a0 = i * .7854f, a1 = a0 + .7854f; V3 A_ = M(t.x + cs(a0) * .44f, t.y + sn(a0) * .44f, t.z - .20f), B_ = M(t.x + cs(a1) * .44f, t.y + sn(a1) * .44f, t.z - .20f), T_ = M(t.x, t.y, t.z); face4(A_, B_, T_, T_, 3, M(t.x, t.y, t.z - .5f), i & 1 ? 0x2f7a5a : 0x3c9470); } } break;
          case PR_LAMP: limb(v3(.24f, -.18f, b + .16f), v3(.24f, -.18f, b + .22f), .012f, .012f, 4, 0x604020); { uint8_t ns = noshadow; int nd = *nF, k; noshadow = 1; blob3(.24f, -.18f, b + .07f, .065f, .065f, .075f, 6, 0xffe08a); for (k = nd; k < *nF; k++) FB[k].ni = NI_GLOW; noshadow = ns; } break;
          case PR_BASKET: limb(v3(.12f, -.24f, b - .06f), v3(.12f, -.24f, b + .07f), .09f, .12f, 6, 0xc08a48); blob3(.12f, -.24f, b + .09f, .08f, .08f, .05f, 5, 0xd84838); break;
          case PR_TOOL: box(-.06f, -.30f * f, b - .1f, .14f, -.20f * f, b + .06f, 0x7a4a2a); break;
          default: break; } } }
}
/* ---- the nine things ---- */
static void item(int t, float x, float y, float z, int d, float spin, float k)
{
    static const float YW[4] = { 0, 1.5707963f, 3.1415927f, 4.712389f }; int i; model(x, y, z, YW[d & 3], k);
    switch (t) {
    case I_CRATE: MM.c = k; MM.s = 0; box(-.38f, -.38f, 0, .38f, .38f, .74f, 0xd89040); for (i = 0; i < 2; i++) { float q = i ? .62f : .04f; box(-.41f, -.41f, q, .41f, .41f, q + .09f, 0xf0b060); } box(-.41f, -.06f, .02f, .41f, .06f, .76f, 0xb87030); break;
    case I_BED: MM.c = k; MM.s = 0; box(-.45f, -.45f, 0, .45f, .45f, .10f, 0x9a6a40); for (i = 0; i < 5; i++) box(-.44f + i * .176f, -.44f, .10f, -.44f + (i + 1) * .176f, .44f, .30f, i & 1 ? 0xfaf0e0 : 0xe04848); box(-.40f, -.38f, .30f, .40f, -.14f, .38f, 0xffffff); break;
    case I_TRAMP: limb(v3(0, 0, .20f), v3(0, 0, .26f), .46f, .46f, 8, 0xf0c040); limb(v3(0, 0, .25f), v3(0, 0, .285f), .38f, .38f, 8, 0x3070d8); for (i = 0; i < 4; i++) { float a = i * 1.5708f + .785f; limb(v3(cs(a) * .42f, sn(a) * .42f, 0), v3(cs(a) * .38f, sn(a) * .38f, .22f), .03f, .03f, 4, 0x606878); }
        { uint8_t ns = noshadow; noshadow = 1; for (i = 0; i < 2; i++) { float q = -.12f + i * .2f; quad(M(q, -.20f, .292f), M(q + .10f, -.20f, .292f), M(q + .26f, 0, .292f), M(q + .16f, 0, .292f), v3(0, 0, 1), 0xffffff); quad(M(q, .20f, .292f), M(q + .10f, .20f, .292f), M(q + .26f, 0, .292f), M(q + .16f, 0, .292f), v3(0, 0, 1), 0xffffff); } noshadow = ns; } break;
    case I_FAN: limb(v3(-.12f, 0, 0), v3(-.12f, 0, .08f), .28f, .24f, 7, 0x3a8a80); limb(v3(-.12f, 0, .06f), v3(-.12f, 0, .50f), .05f, .05f, 5, 0x48a89a); limb(v3(-.26f, 0, .62f), v3(-.02f, 0, .62f), .11f, .09f, 6, 0x3a8a80); limb(v3(.0f, 0, .62f), v3(.04f, 0, .62f), .43f, .43f, 8, 0x2a6a64); for (i = 0; i < 4; i++) { float a = spin * 6.2832f + i * 1.5708f, a1 = a + .75f; quad(M(.05f, cs(a) * .08f, .62f + sn(a) * .08f), M(.07f, cs(a) * .38f, .62f + sn(a) * .38f), M(.10f, cs(a1) * .38f, .62f + sn(a1) * .38f), M(.06f, cs(a1) * .08f, .62f + sn(a1) * .08f), v3(MM.c, MM.s, 0), 0xffd860); } blob3(.08f, 0, .62f, .07f, .07f, .07f, 6, 0xf04848); break;
    case I_WEDGE: { V3 a[4]; float s = d & 1 ? 1 : -1; MM.c = k; MM.s = 0; a[0] = v3(-.46f, -.46f * s, 0); a[1] = v3(.46f, .46f * s, 0); { float ox = .11f, oy = -.11f * s; V3 p0 = M(a[0].x - ox, a[0].y - oy, 0), p1 = M(a[1].x - ox, a[1].y - oy, 0), p2 = M(a[1].x + ox, a[1].y + oy, 0), p3 = M(a[0].x + ox, a[0].y + oy, 0), up = v3(0, 0, .46f * k), in = M(0, 0, .2f); V3 q0 = vadd(p0, up), q1 = vadd(p1, up), q2 = vadd(p2, up), q3 = vadd(p3, up); face4(q0, q1, q2, q3, 4, in, 0xf8e060); face4(p0, p1, q1, q0, 4, in, 0xe86030); face4(p2, p3, q3, q2, 4, in, 0xe86030); face4(p1, p2, q2, q1, 4, in, 0xc04820); face4(p3, p0, q0, q3, 4, in, 0xc04820); } } break;
    case I_RAMP: { V3 in = M(.1f, 0, .1f), a = M(-.46f, -.36f, .02f), b = M(-.46f, .36f, .02f), c = M(.42f, .36f, .42f), e = M(.42f, -.36f, .42f), g = M(.42f, .36f, 0), h = M(.42f, -.36f, 0); face4(a, b, c, e, 4, in, 0xb060d0); face4(c, e, h, g, 4, in, 0x7a3a98); face4(b, c, g, g, 3, in, 0x8a48a8); face4(a, e, h, h, 3, in, 0x8a48a8); { uint8_t ns = noshadow; noshadow = 1; for (i = 0; i < 2; i++) { float q = -.30f + i * .30f, z0 = .055f + (q + .46f) * .4545f; quad(M(q, -.22f, z0), M(q + .09f, -.22f, z0 + .041f), M(q + .24f, 0, z0 + .109f), M(q + .15f, 0, z0 + .068f), v3(0, 0, 1), 0xffffff); quad(M(q, .22f, z0), M(q + .09f, .22f, z0 + .041f), M(q + .24f, 0, z0 + .109f), M(q + .15f, 0, z0 + .068f), v3(0, 0, 1), 0xffffff); } noshadow = ns; } } break;
    case I_SAUS: MM.c = k; MM.s = 0; limb(v3(0, 0, 0), v3(0, 0, .05f), .30f, .36f, 8, 0xf4f4f8); for (i = 0; i < 4; i++) { float a = i * 1.3f; limb(v3(cs(a) * .20f, sn(a) * .20f, .12f), v3(cs(a + 1.0f) * .20f, sn(a + 1.0f) * .20f, .13f + i * .03f), .075f, .075f, 6, i & 1 ? 0xc84a30 : 0xe06038); } break;
    case I_SOAP: MM.c = k; MM.s = 0; limb(v3(0, 0, 0), v3(0, 0, .015f), .44f, .44f, 8, 0xa8e8f8); box(-.20f, -.13f, .015f, .20f, .13f, .16f, 0xff88b8); box(-.12f, -.07f, .16f, .12f, .07f, .175f, 0xffb8d4); for (i = 0; i < 4; i++) blob3(sn(i * 2.1f) * .28f, cs(i * 2.7f) * .28f, .06f + (i & 1) * .05f, .06f, .06f, .06f, 5, 0xe8fcff); break;
    case I_PLANK: MM.c = k; MM.s = 0; for (i = 0; i < 4; i++) box(-.47f, -.47f + i * .24f, .0f, .47f, -.25f + i * .24f, .07f, i & 1 ? 0xe8b060 : 0xd89848); box(-.30f, -.47f, .06f, -.20f, .47f, .10f, 0xa86830); box(.20f, -.47f, .06f, .30f, .47f, .10f, 0xa86830); break;
    default: break; }
}
/* ---- what rolls, runs, falls and breaks ---- */
static void barrel(float x, float y, float z, int d, float roll) { int i; float a; static const float YW[4] = { 0, 1.5707963f, 3.1415927f, 4.712389f }; model(x, y, z, YW[d & 3], 1); limb(v3(0, -.36f, .34f), v3(0, 0, .34f), .27f, .34f, 8, 0x9a5a30); limb(v3(0, 0, .34f), v3(0, .36f, .34f), .34f, .27f, 8, 0x9a5a30); limb(v3(0, -.22f, .34f), v3(0, -.15f, .34f), .325f, .335f, 8, 0x505860); limb(v3(0, .15f, .34f), v3(0, .22f, .34f), .335f, .325f, 8, 0x505860); a = roll * 6.2832f; for (i = -1; i < 2; i += 2) box(cs(a) * .16f - .05f, i * .37f - .012f, .34f - sn(a) * .16f - .05f, cs(a) * .16f + .05f, i * .37f + .012f, .34f - sn(a) * .16f + .05f, 0xf0d060); }
static void wheel(float x, float y, float r, float roll, u32 c) { int i; limb(v3(x, y - .02f, r), v3(x, y + .02f, r), r, r, 8, c); for (i = 0; i < 2; i++) { float a = roll * 6.2832f / (r * 6.28f) + i * 1.57f; box(x + cs(a) * r * .5f - .02f, y - .028f, r - sn(a) * r * .5f - .02f, x + cs(a) * r * .5f + .02f, y + .028f, r - sn(a) * r * .5f + .02f, 0xf0e8d8); } }
static void pram(float x, float y, float z, int d, float roll) { static const float YW[4] = { 0, 1.5707963f, 3.1415927f, 4.712389f }; model(x, y, z, YW[d & 3], 1); wheel(-.22f, .2f, .13f, roll, 0x403848); wheel(.22f, .2f, .13f, roll, 0x403848); wheel(-.22f, -.2f, .13f, roll, 0x403848); wheel(.22f, -.2f, .13f, roll, 0x403848); limb(v3(0, 0, .24f), v3(0, 0, .52f), .26f, .36f, 8, 0x68a8d8); blob3(-.12f, 0, .58f, .27f, .29f, .30f, 8, 0x4a88c0); blob3(.12f, 0, .62f, .11f, .11f, .11f, 7, 0xf4c8a8); blob3(.19f, 0, .52f, .16f, .2f, .06f, 6, 0xfff4e8); limb(v3(-.34f, .0f, .52f), v3(-.52f, 0, .72f), .02f, .02f, 4, 0x403848); limb(v3(-.52f, -.18f, .72f), v3(-.52f, .18f, .72f), .025f, .025f, 4, 0xc85040); }
static void haycart(float x, float y, float z, int d, float roll) { static const float YW[4] = { 0, 1.5707963f, 3.1415927f, 4.712389f }; int i; model(x, y, z, YW[d & 3], 1); wheel(-.24f, .38f, .2f, roll, 0x5a3a28); wheel(.24f, .38f, .2f, roll, 0x5a3a28); wheel(-.24f, -.38f, .2f, roll, 0x5a3a28); wheel(.24f, -.38f, .2f, roll, 0x5a3a28); box(-.44f, -.34f, .26f, .44f, .34f, .42f, 0x8a5a38); blob3(0, 0, .56f, .44f, .36f, .34f, 8, 0xe8c050); for (i = 0; i < 6; i++) limb(v3(sn(i * 2.f) * .3f, cs(i * 2.6f) * .26f, .62f), v3(sn(i * 2.f) * .46f, cs(i * 2.6f) * .42f, .82f - i * .02f), .025f, .008f, 4, 0xf8dc80); }
static void bigball(float x, float y, float z, int d, float roll) { int i, k, nd = *nF; static const float YW[4] = { 0, 1.5707963f, 3.1415927f, 4.712389f }; (void)k; model(x, y, z, YW[d & 3], 1); { float a = roll * 6.2832f, C_ = cs(a), S_ = sn(a); V3 rg[5][8]; static const float PZ[5] = { -1, -.6f, 0, .6f, 1 }, PR[5] = { 0, .8f, 1, .8f, 0 }; int j; for (j = 0; j < 5; j++) for (i = 0; i < 8; i++) { float t = i * .7854f, px_ = cs(t) * PR[j], pz_ = sn(t) * PR[j]; rg[j][i] = M((px_ * C_ - pz_ * S_) * .34f, PZ[j] * .34f, .34f - (px_ * S_ + pz_ * C_) * .34f); } { V3 in = M(0, 0, .34f); for (j = 0; j < 4; j++) for (i = 0; i < 8; i++) { int q = (i + 1) & 7; u32 c = (i >> 1) & 1 ? 0xf4ecdc : 0xd84434; if (j == 0) face4(rg[0][0], rg[1][i], rg[1][q], rg[1][q], 3, in, c); else if (j == 3) face4(rg[4][0], rg[3][i], rg[3][q], rg[3][q], 3, in, c); else face4(rg[j][i], rg[j][q], rg[j + 1][q], rg[j + 1][i], 4, in, c); } } } (void)nd; }
static void dog(float x, float y, float z, int d, float ph, int sit) { static const float YW[4] = { 0, 1.5707963f, 3.1415927f, 4.712389f }; float s = sn(ph * 6.2832f) * (sit ? 0 : .16f), b = sit ? 0 : absf(cs(ph * 6.2832f)) * .06f; u32 c = 0xc08040, w = 0xf8f0e0; int i; model(x, y, z, YW[d & 3], 1.05f); for (i = 0; i < 4; i++) { float lx = i & 1 ? .20f : -.20f, q = i == 0 || i == 3 ? s : -s; limb(v3(lx + q, i & 2 ? .10f : -.10f, .02f), v3(lx, i & 2 ? .09f : -.09f, .26f + b), .035f, .05f, 5, w); } limb(v3(-.27f, 0, .33f + b), v3(.24f, 0, .37f + b), .13f, .15f, 7, c); blob3(.34f, 0, .52f + b, .14f, .13f, .13f, 7, c); limb(v3(.40f, 0, .49f + b), v3(.54f, 0, .47f + b), .07f, .055f, 5, w); blob3(.55f, 0, .49f + b, .03f, .03f, .03f, 4, 0x201820); for (i = -1; i < 2; i += 2) { limb(v3(.30f, i * .10f, .60f + b), v3(.24f - s * .4f, i * .19f, .46f + b), .05f, .045f, 4, 0x7a4a28); box(.44f, i * .06f - .02f, .55f + b, .475f, i * .06f + .02f, .59f + b, 0x201820); } limb(v3(-.27f, 0, .40f + b), v3(-.44f, sn(ph * 12.6f) * .1f, .58f + b), .035f, .02f, 4, w); limb(v3(.22f, 0, .44f + b), v3(.28f, 0, .47f + b), .135f, .135f, 7, 0xd83840); }
static void bird(float x, float y, float z, float yaw, float flap, u32 c) { float w = sn(flap * 6.2832f) * .16f; model(x, y, z, yaw, 1); limb(v3(-.12f, 0, 0), v3(.10f, 0, .01f), .02f, .05f, 5, c); blob3(.13f, 0, .04f, .045f, .045f, .045f, 5, c); quad(M(.06f, .03f, .02f), M(-.08f, .03f, .02f), M(-.10f, .30f, .02f + w), M(.0f, .32f, .02f + w), v3(0, 0, 1), c); quad(M(.06f, -.03f, .02f), M(-.08f, -.03f, .02f), M(-.10f, -.30f, .02f + w), M(.0f, -.32f, .02f + w), v3(0, 0, 1), c); }
static void faller(int var, float x, float y, float z, float turn)
{
    int i; switch (var) {
    case 0: model(x, y, z, turn, 1.1f); lean(.25f, .1f); limb(v3(0, 0, 0), v3(0, 0, .28f), .15f, .23f, 7, 0xc8603c); limb(v3(0, 0, .28f), v3(0, 0, .34f), .26f, .26f, 7, 0xd87448); for (i = 0; i < 5; i++) { float a = i * 1.257f; limb(v3(0, 0, .32f), v3(cs(a) * .16f, sn(a) * .16f, .62f), .02f, .015f, 4, 0x4a8a48); blob3(cs(a) * .17f, sn(a) * .17f, .66f, .085f, .085f, .07f, 6, i & 1 ? 0xf0a0b8 : 0xf4e070); } break;
    case 1: model(x, y, z, turn, 1.45f); cake(0, 1.05f, 4, 0); person(W_IDA, 0, 0, -50, 0, 0, 0, 0); model(x, y, z + 1.05f, turn, .28f); limb(v3(-.18f, 0, 0), v3(-.18f, 0, .7f), .16f, .1f, 5, 0x282838); blob3(-.18f, 0, .85f, .15f, .15f, .16f, 5, 0xf0c8a8); limb(v3(.2f, 0, 0), v3(.2f, 0, .7f), .24f, .1f, 5, 0xffffff); blob3(.2f, 0, .85f, .15f, .15f, .16f, 5, 0xf0c8a8); break;
    case 2: model(x, y, z, turn, 1); limb(v3(0, 0, .0f), v3(0, 0, .38f), .26f, .22f, 7, 0xa89868); limb(v3(0, 0, .38f), v3(0, 0, .50f), .10f, .16f, 6, 0x988858); limb(v3(0, 0, .50f), v3(.1f, 0, 1.3f), .02f, .02f, 4, 0xd8c8a0); break;
    case 3: model(x, y, z, turn, 1.1f); lean(.15f, 0); limb(v3(-.26f, 0, 0), v3(.30f, 0, .10f), .06f, .05f, 5, 0xf0c040); limb(v3(-.26f, 0, .02f), v3(-.18f, 0, .86f), .05f, .04f, 5, 0xf0c040); limb(v3(-.18f, 0, .86f), v3(.30f, 0, .62f), .04f, .06f, 5, 0xf0c040); limb(v3(.30f, 0, .08f), v3(.30f, 0, .62f), .05f, .05f, 5, 0xe0a830); for (i = 0; i < 5; i++) { float q = -.16f + i * .09f; limb(v3(q, 0, .07f), v3(q + .03f, 0, .80f - i * .045f), .009f, .009f, 3, 0xffffff); } break;
    case 4: model(x, y, z, turn + 3.1416f, 1.15f); lean(.12f, .06f); box(-.42f, -.24f, .14f, .42f, .24f, .34f, 0x2c2830); box(-.42f, .10f, .34f, .42f, .24f, .80f, 0x3a3440); box(-.38f, -.40f, .30f, .38f, -.22f, .36f, 0xfaf6ec); for (i = 0; i < 6; i++) box(-.33f + i * .115f, -.32f, .355f, -.28f + i * .115f, -.22f, .385f, 0x18141c); box(-.40f, -.22f, 0, -.34f, -.16f, .14f, 0x2c2830); box(.34f, -.22f, 0, .40f, -.16f, .14f, 0x2c2830); box(-.40f, .16f, 0, -.34f, .22f, .14f, 0x2c2830); box(.34f, .16f, 0, .40f, .22f, .14f, 0x2c2830); break;
    default: break; }
}
static void fragile(int var, float x, float y, float z)
{
    int i, j; model(x, y, z, .3f, 1);
    if (var == 0) { static const u32 CC[3] = { 0xfffaf0, 0xe05048, 0xfffaf0 }; box(-.40f, -.40f, 0, .40f, .40f, .26f, 0x7a5030); for (j = 0; j < 4; j++) for (i = 0; i < 4 - j; i++) { float q = -.27f + j * .09f + i * .18f, zz = .26f + j * .19f; V3 T = M(q, -.1f, zz + .18f), T2 = M(q, .1f, zz + .18f); face4(M(q - .08f, -.1f, zz), M(q - .08f, .1f, zz), T2, T, 4, M(q, 0, zz), CC[(i + j) % 3]); face4(M(q + .08f, -.1f, zz), M(q + .08f, .1f, zz), T2, T, 4, M(q, 0, zz), CC[(i + j + 1) % 3]); } }
    else if (var == 1) { box(-.30f, -.30f, 0, .30f, .30f, .34f, 0xe8e0d0); limb(v3(0, 0, .34f), v3(0, 0, .56f), .09f, .22f, 8, 0x4888b8); limb(v3(0, 0, .56f), v3(0, 0, .80f), .22f, .10f, 8, 0x58a0d0); limb(v3(0, 0, .80f), v3(0, 0, .95f), .09f, .16f, 8, 0x4888b8); limb(v3(0, 0, .60f), v3(0, 0, .65f), .222f, .208f, 8, 0xf4d880); }
    else if (var == 2) { box(-.42f, -.30f, 0, .42f, .30f, .38f, 0xf4ece0); { V3 o = MM.o; MM.o = M(0, 0, .38f); cake(0, .9f, 3, 1); MM.o = o; } }
    else { box(-.44f, -.05f, 0, .44f, .05f, .08f, 0x8a6038); box(-.42f, -.025f, .08f, .42f, .025f, 1.25f, 0xb8e4f0); box(-.44f, -.04f, 1.25f, .44f, .04f, 1.31f, 0x8a6038); }
}
static void debris(int kind, float x, float y, float z, float t, u32 a, u32 b)   /* t: ticks since it broke */
{ int i; float q = minf(t, 6) / 6; model(x, y, z, 0, 1); for (i = 0; i < 9; i++) { float an = i * .698f + kind, r = (.15f + .33f * rnd(i, kind + 4)) * (1 - (1 - q) * (1 - q)), h = 4 * q * (1 - q) * (.3f + .5f * rnd(i, 9)), s = .05f + .05f * rnd(i, 3); box(cs(an) * r - s, sn(an) * r - s, h, cs(an) * r + s, sn(an) * r + s, h + s, i & 1 ? a : b); } }
