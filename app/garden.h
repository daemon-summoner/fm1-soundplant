/* SPDX-License-Identifier: MPL-2.0 */
/* SoundPlant Band RPG state, with no screen in it: 8 dynamic track bards marching across 6 worlds, fighting waves of
 * varied enemies and bosses with adaptive real-DPS pacing, party REPEL counter-waves, infinite 3-byte big-number
 * incremental scaling, 7 stackable visual relics, and Vampire Survivors-style 1-3x slot-machine chest rolls.
 * garden.c draws it in 60-row bands; tests/host/garden_test.c pins it. Pure integers only (no floats/doubles), stepped
 * from a caller-supplied clock so tests drive it deterministically without a screen or wall clock. */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "vec.h"

#define GD_N 8                                       /* 8 instrument tracks = 8 bards in the band */
#define GD_NE 4                                      /* active enemies in a wave (or 1 boss) */
#define GD_NP 20                                     /* projectiles + enemy shots + loot orbs */
#define GD_NPT 36                                    /* particles + musical note sparks */
#define GD_NPOP 10                                   /* floating damage / status popups */
#define GD_NRG 6                                     /* expanding shockwave / prism rings */
#define GD_NBM 8                                     /* beams, lightning bolts, sky pillars, hit-stars */
#define GD_NPD 4                                     /* bubbling acid puddles */
#define GD_TICK_MS 33u                               /* 30 Hz simulation cadence */
#define GD_NWORLD 6                                  /* 6 structurally distinct worlds */
#define GD_AUDIBLE 14u                               /* track meter floor */

/* Bard classes mapped dynamically from each track's engine / Flora synth source */
enum {
    GD_CLS_DRUM,     /* Kit -> Drum Paladin */
    GD_CLS_ACID,     /* Flora Acid 303 -> 303 Alchemist */
    GD_CLS_FM,       /* Flora FM / MIDI -> Keytar Mage */
    GD_CLS_CHORD,    /* Flora Chord -> Harp Cleric */
    GD_CLS_WT,       /* Flora Wavetable -> Synth Lancer */
    GD_CLS_MODAL,    /* Flora Modal -> Lute Archer */
    GD_CLS_SAMPLE,   /* Flora Sample/Slice/Grain -> Vinyl Summoner */
    GD_CLS_ANALOG,   /* Flora Analog -> Horn Berserker */
    GD_CLS_N
};

/* 6 distinct worlds (world_mode: 0 = Auto-Travel, 1..6 = locked to that world) */
enum {
    GD_W_FOREST,     /* 0: Deepwood */
    GD_W_COAST,      /* 1: Coral Coast */
    GD_W_CITY,       /* 2: Lantern City */
    GD_W_VALLEY,     /* 3: River Valley */
    GD_W_FORGE,      /* 4: Magma Forge */
    GD_W_ASTRAL,     /* 5: Astral Spire */
    GD_W_N
};
enum { GW_AUTO, GW_FOREST, GW_COAST, GW_CITY, GW_VALLEY, GW_FORGE, GW_ASTRAL, GW_N };

/* 7 stackable Vampire Survivors-style visual relics */
enum {
    GR_BLADES,       /* Orbit Blades circling frontline */
    GR_FAIRY,        /* Synth Familiar firing rapid pew-pew bolts */
    GR_TESLA,        /* Sky Thunder calling vertical lightning pillars */
    GR_AURA,         /* Solar Ring burning & shoving close foes */
    GR_MULTI,        /* Multishot +1 (extra projectiles, twin beams, cluster flasks) */
    GR_NOVA,         /* Crit Nova exploding shockwave rings on crits */
    GR_ECHO,         /* Echo Phantom afterimages + crit multiplier */
    GR_N
};

/* Projectile kinds (PR_NONE = free slot) */
enum {
    PR_NONE, PR_FISSURE, PR_FLASK, PR_ARROW, PR_FAIRY, PR_DISC, PR_CRESCENT,
    PR_ESHOT, PR_LOOT, PR_EQUIP
};

/* Instant FX kinds (BM_NONE = free slot) */
enum { BM_NONE, BM_BEAM, BM_BOLT, BM_PILLAR, BM_STAR, BM_SLASH };

/* Enemy kinds */
enum { EN_SLIME, EN_WISP, EN_GOLEM, EN_BOSS };

/* ---- 3-byte infinite big number: value = m * 10^e (m in 100..9999, or m=0,e=0) ---- */
typedef struct { uint16_t m; uint8_t e; } gd_num_t;

static inline gd_num_t gd_num_norm(uint32_t m, uint32_t e)
{
    gd_num_t r;
    if (!m) {
        r.m = 0, r.e = 0;
        return r;
    }
    while (m >= 10000u && e < 254u)
        m = (m + 5u) / 10u, e++;
    if (m >= 10000u)
        m = 9999u;
    r.m = (uint16_t)m, r.e = (uint8_t)e;
    return r;
}
static inline gd_num_t gd_num_u32(uint32_t v) { return gd_num_norm(v, 0); }

static __attribute__((noinline)) gd_num_t gd_num_add(gd_num_t a, gd_num_t b)
{
    if (!a.m)
        return b;
    if (!b.m)
        return a;
    if (a.e < b.e) {
        gd_num_t t = a;
        a = b, b = t;
    }
    {
        unsigned d = (unsigned)(a.e - b.e);
        uint32_t bm = b.m;
        if (d >= 5u)
            return a;
        while (d--)
            bm /= 10u;
        return gd_num_norm((uint32_t)a.m + bm, a.e);
    }
}

static __attribute__((noinline)) gd_num_t gd_num_sub(gd_num_t a, gd_num_t b)
{
    uint32_t am = a.m, bm = b.m;
    unsigned ae = a.e, be = b.e;
    if (!b.m || !a.m)
        return a;
    if (be > ae + 4u)
        return ((gd_num_t){0, 0});
    if (ae > be + 4u)
        return a;
    while (ae > be)
        am *= 10u, ae--;
    while (be > ae)
        bm *= 10u, be--;
    if (am <= bm)
        return ((gd_num_t){0, 0});
    return gd_num_norm(am - bm, ae);
}

/* Multiply by scale_q8 / 256 while preserving 3-4 digits of precision */
static __attribute__((noinline)) gd_num_t gd_num_mul_q8(gd_num_t a, uint32_t scale_q8)
{
    uint32_t m = a.m, e = a.e;
    if (!m || !scale_q8)
        return ((gd_num_t){0, 0});
    while (m < 1000u && e > 0u)
        m *= 10u, e--;
    while (scale_q8 > 65535u && e < 254u)
        scale_q8 = (scale_q8 + 5u) / 10u, e++;
    {
        uint32_t prod = (m * scale_q8) >> 8;
        if (!prod && m)
            prod = 1u;
        return gd_num_norm(prod, e);
    }
}

static __attribute__((noinline)) int gd_num_gt(gd_num_t a, gd_num_t b)
{
    uint32_t am = a.m, bm = b.m;
    unsigned ae = a.e, be = b.e;
    if (!am)
        return 0;
    if (!bm)
        return 1;
    while (am < 1000u && ae > 0u) am *= 10u, ae--;
    while (bm < 1000u && be > 0u) bm *= 10u, be--;
    return ae != be ? ae > be : am > bm;
}

/* Ratio a / b scaled to 0..255 (for HP bars at any exponent) */
static __attribute__((noinline)) uint8_t gd_num_ratio(gd_num_t a, gd_num_t b)
{
    uint32_t am = a.m, bm = b.m;
    unsigned ae = a.e, be = b.e;
    if (!am || !bm)
        return 0;
    while (am < 1000u && ae > 0u) am *= 10u, ae--;
    while (bm < 1000u && be > 0u) bm *= 10u, be--;
    if (ae > be + 2u)
        return 255u;
    if (be > ae + 3u)
        return 0u;
    while (ae > be) am *= 10u, ae--;
    while (be > ae) bm *= 10u, be--;
    {
        uint32_t r = am * 255u / bm;
        return (uint8_t)(r > 255u ? 255u : r);
    }
}

