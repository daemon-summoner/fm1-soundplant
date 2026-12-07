/* SPDX-License-Identifier: MPL-2.0 */
/* The Chladni garden's state, with no screen in it: the standing waves the sounding notes set up on a round plate, the
 * seeds that roll to the waves' nodal lines, the blooms that grow there, the delay's ripples, the genes, the glitch
 * schedule and its flash guard. garden.c draws it (the Garden page); tests/host/garden_test.c pins it. Integers only,
 * stepped from a clock the caller gives it (so a test drives it without a screen or a wall clock). A seed's place on the
 * plate is polar and packed in a word: a radius 0 .. 126 (the rim is 127) and an angle of 256 to the turn. It calls
 * memset, which the includer has declared (the device build has no string.h). */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "vec.h"

#define GD_N 8                                       /* tracks: a lantern and a bed of seeds each */
#define GD_NS 80                                     /* seeds on the plate: ten to a track */
#define GD_NM 6                                      /* standing waves at once: one a sounding note */
#define GD_NB 12                                     /* blooms at once */
#define GD_PER 4                                     /* blooms a track may have at once */
#define GD_NR 4                                      /* the delay's ripples at once */
#define GD_CHORD 15                                  /* the chord's waves belong to no track */
#define GD_OFF 127u                                  /* a seed's radius when it is not on the plate */
#define GD_TICK_MS 33u                               /* the state moves this often at most */
#define GD_FLASH_MAX 3u                              /* glitches begun in any GD_FLASH_MS (WCAG 2.3.1: three flashes a second) */
#define GD_FLASH_MS 1000u
#define GD_MUTATE_STEPS 64u                          /* a gene mutates every four bars */
#define GD_AUDIBLE 16u                               /* a meter below this (of 255, about -36 dB) holds no wave */
#define GD_LANTERN 208                               /* the first lantern's angle, 256 to the turn, the top being 192 */
#define GD_LAND 125                                  /* where a thrown seed enters the plate (radius, of 127 to the rim) */
#define GD_HOLD 56u                                  /* a note new to the harmony adds this much unrest (of 255) */
#define GD_CALM 96u                                  /* below this unrest the garden grows; above GD_SHAKE blooms are shaken apart */
#define GD_SHAKE 192u
#define GD_ROLL 652                                  /* how hard a seed rolls toward a nodal line: its step a tick, scaled to the plate's slope there */

enum { GK_NONE, GK_TEAR, GK_FOLD, GK_HUE, GK_DERES, GK_N };
enum { GG_OFF, GG_SOFT, GG_LIVELY, GG_WILD, GG_N };

/* a standing wave: lobes, rings, strength and where it is going, its turn, whose (GD_CHORD: the chord's), and whether it is
 * the wave its track's meter holds up */
typedef struct { uint8_t n : 4, m : 4, amp, to, pa, trk : 4, held : 1; } gd_mode_t;
typedef struct { uint8_t i, g; } gd_bloom_t;         /* on seed i, grown to g (1 .. 127; bit 7: withering); 0 g: free */
typedef struct { uint8_t age, amp; } gd_rip_t;       /* a ring spreading from the middle: how far (of 255) and how loud; 0 amp: free */
typedef struct {
    uint32_t seed, wseed, acc, last, step;           /* seed: the patterns' hash (the genes); wseed: the plate's and the glitches'
                                                      * (held while the page is open: an edit moves a gene, not the plate) */
    uint16_t sd[GD_NS];                              /* the seeds: angle in bits 0..7, radius in 8..14 (GD_OFF: not on the plate), bit 15 in
                                                      * flight; a seed is track i % 8's */
    uint16_t gene[4];                                /* petals, curl, height, hue: 8.8, easing to gd_gene_to */
    uint16_t flash[3], g_t0, g_dur, epoch, harm[2], hclk, tick;   /* harm: the pitch classes of this and the last stretch */
    gd_mode_t md[GD_NM];
    gd_bloom_t bl[GD_NB];
    gd_rip_t rp[GD_NR];
    uint8_t lv[GD_N + 1];                            /* the lanterns' light, and the moon's place on the rim */
    uint8_t seen[GD_N], wilt[GD_N], cut[GD_N], ne[4];
    uint8_t nflash, fi, g_kind, g_amt, alive, user, started, jolt, wt, scene, trim, bc, haze, wind, solo;
} gd_t;

