/* SPDX-License-Identifier: MPL-2.0 */
/* The Garden page (HOME, third card): SoundPlant Band RPG — 8 dynamic track bards fighting endless waves across 6
 * structurally unique worlds, with adaptive real-DPS pacing, Party REPEL counter-waves, 7 stackable visual relics,
 * infinite 3-byte big-number scaling, and 1-3x slot-machine chest rolls.
 *
 * garden.h holds pure integer state; this file gathers engine telemetry every 33 ms (draw_garden) and draws the 240x120
 * (240x82 Large Type) frame in 60-row bands (MAIN_BANDS). Pure band rendering: zero state mutation during draw. */

_Static_assert(GD_N == NTRK, "one bard per instrument track");
static void say(const char *a, const char *b);

/* ---- Sprite IDs in RPG1 (tools/gen_rpg.py) ---- */
#define RPG_SPR_HERO(cls, pose) ((cls) * 2 + (pose)) /* 0..15: 16x16 */
#define RPG_SPR_EN(kind, fr) (16 + (kind) * 2 + (fr))/* 16..21: 16x12 */
#define RPG_SPR_BOSS(fr) (22 + (fr))                 /* 22..23: 22x18 */
#define RPG_SPR_CROWN 24                             /* 6x4 */
#define RPG_SPR_CHEST 25                             /* 10x7 */
#define RPG_SPR_CHEST_OPEN 26                        /* 10x7 */
#define RPG_SPR_PALM 27                              /* 14x14 */
#define RPG_SPR_TREE 28                              /* 20x24: Deepwood tree + bush + mushroom */
#define RPG_SPR_BOAT 29                              /* 14x12: Coral Coast sailboat */
#define RPG_SPR_HOUSE 30                             /* 32x30: Lantern City half-timbered townhouse */
#define RPG_SPR_SPIRE 31                             /* 20x32: Lantern City castle spire */
#define RPG_SPR_CLOUD 32                             /* 24x10: River Valley / Astral fluffy cloud */
#define RPG_SPR_CRYSTAL 33                           /* 8x8: Magma Forge glowing crystal cluster */
#define RPG_SPR_PALACE 34                            /* 24x26: Astral floating island palace */
#define RPG_SPR_CAMP 35                              /* 12x8: Cozy campfire */

/* Dynamic bard class mapped from each track's engine / Flora synth type */
static uint8_t gx_bard_cls(const uint8_t *par)
{
    static const uint8_t FL_CLS[NFL_SRC] = {
        [FL_ANALOG] = GD_CLS_ANALOG, [FL_WT] = GD_CLS_WT, [FL_FM] = GD_CLS_FM,
        [FL_CHORD] = GD_CLS_CHORD, [FL_MODAL] = GD_CLS_MODAL, [FL_SAMPLE] = GD_CLS_SAMPLE};
    int eg = par[TP_ENGINE] % NENGINE;
    if (eg == EG_DRUMLINE) return GD_CLS_DRUM;
    if (eg == EG_MIDI) return GD_CLS_FM;
    if (par[TP_E1] == FL_ANALOG && par[TP_FTYPE] == FT_ACID) return GD_CLS_ACID;
    return FL_CLS[par[TP_E1] % NFL_SRC];
}

static gd_t gdn;
static uint32_t gdn_h;
static uint16_t gdn_pk[GD_N];
static uint8_t gdn_rr;

static void garden_knob(int k, int32_t e)
{
    static const char *const NAME[4] = {"ENERGY", "POCKET", "PROG", "BLOOM"};
    char s[16];
    if (k == 2) {
        pats.gen.prog = (uint8_t)clampi((int)pats.gen.prog + (e > 0 ? 1 : -1), 0, NPROG - 1);
        say(NAME[k], GEN_PROG_N[pats.gen.prog % NPROG]);
        return;
    }
    if (k == 1) {
        int pk = clampi(gen_pocket_val(GEN_POCKET(pats.gen)) + (int)e * 2, 1, 127);
        GEN_POCKET(pats.gen) = (uint8_t)pk;
        s_cat(num_s((uint32_t)pk * 100u / 127u, s), "%");
        say(NAME[k], s);
        return;
    }
    uint8_t *v = k == 0 ? &pats.gen.energy : &pats.gen.bloom;
    *v = (uint8_t)clampi(*v + (int)e * 2, 0, 127);
    s_cat(num_s(*v * 100u / 127u, s), "%");
    say(NAME[k], s);
}

/* ---- 16-bit RGB565 compact non-inline drawing primitives (band-clipped to [vec_lo, vec_hi)) ---- */
#define GX_NI __attribute__((noinline))
static GX_NI void gx_px(int x, int y, uint16_t c)
{
    uint16_t *row;
    if ((unsigned)x >= 240u || !(row = vec_row(y)))
        return;
    row[x] = swap16(c);
}
static GX_NI void gx_pxa(int x, int y, uint16_t c, unsigned a, int add)
{
    uint16_t *row;
    if (!a || (unsigned)x >= 240u || !(row = vec_row(y)))
        return;
    if (!add && a >= 32u) { row[x] = swap16(c); return; }
    vec_px(&row[x], vec_sp(c), a > 32u ? 32u : a, add);
}
#define gx_blend(x, y, c, a) gx_pxa((x), (y), (c), (a), 0)
#define gx_add(x, y, c, a) gx_pxa((x), (y), (c), (a), 1)
static GX_NI void gx_rect(int x, int y, int w, int h, uint16_t c)
{
    int y0 = vec_max(y, vec_lo()), y1 = vec_min(y + h, vec_hi());
    for (int j = y0; j < y1; j++)
        vec_fill(j, x, x + w, c);
}
static GX_NI void gx_rect_a(int x, int y, int w, int h, uint16_t c, unsigned a, int add)
{
    int y0 = vec_max(y, vec_lo()), y1 = vec_min(y + h, vec_hi()), x0 = vec_max(x, 0), x1 = vec_min(x + w, 240);
    uint32_t cs = vec_sp(c);
    for (int j = y0; j < y1; j++) {
        uint16_t *row = vec_row(j);
        for (int i = x0; i < x1; i++)
            vec_px(&row[i], cs, a, add);
    }
}
#define gx_rect_blend(x, y, w, h, c, a) gx_rect_a((x), (y), (w), (h), (c), (a), 0)
#define gx_rect_add(x, y, w, h, c, a) gx_rect_a((x), (y), (w), (h), (c), (a), 1)
static GX_NI uint16_t gx_mix(uint16_t a, uint16_t b, unsigned t) { return col_mix(a, b, t); }
static GX_NI int gx_par(int base, int sc, int pct, int span, int off)
{
    int shift = (int)(((uint32_t)sc * (uint32_t)pct / 100u) % (uint32_t)span);
    int r = (base - shift) % span;
    return (r < 0 ? r + span : r) - off;
}
static GX_NI void gx_vgrad(int y0, int y1, uint16_t c0, uint16_t c1)
{
    int span = y1 - y0, a = vec_max(y0, vec_lo()), b = vec_min(y1, vec_hi());
    if (span < 1) span = 1;
    for (int y = a; y < b; y++)
        vec_fill(y, 0, 240, gx_mix(c0, c1, (unsigned)((y - y0) * 16 / span)));
}
static GX_NI void gx_band(int y, int h, uint16_t c) { gx_rect(0, y, 240, h, c); }
static GX_NI void gx_disc(int cx, int cy, int r, uint16_t c0, uint16_t c1, uint16_t c2)
{
    int r2 = r * r, t = r >> 2;
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++)
            if (dx * dx + dy * dy <= r2)
                gx_px(cx + dx, cy + dy, dy < -t ? c0 : dy < t ? c1 : c2);
}
static GX_NI void gx_line(int x0, int y0, int x1, int y1, uint16_t c, int add, unsigned a)
{
    int dx = gd_abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -gd_abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
    if (vec_max(y0, y1) < vec_lo() || vec_min(y0, y1) >= vec_hi())
        return;
    for (int n = 0; n < 300; n++) {
        gx_pxa(x0, y0, c, a, add);
        if (x0 == x1 && y0 == y1) break;
        {
            int e2 = err * 2;
            if (e2 >= dy) err += dy, x0 += sx;
            if (e2 <= dx) err += dx, y0 += sy;
        }
    }
}
static GX_NI void gx_glow(int cx, int cy, int r, uint16_t c, unsigned peak)
{
    int y0 = vec_max(cy - r, vec_lo()), y1 = vec_min(cy + r + 1, vec_hi());
    int r2 = r * r;
    uint32_t cs = vec_sp(c);
    if (y0 >= y1 || cx + r < 0 || cx - r >= 240 || r <= 0)
        return;
    for (int y = y0; y < y1; y++) {
        uint16_t *row = vec_row(y);
        int dy = y - cy, x0 = vec_max(cx - r, 0), x1 = vec_min(cx + r + 1, 240);
        for (int x = x0; x < x1; x++) {
            int dx = x - cx, d2 = dx * dx + dy * dy;
            if (d2 <= r2) {
                unsigned a = peak * (unsigned)(r2 - d2) / (unsigned)(r2 + 1);
                if (a) vec_px(&row[x], cs, a, 1);
            }
        }
    }
}
static GX_NI void gx_shadow(int cx, int cy, int rx, int ry)
{
    gx_rect_blend(cx - rx, cy, rx * 2 + 1, ry, RGB(4, 4, 12), 14);
    gx_rect_blend(cx - rx + 2, cy - 1, rx * 2 - 3, ry + 2, RGB(4, 4, 12), 10);
}
static GX_NI void gx_ring(int cx, int cy, int r, uint16_t c, unsigned a, int sq)
{
    int ry = (r * sq) >> 4, step;
    if (cy + ry < vec_lo() || cy - ry >= vec_hi() || r < 1)
        return;
    step = r > 18 ? 6 : r > 8 ? 10 : 16;
    for (unsigned ang = 0; ang < 256u; ang += (unsigned)step) {
        int px = cx + ((r * gd_cos(ang)) >> 7);
        int py = cy + (((r * gd_sin(ang)) >> 7) * sq >> 4);
        gx_add(px, py, c, a);
    }
}
static GX_NI void gx_hitstar(int cx, int cy, int r, uint16_t c, int diag)
{
    if (diag) {
        gx_line(cx - r, cy - r, cx + r, cy + r, c, 1, 28);
        gx_line(cx - r, cy + r, cx + r, cy - r, c, 1, 28);
    } else {
        gx_rect_add(cx - r, cy, r * 2 + 1, 1, c, 28);
        gx_rect_add(cx, cy - r, 1, r * 2 + 1, c, 28);
    }
    gx_rect(cx - 1, cy - 1, 2, 2, RGB(255, 255, 255));
}
static GX_NI void gx_note(int x, int y, uint16_t c)
{
    gx_rect(x + 2, y, 1, 4, c);
    gx_rect(x, y + 3, 3, 2, c);
    gx_px(x + 3, y, c);
}