static int gd_put_u(char *out, int pos, uint32_t v)
{
    if (v >= 100u) out[pos++] = (char)('0' + v / 100u % 10u);
    if (v >= 10u) out[pos++] = (char)('0' + v / 10u % 10u);
    out[pos++] = (char)('0' + v % 10u);
    return pos;
}

/* Compact human string into out[10]: "42", "4.8K", "92M", "6.7T", "1.4QA", "8.2E45" */
static __attribute__((noinline)) void gd_num_fmt(gd_num_t v, char *out)
{
    static const char SUF[21] = "  K M B T QAQISXSPOC";
    uint32_t m = v.m, e = v.e;
    int pos = 0;
    if (!m) { out[0] = '0', out[1] = 0; return; }
    while (m >= 1000u && (m >= 10000u || e > 0u)) m = (m + 5u) / 10u, e++;
    {
        uint32_t mag = e, tmp = m, lead = m;
        while (tmp >= 10u) tmp /= 10u, mag++;
        if (mag < 3u) {
            while (e--) lead *= 10u;
            out[gd_put_u(out, 0, lead)] = 0;
            return;
        }
        while (lead >= 1000u) lead /= 10u;
        while (lead < 100u) lead *= 10u;
        {
            unsigned group = mag / 3u, rem = mag % 3u, d1 = lead / 100u, d2 = (lead / 10u) % 10u;
            out[pos++] = (char)('0' + d1);
            if (rem == 0u) { if (d2) out[pos++] = '.', out[pos++] = (char)('0' + d2); }
            else { out[pos++] = (char)('0' + d2); if (rem == 2u) out[pos++] = (char)('0' + lead % 10u); }
            if (group < 10u) {
                out[pos++] = SUF[group * 2u];
                if (SUF[group * 2u + 1u] != ' ') out[pos++] = SUF[group * 2u + 1u];
            } else {
                out[pos++] = 'E';
                pos = gd_put_u(out, pos, mag);
            }
            out[pos] = 0;
        }
    }
}

/* ---- Entities (positions in 1/16 pixel for buttery sub-pixel motion!) ---- */
typedef struct {
    int16_t x, y;                                    /* 1/16 px */
    uint8_t cls, vis, atk, hop, lunge, buff, shield, xp, xp_next, lv;
} gd_bard_t;

typedef struct {
    int16_t x, y, base_y, push_v;                    /* x, y, base_y in 1/16 px; push_v in 1/16 px/tick */
    gd_num_t hp, max_hp;
    uint8_t alive, kind, flash, jolt, slow, kb_cd, hop, hop_cd, ai_st, ai_tm, atk_cd, melee_cd, acid, phase, min_x;
} gd_enemy_t;

typedef struct {
    int16_t x, y, vx, vy;                            /* 1/16 px and 1/16 px/tick */
    gd_num_t dmg;
    uint8_t kind, trk, tgt, life, crit, aux;         /* aux: spin / hit_cd / is_chest */
} gd_proj_t;

typedef struct {
    int16_t x, y;
    int8_t vx, vy;                                   /* 1/4 px/tick */
    uint8_t life, max_life, trk, flags;              /* flags bit0: is_note, bit1: gold, bit2: cyan, bit3: white */
} gd_part_t;

typedef struct {
    int16_t x, y;
    int8_t vy;
    uint8_t life, col_id;                            /* 0..7 track ink, 8 gold crit, 9 cyan parry, 10 amber clash */
    char txt[8];
} gd_pop_t;

typedef struct {
    int16_t x, y;
    uint8_t r, max_r, squash, col_id;                /* squash: 1..16 (16 = circle, 6 = ground ellipse) */
} gd_ring_t;

typedef struct {
    int16_t x0, y0, x1, y1;
    uint8_t kind, life, max_life, col_id, w;
} gd_beam_t;

typedef struct {
    int16_t x, y;
    gd_num_t dmg;
    uint8_t r, life, trk;
} gd_puddle_t;

/* Slot-machine chest roll (1..3 mechanical reels with continuous vertical scroll & bounce!) */
typedef struct {
    uint8_t active, count, opened, jackpot;
    uint8_t timer, max_timer;
    int16_t x, y;                                    /* chest screen coords (whole px) */
    uint8_t item[3];                                 /* winning GR_* relic per reel */
    uint8_t lv[3];                                   /* resulting relic level */
    uint8_t lock_at[3];                              /* tick when each reel locks */
    uint8_t locked[3], flash[3];
    uint16_t reel_pos[3];                            /* 1/16 px vertical drum scroll (160 = 1 item row of 10px) */
    int16_t reel_vel[3];                             /* 1/16 px/tick drum velocity + spring settle */
} gd_roll_t;

typedef struct {
    uint32_t seed, wseed, acc, last, step;
    uint8_t started, alive, mute, solo, world_mode, playing, still, energy, evolve, bloom, scene, user;
    uint8_t seen[GD_N], lvl[GD_N];
    /* Everything from scroll through roll is hashed in one contiguous span (invariant under still mode) */
    uint32_t scroll;                                 /* scroll in 1/16 px */
    uint16_t wave, tick, lvl_base;
    int16_t momentum;                                /* -112..+128 (1/16 px shift) */
    uint8_t world, waves_in_world, asc, shake, repel_cd, stage_warp, relics[GR_N];
    uint8_t toast_life, toast_col;
    char toast[18];
    gd_num_t dmg_win, real_dps, dps_show;
    gd_bard_t b[GD_N];
    gd_enemy_t en[GD_NE];
    gd_proj_t pr[GD_NP];
    gd_part_t pt[GD_NPT];
    gd_pop_t pop[GD_NPOP];
    gd_ring_t rg[GD_NRG];
    gd_beam_t bm[GD_NBM];
    gd_puddle_t pd[GD_NPD];
    gd_roll_t roll;
} gd_t;

/* Engine telemetry snapshot gathered once per frame (33 ms) */
typedef struct {
    uint8_t hit[GD_N], vel[GD_N], lvl[GD_N], cut[GD_N], cls[GD_N];
    uint8_t mute, solo, playing, still, world_mode, master;
    uint8_t scene, energy, evolve, bloom, roll_req, reset_req;
    uint32_t now, step;
} gd_in_t;

static inline uint32_t gd_hash(uint32_t a, uint32_t b)
{
    uint32_t h = a * 0x9E3779B1u + b * 0x85EBCA77u + 0x165667B1u;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}
static __attribute__((noinline)) int gd_sin(unsigned a) { return vec_sin(a << 8) >> 5; }   /* -128..128 */
static __attribute__((noinline)) int gd_cos(unsigned a) { return vec_cos(a << 8) >> 5; }
static inline int gd_abs(int v) { return v < 0 ? -v : v; }
static inline unsigned gd_hits(uint8_t count, uint8_t *seen)
{
    unsigned n = (uint8_t)(count - *seen);
    *seen = count;
    return n;
}

static inline uint32_t gd_rng(gd_t *g)
{
    g->wseed = g->wseed * 1664525u + 1013904223u;
    return g->wseed;
}
static inline int gd_relics_total(const gd_t *g)
{
    int s = 0;
    for (int i = 0; i < GR_N; i++)
        s += g->relics[i];
    return s;
}
static inline int gd_active_enemies(const gd_t *g)
{
    int n = 0;
    for (int i = 0; i < GD_NE; i++)
        n += g->en[i].alive != 0;
    return n;
}
static inline int gd_active_bards(const gd_t *g)
{
    int n = 0;
    for (int i = 0; i < GD_N; i++)
        n += g->b[i].vis > 32u;
    return n;
}
static inline unsigned gd_act(const gd_t *g, int t)
{
    unsigned a = g->lvl[t];
    if (g->b[t].atk * 8u > a)
        a = g->b[t].atk * 8u;
    return a > 255u ? 255u : a;
}

static inline void gd_str_copy(char *dst, const char *src, int cap)
{
    int i = 0;
    for (; i < cap - 1 && src[i]; i++)
        dst[i] = src[i];
    dst[i] = 0;
}

/* World names shared by engine toasts and HUD renderer */
static const char *const GD_W_NAME[GD_NWORLD] = {"DEEPWOOD", "CORAL COAST", "LANTERN CITY", "RIVER VALLEY", "MAGMA FORGE", "ASTRAL SPIRE"};

