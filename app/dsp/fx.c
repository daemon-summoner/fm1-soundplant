/* SPDX-License-Identifier: MPL-2.0 */
/* SoundPlant effects (fx.h): the send slots and the master section.
 *
 * Send slots: each takes a mono send and adds a stereo return; the effects themselves are dsp/efx.c's, the catalog's
 * (the sends' own chorus, delay, lofi, phaser and reverb; the rest as a kit's slot runs them). Here: a slot's effect
 * and its memory (the pool's, the engine's), its knobs, its filter page, the glide of its numbers.
 *
 * Knob values are turned into the effect's numbers in fx_set (the interrupt, between blocks) and glide toward them a
 * block at a time (~10 ms): no zipper noise on a turn. A change of effect starts it at rest at the next block, its
 * memory cleared (another reverb mode: its states only; the SPU's and lush's lines clear themselves, a slice a block);
 * memory given at another place is cleared as it comes. The slot's filter page (high-pass, low-pass) runs on the mono
 * send before the effect: one filter instead of two, and the same result for the linear effects.
 *
 * Master: the two groups' levels, a 3-band EQ (RBJ shelves and a peak; all three at 64 a true bypass), X0X's bus compressor behind its one-knob macro with X0X's PUMP in its gain
 * (a hit of the pump's source ducks the whole mix: the sequencer keys it, so it needs no detector and a
 * muted track keys it too; at 0 the stage is as before, sample for sample), polish (a de-harsh band on the
 * 2 .. 5 kHz range: it cuts a peak that stands out of its neighbours; at 0 it is not run), the master level and
 * a true-peak lookahead limiter (-1 dBTP); and the master filter (fx.h MS_DFILT ..: DJ filters on the drums and on the melodic group, their
 * pairs and sends before they meet: the engine calls master_group_filter; one on the mix between the level and CLIP;
 * at the centre the stage skipped).
 *
 * Everything here runs in the audio interrupt; master_set writes plain words from the main loop. Float, fastmath.h;
 * stack locals stay small (a 32-sample block). */
#include "fx.h"
#include "fastmath.h"

#define SR 44100.0f
#define SUB 32                                /* the block: parameter glides step here */
#define GLIDE 0.07f                           /* a block's share of the distance: ~10 ms to settle */

struct fxslot {
    efx_send_t e;                             /* the sends' own effects: their numbers and states, their lines (efx.h) */
    efx_slot_t s;                             /* the others' (as a kit's slot) */
    int16_t *mem;                             /* its memory (the pool's) and its blocks */
    uint8_t mnb, fresh;                       /* (fresh: its memory just given: the effect starts at rest) */
    uint8_t grow;                             /* a delay growing (fx_regrow): its fade's block under way */
    uint8_t clr;                              /* its blocks still to clear (fx_memory, a slice a block: silent till then) */
    uint8_t type, type_t, mode, mode_t;       /* the effect (EF_*) and the reverb's mode: running, and as set */
    uint8_t live, fo;                         /* live: it has run; fo: the running one has faded out (fx_fading) */
    float lv;                                 /* its return's level as a new effect comes in (0 .. 1 in a block) */
    uint8_t k[3], x[4];                       /* its knobs and extras */
    uint8_t knob[4];                          /* a send effect's four, as efx_send_nums takes them */
    uint8_t hpv, lpv;
    float bpm;
    float hpc, lpc, hps, lps;                 /* the filter page */
};
_Static_assert(sizeof(struct fxslot) <= FXSLOT_BYTES, "fxslot_t does not fit FXSLOT_BYTES");

static inline float onepole_k(float hz) { return hz >= 20000.0f ? 1.0f : 1.0f - fm_expf(-FM_TWO_PI * hz / SR); }
static inline float k127(int v) { return (float)(v < 0 ? 0 : v > 127 ? 127 : v) * (1.0f / 127.0f); }
static inline int send_own(int ef)            /* one of the sends' own (efx_send_run) */
{
    return ef == EF_CHORUS || ef == EF_DELAY || ef == EF_LOFI || ef == EF_PHASER || ef == EF_REVERB;
}

static void fx_point(fxslot_t *f)               /* the running effect's lines in its memory */
{
    int16_t *m = f->mem;
    const int32_t len = efx_delay_len(f->mnb, 1);   /* (a delay: its lines' length, its memory's) */
    f->e.delay.len = len;
    f->e.cho = f->type == EF_DELAY ? (m ? m + 2 * len : 0) : m;
    f->e.delay.l = m;
    f->e.delay.r = m ? m + len : 0;
    f->e.reverb.line = m;
    f->e.reverb.n = (uint32_t)efx_rv_ring(f->mode, f->mnb, 1);
}

static void fx_states(fxslot_t *f, int wipe)    /* a fresh effect: its states at rest (wipe: its memory cleared too, a
                                                 * slice a block: fx_memory) */
{
    uint8_t *z = (uint8_t *)&f->s;
    uint32_t i;
    if (wipe && f->mem)
        f->clr = f->mnb;
    fx_point(f);
    if (f->type == EF_DELAY) {                  /* (its time at its line's length: halved if it is too short) */
        int h;
        f->e.pt[0] = efx_delay_secs(f->knob[0], f->knob[1], f->bpm, f->e.delay.len, &h) * SR;
    }
    efx_send_reset(&f->e, f->mode);
    for (i = 0; i < sizeof f->s; i++)
        z[i] = 0;
    f->s.cef = 0xFFu;
}

int fx_delay_halves(int time, int fine, float bpm, int32_t len)
{
    int h;
    efx_delay_secs(time, fine, bpm, len, &h);
    return h;
}

/* the knobs to the effect's numbers (a send's own; the others' per block, fx_other) */
static void fx_derive(fxslot_t *f)
{
    if (send_own(f->type_t))
        efx_send_nums(&f->e, f->type_t, f->type_t == EF_DELAY ? (int)f->e.delay.len : f->mode_t, f->knob, f->bpm, f->x[2],
                      f->x[3]);                 /* (a delay: its line's length, for its time) */
}

void fx_init(fxslot_t *f)
{
    static const uint8_t K[3] = {0, 0, 0}, X[4] = {0, 0, 0, 0};
    uint32_t i;
    uint8_t *z = (uint8_t *)f;
    for (i = 0; i < sizeof *f; i++)
        z[i] = 0;
    f->bpm = 120.0f;
    f->lv = 1.0f;
    f->lpv = 127;
    f->hpc = onepole_k(20.0f);
    f->lpc = onepole_k(20000.0f);
    fx_set(f, EF_OFF, K, X);
    fx_states(f, 0);
}

void fx_clear(fxslot_t *f)
{
    f->hps = f->lps = 0.0f;
    fx_states(f, 1);
}

/* another effect (or reverb mode) set while one plays: the old one runs a block more, its return fading out, and
 * keeps its memory till then (fx_need, fx_lags: the running one's); then the new one from rest, its return fading in */
/* effect ef (the reverb in mode) has what it needs in the send's memory: a delay, any (it plays what its line holds,
 * its time halved if it is too short: efx_delay_secs) */
static int fx_has(const fxslot_t *f, int ef, int mode)
{
    return ef == EF_DELAY ? f->mem != 0 && f->mnb > 0 : efx_need(ef, mode, 1) <= (f->mem ? f->mnb : 0);
}
static int fx_fading(const fxslot_t *f)
{
    return f->live && f->type != EF_OFF && (f->type_t != f->type || f->mode_t != f->mode) && !f->fo && !f->clr &&
           fx_has(f, f->type, f->mode);
}
/* the blocks a delay asks for: what its time needs at the tempo, never fewer than it holds (efx_delay_blocks) */
static int fx_delay_ask(const fxslot_t *f)
{
    return efx_delay_blocks(f->knob[0], f->knob[1], f->bpm, f->type == EF_DELAY && f->mem ? f->mnb : 0, 1);
}
int fx_need(const fxslot_t *f)
{
    const int ef = fx_fading(f) ? f->type : f->type_t, md = fx_fading(f) ? f->mode : f->mode_t;
    return ef == EF_DELAY ? fx_delay_ask(f) : efx_need(ef, md, 1);
}
int fx_effect(const fxslot_t *f, int *mode)
{
    *mode = f->mode_t;
    return f->type_t;
}
int fx_room(const fxslot_t *f) { return fx_has(f, f->type_t, f->mode_t); }
/* a delay given a longer time and a run for it (the engine's pool_sends): first a block fading it out (its mode
 * flipped: fx_fading's way, its memory kept: 1), then its memory let go for the run (0) */
int fx_regrow(fxslot_t *f)
{
    if (!f->grow) {
        f->grow = 1;
        if (f->type == EF_DELAY && f->type_t == EF_DELAY && f->mode_t == f->mode)
            f->mode_t ^= 1u;                  /* (a delay's mode is nothing else: efx_need, fx_has, its time all pass it by) */
        return 1;
    }
    f->grow = 0;
    return 0;
}

int fx_memory(fxslot_t *f, int16_t *mem, int nb)
{
    if (!mem)
        nb = 0;
    if (mem != f->mem || nb != f->mnb) {
        f->mem = mem;
        f->mnb = (uint8_t)nb;
        f->clr = (uint8_t)nb;
        f->fresh = 1;
    }
    efx_clear_step(f->mem, f->mnb, &f->clr, EFX_CLR);
    return f->clr;
}

void fx_set(fxslot_t *f, int ef, const uint8_t k[3], const uint8_t x[4])
{
    int i;
    ef = ef > EF_OFF && ef < NEF ? ef : EF_OFF;
    for (i = 0; i < 3; i++)
        f->k[i] = k[i] > 127 ? 127 : k[i];
    for (i = 0; i < 4; i++)
        f->x[i] = x[i] > 127 ? 127 : x[i];
    f->knob[0] = f->k[0];                     /* (the sends' four: the delay's time, fine, repeats, tone; the reverb's
                                               * size, decay or motion, tone, damp; the others' three and their extra) */
    f->knob[1] = ef == EF_DELAY ? f->x[0] : f->k[1];
    f->knob[2] = ef == EF_DELAY ? f->k[1] : f->k[2];
    f->knob[3] = ef == EF_DELAY ? f->k[2] : ef == EF_REVERB ? f->x[1] : f->x[0];
    if (ef == EF_DELAY)                       /* (its width glides there) */
        efx_delay_width(&f->e.delay.ta, &f->e.delay.tb, f->x[1]);
    /* another reverb mode while the reverb runs: the interrupt takes it at its next block (fx_states: spu_reset, its
     * line cleared a slice a block) */
    f->mode_t = (uint8_t)(ef == EF_REVERB && f->x[0] < NRV ? f->x[0] : RV_PLATE);
    f->type_t = (uint8_t)ef;
    fx_derive(f);
}

void fx_tempo(fxslot_t *f, float bpm)
{
    if (bpm > 20.0f && bpm != f->bpm) {
        f->bpm = bpm;
        if (f->type_t == EF_DELAY) {
            int h;
            f->e.pt[0] = efx_delay_secs(f->knob[0], f->knob[1], f->bpm, f->e.delay.len, &h) * SR;
        }
    }
}

void fx_filter(fxslot_t *f, int hp, int lp)
{
    f->hpv = (uint8_t)(hp < 0 ? 0 : hp > 127 ? 127 : hp);
    f->lpv = (uint8_t)(lp < 0 ? 0 : lp > 127 ? 127 : lp);
    f->hpc = onepole_k(20.0f * fm_exp2f(k127(hp) * 8.64f));            /* 20 Hz .. 8 kHz */
    f->lpc = onepole_k(20000.0f * fm_exp2f(-(1.0f - k127(lp)) * 8.0f)); /* 78 Hz .. 20 kHz */
}

int fx_lags(const fxslot_t *f)
{
    const int t = fx_fading(f) ? f->type : f->type_t;
    return t == EF_CHORUS || t == EF_DELAY || t == EF_REVERB;
}

/* the catalog's others on the send (both sides), wet, as a kit's slot runs them (dsp/efx.c efx_slot_run: ring at a
 * ratio of C4, tape with its wow, the inserts' effects at the LFO's rate of their first knob) */
static void fx_other(fxslot_t *f, float *l, float *r, int m)
{
    efx_slot_t *sl = &f->s;
    sl->ef = f->type;
    for (int i = 0; i < 3; i++)
        sl->k[i] = (float)f->k[i];
    for (int i = 0; i < 4; i++)
        sl->xt[i] = f->x[i];
    sl->mix = 127;
    efx_slot_run(sl, 1, f->bpm, 0, efx_need(f->type, 0, 1) ? f->mem : 0, l, r, (uint32_t)m);
}