/* ---- Compact 3x5 micro pixel font (15 bits per glyph in uint16_t; works even without res.bin!) ---- */
#define G5(a,b,c,d,e) ((uint16_t)((a) | (b) << 3 | (c) << 6 | (d) << 9 | (e) << 12))
static uint16_t gx_glyph35(char ch)
{
    static const uint16_t DIG[10] = {
        G5(7,5,5,5,7), G5(2,6,2,2,7), G5(7,1,7,4,7), G5(7,1,7,1,7), G5(5,5,7,1,1),
        G5(7,4,7,1,7), G5(7,4,7,5,7), G5(7,1,2,2,2), G5(7,5,7,5,7), G5(7,5,7,1,7)};
    static const uint16_t LET[26] = {
        G5(2,5,7,5,5), G5(6,5,6,5,6), G5(7,4,4,4,7), G5(6,5,5,5,6), G5(7,4,6,4,7),
        G5(7,4,6,4,4), G5(7,4,5,5,7), G5(5,5,7,5,5), G5(7,2,2,2,7), G5(1,1,1,5,7),
        G5(5,5,6,5,5), G5(4,4,4,4,7), G5(5,7,7,5,5), G5(6,5,5,5,5), G5(7,5,5,5,7),
        G5(7,5,7,4,4), G5(7,5,5,7,1), G5(6,5,6,5,5), G5(7,4,7,1,7), G5(7,2,2,2,2),
        G5(5,5,5,5,7), G5(5,5,5,5,2), G5(5,5,7,7,5), G5(5,5,2,5,5), G5(5,5,2,2,2), G5(7,1,2,4,7)};
    static const char SYMC[8] = "+-.!/:*";
    static const uint16_t SYMG[7] = {G5(0,2,7,2,0), G5(0,0,7,0,0), G5(0,0,0,0,2), G5(2,2,2,0,2), G5(1,1,2,4,4), G5(0,2,0,2,0), G5(0,5,2,5,0)};
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
    if (ch >= '0' && ch <= '9') return DIG[ch - '0'];
    if (ch >= 'A' && ch <= 'Z') return LET[ch - 'A'];
    for (int i = 0; i < 7; i++) if (SYMC[i] == ch) return SYMG[i];
    return 0;
}
#undef G5

/* Micro text with optional vertical clip [cy0, cy1) (single-pass crisp drop shadow for compact flash) */
static GX_NI void gx_micro_clip(int x, int y, const char *s, uint16_t c, int cy0, int cy1)
{
    int lo = vec_max(vec_lo(), cy0), hi = vec_min(vec_hi(), cy1);
    if (y + 6 < lo || y >= hi)
        return;
    for (; *s; s++, x += 4) {
        uint16_t g = gx_glyph35(*s);
        if (!g) continue;
        for (int r = 0; r < 5; r++) {
            int py = y + r;
            unsigned row = (g >> (r * 3)) & 7u;
            if (!row) continue;
            for (int col = 0; col < 3; col++)
                if (row >> (2 - col) & 1u) {
                    if (py + 1 >= lo && py + 1 < hi) gx_px(x + col + 1, py + 1, RGB(6, 7, 16));
                    if (py >= lo && py < hi) gx_px(x + col, py, c);
                }
        }
    }
}
static void gx_micro(int x, int y, const char *s, uint16_t c) { gx_micro_clip(x, y, s, c, 0, 240); }

/* ---- 4-bpp Sprite Blitter from RPG1 resource section (with graceful fallback if res.bin missing) ---- */
static const uint8_t *gx_rpg;
static uint32_t gx_rpg_len;
static GX_NI void gx_blit(int id, int dx, int dy, const uint16_t *pal, int flip, uint16_t flash_c)
{
    uint16_t off, cnt;
    int w, h, y0, y1, stride;
    const uint8_t *px;
    if (!gx_rpg || gx_rpg_len < 4u) {
        gx_rect(dx + 1, dy + 1, 10, 10, flash_c ? flash_c : pal[3]);
        return;
    }
    cnt = res_rd16(gx_rpg);
    if (id < 0 || id >= cnt || (uint32_t)(4 + id * 4 + 4) > gx_rpg_len)
        return;
    off = res_rd16(gx_rpg + 4 + id * 4);
    w = gx_rpg[4 + id * 4 + 2], h = gx_rpg[4 + id * 4 + 3];
    stride = (w + 1) >> 1;
    if ((uint32_t)off + (uint32_t)(stride * h) > gx_rpg_len)
        return;
    y0 = vec_max(0, vec_lo() - dy);
    y1 = vec_min(h, vec_hi() - dy);
    if (y0 >= y1 || dx + w <= 0 || dx >= 240)
        return;
    px = gx_rpg + off;
    {
        uint16_t fw = swap16(flash_c);
        for (int y = y0; y < y1; y++) {
            uint16_t *row = vec_row(dy + y);
            const uint8_t *sr = px + y * stride;
            for (int x = 0; x < w; x++) {
                int sx = flip ? (w - 1 - x) : x;
                int tx = dx + x;
                unsigned idx;
                if ((unsigned)tx >= 240u) continue;
                idx = (sx & 1) ? (sr[sx >> 1] >> 4) : (sr[sx >> 1] & 15u);
                if (!idx || idx > 9u) continue;
                row[tx] = flash_c ? fw : swap16(pal[idx]);
            }
        }
    }
}
static GX_NI void gx_spr(int id, int dx, int dy, const uint16_t *pal) { gx_blit(id, dx, dy, pal, 0, 0); }

/* ---- Smooth 32-step cyclic Magenta -> Violet -> Cyan -> Turquoise gradient LUT (zero flicker!) ---- */
static GX_NI uint16_t gx_grad(int pos)
{
    static const uint16_t STOPS[4] = {RGB(255, 72, 208), RGB(189, 90, 255), RGB(32, 220, 255), RGB(40, 255, 178)};
    unsigned p = (unsigned)(pos & 31);
    unsigned s = p >> 3, f = (p & 7u) << 1;
    return gx_mix(STOPS[s], STOPS[(s + 1u) & 3u], f);
}

/* ---- Color helpers & palettes ---- */
static GX_NI uint16_t gx_col_of(const theme_t *th, int col_id)
{
    if (col_id >= 0 && col_id < GD_N) return th->ink[col_id];
    if (col_id == 8) return RGB(255, 236, 96);       /* crit gold */
    if (col_id == 9) return RGB(86, 248, 255);       /* parry / repel cyan */
    if (col_id == 10) return RGB(255, 196, 96);      /* clash amber */
    return RGB(255, 255, 255);
}

static GX_NI void gx_unit_pal(uint16_t pal[10], uint16_t ink, uint16_t c7, uint16_t c8, int en)
{
    pal[0] = 0;
    pal[1] = RGB(7, 8, 18);
    pal[2] = gx_mix(ink, RGB(6, 6, 15), en ? 10 : 9);
    pal[3] = ink;
    pal[4] = gx_mix(ink, RGB(255, 255, 255), 8);
    pal[5] = en ? RGB(255, 230, 190) : RGB(248, 214, 184);
    pal[6] = en ? RGB(255, 252, 220) : RGB(255, 255, 255);
    pal[7] = c7;
    pal[8] = c8;
    pal[9] = RGB(190, 204, 232);
}

