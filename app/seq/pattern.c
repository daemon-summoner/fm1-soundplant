/* SPDX-License-Identifier: MPL-2.0 */
/* SoundPlant pattern store: the plain-data helpers of pattern.h (main loop side; the sequencer only reads). */
#include "pattern.h"

/* the value a component starts with (the notebook p. 139, 0-based): pulse 4, hold 4, multiply 2, velocity 64,
 * ramps 4 iterations, random 4, portamento 40 %, bend down-up, tonality 4 (fifth up), jump to 13, skips: a
 * cycle of 2 (mode 0: the step plays on the cycle's last pass) */
const uint8_t SC_DEFAULT[NSC] = {0, 3, 3, 1, 4, 3, 3, 3, 3, 0, 3, 3, SK_VAL(1, 0), SK_VAL(1, 0), SK_VAL(1, 0), 3};
const char *const GR_NAME[NGROOVE] = {"swing", "lilt", "weave", "stretch", "drunk", "jitter", "accent", "lazy",
                                      "push pull", "sway", "swell"};
const char *const GEN_MODE_N[NGEN_MODE] = {"off", "seed", "turing", "euclid", "contour"};
const char *const GEN_ROLE_N[NGEN_ROLE] = {"kick", "perc", "bass", "chords", "arp", "lead", "pad"};
const char *const GEN_PHRASE_N[NGEN_PHRASE] = {"AAAB", "ABAC", "call", "linear"};
const char *const GEN_CONTOUR_N[NGEN_CONTOUR] = {"rise", "fall", "arch", "pend", "stab", "call"};
const char *const GEN_TIMBRE_N[NGEN_TIMBRE] = {"off", "cutoff", "decay", "timbre", "shaper", "pan", "all"};
const char *const GEN_MOTION_N[NGEN_MOTION] = {"step", "smooth", "bar", "accent"};
const char *const GEN_PROG_N[NPROG] = {"manual", "pop", "minor", "dorian", "neosoul", "lydian", "acid", "ambient", "jazz"};
const char *const GEN_PRATE_N[4] = {"1 bar", "2 bars", "4 bars", "8 bars"};
const char *const GEN_STYLE_N[NGEN_STYLE] = {
    "any", "house", "dnb", "lofi", "trap",
    "synthwave", "idm", "atmo", "hyperpop", "chiptune"
};

const char *const CS_MODE_N[NCS_MODE] = {"off", "split mel", "split arp", "full chord"};
const char *const CBANK_N[NCBANK] = {
    "dark trap", "midwest emo", "neo-soul", "liquid dnb",
    "hyperpop", "metal phryg", "gospel lift", "anime jpop",
    "lofi jazz", "synthwave", "deep house", "cinematic",
    "dream pop", "rnb velvet", "acid modal", "pop punk"
};
const char *const CCOMPLEX_N[NCCOMPLEX] = {"triad", "7th", "9th", "open", "drop-2"};
const char *const CPERFORM_N[NCPERFORM] = {"block", "strum", "harp up", "harp dn", "piano", "house", "emo pluck", "trap roll"};
const char *const CNBR_N[NCNBR] = {"slash bass", "rhythm chop"};
const char *const CRHYTHM_N[NCRHYTHM] = {
    "1 / bar", "2 / bar", "push 16th", "3-3-2", "2+1+1 turn", "stab pulse", "emo pluck", "half swell"
};
const char *const CTYPE_N[NCTYPE] = {
    "bank", "dark minor", "anthem pop", "neo-soul", "midwest emo", "phrygian", "rave modal", "cinematic"
};
const char *const GLM_N[NGLM] = {"throws", "glitch lab"};
const char *const GLT_N[NGLT] = {"all", "drums", "melodic", "T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8"};
const char *const GL_TIME_N[NGL_TIME] = {
    "stut 1/8", "stut 1/16", "ratch 32", "buzz 64", "accel", "reverse", "stop",
    "trip 16T", "decel", "gate", "scatter", "loop 4"
};
const char *const GL_MOD_N[NGL_MOD] = {
    "pitch up", "pitch dn", "tape stop", "echo", "swell", "build", "jumble",
    "oct flip", "chop 25", "ring 200", "warble", "pan"
};

static void zero(void *p, uint32_t n);