/* what the caller reads off the engine and the project, once a frame */
typedef struct {
    uint8_t hit[GD_N], vel[GD_N], lvl[GD_N], cut[GD_N];   /* eng_hit, eng_hit_vel, the meter (0..255), the filter's opening (0..127) */
    uint8_t nn[GD_N], note[GD_N][4];                 /* the notes a track sounded last (MIDI) */
    uint8_t dsend[GD_N];                             /* how much of a track the delay returns (0..255) */
    int8_t pan[GD_N];                                /* -64 .. 63 */
    uint8_t mute, solo;                              /* bit per track: not heard (a solo mutes the rest), soloed */
    uint8_t playing, still, level, master;           /* level: the glitch knob (GG_*); master: 0..255 */
    uint8_t vcap, scene, energy, evolve, bloom;      /* the voice guard's cap, the scene, the knobs (0..127) */
    uint8_t rev, cho, dfb, nchord, chord[4];         /* reverb and chorus returns, the delay's repeats (0..255), the chord (MIDI) */
    uint16_t dms;                                    /* the delay's time (ms), 0 none */
    uint32_t now, step;                              /* ms; sixteenths since the start */
} gd_in_t;

static inline int gd_sin(unsigned a) { return vec_sin(a << 8) >> 5; }   /* a: 256 to the turn; -128 .. 128 */
static inline int gd_cos(unsigned a) { return vec_cos(a << 8) >> 5; }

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

/* the hits since the last look: a counter that wrapped counts the same (256 hits between two looks read as none: the
 * counter is a byte) */
static inline unsigned gd_hits(uint8_t count, uint8_t *seen)
{
    unsigned n = (uint8_t)(count - *seen);
    *seen = count;
    return n;
}

/* The glitch a beat starts: GK_NONE for most. `lvl` is the knob (GG_*): the share of beats, in percent */
static __attribute__((noinline)) int gd_pick(uint32_t wseed, uint32_t beat, int lvl)
{
    static const uint8_t PCT[GG_N] = {0, 12, 26, 45};
    uint32_t h;
    if (lvl <= 0 || lvl >= GG_N)
        return GK_NONE;
    h = gd_hash(wseed, beat);
    if (h % 100u >= PCT[lvl])
        return GK_NONE;
    return 1 + (int)((h >> 8) % (GK_N - 1u));
}
static inline unsigned gd_glitch_ms(uint32_t wseed, uint32_t beat) { return 360u + (gd_hash(wseed, beat) >> 20) % 360u; }

/* The flash guard: a glitch may begin only when fewer than GD_FLASH_MAX began in the last GD_FLASH_MS */
static __attribute__((noinline)) int gd_flash_ok(const gd_t *g, uint32_t now)
{
    return g->nflash < GD_FLASH_MAX || (uint16_t)((uint16_t)now - g->flash[g->fi]) >= GD_FLASH_MS;
}
static __attribute__((noinline)) void gd_flash_note(gd_t *g, uint32_t now)
{
    g->flash[g->fi] = (uint16_t)now;
    g->fi = (uint8_t)((g->fi + 1u) % GD_FLASH_MAX);
    if (g->nflash < GD_FLASH_MAX)
        g->nflash++;
}

/* a glitch's strength 0..255 at age of dur: smooth up over the first third, held, smooth down over the last third */
static __attribute__((noinline)) unsigned gd_env(unsigned age, unsigned dur)
{
    unsigned p = age >= dur ? 255u : age * 255u / dur, t = p < 85u ? p * 3u : p > 170u ? (255u - p) * 3u : 255u;
    return t * t * (765u - 2u * t) / 65025u;
}

static __attribute__((noinline)) int gd_ease8(int cur, int to, unsigned dt, unsigned tau)
{
    int d = to - cur, k = dt >= tau ? 256 : (int)(dt * 256u / tau), s = d * k / 256;
    if (d && !s)
        s = d > 0 ? 1 : -1;
    return cur + s;
}

/* ------------------------------------------------------------------- the plate --- */
/* The plate's displacement at (r, a), r 0..255 (255 the rim) and a of 65536 to the turn: every sounding note's standing
 * wave sin / cos, cos(lobes a + turn) times cos(rings pi (1 - r)), a free edge, superposed (strength 0..255 a note). gr, ga
 * (if given) are its slopes along the radius and the angle. All three ride on the same scale: up to 128 times the
 * modes' strength. */