static const uint16_t GX_EN_INK[GD_NWORLD][3] = {
    {RGB(255, 84, 150), RGB(188, 96, 255), RGB(88, 240, 164)},
    {RGB(255, 104, 76), RGB(56, 232, 255), RGB(255, 210, 64)},
    {RGB(255, 146, 64), RGB(244, 76, 144), RGB(116, 196, 255)},
    {RGB(92, 228, 156), RGB(64, 196, 255), RGB(255, 168, 72)},
    {RGB(255, 196, 58), RGB(255, 64, 84), RGB(206, 86, 255)},
    {RGB(72, 244, 255), RGB(255, 84, 224), RGB(255, 228, 108)},
};
static const uint16_t GX_W_ACCENT[GD_NWORLD] = {
    RGB(76, 255, 176), RGB(64, 242, 255), RGB(255, 214, 96),
    RGB(88, 236, 255), RGB(255, 168, 56), RGB(128, 236, 255)};
static const char *const GX_BOSS_NAME[GD_NWORLD] = {"ANCIENT ENT", "REEF WYRM", "CLOCK KING", "RIVER HYDRA", "MAGMA TITAN", "VOID SERAPH"};
static const char *const GX_REL_NAME[GR_N] = {"ORBIT BLADES", "SYNTH FAIRY", "SKY THUNDER", "SOLAR RING", "MULTISHOT +1", "CRIT NOVA", "ECHO PHANTOM"};
static const uint16_t GX_REL_COL[GR_N] = {
    RGB(64, 236, 255), RGB(255, 112, 232), RGB(255, 236, 96), RGB(255, 146, 56),
    RGB(255, 224, 72), RGB(166, 255, 92), RGB(189, 112, 255)};

static void gx_bard_pal(uint16_t pal[10], uint16_t ink, unsigned tier)
{
    static const uint16_t MET[4] = {RGB(224, 168, 86), RGB(150, 232, 255), RGB(255, 228, 92), RGB(255, 130, 255)};
    gx_unit_pal(pal, ink, MET[tier > 3u ? 3u : tier], gx_mix(RGB(255, 226, 120), ink, 7), 0);
}
static void gx_enemy_pal(uint16_t pal[10], int world, int kind)
{
    int w = world % GD_NWORLD;
    gx_unit_pal(pal, GX_EN_INK[w][kind == EN_BOSS ? 0 : kind % 3], RGB(128, 136, 174), GX_W_ACCENT[w], 1);
}

/* ---- 3-stop sky helper (band clipped) ---- */
static GX_NI void gx_sky3(int hy, uint16_t c0, uint16_t c1, uint16_t c2)
{
    int mid = hy >> 1;
    if (mid < 1) mid = 1;
    gx_vgrad(0, mid, c0, c1);
    gx_vgrad(mid, hy, c1, c2);
}

/* Compact terrain silhouette strip (replaces 7 bespoke x=0..240 loops across worlds) */
static GX_NI void gx_wave(int y_base, int sc, int pct, int mode, int base_h, int edge_h, uint16_t c0, uint16_t c1)
{
    int sh = (int)(((uint32_t)sc * (uint32_t)pct) / 100u);
    for (int x = 0; x < 240; x++) {
        int wx = x + sh, h;
        if (mode == 0 || mode == 5) h = base_h + (gd_abs(gd_sin((unsigned)wx * (mode ? 3u : 2u))) >> 4);
        else if (mode == 1 || mode == 3) h = base_h + (gd_sin((unsigned)wx * 2u) >> (mode == 1 ? 6 : 4));
        else if (mode == 2) h = vec_max(18, 38 - gd_abs((wx % 68) - 34));
        else h = gd_sin((unsigned)wx) > 25 ? 22 : 15;
        if (edge_h > 0) {
            int hh = vec_max(2, h);
            gx_rect(x, y_base, 1, hh, c0);
            if (c1) gx_rect(x, y_base + hh - edge_h, 1, edge_h, c1);
        } else {
            int rh = h - (mode == 2 || mode == 3 ? 12 : mode == 4 ? 13 : 0);
            gx_rect(x, y_base - h, 1, rh, c0);
            if (c1 && (mode != 2 || h > 26)) gx_rect(x, y_base - h, 1, -edge_h, c1);
        }
    }
}
/* Compact horizontal rippling liquid strip (Valley river & Forge lava) */
static GX_NI void gx_ripples(int y0, int h, int sc, int pct, int tick, uint16_t c0, uint16_t c1, uint16_t rip)
{
    int lo = vec_max(y0, vec_lo()), hi = vec_min(y0 + h, vec_hi());
    gx_vgrad(y0, y0 + h, c0, c1);
    for (int y = lo; y < hi; y++)
        for (int k = 0; k < 8; k++) {
            int rx = gx_par(k * 32 + y * 5 - tick, sc, pct, 272, 16);
            vec_fill(y, rx, rx + 5, rip);
        }
}