void fx_process(fxslot_t *f, const float *in, float *out_l, float *out_r, uint32_t n)
{
    fx_process_lag(f, in, out_l, out_r, n, 0);
}
void fx_process_lag(fxslot_t *f, const float *in, float *out_l, float *out_r, uint32_t n, int lag)
{
    uint32_t o;
    int out = 0;                               /* (fading out: the old one's last block) */
    if (f->type_t != f->type || f->mode_t != f->mode || f->fresh) {   /* a new effect or mode, new memory: at rest */
        const int wipe = f->type_t != f->type && !f->fresh;
        if (fx_fading(f) && !f->fresh && n) {   /* (a call of no frames: at once) */
            out = 1;
            f->fo = 1;
        } else {
            f->type = f->type_t;
            f->mode = f->mode_t;
            f->fresh = 0;
            f->fo = 0;
            f->lv = f->live ? 0.0f : 1.0f;     /* (live: its return from silence) */
            fx_states(f, wipe);
        }
    }
    for (o = 0; !f->live && o < n; o++)        /* (live once sound comes in) */
        f->live = in[o] != 0.0f;
    if (f->type == EF_OFF || !fx_has(f, f->type, f->mode) || f->clr)
        return;                                /* (no memory, or its memory not yet clear: silent) */
    /* Settled delay/reverb fast path: avoid chopping a 256-sample block into 8x32 calls to do_lush/do_reverb/do_delay */
    if (!out && f->lv >= 1.0f && (f->type == EF_REVERB || (f->type == EF_DELAY && f->e.delay.cur == f->e.pt[0]))) {
        int settled = 1;
        for (int i = 0; i < 6; i++)
            if (fm_fabsf(f->e.pt[i] - f->e.pc[i]) > 1e-6f * (fm_fabsf(f->e.pt[i]) + 1.0f)) {
                settled = 0;
                break;
            }
        if (settled) {
            const int hp_on = f->hpv > 0, lp_on = f->lpv < 127;
            for (int i = 0; i < 6; i++)
                f->e.pc[i] = f->e.pt[i];
            if (!hp_on && !lp_on) {
                int any = 0;
                for (o = 0; o < n; o++)
                    any |= in[o] != 0.0f;
                efx_send_run(&f->e, f->type, in, out_l, out_r, (int)n, any, lag);
                return;
            }
            float hps = f->hps, lps = f->lps;
            const float hpc = f->hpc, lpc = f->lpc;
            for (o = 0; o < n; o += 2 * SUB) {
                float x[2 * SUB];
                int m = (int)(n - o < 2 * SUB ? n - o : 2 * SUB), i, any = 0;
                for (i = 0; i < m; i++) {
                    float v = in[o + i];
                    any |= v != 0.0f;
                    if (hp_on) {
                        hps += hpc * (v - hps);
                        v -= hps;
                    }
                    if (lp_on) {
                        lps += lpc * (v - lps);
                        v = lps;
                    }
                    x[i] = v;
                }
                efx_send_run(&f->e, f->type, x, out_l + o, out_r + o, m, any, lag);
            }
            f->hps = fm_flush(hps);
            f->lps = fm_flush(lps);
            return;
        }
    }
    for (o = 0; o < n; o += SUB) {
        float x[2 * SUB];
        int m = (int)(n - o < SUB ? n - o : SUB), i, any = 0;
        const int hp_on = f->hpv > 0, lp_on = f->lpv < 127;
        float hps = f->hps, lps = f->lps;
        const float hpc = f->hpc, lpc = f->lpc;
        for (i = 0; i < 6; i++) {
            float d = f->e.pt[i] - f->e.pc[i];
            f->e.pc[i] = fm_fabsf(d) <= 1e-6f * (fm_fabsf(f->e.pt[i]) + 1.0f) ? f->e.pt[i] : f->e.pc[i] + d * GLIDE;
        }
        for (i = 0; i < m; i++) {
            float v = in[o + i];
            any |= v != 0.0f;
            if (hp_on) {
                hps += hpc * (v - hps);
                v -= hps;
            }
            if (lp_on) {
                lps += lpc * (v - lps);
                v = lps;
            }
            x[i] = v;
        }
        f->hps = fm_flush(hps);
        f->lps = fm_flush(lps);
        if (send_own(f->type) && !out && f->lv >= 1.0f) {
            efx_send_run(&f->e, f->type, x, out_l + o, out_r + o, m, any, lag);
        } else {
            float r[SUB], g = f->lv, dg = out ? -1.0f / (float)n : 1.0f / 256.0f;   /* (out: to silence across the
                                                 * call; in: up in 256 frames) */
            if (out)
                g = 1.0f - (float)o / (float)n;
            else if (g < 1.0f) {                 /* (coming in: its input from silence too, so its lines start
                                                  * without a step) */
                float gi = g;
                for (i = 0; i < m; i++) {
                    gi = fm_minf(gi + dg, 1.0f);
                    x[i] *= gi;
                }
            }
            if (send_own(f->type)) {
                for (i = 0; i < m; i++)
                    r[i] = 0.0f;
                for (i = 0; i < m; i++)
                    x[i + SUB] = 0.0f;
                efx_send_run(&f->e, f->type, x, x + SUB, r, m, any, lag);
                for (i = 0; i < m; i++)
                    x[i] = x[i + SUB];
            } else {
                for (i = 0; i < m; i++)
                    r[i] = x[i];
                fx_other(f, x, r, m);
            }
            for (i = 0; i < m; i++) {
                if (g < 1.0f || out)
                    g = fm_clampf(g + dg, 0.0f, 1.0f);
                out_l[o + i] += g * x[i];
                out_r[o + i] += g * r[i];
            }
            if (!out)
                f->lv = g;
        }
    }
}

int fx_awake(const fxslot_t *f)
{
    if (f->type == EF_OFF || !fx_has(f, f->type, f->mode))
        return 0;
    return send_own(f->type) ? efx_send_awake(&f->e, f->type) : 1;
}

/* an old FX track's pick, knobs and the delay's three (fx.h) as the slot's values */
void fx_pick_slot(int pick, const uint8_t e[4], int width, int wobble, int smear, uint8_t *o)
{
    static const uint8_t EF[NFXT] = {EF_CHORUS, EF_DELAY, EF_LOFI, EF_PHASER, EF_REVERB};
    const int t = fx_pick_type(pick < 0 || pick >= NFXPICK ? 0 : pick);
    o[0] = EF[t];
    o[1] = e[0], o[2] = e[1], o[3] = e[2];
    o[5] = e[3], o[6] = o[7] = o[8] = 0;
    if (t == FXT_DELAY) {                        /* time, repeats, tone; fine, width, wobble, smear */
        o[2] = e[2], o[3] = e[3];
        o[5] = e[1], o[6] = (uint8_t)width, o[7] = (uint8_t)wobble, o[8] = (uint8_t)smear;
    } else if (t == FXT_REVERB) {                /* size, decay (motion), tone; the mode, damp (shimmer) */
        o[5] = (uint8_t)fx_pick_mode(pick);
        o[6] = e[3];
    }
}

/* ================================================================ master === */
/* the master's knob names, short enough for the knob strip: percussion, melodic, compressor
 * and pump are perc, mel, comp, pump; then the out page's list */
const char *const MS_NAME[NMS] = {"low", "mid", "high", "drive", "effect", "knob 1", "knob 2", "mix",
                                  "drums", "melodic", "comp", "pump", "pump by", "release", "accent", "level",
                                  "knob 3", "extra 1", "extra 2", "extra 3", "extra 4", "drums", "melodic", "mix",
                                  "res", "polish"};

typedef struct { float b0, b1, b2, a1, a2; } biq_t;
typedef struct { float x1, x2, y1, y2; } biqs_t;
/* the master filter (fx.h MS_DFILT ..): a state-variable filter's states, both sides; its cutoff (log2 Hz), damping
 * (1/Q) and wet, gliding once a block (mf_plan); a group's (the drums', the melodic one's) its sends' too (sc: s1's
 * two, s2's); the coefficients now (c: a1 0, none yet; made again only while they glide, never at rest), their step a
 * frame across the plan (dc, while mv), the frames the plan has left */
typedef struct { float a1, a2, a3, cx, c1, c2; } mfc_t;
typedef struct { float ic[4], lc, kc, w; mfc_t c, dc; uint16_t left; uint8_t mv; } mfilt_t;
static const uint8_t MF_KNOB[NMF] = {MS_DFILT, MS_MELF, MS_MFILT};
enum { MFM_OFF, MFM_LP, MFM_HP };

struct master {
    uint8_t pot[NMS];
    float gp, gm, glev;                       /* the group and master levels (targets) */
    float gp_c, gm_c, lev_c;                  /* gliding */
    float cg;                                 /* CLIP's drive (1 .. 2.5x); 0: off */
    float cg_c;                               /* its drive gliding there (~10 ms, as the level: a turn stepped it a block
                                               * at a time); 1 at rest when off; 0 until first set (taken at once) */
    /* EQ */
    biq_t eq[3];
    biqs_t eqs[2][3];
    uint8_t eq_on, comp_on;                   /* eq_on: bit b, band b moved off flat (a flat band is not run) */
    /* compressor (X0X's master.c) */
    float thr_db, slope, knee, a_att, a_rel, makeup, gr, ms, a_det, want, g_lin, g_step, gr_view;
    float ce;                                 /* the block's energy so far: the sum of both sides' squares (the compressor's level
                                               * is read once a MST_CR block) */
    uint8_t cr;
    /* polish: a de-harsh band. The 2 .. 5 kHz band (an SVF band-pass at 3.5 kHz, Q 1.2: unity at its centre) of both sides
     * is cut by how far the band's level on the mid stands over the louder of its two neighbours (the same band-pass at
     * 1.2 kHz and at 9 kHz): a peak sticking out of the spectrum, not a tilt or a roll-off (those never put the band over
     * its louder neighbour). Excess past PS_T dB is cut at PS_SLOPE x the knob, up to PS_CAP. Levels are read ahead of the
     * cut, every MST_CR samples */
#define PS_B0 0.166161146f                    /* the band-passes (Q 1.2, unity at the centre), each a biquad with b1 = 0, b2 = -b0: b0, a1, a2 */
#define PS_A1 -1.46459054f                    /* 3.5 kHz */
#define PS_A2 0.667677709f
#define PS_LB0 0.0661984743f                  /* 1.2 kHz, the lower neighbour */
#define PS_LA1 -1.84037344f
#define PS_LA2 0.867603051f
#define PS_HB0 0.285430979f                   /* 9 kHz, the upper neighbour */
#define PS_HA1 -0.406629198f
#define PS_HA2 0.429138042f
#define PS_EA 0.01798f                        /* the energies' one-pole, once a MST_CR block: 10 ms */
#define PS_T 2.0f                             /* the excess a band carries unharmed, dB (pink noise reads up to 1, white and a
                                               * tilt under 0) */
#define PS_SLOPE 1.5f                         /* dB of cut per dB of excess at the knob's top */
#define PS_CAP 9.0f                           /* the deepest cut, dB */
#define PS_IDLE_DB 0.003f                     /* a cut under this is gone (-72 dB of the band): a stage at 0 stops there */
#define PS_FLOOR 1e-4f                        /* the mix's energy under which nothing is judged (-40 dB re 1.0) */
#define PS_SHARE 3.16e-3f                     /* nor a band under this share of the mix (-25 dB): its level is no peak */
    float ps_i1[2], ps_i2[2];                 /* the band-pass's states (z1, z2), a side */
    float pn_i[4];                            /* the neighbours' (on the mid): lower z1, z2, upper z1, z2 */
    float pe[4];                              /* the energies: the band's, the lower neighbour's, the upper's, the mix's */
    float pa[4];                              /* their sums over the block so far (squares of the band-passes' outputs and the sides) */
    float po_db, po_g, po_step, po_f;         /* the cut (dB, smoothed), its gain (ramped over MST_CR samples), dB per dB of excess */
    float po_att, po_rel;                     /* the cut's attack and release, as coefficients of MST_CR samples */
    uint8_t po_on, po_run, po_cr;               /* the knob is not 0, the stage runs (a cut releasing after the knob went to 0 too), the decision's count */
    /* PUMP (X0X's): its depth (dB), its envelope (dB) and the target it rises to; the rise and the release
     * as coefficients of MST_CR samples (it moves where the gain is computed) */
    float pump_db, pump, pump_tgt, a_up, a_down, pump_view;
    float clip_pk, clip_view;         /* CLIP: the block's peak out of its knee; how deep into it, held and falling
                                       * (the Master EQ page) */
    float pg, pg_step;                /* its gain on the groups, ramped as a linear gain over MST_CR samples */
    uint8_t pcr, duck_mel;            /* (the countdown); duck_mel: a kit's hit keyed it, the melodic group ducks alone */
#define MST_CR 8                              /* (the gain computed every 8 samples, ramped between: 5.5 kHz) */
    /* limiter: a true-peak lookahead brickwall. The bus runs MST_LA samples through la / la_r while a 2x detector reads
     * the newest eight of them; the gain is held, followed and smoothed over MST_LW samples (see master_tail) */
#define MST_CEIL 0.861f                       /* the detector's ceiling: -1 dBTP (0.89125) less 0.3 dB, the reach its 8 taps fall short on
                                               * broadband sound by */