void gen_trk_defaults(gen_trk_t *g, int trk, int mode)
{
    uint8_t prev_seed = g->seed;
    uint8_t prev_timbre = g->timbre, prev_tamt = g->tamt, prev_trate = g->trate, prev_acc = g->accent, prev_oct = g->oct;
    zero(g, sizeof *g);
    g->mode = (uint8_t)(mode < NGEN_MODE ? mode : GEN_OFF);
    g->seed = prev_seed ? prev_seed : (uint8_t)((trk * 17 + 13) & 127);
    g->timbre = prev_timbre < NGEN_TIMBRE ? prev_timbre : GT_OFF;
    g->tamt = prev_tamt ? prev_tamt : 64;
    g->trate = prev_trate < NGEN_MOTION ? prev_trate : GM_STEP;
    g->accent = prev_acc ? prev_acc : 56;
    g->oct = prev_oct <= 4 ? prev_oct : 2;
    switch (g->mode) {
    case GEN_SEED:
        g->p1 = (uint8_t)(trk == 0 ? GR_KICK : trk == 1 ? GR_BASS : trk == 2 ? GR_CHORD
                         : trk == 3 ? GR_ARP : trk == 4 ? GR_LEAD : trk == 5 ? GR_PAD : GR_PERC);
        g->p2 = 62;                   /* density % */
        g->p3 = GP_AAAB;
        g->p4 = 0;
        break;
    case GEN_TURING:
        g->p1 = 8;                    /* 8-step hypnotic loop */
        g->p2 = 64;                   /* locked by default */
        g->p3 = 2;                    /* 2 octaves */
        g->p4 = 75;                   /* 75% chord gravity */
        break;
    case GEN_EUCLID:
        g->p1 = (uint8_t)(trk == 0 ? 4 : trk == 1 ? 5 : 7);   /* hits */
        g->p2 = 16;                   /* steps */
        g->p3 = 0;                    /* rotate */
        g->p4 = 1;                    /* drift every 2 bars */
        break;
    case GEN_CONTOUR:
        g->p1 = GC_ARCH;
        g->p2 = 58;                   /* density % */
        g->p3 = 80;                   /* chord gravity */
        g->p4 = 40;                   /* syncopation */
        break;
    default:
        break;
    }
}

void gen_store_init(gen_store_t *g)
{
    zero(g, sizeof *g);
    for (int t = 0; t < NTRK; t++) {
        g->trk[t].seed = (uint8_t)((t * 17 + 13) & 127);
        g->trk[t].tamt = 64;
        g->trk[t].accent = 56;
        g->trk[t].oct = 2;
        gen_trk_defaults(&g->trk[t], t, GEN_OFF);
    }
    g->energy = 64;                   /* neutral */
    g->evolve = 64;                   /* normal */
    g->prog = HP_MANUAL;
    g->bloom = 0;
    g->prog_rate = 1;                 /* 2 bars */
    GEN_POCKET(*g) = 64;              /* balanced pocket/syncopation */
}

void chord_cfg_init(chord_cfg_t *c)
{
    zero(c, sizeof *c);
    c->on = CS_OFF;
    c->bank = CB_NEOSOUL;
    c->complex = CC_7TH;
    c->perform = CP_STRUM;
    c->vlead = 1;                     /* smooth voice-leading on by default */
    c->l_nbr = CN_SLASH;              /* left neighbor: slash bass walk */
    c->ch_trk = 3;                    /* Track 4 (chords) */
    c->mel_trk = 2;                   /* Track 3 (melody/arp) */
    c->brain_lock = 1;                /* live chord steers Conductor */
    c->gravity = 100;                 /* 100% chord-tone gravity on right hand */
    c->r_arp_spd = 1;                 /* 1/16 */
    c->r_arp_pat = 0;                 /* Up */
    c->latch = 0;
    c->oct = 2;                       /* C3 base */
    c->prog_rhythm = CR_332;          /* default modern 3-3-2 groove */
    c->prog_type = CT_BANK;           /* follow active 16-mood bank */
    c->prog_bars = 1;                 /* 4 bars */
    c->prog_spice = 56;               /* tasteful color + turnaround spice */
    c->prog_seed = 7;
}