/* ---- 6 STRUCTURALLY UNIQUE WORLDS + BESPOKE PATHWAYS (data-driven layers + sprite-backed for compact flash) ---- */
static GX_NI void gx_world(const gd_t *g, int hy, int yoff)
{
    static const uint16_t WSKY[GD_NWORLD][5] = {
        {RGB(34, 18, 72), RGB(26, 76, 108), RGB(76, 152, 118), RGB(78, 54, 48), RGB(44, 30, 34)},
        {RGB(38, 16, 86), RGB(204, 54, 126), RGB(255, 168, 72), RGB(152, 92, 68), RGB(78, 42, 48)},
        {RGB(18, 16, 56), RGB(44, 30, 88), RGB(68, 44, 114), RGB(52, 46, 78), RGB(24, 20, 44)},
        {RGB(24, 68, 146), RGB(76, 166, 224), RGB(178, 242, 232), RGB(154, 98, 56), RGB(88, 50, 34)},
        {RGB(16, 18, 48), RGB(52, 24, 78), RGB(224, 78, 34), RGB(38, 42, 74), RGB(18, 18, 38)},
        {RGB(14, 10, 52), RGB(94, 30, 128), RGB(238, 112, 156), RGB(46, 34, 98), RGB(16, 12, 46)},
    };
    static const struct { uint8_t w, h; int8_t dy; uint16_t c; } WBAND[] = {
        {GD_W_CITY, 2, 0, RGB(186, 174, 208)}, {GD_W_CITY, 2, 2, RGB(116, 104, 146)}, {GD_W_CITY, 1, 4, RGB(34, 26, 56)},
        {GD_W_VALLEY, 2, -5, RGB(186, 128, 72)}, {GD_W_VALLEY, 1, -5, RGB(224, 168, 104)}, {GD_W_VALLEY, 2, 0, RGB(218, 158, 92)},
        {GD_W_FORGE, 2, 0, RGB(255, 174, 62)}, {GD_W_FORGE, 3, 2, RGB(86, 102, 148)}, {GD_W_FORGE, 1, 2, RGB(154, 174, 214)},
        {GD_W_ASTRAL, 2, 0, RGB(255, 224, 112)}, {GD_W_ASTRAL, 2, 2, RGB(48, 236, 248)},
    };
    static const uint16_t WPALS[5][10] = {
        {0, RGB(12, 8, 20), RGB(128, 72, 52), RGB(255, 140, 92), RGB(96, 246, 164), 0, RGB(255, 255, 255), RGB(178, 108, 68), RGB(38, 196, 122), 0},
        {0, RGB(34, 28, 72), RGB(46, 36, 92), RGB(255, 206, 92), 0, 0, 0, 0, 0, 0},
        {0, RGB(238, 250, 255), RGB(246, 252, 255), RGB(255, 255, 255), 0, 0, 0, 0, 0, 0},
        {0, RGB(128, 84, 168), RGB(255, 168, 204), RGB(255, 236, 214), 0, 0, 0, 0, 0, 0},
        {0, RGB(34, 16, 44), RGB(52, 24, 58), RGB(255, 232, 188), RGB(244, 152, 134), 0, 0, 0, 0, 0},
    };
    static const struct { uint8_t w, spr, pal, n, step, pct, off; uint16_t span; int8_t y0, ystep; } WLAY[] = {
        {GD_W_COAST, RPG_SPR_PALM, 0, 3, 96, 72, 24, 288, -13, 0},
        {GD_W_CITY, RPG_SPR_SPIRE, 1, 7, 48, 24, 44, 336, -32, -6},
        {GD_W_VALLEY, RPG_SPR_CLOUD, 2, 4, 76, 12, 32, 304, 15, 8},
        {GD_W_ASTRAL, RPG_SPR_CLOUD, 3, 12, 26, 55, 32, 312, -12, 0},
    };
    static const struct { uint8_t w, x, y, r, gr; uint16_t g, c0, c1, c2; } WORB[3] = {
        {GD_W_COAST, 164, 42, 10, 18, RGB(255, 226, 120), RGB(255, 250, 186), RGB(255, 204, 96), RGB(255, 204, 96)},
        {GD_W_CITY, 206, 24, 6, 13, RGB(255, 224, 148), RGB(255, 240, 186), RGB(255, 240, 186), RGB(255, 240, 186)},
        {GD_W_ASTRAL, 188, 27, 9, 16, RGB(255, 204, 112), RGB(255, 248, 192), RGB(255, 186, 92), RGB(214, 96, 138)},
    };
    int sc = (int)(g->scroll >> 4), tick = g->tick, H = MAIN_H;
    int lo = vec_lo(), hi = vec_hi(), w = g->world % GD_NWORLD;
    gx_sky3(hy, WSKY[w][0], WSKY[w][1], WSKY[w][2]);
    gx_vgrad(hy, w == GD_W_VALLEY ? H - 5 : H, WSKY[w][3], WSKY[w][4]);
    if (lo < hy) {
        for (int i = 0; i < 3; i++)
            if (WORB[i].w == w && (int)WORB[i].y + yoff > -12) {
                gx_glow(WORB[i].x, (int)WORB[i].y + yoff, WORB[i].gr, WORB[i].g, 11);
                gx_disc(WORB[i].x, (int)WORB[i].y + yoff, WORB[i].r, WORB[i].c0, WORB[i].c1, WORB[i].c2);
            }
    }

    if (w == GD_W_FOREST) {
        if (lo < hy) {
            static const uint16_t CAPS[3] = {RGB(255, 76, 196), RGB(52, 236, 255), RGB(255, 192, 64)};
            uint16_t tpal[10] = {0, RGB(34, 18, 34), RGB(76, 42, 46), RGB(148, 86, 62), RGB(84, 232, 134), RGB(22, 126, 86), RGB(255, 255, 255), RGB(238, 220, 196), 0, 0};
            for (int k = 0; k < 8; k++) {
                gx_rect(gx_par(k * 36, sc, 22, 288, 24), 12, 9 + (k & 1) * 3, hy - 12, k & 1 ? RGB(36, 34, 76) : RGB(24, 52, 74));
                if (!(k & 1)) gx_rect_add(gx_par(k * 37 + 24, sc, 35, 296, 28), 14, 10, hy - 14, RGB(255, 224, 118), 4);
            }
            for (int k = 0; k < 6; k++) {
                int tx = gx_par(k * 52 + 10, sc, 52, 312, 36);
                tpal[8] = CAPS[k % 3];
                gx_rect(tx + 5, 12, 7, hy - 34, RGB(76, 42, 46));
                gx_rect(tx + 6, 12, 2, hy - 34, RGB(148, 86, 62));
                gx_spr(RPG_SPR_TREE, tx, hy - 24, tpal);
                gx_glow(tx + 18, hy - 7, 5, tpal[8], 10);
            }
            gx_wave(12, sc, 62, 0, 8, 2, RGB(18, 86, 68), RGB(84, 236, 122));
        }
        gx_wave(hy - 1, sc, 92, 1, 5, -1, RGB(34, 146, 86), RGB(112, 242, 124));
        for (int k = 0; k < 10; k++) {
            int stx = gx_par(k * 28, sc, 100, 280, 24), sty = hy + 9 + ((k * 13) & 23);
            if (k < 4) gx_glow(gx_par(k * 70, sc, 96, 280, 24), hy + 14 + (k & 1) * 8, 9, RGB(255, 220, 110), 6);
            gx_rect(stx, sty, 7, 3, (k & 1) ? RGB(108, 92, 86) : RGB(84, 132, 98));
            gx_rect(stx + 1, sty, 5, 1, (k & 1) ? RGB(148, 132, 118) : RGB(76, 214, 124));
        }
    } else if (w == GD_W_COAST) {
        if (lo < hy) {
            gx_wave(hy, sc, 16, 4, 0, 0, RGB(108, 38, 98), 0);
            gx_ripples(hy - 14, 14, sc, 35, tick >> 2, RGB(40, 188, 218), RGB(16, 78, 134), RGB(84, 224, 244));
            for (int y = vec_max(hy - 14, lo); y < vec_min(hy, hi); y++) {
                int ri = y - (hy - 14), hw = vec_max(4, 17 - ((ri * 11) >> 4) + (gd_sin((unsigned)(ri * 48 + tick * 6)) >> 5));
                int sx = 164 + (gd_sin((unsigned)(ri * 58 - tick * 5)) >> 5);
                int c1 = sx + (gd_sin((unsigned)(ri * 76 + tick * 7)) >> 4);
                vec_fill(y, sx - hw, sx + hw, ri < 5 ? RGB(255, 244, 168) : RGB(255, 206, 114));
                vec_fill(y, c1, c1 + 3, RGB(28, 132, 176));
            }
            gx_spr(RPG_SPR_BOAT, gx_par(220, sc, 28, 280, 24), hy - 17 + ((tick >> 4) & 1), WPALS[4]);
            for (int k = 0; k < 16; k++)
                gx_rect(gx_par(k * 17 + (tick >> 1), sc, 80, 272, 16), hy - 1, 5, 1, RGB(220, 252, 255));
        }
        {
            int tide = gd_sin((unsigned)(tick * 3)) >> 6;
            gx_band(hy, 4 + tide, RGB(178, 128, 92));
            gx_band(hy + 1, 1, RGB(255, 212, 138));
            for (int k = 0; k < 12; k++) {
                int gx = gx_par(k * 24, sc, 96, 288, 24), gy = hy + 8 + (k * 13) % 24;
                gx_rect(gx, gy, 9, 1, RGB(198, 134, 86));
                if ((k & 3) == 0) gx_rect(gx + 2, gy - 1, 3, 2, RGB(255, 108, 146));
            }
            if (H - 11 > hy + 14) {
                gx_band(H - 10, 5, RGB(112, 66, 52));
                for (int k = 0; k < 18; k++) gx_rect(gx_par(k * 16, sc, 115, 288, 24), H - 10, 2, 5, RGB(64, 34, 36));
            }
        }
    } else if (w == GD_W_CITY) {
        static const uint16_t ROOFS[3] = {RGB(154, 48, 72), RGB(48, 108, 148), RGB(134, 68, 142)};
        uint16_t hpal[10] = {0, RGB(36, 26, 48), 0, 0, RGB(210, 160, 110), RGB(255, 214, 96), RGB(255, 250, 210), 0, RGB(255, 242, 160), 0};
        for (int k = 0; k < 8; k++) {
            int bx = gx_par(k * 40, sc, 56, 320, 44), dy = (k % 3) * 4;
            if (lo < hy) {
                hpal[2] = (k & 1) ? RGB(78, 62, 86) : RGB(64, 52, 84);
                hpal[3] = ROOFS[k % 3];
                hpal[7] = (k & 1) ? RGB(255, 196, 78) : RGB(42, 34, 62);
                gx_spr(RPG_SPR_HOUSE, bx, hy - 28 - dy, hpal);
                if (dy) gx_rect(bx, hy - dy, 28, dy, hpal[2]);
                gx_glow(bx + 30, hy - 12 - dy, 7, RGB(255, 188, 72), 14);
            }
            gx_glow(bx + 30, hy + 9, 9, RGB(255, 196, 86), 7);
        }
        if (lo < hy) {
            for (int k = 0; k < 6; k++) {
                int gx = gx_par(k * 56, sc, 70, 336, 64), gy = 16 + yoff;
                gx_rect(gx, gy, 56, 1, RGB(48, 36, 68));
                for (int i = 0; i < 3; i++)
                    gx_add(gx + 10 + i * 18, gy + 1 + (i == 1 ? 2 : 0), ((k + i) & 1) ? RGB(255, 210, 88) : RGB(76, 240, 255), 28);
            }
        }
        for (int k = 0; k < 16; k++) gx_rect(gx_par(k * 18, sc, 88, 288, 24), hy, 1, 4, RGB(58, 48, 84));
        for (int row = 0; row < 4; row++) {
            static const uint16_t COBS[3] = {RGB(76, 66, 108), RGB(64, 58, 96), RGB(84, 72, 112)};
            int gy = hy + 6 + row * 9, step = 16 + row * 3, cnt = 17 - row * 2;
            if (gy >= H - 5 || gy + 6 < lo || gy >= hi) continue;
            for (int k = 0; k < cnt; k++) {
                int cx = gx_par(k * step + (row & 1) * (step >> 1), sc, 90 + row * 11, cnt * step, 32);
                gx_rect(cx, gy, step - 2, 5, COBS[(k + row) % 3]);
            }
        }
    } else if (w == GD_W_VALLEY) {
        if (lo < hy) {
            gx_wave(hy, sc, 18, 2, 0, -7, RGB(64, 108, 152), RGB(244, 250, 255));
            gx_wave(hy, sc, 36, 3, 20, -3, RGB(34, 138, 86), RGB(84, 224, 118));
            for (int k = 0; k < 2; k++) {
                int wfx = gx_par(k * 144 + 50, sc, 36, 288, 24);
                gx_rect(wfx, hy - 25, 7, 15, RGB(86, 218, 255));
                gx_rect(wfx + 2, hy - 24 + (tick & 3), 3, 10, RGB(236, 254, 255));
                gx_glow(wfx + 3, hy - 11, 6, RGB(210, 252, 255), 14);
            }
            gx_ripples(hy - 13, 13, sc, 75, tick, RGB(38, 196, 242), RGB(24, 116, 186), RGB(184, 248, 255));
            for (int k = 0; k < 12; k++)
                gx_rect(gx_par(k * 24, sc, 92, 288, 24), hy - 7, 3, 8, RGB(132, 82, 46));
        }
        {
            int db = H - 5;
            for (int k = 0; k < 20; k++) {
                int bx = gx_par(k * 15, sc, 100, 300, 24);
                gx_line(bx, hy + 1, bx - ((db - hy) >> 2), db - 2, RGB(64, 34, 24), 0, 32);
            }
            if (db - 3 > hy + 6) gx_band(db - 3, 2, RGB(122, 74, 42));
        }
    } else if (w == GD_W_FORGE) {
        if (lo < hy) {
            uint16_t cpal[10] = {0};
            gx_wave(12, sc, 35, 5, 8, 1, RGB(26, 28, 62), RGB(96, 118, 178));
            gx_wave(hy - 9, sc, 35, 0, 15, -1, RGB(34, 30, 68), RGB(118, 86, 168));
            for (int k = 0; k < 5; k++) {
                int cx = gx_par(k * 58 + 6, sc, 56, 290, 24);
                if (k < 3) {
                    int lx = gx_par(k * 92 + 26, sc, 35, 276, 18);
                    gx_rect(lx, 24 + yoff, 3, hy - 31 - yoff, RGB(255, 76, 28));
                    gx_rect(lx + 1, 24 + yoff, 1, hy - 31 - yoff, (tick & 4) ? RGB(255, 244, 134) : RGB(255, 152, 42));
                    gx_glow(lx + 1, hy - 9, 8, RGB(255, 168, 48), 15);
                }
                cpal[1] = (k & 1) ? RGB(48, 244, 218) : RGB(196, 92, 255);
                cpal[2] = (k & 1) ? RGB(196, 255, 250) : RGB(246, 188, 255);
                gx_glow(cx + 3, hy - 14, 6, cpal[1], 12);
                gx_spr(RPG_SPR_CRYSTAL, cx, hy - 19, cpal);
            }
            gx_ripples(hy - 9, 9, sc, 55, 0, RGB(255, 142, 36), RGB(224, 58, 28), RGB(255, 234, 108));
        }
        for (int k = 0; k < 10; k++) {
            int px = gx_par(k * 28, sc, 100, 280, 28), vy = hy + 12 + (k & 1) * 12;
            gx_rect(px, hy + 5, 1, H - hy - 10, RGB(20, 22, 44));
            if (vy + 6 < H - 6) {
                gx_rect(px + 5, vy, 14, 5, (((tick >> 3) + k) & 1) ? RGB(255, 164, 48) : RGB(255, 102, 36));
                gx_rect(px + 9, vy, 2, 5, RGB(46, 52, 86));
                gx_rect(px + 14, vy, 2, 5, RGB(46, 52, 86));
            }
        }
    } else {
        if (lo < hy) {
            static const uint16_t APAL[10] = {0, RGB(68, 42, 118), RGB(255, 214, 112), RGB(76, 244, 196), RGB(228, 224, 248), RGB(255, 255, 255), RGB(64, 248, 255), 0, 0, 0};
            if (27 + yoff > -12) gx_line(171, 23 + yoff, 205, 31 + yoff, RGB(64, 248, 255), 1, 26);
            for (int k = 0; k < 4; k++) {
                int ix = gx_par(k * 74, sc, 34, 296, 32), iy = 38 + (k & 1) * 8 + yoff;
                gx_rect(ix + 11, iy + 2, 2, hy - 10 - iy, RGB(48, 236, 244));
                gx_spr(RPG_SPR_PALACE, ix, iy - 19, APAL);
            }
        }
        for (int x = 0; x < 240; x += 4) {
            uint16_t gc = gx_grad((x >> 3) + (tick >> 1));
            gx_rect_add(x, hy + 11, 4, 1, gc, 14);
            if (hy + 32 < H - 6) gx_rect_add(x, hy + 32, 4, 1, gc, 14);
        }
        for (int k = 0; k < 8; k++) {
            int px = gx_par(k * 36, sc, 96, 288, 24), dy = hy + 21;
            gx_rect(px + 2, hy - 5, 3, 5, RGB(255, 212, 92));
            gx_glow(px + 3, hy - 5, 4, RGB(64, 248, 255), 11);
            if (dy + 4 < H - 6) gx_ring(px + 6, dy, 5, RGB(116, 102, 198), 28, 10);
        }
    }
    /* Shared parallax sprite layers (palms, spires, valley clouds, astral clouds) */
    if (lo < hy) {
        for (int i = 0; i < (int)(sizeof WLAY / sizeof WLAY[0]); i++) {
            if (WLAY[i].w != w) continue;
            for (int k = 0; k < WLAY[i].n; k++) {
                int sy = WLAY[i].y0 > 0 ? WLAY[i].y0 + (k & 1) * WLAY[i].ystep + yoff : hy + WLAY[i].y0 + (k % 3) * WLAY[i].ystep;
                gx_spr(WLAY[i].spr, gx_par(k * WLAY[i].step, sc, WLAY[i].pct, WLAY[i].span, WLAY[i].off), sy, WPALS[WLAY[i].pal]);
            }
        }
    }
    /* Shared horizontal trim strips & drifting ambient motes (fireflies / forge embers / starlight) */
    for (int i = 0; i < (int)(sizeof WBAND / sizeof WBAND[0]); i++)
        if (WBAND[i].w == w) gx_band(hy + WBAND[i].dy, WBAND[i].h, WBAND[i].c);
    if (w == GD_W_FOREST || w == GD_W_FORGE || w == GD_W_ASTRAL) {
        for (int k = 0; k < 8; k++) {
            int mx = gx_par(k * 31, sc, 48, 240, 0);
            int my = w == GD_W_FORGE ? H - 12 - ((tick + k * 19) % 58)
                   : w == GD_W_ASTRAL ? hy + 6 + (k * 13) % (H - hy > 12 ? H - hy - 12 : 1)
                   : 30 + yoff + ((k * 17 + (gd_sin((unsigned)(tick * 4 + k * 23)) >> 4)) % 40);
            gx_add(mx, my, (k & 1) ? RGB(255, 232, 96) : RGB(72, 250, 232), 22);
        }
    }
}