/* Home formation coordinates (in whole px, staggered 2-row band formation on left) */
static const uint8_t GD_HOME_X[GD_N] = {86, 60, 38, 14, 68, 44, 48, 24};
static const uint8_t GD_HOME_Y[GD_N] = {92, 76, 73, 79, 96, 85, 98, 93};
static const uint8_t GD_CAMP_X[GD_N] = {54, 72, 92, 142, 160, 178, 64, 168};
static const uint8_t GD_CAMP_Y[GD_N] = {84, 92, 96, 96, 92, 84, 76, 76};

/* Feed each track's pattern hash into the adventure seed */
static __attribute__((noinline)) void gd_seed_feed(gd_t *g, int t, uint32_t h, int alive, uint8_t user)
{
    g->acc = gd_hash(g->acc, h + (uint32_t)t);
    g->alive = (uint8_t)(alive ? g->alive | 1u << t : g->alive & ~(1u << t));
    if (t == GD_N - 1) {
        uint32_t base = g->acc, s = gd_hash(base, user);
        g->acc = 0;
        if (!g->started || s != g->seed)
            g->seed = s;
        if (!g->started || user != g->user)
            g->wseed = gd_hash(base, 0x5EED00u + user) | 1u, g->user = user;
    }
}

/* ---- Spawn helpers ---- */
static __attribute__((noinline)) void gd_add_ring(gd_t *g, int x, int y, int r, int max_r, int sq, int col)
{
    int slot = 0;
    for (int i = 0; i < GD_NRG; i++) {
        if (!g->rg[i].max_r) { slot = i; break; }
        if (g->rg[i].r > g->rg[slot].r) slot = i;
    }
    g->rg[slot] = (gd_ring_t){(int16_t)x, (int16_t)y, (uint8_t)r, (uint8_t)max_r, (uint8_t)sq, (uint8_t)col};
}

static __attribute__((noinline)) void gd_add_beam(gd_t *g, int kind, int x0, int y0, int x1, int y1, int col, int life, int w)
{
    int slot = 0;
    for (int i = 0; i < GD_NBM; i++) {
        if (!g->bm[i].life) { slot = i; break; }
        if (g->bm[i].life < g->bm[slot].life) slot = i;
    }
    g->bm[slot] = (gd_beam_t){(int16_t)x0, (int16_t)y0, (int16_t)x1, (int16_t)y1, (uint8_t)kind, (uint8_t)life, (uint8_t)life, (uint8_t)col, (uint8_t)w};
}

static __attribute__((noinline)) void gd_add_pop(gd_t *g, int x, int y, const char *txt, int col)
{
    int slot = 0;
    for (int i = 0; i < GD_NPOP; i++) {
        if (!g->pop[i].life) { slot = i; break; }
        if (g->pop[i].life < g->pop[slot].life) slot = i;
    }
    g->pop[slot].x = (int16_t)(x << 4);
    g->pop[slot].y = (int16_t)(y << 4);
    g->pop[slot].vy = -10;
    g->pop[slot].life = 22;
    g->pop[slot].col_id = (uint8_t)col;
    gd_str_copy(g->pop[slot].txt, txt, (int)sizeof g->pop[slot].txt);
}

static __attribute__((noinline)) void gd_add_parts(gd_t *g, int x, int y, int n, int trk, int flags, int spd)
{
    for (int k = 0; k < n; k++) {
        int slot = -1;
        for (int i = 0; i < GD_NPT; i++)
            if (!g->pt[i].life) { slot = i; break; }
        if (slot < 0)
            break;
        uint32_t r = gd_rng(g);
        unsigned ang = r & 255u;
        int v = spd + (int)((r >> 8) % (unsigned)(spd + 1));
        g->pt[slot].x = (int16_t)(x << 4);
        g->pt[slot].y = (int16_t)(y << 4);
        g->pt[slot].vx = (int8_t)((gd_cos(ang) * v) >> 7);
        g->pt[slot].vy = (int8_t)(((gd_sin(ang) * v) >> 7) - 3);
        g->pt[slot].life = g->pt[slot].max_life = (uint8_t)(10u + ((r >> 16) % 12u));
        g->pt[slot].trk = (uint8_t)trk;
        g->pt[slot].flags = (uint8_t)flags;
    }
}

static __attribute__((noinline)) gd_proj_t *gd_alloc_proj(gd_t *g)
{
    int slot = 0;
    for (int i = 0; i < GD_NP; i++) {
        if (!g->pr[i].kind)
            return &g->pr[i];
        if (g->pr[i].life < g->pr[slot].life)
            slot = i;
    }
    return &g->pr[slot];
}
#define GD_PM(kind, trk, tgt, life, crit, aux) \
    ((uint32_t)(kind) | ((uint32_t)(trk) & 7u) << 8 | ((uint32_t)(tgt) & 7u) << 11 | \
     ((uint32_t)(life) & 255u) << 14 | ((uint32_t)(crit) & 1u) << 22 | ((uint32_t)(aux) & 255u) << 23)
static __attribute__((noinline)) void gd_spawn_proj(gd_t *g, int x, int y, int vx, int vy, gd_num_t dmg, uint32_t meta)
{
    gd_proj_t *p = gd_alloc_proj(g);
    p->x = (int16_t)x, p->y = (int16_t)y, p->vx = (int16_t)vx, p->vy = (int16_t)vy;
    p->dmg = dmg;
    p->kind = (uint8_t)(meta & 255u);
    p->trk = (uint8_t)((meta >> 8) & 7u);
    p->tgt = (uint8_t)((meta >> 11) & 7u);
    p->life = (uint8_t)((meta >> 14) & 255u);
    p->crit = (uint8_t)((meta >> 22) & 1u);
    p->aux = (uint8_t)((meta >> 23) & 255u);
}

/* Smooth exponential incremental base damage: scales infinitely with wave, relics & ascensions */
static __attribute__((noinline)) gd_num_t gd_base_dmg(const gd_t *g)
{
    gd_num_t d = gd_num_u32(14u);
    /* Every 10 waves = x4.0 (~1.15x/wave); every relic = x1.22; every Ascension = x10 */
    unsigned w = g->wave > 0 ? g->wave - 1u : 0u;
    unsigned tens = w / 10u, rem = w % 10u;
    for (unsigned k = 0; k < tens && d.e < 245u; k++)
        d = gd_num_mul_q8(d, 1024u);                 /* x4.0 */
    for (unsigned k = 0; k < rem; k++)
        d = gd_num_mul_q8(d, 294u);                  /* x1.15 */
    for (int k = 0; k < gd_relics_total(g); k++)
        d = gd_num_mul_q8(d, 312u);                  /* x1.22 per relic */
    for (unsigned k = 0; k < g->asc && d.e < 245u; k++)
        d = gd_num_mul_q8(d, 2560u);                 /* x10 per Ascension */
    return d;
}

/* Start a choreographed 1-3x slot-machine chest roll! */
static __attribute__((noinline)) void gd_start_roll(gd_t *g, int force_count, int cx, int cy)
{
    unsigned r = gd_rng(g) & 127u;
    int cnt = force_count ? force_count : (r < 30u ? 3 : r < 74u ? 2 : 1);
    gd_roll_t *rl = &g->roll;
    memset(rl, 0, sizeof *rl);
    rl->active = 1;
    rl->count = (uint8_t)cnt;
    rl->jackpot = cnt == 3;
    rl->max_timer = rl->timer = (uint8_t)(66 + cnt * 28);
    rl->x = (int16_t)(cx < 48 ? 48 : cx > 192 ? 192 : cx);
    rl->y = (int16_t)(cy < 54 ? 54 : cy > 96 ? 96 : cy);
    for (int i = 0; i < cnt; i++) {
        uint8_t pick = (uint8_t)(gd_rng(g) % GR_N);
        rl->item[i] = pick;
        rl->lock_at[i] = (uint8_t)(38 + i * 22);
        /* Start drum offset + fast spin velocity (160 subpx = 10px per slot item) */
        rl->reel_pos[i] = (uint16_t)(((pick + 3u + (unsigned)i * 2u) % GR_N) * 160u);
        rl->reel_vel[i] = (int16_t)(72 + i * 10);
    }
    gd_add_ring(g, rl->x, rl->y, 2, 22, 7, 9);
}