static __attribute__((noinline)) int gd_field(const gd_t *g, unsigned r, unsigned a, int *gr, int *ga)
{
    int w = 0, dr = 0, da = 0;
    for (int k = 0; k < GD_NM; k++) {
        const gd_mode_t *q = &g->md[k];
        int ar, aa, R, T;
        if (!q->amp)
            continue;
        ar = (int)(q->m * (255u - r)) >> 1;
        aa = (int)((q->n * a) >> 8) + q->pa;
        R = gd_cos((unsigned)ar), T = gd_cos((unsigned)aa);
        w += q->amp * R * T >> 7;
        if (gr) {
            dr += q->amp * gd_sin((unsigned)ar) * T * q->m >> 7;
            da -= q->amp * R * gd_sin((unsigned)aa) * q->n >> 7;
        }
    }
    if (gr)
        *gr = dr, *ga = da;
    return w;
}
static inline unsigned gd_strength(const gd_t *g)
{
    unsigned s = 0;
    for (int k = 0; k < GD_NM; k++)
        s += g->md[k].amp;
    return s;
}
/* a seed rests on a nodal line when the plate hardly moves there: this share of the strongest it could (of 256); a bloom stays
 * and grows while the line has not wandered further than GD_STAY from it */
#define GD_REST 24
#define GD_STAY 64
static inline int gd_within(int w, unsigned strength, unsigned share) { return (unsigned)(w < 0 ? -w : w) * 2u < strength * share / 2u + 1u; }
static inline int gd_rests(int w, unsigned strength) { return gd_within(w, strength, GD_REST); }

static inline unsigned gd_sr(const gd_t *g, int i) { return g->sd[i] >> 8 & 127u; }
static inline unsigned gd_sa(const gd_t *g, int i) { return g->sd[i] & 255u; }
static inline int gd_flying(const gd_t *g, int i) { return g->sd[i] >> 15; }
static inline unsigned gd_r8(unsigned r) { return r * 2u + 1u; }   /* a seed's radius as gd_field takes it */
static inline void gd_seed_put(gd_t *g, int i, unsigned r, unsigned a, unsigned fly) { g->sd[i] = (uint16_t)(fly << 15 | r << 8 | (a & 255u)); }
static inline int gd_seed_field(const gd_t *g, int i, int *gr, int *ga) { return gd_field(g, gd_r8(gd_sr(g, i)), gd_sa(g, i) << 8, gr, ga); }
static inline int gd_bloomed(const gd_t *g, int i)   /* rooted: a bloom holds the seed still */
{
    for (int b = 0; b < GD_NB; b++)
        if (g->bl[b].g && g->bl[b].i == i)
            return 1;
    return 0;
}
static inline int gd_blooms(const gd_t *g)           /* grown blooms: more than a seed's start */
{
    int n = 0;
    for (int b = 0; b < GD_NB; b++)
        n += (g->bl[b].g & 127u) > 12u;
    return n;
}
static inline int gd_modes(const gd_t *g)
{
    int n = 0;
    for (int k = 0; k < GD_NM; k++)
        n += g->md[k].amp != 0;
    return n;
}
static inline int gd_seeds(const gd_t *g)
{
    int n = 0;
    for (int i = 0; i < GD_NS; i++)
        n += gd_sr(g, i) != GD_OFF;
    return n;
}
static inline int gd_dying(const gd_t *g)            /* blooms withering after a scene change */
{
    int n = 0;
    for (int b = 0; b < GD_NB; b++)
        n += g->bl[b].g >> 7;
    return n;
}
static inline int gd_resting(const gd_t *g)          /* seeds lying on a nodal line */
{
    unsigned amps = gd_strength(g);
    int n = 0;
    for (int i = 0; i < GD_NS; i++)
        n += gd_sr(g, i) != GD_OFF && !gd_flying(g, i) && amps && gd_rests(gd_seed_field(g, i, 0, 0), amps);
    return n;
}
/* what is on a track: the larger of its lantern's light and its strongest wave */
static inline unsigned gd_act(const gd_t *g, int t)
{
    unsigned a = g->lv[t];
    for (int k = 0; k < GD_NM; k++)
        if (g->md[k].trk == t && g->md[k].amp > a)
            a = g->md[k].amp;
    return a;
}
/* the state at the resolution the host's "gsame" compares it (less the clocks and cursors that move with every look) */
static inline uint32_t gd_hash_state(const gd_t *g)
{
    gd_t c = *g;
    const uint8_t *b = (const uint8_t *)&c;
    uint32_t h = 2166136261u;
    c.last = 0, c.step = 0, c.epoch = 0, c.acc = 0, c.tick = 0, c.hclk = 0, c.bc = 0, c.harm[0] = c.harm[1] = 0;
    memset(c.seen, 0, sizeof c.seen);
    for (size_t i = 0; i < sizeof c; i++)
        h = (h ^ b[i]) * 16777619u;
    return h;
}