void glitch_cfg_init(glitch_cfg_t *g)
{
    zero(g, sizeof *g);
    g->mode = GLM_THROW;
    g->target = GLT_ALL;
    g->intensity = 72;
    g->latch = 0;
    g->gate_pat = 0;
    g->stair_mode = 0;                /* scale steps */
    g->bus_flavor = 1;                /* MB_BOUTIQUE default on new projects */
    g->bus_ab = 1;                    /* B = active */
    g->bus_tone = 64;
    g->bus_drive = 56;
    g->bus_width = 68;
    g->bus_dust = 0;
    g->bus_custom = 1;
}

static void zero(void *p, uint32_t n)
{
    uint8_t *b = (uint8_t *)p;
    while (n--)
        *b++ = 0;
}

/* ----------------------------------------------------------------- pages --- */
const step_t STEP_NONE;
_Static_assert(sizeof(tpat_t) == TPAT_SET + NQUART && sizeof(page_t) == PAGE_STEPS * sizeof(step_t), "a pattern's settings, then its pages");
volatile uint8_t pat_no_room;
static step_t scratch;                /* pat_stw's step with no room: written, never read back */

uint8_t pat_held[NQUART];
static void pages_used(const patterns_t *P, uint32_t *used)   /* a bit a page some pattern (or the undo) names */
{
    used[0] = used[1] = used[2] = 0;
    for (int q = 0; q < NQUART; q++)
        if (pat_held[q] && pat_held[q] <= NPAGE)
            used[(pat_held[q] - 1) / 32] |= 1u << ((pat_held[q] - 1) % 32);
    for (int k = 0; k < NSEQT * NPATT; k++) {
        const tpat_t *tp = &P->pat[k / NPATT][k % NPATT];
        for (int q = 0; q < NQUART; q++) {
            unsigned g = tp->pg[q];
            if (g && g <= NPAGE)
                used[(g - 1) / 32] |= 1u << ((g - 1) % 32);
        }
    }
}
int pat_pages_free(const patterns_t *P)
{
    uint32_t used[3];
    int n = 0;
    pages_used(P, used);
    for (int g = 0; g < NPAGE; g++)
        n += !(used[g / 32] >> (g % 32) & 1u);
    return n;
}
static step_t *pat_page_new(patterns_t *P, tpat_t *tp, int i)
{
    uint32_t used[3], f = pat_lock();
    int q = (int)((unsigned)i / PAGE_STEPS % NQUART), g;
    step_t *st;
    if (tp->pg[q] && tp->pg[q] <= NPAGE) {   /* (taken meanwhile: the interrupt's recording) */
        st = &P->page[tp->pg[q] - 1].st[(unsigned)i % PAGE_STEPS];
        pat_unlock(f);
        return st;
    }
    pages_used(P, used);
    for (g = 0; g < NPAGE && (used[g / 32] >> (g % 32) & 1u); g++)
        ;
    for (int k = 0; k < NSEQT * NPATT && g >= NPAGE; k++) {   /* none free: a page wholly past its pattern's length (the
                                                      * steps a shorter LENGTH kept), with its locks */
        tpat_t *o = &P->pat[k / NPATT][k % NPATT];
        for (int r = NQUART - 1; r > 0 && g >= NPAGE; r--)
            if (o->pg[r] && r * PAGE_STEPS >= tp_len(o)) {
                g = o->pg[r] - 1;
                o->pg[r] = 0;
                for (int j = 0; j < NLANE; j++)
                    if (P->lane[j].used && lane_page(&P->lane[j]) == r && P->lane[j].trk == k / NPATT &&
                        P->lane[j].pat == k % NPATT)
                        lane_clear(P->lane, j);
            }
    }
    if (g >= NPAGE) {
        pat_unlock(f);
        pat_no_room = 1;
        zero(&scratch, sizeof scratch);
        return &scratch;
    }
    zero(&P->page[g], sizeof P->page[g]);
    tp->pg[q] = (uint8_t)(g + 1);     /* (after its steps are clear: the interrupt may read it from here) */
    pat_unlock(f);
    return &P->page[g].st[(unsigned)i % PAGE_STEPS];
}
int pat_hold(patterns_t *P, int q)
{
    uint32_t used[3], f = pat_lock();
    int g;
    pages_used(P, used);
    for (g = 0; g < NPAGE && (used[g / 32] >> (g % 32) & 1u); g++)
        ;
    if (g < NPAGE)
        pat_held[q % NQUART] = (uint8_t)(g + 1);   /* (named before the lock goes: the interrupt's take passes it by) */
    pat_unlock(f);
    return g < NPAGE ? g : -1;
}
step_t *pat_stw(patterns_t *P, tpat_t *tp, int i)
{
    unsigned g = tp->pg[(unsigned)i / PAGE_STEPS % NQUART];
    return g ? &P->page[g - 1].st[(unsigned)i % PAGE_STEPS] : pat_page_new(P, tp, i);
}
void pat_free(tpat_t *tp)
{
    for (int q = 0; q < NQUART; q++)
        tp->pg[q] = 0;
}
int pat_copy(patterns_t *P, tpat_t *dst, const tpat_t *src)
{
    int r = 0;
    if (dst == src)
        return 0;
    for (unsigned k = 0; k < TPAT_SET; k++)
        ((uint8_t *)dst)[k] = ((const uint8_t *)src)[k];
    for (int q = 0; q < NQUART; q++) {
        unsigned g = src->pg[q];
        if (!g || g > NPAGE) {
            dst->pg[q] = 0;
            continue;
        }
        step_t *d = pat_stw(P, dst, q * PAGE_STEPS);
        if (d == &scratch) {
            r = -1;
            continue;
        }
        const step_t *s = P->page[g - 1].st;
        for (int k = 0; k < PAGE_STEPS; k++)
            d[k] = s[k];              /* (d: the first step of dst's page, the page's steps after it) */
    }
    return r;
}