static __attribute__((noinline)) void gd_spawn_wave(gd_t *g)
{
    static const uint8_t COMPS[3][4] = {{EN_SLIME, EN_WISP, EN_GOLEM, 255}, {EN_SLIME, EN_SLIME, EN_WISP, EN_GOLEM}, {EN_WISP, EN_SLIME, EN_GOLEM, EN_WISP}};
    int stage_w = (int)((g->wave - 1u) % 3u); /* 0 = X-1 Skirmish, 1 = X-2 Vanguard, 2 = X-3 Stage Boss */
    int is_boss = (g->wave > 0 && stage_w == 2);
    int act_n = gd_active_bards(g);
    gd_num_t base = gd_base_dmg(g), est, ref, pool;
    if (act_n < 1)
        act_n = 1;
    /* Snappy roguelike stage pacing (~6s wave 1, ~7.5s wave 2, ~12.5s Stage Boss = ~26s/stage) */
    est = gd_num_mul_q8(base, (uint32_t)act_n * (640u + (uint32_t)g->energy * 5u));
    ref = gd_num_gt(g->real_dps, est) ? gd_num_mul_q8(g->real_dps, 244u) : est;
    pool = gd_num_mul_q8(ref, is_boss ? 3200u : stage_w ? 1920u : 1536u);
    memset(g->en, 0, sizeof g->en);
    if (is_boss) {
        gd_enemy_t *e = &g->en[0];
        e->alive = 1, e->kind = EN_BOSS;
        e->x = 242 << 4, e->y = e->base_y = 74 << 4, e->min_x = 118;
        e->hp = e->max_hp = pool;
        e->ai_tm = 45, e->atk_cd = 44;
        return;
    }
    {
        const uint8_t *comp = COMPS[g->wave % 3u];
        int cnt = comp[3] == 255 ? 3 : 4;
        gd_num_t each = gd_num_mul_q8(pool, cnt == 3 ? 85u : 64u);
        for (int i = 0; i < cnt; i++) {
            gd_enemy_t *e = &g->en[i];
            uint8_t k = comp[i];
            uint32_t r = gd_rng(g);
            e->alive = 1, e->kind = k;
            e->x = (int16_t)((232 + i * 24 + (int)(r % 14u)) << 4);
            if (k == EN_SLIME) {
                e->y = e->base_y = (int16_t)((88 + (i & 1) * 9) << 4);
                e->min_x = (uint8_t)(104 + (i % 3) * 5);
                e->hp = e->max_hp = gd_num_mul_q8(each, 185u);
                e->hop_cd = (uint8_t)(14 + i * 11);
            } else if (k == EN_WISP) {
                e->y = e->base_y = (int16_t)((69 + (i & 1) * 10) << 4);
                e->min_x = (uint8_t)(146 + (i & 1) * 14);
                e->hp = e->max_hp = gd_num_mul_q8(each, 205u);
                e->ai_tm = (uint8_t)(30 + i * 14);
            } else {
                e->y = e->base_y = (int16_t)((82 + (i & 1) * 8) << 4);
                e->min_x = 112;
                e->hp = e->max_hp = gd_num_mul_q8(each, 396u);
            }
            e->phase = (uint8_t)(i * 47 + (r >> 8 & 63u));
            e->atk_cd = (uint8_t)(46 + i * 22);
        }
    }
}

/* Pick closest onscreen living enemy (-1 if none) */
static __attribute__((noinline)) int gd_pick_enemy(const gd_t *g, int skip)
{
    int best = -1;
    for (int i = 0; i < GD_NE; i++) {
        if (!g->en[i].alive || i == skip || (g->en[i].x >> 4) > 218)
            continue;
        if (best < 0 || g->en[i].x < g->en[best].x)
            best = i;
    }
    return best;
}

static __attribute__((noinline)) void gd_damage(gd_t *g, int ei, gd_num_t dmg, int trk, int crit, int kb_q4, int fx_kind)
{
    gd_enemy_t *e = &g->en[ei];
    int cx, cy;
    char buf[8];
    if (!e->alive || (e->x >> 4) > 218)
        return;
    if (crit && g->relics[GR_ECHO])
        dmg = gd_num_mul_q8(dmg, 256u + (uint32_t)g->relics[GR_ECHO] * 90u);
    g->dmg_win = gd_num_add(g->dmg_win, dmg);
    e->hp = gd_num_sub(e->hp, dmg);
    e->flash = 3;
    /* Brief stagger-slow + crisp 2-3px visual hit-jolt without pinning enemies back */
    if (e->slow < (crit ? 9u : 5u))
        e->slow = (uint8_t)(crit ? 9u : 5u);
    e->jolt = (uint8_t)(crit ? 3u : 2u);
    /* Only heavy hits (crits, drum fissures, horn blasts) impart capped cooldown-gated knockback */
    if ((crit || kb_q4 >= 24) && !e->kb_cd) {
        static const uint8_t EN_RES[4] = {16, 16, 6, 5};
        int imp = ((crit ? 24 : 18) * (kb_q4 > 26 ? 26 : kb_q4) * EN_RES[e->kind & 3]) >> 8;
        int cap = e->kind == EN_BOSS ? 26 : 42;
        e->push_v = (int16_t)(e->push_v + imp > cap ? cap : e->push_v + imp);
        e->kb_cd = 14;
    }
    g->momentum = (int16_t)(g->momentum + (crit ? 12 : 4));
    if (g->momentum > 128) g->momentum = 128;
    if (crit && g->shake < 4u) g->shake = (uint8_t)(g->shake + 2u);

    cx = (e->x >> 4) + (e->kind == EN_BOSS ? 11 : 7);
    cy = (e->y >> 4) + (e->kind == EN_BOSS ? 9 : 6);
    gd_add_beam(g, fx_kind, cx, cy, crit ? 7 : 4, 0, crit ? 8 : trk, 6, 1);
    if (crit && g->relics[GR_NOVA])
        gd_add_ring(g, cx, cy, 3, 16 + g->relics[GR_NOVA] * 4, 12, 6);
    gd_num_fmt(dmg, buf);
    if (crit) {
        int l = 0;
        while (l < 6 && buf[l]) l++;
        buf[l] = '!', buf[l + 1] = 0;
    }
    gd_add_pop(g, cx - 4 + (int)(gd_rng(g) & 7u), (e->y >> 4) - 3, buf, crit ? 8 : trk);
    gd_add_parts(g, cx, cy, crit ? 5 : 2, trk, crit ? 3 : 0, crit ? 8 : 5);

    if (!e->hp.m) {
        int was_boss = e->kind == EN_BOSS;
        e->alive = 0;
        g->shake = (uint8_t)(was_boss ? 5u : (g->shake < 2u ? 2u : g->shake));
        gd_add_parts(g, cx, cy, was_boss ? 12 : 6, trk, 3, 9);
        if (was_boss) {
            gd_start_roll(g, (gd_rng(g) & 127u) < 61u ? 3 : 2, cx, cy);
        } else if (!g->roll.active && (gd_rng(g) & 127u) < 20u) {
            gd_start_roll(g, 1, cx, cy);
        } else if (trk >= 0 && trk < GD_N) {
            gd_spawn_proj(g, cx << 4, cy << 4, -10, -36, ((gd_num_t){0, 0}), GD_PM(PR_LOOT, trk, trk, 40, 0, (gd_rng(g) & 3u) == 0u));
        }
        if (trk >= 0 && trk < GD_N) {
            gd_bard_t *b = &g->b[trk];
            b->xp = (uint8_t)(b->xp + (was_boss ? 12u : 4u));
            if (b->xp >= b->xp_next) {
                b->xp = 0;
                if (b->lv < 255u) b->lv++;
                b->xp_next = (uint8_t)(b->xp_next < 200u ? b->xp_next + (b->xp_next >> 2) + 4u : 250u);
                gd_add_pop(g, b->x >> 4, (b->y >> 4) - 9, "LVL UP!", 8);
                gd_add_ring(g, (b->x >> 4) + 8, (b->y >> 4) + 8, 2, 18, 10, 8);
            }
        }
    }
}

