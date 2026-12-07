/* SPDX-License-Identifier: MPL-2.0 */
/* The Garden page (HOME, third card): the Chladni garden, a round plate in a garden seen from above. garden.h holds the
 * state; this file reads the engine into it every 33 ms (draw_garden) and draws it with the vector kit (vec.c). Part of
 * the unity build, after pages.c and before ui.c.
 *
 * The picture is drawn in bands (pic_next), so its body is pure: it reads the state and the palette made before the bands
 * and writes pixels. Places are laid out on a 240-wide picture round the plate's middle: large type's shorter band takes
 * a smaller plate, never smaller shapes. Nothing is evaluated per pixel: the ground and the plate are spans, the plate's
 * waves are read at the seeds, and on a coarse polar grid for the nodal lines. */

#define GP_CX (120 * 16)                             /* the plate's middle and radius, the rim of lanterns (1/16 px) */
#define GP_CY (MAIN_H * 8)
#define GP_R ((int)((MAIN_H >> 1) - 9) * 16)
#define GP_RIM (GP_R + 3 * 16)
#define GN_R 12                                      /* the nodal lines' grid: rings, and places round each */
#define GN_A 64

_Static_assert(GD_N == NTRK, "a lantern and a bed for each instrument track");
_Static_assert(GN_A * 4 == 256, "the grid's places are whole turns of a byte");
static void say(const char *a, const char *b);

enum { GS_FLOWER, GS_ACID, GS_FERN, GS_BELL, GS_CHORD, GS_REED, GS_SPORE, GS_POM };
static const uint8_t GX_FLORA_SP[NFL_SRC] = {
    [FL_ANALOG] = GS_FLOWER, [FL_WT] = GS_FERN,    [FL_FM] = GS_BELL,
    [FL_CHORD]  = GS_CHORD,  [FL_MODAL] = GS_REED, [FL_SAMPLE] = GS_SPORE};
static uint8_t gx_species(const uint8_t *par)
{
    int eg = par[TP_ENGINE] % NENGINE;
    if (eg == EG_DRUMLINE)
        return GS_POM;
    if (eg == EG_MIDI)
        return GS_BELL;
    if (par[TP_E1] == FL_ANALOG && par[TP_FTYPE] == FT_ACID)
        return GS_ACID;
    return GX_FLORA_SP[par[TP_E1] % NFL_SRC];
}
/* a species' rosette: the turn between one dot and the next (256 to the turn; 98 is the golden angle) and how wide it spreads (of 16) */
static const uint8_t GX_ROSE[8][2] = {{98, 16}, {85, 14}, {98, 15}, {51, 13}, {64, 15}, {128, 12}, {98, 20}, {90, 10}};
/* the four seasons (a scene's number & 3: S1 spring .. S4 winter): the rim's tint, two petal colours, the ground, the stems */
static const uint16_t GX_SEASON[4][5] = {
    {RGB(120, 220, 110), RGB(250, 170, 205), RGB(255, 235, 245), RGB(40, 96, 48), RGB(90, 180, 90)},
    {RGB(240, 200, 80), RGB(252, 205, 70), RGB(250, 140, 50), RGB(70, 84, 30), RGB(120, 160, 60)},
    {RGB(240, 130, 50), RGB(235, 105, 45), RGB(205, 55, 60), RGB(92, 52, 24), RGB(150, 100, 50)},
    {RGB(150, 200, 250), RGB(190, 225, 255), RGB(200, 180, 250), RGB(52, 70, 100), RGB(150, 175, 205)}};

static gd_t gdn;
static uint32_t gdn_h;                               /* what the picture shows, as of the last step */
static uint16_t gdn_pk[GD_N];                        /* the loudest the meters read since the last step */
static uint8_t gdn_rr;                               /* the track whose patterns are hashed next */

static void garden_knob(int k, int32_t e)
{
    static const char *const NAME[4] = {"ENERGY", "EVOLVE", "PROG", "BLOOM"};
    uint8_t *v = k == 0 ? &pats.gen.energy : k == 1 ? &pats.gen.evolve : k == 2 ? &pats.gen.prog : &pats.gen.bloom;
    char s[16];
    if (k == 2) {
        *v = (uint8_t)clampi(*v + (e > 0 ? 1 : -1), 0, NPROG - 1);
        say(NAME[k], GEN_PROG_N[*v % NPROG]);
        return;
    }
    *v = (uint8_t)clampi(*v + (int)e * 2, 0, 127);
    s_cat(num_s(*v * 100u / 127u, s), "%");
    say(NAME[k], s);
}