void pattern_init(tpat_t *p)
{
    zero(p, sizeof *p);
    tp_len_set(p, 16);
    p->scale = TS_1;
    p->groove = 0;                    /* no groove amount */
    p->quant = 100;
    p->nlen = 50;                     /* half a step */
    p->shape = 0;
}

void patterns_init(patterns_t *P)
{
    int t, k;
    zero(P, sizeof *P);
    zero(pat_held, sizeof pat_held);
    for (t = 0; t < NSEQT; t++)
        for (k = 0; k < NPATT; k++) {
            pattern_init(&P->pat[t][k]);
            if (t == AUX_BRAIN)       /* a brain step is a beat: a chord progression at four to the bar */
                P->pat[t][k].scale = TS_4;
        }
    for (k = 0; k < NPATT; k++)
        P->weave[k].len = 16;
    for (k = 0; k < NLANE; k++)
        P->lane[k].used = 0;
    P->scene[0].used = 1;             /* scene 1: pattern 1 on every track (pat[] is already 0) */
    P->song.len = 0;
    P->song.loop = 1;
    modpats_init(P);
    gen_store_init(&P->gen);
    chord_cfg_init(&P->chord);
    glitch_cfg_init(&P->glitch);
}

/* ---------------------------------------------------------- the MOD track --- */
void modpats_init(patterns_t *P)
{
    for (int k = 0; k < NPATT; k++) {
        md_len_set(&P->mod[k], 16);
        P->mod[k].scale = TS_1;
    }
    zero(P->scene_mod, sizeof P->scene_mod);
}
int mod_lanes(const lane_t *L, int pat, uint8_t *out)
{
    int n = 0;
    for (int k = 0; k < NLANE && n < NMODL; k++)
        if (L[k].used && lane_is_mod(&L[k]) && lane_mod_pat(&L[k]) == pat && !lane_page(&L[k]))
            out[n++] = (uint8_t)k;
    return n;
}
int mod_lane_find(const lane_t *L, int pat, int tgt, int param)
{
    for (int k = 0; k < NLANE; k++)
        if (L[k].used && lane_is_mod(&L[k]) && lane_mod_pat(&L[k]) == pat && lane_mod_tgt(&L[k]) == tgt &&
            L[k].param == param && !lane_page(&L[k]))
            return k;
    return -1;
}
int mod_lane_pg(const lane_t *L, int k, int step)
{
    if (k < 0 || k >= NLANE || (unsigned)step < PAGE_STEPS)
        return k;
    for (int j = 0; j < NLANE; j++)
        if (lane_on(&L[j], step) && L[j].trk == L[k].trk && lane_mod_pat(&L[j]) == lane_mod_pat(&L[k]) &&
            L[j].param == L[k].param)
            return j;
    return -1;
}
int mod_lane_pgw(lane_t *L, int k, int step)
{
    int j = mod_lane_pg(L, k, step);
    return j >= 0 || k < 0 || k >= NLANE ? j : lane_alloc(L, L[k].trk, L[k].pat, L[k].param, step);
}
void mod_lane_drop(lane_t *L, int k, int wipe)
{
    for (int q = NQUART - 1; q >= 0 && k >= 0 && k < NLANE; q--) {   /* (the first page's last: it names the rest) */
        int j = mod_lane_pg(L, k, q * PAGE_STEPS);
        if (j < 0)
            continue;
        if (wipe)
            for (int i = 0; i < PAGE_STEPS; i++)
                L[j].val[i] = LOCK_NONE;
        else
            lane_clear(L, j);
    }
}
int mod_lane_add(lane_t *L, int pat, int tgt, int param, int shape)
{
    uint8_t ix[NMODL];
    int k = mod_lane_find(L, pat, tgt, param);
    if (k >= 0)
        return k;
    if (mod_lanes(L, pat, ix) >= NMODL)
        return -2;
    return lane_alloc(L, (int)LANE_MOD + tgt, pat | lane_shape_bits(shape), param, 0);
}