static GX_NI void gx_roll_edge(int x, int y, int w, int h, int ox, int oy, uint16_t c, int jp)
{
    gx_rect(x, y, w, h, c);
    if (jp) gx_rect_add(x + ox, y + oy, w, h, c, 11);
}

/* ---- Slot-Machine 4-Phase Chest Roll Overlay (vertical scrolling drum reels + silky gradient border!) ---- */
static GX_NI void gx_draw_roll(const gd_t *g, int yoff)
{
    static const uint16_t CPAL[10] = {0, RGB(8,6,16), RGB(128,72,28), 0, RGB(255,232,92), 0, RGB(255,255,255), RGB(238,168,48), 0, 0};
    const gd_roll_t *rl = &g->roll;
    unsigned el = (unsigned)(rl->max_timer - rl->timer), fade;
    int cx = rl->x, cy = vec_min(MAIN_H - 20, rl->y + yoff), bhalf;
    if (!rl->active)
        return;
    fade = rl->timer < 12u ? ((rl->timer * 5u) >> 2) : el < 14u ? ((el * 9u) >> 3) : 16u;
    if (fade > 16u) fade = 16u;
    bhalf = vec_max(1, (int)(((rl->jackpot ? 9u : 5u) * fade) >> 4));
    gx_rect_add(cx - bhalf, 12, bhalf * 2 + 1, cy - 14, gx_grad(-(g->tick >> 1)), (10u * fade) >> 4);
    gx_rect_add(cx - 1, 12, 2, cy - 14, RGB(245, 252, 255), (14u * fade) >> 4);
    {
        int chx = cx - 5, chy = cy - 7;
        if (!rl->opened) {
            if (el < 7u) chy -= (gd_sin(el * 18u) * 9) >> 7;
            else chx += (el & 1u ? 1 : -1) * (el > 11u ? 2 : 1);
            gx_glow(cx, cy - 4, 6 + (int)(el >> 1), gx_grad(g->tick), 14);
        } else {
            gx_glow(cx, cy - 5, 10, gx_grad(g->tick >> 1), 16);
        }
        gx_spr(rl->opened ? RPG_SPR_CHEST_OPEN : RPG_SPR_CHEST, chx, chy, CPAL);
    }
    if (el >= 16u) {
        unsigned open_s = el - 16u < 5u ? (el - 16u) * 3u + 1u : 16u;
        unsigned close_s = rl->timer < 10u ? ((rl->timer * 3u) >> 1) : 16u;
        unsigned sc = open_s < close_s ? open_s : close_s;
        int full_h = 14 + rl->count * 11;
        int cw = vec_max(12, (int)(114u * sc >> 4)), ch = vec_max(8, (int)((unsigned)full_h * sc >> 4));
        int bx = 120 - (cw >> 1);
        int by = vec_max(12, (LARGE ? 13 : 16) + ((full_h - ch) >> 1) - (rl->timer < 10u ? (int)(10u - rl->timer) : 0));
        int phase = (int)((rl->jackpot ? g->tick * 3u : g->tick * 2u) >> 2);
        gx_rect_blend(bx + 1, by + 1, cw - 2, ch - 2, RGB(8, 10, 24), 27);
        for (int x = 0; x < cw; x += 2) {
            gx_roll_edge(bx + x, by, 2, 1, 0, -1, gx_grad((x >> 2) - phase), rl->jackpot);
            gx_roll_edge(bx + x, by + ch - 1, 2, 1, 0, 1, gx_grad(((cw - x) >> 2) + 16 - phase), rl->jackpot);
        }
        for (int y = 0; y < ch; y += 2) {
            gx_roll_edge(bx + cw - 1, by + y, 1, 2, 1, 0, gx_grad(((cw + y) >> 2) - phase), rl->jackpot);
            gx_roll_edge(bx, by + y, 1, 2, -1, 0, gx_grad(((cw * 2 + ch - y) >> 2) - phase), rl->jackpot);
        }
        if (sc >= 13u) {
            const char *ttl = rl->jackpot ? "* JACKPOT 3X *" : rl->count == 2 ? "DOUBLE ROLL 2X" : "RELIC CHEST";
            gx_micro(bx + ((cw - (int)s_len(ttl) * 4) >> 1), by + 3, ttl, gx_grad(-phase + 6));
            gx_rect(bx + 4, by + 10, cw - 8, 1, RGB(36, 44, 84));
            for (int i = 0; i < rl->count; i++) {
                int wy = by + 12 + i * 11, wh = 9;
                unsigned pos = rl->reel_pos[i], idx0 = 0;
                int sub;
                while (pos >= 160u) pos -= 160u, idx0++;
                idx0 %= GR_N;
                sub = (int)(pos >> 4);
                gx_rect(bx + 4, wy, cw - 8, wh, RGB(14, 16, 36));
                gx_rect(bx + 4, wy, cw - 8, 1, RGB(26, 30, 62));
                if (rl->locked[i] && rl->flash[i]) {
                    int swx = bx + 4 + (((10 - rl->flash[i]) * (cw - 16) * 13) >> 7);
                    gx_rect_add(bx + 4, wy, cw - 8, wh, GX_REL_COL[rl->item[i]], rl->flash[i]);
                    gx_rect_add(swx, wy, 9, wh, RGB(255, 255, 255), rl->flash[i] * 2u);
                }
                for (int k = 0; k < 2; k++) {
                    unsigned ri = (idx0 + (unsigned)k) % GR_N;
                    int ry = wy + 2 - sub + k * 10;
                    char line[18], *ep = s_cat(line, GX_REL_NAME[ri]);
                    uint16_t ic = GX_REL_COL[ri];
                    if (rl->locked[i] && ri == rl->item[i])
                        *ep++ = ' ', *ep++ = 'L', *ep++ = (char)('0' + rl->lv[i]), *ep = 0;
                    if (ry >= wy && ry + 4 <= wy + wh) {
                        gx_rect(bx + 6, ry + 1, 3, 3, ic); gx_px(bx + 7, ry + 1, RGB(255, 255, 255));
                    }
                    gx_micro_clip(bx + 12, ry, line, rl->locked[i] && rl->flash[i] > 5 ? RGB(255, 255, 255) : ic, wy + 1, wy + wh);
                }
                if (!rl->locked[i])
                    gx_px(bx + cw - 7, wy + 2 + ((g->tick + i * 2) % 5), gx_grad(g->tick * 2 + i * 7));
            }
        }
    }
}