/* ----------------------------------------------------------------- palette --- */
/* the channels turned one place (red, green, blue become green, blue, red), s/16 of the way: the hue glitch and a gene */
static uint16_t gx_hue(uint16_t c, unsigned s)
{
    if (!s)
        return c;
    return col_mix(c, (uint16_t)((c >> 5 & 63u) >> 1 << 11 | (c & 31u) << 6 | c >> 11), s);
}
typedef struct {
    uint16_t ink[GD_N], seed[GD_N], tint, rim, dim, moon, bg, petal[2], stem, ground[3], fog, plate[3];   /* the tracks' inks and their seeds', the season's
                                                      * tint, the rim, the moon's track, the moon, the ground (and the pools of light on it), the haze, two
                                                      * petals, the stems, the plate from its edge in */
    uint8_t sp[GD_N];                                /* each track's species */
} gp_t;
static uint16_t gx_c(uint16_t a, uint16_t b, unsigned n, unsigned k) { return gx_hue(col_mix(a, b, n), k); }
static void gx_palette(gp_t *p, unsigned hue)
{
    const theme_t *th = theme;
    const uint16_t *se = GX_SEASON[gdn.scene & 3u];
    unsigned k = hue + (gdn.gene[3] >> 8) * 3u / 255u;
    uint16_t tint = se[0], g0 = col_mix(th->bg, se[3], 7);
    for (int t = 0; t < GD_N; t++) {
        p->ink[t] = gx_c(th->ink[t], tint, 3, k);
        p->seed[t] = gx_c(th->ink[t], th->text, 8, k);
        p->sp[t] = gx_species(proj.trk[t].par);
    }
    p->tint = gx_hue(tint, k);
    p->rim = gx_c(th->dim, tint, 9, hue);
    p->dim = gx_c(th->dim, tint, 4, hue);
    p->moon = gx_c(th->text, tint, 2, hue);
    p->bg = gx_hue(th->bg, hue);
    p->petal[0] = gx_c(se[1], se[2], gd_hash(gdn.wseed, 0x30F1u) % 9u, k);
    p->petal[1] = gx_c(se[2], se[1], gd_hash(gdn.wseed, 0x30F2u) % 9u, k);
    p->stem = gx_hue(se[4], hue);
    p->ground[0] = gx_hue(g0, hue);
    p->ground[1] = gx_c(th->bg, se[3], 9, hue);
    p->ground[2] = gx_c(th->bg, se[3], 11, hue);
    p->fog = gx_c(g0, tint, 1 + (gdn.haze >> 6), hue);
    p->plate[0] = gx_c(th->panel, tint, 1, hue);
    p->plate[1] = gx_c(th->panel, tint, 2, hue);
    p->plate[2] = gx_c(th->panel2, tint, 3, hue);
}

/* --------------------------------------------------------------- the ground --- */
/* a place on the plate (a seed's radius and angle) on the picture (1/16 px) */
static void gx_at(unsigned r, unsigned a, int *x, int *y)
{
    int rad = (int)(gd_r8(r) * (unsigned)GP_R >> 8);
    *x = GP_CX + (rad * vec_cos(a << 8) >> 12);
    *y = GP_CY + (rad * vec_sin(a << 8) >> 12);
}

/* row y of the discs round the plate's middle, each smaller than the last (radii r[k], 1/16 px) in its colour c[k]: whole
 * pixels laid over one another, no blending */
static void gx_pool(int y, const int *r, const uint16_t *c, int n)
{
    int dy = y * 16 + 8 - GP_CY;
    for (int k = 0; k < n; k++)
        if (dy < r[k] && -dy < r[k]) {
            int half = (int)vec_isqrt((uint32_t)(r[k] * r[k] - dy * dy));
            vec_fill(y, (GP_CX - half) >> 4, (GP_CX + half) >> 4, c[k]);
        }
}
/* The ground and the light of the lanterns on it: the season's colour, brighter in pools round the plate, the haze (the
 * reverb) a wide mist over them. Flecks lie on it, the season's (petals, fireflies, leaves, snow), swaying with the wind. */