#define MST_LA 64                             /* the line: the audio's delay, samples (a power of 2) */
#define MST_LW 54                             /* the gain's smoothing window: its attack ramp takes this many samples */
#define MST_LB 68                             /* the hold's bucket: a peak's reduction holds MST_LB + 1 .. 2 * MST_LB samples */
#define MST_LQ 0.40f                          /* a side at or under this for 8 samples: the 2x read cannot reach MST_CEIL (2.1464 x) */
#define MST_RF 7.5557e-4f                     /* the release's two rates a sample: 30 ms (a short peak) ... */
#define MST_RS 9.0678e-5f                     /* ... 250 ms (reduction that has lasted) */
#define MST_LD_UP 1.5117e-4f                  /* how long it has lasted (ld, 0 .. 1): 150 ms to rise, ... */
#define MST_LD_DN 7.5586e-5f                  /* ... 300 ms to forget, the reduction under 0.97 */
    float la[MST_LA], la_r[MST_LA];
    float lf, ld, hold_cur, hold_prev;        /* the followed gain; how long it has been reducing; the hold's two buckets */
    int32_t la_pos, hold_n, gsum;             /* gsum: the last MST_LW of gring, summed */
    uint16_t gring[MST_LA];                   /* the followed gain a sample, Q15 rounded down */
    uint8_t quiet;                            /* samples since a side read over MST_LQ (8: the detector's window is quiet) */
    /* the slot (fx.h): its effect, knobs and states (dsp/efx.c efx_slot_run; sl.clr its memory still to clear, sl.mef
     * and sl.mmd the effect it was given for); its memory (the pool's: the engine's) and what the interrupt runs on */
    efx_slot_t sl;
    int16_t *mem, *mrun;                      /* (mrun: mem while it holds the effect, else 0) */
    uint8_t mnb, grow;                        /* (grow: its delay growing, a block fading: master_regrow) */
    uint8_t sw;                               /* the effect set (slot_set): the slot takes it at a block (master_memory),
                                               * the old one fading out a block first while the sound plays */
    uint8_t mfm[NMF];                         /* the filters' modes running (MFM_*): the drums', the melodic, the mix's */
    float bpm;
    mfilt_t mf[NMF];                          /* the drums' filter, the melodic group's, the mix's */
    float sc[2][4];                           /* the groups' sends' states (s1 two, s2 two) */
    /* Boutique Master Bus (8 stylized presets + 4 editable trims + signal-gated vinyl dust + A/B bypass) */
    uint8_t bus_flavor, bus_ab, bus_active;
    uint8_t bus_o1, bus_q;                    /* bus_o1: the tone bands that are first-order shelves; bus_q: 4-sample group */
    uint8_t bus_p[NMBP];                      /* live editable trims: MBP_TONE, MBP_DRIVE, MBP_WIDTH, MBP_DUST */
    uint32_t bus_rng;                         /* xorshift32 PRNG for light vinyl dust specks */
    biq_t beq[4];                             /* 4-band boutique mastering EQ (sub, mud carve, refine, air) */
    biqs_t beqs[2][4];
    float bus_side_lp, bus_side_lp2, bus_sub_lp, bus_sub_dcx, bus_sub_dcy;
    float bus_efast, bus_eslow;
    float bus_dcx[2], bus_dcy[2];
    float comp_sc_x[2], comp_sc_y[2];         /* 100 Hz sidechain HPF for boutique bus compressor */
    float bus_xacc, bus_xcur, bus_xstep;      /* the exciter: the group's input summed, the output now and its step a sample */
    float bus_pacc, bus_tg, bus_tstep;        /* the smack: the group's levels summed, the gain now and its step a sample */
    float bus_kmono, bus_width, bus_ex_drv, bus_ex_mix, bus_snap;
    float bus_spre, bus_spost, bus_k2, bus_k3;
    float bus_dust_lvl, bus_dust_env, bus_dust_lp, bus_dust_hp, bus_dust_px;
    uint32_t bus_dust_prob;                   /* sparse speck trigger threshold (out of 65536) */
};
_Static_assert(sizeof(struct master) <= MASTER_BYTES, "master_t does not fit MASTER_BYTES");

const char *const MBUS_NAME[NMBUS] = {
    "clean", "boutique", "analog glue", "club punch", "tape warmth", "lofi vinyl", "sp grit", "dream silk"
};

/* Compact preset table for Boutique Master Bus (replaces verbose per-flavor branches and saves flash) */
typedef struct {
    float f0, g0, q0;                         /* band 0: q0 == 0 -> 1st-order low shelf, else peak */
    float f1, g1, q1;                         /* band 1: low-mid de-mud / character peak */
    float f2, g2, q2;                         /* band 2: 3-4 kHz silk harshness tamer (Mid + Side) */
    float f3, g3;                             /* band 3: 1st-order HF air / vintage roll-off (Mid + Side) */
    float mono_hz, width, ex_drv, ex_mix, snap;
    float spre, k2, k3;
    float att_ms, rel_ms, thr_db, slope, mk_db;
    uint8_t def_p[NMBP];                      /* default editable trims: tone, drive, width, dust */
} mbus_spec_t;

static const mbus_spec_t MBUS_SPEC[NMBUS] = {
    /* 0: clean (bypass) */
    {60, 0, 0, 300, 0, 1, 3600, 0, 1, 12000, 0, 120, 1.0f, 0, 0, 0, 1.0f, 0, 0, 18, 95, -14, 0.5f, 0, {64, 0, 64, 0}},
    /* 1: boutique — Flagship Auto-Silk 4-band sweetening + 3.6 kHz silk dip + punchy API glue */
    {58, 2.0f, 0, 300, -2.0f, 0.95f, 3600, -1.2f, 0.85f, 12500, 0.9f, 140, 1.24f, 2.6f, 0.18f, 0.18f,
     1.48f, 0.048f, 0.072f, 24, 64, -13.0f, 0.6667f, 3.0f, {64, 56, 68, 0}},
    /* 2: analog glue — British console glue, Pultec warmth, silky 4 kHz & airy sheen */
    {65, 1.6f, 0, 290, -1.5f, 0.90f, 4000, -1.0f, 0.85f, 12500, 0.7f, 130, 1.20f, 2.2f, 0.12f, 0.12f,
     1.38f, 0.078f, 0.050f, 18, 95, -14.0f, 0.50f, 2.2f, {64, 52, 64, 0}},
    /* 3: club punch — Deep mono-locked sub, boxiness carve, crisp transient snap & 3:1 punch */
    {56, 2.4f, 0, 315, -2.1f, 1.00f, 3500, -1.3f, 0.90f, 11800, 1.2f, 150, 1.24f, 2.9f, 0.22f, 0.26f,
     1.56f, 0.052f, 0.088f, 24, 62, -13.0f, 0.6667f, 3.0f, {66, 64, 68, 0}},
    /* 4: tape warmth — 70s reel-to-reel head bump, rich even-harmonic tape warmth & smooth top */
    {78, 2.4f, 0.82f, 310, -1.0f, 0.85f, 3200, -0.8f, 0.80f, 11500, -2.2f, 115, 1.16f, 2.4f, 0.15f, 0.05f,
     1.62f, 0.145f, 0.085f, 14, 145, -16.0f, 0.44f, 2.4f, {56, 74, 60, 10}},
    /* 5: lofi vinyl — Warm 90 Hz analog record roundness, sweet rolled-off highs, tube/wax sat & light dust specks */
    {92, 2.8f, 0.75f, 340, -1.2f, 0.85f, 3600, -1.8f, 0.80f, 6200, -4.8f, 125, 1.04f, 2.5f, 0.16f, 0.04f,
     1.74f, 0.195f, 0.105f, 12, 165, -17.0f, 0.54f, 2.1f, {48, 84, 52, 46}},
    /* 6: sp grit — SP-1200 / MPC boom-bap thump, forward mid bite, silky top roll-off & pumping squash */
    {110, 2.6f, 0.85f, 420, -1.4f, 0.90f, 2800, 0.6f, 0.85f, 8800, -3.2f, 140, 1.08f, 2.8f, 0.20f, 0.22f,
     1.78f, 0.150f, 0.140f, 16, 72, -15.0f, 0.68f, 3.2f, {54, 90, 56, 24}},
    /* 7: dream silk — Lush wide stereo halo above 175 Hz, deep sub cushion & velvety 3.4 kHz silk */
    {54, 1.8f, 0, 280, -1.6f, 0.90f, 3400, -1.5f, 0.80f, 13000, 1.4f, 175, 1.36f, 2.0f, 0.10f, 0.06f,
     1.34f, 0.068f, 0.036f, 28, 180, -15.0f, 0.38f, 1.8f, {72, 44, 82, 0}},
};

void master_bus_defaults(int flavor, uint8_t *tone, uint8_t *drive, uint8_t *width, uint8_t *dust)
{
    const mbus_spec_t *sp = &MBUS_SPEC[flavor < 0 ? 0 : flavor >= NMBUS ? NMBUS - 1 : flavor];
    if (tone)  *tone  = sp->def_p[MBP_TONE];
    if (drive) *drive = sp->def_p[MBP_DRIVE];
    if (width) *width = sp->def_p[MBP_WIDTH];
    if (dust)  *dust  = sp->def_p[MBP_DUST];
}

/* the bus's headroom: the groups enter it 8 dB down, so a project's chords and its kit peak a few dB under full scale
 * before the EQ, the slot, the compressor and the limiter (at unity they peaked at +2 .. +9 dBFS: the limiter always
 * working, the organs audibly squashed; 2026-10-19). The drums and the synths keep their balance; the FM-1's volume
 * makes up the level */
#ifndef MST_HEADROOM                          /* (tests/host/fx_test.sh: 1, the master's mechanics at unity) */
#define MST_HEADROOM 0.4f
#endif
static float level_lin(int v)                 /* 0 .. 100 .. 127: silence, unity (exactly), 2x */
{
    float x = (float)(v < 0 ? 0 : v > 127 ? 127 : v);
    return x <= 100.0f ? x * x * 0.0001f : 1.0f + (x - 100.0f) * (1.0f / 27.0f);
}
static float coef_ms(float t) { return fm_expf(-1000.0f / (t * SR)); }
float master_pump_ms(int v) { return 10.0f * fm_exp2f((float)v * (7.229f / 127.0f)); }   /* X0X's release: 10 .. 1500 */
int master_max(int p) { return p == MS_PUMP_BY ? NPB - 1 : p == MS_PUMP_ACC ? 1 : p == MS_CTYPE ? NEF - 1 : 127; }
/* PUMP's duck rises over this (X0X's MASTER_PUMP_RISE_MS): 12 ms lets the kick's attack through and then ducks;
 * at 3 ms X0X heard a click on every kick */
#define MST_PUMP_RISE_MS 12.0f

/* RBJ: a low shelf, a peak, a high shelf, gain in dB */
static void biq_shelf(biq_t *q, float hz, float db, int high)
{
    float A = fm_exp2f(db * (3.3219281f / 40.0f)), w = FM_TWO_PI * hz / SR, cs = fm_cosf(w), sn = fm_sinf(w);
    float al = sn * 0.5f * 1.4142136f, sa = 2.0f * fm_sqrtf(A) * al, ia, c = high ? -cs : cs;
    float a0 = (A + 1.0f) + (A - 1.0f) * c + sa;
    ia = 1.0f / a0;
    q->b0 = A * ((A + 1.0f) - (A - 1.0f) * c + sa) * ia;
    q->b1 = (high ? -2.0f : 2.0f) * A * ((A - 1.0f) - (A + 1.0f) * c) * ia;
    q->b2 = A * ((A + 1.0f) - (A - 1.0f) * c - sa) * ia;
    q->a1 = (high ? 2.0f : -2.0f) * ((A - 1.0f) + (A + 1.0f) * c) * ia;
    q->a2 = ((A + 1.0f) + (A - 1.0f) * c - sa) * ia;
}
/* a first-order shelf (bilinear, gain db at its far end, half of it at hz: within 0.5 dB of the RBJ shelf's curve across the
 * band): b0, b1, a1, with b2 = a2 = 0 */
static void biq_shelf1(biq_t *q, float hz, float db, int high)
{
    const float G = fm_exp2f(db * (3.3219281f / 20.0f)), w = FM_PI * hz / SR, t = fm_sinf(w) / fm_cosf(w), sg = fm_sqrtf(G);
    const float wp = high ? t * sg : t / sg, wz = high ? wp / G : wp * G, ia = 1.0f / (1.0f + wp);
    q->b0 = (high ? G : 1.0f) * (1.0f + wz) * ia;
    q->b1 = (high ? G : 1.0f) * (wz - 1.0f) * ia;
    q->b2 = 0.0f;
    q->a1 = (wp - 1.0f) * ia;
    q->a2 = 0.0f;
}
static void biq_peak(biq_t *q, float hz, float db, float Q)
{
    float A = fm_exp2f(db * (3.3219281f / 40.0f)), w = FM_TWO_PI * hz / SR, cs = fm_cosf(w), sn = fm_sinf(w);
    float al = sn / (2.0f * Q), ia = 1.0f / (1.0f + al / A);
    q->b0 = (1.0f + al * A) * ia;
    q->b1 = -2.0f * cs * ia;
    q->b2 = (1.0f - al * A) * ia;
    q->a1 = -2.0f * cs * ia;
    q->a2 = (1.0f - al / A) * ia;
}