int mod_lane_retarget(lane_t *L, int k, int tgt, int param)
{
    const int o = mod_lane_find(L, lane_mod_pat(&L[k]), tgt, param);
    if (o >= 0)
        return o == k ? k : -1;
    for (int q = 1; q < NQUART; q++) {           /* its later pages' lanes first, while they still match it */
        int j = mod_lane_pg(L, k, q * PAGE_STEPS);
        if (j >= 0) {
            L[j].used = 0;
            lane_epoch++;
            L[j].trk = (uint8_t)((int)LANE_MOD + tgt);
            L[j].param = (uint16_t)param;
            L[j].gen++;
            L[j].used = (uint8_t)(1 + q);
        }
    }
    L[k].used = 0;                    /* (gone for the interrupt while it changes) */
    lane_epoch++;
    __asm__ volatile("" ::: "memory");
    L[k].trk = (uint8_t)((int)LANE_MOD + tgt);
    L[k].param = (uint16_t)param;
    L[k].gen++;
    __asm__ volatile("" ::: "memory");
    L[k].used = 1;                    /* (a MOD lane: the first page's) */
    lane_epoch++;
    return k;
}

/* ----------------------------------------------------------------- lanes --- */
int lane_find(const lane_t *L, int trk, int pat, int param, int step)
{
    int k;
    for (k = 0; k < NLANE; k++)
        if (lane_on(&L[k], step) && L[k].trk == trk && L[k].pat == pat && L[k].param == param)
            return k;
    return -1;
}

volatile uint16_t lane_epoch;

int lane_alloc(lane_t *L, int trk, int pat, int param, int step)
{
    int k, i;
    k = lane_find(L, trk, pat, param, step);
    if (k >= 0)
        return k;
    for (k = 0; k < NLANE; k++)
        if (!L[k].used)
            break;
    if (k == NLANE)
        return -1;
    L[k].trk = (uint8_t)trk;
    L[k].pat = (uint8_t)pat;
    L[k].param = (uint16_t)param;
    for (i = 0; i < PAGE_STEPS; i++)
        L[k].val[i] = LOCK_NONE;
    L[k].gen++;                       /* the interrupt sees a new generation: a fresh runtime */
    __asm__ volatile("" ::: "memory");
    L[k].used = (uint8_t)(1u + (unsigned)step / PAGE_STEPS % NQUART);
    lane_epoch++;
    return k;
}

void lane_clear(lane_t *L, int k)
{
    if (k >= 0 && k < NLANE) {
        L[k].used = 0;
        lane_epoch++;
    }
}

int lane_count(const lane_t *L)
{
    int k, n = 0;
    for (k = 0; k < NLANE; k++)
        n += L[k].used != 0;
    return n;
}

int step_has_lock(const lane_t *L, int trk, int pat, int step)
{
    int k;
    if (step < 0 || step >= NQUART * PAGE_STEPS)
        return 0;
    for (k = 0; k < NLANE; k++)
        if (lane_on(&L[k], step) && L[k].trk == trk && L[k].pat == pat && !lane_is_note(L[k].param) && L[k].val[LV(step)] != LOCK_NONE)
            return 1;
    return 0;
}

int step_tune(const lane_t *L, int trk, int pat, int step)
{
    int k;
    if (step < 0 || step >= NQUART * PAGE_STEPS)
        return 0;
    for (k = 0; k < NLANE; k++)
        if (lane_on(&L[k], step) && L[k].param == LANE_TUNE && L[k].trk == trk && L[k].pat == pat)
            return L[k].val[LV(step)] == LOCK_NONE ? 0 : (int)L[k].val[LV(step)] - TUNE_0;
    return 0;
}