/* ---------------------------------------------------------------------- state --- */
static inline unsigned gd_gene_to(const gd_t *g, int k) { return gd_hash(g->seed, (uint32_t)k + 4u * g->ne[k]) >> 24; }
/* the genes toward the patterns' (dt of 0: there at once; else over 1.8 s, never stalled short of it) */
static __attribute__((noinline)) void gd_genes(gd_t *g, uint32_t dt)
{
    for (int k = 0; k < 4; k++) {
        int d = (int)(gd_gene_to(g, k) << 8) - g->gene[k], s = dt ? d * (int)(dt * 256u / 1800u) / 256 : d;
        if (d && !s)
            s = d > 0 ? 1 : -1;
        g->gene[k] = (uint16_t)(g->gene[k] + s);
    }
}
/* the patterns' hash of one track, round the tracks; after the last the seed is known (the plate's only when the page opens
 * or the user's seed moves) */
static __attribute__((noinline)) void gd_seed_feed(gd_t *g, int t, uint32_t h, int alive, uint8_t user)
{
    g->acc = gd_hash(g->acc, h + (uint32_t)t);
    g->alive = (uint8_t)(alive ? g->alive | 1u << t : g->alive & ~(1u << t));
    if (t == GD_N - 1) {
        uint32_t base = g->acc, s = gd_hash(base, user);
        g->acc = 0;
        if (!g->started || s != g->seed) {
            g->seed = s;
            if (!g->started)
                gd_genes(g, 0);
        }
        if (!g->started || user != g->user)
            g->wseed = gd_hash(base, 0x5EED00u + user), g->user = user;
    }
}

/* A note sounds: its wave (lobes from its pitch class, rings from its octave), strength from how hard; a pitch class the
 * harmony of the last stretch did not have is unrest */
static __attribute__((noinline)) void gd_note(gd_t *g, int t, int note, int vel)
{
    int pc = note % 12, n = 1 + pc, m = note / 12 - 2, k = 0, v = vel * 2 > 255 ? 255 : vel * 2;
    gd_mode_t *q;
    m = m < 1 ? 1 : m > 5 ? 5 : m;
    for (int j = 0; j < GD_NM; j++) {
        if (g->md[j].to && g->md[j].n == n && g->md[j].m == m) {
            k = j;
            break;
        }
        if (g->md[j].to < g->md[k].to)
            k = j;
    }
    q = &g->md[k];
    if (!(q->to && q->n == n && q->m == m)) {
        q->n = (uint8_t)n, q->m = (uint8_t)m, q->pa = (uint8_t)gd_hash(g->wseed, (uint32_t)(n << 4 | m));
        q->amp = q->to = 0;
    }
    if (t < GD_N)
        for (int j = 0; j < GD_NM; j++)
            if (g->md[j].trk == t)
                g->md[j].held = 0;
    q->trk = (uint8_t)t;
    q->held = t < GD_N;
    if (q->to < v)
        q->to = (uint8_t)v;
    if (!((g->harm[0] | g->harm[1]) >> pc & 1u))
        g->jolt = (uint8_t)(g->jolt + GD_HOLD > 255u ? 255u : g->jolt + GD_HOLD);
    g->harm[0] = (uint16_t)(g->harm[0] | 1u << pc);
}

/* a seed thrown from the rim, from the track's lantern and a little toward its pan: into a bare place of the track's bed,
 * else one lying on the plate, else one still in flight; never one a bloom holds */