static void eq_coefs(master_t *m)
{
    float lo = ((float)m->pot[MS_EQ_LO] - 64.0f) * (12.0f / 64.0f);
    float mid = ((float)m->pot[MS_EQ_MID] - 64.0f) * (12.0f / 64.0f);
    float hi = ((float)m->pot[MS_EQ_HI] - 64.0f) * (12.0f / 64.0f);
    biq_shelf(&m->eq[0], 120.0f, lo, 0);
    biq_peak(&m->eq[1], 1000.0f, mid, 0.8f);
    biq_shelf(&m->eq[2], 6000.0f, hi, 1);
    {   /* the bands moved off flat (a flat one is 0 dB: it would only round); one turned on starts from rest */
        uint8_t on = (uint8_t)((m->pot[MS_EQ_LO] != 64) | (m->pot[MS_EQ_MID] != 64) << 1 | (m->pot[MS_EQ_HI] != 64) << 2);
        int b;
        for (b = 0; b < 3; b++)
            if ((on & ~m->eq_on) >> b & 1u) {
                static const biqs_t rest;
                m->eqs[0][b] = rest;
                m->eqs[1][b] = rest;
            }
        m->eq_on = on;
    }
}

/* polish's numbers from its knob; turned on with the stage at rest it starts from nothing. At 0 the stage runs on until
 * its cut has released (master_tail), then the bus passes bit for bit */
static void polish_coefs(master_t *m)
{
    m->po_f = (float)m->pot[MS_POLISH] * (PS_SLOPE / 127.0f);
    m->po_att = coef_ms(4.0f / (float)MST_CR);
    m->po_rel = coef_ms(80.0f / (float)MST_CR);
    m->po_on = m->pot[MS_POLISH] != 0;
    if (m->po_on && !m->po_run) {
        int k;
        for (k = 0; k < 2; k++)
            m->ps_i1[k] = m->ps_i2[k] = 0.0f;
        for (k = 0; k < 4; k++)
            m->pn_i[k] = m->pe[k] = m->pa[k] = 0.0f;
        m->po_db = m->po_step = 0.0f;
        m->po_g = 1.0f;
        m->po_cr = 0;
        m->po_run = 1;
    }
}

/* X0X's one-knob COMP: the threshold falls (-4 .. -32 dB), the ratio climbs (1.5:1 .. 6:1), the
 * makeup follows (0.85 of the reduction at the threshold); attack 2.6 ms, release 106 ms */
static void comp_coefs(master_t *m)
{
    static const float R[6] = {1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 6.0f};
    int v = m->pot[MS_COMP], ri = v ? 1 + (int)((float)v * (4.0f / 127.0f) + 0.5f) : 0;
    float x = (float)v * (1.0f / 127.0f), thr = -4.0f - 28.0f * x, mk;
    uint8_t was = m->comp_on;
    mk = ri ? fm_minf(-thr * (1.0f - 1.0f / R[ri]) * 0.85f, 24.0f) : 0.0f;
    m->thr_db = thr;
    m->slope = 1.0f - 1.0f / R[ri];
    m->knee = 6.0f;
    m->a_att = coef_ms(2.6f / (float)MST_CR);
    m->a_rel = coef_ms(106.0f / (float)MST_CR);
    m->a_det = coef_ms(8.0f / (float)MST_CR);
    m->makeup = ri ? fm_db2lin(mk) : 1.0f;              /* (the pump alone: unity under it) */
    /* Boutique Master Bus: table-driven preset compression + built-in glue */
    if (m->bus_active) {
        const mbus_spec_t *sp = &MBUS_SPEC[m->bus_flavor];
        m->a_att = coef_ms(sp->att_ms / (float)MST_CR);
        m->a_rel = coef_ms(sp->rel_ms / (float)MST_CR);
        if (!ri) {
            ri = 2;
            m->thr_db = sp->thr_db;
            m->slope = sp->slope;
            m->makeup = fm_db2lin(sp->mk_db);
        }
    }
    m->pump_db = 24.0f * (float)m->pot[MS_PUMP] * (1.0f / 127.0f);
    m->a_up = coef_ms(MST_PUMP_RISE_MS / (float)MST_CR);
    m->a_down = coef_ms(master_pump_ms(m->pot[MS_PUMP_REL]) / (float)MST_CR);
    if (!m->pot[MS_PUMP])
        m->pump = m->pump_tgt = 0.0f;
    m->comp_on = ri != 0;                        /* (the pump is on the groups: process's first loop) */
    if (m->comp_on && !was) {
        m->g_lin = m->makeup;
        m->g_step = 0.0f;
        m->cr = 0;
        m->ce = 0.0f;
    }
}

static void bus_coefs(master_t *m)
{
    uint8_t was = m->bus_active;
    m->bus_active = (uint8_t)(m->bus_ab && m->bus_flavor != MB_CLEAN && m->bus_flavor < NMBUS);
    if (!m->bus_active) {
        comp_coefs(m);
        return;
    }
    {
        const mbus_spec_t *sp = &MBUS_SPEC[m->bus_flavor];
        /* Live editable offsets relative to each preset's studio defaults */
        const float dt = ((float)m->bus_p[MBP_TONE] - (float)sp->def_p[MBP_TONE]) * (1.0f / 64.0f);
        const float d_base = sp->def_p[MBP_DRIVE] > 8 ? (float)sp->def_p[MBP_DRIVE] : 56.0f;
        const float d_scale = 0.25f + 0.75f * ((float)m->bus_p[MBP_DRIVE] / d_base);
        const float dw = ((float)m->bus_p[MBP_WIDTH] - (float)sp->def_p[MBP_WIDTH]) * (1.0f / 64.0f);
        const float dust_u = (float)m->bus_p[MBP_DUST] * (1.0f / 127.0f);
        const float g0 = fm_clampf(sp->g0 - dt * 1.6f, -3.0f, 5.5f);
        const float g2 = fm_clampf(sp->g2 + dt * 0.9f, -4.0f, 2.5f);
        const float g3 = fm_clampf(sp->g3 + dt * 3.4f, -8.0f, 4.5f);
        const float spre = fm_clampf(1.0f + (sp->spre - 1.0f) * d_scale, 1.02f, 2.15f);
        if (sp->q0 <= 0.0f) {
            biq_shelf1(&m->beq[0], sp->f0, g0, 0);
            m->bus_o1 = 0x9;
        } else {
            biq_peak(&m->beq[0], sp->f0, g0, sp->q0);
            m->bus_o1 = 0x8;
        }
        biq_peak(&m->beq[1], sp->f1, sp->g1, sp->q1);
        biq_peak(&m->beq[2], sp->f2, g2, sp->q2);
        biq_shelf1(&m->beq[3], sp->f3, g3, 1);
        m->bus_kmono = onepole_k(sp->mono_hz);
        m->bus_width = fm_clampf(sp->width + dw * 0.42f, 0.55f, 1.65f);
        m->bus_ex_drv = sp->ex_drv;
        m->bus_ex_mix = sp->ex_mix * fm_clampf(d_scale, 0.4f, 1.45f);
        m->bus_snap = sp->snap;
        m->bus_spre = spre;
        /* Honest level-matched post-gain for clean A/B comparison across drive settings */
        m->bus_spost = 1.0f / (0.94f * spre + 0.06f);
        m->bus_k2 = fm_clampf(sp->k2 * d_scale, 0.0f, 0.28f);
        m->bus_k3 = fm_clampf(sp->k3 * d_scale, 0.0f, 0.20f);
        /* Signal-gated analog vinyl dust specks & gentle warm surface floor (0 = skipped completely) */
        m->bus_dust_lvl = m->bus_p[MBP_DUST] ? dust_u * dust_u * 0.0045f + dust_u * 0.0018f : 0.0f;
        m->bus_dust_prob = m->bus_p[MBP_DUST] ? (uint32_t)(3.0f + dust_u * 18.0f) : 0u;
    }
    if (!was) {
        static const biqs_t rest;
        for (int b = 0; b < 4; b++)
            m->beqs[0][b] = m->beqs[1][b] = rest;
        m->bus_side_lp = m->bus_side_lp2 = m->bus_sub_lp = m->bus_sub_dcx = m->bus_sub_dcy = 0.0f;
        m->bus_efast = m->bus_eslow = 0.0f;
        m->bus_xacc = m->bus_xcur = m->bus_xstep = m->bus_pacc = m->bus_tstep = 0.0f;
        m->bus_tg = 1.0f;
        m->bus_q = 0;
        m->bus_dcx[0] = m->bus_dcx[1] = m->bus_dcy[0] = m->bus_dcy[1] = 0.0f;
        m->comp_sc_x[0] = m->comp_sc_x[1] = m->comp_sc_y[0] = m->comp_sc_y[1] = 0.0f;
        m->bus_dust_env = m->bus_dust_lp = m->bus_dust_hp = m->bus_dust_px = 0.0f;
    }
    comp_coefs(m);
}

void master_set_bus(master_t *m, int flavor, int ab)
{
    int f = flavor < 0 ? 0 : flavor >= NMBUS ? NMBUS - 1 : flavor;
    if (f != m->bus_flavor) {
        const mbus_spec_t *sp = &MBUS_SPEC[f];
        for (int i = 0; i < NMBP; i++)
            m->bus_p[i] = sp->def_p[i];
    }
    m->bus_flavor = (uint8_t)f;
    m->bus_ab = (uint8_t)(ab != 0);
    bus_coefs(m);
}

void master_set_bus_param(master_t *m, int which, int val)
{
    if (which < 0 || which >= NMBP)
        return;
    m->bus_p[which] = (uint8_t)(val < 0 ? 0 : val > 127 ? 127 : val);
    bus_coefs(m);
}

/* the slot's values from the knobs (master_set): its effect (off at mix 0: the stage skipped), knobs, mix, extras; the
 * interrupt runs it as they are (efx_slot_run: a new effect from rest; its knobs and mix glide). Another effect (or
 * reverb mode) set while the sound plays: master_memory takes it at a block, the old one fading out a block first
 * (efx_slot_want); then it runs on no memory until master_memory gives it its own */
static int slot_mode(const efx_slot_t *sl) { return sl->ef == EF_REVERB && sl->xt[0] < NRV ? sl->xt[0] : 0; }
static void slot_set(master_t *m)
{
    efx_slot_t *sl = &m->sl;
    sl->k[0] = (float)m->pot[MS_CAMT];
    sl->k[1] = (float)m->pot[MS_CTONE];
    sl->k[2] = (float)m->pot[MS_CK3];
    sl->mix = m->pot[MS_CMIX];
    for (int i = 1; i < 4; i++)
        sl->xt[i] = m->pot[MS_CX1 + i];
    m->sw = (uint8_t)(m->pot[MS_CMIX] && m->pot[MS_CTYPE] < NEF ? m->pot[MS_CTYPE] : EF_OFF);
    if (!sl->live) {                             /* (before the sound: at once) */
        sl->ef = m->sw;
        sl->xt[0] = m->pot[MS_CX1];
    }
    if (sl->ef != sl->mef || slot_mode(sl) != (int)(sl->mmd & ~EFX_GROWN))
        m->mrun = 0;
}
int master_effect(const master_t *m) { return m->sl.ef; }
int master_regrow(master_t *m)                    /* (EFX_GROW blocks fading out, then its memory let go) */
{
    if (m->grow == 1)
        return m->grow = 0;
    m->grow = (uint8_t)(m->grow ? m->grow - 1 : EFX_GROW);
    return 1;
}
int master_need(const master_t *m)               /* (a delay: what its time needs, never fewer than it holds) */
{
    const efx_slot_t *sl = &m->sl;
    if (sl->ef == EF_DELAY)
        return efx_delay_blocks((int)sl->k[0], sl->xt[0], m->bpm, m->mem && sl->mef == EF_DELAY ? m->mnb : 0, 2);
    return sl->ef != EF_OFF ? efx_need(sl->ef, slot_mode(sl), 2) : 0;
}
int master_room(const master_t *m)               /* (a delay plays in any memory: its time halved if it is short) */
{
    return m->sl.ef == EF_DELAY ? m->mem != 0 && m->mnb > 0 : master_need(m) <= (m->mem ? m->mnb : 0);
}
int master_memory(master_t *m, int16_t *mem, int nb)
{
    efx_slot_t *sl = &m->sl;
    const int x0 = m->pot[MS_CX1], ef = efx_slot_want(sl, m->sw, m->sw == EF_REVERB && x0 < NRV ? x0 : 0);
    if (!sl->fo) {                               /* (the effect set, unless the old one fades out this block) */
        sl->ef = (uint8_t)ef;
        sl->xt[0] = (uint8_t)x0;
    }
    if (m->grow && !(sl->ef == EF_DELAY && master_need(m) > nb))
        m->grow = 0;                             /* (turned back while it faded: it stays) */
    if (m->grow && sl->live)                     /* (its delay growing: it fades out, grow blocks left, its dry held) */
        sl->fo = m->grow, sl->mmd |= EFX_GROWN;
    if (!mem)
        nb = 0;
    if (mem != m->mem || nb != m->mnb || sl->ef != sl->mef || slot_mode(sl) != (int)(sl->mmd & ~EFX_GROWN)) {   /* (new memory, or the
                                                  * effect it held changed: cleared, the effect from rest) */
        m->mem = mem;
        m->mnb = (uint8_t)nb;
        sl->nb = (uint8_t)nb;                    /* (a delay's lines: their length from it, big_run) */
        sl->clr = (uint8_t)nb;
        sl->zef = EF_OFF;
        sl->mmd = (uint8_t)(slot_mode(sl) | (sl->ef == EF_DELAY && sl->mef == EF_DELAY ? sl->mmd & EFX_GROWN : 0));
        sl->mef = sl->ef;
    }
    efx_clear_step(m->mem, m->mnb, &sl->clr, EFX_CLR);
    m->mrun = master_room(m) ? m->mem : 0;
    return sl->clr;
}
void master_tempo(master_t *m, float bpm)
{
    if (bpm > 20.0f)
        m->bpm = bpm;
}
/* the master runs from RAM (tools/size_fns.py RAM_DSP), the slot from the flash: out of a direct call's reach, called
 * through a pointer the compiler cannot fold (engine.c DSP_FAR) */