static void gx_ground(const gp_t *p, const gd_t *g)
{
    int pool[3] = {GP_RIM + 34 * 16, GP_RIM + 26 * 16, GP_RIM + 10 * 16}, first = g->haze > 7u ? 0 : 1, s = g->scene & 3,
        sway = (gd_sin((unsigned)(an.deco >> 4)) * g->wind) >> 9, clear = GP_RIM + 12 * 16;
    uint16_t col[3] = {p->fog, p->ground[1], p->ground[2]};
    for (int y = vec_lo(); y < vec_hi(); y++) {
        vec_fill(y, 0, 240, p->ground[0]);
        gx_pool(y, pool + first, col + first, 3 - first);
    }
    for (int k = 0; k < 40; k++) {
        uint32_t h = gd_hash(g->wseed, 0xF1ECu + (uint32_t)k);
        int x = (int)(h % 240u) * 16 + sway, y = (int)(h >> 12) % MAIN_H * 16 + 8, dx = x - GP_CX, dy = y - GP_CY;
        if (dx * dx + dy * dy < clear * clear)
            continue;
        for (int j = -1, bx = x + (dx > 0 ? 112 : -112); j < 2; j++)   /* a tuft of grass beside it, leaning downwind */
            vec_stroke(bx, y, bx + 36 * j + (sway >> 1), y - 88 + 24 * j * j, p->stem, 22, 0);
        vec_disc(x, y, s == 3 ? 12 + (int)(h >> 9 & 7u) : 10 + (int)(h >> 9 & 3u), h >> 8 & 1u ? p->petal[0] : p->petal[1],
                 s == 1 ? 20u + (h >> 4 & 7u) : 12u + (h >> 4 & 7u), s == 1);
    }
}

/* ---------------------------------------------------------------- the plate --- */
static void gx_plate(const gp_t *p)
{
    int r[3] = {GP_R, GP_R * 12 >> 4, GP_R * 7 >> 4};
    for (int y = vec_lo(); y < vec_hi(); y++)
        gx_pool(y, r, p->plate, 3);
    vec_arc(GP_CX, GP_CY, GP_R, 0, 256, p->rim, 26);
}

/* the waves' strengths on each ring, tabled for the sweep of the nodal lines */
typedef struct {
    int nk;
    uint8_t n[GD_NM], pa[GD_NM];
    int16_t rg[GD_NM][GN_R + 1];
    uint16_t cs[GD_NM];                              /* the ink of the track whose wave it is */
} gx_wv_t;
typedef struct { int16_t x, y; int32_t v; uint8_t k; } gx_vx_t;   /* a corner of the grid: where, what the plate does there, the wave that moves it most */

/* the corners of place j, ring 1 out to the rim */
static void gx_column(const gx_wv_t *w, int j, gx_vx_t *c)
{
    unsigned a = (unsigned)j * (256u / GN_A);
    int co = vec_cos((unsigned)j << 10), si = vec_sin((unsigned)j << 10), t[GD_NM];
    for (int k = 0; k < w->nk; k++)
        t[k] = gd_cos((unsigned)w->n[k] * a + w->pa[k]);
    for (int i = 1; i <= GN_R; i++) {
        int s = 0, best = 0, bk = 0, rad = i * GP_R / GN_R;
        for (int k = 0; k < w->nk; k++) {
            int q = w->rg[k][i] * t[k], aq = q < 0 ? -q : q;
            s += q;
            if (aq > best)
                best = aq, bk = k;
        }
        c[i].v = s, c[i].k = (uint8_t)bk;
        c[i].x = (int16_t)(GP_CX + (rad * co >> 12)), c[i].y = (int16_t)(GP_CY + (rad * si >> 12));
    }
}
/* where the values change sign between two corners, the crossing (linear between them) */
static int gx_cross(const gx_vx_t *a, const gx_vx_t *b, int *x, int *y)
{
    int t;
    if ((a->v < 0) == (b->v < 0))
        return 0;
    t = a->v * 256 / (a->v - b->v);
    *x = a->x + (b->x - a->x) * t / 256;
    *y = a->y + (b->y - a->y) * t / 256;
    return 1;
}
/* The lines where the plate does not move: the grid swept a place at a time, two places held, only the places the band can
 * hold made. Each wave's strength on a ring is made once, and a line is inked by the wave that moves the plate most where
 * it starts: the track that holds the plate there. */