static __attribute__((noinline)) void gd_throw(gd_t *g, int t, int pan, uint32_t h)
{
    int per = GD_NS / GD_N, k = (int)(h >> 8) % per, best = t, bs = 4;
    for (int n = 0; n < per && bs; n++, k = (k + 1) % per) {
        int i = t + GD_N * k, s = gd_sr(g, i) == GD_OFF ? 0 : gd_bloomed(g, i) ? 3 : gd_flying(g, i) ? 2 : 1;
        if (s < bs)
            bs = s, best = i;
    }
    gd_seed_put(g, best, GD_LAND, (unsigned)(GD_LANTERN + 32 * t + (pan >> 2) + (int)(h & 15u) - 8), 1);
}

/* where a seed in flight stops and starts to roll (a radius as gd_field takes it) */
static inline int gd_lands(const gd_t *g, int i) { return 40 + (int)(gd_hash(g->wseed, (uint32_t)i) % 170u); }

static __attribute__((noinline)) void gd_first(gd_t *g, const gd_in_t *in)
{
    for (int t = 0; t < GD_N; t++) {
        g->seen[t] = in->hit[t];
        g->cut[t] = in->cut[t];
        g->wilt[t] = in->mute >> t & 1u ? 255u : 0u;
    }
    for (int i = 0; i < GD_NS; i++) {
        g->sd[i] = (uint16_t)(GD_OFF << 8);
        if (i < GD_NS / 2 && g->alive >> (i & 7) & 1u) {   /* half the seeds are sown, where the track's patterns have something */
            uint32_t h = gd_hash(g->wseed, 0x5EED5u + (uint32_t)i);
            gd_seed_put(g, i, (30u + (h & 127u) + (h >> 8 & 63u)) >> 1, h >> 16, 0);
        }
    }
    g->epoch = (uint16_t)(in->step / GD_MUTATE_STEPS);
    g->step = in->step;
    g->scene = in->scene;
    g->started = 1;
}

/* One step. The modes follow the notes (strength eased at EVOLVE's speed); seeds roll down the plate's energy to its nodal
 * lines, kicked where it shakes hardest; resting there in a steady harmony they bloom, shaken back to seed when it
 * changes violently; a scene change withers the blooms to dust; the delay's repeats spread as ripples. With motion
 * still nothing moves: every value lands at its rest. */