int step_tune_own(const lane_t *L, int trk, int pat, int step, int sound)
{
    int k;
    if (step < 0 || step >= NQUART * PAGE_STEPS)
        return LOCK_NONE;
    for (k = 0; k < NLANE; k++)
        if (lane_on(&L[k], step) && L[k].param == LANE_TUNE0 + (unsigned)sound && L[k].trk == trk && L[k].pat == pat)
            return L[k].val[LV(step)];
    return LOCK_NONE;
}

int step_vel(const lane_t *L, int trk, int pat, int step, int sound)
{
    int k;
    if (step < 0 || step >= NQUART * PAGE_STEPS)
        return 0;
    for (k = 0; k < NLANE; k++)
        if (lane_on(&L[k], step) && L[k].param == LANE_VEL0 + (unsigned)sound && L[k].trk == trk && L[k].pat == pat)
            return L[k].val[LV(step)] == LOCK_NONE ? 0 : L[k].val[LV(step)];
    return 0;
}

const hit_t *step_hit(const patterns_t *P, int trk, int pat, int step, int sound)
{
    int k;
    if (step < 0 || step >= NQUART * PAGE_STEPS || sound < 0 || sound >= NDRUM)
        return 0;
    for (k = 0; k < NLANE; k++) {
        const lane_t *l = &P->lane[k];
        if (lane_on(l, step) && l->param == LANE_HIT0 + (unsigned)sound && l->trk == trk && l->pat == pat)
            return l->val[LV(step)] < NHIT && !hit_plain(&P->hit[l->val[LV(step)]]) ? &P->hit[l->val[LV(step)]] : 0;
    }
    return 0;
}

/* a random pattern's pitch-class pool: val[0] the low eight bits, val[1] the top four (one lane for the
 * pattern, not a per-step lane) */
uint16_t lane_pool_get(const lane_t *L, int trk, int pat)
{
    int k = lane_find(L, trk, pat, LANE_POOL, 0);
    return k < 0 ? 0u : (uint16_t)(L[k].val[0] | (uint16_t)(L[k].val[1] & 0x0Fu) << 8);
}

int lane_pool_set(lane_t *L, int trk, int pat, uint16_t mask)
{
    int k = lane_find(L, trk, pat, LANE_POOL, 0);
    mask &= 0x0FFFu;
    if (!mask) {                      /* an empty pool: no lane at all */
        if (k >= 0)
            lane_clear(L, k);
        return 0;
    }
    if (k < 0 && (k = lane_alloc(L, trk, pat, LANE_POOL, 0)) < 0)
        return -1;
    L[k].val[0] = (uint8_t)mask;
    L[k].val[1] = (uint8_t)(mask >> 8);
    return 0;
}

/* a track leaves the random player: its pools (one lane per pattern) go, so no lane stays taken that nothing shows */
void lane_pool_free(lane_t *L, int trk)
{
    int k;
    for (k = 0; k < NLANE; k++)
        if (L[k].used && L[k].trk == trk && lane_is_pool(L[k].param))
            lane_clear(L, k);
}

void step_clear_locks(lane_t *L, int trk, int pat, int step)
{
    int k;
    if (step < 0 || step >= NQUART * PAGE_STEPS)
        return;
    for (k = 0; k < NLANE; k++)
        if (lane_on(&L[k], step) && L[k].trk == trk && L[k].pat == pat && !lane_is_note(L[k].param))
            L[k].val[LV(step)] = LOCK_NONE;
}

void pattern_clear_locks(lane_t *L, int trk, int pat)
{
    int k;
    for (k = 0; k < NLANE; k++)
        if (L[k].used && L[k].trk == trk && L[k].pat == pat && !lane_is_note(L[k].param))
            L[k].used = 0;
}

/* COND_AB + k -> A:B in the order 1:2 2:2 1:3 2:3 3:3 1:4 ... 8:8 (X0X's) */
void cond_ab(int k, int *a, int *b)
{
    int n = 2;
    if (k < 0)
        k = 0;
    if (k >= COND_NAB)
        k = COND_NAB - 1;
    while (k >= n) {
        k -= n;
        n++;
    }
    *a = k + 1;
    *b = n;
}