static void gx_nodes(const gp_t *p, const gd_t *g, unsigned amps)
{
    gx_wv_t w;
    gx_vx_t col[2][GN_R + 1];
    int lo = vec_lo() * 16 - 48, hi = vec_hi() * 16 + 48, cur = 0, have = 0;
    unsigned core = 12u + (amps >> 5 > 14u ? 14u : amps >> 5);
    w.nk = 0;
    for (int k = 0; k < GD_NM; k++) {
        const gd_mode_t *q = &g->md[k];
        if (!q->amp)
            continue;
        w.n[w.nk] = q->n, w.pa[w.nk] = q->pa, w.cs[w.nk] = q->trk < GD_N ? p->ink[q->trk] : p->tint;
        for (int i = 1; i <= GN_R; i++)
            w.rg[w.nk][i] = (int16_t)(q->amp * gd_cos((unsigned)(q->m * (255 - i * 255 / GN_R)) >> 1) >> 7);
        w.nk++;
    }
    for (int j = 0; j < GN_A; j++) {
        int y0 = GP_CY + (GP_R * vec_sin((unsigned)j << 10) >> 12), y1 = GP_CY + (GP_R * vec_sin((unsigned)(j + 1) << 10) >> 12);
        const gx_vx_t *a = col[cur], *b = col[cur ^ 1];
        if (vec_max(vec_max(y0, y1), GP_CY) < lo || vec_min(vec_min(y0, y1), GP_CY) > hi) {
            have = 0;
            continue;
        }
        if (!have)
            gx_column(&w, j, col[cur]);
        gx_column(&w, j + 1, col[cur ^ 1]);
        for (int i = 1; i < GN_R; i++) {
            int x[4], y[4], n = 0;
            if ((a[i].v < 0) == (a[i + 1].v < 0) && (b[i].v < 0) == (b[i + 1].v < 0) && (a[i].v < 0) == (b[i].v < 0))
                continue;
            n += gx_cross(&a[i], &a[i + 1], &x[n], &y[n]);
            n += gx_cross(&a[i + 1], &b[i + 1], &x[n], &y[n]);
            n += gx_cross(&b[i + 1], &b[i], &x[n], &y[n]);
            n += gx_cross(&b[i], &a[i], &x[n], &y[n]);
            for (int e = 0; e + 1 < n; e += 2)
                vec_stroke(x[e], y[e], x[e + 1], y[e + 1], w.cs[a[i].k], core, 1);
        }
        cur ^= 1;
        have = 1;
    }
}

/* the seeds: a bright grain each, dimmed on a muted track's bed, one in flight with its tail toward the rim it came from */
static void gx_seeds(const gp_t *p, const gd_t *g)
{
    int lo = vec_lo() * 16 - 32, hi = vec_hi() * 16 + 32;
    for (int i = 0; i < GD_NS; i++) {
        int x, y, c, fly = gd_flying(g, i);
        if (gd_sr(g, i) == GD_OFF)
            continue;
        gx_at(gd_sr(g, i), gd_sa(g, i), &x, &y);
        if (y < lo || y >= hi)
            continue;
        c = (fly ? 32 : 24 + (i * 5 & 7)) * (288 - g->wilt[i & 7]) >> 8;
        if (fly)
            vec_disc(x + (vec_cos(gd_sa(g, i) << 8) >> 8), y + (vec_sin(gd_sa(g, i) << 8) >> 8), 8, p->seed[i & 7], 12, 0);
        vec_disc(x, y, 10, p->seed[i & 7], (unsigned)(c > 32 ? 32 : c), 0);
    }
}

/* A bloom, a flower: its stem rises from the seed that a nodal line rooted, bent a little and leaning downwind, to a head of
 * dots on a golden-angle rosette, the larger dots outward in the season's petals and a bright middle in the track's ink;
 * more of them and wider as it grows (g), its species' turn, the filter's opening its spread. Withering, its dots blow
 * away downwind. */