static GX_NI void gx_orb(int x, int y, int gr, uint16_t gc, uint16_t c)
{
    gx_glow(x, y, gr, gc, 18);
    gx_rect(x - 1, y - 1, 3, 3, c);
    gx_px(x, y - 1, RGB(255, 255, 255));
}

static GX_NI void gx_draw_fx(const gd_t *g, const theme_t *th, int sx, int dy0)
{
    /* 7. Rings, Beams, Forked Lightning, Pillars & Hit-Stars */
    for (int i = 0; i < GD_NRG; i++) {
        const gd_ring_t *rg = &g->rg[i];
        if (rg->max_r)
            gx_ring(rg->x + sx, rg->y + dy0, rg->r, gx_col_of(th, rg->col_id), (unsigned)(6 + (rg->max_r - rg->r) * 22 / rg->max_r), rg->squash);
    }
    for (int i = 0; i < GD_NBM; i++) {
        const gd_beam_t *b = &g->bm[i];
        uint16_t col;
        unsigned ml, a;
        if (!b->life) continue;
        col = gx_col_of(th, b->col_id);
        ml = b->max_life ? b->max_life : 1u;
        a = (unsigned)b->life * 30u / ml;
        if (b->kind == BM_BEAM) {
            for (int o = -(int)b->w; o <= (int)b->w; o++)
                gx_line(b->x0 + sx, b->y0 + o + dy0, b->x1 + sx, b->y1 + o + dy0, col, 1, a >> 1);
            gx_line(b->x0 + sx, b->y0 + dy0, b->x1 + sx, b->y1 + dy0, RGB(245, 252, 255), 0, a);
        } else if (b->kind == BM_BOLT) {
            int px = b->x0 + sx, py = b->y0 + dy0;
            for (int s = 1; s <= 4; s++) {
                uint32_t h = gd_hash((uint32_t)(g->tick >> 1) + (uint32_t)i * 31u, (uint32_t)s);
                int nx = s == 4 ? b->x1 + sx : b->x0 + sx + (((b->x1 - b->x0) * s) >> 2) + (int)(h & 7u) - 3;
                int ny = s == 4 ? b->y1 + dy0 : b->y0 + dy0 + (((b->y1 - b->y0) * s) >> 2) + (int)((h >> 8) & 15u) - 7;
                gx_line(px, py + 1, nx, ny + 1, col, 1, a >> 1);
                gx_line(px, py, nx, ny, RGB(255, 255, 235), 0, a);
                px = nx, py = ny;
            }
        } else if (b->kind == BM_PILLAR) {
            int y0 = vec_min(b->y0, b->y1) + dy0, y1 = vec_max(b->y0, b->y1) + dy0;
            gx_rect_add(b->x0 + sx - 3, y0, 7, y1 - y0, col, a >> 1);
            gx_rect_add(b->x0 + sx - 1, y0, 3, y1 - y0, RGB(255, 255, 240), a);
        } else {
            gx_hitstar(b->x0 + sx, b->y0 + dy0, b->x1 * b->life / (int)ml + 2, col, b->kind == BM_SLASH);
        }
    }

    /* 8. Projectiles, Enemy Shots & Loot Orbs */
    for (int i = 0; i < GD_NP; i++) {
        const gd_proj_t *p = &g->pr[i];
        int px, py;
        uint16_t col;
        if (!p->kind) continue;
        px = (p->x >> 4) + sx, py = (p->y >> 4) + dy0;
        col = p->kind == PR_FAIRY ? RGB(255, 132, 236) : p->kind == PR_ESHOT ? RGB(255, 56, 84)
            : (p->kind >= PR_LOOT && p->aux) ? RGB(255, 224, 80) : th->ink[p->trk & 7];
        if (p->kind == PR_FISSURE) {
            gx_glow(px, py - 2, 5, col, 18);
            gx_rect(px - 2, py - 6, 4, 7, col); gx_rect(px - 1, py - 8, 2, 7, RGB(255, 255, 255));
        } else if (p->kind == PR_ARROW) {
            gx_line(px - 6, py - (p->vy >> 4), px + 2, py, col, 1, 26);
            gx_note(px - 1, py - 2, RGB(255, 255, 255));
        } else if (p->kind == PR_DISC) {
            gx_glow(px, py, 5, col, 14); gx_ring(px, py, 4, col, 32, 16);
            gx_rect(px - 1, py - 1, 2, 2, RGB(255, 255, 255));
        } else if (p->kind == PR_CRESCENT) {
            int r = p->aux ? p->aux : 5;
            gx_rect_add(px, py - r, 3, r * 2 + 1, col, 22);
            gx_rect(px + 2, py - r + 1, 2, r * 2 - 1, RGB(255, 255, 255));
        } else {
            gx_orb(px, py, p->kind >= PR_LOOT ? 4 : 3, col, col);
        }
    }

    /* 9. Particles & Floating Popups */
    for (int i = 0; i < GD_NPT; i++) {
        const gd_part_t *pt = &g->pt[i];
        uint16_t c;
        if (!pt->life) continue;
        c = (pt->flags & 8u) ? RGB(215, 228, 248) : (pt->flags & 4u) ? RGB(86, 248, 255) : (pt->flags & 2u) ? RGB(255, 228, 96) : th->ink[pt->trk & 7];
        if (pt->flags & 1u) gx_note((pt->x >> 4) + sx, (pt->y >> 4) + dy0, c);
        else gx_add((pt->x >> 4) + sx, (pt->y >> 4) + dy0, c, (unsigned)pt->life * 28u / (pt->max_life ? pt->max_life : 1u));
    }
    for (int i = 0; i < GD_NPOP; i++)
        if (g->pop[i].life) gx_micro((g->pop[i].x >> 4) + sx, (g->pop[i].y >> 4) + dy0, g->pop[i].txt, gx_col_of(th, g->pop[i].col_id));
}