/* ----------------------------------------------------------------- steps --- */
void step_set_notes(step_t *st, const uint8_t *notes, int n, int vel)
{
    int i;
    for (i = 0; i < SN; i++)
        st->note[i] = i < n ? notes[i] : 0;
    st->vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
}

void step_toggle_note(step_t *st, int note)
{
    int i;
    if (note <= 0 || note > 127)
        return;
    for (i = 0; i < SN; i++)
        if (st->note[i] == note) {    /* there: remove it, close the gap */
            for (; i < SN - 1; i++)
                st->note[i] = st->note[i + 1];
            st->note[SN - 1] = 0;
            return;
        }
    for (i = 0; i < SN; i++)
        if (!st->note[i]) {
            st->note[i] = (uint8_t)note;
            if (!st->vel)
                st->vel = 100;
            return;
        }
}

int step_empty(const step_t *st)
{
    int i;
    for (i = 0; i < SN; i++)
        if (st->note[i])
            return 0;
    return 1;
}

/* the kit's steps (seq.h): the interrupt reads note[0] and note[1] apart, so a change between them plays at
 * most one step half old */
void kit_set(step_t *st, uint32_t mask)
{
    mask &= KIT_ALL;
    st->note[2] = st->note[3] = 0;
    st->note[1] = (uint8_t)(mask >> 8);
    st->note[0] = (uint8_t)(mask & 255u);
}
void kit_toggle(step_t *st, int sound)
{
    if (sound < 1 || sound > NDRUM)
        return;
    kit_set(st, kit_mask(st) ^ 1u << (sound - 1));
    if (!st->vel)
        st->vel = 100;
}
int kit_add(step_t *st, int sound)
{
    if (sound < 1 || sound > NDRUM || kit_has(st, sound))
        return 0;
    kit_set(st, kit_mask(st) | 1u << (sound - 1));
    return 1;
}
int kit_first(const step_t *st)
{
    uint32_t m = kit_mask(st);
    return m ? __builtin_ctz(m) + 1 : 0;
}

/* Bjorklund: out[0..n-1] = 1 on the k steps (clamped to 0..n; n to 0..NSTEP) that spread them as evenly as n steps
 * allow, a hit on step 0 whenever k > 0. Groups of a lone hit and a lone rest pair up, then the pairs with the
 * leftovers, until one leftover group is left (or none): the groups played in turn are the rhythm */
void euclid(uint8_t *out, int k, int n)
{
    uint8_t a[NSTEP], b[NSTEP], ab[NSTEP];
    int la = 1, lb = 1, na, nb, i = 0, j;
    n = n < 0 ? 0 : n > NSTEP ? NSTEP : n;
    k = k < 0 ? 0 : k > n ? n : k;
    a[0] = 1;
    b[0] = 0;
    na = k;
    nb = n - k;
    while (nb > 1 && na > 0) {
        int pairs = na < nb ? na : nb, rest = na < nb ? nb - na : na - nb, lab = la + lb;
        for (j = 0; j < la; j++)
            ab[j] = a[j];
        for (j = 0; j < lb; j++)
            ab[la + j] = b[j];
        if (na >= nb) {                   /* (the hits left over become the rests of the next round) */
            for (j = 0; j < la; j++)
                b[j] = a[j];
            lb = la;
        }
        for (j = 0; j < lab; j++)
            a[j] = ab[j];
        la = lab;
        na = pairs;
        nb = rest;
    }
    for (; na > 0; na--)
        for (j = 0; j < la; j++)
            out[i++] = a[j];
    for (; nb > 0; nb--)
        for (j = 0; j < lb; j++)
            out[i++] = b[j];
}

/* ----------------------------------------------------------------- weave --- */
static int pat_n(const tpat_t *p) { return tp_len(p) < 1 ? 1 : tp_len(p) > NSTEP ? NSTEP : tp_len(p); }
static int onsets(const patterns_t *P, const tpat_t *p, int upto)     /* the steps with notes before step upto */
{
    int n = 0;
    for (int i = 0; i < upto && i < NSTEP; i++)
        n += !step_empty(pat_st(P, p, i));
    return n;
}
static const step_t *onset_at(const patterns_t *P, const tpat_t *p, int k)   /* the k-th step with notes, cycled (0: none) */
{
    int len = pat_n(p), n = onsets(P, p, len);
    if (!n)
        return 0;
    k %= n;
    for (int i = 0; i < len; i++)
        if (!step_empty(pat_st(P, p, i)) && k-- == 0)
            return pat_st(P, p, i);
    return 0;
}
/* notes from a step of kind fk onto a step of kind tk (WK_*): a kit's sounds as notes on a pentatonic ladder from C3
 * (sound 1 C3, 2 Eb3, 3 F3 ...), notes as a kit's sounds (note mod 11); a throw's effects only onto a throw's step.
 * 0: nothing to take (the step keeps its own) */