static inline void *dsp_far(void *p) { void *volatile q = p; return q; }

void master_init(master_t *m)
{
    static const uint8_t DEF[NMS] = {64, 64, 64, 0, EF_OFF, 40, 64, 127, 100, 100, 0, 0, PB_KICK, MS_PUMP_REL_DEF, 1, 100,
                                     0, 0, 0, 0, 0, MS_FILT_OFF, MS_FILT_OFF, MS_FILT_OFF, 0, POLISH_DEF};
    uint32_t i;
    uint8_t *z = (uint8_t *)m;
    for (i = 0; i < sizeof *m; i++)
        z[i] = 0;
    for (i = 0; i < NMS; i++)
        m->pot[i] = DEF[i];
    m->lf = m->hold_cur = m->hold_prev = 1.0f;   /* (the limiter at rest: no reduction anywhere in its window) */
    m->gsum = MST_LW << 15;
    for (i = 0; i < MST_LA; i++)
        m->gring[i] = 1u << 15;
    m->pg = 1.0f;                                /* (the pump's gain: none ducked) */
    m->gp = m->gp_c = m->gm = m->gm_c = MST_HEADROOM;
    m->glev = m->lev_c = 1.0f;
    m->bpm = 120.0f;
    m->bus_flavor = MB_CLEAN;
    m->bus_ab = 1;
    m->bus_active = 0;
    m->bus_rng = 0x57B1A3C9u;
    for (i = 0; i < NMBP; i++)
        m->bus_p[i] = MBUS_SPEC[MB_CLEAN].def_p[i];
    eq_coefs(m);
    polish_coefs(m);
    comp_coefs(m);
    slot_set(m);
}

void master_clear(master_t *m)                  /* (its memory given again: the engine's next block) */
{
    uint8_t pot[NMS], bf = m->bus_flavor, bab = m->bus_ab, bp[NMBP];
    float bpm = m->bpm;
    uint32_t i;
    for (i = 0; i < NMS; i++)
        pot[i] = m->pot[i];
    for (i = 0; i < NMBP; i++)
        bp[i] = m->bus_p[i];
    master_init(m);
    m->bpm = bpm;
    for (i = 0; i < NMS; i++)
        master_set(m, (int)i, pot[i]);
    master_set_bus(m, bf, bab);
    for (i = 0; i < NMBP; i++)
        m->bus_p[i] = bp[i];
    bus_coefs(m);
}

void master_set(master_t *m, int p, int v)
{
    if (p < 0 || p >= NMS)
        return;
    m->pot[p] = (uint8_t)(v < 0 ? 0 : v > master_max(p) ? master_max(p) : v);
    if (p <= MS_EQ_HI)
        eq_coefs(m);
    else if (p == MS_CLIP) {
        m->cg = v ? fm_exp2f((float)v * (1.3288f / 127.0f)) : 0.0f;   /* 0 .. +8 dB of drive (at +12 the top half
                                                                     * flattened a mix); 0: the stage skipped */
        if (m->cg_c == 0.0f)                                      /* (a new master: no glide in) */
            m->cg_c = m->cg != 0.0f ? m->cg : 1.0f;
    } else if (p == MS_POLISH)
        polish_coefs(m);
    else if (p <= MS_CMIX || (p >= MS_CK3 && p <= MS_CX4))
        slot_set(m);
    else if (p >= MS_DFILT)
        return;                                           /* (the filters: master_process reads them, mf_run) */
    else if (p == MS_PERC)
        m->gp = level_lin(v) * MST_HEADROOM;
    else if (p == MS_MEL)
        m->gm = level_lin(v) * MST_HEADROOM;
    else if (p == MS_LEVEL)
        m->glev = level_lin(v);
    else
        comp_coefs(m);                                    /* comp, the pump's depth, source, release, accent */
}

float master_gr_db(const master_t *m) { return m->gr_view; }
float master_pump_db(const master_t *m) { return m->pump_view; }
/* CLIP's meter, once a block (engine.c, in the flash: the RAM's master_process only keeps the block's peak): how deep
 * into the knee that peak went, 0 (under its 0.5: untouched) .. 1 (at its 0.8 ceiling), held and falling (~130 ms to
 * half: a hit stays long enough to read) */
float master_clip_depth(master_t *m)
{
    float d = m->cg != 0.0f ? fm_clampf((m->clip_pk - 0.5f) * (1.0f / 0.3f), 0.0f, 1.0f) : 0.0f;
    m->clip_view = d > m->clip_view ? d : m->clip_view * 0.97f;
    return m->clip_view;
}

void master_key(master_t *m, int src, int vel, int kit)
{
    float t;
    if (!m->pot[MS_PUMP] || src != m->pot[MS_PUMP_BY])
        return;
    t = m->pot[MS_PUMP_ACC] ? m->pump_db * (0.5f + 0.5f * (float)(vel < 0 ? 0 : vel > 127 ? 127 : vel) * (1.0f / 127.0f))
                            : m->pump_db;                   /* an accented hit pumps deeper (X0X: 0.5 .. 1) */
    if (t > m->pump_tgt)
        m->pump_tgt = t;
    m->duck_mel = (uint8_t)(kit != 0);           /* a kick (a kit's hit) ducks the rest, never itself */
}

static inline float gr_of(const master_t *m, float lv)       /* the static curve, soft knee (dB) */
{
    float over = lv - m->thr_db, h = 0.5f * m->knee;
    if (over <= -h)
        return 0.0f;
    if (over >= h)
        return m->slope * over;
    over += h;
    return m->slope * over * over / (2.0f * m->knee);
}
/* the output's knee above 0.89 (a = |s|): only samples past it take the call, and one copy serves every use in the RAM code */
static __attribute__((noinline)) float soft_knee(float a)
{
    return 0.89f + 0.11f * fm_tanhf((a - 0.89f) * 9.0f);
}
static inline float soft_ceiling(float s)
{
    const float a = fm_fabsf(s);
    if (a > 0.89f) {
        const float r = soft_knee(a);
        return s > 0.0f ? r : -r;
    }
    return s;
}
/* CLIP: a symmetric soft knee, flat to 0.5, then rounding towards the limiter's 0.8 (odd harmonics only) */
static inline float clip_knee(float s)
{
    if (s > 0.5f || s < -0.5f)
        s = s > 0.0f ? 0.5f + 0.3f * fm_tanhf((s - 0.5f) * (1.0f / 0.3f))
                     : -0.5f - 0.3f * fm_tanhf((-s - 0.5f) * (1.0f / 0.3f));
    return s;
}
static inline float glide1(float cur, float tgt)             /* a level knob: ~10 ms, then exact */
{
    if (cur == tgt)
        return cur;
    cur += (tgt - cur) * 0.0022651f;
    return fm_fabsf(tgt - cur) < 1e-5f ? tgt : cur;
}

#ifdef PLAT_HOST
int fx_host_stage = 9;                        /* the host's taps (host.c SOUNDPLANT_MST): 0 the groups only, 1 + EQ, 2 + the slot,
                                               * 3 + comp and level, else all (the limiter) */
#define STAGE(k) (fx_host_stage >= (k))
#else
#define STAGE(k) 1
#endif
/* one biquad over a block, its state in registers (the band-major order of master_process: each band's samples
 * are the same as the sample-major loop's, operation for operation) */
static inline void biq_block(const biq_t *q, biqs_t *st, float *x, uint32_t n)
{
    const float b0 = q->b0, b1 = q->b1, b2 = q->b2, a1 = q->a1, a2 = q->a2;
    float x1 = st->x1, x2 = st->x2, y1 = st->y1, y2 = st->y2;
    uint32_t i;
    for (i = 0; i < n; i++) {
        float in = x[i], y = b0 * in + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1;
        x1 = in;
        y2 = y1;
        y1 = y;
        x[i] = y;
    }
    st->x1 = x1;
    st->x2 = x2;
    st->y1 = fm_flush(y1);
    st->y2 = fm_flush(y2);
}
/* one biquad over a block, transposed direct form II (its states z1, z2 in x1, x2): the Master Bus's tone bands */
static inline void tdf2_block(const biq_t *q, biqs_t *st, float *x, uint32_t n)
{
    const float b0 = q->b0, b1 = q->b1, b2 = q->b2, a1 = q->a1, a2 = q->a2;
    float z1 = st->x1, z2 = st->x2;
    uint32_t i;
    for (i = 0; i < n; i++) {
        const float in = x[i], y = b0 * in + z1;
        z1 = b1 * in - a1 * y + z2;
        z2 = b2 * in - a2 * y;
        x[i] = y;
    }
    st->x1 = fm_flush(z1);
    st->x2 = fm_flush(z2);
}
/* the same for a first-order band (b0, b1, a1: a shelf): the state z1 in x1 */
static inline void tdf1_block(const biq_t *q, biqs_t *st, float *x, uint32_t n)
{
    const float b0 = q->b0, b1 = q->b1, a1 = q->a1;
    float z1 = st->x1;
    uint32_t i;
    for (i = 0; i < n; i++) {
        const float in = x[i], y = b0 * in + z1;
        z1 = b1 * in - a1 * y;
        x[i] = y;
    }
    st->x1 = fm_flush(z1);
}
/* a soft clip with no exp and no divide (the Master Bus's saturation and exciter): tanh's slope at 0, level (1.0) from 1.5 */
static inline float sat3(float x)
{
    x = fm_clampf(x, -1.5f, 1.5f);
    return x - x * x * x * (1.0f / 6.75f);
}
/* the limiter's 2x detector on one side: its newest eight samples w0 .. w7 (w7 = cur, the others the line's last seven),
 * the sample before the middle (w3) and the point halfway between it and w4 (Kaiser-windowed sinc, beta 3.5, symmetric
 * taps: the least-squares fit to a half-sample delay over 0 .. 0.9 of Nyquist, DC gain 1, absolute sum 2.1464). A peak
 * between the two reads at most cos(pi f / 2 fs) low: 0.7 dB at 11 kHz, 1.9 dB at 18 kHz, 3 dB at Nyquist */
static inline float mst_side(const float *r, int32_t pos, float cur)
{
    const float u0 = -0.0730419571f, u1 = 0.117495717f, u2 = -0.21359511f, u3 = 0.66914135f;
    const float w0 = r[(pos - 7) & (MST_LA - 1)], w1 = r[(pos - 6) & (MST_LA - 1)], w2 = r[(pos - 5) & (MST_LA - 1)],
                w3 = r[(pos - 4) & (MST_LA - 1)], w4 = r[(pos - 3) & (MST_LA - 1)], w5 = r[(pos - 2) & (MST_LA - 1)],
                w6 = r[(pos - 1) & (MST_LA - 1)], w7 = cur;
    const float y2 = u0 * (w0 + w7) + u1 * (w1 + w6) + u2 * (w2 + w5) + u3 * (w3 + w4);
    return fm_maxf(fm_fabsf(w3), fm_fabsf(y2));
}
/* the gain the sample at the window's middle needs: the ceiling over the larger side's true peak (1 when it reads under) */
static inline float mst_req(const float *la, const float *la_r, int32_t pos, float s, float sr)
{
    const float tp = fm_maxf(mst_side(la, pos, s), mst_side(la_r, pos, sr));
    return tp > MST_CEIL ? MST_CEIL / tp : 1.0f;
}
/* one step of a band-pass biquad (b1 = 0, b2 = -b0; transposed direct form II, states z1, z2), unity at its centre */
static inline float ps_bp(float x, float *z1, float *z2, float b0, float a1, float a2)
{
    const float t = b0 * x, y = t + *z1;
    *z1 = *z2 - a1 * y;
    *z2 = -t - a2 * y;
    return y;
}
/* the master filter (fx.h): a knob's cutoff in log2 Hz on its side of the centre (62..66 off) */
#define MF_LP_TOP 14.2877123f                 /* log2 20000: the low-pass's open end (61) */
#define MF_LP_OCT (8.38082178f / 61.0f)       /* down to 60 Hz at 0 */
#define MFM_HP_BOT 4.32192809f                 /* log2 20: the high-pass's open end (67) */
#define MFM_HP_OCT (8.64385619f / 60.0f)       /* up to 8 kHz at 127 */
static int mf_mode(int v) { return v < MS_FILT_OFF - 2 ? MFM_LP : v > MS_FILT_OFF + 2 ? MFM_HP : MFM_OFF; }
static float mf_log2hz(int v)
{
    return v < MS_FILT_OFF ? MF_LP_TOP - (float)(MS_FILT_OFF - 3 - v) * MF_LP_OCT
                           : MFM_HP_BOT + (float)(v - (MS_FILT_OFF + 3)) * MFM_HP_OCT;
}
static float mf_k(int r) { return 1.41421356f * (1.0f - 0.9f * (1.0f / 127.0f) * (float)r); }   /* 1/Q: 0.71 .. 7.1 */
float master_filter_hz(int v)
{
    const int md = mf_mode(v);
    return md == MFM_OFF ? 0.0f : (md == MFM_HP ? -1.0f : 1.0f) * fm_exp2f(mf_log2hz(v));
}
float master_filter_db(int v, int r, float hz)
{
    const int md = mf_mode(v);
    float x, x2, k, g2;
    if (md == MFM_OFF)
        return 0.0f;
    x = hz * fm_exp2f(-mf_log2hz(v));
    x2 = x * x;
    k = mf_k(r);
    g2 = (md == MFM_HP ? x2 * x2 : 1.0f) * k * 0.70710678f / ((1.0f - x2) * (1.0f - x2) + k * k * x2);
    return 3.0103f * fm_log2f(g2 + 1e-12f);
}
/* tan(x) on [0, 1.43] (the cutoffs up to 20 kHz): Pade's [5/4], within 0.01 % up to 8 kHz, 0.1 % at 20 kHz (the
 * low-pass's open end); one division (fm_tanf's two sines and a division, at each plan of a moving filter) */