static void gx_bloom(const gp_t *p, const gd_t *g, int b)
{
    const gd_bloom_t *e = &g->bl[b];
    int i = e->i, t = i & 7, gv = e->g & 127, die = e->g >> 7, cx, cy, nf, nd, hx, hy, bend, d0,
        sway = (gd_sin((unsigned)(an.deco >> 3) + (unsigned)b * 21u) * g->wind) >> 10, stem = 24 + (gv * 9 >> 3),
        R = (176 + (g->gene[2] >> 8) * 3 / 8) * GX_ROSE[p->sp[t]][1] * (160 + g->cut[t]) / (16 * 224) * (gv + 80) / 207 * 3 >> 2;
    uint32_t h = gd_hash(g->wseed, (uint32_t)i + 0x70u);
    uint16_t pc[2] = {p->petal[0], col_mix(p->petal[1], p->ink[t], 6)};
    unsigned ang = h >> 8, div = (unsigned)GX_ROSE[p->sp[t]][0] * 256u + ((g->gene[1] >> 8) - 128u) * 2u;
    gx_at(gd_sr(g, i), gd_sa(g, i), &cx, &cy);
    hx = cx + sway, hy = cy - stem;
    if (hy + R + (die ? 80 : 16) < vec_lo() * 16 || cy + 16 < vec_lo() * 16 || hy - R - 16 > vec_hi() * 16)
        return;
    bend = ((int)(h >> 4 & 7u) - 3) * 6;
    if (!die) {
        vec_stroke(cx, cy, (cx + hx) / 2 + bend, (cy + hy) / 2, p->stem, 22, 0);
        vec_stroke((cx + hx) / 2 + bend, (cy + hy) / 2, hx, hy, p->stem, 22, 0);
    }
    vec_disc(cx, cy, 9, p->seed[t], die ? 12u : 26u, 0);
    if (!die)
        vec_disc(hx, hy, R * 3 / 4 + 32, pc[1], 6, 1);
    nf = (h % 3u == 0 ? 13 : h % 3u == 1 ? 21 : 28) * (192 + (g->gene[0] >> 9)) >> 8;
    nd = nf / 2 + (nf - nf / 2) * gv / 127;
    d0 = R * 8 / (16 + nf);
    for (int k = 0; k < nd; k++, ang += div) {
        int rk = R * (int)vec_isqrt((uint32_t)(2 * k + 1) * 32768u / (unsigned)nf) >> 8, x = hx + (rk * vec_cos(ang) >> 12),
            y = hy + (rk * vec_sin(ang) >> 12), al = 28;
        if (die) {
            x += (255 - g->wt) * (24 + (k * 37 & 31)) >> 4;
            y += (255 - g->wt) * (k & 7) >> 5;
            al = al * g->wt >> 8;
        }
        vec_disc(x, y, 8 + d0 * (nf + 2 * k) / (3 * nf), pc[k * 2 >= nd], (unsigned)al, 0);
    }
    if (!die)
        vec_disc(hx, hy, 12 + R / 6, p->seed[t], 32, 1);
}

/* ------------------------------------------------------------------- the rim --- */
/* light round a place: four dots one inside another, each adding a */
static void gx_halo(int x, int y, int r, uint16_t c, unsigned a)
{
    for (int k = 4; k; k--)
        vec_disc(x, y, r * k >> 2, c, a, 1);
}
static void gx_lantern(const gp_t *p, const gd_t *g, int t)
{
    unsigned an = (unsigned)(GD_LANTERN + 32 * t) << 8;
    int lv = g->lv[t] * (255 - g->wilt[t]) >> 8, s = 40 + (lv >> 3) + ((g->solo >> t & 1u) ? 12 : 0),
        x = GP_CX + (GP_RIM * vec_cos(an) >> 12), y = GP_CY + (GP_RIM * vec_sin(an) >> 12);
    if (y + s + 64 < vec_lo() * 16 || y - s - 64 > vec_hi() * 16)
        return;
    if (g->wilt[t] > 128) {
        vec_disc(x, y, s * 3 / 4, p->dim, 18, 0);
        return;
    }
    if (lv > 63)
        gx_halo(x, y, 72 + s, p->ink[t], (unsigned)lv >> 6);
    vec_disc(x, y, s * 3 / 4, p->ink[t], (unsigned)(14 + (lv * 18 >> 8)), 0);
    vec_disc(x, y, s / 3, p->seed[t], 32, 1);
}
/* the moon on the rim: a bright arc from the top, clockwise, as far as the master level, the moon at its end */
static void gx_moon(const gp_t *p, const gd_t *g)
{
    unsigned m = g->lv[GD_N], an = (192u + m) << 8;
    int x = GP_CX + (GP_RIM * vec_cos(an) >> 12), y = GP_CY + (GP_RIM * vec_sin(an) >> 12);
    vec_arc(GP_CX, GP_CY, GP_RIM, 0, 256, p->dim, 12);
    if (m)
        vec_arc(GP_CX, GP_CY, GP_RIM, 192, m, p->moon, 28);
    gx_halo(x, y, 100, p->moon, 2 + (m >> 6));
    vec_disc(x, y, 36, p->moon, 32, 0);
}