static inline void gd_step(gd_t *g, const gd_in_t *in)
{
    uint32_t dt, epoch = in->step / GD_MUTATE_STEPS, root[(GD_NS + 31) / 32] = {0};
    unsigned amps, vc = in->vcap < GD_NM ? in->vcap : GD_NM, tau = 40u + (127u - in->evolve) * 2u;
    int to_lv[GD_N];
    if (!g->started)
        gd_first(g, in);
    dt = in->now - g->last;
    dt = dt < 1u ? 1u : dt > 100u ? 100u : dt;
    g->tick++;
    g->solo = in->solo;
    for (int t = 0; t < GD_N; t++) {
        unsigned n = gd_hits(in->hit[t], &g->seen[t]);
        int heard = !(in->mute >> t & 1), wilt_to = heard ? 0 : 255, lv = in->still ? 0 : in->lvl[t], glow = g->alive >> t & 1u ? 40 : 0;
        g->wilt[t] = (uint8_t)(in->still ? wilt_to : gd_ease8(g->wilt[t], wilt_to, dt, 500u));
        g->cut[t] = (uint8_t)(in->still ? in->cut[t] : gd_ease8(g->cut[t], in->cut[t], dt, 400u));
        to_lv[t] = !heard ? 0 : lv > glow ? lv : glow;
        if (in->still || !heard)
            continue;
        for (n = n > 3u ? 3u : n; n; n--) {
            uint32_t h = gd_hash(g->wseed ^ (uint32_t)t << 8, g->tick * 4u + n);
            int vel = in->vel[t] ? in->vel[t] : 1;
            for (int j = 0; j < in->nn[t] && j < 4; j++)
                gd_note(g, t, in->note[t][j], vel);
            if (!in->nn[t])
                gd_note(g, t, 36 + (int)(h >> 24) % 36, vel);
            for (int j = 0; j < 1 + vel / 48; j++)
                gd_throw(g, t, in->pan[t], h >> (4 * j));
            if (in->dms && in->dsend[t] > 15u) {
                gd_rip_t *r = &g->rp[0];
                for (int j = 1; j < GD_NR; j++)
                    if (g->rp[j].amp < r->amp)
                        r = &g->rp[j];
                r->age = 0, r->amp = (uint8_t)(vel * 2 * in->dsend[t] / 255u + 1u);
            }
        }
    }
    if (in->still) {                                 /* it rests: what the project says, and not a hit */
        memset(g->md, 0, sizeof g->md);
        memset(g->rp, 0, sizeof g->rp);
        for (int t = 0; t < GD_N; t++)
            g->lv[t] = (uint8_t)to_lv[t];
        g->lv[GD_N] = 0;
        g->haze = g->wind = g->g_kind = g->g_amt = g->jolt = g->trim = 0;
        gd_genes(g, 0);
        g->step = in->step;
        g->last = in->now;
        return;
    }
    for (int k = 0; k < in->nchord && k < 3; k++) {  /* a chord holds its waves, low */
        int fresh = 1, n = 1 + in->chord[k] % 12;
        for (int j = 0; j < GD_NM; j++) {
            gd_mode_t *q = &g->md[j];
            if (q->trk == GD_CHORD && q->n == n) {
                fresh &= q->to <= 40u;
                q->to = q->to < 60u ? 60u : q->to;
            }
        }
        if (fresh)
            gd_note(g, GD_CHORD, in->chord[k], 30);
    }
    g->trim = 0;
    for (int k = 0; k < GD_NM; k++) {                /* the waves: held by the track's meter, let go over 0.7 s */
        gd_mode_t *q = &g->md[k];
        unsigned floor = q->held && !(in->mute >> q->trk & 1) && in->lvl[q->trk] >= GD_AUDIBLE ? in->lvl[q->trk] : 0,
                 drop = dt * 255u / 700u + 1u;
        q->to = (uint8_t)(q->to > drop ? q->to - drop : 0u);
        if (q->to < floor)
            q->to = (uint8_t)floor;
        if (q->trk < GD_N && in->mute >> q->trk & 1)
            q->to = 0;
    }
    for (int k = 0; k < GD_NM; k++) {                /* the voice guard's cap: the loudest vc waves sound, the rest fade out and their tracks are marked */
        gd_mode_t *q = &g->md[k];
        unsigned rank = 0;
        int cut;
        for (int j = 0; j < GD_NM; j++)
            rank += g->md[j].to > q->to || (g->md[j].to == q->to && j < k);
        cut = q->to && rank >= vc;
        if (cut && q->trk < GD_N)
            g->trim = (uint8_t)(g->trim | 1u << q->trk);
        q->amp = (uint8_t)gd_ease8(q->amp, cut ? 0 : q->to, dt, cut ? 100u : q->to < q->amp ? 300u : tau);
    }
    amps = gd_strength(g);
    g->hclk = (uint16_t)(g->hclk + dt);
    if (g->hclk >= 4096u)                            /* the harmony is the last four to eight seconds' pitch classes */
        g->hclk = 0, g->harm[1] = g->harm[0], g->harm[0] = 0;
    if (g->jolt)
        g->jolt = (uint8_t)(g->jolt > 2u ? g->jolt - 2u : 0u);
    for (int b = 0; b < GD_NB; b++)
        if (g->bl[b].g)
            root[g->bl[b].i >> 5] |= 1u << (g->bl[b].i & 31);
    for (int i = 0; i < GD_NS; i++) {                /* the seeds, their radius in 1/32 of a step, their angle in 1/256 */
        unsigned r = gd_sr(g, i), a = gd_sa(g, i);
        int dr = 0, da = 0;
        uint32_t h;
        if (r == GD_OFF || root[i >> 5] >> (i & 31) & 1u)
            continue;
        h = gd_hash((uint32_t)i, g->tick);
        if (gd_flying(g, i)) {                       /* in flight: in from the rim, then it rolls */
            r -= 3;
            gd_seed_put(g, i, r, a, (int)gd_r8(r) > gd_lands(g, i));
            continue;
        }
        if (amps) {                                  /* towards the nearest nodal line, on both axes (1/16 radius units a tick) */
            int gr, ga, rr = (int)gd_r8(r), w = gd_field(g, (unsigned)rr, a << 8, &gr, &ga), wn = w * 2 / (int)amps, aw = wn < 0 ? -wn : wn, st;
            int sl = gr * 2 / (int)amps, sa;
            unsigned drive = 64u + in->energy;
            rr = rr < 16 ? 16 : rr;
            sa = ga * 162 / ((int)amps * rr);
            sa = sa > 2048 ? 2048 : sa < -2048 ? -2048 : sa;
            dr = -(wn * sl * GD_ROLL / (sl * sl + 6642)) * (int)drive >> 7;
            st = -(wn * sa * GD_ROLL / (sa * sa + 6642)) * (int)drive >> 7;
            dr += ((int)(h & 255u) - 128) * aw >> 11;
            st += ((int)(h >> 8 & 255u) - 128) * aw >> 11;
            da = st * 652 / rr;
            da = da > 2048 ? 2048 : da < -2048 ? -2048 : da;
        }
        a += (unsigned)((da + (int)(h >> 24)) >> 8);
        {
            int nr = (int)r + ((dr + (int)(h >> 16 & 31u)) >> 5);
            r = (unsigned)(nr > 125 ? 125 : nr < 1 ? 1 : nr);
        }
        gd_seed_put(g, i, r, a, 0);
    }
    if (g->wt) {                                     /* a scene's beds have withered to dust: gone once it is blown away */
        g->wt = (uint8_t)(g->wt > dt * 255u / 2400u + 1u ? g->wt - (dt * 255u / 2400u + 1u) : 0u);
        if (!g->wt)
            for (int b = 0; b < GD_NB; b++)
                if (g->bl[b].g & 128u)
                    gd_seed_put(g, g->bl[b].i, GD_OFF, 0, 0), g->bl[b].g = 0;
    }
    if (in->scene != g->scene) {
        g->scene = in->scene;
        g->wt = 255;
        for (int b = 0; b < GD_NB; b++)
            g->bl[b].g = (uint8_t)(g->bl[b].g ? g->bl[b].g | 128u : 0u);
    }
    {                                                /* the blooms: rest in a steady harmony, grow; shaken, trimmed or muted, shrink */
        static const uint8_t SEASON[4] = {112, 96, 64, 40};  /* spring, summer, autumn, winter: how fast they grow (of 64) */
        unsigned grow = ((unsigned)in->bloom * 2u + 64u) * SEASON[in->scene & 3u] >> 6;
        int cand;
        grow = grow > 255u ? 255u : grow;
        cand = g->bc;
        for (int n = 0; n < GD_NS && (gd_sr(g, cand) == GD_OFF || gd_flying(g, cand)); n++)
            cand = (cand + 1) % GD_NS;
        g->bc = (uint8_t)((cand + 1) % GD_NS);
        for (int b = 0; b < GD_NB; b++) {
            gd_bloom_t *e = &g->bl[b];
            int t = e->i & 7, rest;
            unsigned gv = e->g & 127u;
            if (!e->g || (e->g & 128u))
                continue;
            rest = !amps || gd_within(gd_seed_field(g, e->i, 0, 0), amps, GD_STAY);
            if (g->wilt[t] > 160u || (g->trim >> t & 1u))
                gv = gv > 1u ? gv - 1u : 0u;
            else if (g->jolt > GD_SHAKE)
                gv = gv > 4u ? gv - 4u : 0u;
            else if (amps && rest && g->jolt < GD_CALM && gd_hash(g->wseed + (uint32_t)b, g->tick) % 256u < grow) {
                unsigned tgt = 20u + (gd_hash(g->wseed, (uint32_t)e->i) >> 8) % 108u;
                if (gv < tgt)
                    gv = gv + 2u > tgt ? tgt : gv + 2u;
            } else if (amps && !rest && gv > 0u && (g->tick & 15u) == 0u)
                gv--;
            e->g = (uint8_t)gv;
        }
        if (amps && !g->wt && g->jolt < GD_CALM && gd_sr(g, cand) != GD_OFF && !gd_flying(g, cand) && !(in->mute >> (cand & 7) & 1u) &&
            gd_hash(g->wseed + (uint32_t)cand, g->tick) % 3u == 0u && gd_rests(gd_seed_field(g, cand, 0, 0), amps) && !gd_bloomed(g, cand)) {
            int own = 0, slot = -1;
            for (int b = 0; b < GD_NB; b++) {
                own += g->bl[b].g && (g->bl[b].i & 7) == (cand & 7);
                if (!g->bl[b].g)
                    slot = b;
            }
            if (slot >= 0 && own < GD_PER)
                g->bl[slot].i = (uint8_t)cand, g->bl[slot].g = 1;
        }
    }
    for (int j = 0; j < GD_NR; j++) {                /* ripples: each spreads over one repeat, and comes again fainter */
        gd_rip_t *r = &g->rp[j];
        unsigned step = in->dms ? dt * 255u / in->dms + 1u : 255u;
        if (!r->amp)
            continue;
        if (r->age + step > 255u) {
            r->age = 0;
            r->amp = (uint8_t)(r->amp * in->dfb >> 8);
            if (r->amp < 24u)
                r->amp = 0;
        } else
            r->age = (uint8_t)(r->age + step);
    }
    for (int t = 0; t < GD_N; t++)
        g->lv[t] = (uint8_t)gd_ease8(g->lv[t], to_lv[t], dt, 120u);
    g->lv[GD_N] = (uint8_t)gd_ease8(g->lv[GD_N], in->master, dt, 120u);
    g->haze = (uint8_t)gd_ease8(g->haze, in->rev * (amps || in->master > 20u ? 1 : 0), dt, in->rev > g->haze ? 200u : 1800u);
    g->wind = (uint8_t)gd_ease8(g->wind, in->cho, dt, 400u);
    if (epoch > g->epoch && in->playing)             /* one gene mutates every few bars, and eases there */
        g->ne[epoch & 3u]++;
    g->epoch = (uint16_t)epoch;
    gd_genes(g, dt);
    if (g->g_kind) {                                 /* a glitch runs out its own envelope, even when the song stops */
        unsigned age = (uint16_t)((uint16_t)in->now - g->g_t0);
        if (age >= g->g_dur)
            g->g_kind = g->g_amt = 0;
        else
            g->g_amt = (uint8_t)gd_env(age, g->g_dur);
    }
    if (in->step >> 2 != g->step >> 2 && in->playing && !g->g_kind) {   /* a beat went by: maybe a glitch */
        uint32_t beat = in->step >> 2;
        int k = gd_pick(g->wseed, beat, in->level);
        if (k != GK_NONE && gd_flash_ok(g, in->now)) {
            g->g_kind = (uint8_t)k;
            g->g_t0 = (uint16_t)in->now;
            g->g_dur = (uint16_t)gd_glitch_ms(g->wseed, beat);
            g->g_amt = 0;
            gd_flash_note(g, in->now);
        }
    }
    g->step = in->step;
    g->last = in->now;
}