static __attribute__((noinline)) void gd_bard_attack(gd_t *g, int t, int vel, int cut)
{
    int ei = gd_pick_enemy(g, -1);
    gd_bard_t *b = &g->b[t];
    gd_enemy_t *e;
    gd_num_t dmg;
    int sx, sy, tx, ty, crit, extra;
    if (ei < 0)
        return;
    e = &g->en[ei];
    crit = vel > 110 || (gd_rng(g) & 127u) < (18u + g->asc * 8u + g->relics[GR_NOVA] * 5u);
    dmg = gd_num_mul_q8(gd_base_dmg(g), (uint32_t)(180u + vel * 2u));
    if (b->buff)
        dmg = gd_num_mul_q8(dmg, 345u);
    if (crit)
        dmg = gd_num_mul_q8(dmg, 560u);
    extra = g->relics[GR_MULTI] + (g->asc > 0 ? 1 : 0);
    if (extra > 2) extra = 2;

    b->atk = 16;
    sx = (b->x >> 4) + 14, sy = (b->y >> 4) + 7;
    tx = (e->x >> 4) + (e->kind == EN_BOSS ? 11 : 7), ty = (e->y >> 4) + (e->kind == EN_BOSS ? 9 : 6);

    switch (b->cls) {
    case GD_CLS_DRUM: {
        b->hop = 16, b->lunge = 16;
        if (g->shake < 2u) g->shake = 2u;
        gd_add_ring(g, (b->x >> 4) + 10, (b->y >> 4) + 14, 3, 24 + (g->bloom >> 3), 5, t);
        gd_spawn_proj(g, (sx + 2) << 4, ((b->y >> 4) + 13) << 4, 58, 0, dmg, GD_PM(PR_FISSURE, t, ei, 42, crit, 0));
        if (extra > 0)
            gd_add_beam(g, BM_PILLAR, tx, (e->y >> 4) + 12, tx, (e->y >> 4) - 14, t, 9, 2);
        break;
    }
    case GD_CLS_ACID: {
        int n = extra > 0 ? 2 : 1;
        for (int k = 0; k < n; k++) {
            int ti = k ? gd_pick_enemy(g, ei) : ei;
            if (ti < 0) ti = ei;
            {
                int ttx = (g->en[ti].x >> 4) + 7, tty = (g->en[ti].y >> 4) + 7, tf = 20 + k * 4;
                int vx = ((ttx - sx) * (k ? 11 : 13)) >> 4;
                int vy = (((tty - sy) * (k ? 11 : 13)) >> 4) - 36;
                gd_spawn_proj(g, sx << 4, (sy - 2) << 4, vx, vy,
                              gd_num_mul_q8(dmg, n == 1 ? 256u : 128u), GD_PM(PR_FLASK, t, ti, tf + 1, crit, 0));
            }
        }
        break;
    }
    case GD_CLS_FM:
    case GD_CLS_WT: {
        int fm = b->cls == GD_CLS_FM, e2 = (fm || extra > 0) ? gd_pick_enemy(g, ei) : -1;
        if (fm) b->hop = 8; else b->lunge = 16, gd_add_beam(g, BM_STAR, sx + 2, sy, 5, 0, 11, 5, 1);
        gd_add_beam(g, fm ? BM_BOLT : BM_BEAM, sx + (fm ? 0 : 2), sy, tx + (fm ? 0 : 10), ty, t, fm ? 8 : 10, fm ? 1 : (uint8_t)(1 + (cut >> 5) + (extra > 0)));
        gd_damage(g, ei, dmg, t, crit, fm ? 16 : 20, fm ? BM_STAR : BM_SLASH);
        if (e2 >= 0) {
            int x2 = (g->en[e2].x >> 4) + (fm ? 7 : 10), y2 = (g->en[e2].y >> 4) + 6;
            gd_add_beam(g, fm ? BM_BOLT : BM_BEAM, fm ? tx : sx + 2, fm ? ty : sy, x2, y2, t, fm ? 7 : 8, fm ? 0 : 1);
            gd_damage(g, e2, gd_num_mul_q8(dmg, fm ? 166u : 140u), t, 0, fm ? 12 : 14, fm ? BM_STAR : BM_SLASH);
        }
        if (fm && (g->relics[GR_TESLA] || g->asc))
            gd_add_beam(g, BM_PILLAR, tx, 12, tx, ty + 4, 8, 9, 2);
        break;
    }
    case GD_CLS_CHORD: {
        b->hop = 9;
        gd_add_ring(g, tx, ty, 2, 24 + (g->bloom >> 3), 11, t);
        gd_add_ring(g, (b->x >> 4) + 8, (b->y >> 4) + 8, 2, 22, 7, t);
        gd_add_parts(g, (b->x >> 4) + 12, (b->y >> 4) + 4, 3, t, 1, 4);
        for (int i = 0; i < GD_NE; i++)
            if (g->en[i].alive && (g->en[i].x >> 4) <= 218)
                gd_damage(g, i, gd_num_mul_q8(dmg, 154u), t, crit, 14, BM_STAR);
        for (int i = 0; i < GD_N; i++)
            if (g->b[i].vis > 120u)
                g->b[i].buff = 46;
        break;
    }
    case GD_CLS_MODAL:
    case GD_CLS_SAMPLE:
    case GD_CLS_ANALOG: {
        int n = b->cls == GD_CLS_MODAL ? 1 + extra : b->cls == GD_CLS_SAMPLE ? (extra >= 2 ? 2 : 1) : (extra > 0 ? 2 : 1);
        int kind = b->cls == GD_CLS_MODAL ? PR_ARROW : b->cls == GD_CLS_SAMPLE ? PR_DISC : PR_CRESCENT;
        gd_num_t pd = gd_num_mul_q8(dmg, b->cls == GD_CLS_SAMPLE ? 118u : (n == 1 ? 256u : n == 2 ? 128u : 85u));
        if (b->cls == GD_CLS_ANALOG) b->lunge = 11;
        for (int k = 0; k < n; k++) {
            int ti = (b->cls == GD_CLS_MODAL && k) ? gd_pick_enemy(g, ei) : ei;
            if (ti < 0) ti = ei;
            int px = sx + (b->cls == GD_CLS_ANALOG ? k * 7 : 0);
            int py = sy + (b->cls == GD_CLS_MODAL ? -3 + k * 3 : b->cls == GD_CLS_SAMPLE ? -k * 6 : 0);
            int vx = b->cls == GD_CLS_SAMPLE ? 66 : b->cls == GD_CLS_MODAL ? 50 : 46;
            int vy = b->cls == GD_CLS_MODAL ? -24 + k * 15 : (((ty - sy) * (b->cls == GD_CLS_SAMPLE ? 11 : 7)) >> 4);
            int aux = b->cls == GD_CLS_ANALOG ? (5 + (k ? 2 : 0)) : 0;
            gd_spawn_proj(g, px << 4, py << 4, vx, vy, pd, GD_PM(kind, t, ti, 48, crit, aux));
        }
        break;
    }
    }
}

static __attribute__((noinline)) void gd_first(gd_t *g, const gd_in_t *in)
{
    uint32_t keep_seed = g->seed, keep_wseed = g->wseed ? g->wseed : 0x5EED1234u;
    uint8_t keep_alive = g->alive, keep_user = g->user;
    memset(g, 0, sizeof *g);
    g->seed = keep_seed, g->wseed = keep_wseed, g->alive = keep_alive, g->user = keep_user;
    g->wave = 1, g->lvl_base = 1;
    g->world_mode = in->world_mode;
    g->world = in->world_mode ? (uint8_t)((in->world_mode - 1u) % GD_NWORLD) : 0u;
    g->scene = in->scene;
    for (int t = 0; t < GD_N; t++) {
        g->seen[t] = in->hit[t];
        g->b[t].cls = in->cls[t] % GD_CLS_N;
        g->b[t].x = (int16_t)(GD_HOME_X[t] << 4);
        g->b[t].y = (int16_t)(GD_HOME_Y[t] << 4);
        g->b[t].vis = (in->mute >> t & 1u) ? 0u : 255u;
        g->b[t].lv = 1, g->b[t].xp_next = 10;
    }
    g->dps_show = gd_num_u32(24u);
    gd_spawn_wave(g);
    g->step = in->step, g->last = in->now, g->started = 1;
}