/* ----------------------------------------------------------------- the glitch --- */
static void gx_shift(uint16_t *row, int dx, int ch)
{
    uint16_t t[240];
    memcpy(t, row, sizeof t);
    for (int x = 0; x < 240; x++) {
        int r = clampi(x - dx - ch, 0, 239), g = clampi(x - dx, 0, 239), b = clampi(x - dx + ch, 0, 239);
        row[x] = (uint16_t)((t[r] & 0x00F8u) | (t[g] & 0xE007u) | (t[b] & 0x1F00u));
    }
}
static void gx_glitch(int kind, unsigned amt, uint32_t ks)
{
    int y0 = vec_lo(), y1 = vec_hi();
    if (kind == GK_TEAR) {                           /* three strips of rows torn sideways, the colours split */
        for (int k = 0; k < 3; k++) {
            uint32_t h = gd_hash(ks, (uint32_t)k);
            int ys = (int)(h % (uint32_t)(MAIN_H - 6)), n = 3 + (int)(h >> 8) % 4, dx = (int)(amt * (3u + (h >> 16) % 12u) / 255u),
                ch = (int)(amt * 3u / 255u);
            for (int y = ys < y0 ? y0 : ys; y < ys + n && y < y1; y++)
                gx_shift(vec_row(y), h >> 12 & 1u ? dx : -dx, ch);
        }
    } else if (kind == GK_FOLD) {                    /* the middle mirrored, widening to the whole left half */
        int w = (int)(120u * amt / 255u);
        for (int y = y0; y < y1; y++) {
            uint16_t *row = vec_row(y);
            for (int x = 120 - w; x < 120; x++)
                row[x] = row[239 - x];
        }
    } else if (kind == GK_DERES) {                   /* blocks up to six pixels: sixty rows split into whole blocks */
        int bs = 1 + (int)(amt * 5u / 255u);
        if (bs > 1)
            for (int r = cv_y0; r < cv_y1; r += bs) {
                uint16_t *row = &cv_px[(uint32_t)r * cv_w];
                for (int x = 0; x < 240; x += bs)
                    for (int k = 1; k < bs && x + k < 240; k++)
                        row[x + k] = row[x];
                for (int k = 1; k < bs && r + k < cv_y1; k++)
                    memcpy(&cv_px[(uint32_t)(r + k) * cv_w], row, 240 * sizeof row[0]);
            }
    }
}

/* the whole picture, back to front: the ground, the plate, nodal lines, ripples, seeds, flowers, the rim */
static void gx_draw(const gp_t *p, const gd_t *g)
{
    unsigned amps = gd_strength(g);
    gx_ground(p, g);
    gx_plate(p);
    if (amps)
        gx_nodes(p, g, amps);
    for (int j = 0; j < GD_NR; j++)
        if (g->rp[j].amp && g->rp[j].age * GP_R * 37 >> 13 > 16)
            vec_arc(GP_CX, GP_CY, g->rp[j].age * GP_R * 37 >> 13, 0, 256, p->tint, (unsigned)(g->rp[j].amp * (255 - g->rp[j].age) >> 12));
    gx_seeds(p, g);
    for (int b = 0; b < GD_NB; b++)
        if (g->bl[b].g)
            gx_bloom(p, g, b);
    gx_moon(p, g);
    for (int t = 0; t < GD_N; t++)
        gx_lantern(p, g, t);
}

/* ---------------------------------------------------------------- the page --- */
/* a pattern's settings and the bytes of its step pages, not which pages hold them (the allocator's choice: a copy or an
 * undo of the same song must grow the same garden) */
static uint32_t hash_pat_steps(uint32_t h, const tpat_t *tp)
{
    tpat_t own = *tp;
    memset(own.pg, 0, sizeof own.pg);
    h = hash_pat(h, &own);
    for (int q = 0; q < NQUART; q++) {
        const uint32_t *w;
        if (!tp->pg[q])
            continue;
        w = (const uint32_t *)(const void *)&pats.page[tp->pg[q] - 1];
        h = hash_u(h, (uint32_t)q);
        for (uint32_t i = 0; i < sizeof(page_t) / 4u; i++)
            h = hash_u(h, w[i]);
    }
    return h;
}
static void garden_feed(int t)                       /* one track's patterns + generative state into the seed */
{
    const tpat_t *tp = tpat(t);
    int alive = pats.gen.trk[t].mode != GEN_OFF;
    uint32_t ph = hash_pat_steps(2166136261u, tp);
    if (pats.gen.trk[t].mode != GEN_OFF)
        ph ^= (uint32_t)pats.gen.trk[t].mode * 2654435761u ^ pats.gen.trk[t].seed;
    for (int s = 0; s < NSTEP && !alive; s++)
        alive = cell_on(tp, t, s);
    gd_seed_feed(&gdn, t, ph, alive, garden_seed);
}