/* The page's picture changes when this does: what the picture shows of the state (the clocks and the unrest are left out) */
static __attribute__((noinline)) uint32_t gd_mix(uint32_t h, const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 16777619u;
    return h;
}
static __attribute__((noinline)) uint32_t gd_sig(const gd_t *g, uint32_t h, uint32_t deco)
{
    for (int i = 0; i < GD_NS; i++)
        h = (h ^ g->sd[i]) * 16777619u;
    h = gd_mix(h, g->md, sizeof g->md);
    h = gd_mix(h, g->bl, sizeof g->bl);
    h = gd_mix(h, g->rp, sizeof g->rp);
    h = gd_mix(h, g->lv, sizeof g->lv);
    h = gd_mix(h, g->wilt, sizeof g->wilt);
    h = gd_mix(h, g->cut, sizeof g->cut);
    for (int k = 0; k < 4; k++)                      /* the genes at the byte the picture reads: their last easing steps redraw nothing */
        h = (h ^ g->gene[k] >> 8) * 16777619u;
    h = gd_hash(h, (uint32_t)g->haze | (uint32_t)g->wind << 8 | (uint32_t)g->g_kind << 16 | (uint32_t)g->g_amt << 24);
    return gd_hash(h, (uint32_t)g->wt | (uint32_t)g->solo << 8 | (uint32_t)(g->wind ? deco >> 7 : 0) << 16 | (uint32_t)g->scene << 28) + g->wseed;
}