static inline float mf_tan(float x)
{
    const float x2 = x * x;
    return x * (945.0f + x2 * (-105.0f + x2)) / (945.0f + x2 * (-420.0f + x2 * 15.0f));
}
/* the coefficients (Cytomic's SVF: a1..a3) and the output's mix of the input and the two states, from the cutoff, the
 * damping and the wet: low-pass v2, high-pass x - k v1 - v2; the wet's level made up for the resonance (sqrt(k /
 * sqrt 2): unity at none, -10 dB at the most, its peak then +7 dB) */
static void mf_coefs(mfc_t *c, const mfilt_t *f, int mode)
{
    const float g = mf_tan(FM_PI * (1.0f / SR) * fm_exp2f(f->lc)), wc = f->w * fm_sqrtf(f->kc * 0.70710678f);
    c->a1 = 1.0f / (1.0f + g * (g + f->kc));
    c->a2 = g * c->a1;
    c->a3 = g * c->a2;
    if (mode == MFM_HP) {
        c->cx = 1.0f - f->w + wc;
        c->c1 = -wc * f->kc;
        c->c2 = -wc;
    } else {
        c->cx = 1.0f - f->w;
        c->c1 = 0.0f;
        c->c2 = wc;
    }
}
/* a filter's plan over the next n frames (a block: master_filters_block; or a stretch the plan did not cover): its
 * cutoff and damping glide as the master's levels do (~10 ms), its wet in 10 ms straight, the coefficients from where
 * they are to there, a step a frame (mf_pair). Another mode (or off) while it sounds: it fades out first, then the new
 * one fades in from its open end, its states at rest */
static void mf_plan(mfilt_t *f, uint8_t *mode, int v, int r, float *sc, uint32_t n)
{
    const int want = mf_mode(v);
    float lt = mf_log2hz(v), kt = mf_k(r), wt = 1.0f;
    const float a = fm_minf((float)n * 0.0022651f, 1.0f), wa = (float)n * (1.0f / 441.0f);
    if (want != *mode && f->w == 0.0f) {         /* (faded out, or never in: the one wanted, from its open end) */
        *mode = (uint8_t)want;
        f->ic[0] = f->ic[1] = f->ic[2] = f->ic[3] = 0.0f;
        if (sc)
            sc[0] = sc[1] = sc[2] = sc[3] = 0.0f;
        f->lc = want == MFM_HP ? MFM_HP_BOT : MF_LP_TOP;
        f->kc = kt;
        f->c.a1 = 0.0f;
    }
    f->left = (uint16_t)n;
    f->mv = 0;
    if (*mode == MFM_OFF)
        return;
    if (want != *mode) {                         /* (fading out where it is) */
        lt = f->lc;
        kt = f->kc;
        wt = 0.0f;
    }
    if (f->c.a1 == 0.0f)                         /* (fresh: from here) */
        mf_coefs(&f->c, f, *mode);
    if (f->lc != lt || f->kc != kt || f->w != wt) {
        const float dl = lt - f->lc, dk = kt - f->kc, inv = 1.0f / (float)n;
        mfc_t e;
        f->lc = fm_fabsf(dl) < 0.002f ? lt : f->lc + dl * a;
        f->kc = fm_fabsf(dk) < 0.0005f ? kt : f->kc + dk * a;
        f->w = f->w < wt ? fm_minf(f->w + wa, wt) : fm_maxf(f->w - wa, wt);
        mf_coefs(&e, f, *mode);
        f->dc = (mfc_t){(e.a1 - f->c.a1) * inv, (e.a2 - f->c.a2) * inv, (e.a3 - f->c.a3) * inv,
                        (e.cx - f->c.cx) * inv, (e.c1 - f->c.c1) * inv, (e.c2 - f->c.c2) * inv};
        f->mv = 1;
    }
}
/* one filter's coefficients over n frames on two signals in place (the pair, or a group's two sends, mono each: their
 * states s[4]): moving, they step every 16 frames (each piece at its middle's values; 0.36 ms), every 4 while the
 * output's mix moves too (the resonance's make-up, a fade: in 16-frame steps a resonance turned clicked, slew_test
 * +4.6 dB; in 4, -0.4, as a ramp a frame), else the one set. lp: a low-pass's (c1 0: the band-pass state not in the
 * output; a register fewer, the loop's coefficients stay in them) */
static inline __attribute__((always_inline)) void mf_pair_k(const mfilt_t *f, float *X, float *Y, float *s,
                                                             uint32_t n, const int lp)
{
    float l1 = s[0], l2 = s[1], r1 = s[2], r2 = s[3];
    const uint32_t pc = f->dc.cx != 0.0f || f->dc.c1 != 0.0f || f->dc.c2 != 0.0f ? 4u : 16u;
    uint32_t i = 0;
    while (i < n) {
        const uint32_t e = f->mv && n - i > pc ? i + pc : n;
        const float t = f->mv ? (float)i + 0.5f * (float)(e - i) : 0.0f;
        const float a1 = f->c.a1 + f->dc.a1 * t, a2 = f->c.a2 + f->dc.a2 * t, a3 = f->c.a3 + f->dc.a3 * t;
        const float cx = f->c.cx + f->dc.cx * t, c1 = f->c.c1 + f->dc.c1 * t, c2 = f->c.c2 + f->dc.c2 * t;
        for (; i < e; i++) {
            const float xl = X[i], xr = Y[i];
            const float v3 = xl - l2, w3 = xr - r2;
            const float v1 = a1 * l1 + a2 * v3, w1 = a1 * r1 + a2 * w3;
            const float v2 = l2 + a2 * l1 + a3 * v3, w2 = r2 + a2 * r1 + a3 * w3;
            l1 = 2.0f * v1 - l1;
            l2 = 2.0f * v2 - l2;
            r1 = 2.0f * w1 - r1;
            r2 = 2.0f * w2 - r2;
            X[i] = lp ? cx * xl + c2 * v2 : cx * xl + c1 * v1 + c2 * v2;
            Y[i] = lp ? cx * xr + c2 * w2 : cx * xr + c1 * w1 + c2 * w2;
        }
    }
    s[0] = fm_flush(l1);
    s[1] = fm_flush(l2);
    s[2] = fm_flush(r1);
    s[3] = fm_flush(r2);
}
static void mf_pair(const mfilt_t *f, float *X, float *Y, float *s, uint32_t n)
{
    if (f->c.c1 == 0.0f && (!f->mv || f->dc.c1 == 0.0f))
        mf_pair_k(f, X, Y, s, n, 1);
    else
        mf_pair_k(f, X, Y, s, n, 0);
}
/* two signals silent over n frames and their states at rest (a group's sends: nothing to filter) */
static int mf_quiet(const float *a, const float *b, const float *s, uint32_t n)
{
    if (s[0] != 0.0f || s[1] != 0.0f || s[2] != 0.0f || s[3] != 0.0f)
        return 0;
    for (uint32_t i = 0; i < n; i++)
        if (a[i] != 0.0f || b[i] != 0.0f)
            return 0;
    return 1;
}
/* one filter over a stretch (in place, both sides; L may be R; S1, S2 the sends, mono, sc their states: 0 none): v its
 * knob, r its resonance (MS_*). Runs from the flash (only while it is on or fading), on the block's plan (else one of
 * its own: a filter turned on within a block, a stretch past the plan); the sends on the pair's coefficients */
static void mf_run(mfilt_t *f, uint8_t *mode, int v, int r, float *L, float *R, float *S1, float *S2, float *sc,
                   uint32_t n)
{
    if (*mode == MFM_OFF || f->left < n)
        mf_plan(f, mode, v, r, sc, n);
    if (*mode == MFM_OFF)
        return;
    if (S1 && !mf_quiet(S1, S2, sc, n))
        mf_pair(f, S1, S2, sc, n);
    mf_pair(f, L, R, f->ic, n);
    f->left = (uint16_t)(f->left - n);
    if (f->mv) {
        const float k = (float)n;
        f->c.a1 += f->dc.a1 * k;
        f->c.a2 += f->dc.a2 * k;
        f->c.a3 += f->dc.a3 * k;
        f->c.cx += f->dc.cx * k;
        f->c.c1 += f->dc.c1 * k;
        f->c.c2 += f->dc.c2 * k;
    }
}
/* filter k (MF_*) wanted on (its knob off the centre) or still running (fading out) */
static inline int mf_on(const master_t *m, int k)
{
    return m->mfm[k] != MFM_OFF || (unsigned)(m->pot[MF_KNOB[k]] - (MS_FILT_OFF - 2)) > 4u;
}
int master_group_on(const master_t *m, int k) { return k >= 0 && k < MF_MIX && mf_on(m, k); }
void master_filters_block(master_t *m, uint32_t n)
{
    for (int k = 0; k < NMF; k++)
        if (mf_on(m, k))
            mf_plan(&m->mf[k], &m->mfm[k], m->pot[MF_KNOB[k]], m->pot[MS_FRES], k < MF_MIX ? m->sc[k] : 0, n);
}
void master_group_filter(master_t *m, int k, float *l, float *r, float *s1, float *s2, uint32_t n)
{
    if (master_group_on(m, k))
        mf_run(&m->mf[k], &m->mfm[k], m->pot[MF_KNOB[k]], m->pot[MS_FRES], l, r, s1, s2, s1 ? m->sc[k] : 0, n);
}
/* the profiler's detail (fx.h MP_*): engine.c's clock and its totals; until it sets them (the host's tests), a clock
 * that stands still and totals of its own (the master's RAM code reads it without a test) */
static uint32_t mp_still(void) { return 0u; }
static volatile uint32_t mp_none[MP_N];
uint32_t (*master_clock)(void) = mp_still;
volatile uint32_t *master_prof = mp_none;
/* the mix's filter over a stretch when it is on (from the flash: master_tail_f calls it through dsp_far, its RAM code
 * kept small) */
static void mf_stage(master_t *m, float *L, float *R, uint32_t n)
{
    if (mf_on(m, MF_MIX)) {
        const uint32_t t = master_clock();
        mf_run(&m->mf[MF_MIX], &m->mfm[MF_MIX], m->pot[MS_MFILT], m->pot[MS_FRES], L, R, 0, 0, 0, n);
        master_prof[MP_MFILT] += master_clock() - t;
    }
}
#define MF_STAGE(m, L, R, n) ((__typeof__(&mf_stage))dsp_far((void *)&mf_stage))(m, L, R, n)

/* the compressor, the level, CLIP and the limiter (master_process's last loop), over mel in place into out; the
 * compressor's largest reduction. filt: with the mix's filter between the level and CLIP (the loop twice: pass 1 up
 * to the filter, pass 2 from it, the compressor and the level then at rest, x 1.0: exact); without, the one loop. One
 * copy, in RAM (master_process's) */