static __attribute__((noinline)) void gd_step_roll(gd_t *g)
{
    gd_roll_t *rl = &g->roll;
    unsigned el = (unsigned)(rl->max_timer - rl->timer);
    if (!rl->opened && el >= 16u) {
        rl->opened = 1;
        if (g->shake < 3u) g->shake = (uint8_t)(rl->jackpot ? 3u : 2u);
        gd_add_ring(g, rl->x, rl->y - 4, 3, rl->jackpot ? 44 : 28, 10, 9);
        gd_add_parts(g, rl->x, rl->y - 8, rl->jackpot ? 10 : 6, 0, 3, 9);
    }
    for (int i = 0; i < rl->count; i++) {
        int tp = (int)((unsigned)rl->item[i] * 160u), np;
        if (rl->flash[i]) rl->flash[i]--;
        if (!rl->locked[i]) {
            if (el < rl->lock_at[i]) {
                if ((unsigned)(rl->lock_at[i] - el) < 14u && rl->reel_vel[i] > 18)
                    rl->reel_vel[i] = (int16_t)(rl->reel_vel[i] - 4);
                np = (int)rl->reel_pos[i] + rl->reel_vel[i];
            } else {
                rl->locked[i] = 1, rl->flash[i] = 10, rl->reel_vel[i] = -24;
                np = tp + 48;
                if (g->relics[rl->item[i]] < 5u) g->relics[rl->item[i]]++;
                rl->lv[i] = g->relics[rl->item[i]];
                if (g->shake < 2u) g->shake = (uint8_t)((rl->jackpot && i == rl->count - 1) ? 3u : 1u);
                gd_add_parts(g, 120, 30 + i * 11, 5, rl->item[i] & 7, 3, 7);
                gd_spawn_proj(g, 120 << 4, (30 + i * 11) << 4, -24, -18, ((gd_num_t){0, 0}), GD_PM(PR_EQUIP, rl->item[i], i, 24, 1, 1));
            }
        } else {
            int df = tp - (int)rl->reel_pos[i];
            if (df > GR_N * 80) df -= GR_N * 160;
            else if (df < -GR_N * 80) df += GR_N * 160;
            rl->reel_vel[i] = (int16_t)(((rl->reel_vel[i] + (df >> 1)) * 9) >> 4);
            np = (gd_abs(df) > 4 || gd_abs(rl->reel_vel[i]) > 4) ? (int)rl->reel_pos[i] + rl->reel_vel[i] : tp;
        }
        rl->reel_pos[i] = (uint16_t)((unsigned)(np + GR_N * 160) % (GR_N * 160u));
    }
    if (!(--rl->timer))
        rl->active = 0;
}