static int notes_cross(const step_t *from, int fk, int tk, step_t *out)
{
    static const uint8_t LADDER[NDRUM] = {0, 3, 5, 7, 10, 12, 15, 17, 19, 22, 24};
    if (fk == tk) {
        for (int j = 0; j < SN; j++)
            out->note[j] = from->note[j];
        return 1;
    }
    if (fk == WK_FX || tk == WK_FX)
        return 0;
    if (fk == WK_KIT) {                          /* sounds to notes: the first four */
        int n = 0;
        for (int j = 0; j < SN; j++)
            out->note[j] = 0;
        for (int k = 1; k <= NDRUM && n < SN; k++)
            if (kit_has(from, k))
                out->note[n++] = (uint8_t)(48 + LADDER[k - 1]);
        return n > 0;
    }
    {                                            /* notes to sounds */
        uint32_t m = 0;
        for (int j = 0; j < SN; j++)
            if (from->note[j])
                m |= 1u << (from->note[j] % NDRUM);
        kit_set(out, m);
        return m != 0;
    }
}
void weave_step(const patterns_t *P, const tpat_t *a, int ak, const tpat_t *b, int bk, int rule, uint32_t pos, step_t *out)
{
    int la = pat_n(a), lb = pat_n(b), ia = (int)(pos % (uint32_t)la), ib = (int)(pos % (uint32_t)lb);
    const step_t *n;
    switch (rule) {
    case WV_BARS:                     /* the bars in turn, counted from the start: A's, B's, A's ... */
    case WV_STEPS:                    /* the steps in turn */
        *out = *pat_st(P, a, ia);
        if (rule == WV_BARS ? (pos / 16u) & 1u : pos & 1u) {
            step_t keep = *out;
            *out = *pat_st(P, b, ib);         /* B's step, its notes as A's kind (none to take: A's step stays) */
            if (!step_empty(pat_st(P, b, ib)) && !notes_cross(pat_st(P, b, ib), bk, ak, out))
                *out = keep;
        }
        break;
    case WV_RHYTHM:                   /* A's step (its rhythm, velocity, tricks) with B's next notes */
        *out = *pat_st(P, a, ia);
        if (!step_empty(out) && (n = onset_at(P, b, (int)(pos / (uint32_t)la) * onsets(P, a, la) + onsets(P, a, ia))))
            notes_cross(n, bk, ak, out);
        break;
    default:                          /* WV_NOTES: B's step (its rhythm) with A's next notes */
        *out = *pat_st(P, b, ib);
        if (step_empty(out))
            break;
        if (!(n = onset_at(P, a, (int)(pos / (uint32_t)lb) * onsets(P, b, lb) + onsets(P, b, ib))) || !notes_cross(n, ak, ak, out))
            if (!notes_cross(pat_st(P, b, ib), bk, ak, out))
                *out = *pat_st(P, a, ia);     /* (nothing either way: A's step) */
        break;
    }
}

void pattern_woven(patterns_t *P, tpat_t *out, const tpat_t *a, int ak, const tpat_t *b, int bk, int rule)
{
    int la = pat_n(a), lb = pat_n(b), len = la > lb ? la : lb;
    if (rule == WV_BARS && len < 32)             /* (the bars in turn need two of them) */
        len = len * 2 > NSTEP ? NSTEP : len * 2;
    for (unsigned k = 0; k < TPAT_SET; k++)      /* a's settings (out keeps its own pages) */
        ((uint8_t *)out)[k] = ((const uint8_t *)a)[k];
    tp_len_set(out, len);
    for (int i = 0; i < NSTEP; i++) {
        if (i < len)
            weave_step(P, a, ak, b, bk, rule, (uint32_t)i, pat_stw(P, out, i));
        else if (pat_has(out, i))
            zero(pat_stw(P, out, i), sizeof(step_t));
    }
}