/* ---- Complete Banded Scene Renderer (100% pure inside MAIN_BANDS) ---- */
static void gx_draw_rpg(const gd_t *g, const uint8_t *rpg, uint32_t rpg_len, const char *chord_s, const char *hist_s)
{
    static const uint8_t BORD[GD_N] = {2, 1, 3, 5, 0, 7, 4, 6}; /* back-to-front formation Y order */
    const theme_t *th = theme;
    int yoff = LARGE ? -34 : 0;
    int sx = g->shake ? ((g->tick & 1) ? 1 : -1) * (g->shake > 2 ? 2 : g->shake) : 0;
    int dy0 = yoff + (g->shake ? (((g->tick >> 1) & 1) ? 1 : -1) : 0);
    int hy = 66 + yoff, H = MAIN_H;
    unsigned tier = g->asc > 2u ? 3u : g->asc + (gd_relics_total(g) >= 5 ? 1u : 0u);
    gx_rpg = rpg, gx_rpg_len = rpg_len;

    /* 1. Architectural World & Pathway */
    gx_world(g, hy, yoff);

    /* 2. Solar Ring passive relic under the band */
    if (g->relics[GR_AURA] && g->playing)
        gx_ring(74 + sx, 94 + dy0, 24 + ((g->tick >> 1) % 14) + g->relics[GR_AURA] * 3, RGB(255, 168, 64), 18, 6);

    /* 3. Bubbling Acid Puddles */
    for (int i = 0; i < GD_NPD; i++) {
        const gd_puddle_t *pd = &g->pd[i];
        if (!pd->life) continue;
        gx_rect_blend(pd->x + sx - pd->r, pd->y + dy0 - 2, pd->r * 2 + 1, 4, th->ink[pd->trk & 7], 18);
        gx_px(pd->x + sx + (((g->tick + pd->life) * 3) & 7) - 3, pd->y + dy0 - ((g->tick >> 1) & 3), RGB(230, 255, 240));
    }

    /* 4. Campfire when stopped */
    if (!g->playing) {
        static const uint16_t FPAL[10] = {0, RGB(110, 64, 38), RGB(255, 110, 30), RGB(255, 192, 52), RGB(255, 248, 180), 0, 0, 0, 0, 0};
        gx_glow(120, 94 + yoff, 22, RGB(255, 130, 40), 11);
        gx_blit(RPG_SPR_CAMP, 114, 91 + yoff - ((g->tick >> 2) & 1), FPAL, (g->tick >> 3) & 1, 0);
    }

    /* 5. Bards (back-to-front formation order) & Active Enemies */
    {
        uint16_t pal[10];
        for (int idx = 0; idx < GD_N; idx++) {
            int id = BORD[idx];
            const gd_bard_t *b = &g->b[id];
            if (b->vis <= 12u) continue;
            int hop_px = b->hop ? (gd_sin((unsigned)b->hop * 8u) * 8) >> 7 : 0;
            int bob = (((g->tick >> (g->playing ? 2 : 4)) + id) & 1);
            int bx = (b->x >> 4) + ((b->lunge * 5) >> 4) + sx;
            int by = (b->y >> 4) - hop_px - bob + dy0;
            int flip = !g->playing && (b->x >> 4) > 120;
            int spr = RPG_SPR_HERO(b->cls, b->atk > 5);
            gx_bard_pal(pal, th->ink[id], tier);
            gx_shadow(bx + 7, (b->y >> 4) + 14 + dy0, 6, 2);
            if ((g->solo >> id & 1u) || b->buff)
                gx_glow(bx + 8, by + 8, 10, th->ink[id], (g->solo >> id & 1u) ? 14 : 7);
            if (b->atk > 5) gx_glow(bx + 13, by + 7, 7, th->ink[id], 15);
            if (g->relics[GR_ECHO] && (b->atk > 3 || b->lunge > 2))
                gx_blit(spr, bx - 4, by, pal, flip, th->ink[id]);
            gx_blit(spr, bx, by, pal, flip, 0);
            if (tier >= 2u) gx_spr(RPG_SPR_CROWN, bx + 4, by - 4, pal);
            if (b->shield) gx_rect_add(bx + 15, by + 2, 2, 11, RGB(120, 240, 255), 26);
        }
        for (int i = 0; i < GD_NE && g->playing; i++) {
            const gd_enemy_t *e = &g->en[i];
            if (!e->alive) continue;
            int fr = ((g->tick >> 3) + (e->phase >> 4)) & 1;
            int hopy = (e->kind == EN_SLIME && e->hop) ? (gd_sin((unsigned)e->hop * 11u) * 9) >> 7 : 0;
            int ex = (e->x >> 4) + e->jolt + sx, ey = (e->y >> 4) - hopy + dy0;
            int boss = e->kind == EN_BOSS;
            uint16_t ov = e->flash ? RGB(255, 255, 255) : (e->acid && (g->tick & 4u) ? RGB(64, 255, 164) : 0);
            gx_enemy_pal(pal, g->world, e->kind);
            gx_shadow(ex + (boss ? 11 : 8), (e->y >> 4) + (boss ? 17 : 11) + dy0, boss ? 10 : 6, 2);
            if (boss) gx_glow(ex + 11, ey + 9, 14, GX_W_ACCENT[g->world], 9);
            gx_blit(boss ? RPG_SPR_BOSS(fr) : RPG_SPR_EN(e->kind, fr), ex, ey, pal, 0, ov);
            if (!boss && gd_num_gt(e->max_hp, e->hp)) {
                int fill = vec_max(1, ((int)gd_num_ratio(e->hp, e->max_hp) * 14) >> 8);
                gx_rect(ex + 1, ey - 3, 14, 2, RGB(12, 12, 24));
                gx_rect(ex + 1, ey - 3, fill, 2, RGB(255, 72, 108));
            }
        }
    }

    /* 6. Visualized Persistent Relics (Orbit Blades, Synth Fairy, Sky Thunder Crystal) */
    if (g->playing) {
        if (g->relics[GR_BLADES]) {
            static const uint8_t BSTEP[5] = {0, 0, 128, 85, 64};
            int cnt = 1 + g->relics[GR_BLADES];
            for (int k = 0; k < cnt; k++) {
                unsigned ang = (unsigned)(g->tick * 6 + k * BSTEP[cnt > 4 ? 4 : cnt]);
                gx_orb(86 + ((gd_cos(ang) * 28) >> 7) + sx, 90 + ((gd_sin(ang) * 11) >> 7) + dy0, 4, RGB(64, 236, 255), RGB(240, 255, 255));
            }
        }
        if (g->relics[GR_FAIRY]) {
            int fx = 74 + ((gd_cos((unsigned)(g->tick * 3)) * 6) >> 7) + sx;
            int fy = 56 + ((gd_sin((unsigned)(g->tick * 6)) * 4) >> 7) + dy0;
            gx_orb(fx, fy, 6, RGB(255, 112, 232), RGB(255, 210, 250));
            gx_rect(fx - 2, fy - ((g->tick >> 1) & 1), 5, 1, RGB(255, 210, 250));
        }
        if (g->relics[GR_TESLA])
            gx_orb(48 + sx, 50 + ((gd_sin((unsigned)(g->tick * 5)) * 3) >> 7) + dy0, 5, RGB(255, 236, 96), RGB(255, 232, 96));
    }

    gx_draw_fx(g, th, sx, dy0);

    /* 9b. Stage-Clear Portal Warp Sweep (crisp translucent cyan/magenta transition between biomes) */
    if (g->stage_warp >= 10u && g->stage_warp <= 18u) {
        unsigned d = g->stage_warp >= 14u ? (unsigned)(g->stage_warp - 14u) : (unsigned)(14u - g->stage_warp);
        unsigned a = 24u - d * 5u;
        gx_rect_a(0, 12, 240, H - 17, d == 0u ? RGB(230, 255, 255) : gx_grad((int)(g->tick + d * 4u)), a, 1);
    }

    /* 10. Slot-Machine Chest Roll Overlay */
    gx_draw_roll(g, yoff);

    /* 11. Top HUD Bar (Roguelike Stage X-Y / Loop, Boss HP or World/Toast, Genre/Break/Fill, Big-Number DPS) */
    if (vec_lo() < 12) {
        char buf[24], *e;
        const gd_enemy_t *boss = (g->en[0].alive && g->en[0].kind == EN_BOSS) ? &g->en[0] : 0;
        unsigned stg = (unsigned)g->world + 1u, enc = ((g->wave > 0 ? g->wave - 1u : 0u) % 3u) + 1u;
        gx_rect_blend(0, 0, 240, 12, RGB(6, 7, 16), 21);
        e = buf;
        if (g->asc)
            e = s_cat(num_s((uint32_t)g->asc + 1u, s_cat(e, "L")), " ");
        e = num_s(stg, e);
        *e++ = '-';
        num_s(enc, e);
        gx_micro(4, 3, buf, GX_W_ACCENT[g->world]);
        if (boss) {
            int fill = vec_max(1, ((int)gd_num_ratio(boss->hp, boss->max_hp) * 60) >> 8);
            gx_micro(42, 3, GX_BOSS_NAME[g->world], RGB(255, 110, 140));
            gx_rect(108, 4, 60, 4, RGB(34, 16, 32));
            gx_rect(108, 4, fill, 4, RGB(255, 64, 118));
            gx_rect(108, 4, fill, 1, RGB(255, 178, 200));
        } else {
            static const char *const GTAG[NGEN_STYLE] = {
                "ANY", "HOUSE", "DNB", "LOFI", "TRAP", "SWAVE", "IDM", "ATMO", "HPOP", "CHIP"};
            const char *mid = !g->playing ? "CAMPFIRE REST" : g->toast_life ? g->toast : buf;
            uint16_t mc = !g->playing ? RGB(255, 210, 110) : g->toast_life ? gx_col_of(th, g->toast_col) : RGB(210, 224, 255);
            if (g->playing && !g->toast_life) {
                e = (chord_s && chord_s[0]) ? s_cat(buf, chord_s) : num_s(g->lvl_base, s_cat(buf, "LV"));
                s_cat(s_cat(e, " "), GD_W_NAME[g->world]);
            }
            gx_micro(!g->playing ? 78 : 44, 3, mid, mc);
            if (GEN_FLAGS(pats.gen) & GEN_FL_BREAK)
                gx_micro(154, 3, "BRK", RGB(255, 196, 64));
            else if (GEN_FILL(pats.gen))
                gx_micro(154, 3, "FIL", RGB(64, 240, 255));
            else if (pats.gen.style > GST_ANY && pats.gen.style < NGEN_STYLE)
                gx_micro(146, 3, GTAG[pats.gen.style], RGB(164, 214, 255));
            if (hist_s && hist_s[0]) gx_micro(172, 3, hist_s, RGB(150, 170, 220));
        }
        gd_num_fmt(g->dps_show, buf);
        e = s_cat(buf + s_len(buf), "/S");
        gx_micro(237 - (int)(e - buf) * 4, 3, buf, RGB(40, 255, 178));
    }

    /* 12. Bottom 8-Track Activity & XP Bar Strip (with gold Lock pip for GEN_LOCK tracks) */
    if (vec_hi() >= H - 6) {
        int sy0 = H - 5;
        uint8_t lk = GEN_LOCK(pats.gen);
        gx_rect(0, sy0 - 1, 240, 6, RGB(6, 7, 16));
        for (int t = 0; t < GD_N; t++) {
            const gd_bard_t *b = &g->b[t];
            int on = !(g->mute >> t & 1u), x0 = 4 + t * 29;
            uint16_t c = th->ink[t];
            gx_rect(x0, sy0, 26, 3, on ? gx_mix(c, RGB(6, 7, 16), 11) : RGB(22, 24, 40));
            if (on) {
                int fill = vec_min(26, 2 + (int)((unsigned)b->xp * 18u / (b->xp_next ? b->xp_next : 10u)) + (b->atk >> 2));
                gx_rect(x0, sy0, fill, 3, b->atk > 5 ? RGB(255, 255, 255) : c);
            }
            if ((lk >> t) & 1u)
                gx_rect(x0 + 23, sy0 - 1, 3, 2, RGB(255, 220, 72));
        }
    }
}