static inline float master_tail(master_t *m, float *mel_l, float *mel_r, float *out_l, float *out_r, uint32_t n,
                                int filt)
{
    uint32_t i;
    const float glev = m->glev, a_det = m->a_det, a_att = m->a_att, a_rel = m->a_rel, slope = m->slope;
    const float makeup = m->makeup, cgt = m->cg != 0.0f ? m->cg : 1.0f;   /* (CLIP off: down to unity, then skipped) */
    float cgc = m->cg_c != 0.0f ? m->cg_c : 1.0f;
    const int clip_on = m->cg != 0.0f || cgc != 1.0f;
    float ms = m->ms, want = m->want, gr = m->gr;
    float g_lin = m->g_lin, g_step = m->g_step;
    int po_run = m->po_run, po_run1 = po_run;    /* (po_run1: the first pass's, kept while the second runs without the stage) */
    const float po_f = m->po_f, po_att = m->po_att, po_rel = m->po_rel;
    float i1l = m->ps_i1[0], i1r = m->ps_i1[1], i2l = m->ps_i2[0], i2r = m->ps_i2[1];
    float lo1 = m->pn_i[0], lo2 = m->pn_i[1], hi1 = m->pn_i[2], hi2 = m->pn_i[3];
    float pe_b = m->pe[0], pe_l = m->pe[1], pe_h = m->pe[2], pe_f = m->pe[3];
    float po_db = m->po_db, po_g = m->po_g, po_step = m->po_step;
    int po_cr = m->po_cr;
    float lf = m->lf, ld = m->ld, hold_cur = m->hold_cur, hold_prev = m->hold_prev;
    float *la = m->la, *la_r = m->la_r;
    uint16_t *gring = m->gring;
    int32_t la_pos = m->la_pos, hold_n = m->hold_n, gsum = m->gsum;
    int cr = m->cr, quiet = m->quiet;
    int rest = hold_cur == 1.0f && hold_prev == 1.0f && gsum == (MST_LW << 15);   /* (the limiter's window holds no reduction) */
    float glv = glev, lev = m->lev_c, lev1 = lev, grmax = 0.0f, cpk = 0.0f;
    int comp_go = m->comp_on, pass = filt;
    const int sc_hpf = m->bus_active != 0;
    float scx0 = m->comp_sc_x[0], scx1 = m->comp_sc_x[1], scy0 = m->comp_sc_y[0], scy1 = m->comp_sc_y[1];
    float ce = m->ce, pa_b = m->pa[0], pa_l = m->pa[1], pa_h = m->pa[2], pa_f = m->pa[3];
    for (;;) {                                   /* (pass 2: the compressor and the level at rest, x 1.0: exact) */
        for (i = 0; i < n; i++) {
            float s = mel_l[i], sr = mel_r[i];
            lev = glide1(lev, glv);
            if (comp_go && STAGE(3)) {
                /* the level: mean square over ~8 ms of both sides, x2 so a sine reads its peak, summed a block at a
                 * time and taken once each (the gain is computed there); when a boutique Master Bus flavor is active,
                 * a 100 Hz sidechain HPF so deep 808 kicks don't choke the highs */
                float dl = s, dr = sr;
                if (sc_hpf) {
                    scy0 = 0.9858f * (scy0 + s - scx0);
                    scx0 = s;
                    scy1 = 0.9858f * (scy1 + sr - scx1);
                    scx1 = sr;
                    dl = scy0;
                    dr = scy1;
                }
                ce += dl * dl + dr * dr;
                if (cr == 0) {
                    float lv;
                    ms = fm_flush(a_det * ms + (1.0f - a_det) * (0.5f * (1.0f / (float)MST_CR)) * ce);
                    ce = 0.0f;
                    lv = 2.0f * ms;
                    want = (lv > 1e-12f && slope > 0.0f) ? gr_of(m, 3.0103f * fm_log2f(lv)) : 0.0f;
                    gr = want > gr ? a_att * gr + (1.0f - a_att) * want : a_rel * gr + (1.0f - a_rel) * want;
                    if (gr > grmax)
                        grmax = gr;
                    g_step = (makeup * fm_db2lin(-gr) - g_lin) * (1.0f / MST_CR);
                    cr = MST_CR;
                }
                cr--;
                g_lin += g_step;
                s *= g_lin;
                sr *= g_lin;
            }
            if (po_run && STAGE(3)) {
                const float bl = ps_bp(s, &i1l, &i2l, PS_B0, PS_A1, PS_A2), br = ps_bp(sr, &i1r, &i2r, PS_B0, PS_A1, PS_A2);
                const float mid = 0.5f * (s + sr), bm = 0.5f * (bl + br);
                const float nl = ps_bp(mid, &lo1, &lo2, PS_LB0, PS_LA1, PS_LA2);
                const float nh = ps_bp(mid, &hi1, &hi2, PS_HB0, PS_HA1, PS_HA2);
                pa_b += bm * bm;
                pa_l += nl * nl;
                pa_h += nh * nh;
                pa_f += 0.5f * (s * s + sr * sr);
                if (po_cr == 0) {
                    float over = 0.0f, pwant;
                    pe_b += (pa_b * (1.0f / (float)MST_CR) - pe_b) * PS_EA;
                    pe_l += (pa_l * (1.0f / (float)MST_CR) - pe_l) * PS_EA;
                    pe_h += (pa_h * (1.0f / (float)MST_CR) - pe_h) * PS_EA;
                    pe_f += (pa_f * (1.0f / (float)MST_CR) - pe_f) * PS_EA;
                    pa_b = pa_l = pa_h = pa_f = 0.0f;
                    if (!(pe_b + pe_l + pe_h + pe_f < 1e12f))     /* (a sample far off the bus's scale squares to inf, then NaN: start again) */
                        pe_b = pe_l = pe_h = pe_f = 0.0f;
                    if (pe_f > PS_FLOOR && pe_b > PS_SHARE * pe_f)
                        over = 3.0103f * fm_log2f((pe_b + 1e-12f) / (fm_maxf(pe_l, pe_h) + 1e-12f)) - PS_T;
                    pwant = fm_minf(fm_maxf(over * po_f, 0.0f), PS_CAP);
                    po_db = fm_flush(pwant > po_db ? po_att * po_db + (1.0f - po_att) * pwant
                                                   : po_rel * po_db + (1.0f - po_rel) * pwant);
                    po_run = m->po_on || po_db > PS_IDLE_DB;
                    po_step = (fm_db2lin(-po_db) - po_g) * (1.0f / MST_CR);
                    po_cr = MST_CR;
                    i1l = fm_flush(i1l);
                    i1r = fm_flush(i1r);
                    i2l = fm_flush(i2l);
                    i2r = fm_flush(i2r);
                    lo1 = fm_flush(lo1);
                    lo2 = fm_flush(lo2);
                    hi1 = fm_flush(hi1);
                    hi2 = fm_flush(hi2);
                    pe_b = fm_flush(pe_b);
                    pe_l = fm_flush(pe_l);
                    pe_h = fm_flush(pe_h);
                    pe_f = fm_flush(pe_f);
                }
                po_cr--;
                po_g += po_step;
                s += bl * (po_g - 1.0f);
                sr += br * (po_g - 1.0f);
            }
            s *= lev;
            sr *= lev;
            if (pass == 1) {                      /* (the first of two: the mix's filter between) */
                mel_l[i] = s;
                mel_r[i] = sr;
                continue;
            }
            if (clip_on && STAGE(4)) {            /* CLIP: the drive into the knee, before the limiter */
                cgc = glide1(cgc, cgt);
                s = clip_knee(s * cgc);
                sr = clip_knee(sr * cgc);
            }
            {   /* the limiter. A peak is read MST_LA samples before its audio leaves the line (the detector's window
                 * adds 4 of them): the requirement of each sample (ceiling over its true peak) is held for its
                 * bucket and the next, the gain follows it (down at once, up at the program's release), and the gain
                 * the audio gets is that followed gain averaged over MST_LW samples: a ramp that is whole before the
                 * peak's samples (the line's last 8) come out, and holds till they have. Nothing here ever raises a
                 * gain above the held requirement, so the box average cannot pass it. */
                float a = fm_maxf(fm_fabsf(s), fm_fabsf(sr)), d, dr, g;
                cpk = fm_maxf(cpk, a);            /* (CLIP's meter: the block's peak out of its knee) */
                quiet = a > MST_LQ ? 0 : quiet < 8 ? quiet + 1 : 8;
                if (rest && quiet == 8) {         /* (the limiter at rest and nothing to read: every step below would leave
                                                   * it as it is but for the hold's count, the program's memory and the ring) */
                    if (++hold_n >= MST_LB)
                        hold_n = 0;
                    ld -= ld * MST_LD_DN;
                    gring[la_pos] = 32768u;
                    g = 1.0f;
                } else {
                    float req = 1.0f, h;
                    int32_t fq;
                    if (quiet < 8)                /* (eight quiet samples in a row: no point between them reads over) */
                        req = mst_req(la, la_r, la_pos, s, sr);
                    hold_cur = fm_minf(hold_cur, req);
                    h = fm_minf(hold_cur, hold_prev);
                    if (++hold_n >= MST_LB) {
                        hold_prev = hold_cur;
                        hold_cur = 1.0f;
                        hold_n = 0;
                    }
                    if (h < lf) {
                        lf = h;
                    } else {
                        lf += (h - lf) * (MST_RF + (MST_RS - MST_RF) * ld) + 1.5e-6f;   /* (the last: it arrives) */
                        if (lf > h)
                            lf = h;
                    }
                    ld = lf < 0.97f ? ld + (1.0f - ld) * MST_LD_UP : ld - ld * MST_LD_DN;
                    fq = (int32_t)(lf * 32768.0f);                /* (rounded down: never above the followed gain) */
                    gsum += fq - (int32_t)gring[(la_pos - MST_LW) & (MST_LA - 1)];
                    gring[la_pos] = (uint16_t)fq;
                    g = gsum == (MST_LW << 15) ? 1.0f : (float)gsum * (1.0f / (float)(MST_LW << 15));
                    rest = hold_cur == 1.0f && hold_prev == 1.0f && gsum == (MST_LW << 15);
                }
                d = la[la_pos];
                dr = la_r[la_pos];
                la[la_pos] = s;
                la_r[la_pos] = sr;
                la_pos = (la_pos + 1) & (MST_LA - 1);
                {   /* (one test for both sides: the knee is for the rare sample past it, the rest pass untouched) */
                    const float ol = d * g, orr = dr * g;
                    if (fm_maxf(fm_fabsf(ol), fm_fabsf(orr)) > 0.89f) {
                        out_l[i] = soft_ceiling(ol);
                        out_r[i] = soft_ceiling(orr);
                    } else {
                        out_l[i] = ol;
                        out_r[i] = orr;
                    }
                }
#ifdef PLAT_HOST
                if (!STAGE(4)) {                  /* (a tap before the limiter: the bus as it comes, unlimited) */
                    out_l[i] = d;
                    out_r[i] = dr;
                }
#endif
            }
        }
        if (pass != 1)
            break;
        MF_STAGE(m, mel_l, mel_r, n);             /* the mix's filter: after the compressor and the pump, before CLIP
                                                   * and the limiter (it times itself: MP_MFILT) */
        pass = 2;
        lev1 = lev;
        lev = glv = 1.0f;
        comp_go = 0;
        po_run1 = po_run;
        po_run = 0;
    }
    m->lev_c = pass == 2 ? lev1 : lev;
    m->comp_sc_x[0] = scx0;
    m->comp_sc_x[1] = scx1;
    m->comp_sc_y[0] = fm_flush(scy0);
    m->comp_sc_y[1] = fm_flush(scy1);
    m->ce = ce;
    m->pa[0] = pa_b;
    m->pa[1] = pa_l;
    m->pa[2] = pa_h;
    m->pa[3] = pa_f;
    m->ms = ms;
    m->want = want;
    m->gr = gr;
    m->g_lin = g_lin;
    m->g_step = g_step;
    m->ps_i1[0] = i1l;
    m->ps_i1[1] = i1r;
    m->ps_i2[0] = i2l;
    m->ps_i2[1] = i2r;
    m->pn_i[0] = lo1;
    m->pn_i[1] = lo2;
    m->pn_i[2] = hi1;
    m->pn_i[3] = hi2;
    m->pe[0] = pe_b;
    m->pe[1] = pe_l;
    m->pe[2] = pe_h;
    m->pe[3] = pe_f;
    m->po_db = po_db;
    m->po_g = po_g;
    m->po_step = po_step;
    m->po_run = (uint8_t)(pass == 2 ? po_run1 : po_run);
    m->po_cr = (uint8_t)po_cr;
    m->lf = lf;
    m->ld = fm_flush(ld);
    m->hold_cur = hold_cur;
    m->hold_prev = hold_prev;
    m->hold_n = hold_n;
    m->gsum = gsum;
    m->la_pos = la_pos;
    m->quiet = (uint8_t)quiet;
    m->cr = (uint8_t)cr;
    m->clip_pk = cpk;
    m->cg_c = cgc;
    return grmax;
}