/* the notes a track just started (MIDI, up to four): the keys held, else the step's last; a kit's sounds, each a note of its own pitch class */
static int garden_notes(int t, uint8_t *o)
{
    const player_t *pl = &seq.player[t];
    const seq_trk_t *s = &seq.t[t];
    int n = 0;
    if (proj.trk[t].par[TP_ENGINE] % NENGINE == EG_DRUMLINE) {
        uint32_t m = (kit_mask(pat_st(&pats, tpat(t), eng_step[t] % NSTEP)) | pl->drums_down) & KIT_ALL;
        for (int k = 0; k < NDRUM && n < 2; k++)
            if (m >> k & 1u)
                o[n++] = (uint8_t)(28 + 7 * k);
        return n;
    }
    for (int k = 0; pl->nphys && k < 128 && n < 4; k++)
        if (pl->phys[k >> 5] >> (k & 31) & 1u)
            o[n++] = (uint8_t)k;
    for (int k = 0; !n && k < s->nlast && k < 4; k++)
        o[n++] = s->last_note[k];
    return n;
}
static int garden_send(int t, int k)                 /* track t's send k (0..127), as it plays now */
{
    int p = k ? TP_SEND2 : TP_SEND1, v = engine_live(t, p);
    return v >= 0 ? v : proj.trk[t].par[p];
}
static void garden_gather(gd_in_t *in, uint32_t now)
{
    unsigned top = 0;
    memset(in, 0, sizeof *in);
    for (int t = 0; t < GD_N; t++) {
        int cut = engine_live(t, TP_CUT), pan = engine_live(t, TP_PAN),
            lv = gdn_pk[t] ? (int)((lin_db((float)gdn_pk[t] * (1.0f / 16383.5f)) + 45.0f) * (255.0f / 36.0f)) : 0;
        lv = clampi(lv, 0, 255);
        in->hit[t] = eng_hit[t];
        in->vel[t] = eng_hit_vel[t];
        in->lvl[t] = (uint8_t)lv;
        in->cut[t] = (uint8_t)clampi((cut >= 0 ? cut : proj.trk[t].par[TP_CUT]) + ((pats.gen.bloom * 48) >> 7), 0, 127);
        in->pan[t] = (int8_t)((pan >= 0 ? pan : proj.trk[t].par[TP_PAN]) - 64);
        if (eng_hit[t] != gdn.seen[t])
            in->nn[t] = (uint8_t)garden_notes(t, in->note[t]);
        top = (unsigned)lv > top ? (unsigned)lv : top;
    }
    for (int k = 0; k < 2; k++) {                    /* the two effects: what they are decides what they show */
        const uint8_t *par = proj.trk[AUX_FX1 + k].par;
        const uint16_t *sl = TP_SLOT[0];
        int ef = par[sl[SL_EF]] % NEF, ret = par[sl[SL_MIX]] * 2, send = 0;
        for (int t = 0; t < GD_N; t++) {
            int s = garden_send(t, k);
            send = seq.mute >> t & 1u || send > s ? send : s;
        }
        if (ef == EF_DELAY && !in->dms) {
            int halves;
            in->dms = (uint16_t)(efx_delay_secs(par[sl[SL_K1]], par[sl[SL_X1]], seq_tempo(&seq), engine_delay_len(AUX_FX1 + k, 0), &halves) * 1000.0f);
            in->dfb = (uint8_t)(fx_delay_fb(par[sl[SL_K2]]) * 255.0f);
            for (int t = 0; t < GD_N; t++)
                in->dsend[t] = (uint8_t)(garden_send(t, k) * ret >> 7);
        } else if (ef == EF_REVERB || ef == EF_CHORUS || ef == EF_JUNO || ef == EF_PHASER || ef == EF_UNIVIBE) {
            uint8_t *to = ef == EF_REVERB ? &in->rev : &in->cho;
            *to = (uint8_t)(ret * send >> 7 > *to ? ret * send >> 7 : *to);
        }
    }
    in->mute = (uint8_t)seq.mute;
    in->solo = (uint8_t)ui.solo;
    in->playing = seq.playing != 0;
    in->still = an.still;
    in->level = garden_glitch;
    in->master = (uint8_t)top;
    in->vcap = eng_voices_max;
    in->scene = (uint8_t)seq.scene;
    in->energy = pats.gen.energy;
    in->evolve = pats.gen.evolve;
    in->bloom = pats.gen.bloom;
    in->nchord = pats.gen.prog != HP_MANUAL;
    for (int k = 0; in->nchord && k < 4; k++)
        in->chord[k] = (uint8_t)(seq.brain_chord >> (8 * k));
    in->now = now;
    in->step = seq.step_tick;
}
/* a tag in the picture's top corners (the chord's name, the history's place): the text on a dimmed box, from x or ending at it */
static void gx_tag(const gp_t *p, int x, int right, const char *s, uint16_t k)
{
    int w = text_w(&FONT_XS, s) + 10, x0 = right ? x - w : x;
    for (int y = 3; y < 17; y++)
        vec_fill(y, x0, x0 + w, col_mix(p->ground[0], p->bg, 11));
    cv_text(x0 + 5, 3, &FONT_XS, s, k);
}
static void draw_garden(void)
{
    uint32_t now = an.now, deco = an.deco;
    int fresh = !gdn.started || now - gdn.last > MV_GAP_MS;
    gp_t pal;
    if (fresh) {                                     /* the page opens (or comes back after a gap): the whole seed, and the beds are sown */
        memset(&gdn, 0, sizeof gdn);
        memset(gdn_pk, 0, sizeof gdn_pk);
        for (int t = 0; t < GD_N; t++)
            garden_feed(t);
        gdn_rr = 0;
    }
    for (int t = 0; t < GD_N; t++)
        gdn_pk[t] = ui_peak[t] > gdn_pk[t] ? ui_peak[t] : gdn_pk[t];
    if (fresh || now - gdn.last >= GD_TICK_MS) {     /* the state moves every 33 ms, and so does the picture */
        uint32_t h = 2166136261u;
        gd_in_t in;
        if (!fresh) {
            garden_feed(gdn_rr);
            gdn_rr = (uint8_t)((gdn_rr + 1u) % GD_N);
        }
        garden_gather(&in, now);
        gd_step(&gdn, &in);
        memset(gdn_pk, 0, sizeof gdn_pk);
        h = hash_u(h, (uint32_t)an.still | (uint32_t)LARGE << 1 | (uint32_t)pats.gen.prog << 8 |
                      (uint32_t)(pats.gen.prog ? seq.brain_chord : 0u));
        h = hash_u(h, (uint32_t)pats.gen.energy | (uint32_t)pats.gen.bloom << 8 |
                      (uint32_t)gen_hist.count << 16 | (uint32_t)gen_hist.cursor << 24);
        for (int t = 0; t < GD_N; t++)
            h = hash_u(h, (uint32_t)gx_species(proj.trk[t].par) | (uint32_t)(pats.gen.trk[t].mode != GEN_OFF) << 4 |
                              (uint32_t)seq.gen[t].snap_valid << 5);
        gdn_h = gd_sig(&gdn, h, deco);
    }
    if (!begin_main(gdn_h))
        return;
    gx_palette(&pal, gdn.g_kind == GK_HUE ? gdn.g_amt * 9u / 255u : 0u);
    MAIN_BANDS {
        gx_draw(&pal, &gdn);
        if (gdn.g_kind)
            gx_glitch(gdn.g_kind, gdn.g_amt, gd_hash(gdn.wseed, gdn.g_t0 + (deco >> 7)));
        if (pats.gen.prog != HP_MANUAL && cv_y0 == 0) {
            char ch[16];
            seq_gen_chord_name(&seq, ch);
            if (ch[0])
                gx_tag(&pal, 6, 0, ch, K_TEXT);
        }
        if (gen_hist.count > 0 && cv_y0 == 0) {
            char hb[12], *e;
            e = num_s((uint32_t)gen_hist.cursor + 1u, s_cat(hb, "H"));
            num_s(gen_hist.count, s_cat(e, "/"));
            gx_tag(&pal, 234, 1, hb, gen_hist.cursor + 1u < gen_hist.count ? K_NOW : K_DIM);
        }
    }
}