/* ---- Page telemetry gathering & main draw entry point ---- */
static uint32_t hash_pat_steps(uint32_t h, const tpat_t *tp)
{
    tpat_t own = *tp;
    memset(own.pg, 0, sizeof own.pg);
    h = hash_pat(h, &own);
    for (int q = 0; q < NQUART; q++) {
        if (!tp->pg[q]) continue;
        h = hash_u(h, (uint32_t)q);
        h = hash_mem(h, &pats.page[tp->pg[q] - 1], sizeof(page_t));
    }
    return h;
}
static void garden_feed(int t)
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

static void garden_gather(gd_in_t *in, uint32_t now)
{
    unsigned top = 0;
    memset(in, 0, sizeof *in);
    for (int t = 0; t < GD_N; t++) {
        int cut = engine_live(t, TP_CUT);
        unsigned lv = gdn_pk[t] >> 6;
        if (lv > 255u) lv = 255u;
        in->hit[t] = eng_hit[t];
        in->vel[t] = eng_hit_vel[t];
        in->lvl[t] = (uint8_t)lv;
        in->cut[t] = (uint8_t)clampi((cut >= 0 ? cut : proj.trk[t].par[TP_CUT]) + ((pats.gen.bloom * 48) >> 7), 0, 127);
        in->cls[t] = gx_bard_cls(proj.trk[t].par);
        if (lv > top) top = lv;
    }
    in->mute = (uint8_t)seq.mute;
    in->solo = (uint8_t)ui.solo;
    in->playing = seq.playing != 0;
    in->still = an.still;
    in->world_mode = garden_world;
    in->master = (uint8_t)top;
    in->scene = (uint8_t)seq.scene;
    in->energy = pats.gen.energy;
    in->evolve = pats.gen.evolve;
    in->bloom = pats.gen.bloom;
    in->roll_req = garden_roll_req;
    in->reset_req = garden_reset_req;
    garden_roll_req = garden_reset_req = 0;
    in->now = now;
    in->step = seq.step_tick;
}

static void draw_garden(void)
{
    uint32_t now = an.now, deco = an.deco, rpg_len = 0;
    const uint8_t *rpg = res_rpg(&rpg_len);
    int fresh = !gdn.started;
    char ch[16] = {0}, hb[12] = {0};
    if (fresh) {
        memset(gdn_pk, 0, sizeof gdn_pk);
        for (int t = 0; t < GD_N; t++)
            garden_feed(t);
        gdn_rr = 0;
    }
    for (int t = 0; t < GD_N; t++)
        gdn_pk[t] = ui_peak[t] > gdn_pk[t] ? ui_peak[t] : gdn_pk[t];
    uint32_t tick_ms = GD_TICK_MS;
#ifndef PLAT_HOST
    {
        uint32_t cpu = plat_cpu_pct();
        if (cpu >= 82u)
            tick_ms = 66u;
        else if (cpu >= 70u)
            tick_ms = 50u;
    }
#endif
    if (fresh || now - gdn.last >= tick_ms || garden_roll_req || garden_reset_req) {
        uint32_t h = 2166136261u;
        gd_in_t in;
        if (!fresh) {
            for (int k = 0; k < 2; k++) {
                garden_feed(gdn_rr);
                gdn_rr = (uint8_t)((gdn_rr + 1u) % GD_N);
            }
        }
        garden_gather(&in, now);
        gd_step(&gdn, &in);
        memset(gdn_pk, 0, sizeof gdn_pk);
        h = hash_u(h, (uint32_t)an.still | (uint32_t)LARGE << 1 | (uint32_t)pats.gen.prog << 8 |
                      (uint32_t)(pats.gen.prog ? seq.brain_chord : 0u));
        h = hash_u(h, (uint32_t)gen_hist.count << 16 | (uint32_t)gen_hist.cursor << 24 | (uint32_t)garden_world);
        h = hash_u(h, (uint32_t)GEN_LOCK(pats.gen) | ((uint32_t)GEN_FLAGS(pats.gen) << 8) |
                      ((uint32_t)GEN_FILL(pats.gen) << 12) | ((uint32_t)pats.gen.style << 16));
        gdn_h = gd_sig(&gdn, h, deco);
    }
    if (!begin_main(gdn_h))
        return;
    if (pats.gen.prog != HP_MANUAL)
        seq_gen_chord_name(&seq, ch);
    if (gen_hist.count > 0) {
        char *e = num_s((uint32_t)gen_hist.cursor + 1u, s_cat(hb, "H"));
        num_s(gen_hist.count, s_cat(e, "/"));
    }
    MAIN_BANDS {
        gx_draw_rpg(&gdn, rpg, rpg_len, ch, hb);
    }
}