static __attribute__((noinline)) void gd_step(gd_t *g, const gd_in_t *in)
{
    int playing = in->playing != 0;
    if (!g->started || in->reset_req)
        gd_first(g, in);
    g->mute = in->mute, g->solo = in->solo, g->playing = (uint8_t)playing, g->still = in->still;
    g->energy = in->energy, g->evolve = in->evolve, g->bloom = in->bloom;
    g->world_mode = in->world_mode;
    if (in->world_mode)
        g->world = (uint8_t)((in->world_mode - 1u) % GD_NWORLD);
    g->scene = in->scene;
    for (int t = 0; t < GD_N; t++)
        g->b[t].cls = in->cls[t] % GD_CLS_N;

    /* Still mode (Setup > MOTION = still): freeze completely and consume hits without mutating state */
    if (in->still) {
        for (int t = 0; t < GD_N; t++) {
            g->seen[t] = in->hit[t];
            g->lvl[t] = 0;
        }
        g->shake = 0;
        g->step = in->step, g->last = in->now;
        return;
    }

    g->tick++;
    if (g->shake) g->shake--;
    if (g->repel_cd) g->repel_cd--;
    if (g->toast_life) g->toast_life--;

    if (in->roll_req && !g->roll.active)
        gd_start_roll(g, 0, 124, 90);

    if (playing)
        g->scroll += (uint32_t)(10u + (in->energy >> 3) + (g->stage_warp ? 28u : 0u));

    /* Process track note hits -> dynamic bard attacks! */
    for (int t = 0; t < GD_N; t++) {
        unsigned n = gd_hits(in->hit[t], &g->seen[t]);
        int heard = !(in->mute >> t & 1u);
        g->lvl[t] = heard ? in->lvl[t] : 0u;
        if (!heard)
            continue;
        if (n > 2u) n = 2u;
        while (n--) {
            if (!playing && !gd_active_enemies(g))
                gd_spawn_wave(g);
            gd_bard_attack(g, t, in->vel[t] ? in->vel[t] : 84, in->cut[t]);
        }
    }

    /* Update 8 bards: smooth stride in/out on mute/solo, campfire formation when stopped */
    for (int t = 0; t < GD_N; t++) {
        gd_bard_t *b = &g->b[t];
        int heard = !(in->mute >> t & 1u);
        int want_vis = heard ? 255 : 0;
        int tx, ty, push;
        b->vis = (uint8_t)(b->vis + ((want_vis - (int)b->vis) >> 2));
        if (want_vis && b->vis > 250u) b->vis = 255u;
        if (!want_vis && b->vis < 5u) b->vis = 0u;
        if (b->atk) b->atk--;
        if (b->hop) b->hop--;
        if (b->lunge) b->lunge--;
        if (b->buff) b->buff--;
        if (b->shield) b->shield--;
        push = playing ? ((g->momentum * (GD_HOME_X[t] > 55 ? 14 : 7)) >> 4) : 0;
        tx = (playing ? ((in->solo >> t & 1u) ? 74 : (int)GD_HOME_X[t]) : (int)GD_CAMP_X[t]) << 4;
        ty = (playing ? ((in->solo >> t & 1u) ? 88 : (int)GD_HOME_Y[t]) : (int)GD_CAMP_Y[t]) << 4;
        tx += push - ((255 - (int)b->vis) * 2);
        b->x = (int16_t)(b->x + ((tx - b->x) >> 2));
        b->y = (int16_t)(b->y + ((ty - b->y) >> 2));
    }

    /* Active visualized relics firing in rhythm during combat */
    if (playing) {
        int ei = gd_pick_enemy(g, -1);
        gd_num_t bd = gd_base_dmg(g);
        if (g->relics[GR_FAIRY] && ei >= 0 && (g->tick & (g->relics[GR_FAIRY] >= 3u ? 7u : 15u)) == 0u)
            gd_spawn_proj(g, 76 << 4, 58 << 4, 62, (g->en[ei].y - (58 << 4)) >> 4,
                          gd_num_mul_q8(bd, 115u * g->relics[GR_FAIRY]), GD_PM(PR_FAIRY, 3, ei, 36, 0, 0));
        if (g->relics[GR_TESLA] && ei >= 0 && (g->tick & (g->relics[GR_TESLA] >= 3u ? 15u : 31u)) == 0u) {
            int tx = (g->en[ei].x >> 4) + (g->en[ei].kind == EN_BOSS ? 11 : 7), ty = (g->en[ei].y >> 4) + 6;
            gd_add_beam(g, BM_PILLAR, tx, 12, tx, ty + 4, 8, 10, 2);
            gd_damage(g, ei, gd_num_mul_q8(bd, 280u * g->relics[GR_TESLA]), 2, 1, 14, BM_STAR);
        }
        if ((g->relics[GR_BLADES] || g->relics[GR_AURA]) && (g->tick & 15u) == 0u) {
            for (int i = 0; i < GD_NE; i++)
                if (g->en[i].alive && (g->en[i].x >> 4) < 134) {
                    if (g->relics[GR_BLADES])
                        gd_damage(g, i, gd_num_mul_q8(bd, 128u * g->relics[GR_BLADES]), 0, 0, 22, BM_SLASH);
                    if (g->relics[GR_AURA])
                        gd_damage(g, i, gd_num_mul_q8(bd, 90u * g->relics[GR_AURA]), 7, 0, 14, BM_STAR);
                }
        }
    }

    /* Update enemies: distinct per-archetype movement + roguelike stage-by-stage progression + Party REPEL! */
    if (playing) {
        g->momentum = (int16_t)((g->momentum * 15) >> 4);
        if (g->stage_warp) {
            if ((g->stage_warp & 3u) == 0u)
                gd_add_parts(g, 110 + (int)(gd_rng(g) & 31u), 76 + (int)((gd_rng(g) >> 6) & 15u), 2, 0, 5, 7);
            if (--g->stage_warp == 14u) {
                /* Midpoint portal flash: advance sequentially to the next biome (Stage 1..6 -> Loop +1) */
                int looped = 0;
                if (!g->world_mode) {
                    if (g->world + 1u >= GD_NWORLD) {
                        g->world = 0;
                        looped = 1;
                    } else {
                        g->world++;
                    }
                } else if (((g->wave - 1u) % (3u * GD_NWORLD)) == 0u && g->wave > 1u) {
                    looped = 1;
                }
                if (looped && g->asc < 99u) {
                    g->asc++;
                    char *dst = g->toast;
                    dst[0] = 'L', dst[1] = 'O', dst[2] = 'O', dst[3] = 'P', dst[4] = ' ';
                    int pos = gd_put_u(dst, 5, (uint32_t)g->asc + 1u);
                    dst[pos++] = '!', dst[pos] = 0;
                    g->toast_col = 8, g->toast_life = 76;
                } else {
                    gd_str_copy(g->toast, GD_W_NAME[g->world], (int)sizeof g->toast);
                    g->toast_col = 9, g->toast_life = 68;
                }
                gd_add_ring(g, 120, 68, 6, 86, 12, 9);
            } else if (!g->stage_warp) {
                gd_spawn_wave(g);
            }
        } else if (!gd_active_enemies(g)) {
            int beat_boss = (g->wave > 0 && (g->wave % 3u) == 0u);
            if (beat_boss && g->roll.active) {
                /* Let the Boss Jackpot chest roll finish before sprinting through the stage portal */
            } else {
                g->wave++;
                g->lvl_base = (uint16_t)(1u + ((g->wave * 21u) >> 4));
                if (beat_boss) {
                    g->stage_warp = 28u;
                    g->waves_in_world = 0;
                    gd_str_copy(g->toast, "STAGE CLEAR!", (int)sizeof g->toast);
                    g->toast_col = 8, g->toast_life = 28;
                } else {
                    g->waves_in_world = (uint8_t)((g->wave - 1u) % 3u);
                    gd_spawn_wave(g);
                }
            }
        }
        {
            static const int8_t EN_ENT[4] = {42, 36, 18, 28}, EN_REP[4] = {124, 124, 92, 84};
            int front = 0, act_b = gd_active_bards(g);
            for (int t = 0; t < GD_N; t++)
                if (g->b[t].vis > 128u) { front = t; break; }
            for (int i = 0; i < GD_NE; i++) {
                gd_enemy_t *e = &g->en[i];
                int mv = 0;
                if (!e->alive)
                    continue;
                if ((e->x >> 4) > 206) {
                    e->x = (int16_t)(e->x - EN_ENT[e->kind & 3]);
                } else {
                    if (e->kind == EN_BOSS) {
                        if (!e->ai_tm--) e->ai_st = (uint8_t)((e->ai_st + 1u) % 3u), e->ai_tm = e->ai_st == 1 ? 28 : e->ai_st == 2 ? 32 : 46;
                        mv = e->ai_st == 1 ? -22 : e->ai_st == 2 ? 14 : -4;
                        e->y = (int16_t)(e->base_y + ((gd_sin(e->phase) * 4) >> 3));
                    } else if (e->kind == EN_SLIME) {
                        if (e->hop) e->hop--, mv = -24;
                        else if (!e->hop_cd--) e->hop = 11, e->hop_cd = (uint8_t)(16u + (gd_rng(g) % 14u));
                        else mv = -2;
                    } else if (e->kind == EN_WISP) {
                        if (!e->ai_tm--) e->ai_st ^= 1u, e->ai_tm = e->ai_st ? 34 : 26;
                        mv = e->ai_st ? 10 : -17;
                        e->y = (int16_t)(e->base_y + ((gd_sin((unsigned)e->phase * 2u) * 8) >> 3));
                    } else {
                        mv = gd_sin(e->phase) > 32 ? -7 : -2;
                    }
                    if (e->slow) { e->slow--; if (mv < 0) mv = (mv * 7) >> 4; }
                    if (e->kb_cd) e->kb_cd--;
                    if (e->jolt) e->jolt--;
                    e->x = (int16_t)(e->x + e->push_v + mv);
                    e->push_v = (int16_t)((e->push_v * 11) >> 4);
                    if (e->x > (214 << 4)) e->x = 214 << 4, e->push_v = 0;
                    if (e->push_v > 38 && (g->tick & 1u))
                        gd_add_parts(g, (e->x >> 4) + 4, (e->y >> 4) + 11, 1, 0, 8, 3);
                    if ((e->x >> 4) <= e->min_x) {
                        e->x = (int16_t)(e->min_x << 4);
                        if (e->kind == EN_WISP) {
                            e->ai_st = 1, e->ai_tm = 32;
                        } else {
                            gd_bard_t *fb = &g->b[front];
                            g->momentum = (int16_t)(g->momentum - 10 < -112 ? -112 : g->momentum - 10);
                            if (!g->repel_cd) {
                                g->repel_cd = 34, g->momentum = 96;
                                if (g->shake < 3u) g->shake = 3u;
                                fb->shield = 10, fb->lunge = 16, fb->hop = 11;
                                gd_add_ring(g, (fb->x >> 4) + 12, (fb->y >> 4) + 9, 4, 48, 9, 9);
                                gd_add_parts(g, (fb->x >> 4) + 14, (fb->y >> 4) + 8, 7, front, 5, 8);
                                gd_add_pop(g, (fb->x >> 4) + 6, (fb->y >> 4) - 6, "REPEL!", 9);
                                for (int j = 0; j < GD_NE; j++) {
                                    gd_enemy_t *en = &g->en[j];
                                    if (en->alive && (en->x >> 4) < 168) {
                                        en->push_v = EN_REP[en->kind & 3], en->slow = 10, en->flash = 3;
                                        if (en->kind == EN_SLIME) en->hop = 10;
                                        if (en->kind == EN_BOSS) en->ai_st = 2, en->ai_tm = 30;
                                    }
                                }
                            } else if (!e->melee_cd--) {
                                e->melee_cd = 18, fb->shield = 7, e->push_v = 42;
                                gd_add_parts(g, (e->x >> 4) - 2, (e->y >> 4) + 8, 4, 0, 2, 6);
                                gd_add_pop(g, (fb->x >> 4) + 10, (fb->y >> 4) - 4, "CLASH!", 10);
                            }
                        }
                    }
                }
                if (e->flash) e->flash--;
                if (e->acid) e->acid--;
                e->phase = (uint8_t)(e->phase + 5u);
                if ((e->x >> 4) <= 206 && (e->kind == EN_WISP || e->kind == EN_BOSS) && !e->atk_cd-- && act_b) {
                    e->atk_cd = e->kind == EN_BOSS ? 52 : 68;
                    gd_spawn_proj(g, e->x, e->y + (7 << 4), -40, (g->b[front].y - e->y) >> 5, ((gd_num_t){0, 0}), GD_PM(PR_ESHOT, front, front, 48, 0, 0));
                }
            }
        }
    }

    /* Update projectiles, enemy shots & loot/equip orbs */
    for (int i = 0; i < GD_NP; i++) {
        gd_proj_t *p = &g->pr[i];
        if (!p->kind)
            continue;
        if (!p->life--) {
            if (p->kind == PR_FLASK) {
                int ti = p->tgt < GD_NE && g->en[p->tgt].alive ? p->tgt : gd_pick_enemy(g, -1);
                if (ti >= 0) {
                    g->en[ti].acid = 40;
                    gd_damage(g, ti, p->dmg, p->trk, p->crit, 12, BM_STAR);
                }
                {
                    int slot = 0;
                    for (int k = 0; k < GD_NPD; k++)
                        if (!g->pd[k].life) { slot = k; break; }
                    g->pd[slot] = (gd_puddle_t){(int16_t)(p->x >> 4), (int16_t)((p->y >> 4) + 5), gd_num_mul_q8(p->dmg, 52u), (uint8_t)(9u + g->asc * 2u), 54, p->trk};
                }
                gd_add_parts(g, p->x >> 4, p->y >> 4, 5, p->trk, 0, 6);
            }
            p->kind = PR_NONE;
            continue;
        }
        if (p->kind == PR_LOOT || p->kind == PR_EQUIP) {
            gd_bard_t *tb = &g->b[p->tgt & 7];
            if (p->life < 26 || p->kind == PR_EQUIP) {
                p->x = (int16_t)(p->x + ((tb->x + (8 << 4) - p->x) >> 2));
                p->y = (int16_t)(p->y + ((tb->y + (8 << 4) - p->y) >> 2));
                if (gd_abs(p->x - (tb->x + (8 << 4))) < (6 << 4))
                    gd_add_parts(g, (tb->x >> 4) + 8, (tb->y >> 4) + 6, 3, p->trk, 1, 5), p->kind = PR_NONE;
            } else {
                p->x = (int16_t)(p->x + p->vx), p->y = (int16_t)(p->y + p->vy), p->vy = (int16_t)(p->vy + 4);
                if (p->y > (103 << 4)) p->y = 103 << 4, p->vy = (int16_t)(-p->vy >> 1);
            }
            continue;
        }
        if (p->kind == PR_ARROW || p->kind == PR_FAIRY) {
            if (p->tgt < GD_NE && g->en[p->tgt].alive) {
                p->vx = (int16_t)(p->vx + ((g->en[p->tgt].x + (8 << 4) - p->x) >> 5));
                p->vy = (int16_t)(p->vy + ((g->en[p->tgt].y + (6 << 4) - p->y) >> 4));
                if (p->vx > 70) p->vx = 70;
                if (p->vy > 48) p->vy = 48; else if (p->vy < -48) p->vy = -48;
            }
        }
        p->x = (int16_t)(p->x + p->vx), p->y = (int16_t)(p->y + p->vy);
        if (p->kind == PR_ESHOT) {
            gd_bard_t *fb = &g->b[p->tgt & 7];
            if (p->x <= fb->x + (15 << 4)) {
                fb->shield = 6;
                gd_add_parts(g, (fb->x >> 4) + 15, (fb->y >> 4) + 7, 4, 0, 4, 6);
                gd_add_pop(g, (fb->x >> 4) + 8, (fb->y >> 4) - 4, "PARRY", 9);
                p->kind = PR_NONE;
            }
        } else if (p->kind == PR_FLASK) {
            p->vy = (int16_t)(p->vy + 3);
            if ((p->life & 3u) == 0u) gd_add_parts(g, p->x >> 4, p->y >> 4, 1, p->trk, 0, 2);
        } else {
            if (p->kind == PR_DISC) {
                p->vx = (int16_t)(p->vx - 3);
                if (p->aux) p->aux--;
                if (p->vx < 0 && p->x < g->b[p->trk & 7].x + (8 << 4)) p->kind = PR_NONE;
            } else if (p->kind == PR_FISSURE && (p->life % 3u) == 0u)
                gd_add_parts(g, p->x >> 4, p->y >> 4, 1, p->trk, 0, 4);
            for (int j = 0; j < GD_NE && p->kind && !(p->kind == PR_DISC && p->aux); j++) {
                if (!g->en[j].alive || (g->en[j].x >> 4) > 218 || gd_abs(p->x - (g->en[j].x + (8 << 4))) >= (12 << 4))
                    continue;
                int kb = p->kind == PR_FISSURE ? 32 : p->kind == PR_CRESCENT ? 26 : p->kind == PR_DISC ? 14 : 10;
                int fx = (p->kind == PR_DISC || p->kind == PR_CRESCENT) ? BM_SLASH : BM_STAR;
                gd_damage(g, j, p->dmg, p->trk, p->crit, kb, fx);
                if (p->kind == PR_DISC) p->aux = 6;
                else if (p->kind == PR_CRESCENT) p->dmg = gd_num_mul_q8(p->dmg, 145u);
                else p->kind = PR_NONE;
            }
        }
        if ((p->x >> 4) > 250 || (p->x >> 4) < -16)
            p->kind = PR_NONE;
    }

    /* Acid puddles DoT */
    for (int i = 0; i < GD_NPD; i++) {
        gd_puddle_t *pd = &g->pd[i];
        if (!pd->life) continue;
        if (!(--pd->life)) continue;
        if ((pd->life % 14u) == 0u) {
            int ei = gd_pick_enemy(g, -1);
            if (ei >= 0) {
                g->en[ei].acid = 18;
                gd_damage(g, ei, pd->dmg, pd->trk, 0, 4, BM_STAR);
            }
            gd_add_parts(g, pd->x, pd->y, 1, pd->trk, 0, 3);
        }
    }

    /* Update rings, beams, particles, popups */
    for (int i = 0; i < GD_NRG; i++) {
        if (!g->rg[i].max_r) continue;
        g->rg[i].r = (uint8_t)(g->rg[i].r + 1u + ((g->rg[i].max_r - g->rg[i].r) >> 2));
        if (g->rg[i].r >= g->rg[i].max_r) g->rg[i].max_r = 0;
    }
    for (int i = 0; i < GD_NBM; i++)
        if (g->bm[i].life) g->bm[i].life--;
    for (int i = 0; i < GD_NPT; i++) {
        if (!g->pt[i].life) continue;
        g->pt[i].life--;
        g->pt[i].x = (int16_t)(g->pt[i].x + (g->pt[i].vx << 2));
        g->pt[i].y = (int16_t)(g->pt[i].y + (g->pt[i].vy << 2));
        if (!(g->pt[i].flags & 1u) && (g->tick & 1u) && g->pt[i].vy < 24)
            g->pt[i].vy++;
    }
    for (int i = 0; i < GD_NPOP; i++) {
        if (!g->pop[i].life) continue;
        g->pop[i].life--;
        g->pop[i].y = (int16_t)(g->pop[i].y + g->pop[i].vy);
        if ((g->tick & 3u) == 0u && g->pop[i].vy < -2) g->pop[i].vy++;
    }

    /* Campfire embers when stopped */
    if (!playing && (g->tick % 3u) == 0u)
        gd_add_parts(g, 120 + (int)(gd_rng(g) % 5u) - 2, 92, 1, 0, 2, 3);

    /* Update choreographed 4-phase Slot-Machine Chest Roll! */
    if (g->roll.active)
        gd_step_roll(g);

    /* Rolling real-DPS sampling every 15 ticks (0.5s) */
    if ((g->tick % 15u) == 0u) {
        gd_num_t sample = gd_num_mul_q8(g->dmg_win, 512u);
        g->dmg_win = ((gd_num_t){0, 0});
        if (sample.m) {
            g->real_dps = g->real_dps.m ? gd_num_add(gd_num_mul_q8(g->real_dps, 166u), gd_num_mul_q8(sample, 90u)) : sample;
        }
        g->dps_show = playing ? (g->real_dps.m ? g->real_dps : gd_base_dmg(g)) : ((gd_num_t){0, 0});
    }

    g->step = in->step, g->last = in->now;
}

/* State hash for host tests (gsame) and frame dirty-checking (gd_sig) */
static __attribute__((noinline)) uint32_t gd_mix(uint32_t h, const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 16777619u;
    return h;
}
static inline uint32_t gd_hash_state(const gd_t *g)
{
    return gd_mix(2166136261u, &g->scroll, (size_t)((const uint8_t *)(&g->roll + 1) - (const uint8_t *)&g->scroll));
}
static __attribute__((noinline)) uint32_t gd_sig(const gd_t *g, uint32_t h, uint32_t deco)
{
    (void)deco;
    h = gd_hash(h, gd_hash_state(g));
    h = gd_hash(h, (uint32_t)g->playing | (uint32_t)g->still << 1 | (uint32_t)g->shake << 4 | (uint32_t)g->toast_life << 8 | (uint32_t)g->tick << 16);
    return h;
}