void master_process(master_t *m, float *perc_l, float *perc_r, float *mel_l, float *mel_r, float *out_l,
                    float *out_r, uint32_t n)
{
    uint32_t i;
    float gp = m->gp_c, gm = m->gm_c, grmax, pmax = 0.0f;
    const int eq_on = m->eq_on;
    uint32_t tk[MP_TAIL + 2], f0;                /* (the profiler's detail: the clock between the parts) */
    tk[0] = master_clock();
    /* the groups into the bus, then the EQ a band at a time, in place in mel. (Every state is a local in its loop: a
     * load from RAM costs this core more than a multiply.) */
    {   /* (with the PUMP, X0X's, on the groups as they meet: a kit's hit ducks the melodic group alone, so the kick
         * that keys it is never ducked; a melodic track's note or the click, both) */
        const float tgp = m->gp, tgm = m->gm, a_up = m->a_up, a_down = m->a_down;
        float pump = m->pump, pump_tgt = m->pump_tgt, pg = m->pg, pg_step = m->pg_step;
        int pcr = m->pcr;
        const int mel_only = m->duck_mel;
        if (gp == tgp && gm == tgm && pump == 0.0f && pump_tgt == 0.0f && pg == 1.0f && pg_step == 0.0f) {
            if (gp == 1.0f && gm == 1.0f) {
                for (i = 0; i < n; i++) {
                    mel_l[i] += perc_l[i];
                    mel_r[i] += perc_r[i];
                }
            } else {
                for (i = 0; i < n; i++) {
                    mel_l[i] = perc_l[i] * gp + mel_l[i] * gm;
                    mel_r[i] = perc_r[i] * gp + mel_r[i] * gm;
                }
            }
            pcr = (pcr - (int)n) & (MST_CR - 1);
        } else {
            for (i = 0; i < n; i++) {
                float pp, ml = mel_l[i], mr = mel_r[i];   /* (both read first: a caller may pass one buffer for both) */
                gp = glide1(gp, tgp);
                gm = glide1(gm, tgm);
                if (pcr == 0) {
                    if (pump_tgt > pump) {            /* rise to the hit's depth ... */
                        pump = a_up * pump + (1.0f - a_up) * pump_tgt;
                        if (pump_tgt - pump < 0.05f)
                            pump_tgt = 0.0f;          /* ... then let go: the release swells back */
                    } else {
                        pump = fm_flush(a_down * pump);
                    }
                    if (pump > pmax)
                        pmax = pump;
                    pg_step = (fm_db2lin(-pump) - pg) * (1.0f / MST_CR);
                    pcr = MST_CR;
                }
                pcr--;
                pg += pg_step;
                pp = mel_only ? gp : gp * pg;
                mel_l[i] = perc_l[i] * pp + ml * gm * pg;
                mel_r[i] = perc_r[i] * pp + mr * gm * pg;
            }
        }
        m->pump = pump;
        m->pump_tgt = pump_tgt;
        m->pg = pg;
        m->pg_step = pg_step;
        m->pcr = (uint8_t)pcr;
    }
    tk[1 + MP_GROUPS] = master_clock();
    if (eq_on && STAGE(1)) {
        int b;
        for (b = 0; b < 3; b++)
            if (eq_on >> b & 1) {
                biq_block(&m->eq[b], &m->eqs[0][b], mel_l, n);
                biq_block(&m->eq[b], &m->eqs[1][b], mel_r, n);
            }
    }
    tk[1 + MP_EQ] = master_clock();
    if (m->sl.ef != EF_OFF && STAGE(2))          /* the slot (dsp/efx.c, from the flash) */
        ((__typeof__(&efx_slot_run))dsp_far((void *)&efx_slot_run))(&m->sl, 1, m->bpm, 0, m->mrun, mel_l, mel_r, n);
    for (i = 0; !m->sl.live && i < n; i++)       /* (off while the sound plays: an effect set starts from dry) */
        m->sl.live = mel_l[i] != 0.0f || mel_r[i] != 0.0f;
    if (m->bus_active && STAGE(2)) {
        /* Skip Boutique Bus completely on silent idle blocks when states are already at rest */
        int bus_sig = m->bus_side_lp != 0.0f || m->bus_side_lp2 != 0.0f || m->bus_sub_dcy != 0.0f ||
                      m->bus_dcy[0] != 0.0f || m->bus_dcy[1] != 0.0f || m->bus_efast != 0.0f || m->bus_eslow != 0.0f ||
                      m->bus_xcur != 0.0f || m->bus_xstep != 0.0f || m->bus_dust_env > 1e-4f;
        for (i = 0; !bus_sig && i < n; i++)
            bus_sig = mel_l[i] != 0.0f || mel_r[i] != 0.0f;
        if (bus_sig) {
            /* Boutique Master Bus stage: mid/side first (the tone bands are linear and the same on both sides, so on the
             * mid and the side they are the same sound, but the side takes the air band alone: its bass goes mono below
             * anyway) -> tone bands -> mono-sub + M/S width + sub exciter + transient smack + asymmetric
             * transformer/tape saturation (DC-blocked, level-matched for honest A/B) */
            for (i = 0; i < n; i++) {
                const float l = mel_l[i], r = mel_r[i];
                mel_l[i] = 0.5f * (l + r);
                mel_r[i] = 0.5f * (l - r);
            }
            for (int b = 0; b < 4; b++) {
                const biq_t *q = &m->beq[b];
                if (q->b0 == 1.0f && q->b1 == 0.0f && q->b2 == 0.0f && q->a1 == 0.0f && q->a2 == 0.0f)
                    continue;
                if (m->bus_o1 >> b & 1) {
                    tdf1_block(q, &m->beqs[0][b], mel_l, n);
                    if (b == 3)
                        tdf1_block(q, &m->beqs[1][b], mel_r, n);
                } else {
                    tdf2_block(q, &m->beqs[0][b], mel_l, n);
                    if (b == 2)
                        tdf2_block(q, &m->beqs[1][b], mel_r, n);
                }
            }
            const float km = m->bus_kmono, wd = m->bus_width, ed = m->bus_ex_drv, em = m->bus_ex_mix, sn = m->bus_snap;
            const float spre = m->bus_spre, spost = m->bus_spost, k2 = m->bus_k2, k3 = m->bus_k3;
            /* the exciter and the smack read the signal once a group of 4 samples (11 kHz: their bands are far under it)
             * and ramp from one reading to the next, a quarter of the work for the same shape; the four are the
             * one-pole 0.01625 (~115 Hz crossover), the DC blocker 0.994 and the envelopes 0.0150 (1.5 ms) and
             * 0.00087 (26 ms), each taken four steps at once */
            const float ksub4 = 0.0635f, dcx4 = 0.9762f, af4 = 0.05866f, as4 = 0.003475f;
            const int do_ex = em > 0.0f, do_sn = sn > 0.0f;
            float slp = m->bus_side_lp, slp2 = m->bus_side_lp2, sublp = m->bus_sub_lp, sdx = m->bus_sub_dcx, sdy = m->bus_sub_dcy;
            float ef = m->bus_efast, es = m->bus_eslow;
            float xacc = m->bus_xacc, xcur = m->bus_xcur, xstep = m->bus_xstep;
            float pacc = m->bus_pacc, tg = m->bus_tg, tstep = m->bus_tstep;
            int bq = m->bus_q;
            float dcx0 = m->bus_dcx[0], dcx1 = m->bus_dcx[1], dcy0 = m->bus_dcy[0], dcy1 = m->bus_dcy[1];
            const float dlvl = m->bus_dust_lvl;
            const uint32_t dprob = m->bus_dust_prob;
            const int do_dust = dlvl > 0.0f;
            uint32_t drng = m->bus_rng;
            float denv = m->bus_dust_env, dlp = m->bus_dust_lp, dhp = m->bus_dust_hp, dpx = m->bus_dust_px;
            for (i = 0; i < n; i++) {
                float mid = mel_l[i], side = mel_r[i], l, r;
                /* 1. 2-stage (12 dB/oct) Mono-Sub + Mid/Side stereo spread */
                slp += km * (side - slp);
                float sh1 = side - slp;
                slp2 += km * (sh1 - slp2);
                float side_w = (sh1 - slp2) * wd;
                /* 2. Sub-bass harmonic exciter (skipped when disabled): the group's input summed here, the harmonics
                 * computed at the group's end */
                if (do_ex) {
                    xacc += mid;
                    xcur += xstep;
                    mid += xcur;
                }
                l = mid + side_w;
                r = mid - side_w;
                /* 3. Fast/slow attack transient enhancer (skipped when disabled): the same, a gain ramped a sample at a time */
                if (do_sn) {
                    pacc += fm_fabsf(l) + fm_fabsf(r);
                    tg += tstep;
                    l *= tg;
                    r *= tg;
                } else if (do_dust) {
                    pacc += fm_fabsf(l) + fm_fabsf(r);
                }
                if (++bq == 4) {
                    bq = 0;
                    if (do_ex) {
                        float raw_ex;
                        sublp = fm_flush(sublp + ksub4 * (xacc * 0.25f - sublp));
                        raw_ex = sat3(sublp * ed) - sublp;
                        sdy = fm_flush(dcx4 * (sdy + raw_ex - sdx));
                        sdx = raw_ex;
                        xcur = fm_flush(xcur);
                        xstep = (sdy * em - xcur) * 0.25f;
                        xacc = 0.0f;
                    }
                    if (do_sn) {
                        const float pk = pacc * 0.125f;
                        ef = fm_flush(ef + af4 * (pk - ef));
                        es = fm_flush(es + as4 * (pk - es));
                        tstep = ((ef > es ? 1.0f + sn * fm_minf((ef - es) * 4.0f, 1.0f) : 1.0f) - tg) * 0.25f;
                        if (do_dust) {
                            const float tgt = pk > 0.0008f ? 1.0f : 0.0f;
                            denv = fm_flush(denv + (tgt > denv ? 0.012f : 0.00055f) * (tgt - denv));
                            if (denv < 1e-4f) denv = 0.0f;
                        }
                        pacc = 0.0f;
                    } else if (do_dust) {
                        const float pk = pacc * 0.125f;
                        const float tgt = pk > 0.0008f ? 1.0f : 0.0f;
                        denv = fm_flush(denv + (tgt > denv ? 0.012f : 0.00055f) * (tgt - denv));
                        if (denv < 1e-4f) denv = 0.0f;
                        pacc = 0.0f;
                    }
                }
                /* 4. Asymmetric analog transformer / tape saturation + DC blocker */
                float ul = fm_clampf(l * spre, -1.6f, 1.6f), ur = fm_clampf(r * spre, -1.6f, 1.6f);
                const float ul2 = ul * ul, ur2 = ur * ur;
                float yl = sat3(ul + ul2 * (k2 - k3 * ul));
                float yr = sat3(ur + ur2 * (k2 - k3 * ur));
                dcy0 = 0.996f * (dcy0 + yl - dcx0);
                dcx0 = yl;
                dcy1 = 0.996f * (dcy1 + yr - dcx1);
                dcx1 = yr;
                yl = dcy0 * spost;
                yr = dcy1 * spost;
                /* 5. Signal-gated light vinyl dust specks & warm wax surface floor (skipped when dust == 0 or silent) */
                if (do_dust && denv > 0.0f) {
                    drng ^= drng << 13;
                    drng ^= drng >> 17;
                    drng ^= drng << 5;
                    const float wn = (float)((int32_t)(drng >> 16) - 32768) * (1.0f / 32768.0f);
                    dlp = fm_flush(dlp + 0.18f * (wn - dlp));      /* warm subtle analog vinyl surface whisper */
                    float imp = 0.0f;
                    if ((drng & 0xFFFFu) < dprob) {
                        /* Light dusty micro-speck impulse with randomized soft amplitude */
                        const float amp = 0.35f + 0.65f * (float)((drng >> 24) & 255u) * (1.0f / 255.0f);
                        imp = ((drng >> 16) & 1u ? amp : -amp) * 5.2f;
                    }
                    /* Crisp yet smooth band-shaped dust tick (~3-7 kHz, never harsh digital click) */
                    dhp = fm_flush(0.72f * (dhp + imp - dpx));
                    dpx = imp;
                    const float g = dlvl * denv;
                    const float flr = dlp * (0.28f * g);
                    const float spk = dhp * g;
                    yl += flr + ((drng >> 17) & 1u ? spk : spk * 0.55f);
                    yr += flr + ((drng >> 17) & 1u ? spk * 0.55f : spk);
                }
                mel_l[i] = yl;
                mel_r[i] = yr;
            }
            m->bus_side_lp = fm_flush(slp);
            m->bus_side_lp2 = fm_flush(slp2);
            m->bus_sub_lp = sublp;
            m->bus_sub_dcx = sdx;
            m->bus_sub_dcy = sdy;
            m->bus_efast = ef;
            m->bus_eslow = es;
            m->bus_xacc = xacc;
            m->bus_xcur = xcur;
            m->bus_xstep = xstep;
            m->bus_pacc = pacc;
            m->bus_tg = tg;
            m->bus_tstep = tstep;
            m->bus_q = (uint8_t)bq;
            m->bus_dcx[0] = dcx0;
            m->bus_dcx[1] = dcx1;
            m->bus_dcy[0] = fm_flush(dcy0);
            m->bus_dcy[1] = fm_flush(dcy1);
            m->bus_rng = drng;
            m->bus_dust_env = denv;
            m->bus_dust_lp = dlp;
            m->bus_dust_hp = dhp;
            m->bus_dust_px = dpx;
        }
    }
    tk[1 + MP_SLOT] = master_clock();
    f0 = master_prof[MP_MFILT];
    grmax = master_tail(m, mel_l, mel_r, out_l, out_r, n,      /* (the mix's filter on: two passes; its knob read
                                                                * here, not through MF_KNOB, a table in the flash) */
                        m->mfm[MF_MIX] != MFM_OFF || (unsigned)(m->pot[MS_MFILT] - (MS_FILT_OFF - 2)) > 4u);
    tk[1 + MP_TAIL] = master_clock();
    tk[1 + MP_TAIL] -= master_prof[MP_MFILT] - f0;   /* (the tail less the mix's filter inside it: MP_MFILT's) */
    for (i = 0; i <= MP_TAIL; i++)
        master_prof[i] += tk[i + 1] - tk[i];
    m->gp_c = gp;
    m->gm_c = gm;
    m->gr_view = grmax > m->gr_view ? grmax : m->gr_view * 0.93f;
    m->pump_view = pmax > m->pump_view ? pmax : m->pump_view * 0.93f;
}
