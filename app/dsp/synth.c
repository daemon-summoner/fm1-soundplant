/* SPDX-License-Identifier: MPL-2.0 */
/* SoundPlant voices: sixteen voices playing EG_FLORA (unified dual-generator modular synth),
 * EG_DRUMLINE (11-pad kit in drumline.c), and EG_MIDI (external MIDI + 8 CCs).
 *
 * Each EG_FLORA voice combines:
 *   - Swappable Generator 1 (analog/unison, wavetable, TZFM, chord stack, physical modal, sample/slice/grain)
 *   - Swappable Generator 2 (off, analog osc 2, sub, colored noise/exciter, ring/AM/sync cross-mod)
 *   - Dedicated -1/-2 oct Sub oscillator + Stereo Width + Organic Drift
 *   - Pre-filter Waveshaper (asymmetric warm drive -> West-Coast sine wavefolder)
 *   - Pre-filter 12 dB Low Cut + 6 Filter modes (lp24, ladder, lp12, hp12, bp12, off, 18 dB diode acid)
 *   - Two ADSR envelopes (Amp + Filter/Mod with bipolar Env>Mod routing to timbre/pitch/shape/gen2)
 *   - Track LFO + Global LFO + Two Insert FX Slots (dsp/efx.c) + Two Sends.
 *
 * Time runs in SY_CHUNK (64-sample) chunks with 16-sample subblocks. Float only, no libm, no malloc. */
#include "synth.h"
#include "efx.h"
#include "fastmath.h"
#include "drumline.h"
#include "sample.h"

#define SUB 16                                /* filter coefficient refresh, steal fade steps */
#define NCK 8                                 /* chunk slots a prepare may cover (n <= 512) */
#define STEAL_RATE (1.0f / (0.006f * SY_SR))  /* a stolen voice's fade, per sample: 6 ms from full level, less from
                                              * a quieter one (voice_subblock), at least STEAL_MIN */
#define STEAL_MIN 0.25f                        /* (1.5 ms) */
#define INV_SR (1.0f / SY_SR)
#define CHUNK_S ((float)SY_CHUNK / SY_SR)
#define BRIGHT_SLEW 0.13f                     /* ~10 ms smoothing per chunk */
#define SLEW_SNAP 0.002f
#define LD_PITCH (-2)
#define LD_NONE (-1)
#define KNIT_MAX 7
#define KNIT_SAWS 16
#define FL_MOD_NONE 0xFFu

#if defined(__GNUC__) || defined(__clang__)
#define SY_INLINE static inline __attribute__((always_inline))
#else
#define SY_INLINE static inline
#endif

static inline float glide_to(float from, float to)
{
    float d = to - from;
    return d < SLEW_SNAP && d > -SLEW_SNAP ? to : from + d * BRIGHT_SLEW;
}

/* ------------------------------------------------------------------ names --- */
const char *const RL_NAME[NRL] = {"bass", "lead", "pad", "keys", "pluck", "bell", "stab", "strings", "brass", "voice",
                                  "chord", "fx", "drum", "loop"};
const char *const EG_NAME[NENGINE] = {"flora", "kit", "midi"};
const char *const EG_KNOB[NENGINE][4] = {
    {"source", "wave", "detune", "voices"},
    {"-", "-", "-", "-"},
    {"cc", "cc", "cc", "cc"}};

const char *const FL_SRC_N[NFL_SRC] = {"analog", "wtable", "fm", "chord", "modal", "sample"};
const char *const FG2_N[NFG2] = {"off", "analog", "sub", "noise", "x-mod", "chip"};
static const char *const FMD_N[NFMD] = {"timbre", "pitch", "shape", "gen 2"};
static const char *const FSM_N[NFSM] = {"one-shot", "loop", "reverse", "slice 8", "slice 16", "grain", "custom"};
static const char *const FL_MAT_N[NFL_MAT] = {"string", "marimba", "glass", "bell", "pipe", "drum"};

static const char *const VMODE_N[4] = {"poly", "mono", "legato", "retrig"};
static const char *const FTYPE_N[NFT] = {"lp24", "ladder", "lp12", "hp12", "bp12", "off", "acid", "formant"};
static const char *const LTYPE_N[NLT] = {"off", "wave", "wobble", "drift", "pump"};
static const char *const VSHAPE_N[5] = {"square", "sine", "ramp", "saw", "random"};
static const char *const TSHAPE_N[5] = {"sine", "saw", "expo", "square", "blip"};
static const char *const LDEST_N[NLD] = {"synth", "envelope", "filter", "voice", "synth free", "env free", "filter free",
                                         "voice free"};
static const char *const DUCK_N[DUCK_KICK + 1] = {"track 1", "track 2", "track 3", "track 4", "track 5", "track 6", "track 7",
                                       "track 8", "conductor", "throws", "metro", "kicks"};
static const char *const PLAYER_N[NPL] = {"off", "arp", "strum", "hold", "random"};
static const char *const ARPSPD_N[NARPSPD] = {"1/4D", "1/4", "1/8D", "1/4T", "1/8", "1/16D", "1/8T", "1/16", "1/16T", "1/32",
                                               "1/32T", "1/64"};
static const char *const ARPPAT_N[6] = {"up", "down", "bounce", "bounce+", "played", "random"};
static const char *const ARPSTY_N[6] = {"off", "pedal", "thirds", "double", "skip", "swap"};
static const char *const ARPGLD_N[3] = {"off", "low", "high"};
static const char *const ARPSTE_N[3] = {"mono", "narrow", "wide"};
static const char *const MPAT_N[4] = {"up", "down", "updown", "random"};
static const char *const BRAIN_N[NBM] = {"no", "diatonic", "transp", "harmony", "degree"};
static const char *const BEND_N[9] = {"off", "1", "2", "3", "4", "5", "6", "7", "octave"};
static const char *const WTNAME_N[WT_NTABLE + SMP_NWT] = {
    "shapes", "nasal", "grit", "vocal", "spiral", "fold", "octaves", "glass", "chirp",
    "U1", "U2", "U3", "U4", "U5", "U6", "U7", "U8", "U9", "U10", "U11", "U12", "U13", "U14", "U15", "U16"};
static const char *const SYNC_N[LS_SYNC_N] = {"2/1", "1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64"};
static const char *const ENVP_N[4] = {"attack", "decay", "sustain", "release"};
static const char *const FLTP_N[5] = {"cutoff", "reso", "env", "keytrack", "low cut"};
static const char *const AMPP_N[4] = {"volume", "pitch", "pan", "insert 1"};
static const char *const OCT_N[5] = {"-2", "-1", "0", "+1", "+2"};
static const char *const EF_N[NEF] = {"off", "drive", "rat", "fold", "crush", "ring", "tilt", "tape", "sampler", "lofi",
                                     "tremolo", "phaser", "univibe", "chorus", "juno", "autowah", "delay", "rumble",
                                     "reverb"};
static const char *const DFTYPE_N[NDF] = {"off", "lp", "hp", "bp"};
static const char *const TT_CHORD_N[TT_NCHORD] = {"octaves", "fifth", "minor", "min7", "min9", "min11", "major", "maj7",
                                                  "maj9", "sus4", "6/9", "min6", "10th", "dom7", "7b9", "half-dim",
                                                  "in key", "follow"};
static const char *const RING_N[16] = {"0.25:1", "0.5:1", "0.75:1", "1:1", "1.25:1", "1.41:1", "1.5:1", "1.75:1", "2:1",
                                       "2.5:1", "2.76:1", "3:1", "3.5:1", "4:1", "5:1", "7:1"};
static const char *const KSUB_N[NKS] = {"sine", "square", "low square", "low pulse"};
static const char *const FL_LFO_SYN_N[NFL_SRC][4] = {
    {"wave", "detune", "shaper", "gen 2"},
    {"frame", "warp", "shaper", "gen 2"},
    {"index", "decay", "shaper", "gen 2"},
    {"spread", "shape", "shaper", "gen 2"},
    {"bright", "damp", "shaper", "gen 2"},
    {"start", "width", "shaper", "gen 2"},
};
static const int16_t FL_LD_TP[NFL_SRC][4] = {
    {TP_E2, TP_E3, TP_KSYNC, TP_X2},
    {TP_E3, TP_E4, TP_KSYNC, TP_X2},
    {TP_E3, TP_E4, TP_KSYNC, TP_X2},
    {TP_E3, TP_E4, TP_KSYNC, TP_X2},
    {TP_E3, TP_E4, TP_KSYNC, TP_X2},
    {TP_E3, TP_X4, TP_KSYNC, TP_X2},
};
#define LX_EXT 8                      /* the most controls lfo_ext gives a synth module past its four */
/* a track's LFO on a control past its module's four (lfo_ext): [0] it is, [1] [2] the knob's range. Each voice's own
 * value moves, as a mod envelope's (lfo_lock). Beside the knobs' tables, not in synth_t: no room there (SYNTH_BYTES) */
#ifdef PLAT_HOST
static uint8_t lfo_x[NTRK][3];
#else
static uint8_t lfo_x[NTRK][3] __attribute__((section(".spare")));
#endif
static int lfo_ext(const uint8_t *par, int mod, int n);
static const int16_t LD_TP[4][4] = {{TP_E2, TP_E3, TP_KSYNC, TP_X2},
                                    {TP_A, TP_D, TP_S, TP_R},
                                    {TP_CUT, TP_RES, TP_FENV, TP_KTRK},
                                    {TP_VOLUME, LD_PITCH, TP_PAN, TP_CAMT}};

/* --------------------------------------------------------------- structs --- */
enum { ENV_OFF, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };
typedef struct { uint8_t stage; float level; } env_t;

typedef struct {
    float freq;                       /* Hz, after glide, bend, vibrato */
    float amp_ar, amp_dc, amp_sl, amp_rc, flt_ar, flt_dc, flt_sl, flt_rc;
    float cut_oct;                    /* log2(cutoff / 50 Hz) without the envelope */
    float fenv_oct;                   /* filter envelope reach, octaves */
    float kq;                         /* 1 / Q */
    float kres;                       /* ladder / acid feedback 0..4 */
    float gl, gr;                     /* dry gains */
    float g1, g2;                     /* sends */
    float pitch_off;                  /* cents added to note */
    float e[4];                       /* TP_E1..E4 normalized 0..1 */
    float ex[18];                     /* source-derived values (flora_prep: 0..15; 16=g2_inc, 17=sub_inc) */
    float cx[8];                      /* character/ring stage coefs */
    float cin[3];
    float hpk;                        /* pre-filter 12 dB HPF coef */
    /* EG_FLORA unified modular layer parameters */
    float g2_tune, g2_shape, g2_lvl;
    float shaper, env_mod, sub_lvl, width;
    uint8_t ek[4];                    /* TP_E1..E4 raw integer 0..127 */
    uint8_t cin_type, ftype, stereo, mute;
    uint8_t src, ctype, g2_mode, env_dst;
    uint8_t sub_wave, drift;
    uint8_t hok, half;                /* half-rate: the voice can render so (voice_chunk), and does (voice_subblock) */
} cfg_t;

typedef struct {
    uint8_t trk, held, engine, steal_phase;
    uint8_t note, pend_note, pend_vel, pend_held;
    uint32_t tag, pend_tag, age;
    float vel, pitch, pitch_cur, glide_k;
    int16_t pend_glide;
    uint16_t pos;
    uint8_t ck, nchunk, fresh, vi;
    env_t amp, flt;
    env_t me[2];                      /* the mod envelopes: stepped once a chunk (voice_chunk) */
    float cost_m;
    uint8_t mod_slot, mod_slot_pend;  /* waveguide delay slot (FL_MODAL string/pipe) */
    uint8_t src_cur;                  /* last FL_* source initialized on this voice */
    uint8_t fty;
    float amp_cur, amp_step;
    float steal_gain, sg_step;
    float glc, grc, gl_step, gr_step;
    float a1, a2, a3, b1, b2, b3;
    float fhz, fkq, fkres, fco, flv, ffe;
    float f[8];                       /* filter states: L [0..3], R [4..7] */
    float hp[4];                      /* pre-filter low cut states */
    float peak, tsec;
    uint32_t rng;
    cfg_t c;
    int16_t env_in[8];                /* cached Q15 envelope inputs (-1 = dirty) */
    float pan_in, pan_l, pan_r;
    float kp_w;
    int8_t kp_n;
    uint8_t un_cap;                   /* the analog unison ceiling its note started with (voice_pitch) */
    /* organic drift & Gen 2 / Sub state */
    float kan_p, kan_c, kan_e;
    float kan_w[2], kan_lp[2];
    float o2_ph, o2_nz, o2_env, sub_ph;
    float o[16];                      /* Gen 1 oscillator / modal / sample state */
    float cz[8];                      /* voice character / ring state */
} voice_t;

static smp_cache_t smp_vc[NVOICE];
static smp_cache_t smp_vg[NVOICE];   /* the grain cloud's second grain: its own window, or the two evict each other's */
#define SMP_NXF 4
static smp_cache_t smp_xc[SMP_NXF];
static uint8_t smp_xo[SMP_NXF] = {NVOICE, NVOICE, NVOICE, NVOICE};

/* Cross-region call wrapper for hot Flora kernels placed in .c1_text.dsp (zero-wait-state SRAM) */
#ifdef PLAT_HOST
#define SY_FAR(fn) fn
#else
static inline void *sy_far(void *p) { void *volatile q = p; return q; }
#define SY_FAR(fn) ((__typeof__(&fn))sy_far((void *)&fn))
#endif

/* Per-voice control-rate transcendental cache (avoids recomputing exp2/exp/sin/cos/sqrt every 64 samples) */
typedef struct {
    float res_in, freq_in, g2_f, g2_semi;
    float prep_f, prep_a, prep_b;
    uint32_t prep_cd;
    uint16_t prep_cm;
    uint8_t hpf_in, prep_src, prep_k1, prep_ck;
    int16_t prep_n;
} vcache_t;
static vcache_t v_cache[NVOICE];
static inline void vcache_reset(vcache_t *vc)
{
    vc->res_in = -1.0f;
    vc->freq_in = -1e9f;
    vc->g2_f = -1.0f;
    vc->g2_semi = -1e9f;
    vc->hpf_in = 0xFFu;
    vc->prep_src = 0xFFu;
}

/* waveguide delay pool for FL_MODAL string/pipe (6 * 768 * 2 = 9,216 B in .pool) */
#ifdef PLAT_HOST
static int16_t fl_mod_buf[FL_MOD_SLOTS][FL_MOD_LEN];
#else
static int16_t fl_mod_buf[FL_MOD_SLOTS][FL_MOD_LEN] __attribute__((section(".pool")));
#endif

#define NTP_LOCK TP_DRUM0
#define NTP_LOCK2 (NTP - TP_O2FINE)
typedef struct {
    uint8_t lock[NTP_LOCK + NTP_LOCK2];
    perf_t perf;
    int16_t bend_c;
    uint8_t pb_snap;
    float pb_last, pb_base, pb_step;
    uint8_t mono_n, mono_note[8], mono_vel[8];
    uint32_t mono_tag[8];
    int8_t mono_voice;
    float last_pitch, cost_m;
    float lfo_ph, lfo_sh, lfo_sm;
    float duck, duck_hold;
    float lf_in, lf_out, lscale;
    int16_t ldest;
    int16_t me_p[2];                  /* the mod envelopes' targets (synth_prepare): a TP_* index, LD_PITCH or LD_NONE */
    uint8_t me_loop[2], me_lo[2], me_hi[2];   /* each loops; its target's range */
    uint8_t me_in[2][8];              /* what me_prepare made them from: the engine, its seven values (0xFF: not yet) */
    float me_c[2][4];                 /* its attack's step, decay's and release's multipliers a chunk, sustain */
    float me_amt[2];                  /* its offset at level 1 (the target's units; cents for pitch) */
    uint32_t rng;
    float loff[NCK], lpitch[NCK], lgain[NCK];
    efx_slot_t sl[2];
    uint8_t nbus, nins, wowon, wetq;
    float bus_g, bus_gn, bus_s1, bus_s2;
    float wow[2], wowc[NCK];
    float tilt_lp[2];
    uint16_t ins_tail;
    const float *ins_in;
} trk_t;

struct synth {
    uint8_t (*par)[NTP];
    float bpm;
    uint32_t counter;
    uint16_t pos, budget;             /* budget: the cost the sounding voices may add up to (SY_NO_LIMIT: none) */
    uint8_t nck, tu[NTRK];            /* tu: what a note of each track costs (trk_units), as of the block's start */
    float load_pred;
    trk_t t[NTRK];
    voice_t v[NVOICE];
    float goff[NCK];
    float g_ph, g_sh, g_now;
    uint32_t g_rng;
    uint8_t grp[NVOICE];
    int8_t lead[NTRK];
    int8_t split[NTRK];
    uint8_t split_on;
    volatile uint8_t g_reset;
    volatile uint8_t drum_trk;        /* the synth tracks in the drums group (bit t: a slice track's break), the engine's:
                                       * their voices render on the first core into the drums' sum, their buses whole */
};
uint32_t synth_load_steals;
_Static_assert(sizeof(struct synth) <= SYNTH_BYTES, "synth_t outgrew SYNTH_BYTES");
#ifdef PLAT_HOST
uint16_t synth_host_solo = 0xFFFFu;
#endif

volatile uint16_t synth_peak[NTRK];
const uint8_t *synth_cuts[NTRK + 1];
volatile synth_mod_t synth_mod = {.trk = 0xFFu, .of = NTRK, .mp = {-1, -1}};
uint32_t (*synth_clock)(void);
volatile uint32_t synth_prof[2][NENGINE + 1];
volatile uint32_t synth_vblk[NVOICE];
volatile uint8_t synth_vinfo[NVOICE];
volatile uint32_t synth_vworst[3];

/* ------------------------------------------------------------ small maths --- */
static inline uint32_t xs(uint32_t *r)
{
    uint32_t x = *r;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *r = x;
    return x;
}
static inline float frand(uint32_t *r) { return (float)(int32_t)xs(r) * (1.0f / 2147483648.0f); }
static inline float blep(float t, float dt, float idt)
{
    if (t < dt) {
        t *= idt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) * idt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}
static inline float blamp(float t, float dt, float idt)
{
    if (t < dt) {
        t = t * idt - 1.0f;
        return -t * t * t * (1.0f / 3.0f);
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) * idt + 1.0f;
        return t * t * t * (1.0f / 3.0f);
    }
    return 0.0f;
}
static inline float wrap1(float p) { return p - fm_floorf(p); }
static inline float step1(float p, float d)
{
    p += d;
    return p >= 1.0f ? p - 1.0f : p;
}
static inline float soft3(float x)
{
    x = fm_minf(fm_maxf(x, -1.5f), 1.5f);
    return x - x * x * x * (4.0f / 27.0f);
}
static inline float sin_q7_x(float x)
{
    float x2;
    if (x > 0.25f)
        x = 0.5f - x;
    else if (x < -0.25f)
        x = -0.5f - x;
    x2 = x * x;
    return x * (((-7.099341583e+01f * x2 + 8.134076691e+01f) * x2 - 4.133714294e+01f) * x2 + 6.283164024e+00f);
}
static inline float sin_q7(float ph) { return sin_q7_x(ph - fm_floorf(ph + 0.5f)); }

static float env_seconds(float p) { return p < 0.001f ? 0.001f : 0.001f * fm_exp2f(p * 13.2877124f); }
static float env_rate(float secs) { return (float)SUB / (secs * SY_SR); }
static float env_coef(float secs) { return fm_expf(-6.9f * (float)SUB / (secs * SY_SR)); }
static float lfo_hz(int v, float bpm) { return efx_lfo_hz(v, bpm); }
static float me_coef(int v, float k)   /* a mod envelope's time v a chunk: exp(-k chunks / its seconds) */
{
    return fm_exp2f(-k * 1.44269504f * (float)SY_CHUNK / (env_seconds((float)v * (1.0f / 127.0f)) * SY_SR));
}
static void fade_secs(int v, float *in, float *out)
{
    *in = *out = 0.0f;
    if (v < 64)
        *in = (float)(64 - v) * (3.0f / 64.0f);
    else if (v > 64)
        *out = fm_maxf((float)(127 - v) * (3.0f / 63.0f), 0.05f);
}
static inline void env_step(env_t *e, float ar, float dc, float sl, float rc)
{
    switch (e->stage) {
    case ENV_ATTACK:
        e->level += ar;
        if (e->level >= 1.0f) {
            e->level = 1.0f;
            e->stage = ENV_DECAY;
        }
        break;
    case ENV_DECAY:
        e->level = sl + (e->level - sl) * dc;
        if (e->level <= sl + 0.0001f) {
            e->level = sl;
            e->stage = ENV_SUSTAIN;
        }
        break;
    case ENV_SUSTAIN: e->level = sl; break;
    case ENV_RELEASE:
        e->level *= rc;
        if (e->level < 0.0001f) {
            e->level = 0.0f;
            e->stage = ENV_OFF;
        }
        break;
    default: e->level = 0.0f; break;
    }
}

/* ----------------------------------------------------------- parameters --- */
static inline int P(const synth_t *s, int trk, int p)
{
    uint8_t l = s->t[trk].lock[p];
    return l != LOCK_NONE ? l : s->par[trk][p];
}
static inline int lock_at(int p)
{
    return p >= 0 && p < NTP_LOCK ? p : p >= TP_O2FINE && p < NTP ? NTP_LOCK + p - TP_O2FINE : -1;
}
static inline int P2(const synth_t *s, int trk, int p)
{
    uint8_t l = s->t[trk].lock[NTP_LOCK + p - TP_O2FINE];
    return l != LOCK_NONE ? l : s->par[trk][p];
}
static inline float pf(const synth_t *s, int trk, int p, int dest, float off)
{
    float x = (float)P(s, trk, p);
    if (p == dest)
        x = fm_clampf(x + off, 0.0f, 127.0f);
    return x;
}

/* ----------------------------------------------------- wavetable resource --- */
const uint8_t *(*wt_res_get)(uint32_t *len);
static const int8_t *wt_find(void)
{
    uint32_t len = 0;
    const uint8_t *p = wt_res_get ? wt_res_get(&len) : 0;
    return p && len == (uint32_t)WT_NTABLE * WT_NFRAME * WT_N ? (const int8_t *)p : 0;
}
int wt_res_ok(void) { return wt_find() != 0; }
int wt_missing(int t) { return t < WT_NTABLE && !wt_res_ok(); }
const int8_t *(*volatile smp_wt_far)(int k, int *frames, const char **name) = smp_wt;
static const int8_t *wt_tab(int t, int *nf)
{
    const int8_t *res;
    if (t >= WT_NTABLE) {
        const int8_t *u = smp_wt_far(t - WT_NTABLE, nf, 0);
        if (u)
            return u;
        t = WT_NTABLE - 1;
    }
    *nf = WT_NFRAME;
    res = wt_find();
    return res ? res + (t < 0 ? 0 : t) * WT_NFRAME * WT_N : 0;
}
_Static_assert(WT_FRAMES == WT_NFRAME, "synth.h WT_FRAMES");
float wt_value(int t, float scan, float ph)
{
    int nf;
    const int8_t *base = wt_tab(t, &nf), *ta, *tb;
    float pos = fm_clampf(scan, 0.0f, 1.0f) * (float)(nf - 1), fr = fm_minf(fm_floorf(pos), (float)(nf - 2));
    float s = (ph - fm_floorf(ph)) * (float)WT_N, fa, a, b;
    int k = (int)s;
    if (!base)
        return 0.0f;
    ta = base + (int)fr * WT_N;
    tb = ta + WT_N;
    fa = s - (float)k;
    k &= WT_N - 1;
    a = (float)ta[k] + ((float)ta[(k + 1) & (WT_N - 1)] - (float)ta[k]) * fa;
    b = (float)tb[k] + ((float)tb[(k + 1) & (WT_N - 1)] - (float)tb[k]) * fa;
    return (a + (b - a) * (pos - fr)) * (1.0f / 128.0f);
}

/* ----------------------------------------------------- shared DSP tables --- */
const float RO_RATIO[RO_NRATIO] = {0.5f, 1.0f, 1.5f, 2.0f, 2.5f, 3.0f, 3.5f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f,
                                   11.0f, 12.0f, 14.0f, 16.0f, 1.41f, 1.73f, 2.24f, 2.76f, 3.46f, 5.19f};
static const float KNIT_COEF[4][7] = {
    {0.0f},
    {0.0f, 1.0f, -1.0f},
    {0.0f, 1.0f / 3.0f, -1.0f / 3.0f, 1.0f, -1.0f},
    {0.0f, 128.0f / 720.0f, -128.0f / 720.0f, 408.0f / 720.0f, -412.0f / 720.0f, 704.0f / 720.0f, -1.0f}};
static const float KAN_W[9][2] = {{0.4f, 0.3f}, {-0.9f, 0.2f}, {0.7f, -0.6f}, {-0.3f, -0.9f}, {1.0f, 0.4f},
                                  {-0.6f, 0.8f}, {0.2f, -1.0f}, {0.8f, 0.6f}, {-0.5f, 0.5f}};
static const int8_t TT_CHORD[16][4] = {
    {0, 12, 24, 36}, {0, 7, 12, 19}, {0, 3, 7, 12}, {0, 3, 7, 10}, {0, 3, 7, 14}, {0, 3, 7, 17},
    {0, 4, 7, 12},   {0, 4, 7, 11},  {0, 4, 7, 14}, {0, 5, 7, 12}, {0, 4, 9, 14}, {0, 3, 7, 9},
    {0, 4, 7, 16},   {0, 4, 7, 10},  {0, 4, 7, 13}, {0, 3, 6, 10}};
/* Modal 4-mode frequency ratios for marimba, glass, bell, drum */
static const float MOD_RATIO[4][4] = {
    {1.0f, 3.98f, 9.26f, 2.00f},   /* marimba */
    {1.0f, 2.32f, 4.18f, 6.24f},   /* glass */
    {1.0f, 2.00f, 2.756f, 5.404f}, /* bell */
    {1.0f, 1.594f, 2.136f, 2.653f} /* drum */
};
static const float MOD_DEC[4] = {0.35f, 1.6f, 2.2f, 0.28f};

static uint8_t cd_key;
static uint16_t cd_mask = 0xFFFu;
static uint32_t cd_chord;
void synth_conductor(int key, uint16_t scale_mask, uint32_t chord)
{
    cd_key = (uint8_t)(((key % 12) + 12) % 12);
    cd_mask = scale_mask & 0xFFFu ? (uint16_t)(scale_mask & 0xFFFu) : 0xFFFu;
    cd_chord = chord;
}
static void tt_iv(int ch, int n, int *iv)
{
    int k;
    if (ch < TT_INKEY) {
        for (k = 0; k < 4; k++)
            iv[k] = TT_CHORD[ch][k];
        return;
    }
    if (ch == TT_COND && cd_chord) {
        int pc[4], np = 0;
        for (k = 0; k < 4; k++) {
            int note = (int)(cd_chord >> (8 * k) & 0xFFu);
            if (note)
                pc[np++] = note % 12;
        }
        for (k = 0; k < np; k++)
            iv[k] = ((pc[k] - n % 12) % 12 + 12) % 12;
        for (int a = 0; a < np; a++)
            for (int b = a + 1; b < np; b++)
                if (iv[b] < iv[a]) {
                    int tmp = iv[a];
                    iv[a] = iv[b];
                    iv[b] = tmp;
                }
        for (k = np; k < 4; k++)
            iv[k] = iv[k - np] + 12;
        return;
    }
    {
        int up = 0, found = 0;
        iv[0] = 0;
        for (int st = 1; found < 3 && st < 48; st++)
            if (cd_mask >> (((n + st - cd_key) % 12 + 12) % 12) & 1u) {
                if (++up % 2 == 0)
                    iv[++found] = st;
            }
        for (k = found + 1; k < 4; k++)
            iv[k] = iv[k - 1] + 12;
    }
}
void flora_chord_voices(const uint8_t *par, float *semis, float *pan)
{
    int ch = par[TP_E2] < TT_NCHORD ? par[TP_E2] : TT_NCHORD - 1;
    float spr = (float)par[TP_E3] * (1.0f / 127.0f), w = (float)par[TP_X4] * (1.0f / 127.0f);
    int rot = spr < 0.5f ? (int)((0.5f - spr) * 6.0f) & 3 : 0;
    float scale = spr < 0.5f ? 1.0f : 1.0f + (spr - 0.5f) * 2.0f;
    int base[4];
    tt_iv(ch, 60 + cd_key, base);
    for (int k = 0; k < 4; k++) {
        int raw = base[(k + rot) & 3];
        if (rot && k >= 4 - rot)
            raw += 12;
        semis[k] = (float)(int)((float)raw * scale);
        pan[k] = fm_clampf(0.5f + ((float)k / 3.0f - 0.5f) * w, 0.0f, 1.0f);
    }
}

/* ----------------------------------------------------- continuous analog --- */
typedef struct { float a, m2, c, mix; } sawp_t;
static inline sawp_t saw_pulse_k(float pw, float mix)
{
    sawp_t k = {1.0f - pw, 2.0f * mix, 2.0f * mix * (1.0f - pw) - 1.0f, mix};
    return k;
}
/* the residuals are zero but for a step either side of the wrap: one compare keeps their arithmetic off the other samples */
static inline int near_wrap(float t, float dt) { return t < dt || t > 1.0f - dt; }
SY_INLINE float saw_pulse(float p, float dt, float idt, sawp_t k)
{
    float q = p + k.a, v;
    q = q >= 1.0f ? q - 1.0f : q;
    v = 2.0f * p - k.m2 * q + k.c;
    if (near_wrap(p, dt) || near_wrap(q, dt))
        v = v - blep(p, dt, idt) + k.mix * blep(q, dt, idt);
    return v;
}
/* Continuous PolyBLEP/BLAMP morph: 0.0 sine -> 0.25 tri -> 0.50 saw -> 0.75 square -> 1.00 10% pulse.
   A chunk's setting is fixed, so the branches on it are settled once per oscillator (wave_class), not per sample. */
enum { WC_SINE, WC_SINTRI, WC_SAWTRI, WC_SAW, WC_PULSE };
static inline int wave_class(float w, sawp_t *k)
{
    if (w <= 0.25f)
        return w <= 0.002f ? WC_SINE : WC_SINTRI;
    if (w <= 0.5f)
        return (w - 0.25f) * 4.0f >= 0.998f ? WC_SAW : WC_SAWTRI;
    *k = w <= 0.75f ? saw_pulse_k(0.5f, (w - 0.5f) * 4.0f) : saw_pulse_k(0.5f - (w - 0.75f) * 1.6f, 1.0f);
    return WC_PULSE;
}
SY_INLINE float tri_wave(float p, float d, float id)
{
    float q = p < 0.5f ? p + 0.5f : p - 0.5f;
    float tri = p < 0.5f ? 4.0f * p - 1.0f : 3.0f - 4.0f * p;
    if (near_wrap(p, d) || near_wrap(q, d))
        tri += 5.0f * d * (blamp(p, d, id) - blamp(q, d, id));
    return tri;
}
SY_INLINE float saw_wave(float p, float d, float id)
{
    float saw = 2.0f * p - 1.0f;
    if (near_wrap(p, d))
        saw -= blep(p, d, id);
    return saw;
}
SY_INLINE float wave_sample(const int wc, float p, float d, float id, float w, sawp_t k)
{
    if (wc == WC_SINE)
        return sin_q7(p);
    if (wc == WC_SINTRI) {
        float s = sin_q7(p);
        return s + (tri_wave(p, d, id) - s) * (w * 4.0f);
    }
    if (wc == WC_SAWTRI) {
        float saw = saw_wave(p, d, id), tri = tri_wave(p, d, id);
        return tri + (saw - tri) * ((w - 0.25f) * 4.0f);
    }
    if (wc == WC_SAW)
        return saw_wave(p, d, id);
    return saw_pulse(p, d, id, k);
}
SY_INLINE void osc_loop(const int wc, const int stereo, float *xl, float *xr, int m, float *pp, float d, float id,
                        float w, const sawp_t *kp, float gl, float gr)
{
    const sawp_t k = *kp;
    float p = *pp;
    for (int i = 0; i < m; i++) {
        p = step1(p, d);
        float s = wave_sample(wc, p, d, id, w, k);
        xl[i] += s * gl;
        if (stereo)
            xr[i] += s * gr;
    }
    *pp = p;
}
/* Adds one analog oscillator (phase *pp, step d; class wc and pulse constants k from wave_class) into xl, and into
   xr when stereo, with gains gl and gr. */
static __attribute__((noinline)) void osc_add(int wc, const sawp_t *k, int stereo, float *xl, float *xr, int m,
                                              float *pp, float d, float id, float w, float gl, float gr)
{
#define OSC_RUN(C)                                                                                                   \
    if (stereo)                                                                                                      \
        osc_loop(C, 1, xl, xr, m, pp, d, id, w, k, gl, gr);                                                          \
    else                                                                                                             \
        osc_loop(C, 0, xl, xr, m, pp, d, id, w, k, gl, gr)
    switch (wc) {
    case WC_SINE:
        OSC_RUN(WC_SINE);
        break;
    case WC_SINTRI:
        OSC_RUN(WC_SINTRI);
        break;
    case WC_SAWTRI:
        OSC_RUN(WC_SAWTRI);
        break;
    case WC_SAW:
        OSC_RUN(WC_SAW);
        break;
    default:
        OSC_RUN(WC_PULSE);
        break;
    }
#undef OSC_RUN
}
static inline float knit_detune(float x)
{
    if (x < 0.1f)
        return x * 0.2f;
    if (x < 0.5f)
        return 0.02f + (x - 0.1f) * 0.575f;
    return 0.25f + (x - 0.5f) * 1.5f;
}
static inline float kan_f(const voice_t *v, int k)
{
    return 1.0f + (float)v->c.drift * (0.003466f / 127.0f) * (KAN_W[k][0] * v->kan_w[0] + KAN_W[k][1] * v->kan_w[1]);
}
SY_INLINE void knit_hp(float *x, float *lo, float *bp, float f, int m)
{
    float l = *lo, b = *bp;
    for (int i = 0; i < m; i++) {
        float h = x[i] - l - 1.4f * b;
        b += f * h;
        l += f * b;
        x[i] = h;
    }
    *lo = fm_flush(l);
    *bp = fm_flush(b);
}

/* ----------------------------------------------------- sample crossfade --- */
static void smp_xf_free(voice_t *v)
{
    for (int x = 0; x < SMP_NXF; x++)
        if (smp_xo[x] == v->vi)
            smp_xo[x] = NVOICE;
    v->o[7] = 0.0f;
}
static int smp_xf_begin(voice_t *v, int32_t pos, float fr, int32_t ls, int32_t le, int32_t xf)
{
    int x;
    for (x = 0; x < SMP_NXF && smp_xo[x] != NVOICE; x++)
        ;
    if (x == SMP_NXF)
        return 0;
    smp_xo[x] = (uint8_t)v->vi;
    smp_cache_reset(&smp_xc[x]);
    v->o[7] = (float)(x + 1);
    v->o[8] = (float)(ls + (pos - (le - xf)));
    v->o[9] = fr;
    return 1;
}
static int smp_xfade(voice_t *v, const smp_t *sm, int32_t *pos, float *fr, float inc, int32_t ls, int32_t le,
                     int32_t xf, float *out, int m)
{
    float tb[SUB], p0 = (float)*pos + *fr;
    int32_t pb = (int32_t)v->o[8];
    float fb = v->o[9];
    int k, j, n = m > SUB ? SUB : m;
    smp_cache_t *xc = &smp_xc[(int)v->o[7] - 1];
    k = smp_play(&smp_vc[v->vi % NVOICE], sm, pos, fr, inc, 1, ls, le, out, n);
    for (j = smp_play(xc, sm, &pb, &fb, inc, 1, ls, le, tb, k); j < k; j++)
        tb[j] = 0.0f;
    for (j = 0; j < k; j++) {
        float t = fm_clampf((p0 + (float)j * inc - (float)(le - xf)) / (float)xf, 0.0f, 1.0f);
        out[j] = out[j] * fm_sin_turns(0.25f - t * 0.25f) + tb[j] * fm_sin_turns(t * 0.25f);
    }
    if (k < n || *pos >= le) {
        *pos = pb;
        *fr = fb;
        smp_xf_free(v);
    } else {
        v->o[8] = (float)pb;
        v->o[9] = fb;
    }
    return k;
}

/* ----------------------------------------------------- EG_FLORA init/prep --- */
static void flora_init(voice_t *v)
{
    int i;
    for (i = 0; i < 16; i++)
        v->o[i] = 0.0f;
    smp_cache_reset(&smp_vc[v->vi % NVOICE]);
    smp_cache_reset(&smp_vg[v->vi % NVOICE]);
    smp_xf_free(v);
    v->kp_n = 0;
    v->o2_ph = (float)(xs(&v->rng) >> 8) * (1.0f / 16777216.0f);
    v->sub_ph = 0.0f;
    v->o2_nz = 0.0f;
    v->o2_env = 1.0f;
    v->kan_w[0] = v->kan_w[1] = v->kan_lp[0] = v->kan_lp[1] = 0.0f;
    if (v->src_cur == FL_ANALOG || v->src_cur == FL_CHORD) {
        for (i = 0; i < KNIT_MAX; i++)
            v->o[i] = (float)(xs(&v->rng) >> 8) * (1.0f / 16777216.0f);
    } else if (v->src_cur == FL_FM) {
        v->o[7] = 1.0f; /* tine env */
    } else if (v->src_cur == FL_MODAL) {
        v->o[8] = 1.0f; /* exciter burst env */
        v->o[12] = 1.0f; /* waveguide needs fill on first run */
        if (v->mod_slot < FL_MOD_SLOTS) {
            int16_t *buf = fl_mod_buf[v->mod_slot];
            for (i = 0; i < FL_MOD_LEN; i++)
                buf[i] = 0;
        }
    }
}

static void flora_retrigger(voice_t *v)
{
    v->o2_env = 1.0f;
    if (v->c.src == FL_FM) {
        v->o[7] = 1.0f;
    } else if (v->c.src == FL_MODAL) {
        v->o[8] = 1.0f;
        v->o[12] = 1.0f;
    } else if (v->c.src == FL_SAMPLE) {
        smp_xf_free(v);
        v->o[3] = v->o[4] = 0.0f;
        v->o[5] = v->o[6] = 0.0f;
    }
}

/* custom's slice count by the points as they are now (a lane's, or the sample's own; a stolen voice has none of the thief's) */
static int fl_custom_count(const voice_t *v, const smp_t *sm)
{
    const uint8_t *own = synth_cuts[v->steal_phase ? NTRK : v->trk];
    return sl_slices(smp_pts(sm, own, smp_from(sm, own)), FSM_SLICEC);
}

/* Prepare Gen 1 coefficients for the chunk (runs at chunk boundary or param move) */
static void flora_prep(voice_t *v, float bpm, float load_pred)
{
    cfg_t *c = &v->c;
    const float f = c->freq * INV_SR;
    const float w = c->width;
    const int src = c->src;
    c->stereo = 0;

    if (src == FL_ANALOG) {
        int n = (int)c->ek[3], M;
        if (n > v->un_cap)
            n = v->un_cap;
        if (n < 1)
            n = 1;
        else if (n > KNIT_MAX)
            n = KNIT_MAX;
        /* Smart CPU-aware unison cap: trim extra detune voices under high multi-track load before stealing notes */
        if (load_pred > 90.0f && n > 2)
            n = 2;
        else if (load_pred > 82.0f && n > 3)
            n = 3;
        M = n / 2;
        c->ex[0] = fm_minf(f, 0.45f);
        c->ex[1] = n > 1 ? f * 0.1102f * knit_detune(c->e[2]) : 0.0f;
        c->ex[2] = (float)n;
        c->ex[3] = c->e[1]; /* wave 0..1 */
        if (v->kp_n != n || v->kp_w != w) {
            for (int k = 1; k <= 3; k++) {
                float a = (1.0f + (M ? (float)(k < M ? k : M) / (float)M * w : 0.0f)) * 0.78539816f;
                c->ex[3 + 2 * k] = fm_cosf(a) * 1.41421356f;
                c->ex[4 + 2 * k] = fm_sinf(a) * 1.41421356f;
            }
            c->ex[12] = fm_rsqrtf((float)n);
            v->kp_n = (int8_t)n;
            v->kp_w = w;
        }
        c->ex[11] = fm_minf(2.07345f * f, 0.9f);
        if (c->ex[13] <= 0.0f)
            c->ex[13] = 1.0f;
        c->stereo = w > 0.001f && n > 1;
    } else if (src == FL_WT) {
        int nf;
        int tb = (int)c->ek[1];
        if (tb >= WT_NTABLE + SMP_NWT)
            tb = WT_NTABLE + SMP_NWT - 1;
        (void)wt_tab(tb, &nf);
        c->ex[0] = fm_minf(f, 0.45f);
        c->ex[1] = (float)tb;
        c->ex[2] = (float)nf;
        c->ex[3] = c->e[2]; /* scan 0..1 */
        c->ex[4] = c->e[3]; /* warp 0..1 */
        c->ex[5] = fm_minf(f * (1.0f + 0.0045f * w), 0.45f); /* stereo R detune */
        c->stereo = w > 0.01f;
    } else if (src == FL_FM) {
        int rk = (int)c->ek[1];
        if (rk >= RO_NRATIO)
            rk = RO_NRATIO - 1;
        float ratio = RO_RATIO[rk];
        float vs = 0.4f + 0.6f * v->vel;
        c->ex[0] = fm_minf(f, 0.45f);
        c->ex[1] = fm_minf(c->freq * ratio * INV_SR, 0.45f);
        c->ex[2] = c->e[2]; /* raw depth 0..1 (scaled in run for env>mod) */
        c->ex[3] = c->e[3]; /* raw feedback/tine 0..1 */
        c->ex[4] = vs;
        c->ex[5] = c->freq * 14.0f * INV_SR; /* tine 14:1 */
        c->ex[6] = fm_minf(f * (1.0f + 0.0038f * w), 0.45f); /* stereo R carrier */
        c->stereo = w > 0.01f;
    } else if (src == FL_CHORD) {
        int ch = (int)c->ek[1];
        if (ch >= TT_NCHORD)
            ch = TT_NCHORD - 1;
        float spr = c->e[2];
        int note_i = (int)(v->pitch + 0.5f);
        vcache_t *vc = &v_cache[v->vi % NVOICE];
        if (vc->prep_src != FL_CHORD || vc->prep_f != c->freq || vc->prep_k1 != (uint8_t)ch ||
            vc->prep_a != spr || vc->prep_b != w || vc->prep_n != (int16_t)note_i ||
            vc->prep_cd != cd_chord || vc->prep_ck != cd_key || vc->prep_cm != cd_mask) {
            int rot = spr < 0.5f ? (int)((0.5f - spr) * 6.0f) & 3 : 0;
            float scale = spr < 0.5f ? 1.0f : 1.0f + (spr - 0.5f) * 2.0f;
            int base[4];
            tt_iv(ch, note_i, base);
            for (int k = 0; k < 4; k++) {
                int raw = base[(k + rot) & 3];
                if (rot && k >= 4 - rot)
                    raw += 12;
                int iv = (int)((float)raw * scale);
                float hz = c->freq * fm_exp2f(((float)iv + (float)k * 0.08f * (0.2f + w)) * (1.0f / 12.0f));
                float p = fm_clampf(0.5f + ((float)k / 3.0f - 0.5f) * w, 0.0f, 1.0f);
                c->ex[k] = fm_minf(hz * INV_SR, 0.45f);
                c->ex[8 + k] = 0.45f * fm_sqrtf(1.0f - p);
                c->ex[12 + k] = 0.45f * fm_sqrtf(p);
            }
            vc->prep_src = FL_CHORD;
            vc->prep_f = c->freq;
            vc->prep_k1 = (uint8_t)ch;
            vc->prep_a = spr;
            vc->prep_b = w;
            vc->prep_n = (int16_t)note_i;
            vc->prep_cd = cd_chord;
            vc->prep_ck = cd_key;
            vc->prep_cm = cd_mask;
        }
        c->ex[4] = c->e[3]; /* shape 0..1 */
        c->stereo = w > 0.01f;
    } else if (src == FL_MODAL) {
        int mat = (int)c->ek[1];
        if (mat >= NFL_MAT)
            mat = NFL_MAT - 1;
        c->ex[0] = (float)mat;
        c->ex[1] = c->e[2]; /* bright */
        c->ex[2] = c->e[3]; /* damp */
        if (mat == FL_MAT_STRING || mat == FL_MAT_PIPE) {
            float period = SY_SR / fm_maxf(c->freq, 58.0f);
            if (mat == FL_MAT_PIPE)
                period *= 0.5f; /* half-wave pipe bore */
            c->ex[3] = fm_clampf(period, 4.0f, (float)(FL_MOD_LEN - 4));
            c->ex[4] = 0.996f - c->e[3] * 0.055f; /* feedback decay */
            c->ex[5] = 0.15f + c->e[2] * 0.75f;   /* loop LP brightness */
            c->stereo = w > 0.01f;
        } else {
            vcache_t *vc = &v_cache[v->vi % NVOICE];
            if (vc->prep_src != FL_MODAL || vc->prep_f != c->freq || vc->prep_k1 != (uint8_t)mat ||
                vc->prep_a != c->e[2] || vc->prep_b != c->e[3]) {
                int mi = mat == FL_MAT_MARIMBA ? 0 : mat == FL_MAT_GLASS ? 1 : mat == FL_MAT_BELL ? 2 : 3;
                float base_dec = MOD_DEC[mi] * (1.3f - 1.05f * c->e[3]);
                base_dec = fm_maxf(base_dec, 0.03f);
                for (int k = 0; k < 4; k++) {
                    float mf = c->freq * MOD_RATIO[mi][k];
                    if (mf > 18000.0f) {
                        c->ex[4 + k] = 0.0f;
                        c->ex[8 + k] = 0.0f;
                        c->ex[12 + k] = 0.0f;
                    } else {
                        float t60 = base_dec / (1.0f + (float)k * (0.45f + 0.8f * c->e[3]));
                        float r = fm_expf(-6.9f / (t60 * SY_SR));
                        float om = FM_TWO_PI * mf * INV_SR;
                        c->ex[4 + k] = 2.0f * r * fm_cosf(om); /* a1 */
                        c->ex[8 + k] = r * r;                  /* a2 */
                        /* 2-pole resonator impulse peak is g / sin(om): scale by sin(om) for uniform loudness across pitch & decay */
                        c->ex[12 + k] = (k == 0 ? 1.0f : (0.18f + 0.65f * c->e[2]) / (1.0f + 0.45f * (float)k)) *
                                        fm_maxf(fm_sinf(om), 0.006f) * 0.22f;
                    }
                }
                vc->prep_src = FL_MODAL;
                vc->prep_f = c->freq;
                vc->prep_k1 = (uint8_t)mat;
                vc->prep_a = c->e[2];
                vc->prep_b = c->e[3];
            }
            c->stereo = w > 0.01f;
        }
    } else if (src == FL_SAMPLE) {
        int idx = (int)c->ek[1], ns_max = smp_slots() - 1;
        int mode = (int)c->ek[3];
        if (idx > ns_max)
            idx = ns_max;
        if (mode >= NFSM)
            mode = NFSM - 1;
        const smp_t *sm = smp_get(idx);
        c->ex[6] = (float)idx;
        c->ex[7] = (float)mode;
        if (!sm || sm->n < 64u) {
            c->ex[0] = 0.0f;
        } else if (fl_is_slice(mode)) {
            const int ns = v->steal_phase == 1 && v->o[4] > 0.5f ? (int)c->ex[1]   /* (a slice that plays keeps its count) */
                           : mode == FSM_SLICEC ? fl_custom_count(v, sm) : fl_slice_count(mode);
            float rate = sm->bars ? (float)sm->n * bpm * (1.0f / (240.0f * SY_SR)) / (float)sm->bars
                                  : (float)sm->rate / SY_SR;
            float semi = (c->e[2] - 0.5f) * 48.0f + c->pitch_off * 0.01f;
            c->ex[0] = fm_clampf(rate * fm_exp2f(semi * (1.0f / 12.0f)), 0.01f, 8.0f);
            c->ex[1] = (float)ns;
            c->ex[2] = (float)sm->root;
            c->ex[3] = 1.0f / (c->ex[0] * 96.0f);
        } else {
            float n = (float)sm->n;
            float s0 = fm_floorf(fm_minf(c->e[2], 0.95f) * n);
            float s1 = n;
            float ls = s0, le = s1;
            if (sm->le > sm->ls && (float)sm->ls >= s0 && (float)sm->le <= s1) {
                ls = (float)sm->ls;
                le = (float)sm->le;
            }
            c->ex[0] = fm_minf(c->freq / (440.0f * fm_exp2f(((float)sm->root - 69.0f) * (1.0f / 12.0f))) *
                               ((float)sm->rate / SY_SR), 8.0f);
            c->ex[1] = s0;
            c->ex[2] = s1;
            c->ex[3] = ls;
            c->ex[4] = le;
            if (mode == FSM_GRAIN) {
                c->ex[5] = fm_clampf((0.03f + 0.14f * (1.0f - w * 0.5f)) * SY_SR, 600.0f, 9000.0f); /* grain len */
                c->stereo = w > 0.01f;
            }
        }
    }
    /* Gen 2 increment (cached in ex[16]) */
    if (c->g2_mode == FG2_ANALOG || c->g2_mode == FG2_XMOD || c->g2_mode == FG2_SUB || c->g2_mode == FG2_CHIP) {
        vcache_t *vc = &v_cache[v->vi % NVOICE];
        float semi = c->g2_tune;
        if (c->g2_mode == FG2_SUB)
            semi -= c->g2_shape >= 0.75f ? 24.0f : 12.0f;
        if (vc->g2_f != f || vc->g2_semi != semi) {
            c->ex[16] = fm_minf(f * fm_exp2f(semi * (1.0f / 12.0f)), 0.45f);
            vc->g2_f = f;
            vc->g2_semi = semi;
        }
    }
    /* Dedicated sub increment (cached in ex[17]) */
    c->ex[17] = fm_minf(f * (c->sub_wave >= KS_LOW_SQUARE ? 0.25f : 0.5f), 0.45f);
}

/* ----------------------------------------------------- EG_FLORA Gen 1 runs --- */
static __attribute__((noinline)) void fl_analog_run(voice_t *v, float *xl, float *xr, int m, float pmul,
                                                    float mod_t, float mod_s)
{
    const cfg_t *c = &v->c;
    const int n = (int)c->ex[2], stereo = c->stereo;
    const float w = fm_clampf(c->ex[3] + mod_s, 0.0f, 1.0f);
    const float dr = c->ex[13] * pmul;
    const float d0 = fm_clampf(c->ex[0] * dr, 1e-6f, 0.45f);
    const float dd = c->ex[1] * dr * fm_clampf(1.0f + mod_t * 2.0f, 0.0f, 3.0f);
    const float gn = c->ex[12];
    const float *co = KNIT_COEF[n / 2];
    const int an = c->drift;
    sawp_t wk = {0.0f, 0.0f, 0.0f, 0.0f};
    const int wc = wave_class(w, &wk);

    for (int i = 0; i < m; i++)
        xl[i] = 0.0f;
    if (stereo)
        for (int i = 0; i < m; i++)
            xr[i] = 0.0f;

    for (int k = 0; k < n; k++) {
        float d = fm_clampf((d0 + co[k] * dd) * (an ? kan_f(v, k) : 1.0f), 1e-6f, 0.45f);
        float id = 1.0f / d;
        float gl = gn, gr = gn;
        if (stereo && k > 0) {
            int pr = (k + 1) / 2;
            float a = c->ex[3 + 2 * pr], b = c->ex[4 + 2 * pr];
            gl = gn * ((k & 1) ? a : b);
            gr = gn * ((k & 1) ? b : a);
        }
        osc_add(wc, &wk, stereo, xl, xr, m, &v->o[k], d, id, w, gl, gr);
    }
    if (n > 1) {
        const float hk = c->ex[11] * (c->half ? 2.0f : 1.0f);
        knit_hp(xl, &v->o[12], &v->o[13], hk, m);
        if (stereo)
            knit_hp(xr, &v->o[14], &v->o[15], hk, m);
    }
}

static __attribute__((noinline)) void fl_wt_run(voice_t *v, float *xl, float *xr, int m, float pmul,
                                                float mod_t, float mod_s)
{
    const cfg_t *c = &v->c;
    int nf;
    const int8_t *base = SY_FAR(wt_tab)((int)c->ex[1], &nf);
    if (!base) {
        for (int i = 0; i < m; i++)
            xl[i] = 0.0f;
        if (c->stereo)
            for (int i = 0; i < m; i++)
                xr[i] = 0.0f;
        return;
    }
    const float scan = fm_clampf(c->ex[3] + mod_t, 0.0f, 1.0f);
    const float warp = fm_clampf(c->ex[4] + mod_s, 0.0f, 1.0f);
    const float pos = scan * (float)(nf - 1);
    const int fr = (int)fm_minf(fm_floorf(pos), (float)(nf - 2));
    const float fb = pos - (float)fr;
    const int8_t *ta = base + fr * WT_N, *tb = ta + WT_N;
    const int do_warp = warp > 0.001f;
    const int do_blend = fb > 1e-4f;
    const float bend = do_warp ? 0.5f + fm_minf(warp * 2.0f, 1.0f) * 0.42f : 0.5f;
    const float ka = do_warp ? 0.5f / bend : 1.0f, kb = do_warp ? 0.5f / (1.0f - bend) : 1.0f;
    const float rip = warp > 0.5f ? (warp - 0.5f) * 2.0f : 0.0f;
    const float d = fm_clampf(c->ex[0] * pmul * (c->drift ? kan_f(v, 0) : 1.0f), 1e-6f, 0.45f);
    const float md = rip > 0.001f ? fm_minf(d * (0.5f + 1.5f * rip), 0.45f) : 0.0f;
    const float rdep = rip * rip * 0.45f;
    float p = v->o[0], mp = v->o[1];

    if (!do_warp) {
        if (!do_blend) {
            for (int i = 0; i < m; i++) {
                p = step1(p, d);
                float s = p * (float)WT_N;
                int k = (int)s;
                float fa = s - (float)k;
                k &= WT_N - 1;
                xl[i] = ((float)ta[k] + ((float)ta[(k + 1) & (WT_N - 1)] - (float)ta[k]) * fa) * (1.0f / 128.0f);
            }
        } else {
            for (int i = 0; i < m; i++) {
                p = step1(p, d);
                float s = p * (float)WT_N;
                int k = (int)s;
                float fa = s - (float)k;
                k &= WT_N - 1;
                int k1 = (k + 1) & (WT_N - 1);
                float a = (float)ta[k] + ((float)ta[k1] - (float)ta[k]) * fa;
                float b = (float)tb[k] + ((float)tb[k1] - (float)tb[k]) * fa;
                xl[i] = (a + (b - a) * fb) * (1.0f / 128.0f);
            }
        }
    } else {
        for (int i = 0; i < m; i++) {
            p = step1(p, d);
            float q = p < bend ? p * ka : 0.5f + (p - bend) * kb;
            if (md > 0.0f) {
                mp = step1(mp, md);
                q = wrap1(q + rdep * sin_q7(mp));
            }
            float s = q * (float)WT_N;
            int k = (int)s;
            float fa = s - (float)k;
            k &= WT_N - 1;
            int k1 = (k + 1) & (WT_N - 1);
            float a = (float)ta[k] + ((float)ta[k1] - (float)ta[k]) * fa;
            if (do_blend) {
                float b = (float)tb[k] + ((float)tb[k1] - (float)tb[k]) * fa;
                a += (b - a) * fb;
            }
            xl[i] = a * (1.0f / 128.0f);
        }
    }
    v->o[0] = p;
    v->o[1] = mp;
    if (c->stereo) {
        float pr = v->o[2], dr = fm_clampf(c->ex[5] * pmul * (c->drift ? kan_f(v, 1) : 1.0f), 1e-6f, 0.45f);
        for (int i = 0; i < m; i++) {
            pr = step1(pr, dr);
            float q = do_warp ? (pr < bend ? pr * ka : 0.5f + (pr - bend) * kb) : pr;
            float s = q * (float)WT_N;
            int k = (int)s;
            float fa = s - (float)k;
            k &= WT_N - 1;
            int k1 = (k + 1) & (WT_N - 1);
            float a = (float)ta[k] + ((float)ta[k1] - (float)ta[k]) * fa;
            if (do_blend) {
                float b = (float)tb[k] + ((float)tb[k1] - (float)tb[k]) * fa;
                a += (b - a) * fb;
            }
            xr[i] = a * (1.0f / 128.0f);
        }
        v->o[2] = pr;
    }
}

static __attribute__((noinline)) void fl_fm_run(voice_t *v, float *xl, float *xr, int m, float pmul,
                                                float mod_t, float mod_s)
{
    const cfg_t *c = &v->c;
    const float depth = fm_clampf(c->ex[2] + mod_t, 0.0f, 1.0f);
    const float fbk = fm_clampf(c->ex[3] + mod_s, 0.0f, 1.0f);
    const float idx = depth * depth * 1.25f * c->ex[4];
    const float fb = fm_minf(fbk * 1.6f, 1.0f) * 0.36f;
    const float tine_amt = fbk > 0.6f && c->ex[5] < 0.45f ? (fbk - 0.6f) * 1.25f * c->ex[4] * v->o[7] : 0.0f;
    const float dc = fm_clampf(c->ex[0] * pmul * (c->drift ? kan_f(v, 0) : 1.0f), 1e-6f, 0.45f);
    const float dm = fm_clampf(c->ex[1] * pmul, 1e-6f, 0.45f);
    float cp = v->o[0], mp = v->o[1], fbv = v->o[2], tp = v->o[6], cpr = v->o[3];
    const float dcr = fm_clampf(c->ex[6] * pmul * (c->drift ? kan_f(v, 1) : 1.0f), 1e-6f, 0.45f);
    const float dt = c->ex[5];
    const int has_tine = tine_amt > 1e-4f;

    if (!c->stereo) {
        if (!has_tine) {
            for (int i = 0; i < m; i++) {
                mp = step1(mp, dm);
                cp = step1(cp, dc);
                fbv = sin_q7(mp + fbv * fb);
                xl[i] = sin_q7(cp + fbv * idx);
            }
        } else {
            for (int i = 0; i < m; i++) {
                mp = step1(mp, dm);
                cp = step1(cp, dc);
                tp = step1(tp, dt);
                fbv = sin_q7(mp + fbv * fb);
                xl[i] = sin_q7(cp + fbv * idx) + sin_q7(tp) * tine_amt;
            }
        }
    } else {
        for (int i = 0; i < m; i++) {
            mp = step1(mp, dm);
            cp = step1(cp, dc);
            cpr = step1(cpr, dcr);
            fbv = sin_q7(mp + fbv * fb);
            float tn = 0.0f;
            if (has_tine) {
                tp = step1(tp, dt);
                tn = sin_q7(tp) * tine_amt;
            }
            xl[i] = sin_q7(cp + fbv * idx) + tn;
            xr[i] = sin_q7(cpr + fbv * idx) + tn;
        }
    }
    v->o[0] = cp;
    v->o[1] = mp;
    v->o[2] = fbv;
    v->o[3] = cpr;
    v->o[6] = tp;
    v->o[7] = fm_flush(v->o[7] * 0.945f); /* crisp ~50 ms DX7 14:1 tine attack decay */
}

static __attribute__((noinline)) void fl_chord_run(voice_t *v, float *xl, float *xr, int m, float pmul,
                                                   float mod_s)
{
    const cfg_t *c = &v->c;
    const float sh = fm_clampf(c->ex[4] + mod_s, 0.0f, 1.0f);
    const int stereo = c->stereo;
    sawp_t wk = {0.0f, 0.0f, 0.0f, 0.0f};
    const int wc = wave_class(sh, &wk);
    for (int i = 0; i < m; i++)
        xl[i] = 0.0f;
    if (stereo)
        for (int i = 0; i < m; i++)
            xr[i] = 0.0f;
    for (int k = 0; k < 4; k++) {
        float d = fm_clampf(c->ex[k] * pmul * (c->drift ? kan_f(v, k) : 1.0f), 1e-6f, 0.45f);
        float id = 1.0f / d;
        float gl = stereo ? c->ex[8 + k] : 0.36f, gr = stereo ? c->ex[12 + k] : 0.36f;
        osc_add(wc, &wk, stereo, xl, xr, m, &v->o[k], d, id, sh, gl, gr);
    }
}

static __attribute__((noinline)) void fl_modal_run(voice_t *v, float *xl, float *xr, int m, float mod_t)
{
    const cfg_t *c = &v->c;
    const int mat = (int)c->ex[0], stereo = c->stereo;
    const float bright = fm_clampf(c->ex[1] + mod_t, 0.0f, 1.0f);

    if (mat == FL_MAT_STRING || mat == FL_MAT_PIPE) {
        if (v->mod_slot >= FL_MOD_SLOTS) {
            for (int i = 0; i < m; i++)
                xl[i] = 0.0f;
            if (stereo)
                for (int i = 0; i < m; i++)
                    xr[i] = 0.0f;
            return;
        }
        int16_t *buf = fl_mod_buf[v->mod_slot];
        const float period = c->ex[3], fb = c->ex[4], lpk = fm_clampf(0.12f + bright * 0.80f, 0.08f, 0.95f);
        const int ip = (int)period;
        const float frac = period - (float)ip;
        int wp = (int)v->o[9];
        float lp = v->o[10], ex_e = v->o[8];
        const int is_pipe = mat == FL_MAT_PIPE;

        if (v->o[12] > 0.5f) { /* pluck/strike burst seeded into waveguide */
            v->o[12] = 0.0f;
            float nlp = 0.0f;
            for (int k = 0; k < ip && k < FL_MOD_LEN; k++) {
                float r = frand(&v->rng) * (0.4f + 0.6f * v->vel);
                nlp += (r - nlp) * (0.15f + 0.82f * bright);
                int idx = (wp - k - 1 + FL_MOD_LEN) % FL_MOD_LEN;
                float cur = (float)buf[idx] * (1.0f / 16384.0f) * 0.45f + nlp * (is_pipe ? 0.60f : 0.85f);
                buf[idx] = (int16_t)fm_clampf(cur * 16384.0f, -32760.0f, 32760.0f);
            }
        }
        for (int i = 0; i < m; i++) {
            int r0 = wp - ip;
            if (r0 < 0)
                r0 += FL_MOD_LEN;
            int r1 = r0 - 1;
            if (r1 < 0)
                r1 += FL_MOD_LEN;
            float y = ((float)buf[r0] * (1.0f - frac) + (float)buf[r1] * frac) * (1.0f / 16384.0f);
            lp += (y - lp) * lpk;
            float next = lp * fb;
            if (is_pipe) {
                float breath = frand(&v->rng) * (0.08f + 0.18f * bright) * (v->held ? 0.75f : ex_e);
                next = soft3((-next + breath) * 1.18f) * 0.94f;
            }
            ex_e *= 0.992f;
            buf[wp] = (int16_t)fm_clampf(next * 16384.0f, -32760.0f, 32760.0f);
            xl[i] = y;
            if (stereo) {
                int rs = wp - (ip > 12 ? ip - 7 : ip / 2);
                if (rs < 0)
                    rs += FL_MOD_LEN;
                xr[i] = y * (1.0f - c->width * 0.5f) + ((float)buf[rs] * (1.0f / 16384.0f)) * (c->width * 0.5f);
            }
            if (++wp >= FL_MOD_LEN)
                wp = 0;
        }
        v->o[9] = (float)wp;
        v->o[10] = fm_flush(lp);
        v->o[8] = fm_flush(ex_e);
    } else {
        /* 4-mode resonant bank (marimba, glass, bell, drum) */
        float ex_e = v->o[8], ex_lp = v->o[10];
        const float ex_k = 0.12f + 0.85f * bright;
        const float ex_dec = mat == FL_MAT_DRUM ? 0.94f : 0.965f;
        const float sp = c->width;
        float y1[4], y2[4];
        for (int k = 0; k < 4; k++) {
            y1[k] = v->o[k * 2];
            y2[k] = v->o[k * 2 + 1];
        }
        for (int i = 0; i < m; i++) {
            float imp = 0.0f, sum_e = 0.0f, sum_o = 0.0f;
            if (ex_e > 1e-4f) {
                ex_lp += (frand(&v->rng) - ex_lp) * ex_k;
                imp = ex_lp * ex_e * (0.4f + 0.6f * v->vel);
                ex_e *= ex_dec;
            }
            for (int k = 0; k < 4; k++) {
                float yn = c->ex[4 + k] * y1[k] - c->ex[8 + k] * y2[k] + imp * c->ex[12 + k];
                y2[k] = y1[k];
                y1[k] = yn;
                if (k & 1)
                    sum_o += yn;
                else
                    sum_e += yn;
            }
            if (stereo) {
                xl[i] = soft3((sum_e + (1.0f - sp) * sum_o) * 0.55f);
                xr[i] = soft3((sum_o + (1.0f - sp) * sum_e) * 0.55f);
            } else {
                xl[i] = soft3((sum_e + sum_o) * 0.5f);
            }
        }
        for (int k = 0; k < 4; k++) {
            v->o[k * 2] = fm_flush(y1[k]);
            v->o[k * 2 + 1] = fm_flush(y2[k]);
        }
        v->o[8] = fm_flush(ex_e);
        v->o[10] = fm_flush(ex_lp);
    }
}

static void slc_bounds(const smp_t *sm, int ns, int k, int32_t *s0, int32_t *e)
{
    *s0 = (int32_t)((uint32_t)k * sm->n / (uint32_t)ns);
    *e = (int32_t)((uint32_t)(k + 1) * sm->n / (uint32_t)ns);
    if (*e < *s0 + 32)
        *e = *s0 + 32;
}

/* Custom slice k's bounds: looked up in the track's points (smp_pts) only as a slice starts (or when none are kept yet),
 * then kept in o[13] o[14], so an edit, an undo or a steal does not move what sounds. Even slices are worked out as ever */
static void fl_slice_bounds(voice_t *v, const smp_t *sm, int ns, int k, int start, int32_t *s0, int32_t *e)
{
    if (v->c.ex[7] != (float)FSM_SLICEC) {
        slc_bounds(sm, ns, k, s0, e);
        return;
    }
    if (start || v->o[14] <= 0.0f) {
        const uint8_t *own = synth_cuts[v->steal_phase ? NTRK : v->trk];   /* (stolen: no track's points, not the thief's) */
        const smp_pts_t pt = smp_pts(sm, own, smp_from(sm, own));
        v->o[13] = (float)smp_cut_at(pt, sm->n, ns, k);
        v->o[14] = (float)smp_cut_at(pt, sm->n, ns, k + 1);
    }
    *s0 = (int32_t)v->o[13];
    *e = (int32_t)v->o[14];
    if (*e < *s0 + 32)
        *e = *s0 + 32;
}

static __attribute__((noinline)) void fl_sample_run(voice_t *v, float *xl, float *xr, int m, float pmul)
{
    const cfg_t *c = &v->c;
    const smp_t *sm = smp_get((int)c->ex[6]);
    const int mode = (int)c->ex[7];
    const float inc = fm_clampf(c->ex[0] * pmul, 0.01f, 8.0f);
    smp_cache_t *ca = &smp_vc[v->vi % NVOICE];
    int i = 0;

    if (!sm || c->ex[0] <= 0.0f || v->o[3] > 0.5f) {
        for (i = 0; i < m; i++)
            xl[i] = 0.0f;
        if (c->stereo)
            for (i = 0; i < m; i++)
                xr[i] = 0.0f;
        v->o[3] = 1.0f;
        v->amp.stage = ENV_OFF;
        v->amp.level = 0.0f;
        return;
    }

    if (fl_is_slice(mode)) {
        const int newnote = v->o[4] < 0.5f || v->o[15] != (float)(v->note + 1);
        const int ns = mode == FSM_SLICEC && newnote ? fl_custom_count(v, sm) : (int)c->ex[1];   /* (a new note's slice is by the
                                                  * points now, not as the chunk saw them) */
        int d = ((int)v->note - (int)c->ex[2]) % ns;
        int want = d < 0 ? d + ns : d;
        int cur = (int)v->o[2];
        int32_t pos = (int32_t)v->o[0], s0 = 0, e = 0;
        float fr = v->o[1], fin = v->o[5];
        if (mode == FSM_SLICEC && v->o[4] > 0.5f && v->o[14] > 0.0f && v->o[15] == (float)(v->note + 1))
            want = cur;   /* the points' count moved under a held note: its slice stays */
        if (v->o[4] < 0.5f || cur != want) {
            v->o[4] = 1.0f;
            cur = want;
            fl_slice_bounds(v, sm, ns, cur, 1, &s0, &e);
            pos = s0;
            fr = 0.0f;
            fin = 0.0f;
        } else {
            fl_slice_bounds(v, sm, ns, cur, 0, &s0, &e);
        }
        if (pos >= e) {
            for (i = 0; i < m; i++)
                xl[i] = 0.0f;
            v->o[3] = 1.0f;
            v->amp.stage = ENV_OFF;
            v->amp.level = 0.0f;
        } else {
            float lo = ((float)(e - pos) - fr) * c->ex[3];
            int k = smp_play(ca, sm, &pos, &fr, inc, 1, s0, e, xl, m);
            for (int j = 0; j < k; j++) {
                float g = fm_minf(fm_minf((fin + (float)j) * (1.0f / 32.0f), lo - (float)j * (1.0f / 96.0f)), 1.0f);
                xl[j] *= fm_maxf(g, 0.0f);
            }
            fin = fm_minf(fin + (float)k, 32.0f);
            for (int j = k; j < m; j++)
                xl[j] = 0.0f;
            if (k < m || pos >= e) {
                v->o[3] = 1.0f;
                v->amp.stage = ENV_OFF;
                v->amp.level = 0.0f;
            }
        }
        v->o[0] = (float)pos;
        v->o[1] = fr;
        v->o[2] = (float)cur;
        v->o[5] = fin;
        v->o[15] = (float)(v->note + 1);
        return;
    }

    if (mode == FSM_GRAIN) {
        /* Dual overlapping Hann-windowed grain cloud */
        const float glen = c->ex[5], inv_g = 1.0f / glen, n = (float)sm->n;
        const float center = c->ex[1];
        const float spray = (0.04f + 0.25f * c->width) * n;
        float gph[2] = {v->o[4], v->o[12]};
        int32_t gpos[2] = {(int32_t)v->o[0], (int32_t)v->o[8]};
        float gfr[2] = {v->o[1], v->o[9]};
        float tmp[SUB];

        if (v->o[5] < 0.5f) {
            v->o[5] = 1.0f;
            gph[0] = 0.0f;
            gph[1] = 0.5f;
            gpos[0] = gpos[1] = (int32_t)center;
            gfr[0] = gfr[1] = 0.0f;
        }
        for (i = 0; i < m; i++)
            xl[i] = 0.0f;
        if (c->stereo)
            for (i = 0; i < m; i++)
                xr[i] = 0.0f;
        for (int g = 0; g < 2; g++) {
            int rem = m, at = 0;
            while (rem > 0) {
                if (gph[g] >= 1.0f) {
                    gph[g] -= 1.0f;
                    float np = fm_clampf(center + frand(&v->rng) * spray, 0.0f, fm_maxf(n - 64.0f, 0.0f));
                    gpos[g] = (int32_t)np;
                    gfr[g] = 0.0f;
                }
                int k = smp_play(g ? &smp_vg[v->vi % NVOICE] : ca, sm, &gpos[g], &gfr[g], inc, 1, 0, (int32_t)sm->n, tmp, rem);
                for (int j = 0; j < k; j++) {
                    float hs = sin_q7(gph[g] * 0.5f);   /* Hann window as sin^2(pi p): no cosine per grain per sample */
                    float s = tmp[j] * (hs * hs) * 0.9f;
                    if (c->stereo) {
                        xl[at + j] += s * (g == 0 ? 0.85f : 0.45f);
                        xr[at + j] += s * (g == 0 ? 0.45f : 0.85f);
                    } else {
                        xl[at + j] += s;
                    }
                    gph[g] += inv_g;
                }
                if (k < rem) {
                    gpos[g] = (int32_t)center;
                    gfr[g] = 0.0f;
                    gph[g] = 1.0f;
                }
                at += k;
                rem -= k;
                if (k == 0)
                    break;
            }
        }
        v->o[0] = (float)gpos[0];
        v->o[1] = gfr[0];
        v->o[4] = gph[0];
        v->o[8] = (float)gpos[1];
        v->o[9] = gfr[1];
        v->o[12] = gph[1];
        return;
    }

    /* One-shot / Loop / Reverse */
    {
        const int32_t s0 = (int32_t)c->ex[1], s1 = (int32_t)c->ex[2], ls = (int32_t)c->ex[3], le = (int32_t)c->ex[4];
        int32_t pos = (int32_t)v->o[0], dir = v->o[2] < 0.0f ? -1 : 1;
        float fr = v->o[1];
        int done = 0, turns = 0;
        int32_t xf = le - ls >= 64 ? (int32_t)fm_minf((float)sm->rate * 0.008f, (float)(le - ls) * 0.25f) : 0;

        if (v->o[7] > 0.5f && (mode != FSM_LOOP || xf <= 0 || pos < le - xf || pos >= le))
            smp_xf_free(v);
        if (v->o[4] < 0.5f) {
            v->o[4] = 1.0f;
            pos = mode == FSM_REV ? s1 - 1 : s0;
            fr = 0.0f;
            dir = mode == FSM_REV ? -1 : 1;
        }
        while (!done && i < m) {
            int32_t lo = s0, hi = s1;
            if (mode == FSM_LOOP && v->o[7] < 0.5f && xf > 0 && pos >= le - xf && pos < le &&
                !smp_xf_begin(v, pos, fr, ls, le, xf))
                xf = 0;
            if (mode == FSM_LOOP && v->o[7] > 0.5f) {
                i += smp_xfade(v, sm, &pos, &fr, inc, ls, le, xf, xl + i, m - i);
                continue;
            }
            if (mode == FSM_LOOP) {
                hi = xf > 0 && pos < le - xf ? le - xf : le;
                lo = pos >= ls ? ls : s0;
            }
            {
                int i0 = i;
                float p0 = (float)pos + (dir > 0 ? fr : -fr);
                i += smp_play(ca, sm, &pos, &fr, inc, dir, lo, hi, xl + i, m - i);
                if (mode != FSM_LOOP) {
                    float rem = dir > 0 ? (float)s1 - p0 : p0 - (float)s0;
                    if (rem - inc * (float)(i - i0) < 64.0f)
                        for (int j = i0; j < i; j++, rem -= inc)
                            if (rem < 64.0f)
                                xl[j] *= fm_maxf(rem, 0.0f) * (1.0f / 64.0f);
                }
            }
            if (i >= m)
                break;
            if (mode != FSM_LOOP || le - ls < 2 || ++turns > 4)
                done = 1;
            else if (xf > 0 && pos >= le - xf && pos < le) {
                if (!smp_xf_begin(v, pos, fr, ls, le, xf))
                    xf = 0;
            } else
                pos = ls + (pos - le) % (le - ls);
        }
        if (done) {
            for (; i < m; i++)
                xl[i] = 0.0f;
            v->o[3] = 1.0f;
            v->amp.stage = ENV_OFF;
            v->amp.level = 0.0f;
        }
        v->o[0] = (float)pos;
        v->o[1] = fr;
        v->o[2] = (float)dir;
    }
}

/* ------------------------------------------- EG_FLORA unified voice engine --- */
static __attribute__((noinline)) void fl_g2_run(voice_t *v, float *xl, float *xr, int m, float pmul, float g2l)
{
    const cfg_t *c = &v->c;
    const int stereo = c->stereo;
    if (c->g2_mode == FG2_NOISE) {
        const float col = fm_clampf((c->g2_tune + 24.0f) * (1.0f / 48.0f), 0.0f, 1.0f);
        const float lpk = 0.04f + 0.90f * col;
        const int hp = col > 0.65f;
        const float burst = c->g2_shape;
        const float dec = 1.0f - (0.0005f + 0.008f * burst);
        float nz = v->o2_nz, ev = v->o2_env;
        for (int i = 0; i < m; i++) {
            float r = frand(&v->rng);
            nz += (r - nz) * lpk;
            float s = hp ? (r - nz) * 1.4f : nz;
            float g = g2l * (1.0f - burst + burst * ev * 1.8f) * 0.65f;
            ev *= dec;
            xl[i] += s * g;
            if (stereo)
                xr[i] += s * g;
        }
        v->o2_nz = fm_flush(nz);
        v->o2_env = fm_flush(ev);
    } else {
        float d2 = fm_clampf(c->ex[16] * pmul * (c->drift ? kan_f(v, 7) : 1.0f), 1e-6f, 0.45f);
        float id2 = 1.0f / d2, p2 = v->o2_ph;
        const float sh = c->g2_shape;
        if (c->g2_mode == FG2_XMOD) {
            const int xtype = sh < 0.33f ? 0 : sh < 0.67f ? 1 : 2;
            if (xtype == 2) {
                /* True Prophet-5 / Oberheim Oscillator Hard Sync: master wraps reset slave */
                const float dm = fm_clampf(c->freq * INV_SR * pmul * (c->drift ? kan_f(v, 0) : 1.0f), 1e-6f, 0.45f);
                const float ds = fm_clampf(d2 * fm_exp2f(g2l * 2.5f), dm, 0.45f);
                const float ids = 1.0f / ds, ratio = ds / dm;
                const float dry = 1.0f - 0.55f * g2l, wet = 0.78f * g2l;
                float pm = v->o2_nz;
                for (int i = 0; i < m; i++) {
                    pm += dm;
                    if (pm >= 1.0f) {
                        pm -= 1.0f;
                        p2 = pm * ratio;
                        p2 -= fm_floorf(p2);
                    } else {
                        p2 = step1(p2, ds);
                    }
                    float sy = 2.0f * p2 - 1.0f;
                    if (near_wrap(p2, ds))
                        sy -= blep(p2, ds, ids);
                    xl[i] = xl[i] * dry + sy * wet;
                    if (stereo)
                        xr[i] = xr[i] * dry + sy * wet;
                }
                v->o2_nz = pm;
            } else {
                for (int i = 0; i < m; i++) {
                    p2 = step1(p2, d2);
                    float mo = sin_q7(p2);
                    if (xtype == 0) {
                        float k = 1.0f - g2l + g2l * mo * 1.45f;
                        xl[i] *= k;
                        if (stereo)
                            xr[i] *= k;
                    } else {
                        float k = 1.0f + g2l * 1.8f * mo;
                        xl[i] = soft3(xl[i] * k);
                        if (stereo)
                            xr[i] = soft3(xr[i] * k);
                    }
                }
            }
        } else if (c->g2_mode == FG2_CHIP) {
            /* Hard Digital Chiptunes: 0..31 NES 4-bit tri, 32..63 GB 12.5-25% pulse, 64..95 SID LFSR, 96..127 bit-quantizer */
            if (sh < 0.25f) {
                const float g = g2l * 0.90f;
                for (int i = 0; i < m; i++) {
                    p2 = step1(p2, d2);
                    float tri = p2 < 0.5f ? 4.0f * p2 - 1.0f : 3.0f - 4.0f * p2;
                    float s = fm_floorf(tri * 7.5f + 0.5f) * (1.0f / 7.5f) * g;
                    xl[i] += s;
                    if (stereo)
                        xr[i] += s;
                }
            } else if (sh < 0.50f) {
                const float duty = 0.125f + (sh - 0.25f) * 0.5f;
                const float g = g2l * 0.72f;
                for (int i = 0; i < m; i++) {
                    p2 = step1(p2, d2);
                    float s = (p2 < duty ? 1.0f : -1.0f) * g;
                    xl[i] += s;
                    if (stereo)
                        xr[i] += s;
                }
            } else if (sh < 0.75f) {
                const float dclk = fm_minf(d2 * 8.0f, 0.49f);
                const float g = g2l * 0.62f;
                float hold = v->o2_nz;
                uint32_t lfsr = (v->rng & 0x7Fu) ? (v->rng & 0x7Fu) : 0x5Au;
                for (int i = 0; i < m; i++) {
                    p2 += dclk;
                    if (p2 >= 1.0f) {
                        p2 -= 1.0f;
                        uint32_t bit = ((lfsr >> 6) ^ (lfsr >> 5)) & 1u;
                        lfsr = ((lfsr << 1) | bit) & 0x7Fu;
                        hold = (lfsr & 1u) ? 1.0f : -1.0f;
                    }
                    float s = hold * g;
                    xl[i] += s;
                    if (stereo)
                        xr[i] += s;
                }
                v->rng = (v->rng & ~0x7Fu) | lfsr;
                v->o2_nz = hold;
            } else {
                /* Raw 4-bit/8-bit digital quantizer & rate decimator on Gen 1 */
                const float levels = 3.0f + (1.0f - g2l) * 13.0f;
                const float inv_l = 1.0f / levels;
                const float rate = fm_clampf(1.0f / (1.0f + fm_maxf(0.0f, 24.0f - c->g2_tune) * 0.45f), 0.04f, 1.0f);
                float hl = v->o2_nz, hr = v->o2_env;
                for (int i = 0; i < m; i++) {
                    p2 += rate;
                    if (p2 >= 1.0f) {
                        p2 -= 1.0f;
                        hl = fm_floorf(fm_clampf(xl[i], -1.0f, 1.0f) * levels + 0.5f) * inv_l;
                        if (stereo)
                            hr = fm_floorf(fm_clampf(xr[i], -1.0f, 1.0f) * levels + 0.5f) * inv_l;
                    }
                    xl[i] += (hl - xl[i]) * g2l;
                    if (stereo)
                        xr[i] += (hr - xr[i]) * g2l;
                }
                v->o2_nz = fm_flush(hl);
                v->o2_env = fm_flush(hr);
            }
        } else {
            const float w2 = c->g2_mode == FG2_SUB ? (sh < 0.25f ? 0.0f : sh < 0.5f ? 0.25f : sh < 0.75f ? 0.75f : 0.90f) : sh;
            const float g = g2l * 0.85f;
            sawp_t k2 = {0.0f, 0.0f, 0.0f, 0.0f};
            const int wc2 = wave_class(w2, &k2);
            SY_FAR(osc_add)(wc2, &k2, stereo, xl, xr, m, &p2, d2, id2, w2, g, g);
        }
        v->o2_ph = p2;
    }
}

static __attribute__((noinline)) void fl_sub_shape(voice_t *v, float *xl, float *xr, int m, float pmul, float sh)
{
    const cfg_t *c = &v->c;
    if (c->sub_lvl > 0.002f) {
        float ds = fm_clampf(c->ex[17] * pmul * (c->drift ? kan_f(v, 8) : 1.0f), 1e-6f, 0.45f);
        float ids = 1.0f / ds, ps = v->sub_ph;
        const float gs = c->sub_lvl * 0.75f;
        const int sw = c->sub_wave, stereo = c->stereo;
        sawp_t ks = saw_pulse_k(sw == KS_LOW_PULSE ? 0.25f : 0.5f, 1.0f);
        if (sw == KS_SINE) {
            for (int i = 0; i < m; i++) {
                ps = step1(ps, ds);
                float s = sin_q7(ps) * gs;
                xl[i] += s;
                if (stereo)
                    xr[i] += s;
            }
        } else {
            for (int i = 0; i < m; i++) {
                ps = step1(ps, ds);
                float s = saw_pulse(ps, ds, ids, ks) * gs;
                xl[i] += s;
                if (stereo)
                    xr[i] += s;
            }
        }
        v->sub_ph = ps;
    }
    if (sh > 0.005f) {
        const int chs = c->stereo ? 2 : 1;
        if (sh <= 0.5f) {
            const float d = sh * 2.0f, g = 1.0f + 2.8f * d, inv = 1.0f / (1.0f + 0.8f * d);
            for (int ch = 0; ch < chs; ch++) {
                float *x = ch ? xr : xl;
                for (int i = 0; i < m; i++)
                    x[i] = soft3((x[i] + 0.08f * d) * g) * inv;
            }
        } else {
            const float fd = (sh - 0.5f) * 2.0f;
            const float fg = 0.28f + 0.72f * fd;
            for (int ch = 0; ch < chs; ch++) {
                float *x = ch ? xr : xl;
                for (int i = 0; i < m; i++) {
                    float drv = soft3((x[i] + 0.08f) * 3.8f) * (1.0f / 1.8f);
                    float fld = sin_q7(x[i] * fg);
                    x[i] = drv + (fld - drv) * fd;
                }
            }
        }
    }
    if (c->drift) {
        const float a = (float)c->drift * (1.0f / 127.0f), g1 = 1.0f - 0.2f * a, g = c->half ? g1 * (2.0f - g1) : g1,
                    dv = 0.25f + 0.2f * a, og = 1.0f / dv;
        for (int ch = 0; ch < (c->stereo ? 2 : 1); ch++) {
            float *x = ch ? xr : xl, y = v->kan_lp[ch];
            for (int i = 0; i < m; i++) {
                y += (x[i] - y) * g;
                x[i] = y + (soft3(y * dv) * og - y) * a;
            }
            v->kan_lp[ch] = fm_flush(y);
        }
    }
}

static void flora_run(voice_t *v, float *xl, float *xr, int m)
{
    const cfg_t *c = &v->c;
    const float em = c->env_mod * v->flt.level; /* bipolar env>mod (-1..+1) */
    const float pmul = (c->env_dst == FMD_PITCH && em != 0.0f ? fm_exp2f(em * 2.0f) : 1.0f) *   /* +-24 st */
                       (c->half ? 2.0f : 1.0f);   /* (a half-rate voice's phases step twice as far) */
    const float mod_t = c->env_dst == FMD_TIMBRE ? em : 0.0f;
    const float mod_s = c->env_dst == FMD_SHAPE ? em : 0.0f;
    const float mod_g2 = c->env_dst == FMD_GEN2 ? em : 0.0f;

    switch (c->src) {
    case FL_WT: SY_FAR(fl_wt_run)(v, xl, xr, m, pmul, mod_t, mod_s); break;
    case FL_FM: SY_FAR(fl_fm_run)(v, xl, xr, m, pmul, mod_t, mod_s); break;
    case FL_CHORD: SY_FAR(fl_chord_run)(v, xl, xr, m, pmul, mod_s); break;
    case FL_MODAL: fl_modal_run(v, xl, xr, m, mod_t); break;
    case FL_SAMPLE: fl_sample_run(v, xl, xr, m, pmul); break;
    default: SY_FAR(fl_analog_run)(v, xl, xr, m, pmul, mod_t, mod_s); break;
    }

    {
        const float g2l = fm_clampf(c->g2_lvl + mod_g2, 0.0f, 1.0f);
        if (c->g2_mode != FG2_OFF && g2l > 0.002f)
            fl_g2_run(v, xl, xr, m, pmul, g2l);
    }
    {
        const float sh = fm_clampf(c->shaper + (c->env_dst == FMD_SHAPE ? em * 0.5f : 0.0f), 0.0f, 1.0f);
        if (c->sub_lvl > 0.002f || sh > 0.005f || c->drift)
            fl_sub_shape(v, xl, xr, m, pmul, sh);
    }
}

static void flora_chunk(voice_t *v)
{
    cfg_t *c = &v->c;
    if (c->drift)
        for (int j = 0; j < 2; j++)
            v->kan_w[j] += -v->kan_w[j] * (j ? 0.005f : 0.003f) + frand(&v->rng) * (j ? 0.17f : 0.134f);
    if (c->src == FL_FM)
        v->o[7] *= 0.994f; /* tine decay ~0.25 s */
    if (c->src == FL_ANALOG) {
        float depth = c->ex[2] < 1.5f ? c->e[2] * 12.0f : 0.0f;
        if (depth <= 0.0f) {
            c->ex[13] = 1.0f;
        } else {
            if ((v->nchunk & 255) == 0)
                v->o[11] = frand(&v->rng) * depth;
            v->o[10] += (v->o[11] - v->o[10]) * 0.01f;
            c->ex[13] = fm_exp2f(v->o[10] * (1.0f / 1200.0f));
        }
    }
}

/* ------------------------------------------------------------ the voice --- */
static inline int v_sounding(const voice_t *v) { return v->amp.stage != ENV_OFF || v->steal_phase != 0; }
static float porta_ms(int glide_ms, int porta) { return glide_ms > 0 ? (float)glide_ms : (float)(porta * porta) * 0.125f; }

static uint8_t trk_sgen[NTRK], voice_sgen[NVOICE];
void synth_sound_new(int trk)
{
    if (trk >= 0 && trk < NTRK)
        trk_sgen[trk]++;
}
static int sound_new(const voice_t *v) { return v->trk < NTRK && voice_sgen[v->vi % NVOICE] != trk_sgen[v->trk]; }

static int needs_mod_slot(const synth_t *s, int trk)
{
    return P(s, trk, TP_ENGINE) == EG_FLORA && P(s, trk, TP_E1) == FL_MODAL &&
           (P(s, trk, TP_E2) == FL_MAT_STRING || P(s, trk, TP_E2) == FL_MAT_PIPE);
}
static int mod_holds(const voice_t *v, int j)
{
    return (v_sounding(v) && v->mod_slot == j) || (v->steal_phase == 1 && v->mod_slot_pend == j);
}
static int mod_find(const synth_t *s, int trk)
{
    int i, n = 0, best = -1, own = 0;
    float quiet = 1e9f;
    uint32_t oldest = 0xFFFFFFFFu;
    for (i = 0; i < NVOICE; i++)
        n += (v_sounding(&s->v[i]) && s->v[i].mod_slot < FL_MOD_SLOTS) ||
             (s->v[i].steal_phase == 1 && s->v[i].mod_slot_pend < FL_MOD_SLOTS);
    if (n < FL_MOD_SLOTS)
        return -1;
    for (i = 0; i < NVOICE; i++) {
        const voice_t *v = &s->v[i];
        if (!v_sounding(v) || v->mod_slot >= FL_MOD_SLOTS || v->steal_phase == 1)
            continue;
        if (v->amp.stage == ENV_RELEASE && v->amp.level < quiet) {
            quiet = v->amp.level;
            best = i;
        }
    }
    if (best >= 0)
        return best;
    for (i = 0; i < NVOICE; i++) {
        const voice_t *v = &s->v[i];
        int mine = v->trk == trk;
        if (!v_sounding(v) || v->mod_slot >= FL_MOD_SLOTS || v->steal_phase == 1 || (own && !mine))
            continue;
        if ((mine && !own) || v->age < oldest) {
            oldest = v->age;
            best = i;
            own = mine;
        }
    }
    return best;
}
static void mod_reserve(synth_t *s, int vi, int trk)
{
    voice_t *v = &s->v[vi];
    v->mod_slot_pend = FL_MOD_NONE;
    if (!needs_mod_slot(s, trk))
        return;
    if (v_sounding(v) && v->mod_slot < FL_MOD_SLOTS) {
        v->mod_slot_pend = v->mod_slot;
        return;
    }
    for (int j = 0; j < FL_MOD_SLOTS; j++) {
        int used = 0;
        for (int i = 0; i < NVOICE && !used; i++)
            used = i != vi && mod_holds(&s->v[i], j);
        if (!used) {
            v->mod_slot_pend = (uint8_t)j;
            return;
        }
    }
}

static void voice_start(synth_t *s, voice_t *v, int note, int vel, int glide_ms, uint32_t tag, int held, int in_render)
{
    trk_t *t = &s->t[v->trk];
    float ms = porta_ms(glide_ms, P(s, v->trk, TP_PORTA));
    int src = P(s, v->trk, TP_E1) % NFL_SRC;
    v->pend_note = 0;
    v->mod_slot = v->mod_slot_pend;
    v->cost_m = t->cost_m;
    v->engine = EG_FLORA;
    if (src != v->src_cur || !v_sounding(v) || sound_new(v)) {
        v->src_cur = (uint8_t)src;
        v->c.src = (uint8_t)src;
        for (int i = 0; i < 16; i++)
            v->c.ex[i] = 0.0f;
        if (src == FL_ANALOG) {
            int un = P(s, v->trk, TP_E4);
            v->c.ex[2] = (float)(un < 1 ? 1 : un > KNIT_MAX ? KNIT_MAX : un);
        }
        flora_init(v);
        voice_sgen[v->vi % NVOICE] = v->trk < NTRK ? trk_sgen[v->trk] : 0;
    } else {
        flora_retrigger(v);
    }
    v->note = (uint8_t)note;
    v->tag = tag;
    v->vel = (float)vel * (1.0f / 127.0f);
    v->held = (uint8_t)held;
    v->pitch = (float)note;
    v->pitch_cur = (ms > 0.5f && t->last_pitch > 0.0f) ? t->last_pitch : v->pitch;
    v->glide_k = ms > 0.5f ? 1.0f - fm_expf(-(float)SY_CHUNK * 1000.0f / (ms * SY_SR)) : 1.0f;
    if (!in_render)
        v->age = s->counter++;
    v->amp.stage = ENV_ATTACK;
    v->flt.stage = ENV_ATTACK;
    v->me[0].stage = v->me[1].stage = ENV_ATTACK;
    v->me[0].level = v->me[1].level = 0.0f;
    v->tsec = 0.0f;
    if (!in_render) {
        t->last_pitch = v->pitch;
        v->un_cap = KNIT_MAX;                         /* (synth_prepare's budget replaces it before the first chunk) */
    }
    v->fresh = 1;
    vcache_reset(&v_cache[v->vi % NVOICE]);
}

static int analog_saws(const synth_t *s, int trk)
{
    if (P(s, trk, TP_E1) != FL_ANALOG)
        return 0;
    int n = P(s, trk, TP_E4);
    return (n < 1 ? 1 : n > KNIT_MAX ? KNIT_MAX : n) + (P2(s, trk, TP_O2WAVE) == FG2_ANALOG && P(s, trk, TP_X2) > 0);
}
static int analog_find(const synth_t *s, int trk)
{
    int i, saws = 0, best = -1;
    float quiet = 1e9f;
    int add = analog_saws(s, trk);
    if (add <= 2)
        return -1;
    for (i = 0; i < NVOICE; i++)
        if (v_sounding(&s->v[i]) && s->v[i].trk < NTRK)
            saws += analog_saws(s, s->v[i].trk);
    if (saws + add <= KNIT_SAWS)
        return -1;
    for (i = 0; i < NVOICE; i++) {
        const voice_t *v = &s->v[i];
        if (!v_sounding(v) || v->steal_phase == 1 || v->amp.stage != ENV_RELEASE)
            continue;
        if (v->amp.level < quiet) {
            quiet = v->amp.level;
            best = i;
        }
    }
    return best;
}

#define LOAD_ADMIT 80.0f
#define LOAD_SHARE 0.6f
void synth_load_hint(synth_t *s, uint32_t pct) { s->load_pred = (float)pct; }
static float load_add(const synth_t *s, int trk) { return s->t[trk].cost_m * (100.0f / 544.0f) * LOAD_SHARE; }

#ifndef PLAT_HOST
#define COST_TICKS_UNIT 5.98f
static int cost_units(float ticks, int fresh)    /* a measured voice's clock ticks a sample, in synth_voice_cost's units */
{
    int u = (int)(ticks * (1.0f / COST_TICKS_UNIT) + 0.5f) + fresh;
    return u < 1 ? 1 : u > 40 ? 40 : u;
}
#endif
static int units_of(int src, int un, int g2, int sub)   /* a voice by its sound: the host's, a track not yet measured */
{
    un = un < 1 ? 1 : un > KNIT_MAX ? KNIT_MAX : un;
    return (src == FL_ANALOG ? 3 + un : src == FL_CHORD ? 6 : 4) + (g2 != 0) + (sub != 0);
}
static int trk_units(const synth_t *s, int trk)  /* what a note of the track adds */
{
#ifndef PLAT_HOST
    if (s->t[trk].cost_m > 0.0f)
        return cost_units(s->t[trk].cost_m, 0);
#endif
    return units_of(P(s, trk, TP_E1) % NFL_SRC, P(s, trk, TP_E4),
                    P2(s, trk, TP_O2WAVE) % NFG2 != FG2_OFF && P(s, trk, TP_X2) > 0, P(s, trk, TP_X3) > 0);
}
static void units_track(synth_t *s)
{
    for (int i = 0; i < NTRK; i++)
        s->tu[i] = (uint8_t)trk_units(s, i);
}

static int find_voice(synth_t *s, int trk)
{
    int i, best = -1, over, free = -1, old = -1, any = -1, own = -1, mine = 0, room = (int)s->budget - s->tu[trk];
    float quiet = 1e9f, add;
    uint32_t oldest = 0xFFFFFFFFu, oldest_any = 0xFFFFFFFFu, oldest_own = 0xFFFFFFFFu;
    if (needs_mod_slot(s, trk) && (best = mod_find(s, trk)) >= 0)
        return best;
    if ((best = analog_find(s, trk)) >= 0)
        return best;
    /* one pass: the track's oldest voice (a dead one too: the cap has always taken it), a free voice, the quietest in
     * release, the oldest held or sounding, the oldest in a steal; room is the budget less the sounding voices' cost
     * and the note's (an empty pool never refuses: the last resort is voice 0) */
    for (i = 0; i < NVOICE; i++) {
        const voice_t *v = &s->v[i];
        if (v->trk == trk && v->steal_phase == 0 && v->age < oldest_own) {
            oldest_own = v->age;
            own = i;
        }
        if (!v_sounding(v)) {
            if (free < 0)
                free = i;
            continue;
        }
        mine += v->trk == trk;
        room -= s->tu[v->trk];
        if (v->steal_phase != 0) {
            if (v->age < oldest_any) {
                oldest_any = v->age;
                any = i;
            }
            continue;
        }
        if (v->amp.stage == ENV_RELEASE && v->amp.level < quiet) {
            quiet = v->amp.level;
            best = i;
        }
        if (v->age < oldest) {
            oldest = v->age;
            old = i;
        }
    }
    if (own >= 0 && mine >= (P(s, trk, TP_E1) == FL_CHORD ? TT_VOICES : NVOICE_TRK))
        return own;
    add = load_add(s, trk);
    over = free >= 0 && best >= 0 && add > 0.0f && s->load_pred > 0.0f && s->load_pred + add > LOAD_ADMIT;
    if (free >= 0 && !over && room >= 0) {
        s->load_pred += add;
        return free;
    }
    if (best >= 0) {
        synth_load_steals += (uint32_t)over;
        return best;
    }
    return old >= 0 ? old : any >= 0 ? any : 0;
}

static void voice_chunk(synth_t *s, voice_t *v);
static void voice_config_now(synth_t *s, voice_t *v)
{
    v->ck = (uint8_t)(v->ck - 1);
    v->nchunk = (uint8_t)(v->nchunk - 1);
    voice_chunk(s, v);
}

static void voice_take(synth_t *s, int vi, int trk, int note, int vel, int glide_ms, uint32_t tag)
{
    voice_t *v = &s->v[vi];
    mod_reserve(s, vi, trk);
    if (!v_sounding(v)) {
        v->trk = (uint8_t)trk;
        v->steal_gain = 1.0f;
        v->steal_phase = 0;
        v->amp.level = v->flt.level = 0.0f;
        for (int i = 0; i < 8; i++)
            v->f[i] = v->cz[i] = 0.0f;
        for (int i = 0; i < 4; i++)
            v->hp[i] = 0.0f;
        v->amp_cur = v->glc = v->grc = 0.0f;
        voice_start(s, v, note, vel, glide_ms, tag, 1, 0);
        v->fresh |= 2;
    } else {
        v->pend_note = (uint8_t)note;
        v->pend_vel = (uint8_t)vel;
        v->pend_tag = tag;
        v->pend_glide = (int16_t)(glide_ms > 32767 ? 32767 : glide_ms);
        v->pend_held = 1;
        v->trk = (uint8_t)trk;
        v->steal_phase = 1;
        v->age = s->counter++;
    }
}

/* ---------------------------------------------------------------- notes --- */
static void lfo_retrigger(synth_t *s, int trk)
{
    trk_t *t = &s->t[trk];
    int type = P(s, trk, TP_LTYPE);
    if ((type != LT_WAVE && type != LT_DRIFT) || P(s, trk, TP_LDEST) >= LD_FREE)
        return;
    t->lfo_ph = 0.0f;
    if (type == LT_DRIFT)
        t->lfo_sm = t->lfo_sh = frand(&t->rng);
}

void synth_note_on(synth_t *s, int trk, int note, int vel, int glide_ms, uint32_t tag)
{
    trk_t *t;
    int mode;
    if (trk < 0 || trk >= NTRK || note < 0 || note > 127)
        return;
    if (!eg_synth(P(s, trk, TP_ENGINE)))
        return;
    vel = vel < 1 ? 1 : vel > 127 ? 127 : vel;
    t = &s->t[trk];
    mode = P(s, trk, TP_VMODE);
    lfo_retrigger(s, trk);
    t->pb_snap = 1;
    if (mode == VM_POLY)
        goto take_new;
    {
        int i, k = -1;
        voice_t *v = t->mono_voice >= 0 ? &s->v[t->mono_voice] : 0;
        for (i = 0; i < t->mono_n; i++)
            if (t->mono_note[i] == note)
                k = i;
        if (k < 0 && t->mono_n < 8) {
            t->mono_note[t->mono_n] = (uint8_t)note;
            t->mono_vel[t->mono_n] = (uint8_t)vel;
            t->mono_tag[t->mono_n] = tag;
            t->mono_n++;
        }
        if (v && v->trk == trk && v_sounding(v) && v->steal_phase == 0) {
            int was_held = v->held;
            float ms = porta_ms(glide_ms, P(s, trk, TP_PORTA));
            v->note = (uint8_t)note;
            v->tag = tag;
            v->vel = (float)vel * (1.0f / 127.0f);
            v->held = 1;
            v->pitch = (float)note;
            v->glide_k = ms > 0.5f ? 1.0f - fm_expf(-(float)SY_CHUNK * 1000.0f / (ms * SY_SR)) : 1.0f;
            t->last_pitch = v->pitch;
            if (mode != VM_LEGATO || !was_held || v->amp.stage == ENV_RELEASE) {
                v->amp.stage = ENV_ATTACK;
                v->flt.stage = ENV_ATTACK;
                v->me[0].stage = v->me[1].stage = ENV_ATTACK;
                if (mode == VM_RETRIG)
                    v->amp.level = v->flt.level = v->me[0].level = v->me[1].level = 0.0f;
                v->tsec = 0.0f;
                if (sound_new(v)) {
                    v->src_cur = (uint8_t)(P(s, trk, TP_E1) % NFL_SRC);
                    v->c.src = v->src_cur;
                    flora_init(v);
                    voice_sgen[v->vi % NVOICE] = trk_sgen[v->trk];
                } else {
                    flora_retrigger(v);
                }
            }
            return;
        }
        if (v && v->trk == trk && v->steal_phase == 1) {   /* its voice still fades out what it took over: this note
                                                  * is the one it starts (a second voice taking it would leave two
                                                  * holding a mono track's chord) */
            v->pend_note = (uint8_t)note;
            v->pend_vel = (uint8_t)vel;
            v->pend_tag = tag;
            v->pend_glide = (int16_t)(glide_ms > 32767 ? 32767 : glide_ms);
            v->pend_held = 1;
            return;
        }
    }
take_new:
    {
        int vi = find_voice(s, trk);
        if (mode != VM_POLY)
            t->mono_voice = (int8_t)vi;
        voice_take(s, vi, trk, note, vel, glide_ms, tag);
    }
}

static void voice_release(voice_t *v)
{
    v->held = 0;
    if (v->amp.stage != ENV_OFF && v->amp.stage != ENV_RELEASE) {
        v->amp.stage = ENV_RELEASE;
        v->flt.stage = v->me[0].stage = v->me[1].stage = ENV_RELEASE;
    }
}
static void key_release(voice_t *v)
{
    if (v->c.src == FL_SAMPLE && fl_is_slice((int)v->c.ex[7]) && v->amp.stage != ENV_RELEASE)
        v->held = 0;
    else
        voice_release(v);
}

void synth_note_off(synth_t *s, int trk, uint32_t tag)
{
    trk_t *t;
    int i;
    if (trk < 0 || trk >= NTRK)
        return;
    t = &s->t[trk];
    for (i = 0; i < t->mono_n; i++)
        if (t->mono_tag[i] == tag) {
            for (int j = i; j < t->mono_n - 1; j++) {
                t->mono_note[j] = t->mono_note[j + 1];
                t->mono_vel[j] = t->mono_vel[j + 1];
                t->mono_tag[j] = t->mono_tag[j + 1];
            }
            t->mono_n--;
            break;
        }
    if (P(s, trk, TP_VMODE) != VM_POLY && t->mono_voice >= 0) {
        voice_t *v = &s->v[t->mono_voice];
        if (v->trk != trk)
            return;
        if (v->steal_phase == 1 && v->pend_tag == tag) {
            v->pend_held = 0;
            return;
        }
        if (v->tag != tag)
            return;
        if (t->mono_n > 0) {
            int k = t->mono_n - 1;
            v->note = t->mono_note[k];
            v->tag = t->mono_tag[k];
            v->pitch = (float)v->note;
            t->last_pitch = v->pitch;
        } else {
            key_release(v);
        }
        return;
    }
    for (i = 0; i < NVOICE; i++) {
        voice_t *v = &s->v[i];
        if (v->trk != trk)
            continue;
        if (v->held && v->tag == tag && v->steal_phase != 1)
            key_release(v);
        if (v->steal_phase == 1 && v->pend_tag == tag)
            v->pend_held = 0;
    }
}

void synth_cut(synth_t *s)
{
    synth_all_off(s, -1);
    for (int i = 0; i < NVOICE; i++) {
        voice_t *v = &s->v[i];
        v->amp.stage = v->flt.stage = ENV_OFF;
        v->amp.level = v->flt.level = 0.0f;
        v->steal_phase = 0;
        v->steal_gain = 1.0f;
        v->amp_cur = v->amp_step = v->glc = v->grc = v->gl_step = v->gr_step = 0.0f;
        for (int j = 0; j < 8; j++)
            v->f[j] = v->cz[j] = 0.0f;
        flora_init(v);
    }
    for (int i = 0; i < NTRK; i++) {
        s->t[i].tilt_lp[0] = s->t[i].tilt_lp[1] = 0.0f;
        s->t[i].duck = 0.0f;
    }
}
#ifdef PLAT_HOST
int synth_held_trk(const synth_t *s, int trk)    /* (the simulator's heldT) track trk's voices held: a key or a step
                                                  * down, or waiting to be once a steal ends */
{
    int n = 0;
    for (int i = 0; i < NVOICE; i++) {
        const voice_t *v = &s->v[i];
        n += v->trk == trk && v_sounding(v) && (v->steal_phase == 1 ? v->pend_held : v->held);
    }
    return n;
}
#endif
#define CHOKE 255u                                /* pend_note sentinel: 8 ms panic choke (synth_choke_all) */
void synth_all_off(synth_t *s, int trk)
{
    for (int i = 0; i < NVOICE; i++) {
        voice_t *v = &s->v[i];
        if (trk >= 0 && v->trk != trk)
            continue;
        voice_release(v);
        if (v->steal_phase == 1)
            v->pend_held = 0;
    }
    for (int i = 0; i < NTRK; i++)
        if (trk < 0 || i == trk) {
            s->t[i].mono_n = 0;
            s->t[i].mono_voice = -1;
        }
}
void synth_choke_all(synth_t *s)
{
    synth_all_off(s, -1);
    for (int i = 0; i < NVOICE; i++) {
        voice_t *v = &s->v[i];
        if (!v_sounding(v))
            continue;
        if (v->steal_phase == 1) {
            v->steal_phase = 0;
            v->sg_step = 0.0f;
        }
        v->held = 0;
        if (v->amp.stage != ENV_OFF)
            v->amp.stage = ENV_RELEASE;
        v->pend_note = CHOKE;
        v->env_in[3] = -1;
    }
}
void synth_bend(synth_t *s, int trk, int cents)
{
    if (trk >= 0 && trk < NTRK)
        s->t[trk].bend_c = (int16_t)(cents < -32000 ? -32000 : cents > 32000 ? 32000 : cents);
}
perf_t *synth_perf(synth_t *s, int trk) { return &s->t[trk < 0 ? 0 : trk >= NTRK ? NTRK - 1 : trk].perf; }
void synth_lock(synth_t *s, int trk, int param, int val)
{
    int i = lock_at(param);
    if (trk >= 0 && trk < NTRK && i >= 0)
        s->t[trk].lock[i] = (uint8_t)(val < 0 ? 0 : val > 255 ? 255 : val);
}
int synth_lock_value(const synth_t *s, int trk, int param)
{
    int i = lock_at(param);
    if (trk < 0 || trk >= NTRK || i < 0 || s->t[trk].lock[i] == LOCK_NONE)
        return -1;
    return s->t[trk].lock[i];
}
void synth_tempo(synth_t *s, float bpm) { s->bpm = bpm < 20.0f ? 20.0f : bpm > 400.0f ? 400.0f : bpm; }
static int holding(const voice_t *v) { return v->steal_phase == 0 && v->held && v_sounding(v); }
void synth_limit(synth_t *s, int units)
{
    int i, j, used = 0, held = 0;
    s->budget = (uint16_t)(units < 1 ? 1 : units > SY_NO_LIMIT ? SY_NO_LIMIT : units);
    units_track(s);
    for (i = 0; i < NVOICE; i++)
        if (holding(&s->v[i])) {
            used += s->tu[s->v[i].trk];
            held++;
        }
    for (; held > 1 && used > s->budget; held--) {   /* the newest note lets go first; the last one stays */
        for (i = 0, j = -1; i < NVOICE; i++)
            if (holding(&s->v[i]) && (j < 0 || s->v[i].age > s->v[j].age))
                j = i;
        used -= s->tu[s->v[j].trk];
        key_release(&s->v[j]);
    }
}

int synth_voice_cost(const synth_t *s, int vi)
{
    const voice_t *v = &s->v[vi];
    if (!v_sounding(v))
        return 0;
#ifndef PLAT_HOST
    if (v->cost_m > 0.0f)
        return cost_units(v->cost_m, (v->fresh & 2) != 0);
#endif
    return units_of(v->c.src, (int)v->c.ex[2], v->c.g2_mode != FG2_OFF && v->c.g2_lvl > 0.0f, v->c.sub_lvl > 0.0f);
}

void synth_duck_trigger(synth_t *s, int src)
{
    for (int i = 0; i < NTRK; i++)
        if (P(s, i, TP_LTYPE) == LT_PUMP && P(s, i, TP_LSPEED) == src) {
            s->t[i].duck = 1.0f;
            s->t[i].duck_hold = env_seconds((float)P(s, i, TP_LDEST) * (1.0f / 127.0f));
        }
}
void synth_duck_kick(synth_t *s, int vel)
{
    float v = vel < 1 ? 0.5f : vel > 127 ? 1.0f : 0.5f + 0.5f * ((float)vel * (1.0f / 127.0f));
    for (int i = 0; i < NTRK; i++)
        if (P(s, i, TP_LTYPE) != LT_PUMP && P2(s, i, TP_DUCK) > 0)
            s->t[i].duck = v;
}

void synth_init(synth_t *s, uint8_t (*par)[NTP])
{
    uint8_t *z = (uint8_t *)s;
    for (uint32_t i = 0; i < sizeof *s; i++)
        z[i] = 0;
    s->par = par;
    s->bpm = 120.0f;
    s->budget = SY_NO_LIMIT;
    for (int i = 0; i < NTRK; i++) {
        s->t[i].mono_voice = -1;
        s->t[i].rng = 0x12345678u + (uint32_t)i * 0x9E3779B9u;
        for (int j = 0; j < NTP_LOCK + NTP_LOCK2; j++)
            s->t[i].lock[j] = LOCK_NONE;
        s->t[i].sl[0].at = s->t[i].sl[1].at = -1;
        s->t[i].me_p[0] = s->t[i].me_p[1] = LD_NONE;
        s->t[i].me_in[0][0] = s->t[i].me_in[1][0] = 0xFFu;   /* (the mod envelopes: made at the first prepare) */
        s->lead[i] = -1;
        s->split[i] = -1;
    }
    for (int i = 0; i < NVOICE; i++) {
        vcache_reset(&v_cache[i]);
        s->v[i].vi = (uint8_t)i;
        s->v[i].mod_slot = s->v[i].mod_slot_pend = FL_MOD_NONE;
        s->v[i].rng = 0x5A3C96E1u + (uint32_t)i * 0x9E3779B9u;
        s->v[i].c.cin_type = 0xFF;
        s->v[i].pan_in = 2.0f;
        for (int j = 0; j < 8; j++)
            s->v[i].env_in[j] = -1;
        s->v[i].fhz = -1.0f;
    }
    s->g_rng = 0x7A4B1C9Du;
    s->g_sh = frand(&s->g_rng);
}

/* ------------------------------------------------------ LFO & prepare --- */
static float lfo_wave_value(int shape, float ph)
{
    switch (shape) {
    case 0: return ph < 0.5f ? 1.0f : -1.0f;
    case 1: return fm_sin_turns(ph);
    case 2: return 2.0f * ph - 1.0f;
    default: return 1.0f - 2.0f * ph;
    }
}
static float lfo_wave_trem(int shape, float ph)
{
    switch (shape) {
    case 0: return fm_sin_turns(ph);
    case 1: return 1.0f - 2.0f * ph;
    case 2: return 2.0f * (1.0f - ph) * (1.0f - ph) - 1.0f;
    case 3: return ph < 0.5f ? 1.0f : -1.0f;
    default: return ph < 0.1f ? 1.0f : -1.0f;
    }
}
static const float GL_SYNC_BEATS[GL_SYNC_N] = {64.0f, 32.0f, 16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f};
static float glfo_hz(int v, float bpm)
{
    if (v < GL_SYNC_N)
        return bpm / (60.0f * GL_SYNC_BEATS[v]);
    return 0.02f * fm_exp2f((float)(v - GL_SYNC_N) * (8.965784f / (float)(127 - GL_SYNC_N)));
}
static float glfo_wave(int sh, float ph, float sh_val)
{
    switch (sh) {
    case GS_SINE: return fm_sin_turns(ph);
    case GS_TRI: return ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph;
    case GS_UP: return 2.0f * ph - 1.0f;
    case GS_DOWN: return 1.0f - 2.0f * ph;
    case GS_SQUARE: return ph < 0.5f ? 1.0f : -1.0f;
    default: return sh_val;
    }
}
void synth_glfo_restart(synth_t *s) { s->g_reset = 1; }
float synth_glfo_now(const synth_t *s) { return s->g_now; }

static void glfo_prepare(synth_t *s, int nck)
{
    const uint8_t *p = s->par[SY_GLFO_TRK];
    int lt = p[TP_LTYPE];
    float dph, amt, val = 0.0f;
    if (s->g_reset) {
        s->g_reset = 0;
        s->g_ph = 0.0f;
        s->g_sh = frand(&s->g_rng);
    }
    if (lt < 1 || lt > NGS) {
        s->g_now = 0.0f;
        for (int k = 0; k < nck; k++)
            s->goff[k] = 0.0f;
        return;
    }
    dph = glfo_hz(p[TP_LSPEED], s->bpm) * CHUNK_S;
    amt = ((float)p[TP_LAMT] - 64.0f) * (127.0f / 63.0f);
    for (int k = 0; k < nck; k++) {
        s->g_ph += dph;
        if (s->g_ph >= 1.0f) {
            s->g_ph -= 1.0f;
            s->g_sh = frand(&s->g_rng);
        }
        val = glfo_wave(lt - 1, s->g_ph, s->g_sh);
        s->goff[k] = val * amt;
    }
    s->g_now = val;
}

static void bus_prepare(synth_t *s, uint32_t n);

static void mod_publish(const synth_t *s, const voice_t *v, int trk)
{
    const trk_t *t = &s->t[trk];
    const uint8_t *gp = s->par[SY_GLFO_TRK];
    const int groute = (gp[TP_LX] & 15) | (gp[TP_LX2] & 15) << 4;
    const float g = groute >> trk & 1 ? s->goff[s->nck - 1] : 0.0f;
    const int gd = g != 0.0f ? gp[TP_LDEST] % NGD : -1;
    static const int16_t GDP[NGD] = {TP_CUT, TP_RES, LD_PITCH, TP_PAN, TP_VOLUME, TP_SEND1, TP_SEND2, TP_CAMT};
    float lenv = 1.0f, lo, cut = 0.0f;
    int lt = P(s, trk, TP_LTYPE), lp = -1;
    if (v) {
        if (t->lf_in > 0.0f)
            lenv = fm_minf(v->tsec / t->lf_in, 1.0f);
        else if (t->lf_out > 0.0f)
            lenv = fm_maxf(1.0f - v->tsec / t->lf_out, 0.0f);
    }
    lo = t->loff[s->nck - 1] * lenv;
    if ((lt == LT_WAVE || lt == LT_DRIFT) && t->ldest >= 0 && (v || P(s, trk, TP_LDEST) >= LD_FREE))
        lp = t->ldest;
    if (v)
        cut += v->flt.level * v->c.fenv_oct * (127.0f / 8.64385619f);
    if (lp == TP_CUT)
        cut += lo;
    if (gd == GD_CUT)
        cut += g;
    synth_mod.mst[0] = synth_mod.mst[1] = 0;
    synth_mod.mp[0] = synth_mod.mp[1] = -1;
    for (int k = 0; v && k < 2; k++) {          /* the mod envelopes: what each adds to its knob now (a cutoff's: cut) */
        const float o = v->me[k].level * t->me_amt[k];
        if (t->me_p[k] != LD_NONE) {
            synth_mod.mst[k] = v->me[k].stage;
            synth_mod.mlv[k] = v->me[k].level;
        }
        if (t->me_p[k] == TP_CUT)
            cut += o;
        else if (t->me_p[k] >= 0 && o != 0.0f) {
            synth_mod.mp[k] = t->me_p[k];
            synth_mod.moff[k] = o;
        }
    }
    synth_mod.of = (uint8_t)trk;
    synth_mod.cut = cut;
    synth_mod.lp = (int16_t)lp;
    synth_mod.loff = lp >= 0 ? lo : 0.0f;
    synth_mod.gp = (int16_t)(gd >= 0 && GDP[gd] >= 0 ? GDP[gd] : -1);
    synth_mod.goff = gd >= 0 && GDP[gd] >= 0 ? g : 0.0f;
    synth_mod.ast = v ? v->amp.stage : 0;
    synth_mod.fst = v ? v->flt.stage : 0;
    synth_mod.alv = v ? v->amp.level : 0.0f;
    synth_mod.flv = v ? v->flt.level : 0.0f;
}
/* a track's mod envelopes for the block: their targets, their steps a chunk (voice_chunk, me_chunk). A target's range
 * follows the track's source and mode, so it is read again each block; the times only when a value changed */
static void me_prepare(synth_t *s, int i)
{
    trk_t *t = &s->t[i];
    const int engine = P(s, i, TP_ENGINE);
    for (int k = 0; k < 2; k++) {
        const int tg = P2(s, i, TP_ME(k, ME_TGT));
        const int d = tg && menv_target_ok(engine, tg - 1) ? menv_target_par(tg - 1) : LD_NONE;
        int same;
        t->me_p[k] = (int16_t)d;
        if (d == LD_NONE)
            continue;                            /* (off: me_in keeps what its times were made from) */
        const uint8_t *mi = t->me_in[k];         /* (the values read: the times below are made from these) */
        same = mi[0] == engine;                  /* (the same as the last time's: its times need no making again) */
        t->me_in[k][0] = (uint8_t)engine;
        for (int f = 0; f < ME_N; f++) {
            const uint8_t x = (uint8_t)P2(s, i, TP_ME(k, f));
            same &= mi[1 + f] == x;
            t->me_in[k][1 + f] = x;
        }
        const float a = (float)(mi[1 + ME_AMT] - 64) * (1.0f / 63.0f);
        if (d == LD_PITCH) {
            t->me_amt[k] = a * 1200.0f;         /* (cents: +-12 semitones, as the LFO) */
        } else {
            const tp_info_t *in = tp_info_par(d, s->par[i]);
            t->me_amt[k] = a * (float)(in->hi - in->lo);
            t->me_lo[k] = in->lo;
            t->me_hi[k] = in->hi;
        }
        if (same)
            continue;
        t->me_c[k][0] = 1.0f - me_coef(mi[1 + ME_A], 1.0f);   /* (the attack's step: the time's rate) */
        t->me_c[k][1] = me_coef(mi[1 + ME_D], 6.9f);
        t->me_c[k][2] = (float)mi[1 + ME_S] * (1.0f / 127.0f);
        t->me_c[k][3] = me_coef(mi[1 + ME_R], 6.9f);
        t->me_loop[k] = (uint8_t)(mi[1 + ME_LOOP] != 0);
    }
}
/* The analog unison ceiling of a note about to sound: the track's held notes (its own included) share a saw budget, one or
 * two notes keep the knob's count. Taken once, in the stretch the note first sounds in, when a whole chord is down and
 * each of its notes counts it alike (a count that followed the chord as it grew or thinned would zipper). Read here,
 * before either core renders: another core's envelope step is not a thing to read from a voice's own chunk. */
static const uint8_t UN_BUDGET[NVOICE_TRK] = {KNIT_MAX, KNIT_MAX, 5, 5, 5, 3};
static uint8_t un_cap_for(const synth_t *s, const voice_t *v)
{
    int i, k = 1;
    for (i = 0; i < NVOICE; i++) {
        const voice_t *o = &s->v[i];
        k += o != v && o->trk == v->trk && (o->steal_phase == 1 || (v_sounding(o) && o->held));
    }
    return UN_BUDGET[(k > NVOICE_TRK ? NVOICE_TRK : k) - 1];
}
void synth_prepare(synth_t *s, uint32_t n)
{
    int i, k, nck = (int)((s->pos + n + SY_CHUNK - 1) / SY_CHUNK) + 1;
    float tpk[NTRK], duck_k = 0.0f;
    int mt = synth_mod.trk;
    const voice_t *mv = 0;
    if (nck > NCK)
        nck = NCK;
    s->nck = (uint8_t)nck;
    units_track(s);
    glfo_prepare(s, nck);
    for (i = 0; i < NTRK; i++)
        tpk[i] = 0.0f;
    for (k = 0; k < NVOICE; k++) {
        voice_t *v = &s->v[k];
        if (v->trk < NTRK && v->peak > tpk[v->trk])
            tpk[v->trk] = v->peak;
        if (v->trk == mt && v_sounding(v) && (!mv || v->age > mv->age))
            mv = v;
        if ((v->fresh & 1) || v->steal_phase == 1)       /* (a steal's thief: its note starts inside the render) */
            v->un_cap = un_cap_for(s, v);
        v->peak = 0.0f;
        v->ck = 0;
    }
    for (i = 0; i < NTRK; i++) {
        trk_t *t = &s->t[i];
        int type = P(s, i, TP_LTYPE), dest = P(s, i, TP_LDEST), lx = P(s, i, TP_LX), lx2 = P(s, i, TP_LX2);
        float dph = 0.0f, amt = (float)P(s, i, TP_LAMT);
        float vib = 0.0f, vol = 0.0f, pk = 0.0f, pump_k = 0.0f;
        int td;
        t->ldest = LD_NONE;
        lfo_x[i][0] = 0;
        t->lscale = 1.0f;
        t->lf_in = t->lf_out = 0.0f;
        if (P(s, i, TP_ENGINE) == EG_DRUMLINE) {
            t->me_p[0] = t->me_p[1] = LD_NONE;
            pk = tpk[i];
            {
                uint32_t q = (uint32_t)(fm_minf(pk, 2.0f) * 16383.5f), old = synth_peak[i];
                old = old - (old >> 4);
                synth_peak[i] = (uint16_t)(q > old ? q : old);
            }
            continue;
        }
        {
            float target = (float)t->perf.pitch_c;
            if (t->pb_snap || nck <= 1) {
                t->pb_base = target;
                t->pb_step = 0.0f;
            } else {
                t->pb_base = t->pb_last;
                t->pb_step = (target - t->pb_last) / (float)nck;
            }
            t->pb_last = target;
            t->pb_snap = 0;
        }
        if (type == LT_WAVE || type == LT_DRIFT) {
            const int dg = dest & 3;
            const int d = lx < 4 ? (dg == LD_SYNTH ? FL_LD_TP[P(s, i, TP_E1) % NFL_SRC][lx] : LD_TP[dg][lx])
                                 : lfo_ext(s->par[i], dg, lx - 4);
            t->ldest = (int16_t)d;
            if (d >= 0) {
                const tp_info_t *inf = tp_info_par(d, s->par[i]);
                lfo_x[i][0] = (uint8_t)(lx >= 4);
                lfo_x[i][1] = inf->lo;
                lfo_x[i][2] = d == TP_E4 ? (uint8_t)tp_auto_hi(d, s->par[i]) : inf->hi;
                t->lscale = (float)(lfo_x[i][2] - inf->lo) * (1.0f / 127.0f);
            }
            if (type == LT_DRIFT)
                fade_secs(lx2, &t->lf_in, &t->lf_out);
            dph = lfo_hz(P(s, i, TP_LSPEED), s->bpm) * CHUNK_S;
        } else if (type == LT_WOBBLE) {
            fade_secs(lx, &t->lf_in, &t->lf_out);
            vib = (amt - 64.0f) * (100.0f / 63.0f);
            vol = ((float)dest - 64.0f) * (1.0f / 63.0f);
            dph = lfo_hz(P(s, i, TP_LSPEED), s->bpm) * CHUNK_S;
        }
        me_prepare(s, i);
        td = type != LT_PUMP ? P2(s, i, TP_DUCK) : 0;
        if ((type == LT_OFF || (type == LT_PUMP && t->duck <= 1e-4f && t->duck_hold <= 0.0f)) &&
            (td == 0 || t->duck <= 1e-4f)) {
            for (k = 0; k < nck; k++) {
                t->loff[k] = 0.0f;
                t->lpitch[k] = 0.0f;
                t->lgain[k] = 1.0f;
            }
        } else {
            for (k = 0; k < nck; k++) {
                float ph = t->lfo_ph + dph, val = 0.0f, pitch = 0.0f, gain = 1.0f;
                if (ph >= 1.0f) {
                    ph -= 1.0f;
                    t->lfo_sh = frand(&t->rng);
                }
                t->lfo_ph = ph;
                switch (type) {
                case LT_WAVE:
                    val = (lx2 == 4 ? t->lfo_sh : lfo_wave_value(lx2, ph)) * (amt - 64.0f) * (127.0f / 63.0f) * t->lscale;
                    break;
                case LT_DRIFT: {
                    float sm = fm_minf(4.0f * dph, 1.0f);
                    t->lfo_sm += (t->lfo_sh - t->lfo_sm) * sm;
                    val = (0.5f + 0.5f * t->lfo_sm) * amt * t->lscale;
                    break;
                }
                case LT_WOBBLE: {
                    float w = lfo_wave_trem(lx2, ph);
                    pitch = w * vib;
                    gain = vol >= 0.0f ? 1.0f - vol * (0.5f - 0.5f * w) : 1.0f + vol * (0.5f + 0.5f * w);
                    break;
                }
                case LT_PUMP:
                    if (t->duck_hold > 0.0f)
                        t->duck_hold -= CHUNK_S;
                    else {
                        if (pump_k == 0.0f)
                            pump_k = fm_expf(-6.9f * CHUNK_S / env_seconds((float)lx * (1.0f / 127.0f)));
                        t->duck *= pump_k;
                    }
                    gain = 1.0f - amt * (1.0f / 127.0f) * t->duck;
                    break;
                default: break;
                }
                if (td > 0 && t->duck > 1e-4f) {
                    if (duck_k == 0.0f)
                        duck_k = fm_expf(-6.9f * CHUNK_S / 0.14f);
                    t->duck = fm_flush(t->duck * duck_k);
                    gain *= 1.0f - (float)td * (0.94f / 127.0f) * t->duck;
                }
                t->loff[k] = val;
                t->lpitch[k] = pitch;
                t->lgain[k] = gain;
            }
        }
        pk = tpk[i];
        {
            uint32_t q = (uint32_t)(fm_minf(pk, 2.0f) * 16383.5f), old = synth_peak[i];
            old = old - (old >> 4);
            synth_peak[i] = (uint16_t)(q > old ? q : old);
        }
    }
    if (mt < NTRK)
        mod_publish(s, mv, mt);
    s->pos = (uint16_t)((s->pos + n) % SY_CHUNK);
    bus_prepare(s, n);
}

/* ---------------------------------------------------------- the slots --- */
const uint16_t TP_SLOT[2][SL_N] = {
    {TP_CTYPE, TP_CAMT, TP_CTONE, TP_S1K3, TP_CMIX, TP_S1X1, TP_S1X2, TP_S1X3, TP_S1X4},
    {TP_ITYPE, TP_I1, TP_I2, TP_I3, TP_S2MIX, TP_S2X1, TP_S2X2, TP_S2X3, TP_S2X4}};
int tp_slot_of(int p, int *j)
{
    for (int q = 0; q < 2; q++)
        for (int k = 0; k < SL_N; k++)
            if (TP_SLOT[q][k] == p)
                return *j = k, q;
    return -1;
}
static inline int PS(const synth_t *s, int trk, int p) { return p < NTP_LOCK ? P(s, trk, p) : P2(s, trk, p); }
/* voice_chunk's reads (its P, P2, pf, pf2): through lk, the track's locks or a copy with the mod envelopes' values in */
static inline int PL(const uint8_t *lk, const synth_t *s, int trk, int at, int p)   /* (at: p's lock's place) */
{
    uint8_t l = lk[at];
    return l != LOCK_NONE ? l : s->par[trk][p];
}
static inline float pfl(const uint8_t *lk, const synth_t *s, int trk, int p, int dest, float off)
{
    float x = (float)PL(lk, s, trk, p, p);
    if (p == dest)
        x = fm_clampf(x + off, 0.0f, 127.0f);
    return x;
}
static inline float pfl2(const uint8_t *lk, const synth_t *s, int trk, int p, int dest, float off)
{
    float x = (float)PL(lk, s, trk, NTP_LOCK + p - TP_O2FINE, p);
    if (p == dest)
        x = fm_clampf(x + off, 0.0f, 127.0f);
    return x;
}
/* the mod envelopes' step a chunk (synth_prepare's coefficients): their targets' values into a copy of the track's
 * locks (ml; *lk then points at it), as a lock would set them; their pitch's offset returned, cents */
static __attribute__((noinline)) float me_chunk(const synth_t *s, voice_t *v, uint8_t *ml, const uint8_t **lk)
{
    const trk_t *t = &s->t[v->trk];
    float pitch = 0.0f;
    int copied = 0;
#ifdef __clang__
#pragma clang loop unroll(disable)
#endif
    for (int i = 0; i < 2; i++) {
        env_t *e = &v->me[i];
        const int d = t->me_p[i];
        if (d == LD_NONE)
            continue;
        env_step(e, t->me_c[i][0], t->me_c[i][1], t->me_c[i][2], t->me_c[i][3]);
        if (t->me_loop[i] && e->stage == ENV_SUSTAIN && v->held)
            e->stage = ENV_ATTACK;               /* (LOOP: up again from where it is) */
        if (d == LD_PITCH) {
            pitch += e->level * t->me_amt[i];
        } else {
            const int at = lock_at(d);
            if (!copied) {
                for (int j = 0; j < NTP_LOCK + NTP_LOCK2; j++)
                    ml[j] = t->lock[j];
                copied = 1;
                *lk = ml;
            }
            ml[at] = (uint8_t)(int)(fm_clampf((float)(ml[at] != LOCK_NONE ? ml[at] : s->par[v->trk][d]) +
                                              e->level * t->me_amt[i], (float)t->me_lo[i], (float)t->me_hi[i]) + 0.5f);
        }
    }
    return pitch;
}
/* the LFO on a control past its module's four (trk_t lext): the value into the voice's copy of the locks, as a mod
 * envelope's (the same copy, when one runs) */
static __attribute__((noinline)) void lfo_lock(const synth_t *s, const trk_t *t, int trk, uint8_t *ml, const uint8_t **lk,
                                               float off)
{
    const int at = lock_at(t->ldest);
    if (*lk != ml) {
        for (int j = 0; j < NTP_LOCK + NTP_LOCK2; j++)
            ml[j] = t->lock[j];
        *lk = ml;
    }
    ml[at] = (uint8_t)(int)(fm_clampf((float)(ml[at] != LOCK_NONE ? ml[at] : s->par[trk][t->ldest]) + off,
                                      (float)lfo_x[trk][1], (float)lfo_x[trk][2]) + 0.5f);
}
static inline float pfs(const synth_t *s, int trk, int p, int dest, float off)
{
    float x = (float)PS(s, trk, p);
    if (p == dest)
        x = fm_clampf(x + off, 0.0f, 127.0f);
    return x;
}
const uint8_t (*synth_kpar)[NTP];
static inline int PK(const synth_t *s, int trk, int p, int kit)   /* PS for a slot of a kit too (synth_kpar) */
{
    return kit && synth_kpar ? synth_kpar[trk][p] : PS(s, trk, p);
}
static inline int slot_ef(const synth_t *s, int trk, int q, int kit)   /* a slot's effect, EF_OFF at mix 0 */
{
    int ef = PK(s, trk, TP_SLOT[q][SL_EF], kit);
    return ef < NEF && PK(s, trk, TP_SLOT[q][SL_MIX], kit) ? ef : EF_OFF;
}
static inline int voice_ring(const synth_t *s, int trk)
{
    return slot_ef(s, trk, 0, 0) == EF_RING ? 1 : slot_ef(s, trk, 1, 0) == EF_RING ? 2 : 0;
}

static void char_prep(synth_t *s, voice_t *v, int dest, float off, float gch)
{
    cfg_t *c = &v->c;
    int trk = v->trk, q = voice_ring(s, trk) - 1, type, mix, dry = 0;
    if (q < 0) {
        q = 0;
        type = slot_ef(s, trk, 0, 0);
        if (!efx_is_char(type) || s->grp[v->vi])
            type = EF_OFF;
    } else
        type = EF_RING;
    mix = PS(s, trk, TP_SLOT[q][SL_MIX]);
    if (c->ctype == EF_RING && type != EF_RING && !v->fresh && v->cz[6] != 0.0f && c->cx[7] != 0.0f) {
        type = EF_RING;
        mix = 0;
    }
    if (type != c->ctype) {
        for (int i = 0; i < 8; i++)
            v->cz[i] = 0.0f;
        dry = type == EF_RING && !v->fresh;
        c->ctype = (uint8_t)type;
    }
    if (type == EF_OFF)
        return;
    {
        const int pa = TP_SLOT[q][SL_K1], pt = TP_SLOT[q][SL_K2];
        float was[3] = {c->cx[0], c->cx[1], c->cx[7]};
        const int ran = v->cz[6] != 0.0f || dry;
        float a = fm_clampf(pfs(s, trk, pa, dest, off) + (q ? 0.0f : gch), 0.0f, 127.0f) * (1.0f / 127.0f);
        float t = fm_minf((float)PS(s, trk, pt), 127.0f) * (1.0f / 127.0f), f = type == EF_RING ? c->freq : 0.0f;
        c->cx[7] = fm_minf((float)mix, 127.0f) * (1.0f / 127.0f);
        if (type == EF_RING) {
            if (v->cz[6] != 0.0f)
                t = glide_to(c->cin[1], t);
            a = efx_ring_glide(a, c->cin[0], &v->cz[6]);
        }
        if (type != c->cin_type || a != c->cin[0] || t != c->cin[1] || f != c->cin[2]) {
            efx_char_coefs(type, a, t, c->freq, c->cx);
            c->cin_type = (uint8_t)type;
            c->cin[0] = a;
            c->cin[1] = t;
            c->cin[2] = f;
        }
        if (type == EF_RING && dry)
            was[0] = c->cx[0], was[1] = c->cx[1], was[2] = 0.0f;
        if (type == EF_RING)
            efx_ring_from(c->cx, v->cz, ran ? was : 0, SY_CHUNK);
    }
    if (type == EF_RING)
        efx_ring_norm(v->cz);
}

float slot_picture(const uint8_t *par, int q, int mix, float u)
{
    int ef = par[TP_SLOT[q][SL_EF]];
    return efx_char_picture(efx_is_char(ef) ? ef : EF_OFF, par[TP_SLOT[q][SL_K1]], par[TP_SLOT[q][SL_K2]],
                            mix < 0 ? par[TP_SLOT[q][SL_MIX]] : mix, u);
}

/* ------------------------------------------------------------ the chunk --- */
static void voice_pitch(synth_t *s, voice_t *v)
{
    vcache_t *vc = &v_cache[v->vi % NVOICE];
    float psum = v->pitch_cur + v->c.pitch_off * 0.01f;
    if (psum != vc->freq_in) {
        vc->freq_in = psum;
        v->c.freq = 440.0f * fm_exp2f((psum - 69.0f) * (1.0f / 12.0f));
        if (v->c.freq > 18000.0f)
            v->c.freq = 18000.0f;
    }
    flora_prep(v, s->bpm, s->load_pred);
}

/* -------------------------------------------------------- half-rate voices --- */
/* A dark voice (its cutoff, envelope and all, under a few kHz) renders its oscillators and its filter at 22.05 kHz: 8
 * samples a SUB. Two first-order allpasses on the two phases of that stream (a half-band polyphase interpolator: flat to
 * 9 kHz, 66 dB down from 17 kHz, a constant 1.54 samples late) give the 16, and the character stage and the mix run at
 * the full rate as ever. The rate changes only at a SUB's start, where the filter's states carry over (they are
 * voltages: only the coefficients change) and the interpolator starts from the filter's output. */
#define HB_A0 0.131831f
#define HB_A1 0.574556f
#define HB_RAMP 16                                /* samples that take the output from the interpolator's trail to the filter's */
/* per channel: the two allpasses' states; the odd sample of a pair a piece left; the last two samples sent (after the
 * leave: the ramp's offset and its step); the ramp's samples to go and whether it has yet to start */
typedef struct { float s[4], p[2], y[4]; uint8_t br, arm; } hb_t;
#ifdef PLAT_HOST
static hb_t hb_st[NVOICE];
#else
static hb_t hb_st[NVOICE] __attribute__((section(".spare")));
#endif
/* the cutoffs under which a filter type's voice goes to half rate: the filter must leave the oscillators' fold (what
 * their band-limiting lets past 11 kHz) well down. 0: never (the 6 dB skirts of the band-pass; the acid filter, whose
 * feedback loop is a sample late too and has not been measured) */
static const uint16_t HALF_HZ[NFT] = {3000, 1500, 1800, 0, 0, 0, 0, 0};
#define HALF_RES 1.4f                             /* the ladder's feedback (0..4) it keeps: its loop's delay, doubled at half rate,
                                                   * moves the resonance peak (about 1 dB off here, more with the feedback) */
#define HALF_GAP 1.3333f                          /* leaves at this times the cutoff it enters at */
#define HALF_STEP 0.045f                          /* the dearest oscillator's step at half rate it keeps: ~660 Hz played */

/* whether the voice's make-up can render at half rate: band-limited oscillators (no wavetable, FM, sample or noise, which
 * the filter would not clean after the fold), a filter type with a limit, a shaper that is not the folder, and the
 * oscillators' steps (pitch envelope too) low enough that the fold stays under -60 dB */
static uint8_t half_ok(const cfg_t *c)
{
    float d;
    if (!HALF_HZ[c->ftype] || (c->ftype == FT_LADDER && c->kres > (c->half ? HALF_RES * 1.15f : HALF_RES)))
        return 0;
    if (c->src == FL_ANALOG)
        d = c->ex[0] * 1.5f;
    else if (c->src == FL_CHORD)
        d = fm_maxf(fm_maxf(c->ex[0], c->ex[1]), fm_maxf(c->ex[2], c->ex[3]));
    else
        return 0;
    if (c->g2_mode == FG2_ANALOG || c->g2_mode == FG2_SUB)
        d = fm_maxf(d, c->ex[16]);
    else if (c->g2_mode != FG2_OFF && (c->g2_lvl > 0.002f || c->env_dst == FMD_GEN2))
        return 0;
    if (c->shaper + (c->env_dst == FMD_SHAPE ? 0.5f : 0.0f) > 0.5f)
        return 0;
    return d * (c->env_dst == FMD_PITCH ? 8.0f : 2.0f) <= HALF_STEP;
}

static void half_reset(voice_t *v)
{
    hb_t *h = &hb_st[v->vi];
    for (int i = 0; i < 4; i++)
        h->s[i] = h->y[i] = 0.0f;
    h->p[0] = h->p[1] = 0.0f;
    h->br = h->arm = 0;
    v->c.half = 0;
}

/* the interpolator's states as for a steady input of the filter's present output (read off its states) */
static void half_prime(voice_t *v)
{
    hb_t *h = &hb_st[v->vi];
    const cfg_t *c = &v->c;
    for (int ch = 0; ch < (c->stereo ? 2 : 1); ch++) {
        const float *f = v->f + 4 * ch;
        const float y = c->ftype == FT_LP24 ? f[3] : c->ftype == FT_LP12 ? f[1] : f[3] * (1.0f + c->kres * 0.25f);
        h->s[2 * ch] = y * (1.0f - HB_A0);
        h->s[2 * ch + 1] = y * (1.0f - HB_A1);
    }
    h->p[0] = h->p[1] = 0.0f;
    h->br = h->arm = 0;
}

static void half_pick(voice_t *v, float hz, int aligned)
{
    cfg_t *c = &v->c;
    int want = 0;
    if (!aligned)
        return;
    if (c->hok) {
        const float lim = (float)HALF_HZ[c->ftype];
        want = hz < (c->half ? lim * HALF_GAP : lim);
    }
    if (want == c->half)
        return;
    if (want) {
        half_prime(v);
    } else {
        hb_st[v->vi].br = HB_RAMP;
        hb_st[v->vi].arm = 1;
    }
    c->half = (uint8_t)want;
    v->fhz = 0.0f;                               /* (the coefficients are for the other rate) */
}

#define P(s, trk, p) PL(lk, s, trk, p, p)        /* (voice_chunk reads its locks through lk) */
#define P2(s, trk, p) PL(lk, s, trk, NTP_LOCK + (p) - TP_O2FINE, p)
#define pf(s, trk, p, dest, off) pfl(lk, s, trk, p, dest, off)
#define pf2(s, trk, p, dest, off) pfl2(lk, s, trk, p, dest, off)
static void voice_chunk(synth_t *s, voice_t *v)
{
    trk_t *t = &s->t[v->trk];
    cfg_t *c = &v->c;
    int trk = v->trk, k = v->ck < s->nck ? v->ck : s->nck - 1, dest = t->ldest, i;
    float lenv = 1.0f, off, lg, vol, lev, pan, vg, res, mpitch = 0.0f;
    const uint8_t *lk = t->lock;                 /* the locks this voice reads (P, P2, pf below): the track's, or with a mod
                                                  * envelope running theirs and its values (me_chunk) */
    uint8_t mlk[NTP_LOCK + NTP_LOCK2];
    const uint8_t *gp = s->par[SY_GLFO_TRK];
    const int groute = (gp[TP_LX] & 15) | (gp[TP_LX2] & 15) << 4;
    const float g = groute >> trk & 1 ? s->goff[k] : 0.0f;
    const int gd = g != 0.0f ? gp[TP_LDEST] % NGD : -1;

    v->ck = (uint8_t)(v->ck + 1);
    v->nchunk = (uint8_t)(v->nchunk + 1);
    if (!v_sounding(v))
        return;
    {
        int dr = P2(s, trk, TP_KANALOG);
        c->drift = (uint8_t)(dr > 127 ? 127 : dr);
        if (v->fresh && c->drift) {
            v->kan_p = frand(&v->rng);
            v->kan_c = frand(&v->rng);
            v->kan_e = frand(&v->rng);
            for (i = 0; i < 8; i++)
                v->env_in[i] = -1;
        }
    }
    if (t->lf_in > 0.0f)
        lenv = fm_minf(v->tsec / t->lf_in, 1.0f);
    else if (t->lf_out > 0.0f)
        lenv = fm_maxf(1.0f - v->tsec / t->lf_out, 0.0f);
    v->tsec += CHUNK_S;
    off = t->loff[k] * lenv;
    lg = 1.0f - (1.0f - t->lgain[k]) * lenv;
    if (t->me_p[0] != LD_NONE || t->me_p[1] != LD_NONE)
        mpitch = me_chunk(s, v, mlk, &lk);
    if (lfo_x[trk][0] && dest >= 0) {            /* (a control past the module's four: no pf below reads it) */
        lfo_lock(s, t, trk, mlk, &lk, off);
        dest = LD_NONE;
    }

    /* Gen 1 knobs */
    {
        int src = P(s, trk, TP_E1) % NFL_SRC;
        int vsens = P2(s, trk, TP_FL_VEL);
        int gm = v->fresh ? 0 : (src == FL_ANALOG ? 0x6 : src == FL_WT ? 0xC : src == FL_FM ? 0xC : src == FL_CHORD ? 0xC :
                                 src == FL_MODAL ? 0xC : 0x0);
        const int keep = v->steal_phase == 1 && v->o[4] > 0.5f && c->src == FL_SAMPLE && fl_is_slice((int)c->ex[7]);
        if (!keep)                               /* (a slice that plays keeps its own settings through the fade, not the thief's) */
            c->src = (uint8_t)src;
        for (i = 0; !keep && i < 4; i++) {
            float kv = fm_clampf(pf(s, trk, TP_E1 + i, dest, off), 0.0f, 127.0f);
            float e = kv * (1.0f / 127.0f);
            if (vsens && i == 2 && src != FL_SAMPLE)
                e = fm_clampf(e + (v->vel - 0.5f) * (float)vsens * (0.45f / 127.0f), 0.0f, 1.0f);
            c->ek[i] = (uint8_t)(kv + 0.5f);
            c->e[i] = gm >> i & 1 ? glide_to(c->e[i], e) : e;
        }
    }
    /* Gen 2, Mod & Shape, Mix & Tone (full per-track LFO modulation on Gen 2 level, width, shaper) */
    {
        int g2m = P2(s, trk, TP_O2WAVE) % NFG2;
        float g2t = (float)(P(s, trk, TP_X1) - 64) + (float)(P2(s, trk, TP_O2FINE) - 64) * 0.01f;
        float g2s = (float)P2(s, trk, TP_O2SHAPE) * (1.0f / 127.0f);
        float g2l = pf(s, trk, TP_X2, dest, off) * (1.0f / 127.0f);
        float sub = (float)P(s, trk, TP_X3) * (1.0f / 127.0f);
        float wid = pf(s, trk, TP_X4, dest, off) * (1.0f / 127.0f);
        float shp = pf2(s, trk, TP_KSYNC, dest, off) * (1.0f / 127.0f);
        float em = ((float)P2(s, trk, TP_KSWEEP) - 64.0f) * (1.0f / 63.0f);
        c->g2_mode = (uint8_t)g2m;
        c->g2_tune = g2t;
        c->g2_shape = v->fresh ? g2s : glide_to(c->g2_shape, g2s);
        c->g2_lvl = v->fresh ? g2l : glide_to(c->g2_lvl, g2l);
        c->sub_lvl = v->fresh ? sub : glide_to(c->sub_lvl, sub);
        c->width = v->fresh ? wid : glide_to(c->width, wid);
        c->shaper = v->fresh ? shp : glide_to(c->shaper, shp);
        c->env_mod = em;
        c->env_dst = (uint8_t)(P2(s, trk, TP_KCROSS) % NFMD);
        c->sub_wave = (uint8_t)(P2(s, trk, TP_KSUB) % NKS);
    }

    /* Envelopes */
    {
        static const uint8_t EP[8] = {TP_A, TP_D, TP_S, TP_R, TP_FA, TP_FD, TP_FS, TP_FR};
        float *co[8] = {&c->amp_ar, &c->amp_dc, &c->amp_sl, &c->amp_rc,
                        &c->flt_ar, &c->flt_dc, &c->flt_sl, &c->flt_rc};
        for (i = 0; i < 8; i++) {
            float x = pf(s, trk, EP[i], dest, off) * (1.0f / 127.0f);
            int16_t qx = (int16_t)(x * 32767.0f + 0.5f);
            if (qx == v->env_in[i])
                continue;
            v->env_in[i] = qx;
            float sec = env_seconds(x);
            if (c->drift)
                sec *= 1.0f + v->kan_e * (float)c->drift * (0.25f / 127.0f);
            *co[i] = (i & 3) == 0 ? env_rate(sec) : (i & 3) == 2 ? x : env_coef(sec);
        }
        if (v->pend_note == CHOKE)
            c->amp_rc = env_coef(0.008f);
    }

    /* Filter */
    {
        int vsens = P2(s, trk, TP_FL_VEL);
        float co = (pf(s, trk, TP_CUT, dest, off) + (float)t->perf.cut + (gd == GD_CUT ? g : 0.0f)) * (8.64385619f / 127.0f) +
                   pf(s, trk, TP_KTRK, dest, off) * (1.0f / 127.0f) * (v->pitch - 60.0f) * (1.0f / 12.0f);
        if (vsens)
            co += (v->vel - 0.5f) * (float)vsens * (5.0f / 127.0f);
        if (c->drift)
            co += v->kan_c * (float)c->drift * (0.35f / 127.0f);
        c->cut_oct = v->fresh ? co : glide_to(c->cut_oct, co);
    }
    c->fenv_oct = (pf(s, trk, TP_FENV, dest, off) - 64.0f) * (6.0f / 64.0f) * (0.5f + 0.5f * v->vel);
    res = fm_clampf((pf(s, trk, TP_RES, dest, off) + (gd == GD_RES ? g : 0.0f)) * (1.0f / 127.0f), 0.0f, 1.0f);
    if (!v->fresh)
        res = glide_to(c->kres * 0.25f, res);
    {
        vcache_t *vc = &v_cache[v->vi % NVOICE];
        if (res != vc->res_in) {
            vc->res_in = res;
            c->kq = 2.0f * fm_exp2f(-res * 4.3f);
            c->kres = res * 4.0f;
        }
        c->ftype = (uint8_t)P(s, trk, TP_FTYPE);
        if (c->ftype >= NFT)
            c->ftype = FT_LP24;
        {
            const uint8_t hv = (uint8_t)P2(s, trk, TP_HPF);
            if (hv != vc->hpf_in) {
                vc->hpf_in = hv;
                c->hpk = hv ? 1.0f - fm_expf(-FM_TWO_PI * 20.0f * fm_exp2f((float)hv * (6.64f / 127.0f)) * INV_SR) : 0.0f;
            }
        }
    }
    c->mute = t->perf.mute & 1u;
#ifdef PLAT_HOST
    if (!(synth_host_solo >> trk & 1u))
        c->mute = 1;
#endif

    /* Gains & Pan */
    vol = pf(s, trk, TP_VOLUME, dest, off) * (1.0f / 127.0f);
    lev = tp_level_gain(P(s, trk, TP_LEVEL)) * (100.0f / 127.0f);
    vg = (0.25f + 0.75f * v->vel * v->vel) * lg *
         (s->grp[v->vi] ? 1.41421356f : vol * vol * lev * (1.0f - 0.6f * res));
    if (gd == GD_VOL)
        vg *= fm_clampf(1.0f + g * (1.0f / 127.0f), 0.0f, 2.0f);
    pan = fm_clampf((pf(s, trk, TP_PAN, dest, off) - 64.0f + (float)t->perf.pan + (gd == GD_PAN ? g : 0.0f)) *
                    (1.0f / 64.0f), -1.0f, 1.0f);
    if (pan != v->pan_in || v->fresh) {
        v->pan_in = pan;
        v->pan_l = pan == 0.0f ? 0.70710678f : fm_cosf((pan + 1.0f) * 0.78539816f);
        v->pan_r = pan == 0.0f ? 0.70710678f : fm_sinf((pan + 1.0f) * 0.78539816f);
    }
    c->gl = v->pan_l * vg;
    c->gr = v->pan_r * vg;
    c->g1 = fm_clampf((float)(P(s, trk, TP_SEND1) + t->perf.send1) + (gd == GD_SEND1 ? g : 0.0f), 0.0f, 127.0f) * (1.0f / 127.0f);
    c->g2 = fm_clampf((float)(P(s, trk, TP_SEND2) + t->perf.send2) + (gd == GD_SEND2 ? g : 0.0f), 0.0f, 127.0f) * (1.0f / 127.0f);
    if (s->grp[v->vi])
        c->g1 = c->g2 = 0.0f;

    /* Pitch */
    v->pitch_cur += (v->pitch - v->pitch_cur) * v->glide_k;
    c->pitch_off = (float)t->bend_c + t->pb_base + t->pb_step * (float)(k + 1) + t->lpitch[k] * lenv;
    if (c->drift)
        c->pitch_off += v->kan_p * (float)c->drift * (8.0f / 127.0f);
    if (dest == LD_PITCH)
        c->pitch_off += off * (1200.0f / 127.0f);
    c->pitch_off += mpitch;                      /* (a mod envelope on the pitch: cents) */
    if (gd == GD_PITCH)                          /* (+-12 semitones at 100 %) */
        c->pitch_off += g * (1200.0f / 127.0f);
    {
        int oc = P(s, trk, TP_OCT);
        c->pitch_off += (float)((oc > 4 ? 4 : oc) - 2) * 1200.0f;
    }
    {
        int penv = P2(s, trk, TP_FL_PENV);
        if (penv && v->tsec < 0.16f)
            c->pitch_off += (float)penv * (3600.0f / 127.0f) * fm_exp2f(-v->tsec * 42.0f);
    }
    if (s->grp[v->vi] && t->wowon)
        c->pitch_off += t->wowc[k];
    else if (c->ctype == EF_TAPE) {
        v->cz[4] = wrap1(v->cz[4] + 0.55f * (float)SY_CHUNK * INV_SR);
        v->cz[5] = wrap1(v->cz[5] + 6.1f * (float)SY_CHUNK * INV_SR);
        c->pitch_off += c->cx[3] * c->cx[7] * (fm_sin_turns(v->cz[4]) + 0.25f * fm_sin_turns(v->cz[5]));
    }
    voice_pitch(s, v);
    flora_chunk(v);
    char_prep(s, v, dest, off, gd == GD_CHAR ? g : 0.0f);
    c->hok = half_ok(c);
}

#undef P
#undef P2
#undef pf
#undef pf2

static void voice_steal(synth_t *s, voice_t *v)
{
    int held = v->pend_held;
    v->amp.stage = ENV_OFF;
    v->amp.level = v->flt.level = 0.0f;
    v->steal_phase = 0;                          /* the new note at once at full gain: its own envelope rises from 0, as
                                                  * a free voice's (a fade-in here softened every attack after a steal:
                                                  * long releases on a busy track, 2026-11-29) */
    v->steal_gain = 1.0f;
    v->amp_cur = 0.0f;
    voice_start(s, v, v->pend_note, v->pend_vel, v->pend_glide, v->pend_tag, held, 1);
    v->pitch_cur = v->pitch;
    if (!held)
        voice_release(v);
    voice_config_now(s, v);
}

/* Pade [5/4] tan(x) on [0, 1.43] (cutoffs up to 20 kHz, within 0.01% to 8 kHz, 0.1% at 20 kHz; 1 div vs 2 trig calls) */
static inline float sy_tan(float x)
{
    const float x2 = x * x;
    return x * (945.0f + x2 * (-105.0f + x2)) / (945.0f + x2 * (-420.0f + x2 * 15.0f));
}
static void voice_subblock(synth_t *s, voice_t *v, int aligned)
{
    cfg_t *c;
    float hz, g, gl, gr, isr;
    const float hk = 1.41421356f;
    if (v->steal_phase == 1 && v->steal_gain <= 0.0f) {
        voice_steal(s, v);
        for (int i = 0; i < 8; i++)
            v->f[i] = v->cz[i] = 0.0f;
        for (int i = 0; i < 4; i++)
            v->hp[i] = 0.0f;
    }
    c = &v->c;
    if (v->fresh)
        half_reset(v);
    v->fresh = 0;
    if (aligned) {
        env_step(&v->amp, c->amp_ar, c->amp_dc, c->amp_sl, c->amp_rc);
        env_step(&v->flt, c->flt_ar, c->flt_dc, c->flt_sl, c->flt_rc);
    }
    if (c->cut_oct == v->fco && v->flt.level == v->flv && c->fenv_oct == v->ffe && v->fhz > 0.0f) {
        hz = v->fhz;
    } else {
        hz = 50.0f * fm_exp2f(c->cut_oct + v->flt.level * c->fenv_oct);
        hz = hz > 20000.0f ? 20000.0f : hz < 50.0f ? 50.0f : hz;
        v->fco = c->cut_oct;
        v->flv = v->flt.level;
        v->ffe = c->fenv_oct;
    }
    half_pick(v, hz, aligned);
    isr = c->half ? 2.0f * INV_SR : INV_SR;
    if (hz == v->fhz && c->kq == v->fkq && c->kres == v->fkres && c->ftype == v->fty) {
        /* unchanged */
    } else if (c->ftype == FT_LADDER || c->ftype == FT_ACID) {
        v->b1 = fm_minf(1.0f - fm_expf(-FM_TWO_PI * hz * isr), 0.9f);
        v->b2 = c->ftype == FT_ACID ? c->kres * 1.15f : c->kres;
    } else if (c->ftype == FT_FORMANT) {
        /* 5-vowel A-E-I-O-U dual formant SVF (F1 in a1..a3, F2 in b1..b3) */
        static const float VF1[5] = {730.0f, 530.0f, 270.0f, 570.0f, 300.0f};
        static const float VF2[5] = {1090.0f, 1840.0f, 2290.0f, 840.0f, 870.0f};
        float u = fm_clampf(fm_log2f(hz * 0.02f) * (4.0f / 8.64385619f), 0.0f, 4.0f);
        int idx = (int)u;
        float fr = u - (float)idx;
        if (idx >= 4) { idx = 3; fr = 1.0f; }
        float f1 = VF1[idx] + (VF1[idx + 1] - VF1[idx]) * fr;
        float f2 = VF2[idx] + (VF2[idx + 1] - VF2[idx]) * fr;
        float qf = fm_clampf(c->kq * 0.42f, 0.09f, 0.45f);
        float g1 = sy_tan(FM_PI * f1 * INV_SR);
        float g2 = sy_tan(FM_PI * f2 * INV_SR);
        v->a1 = 1.0f / (1.0f + g1 * (g1 + qf));
        v->a2 = g1 * v->a1;
        v->a3 = g1 * v->a2;
        v->b1 = 1.0f / (1.0f + g2 * (g2 + qf));
        v->b2 = g2 * v->b1;
        v->b3 = g2 * v->b2;
    } else {
        g = sy_tan(FM_PI * fm_minf(hz, 0.45f * SY_SR) * isr);
        v->a1 = 1.0f / (1.0f + g * (g + c->kq));
        v->a2 = g * v->a1;
        v->a3 = g * v->a2;
        if (c->ftype == FT_LP24) {
            v->b1 = 1.0f / (1.0f + g * (g + hk));
            v->b2 = g * v->b1;
            v->b3 = g * v->b2;
        }
    }
    v->fhz = hz;
    v->fkq = c->kq;
    v->fkres = c->kres;
    v->fty = c->ftype;
    v->amp_step = (v->amp.level - v->amp_cur) * (1.0f / (float)SUB);
    if (v->steal_phase == 1) {                   /* the fade's slope as from full level: a quiet tail goes sooner */
        float rate = STEAL_RATE / fm_maxf(v->amp_cur, STEAL_MIN);
        v->sg_step = v->steal_gain > rate * (float)SUB ? -rate : -v->steal_gain * (1.0f / (float)SUB);
    } else {
        v->sg_step = 0.0f;
    }
    gl = c->mute ? 0.0f : c->gl;
    gr = c->mute ? 0.0f : c->gr;
    v->gl_step = (gl - v->glc) * (0.35f / (float)SUB);
    v->gr_step = (gr - v->grc) * (0.35f / (float)SUB);
}

/* ----------------------------------------------------------- sample loops --- */
/* Filters and output mix run out of zero-wait-state SRAM (flt_channel, out_mono, out_stereo), avoiding 13+ KB of
   XIP flash duplication and register spills across both cores while keeping bl[0..15] hot in L1 data cache. */
SY_INLINE void flt_loop(voice_t *v, float *x, int k, const int ftype, const int ch)
{
    const float a1 = v->a1, a2 = v->a2, a3 = v->a3, b1 = v->b1, b2 = v->b2, b3 = v->b3, kq = v->c.kq;
    const float lcomp = 1.0f + b2 * 0.25f;
    const float qf_g = ftype == FT_FORMANT ? fm_clampf(kq * 0.42f, 0.09f, 0.45f) * 1.1f : 0.0f;
    float *f = v->f + 4 * ch;
    float f0 = f[0], f1 = f[1], f2 = f[2], f3 = f[3];
    for (int j = 0; j < k; j++) {
        float y;
        if (ftype == FT_LADDER) {
            float u = x[j] - b2 * soft3(f3);
            f0 += b1 * (u - f0);
            f1 += b1 * (f0 - f1);
            f2 += b1 * (f1 - f2);
            f3 += b1 * (f2 - f3);
            y = f3 * lcomp;
        } else if (ftype == FT_ACID) {
            float hp = f2 - f3;
            f3 += 0.08f * hp;
            float u = soft3(x[j] * 1.15f - b2 * soft3(hp * 1.35f));
            f0 += b1 * (u - f0);
            f1 += b1 * (f0 - f1);
            f2 += b1 * (f1 - f2);
            y = f2 * (1.0f + b2 * 0.22f);
        } else if (ftype == FT_FORMANT) {
            float t3 = x[j] - f1, t1 = a1 * f0 + a2 * t3, t2 = f1 + a2 * f0 + a3 * t3;
            f0 = 2.0f * t1 - f0;
            f1 = 2.0f * t2 - f1;
            float w3 = x[j] - f3, w1 = b1 * f2 + b2 * w3, w2 = f3 + b2 * f2 + b3 * w3;
            f2 = 2.0f * w1 - f2;
            f3 = 2.0f * w2 - f3;
            y = soft3((t1 + w1) * qf_g + x[j] * 0.16f);
        } else {
            float t3 = x[j] - f1, t1 = a1 * f0 + a2 * t3, t2 = f1 + a2 * f0 + a3 * t3;
            f0 = 2.0f * t1 - f0;
            f1 = 2.0f * t2 - f1;
            y = ftype == FT_HP12 ? x[j] - kq * t1 - t2 : ftype == FT_BP12 ? kq * t1 : t2;
            if (ftype == FT_LP24) {
                float w3 = y - f3, w1 = b1 * f2 + b2 * w3, w2 = f3 + b2 * f2 + b3 * w3;
                f2 = 2.0f * w1 - f2;
                f3 = 2.0f * w2 - f3;
                y = w2;
            }
        }
        x[j] = y;
    }
    f[0] = fm_flush(f0); f[1] = fm_flush(f1); f[2] = fm_flush(f2); f[3] = fm_flush(f3);
}
static void flt_channel(voice_t *v, float *x, int k, int ch)
{
    switch (v->c.ftype) {
    case FT_LP24: flt_loop(v, x, k, FT_LP24, ch); break;
    case FT_LADDER: flt_loop(v, x, k, FT_LADDER, ch); break;
    case FT_LP12: flt_loop(v, x, k, FT_LP12, ch); break;
    case FT_HP12: flt_loop(v, x, k, FT_HP12, ch); break;
    case FT_BP12: flt_loop(v, x, k, FT_BP12, ch); break;
    case FT_ACID: flt_loop(v, x, k, FT_ACID, ch); break;
    case FT_FORMANT: flt_loop(v, x, k, FT_FORMANT, ch); break;
    default: break;
    }
}

SY_INLINE void out_loop(voice_t *v, const float *xl, const float *xr, float *l, float *r, float *s1, float *s2,
                        int k, const int stereo)
{
    const cfg_t *c = &v->c;
    const float es = v->amp_step, sgs = v->sg_step, gls = v->gl_step, grs = v->gr_step;
    const float g1 = c->g1, g2 = c->g2, wide = stereo ? 1.41421356f : 1.0f;
    const int has_s1 = g1 > 0.0f, has_s2 = g2 > 0.0f, sends = has_s1 || has_s2;
    float e = v->amp_cur, sg = v->steal_gain, glc = v->glc, grc = v->grc, pk = 0.0f;
    for (int j = 0; j < k; j++) {
        float yl = xl[j], yr = stereo ? xr[j] : yl, ol, or_, a;
        e += es;
        sg += sgs;
        glc += gls;
        grc += grs;
        a = e * sg * wide;
        if (stereo) {
            ol = yl * a * glc;
            or_ = yr * a * grc;
        } else {
            float ag = yl * a;
            ol = ag * glc;
            or_ = ag * grc;
        }
        l[j] += ol;
        r[j] += or_;
        if (sends) {
            float mono = (ol + or_) * 0.5f;
            if (has_s1) s1[j] += mono * g1;
            if (has_s2) s2[j] += mono * g2;
        }
        yl = fm_fabsf(yl);
        if (yl > pk)
            pk = yl;
    }
    v->amp_cur = e;
    v->steal_gain = sg;
    v->glc = glc;
    v->grc = grc;
    pk *= e * sg * wide * (glc > grc ? glc : grc);
    if (pk > v->peak)
        v->peak = pk;
}
static void out_mono(voice_t *v, const float *xl, float *l, float *r, float *s1, float *s2, int k)
{
    out_loop(v, xl, xl, l, r, s1, s2, k, 0);
}
static void out_stereo(voice_t *v, const float *xl, const float *xr, float *l, float *r, float *s1, float *s2, int k)
{
    out_loop(v, xl, xr, l, r, s1, s2, k, 1);
}

static __attribute__((noinline)) void low_cut(float k, float *h, float *x, int n)
{
    float a = h[0], b = h[1];
    for (int j = 0; j < n; j++) {
        a += k * (x[j] - a);
        float u = x[j] - a;
        b += k * (u - b);
        x[j] = u - b;
    }
    h[0] = fm_flush(a);
    h[1] = fm_flush(b);
}

static int v_quiet(voice_t *v, const float *xl, const float *xr, int k)
{
    const int st = v->c.stereo;
    for (int j = 0; j < 4; j++)
        if (v->f[j] != 0.0f || (st && v->f[4 + j] != 0.0f))
            return 0;
    if (v->c.hpk > 0.0f && (v->hp[0] != 0.0f || v->hp[1] != 0.0f || (st && (v->hp[2] != 0.0f || v->hp[3] != 0.0f))))
        return 0;
    for (int j = 0; j < k; j++)
        if (xl[j] != 0.0f || (st && xr[j] != 0.0f))
            return 0;
    {
        const float es = v->amp_step, sgs = v->sg_step, gls = v->gl_step, grs = v->gr_step;
        float e = v->amp_cur, sg = v->steal_gain, glc = v->glc, grc = v->grc;
        for (int j = 0; j < k; j++) {
            e += es;
            sg += sgs;
            glc += gls;
            grc += grs;
        }
        v->amp_cur = e;
        v->steal_gain = sg;
        v->glc = glc;
        v->grc = grc;
    }
    return 1;
}

/* k full-rate samples from nh half-rate ones: a pair's even sample, then its odd. A piece that starts on an odd sample
 * (`lead`) takes it from *p, where the last piece left it; one that ends on an even one leaves the pair's odd in *p.
 * y has room for k + 1; the last two samples sent go to q */
static void hb_up(float *s, float *p, float *q, const float *x, float *y, int lead, int nh, int k)
{
    float s0 = s[0], s1 = s[1];
    int j = lead;
    if (lead)
        y[0] = *p;
    for (int n = 0; n < nh; n++) {
        const float u = x[n], e = HB_A0 * u + s0, o = HB_A1 * u + s1;
        s0 = u - HB_A0 * e;
        s1 = u - HB_A1 * o;
        y[j] = e;
        y[j + 1] = o;
        j += 2;
    }
    if (j > k)
        *p = y[k];
    s[0] = fm_flush(s0);
    s[1] = fm_flush(s1);
    q[1] = k > 1 ? y[k - 2] : q[0];
    q[0] = y[k - 1];
}

/* the leave's ramp (what follows a half-rate SUB): an offset that starts where the interpolator's trail would have gone
 * on and runs down to the filter's own samples, which are ahead of it, over HB_RAMP samples */
static void hb_ramp(hb_t *h, int ch, float *x, int n)
{
    float *q = h->y + 2 * ch;
    if (h->arm) {
        q[0] = 2.0f * q[0] - q[1] - x[0];
        q[1] = q[0] * (1.0f / HB_RAMP);
    }
    for (int j = 0; j < n; j++) {
        x[j] += q[0];
        q[0] -= q[1];
    }
}

static void voice_samples(synth_t *s, voice_t *v, float *l, float *r, float *s1, float *s2, int m)
{
    float bl[SUB + 1], br[SUB + 1], hl[SUB / 2], hr[SUB / 2];
    hb_t *h = &hb_st[v->vi];
    int i = 0;
    while (i < m) {
        int k = SUB - (v->pos & (SUB - 1));
        if (k > m - i)
            k = m - i;
        if ((v->pos & (SUB - 1)) == 0 || v->fresh)
            voice_subblock(s, v, (v->pos & (SUB - 1)) == 0);
        /* a half-rate voice runs the oscillators and the filter on every other sample (a piece that starts on an odd one
         * has the pair's second sample to come from the last piece); the SUB after one has the leave's ramp */
        const int half = v->c.half, ramp = !half && h->br, lead = v->pos & 1, n = half ? (k - lead + 1) >> 1 : k;
        float *xl = half ? hl : bl, *xr = half ? hr : br;
        if (n > 0)
            flora_run(v, xl, xr, n);
        if (!half && !ramp && v->c.ctype == EF_OFF && v_quiet(v, bl, br, k)) {
            i += k;
            v->pos = (uint16_t)(v->pos + k);
            continue;
        }
        if (v->c.hpk > 0.0f && n > 0) {
            const float hk = half ? v->c.hpk * (2.0f - v->c.hpk) : v->c.hpk;
            SY_FAR(low_cut)(hk, v->hp, xl, n);
            if (v->c.stereo)
                SY_FAR(low_cut)(hk, v->hp + 2, xr, n);
        }
        if (n > 0) {
            SY_FAR(flt_channel)(v, xl, n, 0);
            if (v->c.stereo)
                SY_FAR(flt_channel)(v, xr, n, 1);
        }
        if (half) {
            SY_FAR(hb_up)(h->s, &h->p[0], h->y, hl, bl, lead, n, k);
            if (v->c.stereo)
                SY_FAR(hb_up)(h->s + 2, &h->p[1], h->y + 2, hr, br, lead, n, k);
        } else if (ramp) {
            const int nr = k < h->br ? k : h->br;
            hb_ramp(h, 0, bl, nr);
            if (v->c.stereo)
                hb_ramp(h, 1, br, nr);
            h->arm = 0;
            h->br = (uint8_t)(h->br - nr);
        }
        if (v->c.ctype != EF_OFF)
            efx_char_stage(v->c.cx, v->cz, v->c.ctype, v->c.stereo, bl, br, k);
        if (v->c.stereo)
            SY_FAR(out_stereo)(v, bl, br, l + i, r + i, s1 + i, s2 + i, k);
        else
            SY_FAR(out_mono)(v, bl, l + i, r + i, s1 + i, s2 + i, k);
        i += k;
        v->pos = (uint16_t)(v->pos + k);
    }
}

/* ------------------------------------------------------ scheduling & bus --- */
int synth_order(const synth_t *s, int8_t *ord)
{
    int vi, j;
#ifndef PLAT_HOST
    int c[NVOICE], n = 0;
    for (vi = 0; vi < NVOICE; vi++) {
        int ck = synth_voice_cost(s, vi);
        if (s->grp[vi] && s->split[s->grp[vi] - 1] < 0) {
            if (s->lead[s->grp[vi] - 1] != vi)
                continue;
            for (j = vi + 1; j < NVOICE; j++)
                ck += s->grp[j] == s->grp[vi] ? synth_voice_cost(s, j) : 0;
            ck = ck < 1 ? 1 : ck;
        }
        if (!ck)
            continue;
        for (j = n; j > 0 && c[j - 1] < ck; j--) {
            ord[j] = ord[j - 1];
            c[j] = c[j - 1];
        }
        ord[j] = (int8_t)vi;
        c[j] = ck;
        n++;
    }
    return n;
#else
    for (vi = j = 0; vi < NVOICE; vi++)
        if (!s->grp[vi] || s->split[s->grp[vi] - 1] >= 0 || s->lead[s->grp[vi] - 1] == vi)
            ord[j++] = (int8_t)vi;
    return j;
#endif
}

void synth_idle(synth_t *s, const int8_t *ord, int nord, uint32_t n)
{
    uint32_t in = 0;
    for (int k = 0; k < nord; k++)
        in |= 1u << ord[k];
    for (int vi = 0; vi < NVOICE; vi++)
        if (s->grp[vi] && s->lead[s->grp[vi] - 1] >= 0 && in >> s->lead[s->grp[vi] - 1] & 1u)
            in |= 1u << vi;
    for (int vi = 0; vi < NVOICE; vi++) {
        voice_t *v = &s->v[vi];
        uint32_t i = 0;
        if (in >> vi & 1u)
            continue;
        while (i < n) {
            uint32_t m = SY_CHUNK - v->pos;
            if (m > n - i)
                m = n - i;
            if (v->pos == 0) {
                v->ck = (uint8_t)(v->ck + 1);
                v->nchunk = (uint8_t)(v->nchunk + 1);
            }
            v->pos = (uint16_t)(v->pos + m);
            if (v->pos >= SY_CHUNK)
                v->pos = 0;
            i += m;
        }
    }
}

synth_tap_t synth_tap[2];
static float tap_was[2][SY_CHUNK];
static __attribute__((noinline)) void tap_voice(const synth_tap_t *tp, const voice_t *v, const float *l, const float *r,
                                                const float *was, uint32_t at, int m)
{
    const float k = tp->k / (v->pan_l + v->pan_r);
    for (int j = 0; j < m; j++) {
        uint32_t f = at + (uint32_t)j;
        int16_t *q = (f < tp->run ? tp->p + f * tp->stride : tp->p2 + (f - tp->run) * tp->stride) + v->trk;
        float x = fm_clampf((l[j] + r[j] - was[j]) * k, -65536.0f, 65536.0f) + (float)*q;
        *q = (int16_t)(x > 32767.0f ? 32767 : x < -32768.0f ? -32768 : (int32_t)x);
    }
}

static void voice_render(synth_t *s, int core, int vi, float *l, float *r, float *s1, float *s2, uint32_t n, int tap)
{
    uint32_t (*clk)(void) = synth_clock;
    volatile uint32_t *prof = synth_prof[core != 0];
    voice_t *v = &s->v[vi];
    uint32_t i = 0, t0 = 0, tc = 0, tk = 0;
    const int timed = clk && (v_sounding(v) || v->pos == 0);
    if (timed) {
        t0 = clk();
        synth_vinfo[vi] = (uint8_t)((synth_vinfo[vi] & 32u) | (v->engine & 31u) | (v->fresh & 2 ? 32u : 0u) |
                                    (prof == synth_prof[1] ? 64u : 0u) | 128u);
    }
    if (v->fresh & 2) {
        v->fresh &= (uint8_t)~2u;
        if (v->pos != 0) {
            uint8_t ck = v->ck;
            if (timed)
                tk = clk();
            voice_chunk(s, v);
            if (timed)
                tc += clk() - tk;
            v->ck = ck;
            v->nchunk = (uint8_t)(v->nchunk - 1);
        }
    }
    while (i < n) {
        uint32_t m = SY_CHUNK - v->pos;
        if (m > n - i)
            m = n - i;
        if (v->pos == 0) {
            if (timed)
                tk = clk();
            voice_chunk(s, v);
            if (timed)
                tc += clk() - tk;
        }
        if (v_sounding(v) && tap && synth_tap[core != 0].p && v->trk < NTRK) {
            float *was = tap_was[core != 0];
            for (uint32_t j = 0; j < m; j++)
                was[j] = l[i + j] + r[i + j];
            voice_samples(s, v, l + i, r + i, s1 + i, s2 + i, (int)m);
            tap_voice(&synth_tap[core != 0], v, l + i, r + i, was, i, (int)m);
        } else if (v_sounding(v))
            voice_samples(s, v, l + i, r + i, s1 + i, s2 + i, (int)m);
        else
            v->pos = (uint16_t)(v->pos + m);
        if (v->pos >= SY_CHUNK)
            v->pos = 0;
        i += m;
    }
    if (timed) {
        tk = clk() - t0;
        synth_vblk[vi] += tk;
        if (n >= 32u && !(synth_vinfo[vi] & 32u) && v_sounding(v)) {
            float x = (float)tk / (float)n;
            v->cost_m = v->cost_m > 0.0f ? v->cost_m + (x - v->cost_m) * 0.25f : x;
            s->t[v->trk < NTRK ? v->trk : 0].cost_m = v->cost_m;
        }
        prof[NENGINE] += tc;
        prof[v->engine < NENGINE ? v->engine : 0] += tk - tc;
        if (tk > synth_vworst[0]) {
            synth_vworst[0] = tk;
            synth_vworst[1] = v->engine;
            synth_vworst[2] = n;
        }
    }
}

#define BUS_N 256
#ifdef PLAT_HOST
static float bus_px[2][2][BUS_N];
#else
static float bus_px[2][2][BUS_N] __attribute__((section(".pool")));
#endif
#define NSPLIT 3
#ifdef PLAT_HOST
static float bus_sp[2][NSPLIT][2][BUS_N];
#else
static float bus_sp[2][NSPLIT][2][BUS_N] __attribute__((section(".pool")));
#endif

static inline int slot_mode(const efx_slot_t *sl) { return sl->ef == EF_REVERB && sl->xt[0] < NRV ? sl->xt[0] : 0; }
static inline int slot_need(const synth_t *s, const efx_slot_t *sl)
{
    if (sl->ef == EF_DELAY)
        return efx_delay_blocks((int)sl->k[0], sl->xt[0], s->bpm, sl->at >= 0 && sl->mef == EF_DELAY ? sl->nb : 0, 0);
    return sl->ef > EF_OFF && sl->ef < NEF ? efx_need(sl->ef, slot_mode(sl), 0) : 0;
}
static int slot_grows(const synth_t *s, int i, int q, int need)
{
    efx_mask_t m = efx_send_used;
    for (int t = 0; t < NTRK; t++)
        for (int r = 0; r < 2; r++)
            if ((t != i || r != q) && s->t[t].sl[r].at >= 0)
                efx_mark(&m, s->t[t].sl[r].at, s->t[t].sl[r].nb);
    return efx_fit(&m, need) >= 0;
}
static void ins_alloc(synth_t *s)
{
    efx_mask_t used = efx_send_used;
    int freed = 0;
    for (int i = 0; i < NTRK; i++)
        for (int q = 0; q < 2; q++) {
            efx_slot_t *sl = &s->t[i].sl[q];
            int grown = 0;
            if (sl->at >= 0 && sl->ef == EF_DELAY && sl->mef == EF_DELAY) {
                const int need = slot_need(s, sl), c = sl->mmd & ~EFX_GROWN;
                if (need > sl->nb && slot_grows(s, i, q, need)) {
                    if (c == 1 || !sl->live)
                        grown = 1;
                    else
                        sl->fo = (uint8_t)(c ? c - 1 : EFX_GROW), sl->mmd = (uint8_t)(EFX_GROWN | sl->fo);
                } else
                    sl->mmd &= EFX_GROWN;
            }
            if (sl->at >= 0 && (efx_send_wait > 1 || sl->mef != sl->ef || grown ||
                                (sl->ef != EF_DELAY && sl->mmd != slot_mode(sl))))
                sl->at = -1, sl->nb = sl->clr = 0, freed = 1;
            if (sl->at >= 0)
                efx_mark(&used, sl->at, sl->nb);
        }
    if (freed && efx_send_wait == 1)
        return;
    for (int i = 0; i < NTRK; i++)
        for (int q = 0; q < 2; q++) {
            efx_slot_t *sl = &s->t[i].sl[q];
            int need = slot_need(s, sl), k;
            if (!need || sl->at >= 0)
                continue;
            if ((k = efx_fit(&used, need)) >= 0) {
                efx_mark(&used, k, need);
                sl->at = (int8_t)k;
                sl->nb = (uint8_t)need;
                sl->mmd = (uint8_t)(slot_mode(sl) | (sl->ef == EF_DELAY && sl->mef == EF_DELAY ? sl->mmd & EFX_GROWN : 0));
                sl->mef = sl->ef;
                sl->zef = EF_OFF;
                sl->clr = (uint8_t)need;
            }
        }
}
static uint32_t clr_fr;
static void slots_clear(synth_t *s, uint32_t n)
{
    int b, more = 0;
    clr_fr += n;
    b = (int)(clr_fr >> 6);
    clr_fr &= 63u;
    for (int i = 0; i < NTRK; i++)
        for (int q = 0; q < 2; q++) {
            efx_slot_t *sl = &s->t[i].sl[q];
            if (sl->at < 0 || !sl->clr)
                continue;
            b -= efx_clear_step(efx_pool[(int)sl->at], sl->nb, &sl->clr, b);
            more |= sl->clr;
        }
    if (!more)
        clr_fr = 0;
}
void synth_slots_mark(const synth_t *s, efx_mask_t *m, int skip)
{
    for (int i = 0; i < 2 * NTRK; i++) {
        const efx_slot_t *sl = &s->t[i >> 1].sl[i & 1];
        if (i != skip && sl->at >= 0)
            efx_mark(m, sl->at, sl->nb);
    }
}
static int slot_awake(const efx_slot_t *sl)
{
    return (sl->ef == EF_DELAY || sl->ef == EF_REVERB) && sl->at >= 0 && sl->zef == sl->ef &&
           efx_big_awake(efx_pool[(int)sl->at], sl->ef);
}
static void ins_tail_set(const synth_t *s, trk_t *t, uint32_t n)
{
    float sec = 0.1f;
    (void)s;
    for (int q = 0; q < 2; q++)
        if (t->sl[q].ef == EF_RUMBLE)
            sec = fm_maxf(sec, efx_rumble_secs(t->sl[q].k[0]));
    t->ins_tail = (uint16_t)(sec * SY_SR / (float)(n ? n : 256u) + 1.0f);
}
int synth_slot_nb(const synth_t *s, int trk, int q)
{
    const efx_slot_t *sl = &s->t[trk % NTRK].sl[q & 1];
    return sl->at >= 0 ? sl->nb : 0;
}
int synth_slot_wait(const synth_t *s, int i)
{
    return i >= 0 && i < 2 * NTRK && s->t[i >> 1].sl[i & 1].at < 0 ? slot_need(s, &s->t[i >> 1].sl[i & 1]) : 0;
}

static void bus_prepare(synth_t *s, uint32_t n)
{
    const uint8_t *gp = s->par[SY_GLFO_TRK];
    const int groute = (gp[TP_LX] & 15) | (gp[TP_LX2] & 15) << 4, last = s->nck - 1;
    uint32_t snd = 0;
    for (int i = 0; i < NVOICE; i++)
        if (s->v[i].trk < NTRK && v_sounding(&s->v[i]))
            snd |= 1u << s->v[i].trk;
    for (int i = 0; i < NTRK; i++) {
        trk_t *t = &s->t[i];
        const int kit = P(s, i, TP_ENGINE) == EG_DRUMLINE;
        const int ef0 = slot_ef(s, i, 0, kit), ef1 = slot_ef(s, i, 1, kit);   /* (each slot's effect once: voice_ring's too) */
        const int dest = t->ldest,
                  vr = kit ? 0 : ef0 == EF_RING ? 1 : ef1 == EF_RING ? 2 : 0;
        float off = t->loff[last], g = groute >> i & 1 ? s->goff[last] : 0.0f, vol, lev, ct = 0.0f;
        int gd = g != 0.0f ? gp[TP_LDEST] % NGD : -1;
        s->lead[i] = -1;
        t->nbus = t->nins = t->wowon = 0;
        for (int q = 0; q < 2; q++) {
            efx_slot_t *sl = &t->sl[q];
            int ef = q + 1 == vr ? EF_OFF : q ? ef1 : ef0;   /* (the voices' ring: not here) */
            const int md = PK(s, i, TP_SLOT[q][SL_X1], kit) & 127;
            ef = efx_slot_want(sl, ef, ef == EF_REVERB && md < NRV ? md : 0);   /* (another while it plays: the old
                                                  * one a block more, to dry) */
            sl->ef = (uint8_t)ef;
            if (ef == EF_OFF) {
                if (!sl->live)
                    sl->live = (uint8_t)(snd >> i & 1u);
                continue;
            }
            for (int j = 0; !sl->fo && j < 3; j++) {
                const int p = TP_SLOT[q][SL_K1 + j];
                sl->k[j] = kit ? (float)(PK(s, i, p, 1) & 127)
                               : fm_clampf(pfs(s, i, p, dest, off) + (q == 0 && j == 0 && gd == GD_CHAR ? g : 0.0f), 0.0f,
                                           127.0f);
            }
            for (int j = 0; !sl->fo && j < 4; j++)
                sl->xt[j] = (uint8_t)(PK(s, i, TP_SLOT[q][SL_X1 + j], kit) & 127);
            if (!sl->fo)
                sl->mix = (uint8_t)(PK(s, i, TP_SLOT[q][SL_MIX], kit) & 127);
            t->nbus++;
            t->nins = (uint8_t)(t->nins + !efx_is_char(ef));
            if (ef == EF_TAPE && !kit) {
                t->wowon = 1;
                ct += (2.0f + 8.0f * (sl->k[0] * (1.0f / 127.0f))) * (float)sl->mix * (1.0f / 127.0f);
            }
        }
        if (!t->nbus && !kit && ((t->perf.mute & 2u) || t->wetq))
            t->nbus = 1;
        {
            int tv = P2(s, i, TP_TILT);
            if (!t->nbus && !kit && tv != 0 && tv != 64)
                t->nbus = 1;
        }
        if (!t->nbus || kit)
            continue;
        vol = pf(s, i, TP_VOLUME, dest, off) * (1.0f / 127.0f);
        lev = tp_level_gain(P(s, i, TP_LEVEL)) * (100.0f / 127.0f);
        t->bus_gn = vol * vol * lev * 0.70710678f *
                    (1.0f - 0.6f * fm_clampf(pf(s, i, TP_RES, dest, off) * (1.0f / 127.0f), 0.0f, 1.0f));
        t->bus_s1 = fm_clampf((float)(P(s, i, TP_SEND1) + t->perf.send1) + (gd == GD_SEND1 ? g : 0.0f), 0.0f, 127.0f) * (1.0f / 127.0f);
        t->bus_s2 = fm_clampf((float)(P(s, i, TP_SEND2) + t->perf.send2) + (gd == GD_SEND2 ? g : 0.0f), 0.0f, 127.0f) * (1.0f / 127.0f);
        if (t->wowon)
            for (int k = 0; k < s->nck; k++) {
                t->wow[0] = wrap1(t->wow[0] + 0.55f * CHUNK_S);
                t->wow[1] = wrap1(t->wow[1] + 6.1f * CHUNK_S);
                t->wowc[k] = ct * (fm_sin_turns(t->wow[0]) + 0.25f * fm_sin_turns(t->wow[1]));
            }
    }
    ins_alloc(s);
    slots_clear(s, n);
    {
        uint32_t had = 0;
        for (int i = 0; i < NVOICE; i++)
            had |= s->grp[i] ? 1u << (s->grp[i] - 1) : 0u;
        for (int i = 0; i < NVOICE; i++) {
            voice_t *v = &s->v[i];
            const int was = s->grp[i];
            s->grp[i] = 0;
            if (v->trk < NTRK && s->t[v->trk].nbus && v_sounding(v)) {
                s->grp[i] = (uint8_t)(v->trk + 1);
                if (s->lead[v->trk] < 0)
                    s->lead[v->trk] = (int8_t)i;
            }
            if (was != s->grp[i] && v_sounding(v) && !v->fresh) {
                trk_t *t = &s->t[v->trk];
                if (was) {
                    v->glc *= t->bus_g;
                    v->grc *= t->bus_g;
                } else {
                    if (!(had >> v->trk & 1u))
                        t->bus_g = t->bus_gn;
                    if (t->bus_g > 0.0f) {
                        v->glc /= t->bus_g;
                        v->grc /= t->bus_g;
                    }
                }
            }
        }
    }
    for (int i = 0; i < NTRK; i++)
        s->split[i] = -1;
    if (s->split_on && n <= BUS_N) {
        int cost[NTRK] = {0}, cnt[NTRK] = {0};
        for (int i = 0; i < NVOICE; i++)
            if (s->grp[i]) {
                cost[s->grp[i] - 1] += synth_voice_cost(s, i);
                cnt[s->grp[i] - 1]++;
            }
        for (int k = 0; k < NSPLIT; k++) {
            int best = -1;
            for (int i = 0; i < NTRK; i++)
                if (cnt[i] >= 2 && s->split[i] < 0 && !(s->drum_trk >> i & 1u) && (best < 0 || cost[i] > cost[best]))
                    best = i;
            if (best < 0)
                break;
            s->split[best] = (int8_t)k;
            s->lead[best] = -1;
            for (int c = s->split_on == 2; c < 2; c++)
                for (uint32_t j = 0; j < n; j++)
                    bus_sp[c][k][0][j] = bus_sp[c][k][1][j] = 0.0f;
        }
    }
    for (int i = 0; i < NTRK; i++) {
        trk_t *t = &s->t[i];
        float e = 0.0f;
        if (!t->nbus || P(s, i, TP_ENGINE) == EG_DRUMLINE)
            continue;
        if (s->lead[i] >= 0 || s->split[i] >= 0) {
            ins_tail_set(s, t, n);
            continue;
        }
        for (int q = 0; q < 2; q++) {
            const efx_slot_t *sl = &t->sl[q];
            const float *z = sl->u.ch.z;
            if (efx_is_char(sl->ef) && sl->zef == sl->ef)
                e += fm_fabsf(z[0]) + fm_fabsf(z[1]) + fm_fabsf(z[2]) + fm_fabsf(z[3]) + fm_fabsf(z[6]) + fm_fabsf(z[7]);
        }
        if (t->ins_tail)
            t->ins_tail--;
        if (e < 1e-5f && !t->ins_tail && !slot_awake(&t->sl[0]) && !slot_awake(&t->sl[1]))
            continue;
        for (int vi = 0; vi < NVOICE; vi++)
            if (!s->grp[vi] && !v_sounding(&s->v[vi])) {
                s->grp[vi] = (uint8_t)(i + 1);
                s->lead[i] = (int8_t)vi;
                break;
            }
    }
}

static void slot_run(synth_t *s, trk_t *t, efx_slot_t *sl, int kit, float *bl, float *br, uint32_t n)
{
    efx_slot_run(sl, kit, s->bpm, t->ins_in, sl->at >= 0 ? efx_pool[(int)sl->at] : 0, bl, br, n);
}
static void bus_out(synth_t *s, int core, int trk, float *bl, float *br, float *l, float *r, float *s1, float *s2,
                    uint32_t n, uint32_t at)
{
    trk_t *t = &s->t[trk];
    float g = t->bus_g, dg = (t->bus_gn - g) / (float)n;
    const float k1 = t->bus_s1, k2 = t->bus_s2;
    slot_run(s, t, &t->sl[0], 0, bl, br, n);
    slot_run(s, t, &t->sl[1], 0, bl, br, n);
    {
        int tv = P2(s, trk, TP_TILT);
        if (tv != 0 && tv != 64) {
            float tg = (float)(tv - 64) * (0.75f / 63.0f);
            float lpl = t->tilt_lp[0], lpr = t->tilt_lp[1];
            for (uint32_t j = 0; j < n; j++) {
                lpl += 0.12f * (bl[j] - lpl);
                lpr += 0.12f * (br[j] - lpr);
                bl[j] += tg * ((bl[j] - lpl) - lpl);
                br[j] += tg * ((br[j] - lpr) - lpr);
            }
            t->tilt_lp[0] = fm_flush(lpl);
            t->tilt_lp[1] = fm_flush(lpr);
        }
    }
    {
        const int has_s1 = k1 != 0.0f, has_s2 = k2 != 0.0f, sends = has_s1 || has_s2;
        if (!t->wetq && !(t->perf.mute & 2u)) {
            for (uint32_t j = 0; j < n; j++) {
                float ol = bl[j] * g, or_ = br[j] * g;
                g += dg;
                l[j] += ol;
                r[j] += or_;
                if (sends) {
                    float mono = (ol + or_) * 0.5f;
                    if (has_s1) s1[j] += mono * k1;
                    if (has_s2) s2[j] += mono * k2;
                }
                bl[j] = ol + or_;
            }
        } else {
            const int q0 = t->wetq, st = (int)((n * 255u + 219u) / 220u);
            const int q1 = t->perf.mute & 2u ? (q0 + st > 255 ? 255 : q0 + st) : (q0 - st < 0 ? 0 : q0 - st);
            float d = (float)(255 - q0) * (1.0f / 255.0f), dd = (float)(q0 - q1) * (1.0f / 255.0f) / (float)n;
            for (uint32_t j = 0; j < n; j++) {
                float ol = bl[j] * g, or_ = br[j] * g;
                g += dg;
                d += dd;
                l[j] += ol * d;
                r[j] += or_ * d;
                if (sends) {
                    float mono = (ol + or_) * 0.5f;
                    if (has_s1) s1[j] += mono * k1;
                    if (has_s2) s2[j] += mono * k2;
                }
                bl[j] = ol + or_;
            }
            t->wetq = (uint8_t)q1;
        }
    }
    t->bus_g = t->bus_gn;
    if (synth_tap[core != 0].p) {
        const synth_tap_t *tp = &synth_tap[core != 0];
        const float k = tp->k * 0.70710678f;
        for (uint32_t j = 0; j < n; j++) {
            uint32_t f = at + j;
            int16_t *q = (f < tp->run ? tp->p + f * tp->stride : tp->p2 + (f - tp->run) * tp->stride) + trk;
            float x = fm_clampf(bl[j] * k, -65536.0f, 65536.0f) + (float)*q;
            *q = (int16_t)(x > 32767.0f ? 32767 : x < -32768.0f ? -32768 : (int32_t)x);
        }
    }
}
static void bus_piece(synth_t *s, int core, int trk, float *l, float *r, float *s1, float *s2, uint32_t n, uint32_t at)
{
    float *bl = bus_px[core != 0][0], *br = bus_px[core != 0][1];
    for (uint32_t j = 0; j < n; j++)
        bl[j] = br[j] = 0.0f;
    for (int i = 0; i < NVOICE; i++)
        if (s->grp[i] == trk + 1)
            voice_render(s, core, i, bl, br, s1, s2, n, 0);
    bus_out(s, core, trk, bl, br, l, r, s1, s2, n, at);
}
static void bus_render(synth_t *s, int core, int trk, float *l, float *r, float *s1, float *s2, uint32_t n)
{
    for (uint32_t at = 0; at < n; at += BUS_N) {
        uint32_t m = n - at < BUS_N ? n - at : BUS_N;
        bus_piece(s, core, trk, l + at, r + at, s1 + at, s2 + at, m, at);
    }
}
void synth_render_on(synth_t *s, int core, int v0, int v1, float *l, float *r, float *s1, float *s2, uint32_t n)
{
    if (v0 < 0)
        v0 = 0;
    if (v1 > NVOICE)
        v1 = NVOICE;
    for (int vi = v0; vi < v1; vi++) {
        if (s->grp[vi] && s->split[s->grp[vi] - 1] >= 0) {
            float (*pr)[BUS_N] = bus_sp[core != 0][(int)s->split[s->grp[vi] - 1]];
            voice_render(s, core, vi, pr[0], pr[1], s1, s2, n, 0);
        } else if (!s->grp[vi])
            voice_render(s, core, vi, l, r, s1, s2, n, 1);
        else if (s->lead[s->grp[vi] - 1] == vi)
            bus_render(s, core, s->grp[vi] - 1, l, r, s1, s2, n);
    }
}
void synth_render(synth_t *s, int v0, int v1, float *l, float *r, float *s1, float *s2, uint32_t n)
{
    synth_render_on(s, v0 == 0 && v1 < NVOICE, v0, v1, l, r, s1, s2, n);
}
void synth_bus_join(synth_t *s, float *l, float *r, float *s1, float *s2, uint32_t n)
{
    for (int trk = 0; trk < NTRK; trk++) {
        int k = s->split[trk];
        if (k < 0 || n > BUS_N)
            continue;
        float *bl = bus_sp[0][k][0], *br = bus_sp[0][k][1];
        const float *cl = bus_sp[1][k][0], *cr = bus_sp[1][k][1];
        for (uint32_t j = 0; j < n; j++) {
            bl[j] += cl[j];
            br[j] += cr[j];
        }
        bus_out(s, 0, trk, bl, br, l, r, s1, s2, n, 0);
    }
}
void synth_split(synth_t *s, int on) { s->split_on = (uint8_t)(on == 2 ? 2 : on != 0); }
void synth_drum_tracks(synth_t *s, uint32_t mask) { s->drum_trk = (uint8_t)mask; }
int synth_voice_trk(const synth_t *s, int vi) { return vi >= 0 && vi < NVOICE ? s->v[vi].trk : -1; }
void synth_split_ready(synth_t *s, uint32_t n)
{
    if (s->split_on != 2 || n > BUS_N)
        return;
    for (int trk = 0; trk < NTRK; trk++)
        if (s->split[trk] >= 0)
            for (uint32_t j = 0; j < n; j++)
                bus_sp[0][s->split[trk]][0][j] = bus_sp[0][s->split[trk]][1][j] = 0.0f;
}
_Static_assert(NSPLIT >= 2, "synth_kit_scratch: five buffers in the first core's pairs");
float *synth_kit_scratch(int k)
{
    switch (k) {
    case 0: return bus_px[0][0];
    case 1: return bus_px[0][1];
    case 2: return bus_sp[0][0][0];
    case 3: return bus_sp[0][0][1];
    default: return bus_sp[0][1][0];
    }
}
void synth_kit_slots(synth_t *s, int trk, float *l, float *r, const float *kick, uint32_t n)
{
    if (trk < 0 || trk >= NTRK)
        return;
    s->t[trk].ins_in = kick;
    slot_run(s, &s->t[trk], &s->t[trk].sl[0], 1, l, r, n);
    slot_run(s, &s->t[trk], &s->t[trk].sl[1], 1, l, r, n);
    s->t[trk].ins_in = 0;
}
int synth_slots_ring(synth_t *s, int trk, int sounding, uint32_t n)
{
    if (trk < 0 || trk >= NTRK)
        return 0;
    trk_t *t = &s->t[trk];
    if (!t->nins)
        return t->ins_tail = 0, sounding;
    if (sounding) {
        ins_tail_set(s, t, n);
        return 1;
    }
    if (t->ins_tail)
        t->ins_tail--;
    return t->ins_tail != 0 || slot_awake(&t->sl[0]) || slot_awake(&t->sl[1]);
}
void synth_bus_reset(synth_t *s, int core)
{
    for (int trk = 0; trk < NTRK; trk++)
        if (s->split[trk] >= 0)
            for (int j = 0; j < BUS_N; j++)
                bus_sp[core != 0][s->split[trk]][0][j] = bus_sp[core != 0][s->split[trk]][1][j] = 0.0f;
}
int synth_sounding(const synth_t *s, int v0, int v1)
{
    for (int i = v0 < 0 ? 0 : v0; i < v1 && i < NVOICE; i++)
        if (v_sounding(&s->v[i]))
            return 1;
    return 0;
}
static __attribute__((noinline)) const voice_t *slc_newest(const synth_t *s, int trk)
{
    int best = -1;
    for (int i = 0; i < NVOICE; i++) {
        const voice_t *v = &s->v[i];
        if (v->trk != trk || v->c.src != FL_SAMPLE ||
            !fl_is_slice((int)v->c.ex[7]) ||
            v->amp.stage == ENV_OFF || v->steal_phase == 1 || v->o[4] < 0.5f || v->o[3] > 0.5f)
            continue;
        if (best < 0 || v->age > s->v[best].age)
            best = i;
    }
    return best < 0 ? 0 : &s->v[best];
}
int synth_slice_now(const synth_t *s, int trk, int *slice, int32_t *pos)
{
    const voice_t *v = slc_newest(s, trk);
    if (!v)
        return 0;
    *slice = (int)v->o[2];
    *pos = (int32_t)v->o[0];
    return 1;
}
#ifdef PLAT_HOST
int synth_held(const synth_t *s)                 /* (the simulator's) */
{
    int n = 0;
    for (int i = 0; i < NVOICE; i++)
        n += s->v[i].amp.stage != ENV_OFF && (s->v[i].held || (s->v[i].steal_phase == 1 && s->v[i].pend_held));
    return n;
}
#endif
int synth_slice_at(const synth_t *s, int trk, synth_slice_t *q)
{
    const voice_t *v = slc_newest(s, trk);
    if (!v)
        return 0;
    q->smp = (int)v->c.ex[6];
    q->pos = (int32_t)v->o[0];
    if (v->c.ex[7] == (float)FSM_SLICEC && v->o[14] > 0.0f) {   /* the points kept as the slice began */
        q->a = (int32_t)v->o[13];
        q->b = (int32_t)v->o[14];
    } else {                                     /* an even slice, worked out as it plays */
        const int ns = (int)v->c.ex[1], k = (int)v->o[2];
        const smp_t *sm = smp_get(q->smp);
        const smp_pts_t even = {0, 0};
        if (!sm || k < 0 || k >= ns)
            return 0;
        q->a = (int32_t)smp_cut_at(even, sm->n, ns, k);
        q->b = (int32_t)smp_cut_at(even, sm->n, ns, k + 1);
    }
    return 1;
}
int synth_voices_used(const synth_t *s)
{
    int n = 0;
    for (int i = 0; i < NVOICE; i++)
        n += v_sounding(&s->v[i]);
    return n;
}

/* ------------------------------------------------------- parameter info --- */
static const tp_info_t FIXED[NTP_SOUND + 13] = {
    {"engine", 0, NENGINE - 1, 0, PK_NAMES, EG_NAME}, {"source", 0, NFL_SRC - 1, 0, PK_NAMES, FL_SRC_N},
    {"wave", 0, 127, 64, PK_NN, 0},                   {"detune", 0, 127, 24, PK_NN, 0},
    {"voices", 1, KNIT_MAX, 1, PK_NUM, 0},
    {"mode", 0, 3, VM_POLY, PK_NAMES, VMODE_N},       {"porta", 0, 127, 0, PK_NUM, 0},
    {"bend", 0, 8, 2, PK_NAMES, BEND_N},              {"volume", 0, 127, 100, PK_PCT, 0},
    {"attack", 0, ENV_HI, 0, PK_MS, 0},               {"decay", 0, ENV_HI, 60, PK_MS, 0},
    {"sustain", 0, 127, 100, PK_PCT, 0},              {"release", 0, ENV_HI, 40, PK_MS, 0},
    {"attack", 0, ENV_HI, 0, PK_MS, 0},               {"decay", 0, ENV_HI, 60, PK_MS, 0},
    {"sustain", 0, 127, 0, PK_PCT, 0},                {"release", 0, ENV_HI, 40, PK_MS, 0},
    {"cutoff", 0, 127, 110, PK_HZ, 0},                {"reso", 0, 127, 20, PK_PCT, 0},
    {"env", 0, 127, 64, PK_BIP, 0},                   {"keytrack", 0, 127, 64, PK_PCT, 0},
    {"type", 0, NFT - 1, FT_LP24, PK_NAMES, FTYPE_N}, {"fx I", 0, 127, 0, PK_PCT, 0},
    {"fx II", 0, 127, 0, PK_PCT, 0},
    {"type", 0, NLT - 1, LT_OFF, PK_NAMES, LTYPE_N},  {"rate", 0, 127, 3, PK_HZ_SYNC, 0},
    {"amount", 0, 127, 64, PK_BIP, 0},                {"target", 0, NLD - 1, LD_FILTER, PK_NAMES, LDEST_N},
    {"control", 0, 3, 0, PK_NUM, 0},                    {"shape", 0, 4, 1, PK_NAMES, VSHAPE_N},
    {"effect", 0, NEF - 1, EF_OFF, PK_NAMES, EF_N},   {"amount", 0, 127, 64, PK_PCT, 0},
    {"tone", 0, 127, 64, PK_BIP, 0},                  {"mix", 0, 127, 127, PK_PCT, 0},
    {"tune", 40, 88, 64, PK_BIPST, 0},                {"level", 0, 127, 0, PK_PCT, 0},
    {"sub", 0, 127, 0, PK_PCT, 0},                    {"width", 0, 127, 0, PK_PCT, 0},
    {"octave", 0, 4, 2, PK_NAMES, OCT_N},
    {"player", 0, NPL - 1, PL_OFF, PK_NAMES, PLAYER_N}, {"rate", 0, NARPSPD - 1, ARP_1_16, PK_NAMES, ARPSPD_N},
    {"pattern", 0, 5, 0, PK_NAMES, ARPPAT_N},         {"range", 1, 4, 1, PK_NUM, 0},
    {"hold", 0, 1, 0, PK_SWITCH, 0},                  {"gate", ARP_GATE_LO, 127, 64, PK_PCT, 0},
    {"style", 0, 5, 0, PK_NAMES, ARPSTY_N},           {"glide", 0, 2, 0, PK_NAMES, ARPGLD_N},
    {"stereo", 0, 2, 0, PK_NAMES, ARPSTE_N},          {"level", 0, 127, 100, PK_FADER, 0},
    {"pan", 0, 127, 64, PK_BIP, 0},                   {"follow", 0, NBM - 1, 1, PK_NAMES, BRAIN_N},
    {"midi out", 0, TP_CHAN_MAX, 1, PK_NUM, 0}};

static const tp_info_t DRUMP[DP_N] = {
    {"model", 0, NDM - 1, 0, PK_NAMES, DM_NAME}, {"knob 1", 0, 127, 64, PK_NN, 0},
    {"knob 2", 0, 127, 64, PK_NN, 0},            {"knob 3", 0, 127, 64, PK_NN, 0},
    {"knob 4", 0, 127, 64, PK_NN, 0},            {"random", 0, 127, 0, PK_PCT, 0},
    {"pan", 0, 127, 64, PK_BIP, 0},              {"volume", 0, 127, 76, PK_DB, 0},
    {"mode", 0, NPM - 1, PM_ONESHOT, PK_NAMES, PM_NAME}, {"attack", 0, 127, 0, PK_DMS, 0},
    {"hold", 0, 127, 0, PK_DMS, 0},              {"decay", 0, 127, 127, PK_DECAY, 0},
    {"delay", 0, 127, 0, PK_LAGMS, 0},             {"cutoff", 0, 127, 127, PK_HZ, 0},
    {"reso", 0, 127, 0, PK_PCT, 0},              {"env", 0, 127, 64, PK_BIP, 0},
    {"drive", 0, 127, 0, PK_PCT, 0},             {"type", 0, NDF - 1, DF_OFF, PK_NAMES, DFTYPE_N},
    {"fx I", 0, 127, 0, PK_PCT, 0},              {"fx II", 0, 127, 0, PK_PCT, 0}};
static const tp_info_t DRUMENV[4] = {{"delay", 0, 127, 0, PK_PCT, 0}, {"attack", 0, 127, 0, PK_PCT, 0},
                                     {"random", 0, 127, 0, PK_PCT, 0}, {"length", 0, 127, 64, PK_PCT, 0}};
static const tp_info_t DRUMFLT[4] = {{"low cut", 0, 127, 0, PK_HZ, 0}, {"comp", 0, 127, 0, PK_PCT, 0},
                                     {"drive", 0, 127, 0, PK_PCT, 0}, {"high cut", 0, 127, 127, PK_HZ, 0}};
static const tp_info_t NONE_P = {"-", 0, 0, 0, PK_NUM, 0};

/* EG_FLORA Gen 1 dynamic knobs (TP_E2, TP_E3, TP_E4) per FL_* source */
static const tp_info_t FL_SRC_P = {"source", 0, NFL_SRC - 1, FL_ANALOG, PK_NAMES, FL_SRC_N};
static const tp_info_t FL_KNOB_P[NFL_SRC][3] = {
    /* FL_ANALOG */ {{"wave", 0, 127, 64, PK_NN, 0}, {"detune", 0, 127, 24, PK_NN, 0}, {"voices", 1, KNIT_MAX, 1, PK_NUM, 0}},
    /* FL_WT     */ {{"table", 0, WT_NTABLE - 1, 0, PK_NAMES, WTNAME_N}, {"scan", 0, 127, 40, PK_NN, 0}, {"warp", 0, 127, 0, PK_NN, 0}},
    /* FL_FM     */ {{"ratio", 0, RO_NRATIO - 1, 3, PK_NUM, 0}, {"depth", 0, 127, 48, PK_NN, 0}, {"feedbk", 0, 127, 16, PK_NN, 0}},
    /* FL_CHORD  */ {{"chord", 0, TT_NCHORD - 1, 3, PK_NAMES, TT_CHORD_N}, {"spread", 0, 127, 64, PK_NN, 0}, {"shape", 0, 127, 50, PK_NN, 0}},
    /* FL_MODAL  */ {{"model", 0, NFL_MAT - 1, 0, PK_NAMES, FL_MAT_N}, {"bright", 0, 127, 72, PK_NN, 0}, {"damp", 0, 127, 36, PK_NN, 0}},
    /* FL_SAMPLE */ {{"sample", 0, 127, 5, PK_SAMPLE, 0}, {"start", 0, 127, 0, PK_PCT, 0}, {"mode", 0, NFSM - 1, FSM_ONESHOT, PK_NAMES, FSM_N}}};

static const tp_info_t FL_G2MODE_P = {"gen 2", 0, NFG2 - 1, FG2_OFF, PK_NAMES, FG2_N};
static const tp_info_t FL_G2SHAPE_P = {"shape", 0, 127, 64, PK_NN, 0};
static const tp_info_t FL_G2COLOR_P = {"color", 40, 88, 64, PK_PCT, 0};
static const tp_info_t FL_G2FINE_P = {"fine", 14, 114, 64, PK_CENT, 0};
static const tp_info_t FL_MOD_P[4] = {
    {"shaper", 0, 127, 0, PK_PCT, 0},
    {"env>mod", 0, 127, 64, PK_BIP, 0},
    {"env dst", 0, NFMD - 1, FMD_TIMBRE, PK_NAMES, FMD_N},
    {"sub wav", 0, NKS - 1, KS_SINE, PK_NAMES, KSUB_N}};
static const tp_info_t FL_DRIFT_P = {"drift", 0, 127, 0, PK_PCT, 0};
static const tp_info_t FL_PENV_P = {"pitch env", 0, 127, 0, PK_PCT, 0};
static const tp_info_t FL_VEL_P = {"vel sens", 0, 127, 0, PK_PCT, 0};
static const tp_info_t FL_DUCK_P = {"sc duck", 0, 127, 0, PK_PCT, 0};
static const tp_info_t FL_TILT_P = {"tilt eq", 0, 127, 64, PK_BIP, 0};
static const tp_info_t HPF_P = {"low cut", 0, 127, 0, PK_LOWCUT, 0};
static const tp_info_t RUP_P = {"oct up", 0, 3, 0, PK_NUM, 0};
static const tp_info_t ITYPE_P = {"effect", 0, NEF - 1, EF_OFF, PK_NAMES, EF_N};
static const tp_info_t SMIX_P = {"mix", 0, 127, 127, PK_PCT, 0};
static const tp_info_t INS_ANY_P = {"", 0, 127, 0, PK_NN, 0};
static const char *const JUNO_N[3] = {"I", "II", "I+II"};

static const tp_info_t MIDI_X_P[4] = {{"cc", 0, 127, 0, PK_NN, 0}, {"cc", 0, 127, 64, PK_NN, 0},
                                      {"cc", 0, 127, 0, PK_NN, 0}, {"cc", 0, 127, 0, PK_NN, 0}};
static const tp_info_t MIDI_CC_P[8] = {{"knob 1", 0, NMIDI_CC - 1, 74, PK_NUM, 0}, {"knob 2", 0, NMIDI_CC - 1, 71, PK_NUM, 0},
                                       {"knob 3", 0, NMIDI_CC - 1, 73, PK_NUM, 0}, {"knob 4", 0, NMIDI_CC - 1, 72, PK_NUM, 0},
                                       {"knob 5", 0, NMIDI_CC - 1, 1, PK_NUM, 0},  {"knob 6", 0, NMIDI_CC - 1, 75, PK_NUM, 0},
                                       {"knob 7", 0, NMIDI_CC - 1, 91, PK_NUM, 0}, {"knob 8", 0, NMIDI_CC - 1, 93, PK_NUM, 0}};
static char cc_ring[16][8];
static const tp_info_t STRUM_P[4] = {{"roll", 0, 63, 30, PK_NUM, 0}, {"pattern", 0, 3, 0, PK_NAMES, MPAT_N},
                                     {"-", 0, 0, 0, PK_NUM, 0}, {"hold", 0, 1, 0, PK_SWITCH, 0}};
static const tp_info_t RAND_P[8] = {
    {"density", 0, 127, 64, PK_PCT, 0}, {"new note", 0, 127, 32, PK_PCT, 0},
    {"new beat", 0, 127, 32, PK_PCT, 0}, {"oct down", 0, 3, 0, PK_NUM, 0},
    {"late %", 0, 127, 0, PK_PCT, 0}, {"length", 1, 64, 16, PK_NUM, 0},
    {"vel %", 0, 127, 0, PK_PCT, 0}, {"gate %", 0, 127, 0, PK_PCT, 0}};

static const tp_info_t LFO_SPEED_DUCK = {"source", 0, DUCK_KICK, 0, PK_NAMES, DUCK_N};
static const tp_info_t LFO_AMT[NLT] = {{"-", 0, 0, 0, PK_NUM, 0}, {"amount", 0, 127, 64, PK_BIP, 0},
                                       {"vibrato", 0, 127, 64, PK_BIP, 0}, {"amount", 0, 127, 64, PK_PCT, 0},
                                       {"amount", 0, 127, 80, PK_PCT, 0}};
static const tp_info_t LFO_DEST_TREM = {"volume", 0, 127, 96, PK_BIP, 0};
static const tp_info_t LFO_DEST_DUCK = {"hold", 0, 127, 54, PK_MS, 0};
static const tp_info_t LFO_X_TREM = {"envelope", 0, 127, 64, PK_FADE, 0};
static const tp_info_t LFO_X_DUCK = {"release", 0, 127, 76, PK_MS, 0};
static const tp_info_t LFO_X2_TREM = {"shape", 0, 4, 0, PK_NAMES, TSHAPE_N};
static const tp_info_t LFO_X2_RAND = {"envelope", 0, 127, 64, PK_FADE, 0};
static const tp_info_t LFO_PARAM_ENV = {"control", 0, 3, 0, PK_NAMES, ENVP_N};
static const tp_info_t LFO_PARAM_FLT = {"control", 0, 4, 0, PK_NAMES, FLTP_N};   /* (4: lfo_ext's low cut) */
static const tp_info_t LFO_PARAM_AMP = {"control", 0, 3, 0, PK_NAMES, AMPP_N};
#ifdef PLAT_HOST
#define SY_SPARE
#else
#define SY_SPARE __attribute__((section(".spare")))
#endif
/* the LFO's control knob on the synth module, for the track asked last (lparam_of: the UI's, the main loop's only, one
 * at a time): the source's four knobs' names, then lfo_ext's */
static tp_info_t lparam SY_SPARE;
static const char *lpname[4 + LX_EXT] SY_SPARE;
static const tp_info_t *lparam_of(const uint8_t *par)
{
    int n = 0, p;
    for (; n < 4; n++)
        lpname[n] = FL_LFO_SYN_N[par[TP_E1] % NFL_SRC][n];
    while (n < 4 + LX_EXT && (p = lfo_ext(par, LD_SYNTH, n - 4)) != LD_NONE)
        lpname[n++] = tp_info_par(p, par)->name;
    lparam = LFO_PARAM_ENV;
    lparam.names = lpname;
    lparam.hi = (uint8_t)(n - 1);
    return &lparam;
}
static tp_info_t dk_ring[16] SY_SPARE;
static uint8_t dk_at;
static const tp_info_t DRUMX_P = {"knob 5", 0, 127, 0, PK_NN, 0};

static const tp_info_t *slot_info(const uint8_t *par, int q, int j)
{
    static tp_info_t ring[8];
    static uint8_t at;
    static const uint8_t KIND[7] = {PK_NN, PK_PCT, PK_BIP, PK_HZ_SYNC, PK_NAMES, PK_NUM, PK_NUM};
    int ef = par[TP_SLOT[q][SL_EF]], k = j <= SL_K3 ? j - SL_K1 : 3 + j - SL_X1;
    const char *nm;
    tp_info_t *i;
    if (j == SL_EF)
        return q ? &ITYPE_P : &FIXED[TP_CTYPE];
    if (j == SL_MIX)
        return q ? &SMIX_P : &FIXED[TP_CMIX];
    ef = ef < NEF ? ef : EF_OFF;
    nm = efx_knob_word(ef, par[TP_SLOT[q][SL_X1]], k);
    i = &ring[at++ & 7u];
    *i = (tp_info_t){nm && ef ? nm : "-", 0, 127, 0, PK_NUM, 0};
    if (!nm || !ef || nm[0] == '-')
        return i;
    if (k < 3) {
        i->def = EFX[ef].def[k];
        i->kind = KIND[EFX[ef].kind[k]];
        if (EFX[ef].kind[k] == EK_LIST)
            i->hi = 2, i->names = JUNO_N;
    } else {
        i->def = EFX[ef].xdef[k - 3];
        i->kind = PK_NN;
        if (ef == EF_REVERB && k == 3)
            i->hi = NRV - 1, i->kind = PK_NAMES, i->names = RV_NAME;
    }
    return i;
}

static const tp_info_t *dknob_of(int m, int k)
{
    const char *nm = dm_knob_name(m, k);
    tp_info_t *i;
    if (k >= dm_knobs(m) || !nm)
        return &NONE_P;
    i = &dk_ring[dk_at++ & 15u];
    *i = k < 4 ? DRUMP[DP_K1 + k] : DRUMX_P;
    i->name = nm;
    i->def = k < 4 ? DM_DEFAULT[m][k] : DM_DEFAULT2[m][k - 4];
    if ((m == DM_SOPHIE || m == DM_CLANG) && k == 4) {
        i->kind = PK_NAMES;
        i->hi = (uint8_t)(m == DM_SOPHIE ? 6 : 3);
        i->names = m == DM_SOPHIE ? SPH_MODEL_N : CLANG_MODEL_N;
    }
    if ((m == DM_SOPHIE && k == 6) || (m == DM_CLANG && k == 5))
        i->kind = PK_BIP;
    if (DM_IS909(m) && ((m == DM_909KICK && k == 6) || ((m == DM_909SNARE || m == DM_909TOM) && k == 5) ||
                        (m == DM_909RIM && k == 2) || (m >= DM_909CLAP && k == 3))) {
        i->kind = PK_NAMES;
        i->hi = 6;
        i->names = DM9_SHAPE_N;
    }
    if (m == DM_909TOM && k == 3) {
        i->kind = PK_NAMES;
        i->hi = 2;
        i->names = DM9_SIZE_N;
    }
    if (m == DM_SAMPLE) {
        static const uint8_t KIND[4] = {PK_SAMPLE, PK_BIPST, PK_PCT, PK_SWITCH};
        i->kind = KIND[k];
        i->lo = (uint8_t)(k == 1 ? 40 : 0);
        i->hi = (uint8_t)(k == 0 ? smp_slots() - 1 : k == 1 ? 88 : k == 3 ? 1 : 127);
    }
    return i;
}

#define NME_TARGET 23
/* the mod envelopes' values (synth.h ME_*): the target (0 off, then 1 + ME_TARGET's), the amp envelope's times */
static const tp_info_t ME_P[ME_N] = {{"target", 0, NME_TARGET, 0, PK_NUM, 0}, {"attack", 0, ENV_HI, 0, PK_MS, 0},
                                     {"decay", 0, ENV_HI, 64, PK_MS, 0}, {"sustain", 0, 127, 0, PK_PCT, 0},
                                     {"release", 0, ENV_HI, 64, PK_MS, 0}, {"amount", 0, 127, 64, PK_BIP, 0},
                                     {"loop", 0, 1, 0, PK_SWITCH, 0}};
const tp_info_t *tp_info(int p, int engine)
{
    if (engine < 0 || engine >= NENGINE)
        engine = EG_FLORA;
    if (p >= TP_E1 && p <= TP_E4) {
        if (engine == EG_MIDI)
            return &MIDI_X_P[p - TP_E1];
        if (engine == EG_DRUMLINE)
            return &NONE_P;
        return p == TP_E1 ? &FL_SRC_P : &FL_KNOB_P[FL_ANALOG][p - TP_E2];
    }
    if (engine == EG_MIDI && midi_cc_of(p) >= 0)
        return &MIDI_CC_P[midi_cc_of(p)];
    if (p >= TP_X1 && p <= TP_X4)
        return engine == EG_MIDI ? &MIDI_X_P[p - TP_X1] : &FIXED[p];
    if (engine == EG_DRUMLINE) {
        if (p >= TP_A && p <= TP_R)
            return &DRUMENV[p - TP_A];
        if (p >= TP_CUT && p <= TP_KTRK)
            return &DRUMFLT[p - TP_CUT];
    }
    if (tp_is_dkey(p))
        return &DRUMP[(p - TP_DRUM0) % DP_N];
    if (tp_is_dknob2(p))
        return &DRUMX_P;
    if (p == TP_O2FINE)
        return &FL_G2FINE_P;
    if (p == TP_O2WAVE)
        return &FL_G2MODE_P;
    if (p == TP_O2SHAPE)
        return &FL_G2SHAPE_P;
    if (p == TP_RUP)
        return &RUP_P;
    if (p >= TP_KSYNC && p <= TP_KSUB)
        return &FL_MOD_P[p - TP_KSYNC];
    if (p == TP_KANALOG)
        return &FL_DRIFT_P;
    if (p == TP_FL_PENV)
        return &FL_PENV_P;
    if (p == TP_FL_VEL)
        return &FL_VEL_P;
    if (p == TP_DUCK)
        return &FL_DUCK_P;
    if (p == TP_TILT)
        return &FL_TILT_P;
    if (p == TP_HPF)
        return &HPF_P;
    if (p == TP_ITYPE)
        return &ITYPE_P;
    if (p == TP_S2MIX)
        return &SMIX_P;
    if (p >= TP_ME0 && p < NTP)
        return &ME_P[(p - TP_ME0) % ME_N];
    if ((p >= TP_I1 && p <= TP_I3) || p >= TP_S1K3)
        return &INS_ANY_P;
    if (p >= 0 && p < (int)(sizeof FIXED / sizeof FIXED[0]))
        return &FIXED[p];
    return &NONE_P;
}

/* the mod envelopes' targets (synth.h ME_TGT): the voice's continuous parameters, read once a chunk (voice_chunk);
 * not the volume (on a bus it is the bus's), the slots, the sends: one for all the track's notes */
static const int16_t ME_TARGET[] = {LD_PITCH, TP_E1, TP_E2, TP_E3, TP_E4, TP_X1, TP_X2, TP_X3, TP_X4, TP_O2FINE,
                                    TP_O2SHAPE, TP_KSYNC, TP_KSWEEP, TP_KCROSS, TP_KSUB, TP_RDEPTH, TP_RFB, TP_CUT,
                                    TP_RES, TP_FENV, TP_KTRK, TP_PAN, TP_HPF};
_Static_assert(sizeof ME_TARGET / sizeof ME_TARGET[0] == NME_TARGET, "ME_P's target range");
/* the LFO's control past a module's four knobs (TP_LX 4 on): the synth module's, the Gen 2 and second page controls its
 * source's four lack, those a slider sweeps (a continuous knob), in this order; the filter's, the low cut. The n-th: its
 * TP_*, LD_NONE past the last */
static int lfo_ext(const uint8_t *par, int mod, int n)
{
    static const int16_t X[6] = {TP_X1, TP_X3, TP_X4, TP_O2FINE, TP_O2SHAPE, TP_KSWEEP};
    const int16_t *own = FL_LD_TP[par[TP_E1] % NFL_SRC];
    if (mod == LD_FILTER)
        return n ? LD_NONE : TP_HPF;
    if (mod != LD_SYNTH)
        return LD_NONE;
    for (int i = 0; i < 6; i++) {
        const tp_info_t *in = tp_info_par(X[i], par);
        if (X[i] == own[0] || X[i] == own[1] || X[i] == own[2] || X[i] == own[3] || in->name[0] == '-' ||
            in->kind == PK_NAMES || in->kind == PK_SWITCH || in->hi - in->lo < 16)
            continue;
        if (!n--)
            return X[i];
    }
    return LD_NONE;
}
_Static_assert(LX_EXT >= 6, "lfo_ext's most controls");
int menv_targets(void) { return NME_TARGET; }
int menv_target_par(int i) { return i >= 0 && i < NME_TARGET ? ME_TARGET[i] : LD_NONE; }
int menv_target_ok(int engine, int i)
{
    const int p = menv_target_par(i);
    const tp_info_t *in;
    if (engine != EG_FLORA || p == LD_NONE)
        return 0;
    if (p == LD_PITCH)
        return 1;
    if (p >= TP_ROPS && p <= TP_RFB)             /* (the transient pitch, the duck and the tilt: one for all the notes) */
        return 0;
    in = tp_info(p, engine);
    return in->name[0] != '-' && in->kind != PK_NAMES && in->kind != PK_SWITCH && in->hi - in->lo >= 16;
}

int tp_auto_hi(int p, const uint8_t *par)
{
    return p == TP_E4 && par[TP_ENGINE] % NENGINE == EG_FLORA && par[TP_E1] % NFL_SRC == FL_SAMPLE
               ? FSM_GRAIN
               : tp_info_par(p, par)->hi;
}

const tp_info_t *tp_info_par(int p, const uint8_t *par)
{
    int engine = par[TP_ENGINE] % NENGINE, player = par[TP_PLAYER], lt = par[TP_LTYPE];
    if (engine == EG_FLORA) {
        int src = par[TP_E1] % NFL_SRC;
        if (p == TP_E1)
            return &FL_SRC_P;
        if (p >= TP_E2 && p <= TP_E4) {
            tp_info_t *i = &dk_ring[dk_at++ & 15u];
            *i = FL_KNOB_P[src][p - TP_E2];
            if (src == FL_WT && p == TP_E2)
                i->hi = (uint8_t)(WT_NTABLE - 1 + smp_wt_count());
            if (src == FL_SAMPLE && p == TP_E2)
                i->hi = (uint8_t)(smp_slots() - 1);
            if (src == FL_SAMPLE && p == TP_E3 && fl_is_slice(par[TP_E4])) {
                i->name = "pitch";
                i->kind = PK_BIPST;
                i->lo = 40;
                i->hi = 88;
                i->def = 64;
            }
            return i;
        }
        if (p == TP_X1 && par[TP_O2WAVE] % NFG2 == FG2_NOISE)
            return &FL_G2COLOR_P;
    }
    if (p >= TP_P1 && p <= TP_AP4) {
        if (player == PL_ARP)
            return &FIXED[p];
        if (player == PL_STRUM && p <= TP_P4)
            return &STRUM_P[p - TP_P1];
        if (player == PL_RAND)
            return &RAND_P[p - TP_P1];
        return &NONE_P;
    }
    if (p == TP_RUP)
        return player == PL_RAND ? &RUP_P : &NONE_P;
    if ((p >= TP_CAMT && p <= TP_CTONE) || (p >= TP_I1 && p <= TP_I3) || p >= TP_S1K3) {
        int j, q = tp_slot_of(p, &j);
        if (q >= 0)
            return slot_info(par, q, j);
    }
    if (tp_is_dkey(p)) {
        int s = (p - TP_DRUM0) / DP_N, k = (p - TP_DRUM0) % DP_N;
        if (k >= DP_K1 && k <= DP_K4)
            return dknob_of(par[TP_DRUM(s, DP_MODEL)] % NDM, k - DP_K1);
        return &DRUMP[k];
    }
    if (tp_is_dknob2(p)) {
        int s = (p - TP_DRUMX0) / DPX_N, j = (p - TP_DRUMX0) % DPX_N;
        return dknob_of(par[TP_DRUM(s, DP_MODEL)] % NDM, 4 + j);
    }
    if (engine == EG_MIDI && midi_knob(p) >= 0) {
        uint8_t sl = dk_at++ & 15u;
        tp_info_t *i = &dk_ring[sl];
        uint32_t cc = (uint32_t)(par[midi_cc_par(midi_knob(p))] % NMIDI_CC);
        char *b = cc_ring[sl], *q = b + 3;
        b[0] = 'c'; b[1] = 'c'; b[2] = ' ';
        if (cc >= 100u) *q++ = (char)('0' + cc / 100u), cc %= 100u, *q++ = (char)('0' + cc / 10u), *q++ = (char)('0' + cc % 10u);
        else if (cc >= 10u) *q++ = (char)('0' + cc / 10u), *q++ = (char)('0' + cc % 10u);
        else *q++ = (char)('0' + cc);
        *q = 0;
        *i = *tp_info(p, engine);
        i->name = b;
        return i;
    }
    if (lt >= NLT)
        lt = LT_OFF;
    switch (p) {
    case TP_LSPEED: return lt == LT_OFF ? &NONE_P : lt == LT_PUMP ? &LFO_SPEED_DUCK : &FIXED[p];
    case TP_LAMT: return &LFO_AMT[lt];
    case TP_LDEST:
        return lt == LT_WAVE || lt == LT_DRIFT ? &FIXED[p] : lt == LT_WOBBLE ? &LFO_DEST_TREM
               : lt == LT_PUMP ? &LFO_DEST_DUCK : &NONE_P;
    case TP_LX:
        if (lt == LT_WAVE || lt == LT_DRIFT) {
            switch (par[TP_LDEST] & 3) {
            case LD_SYNTH: return lparam_of(par);
            case LD_ENV: return &LFO_PARAM_ENV;
            case LD_FILTER: return &LFO_PARAM_FLT;
            default: return &LFO_PARAM_AMP;
            }
        }
        return lt == LT_WOBBLE ? &LFO_X_TREM : lt == LT_PUMP ? &LFO_X_DUCK : &NONE_P;
    case TP_LX2:
        return lt == LT_WAVE ? &FIXED[p] : lt == LT_WOBBLE ? &LFO_X2_TREM : lt == LT_DRIFT ? &LFO_X2_RAND : &NONE_P;
    default: break;
    }
    return tp_info(p, engine);
}

/* number formatting */
static char *put_s(char *b, const char *s) { while (*s) *b++ = *s++; *b = 0; return b; }
static char *put_i(char *b, int v)
{
    char tmp[12];
    int n = 0;
    if (v < 0) { *b++ = '-'; v = -v; }
    do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) *b++ = tmp[--n];
    *b = 0;
    return b;
}
static char *put_f1(char *b, float x)
{
    int t = (int)(x * 10.0f + 0.5f);
    b = put_i(b, t / 10);
    *b++ = '.';
    return put_i(b, t % 10);
}
static void ms_text(float secs, char *num, char *unit)
{
    if (secs < 1.0f) { put_i(num, (int)(secs * 1000.0f + 0.5f)); put_s(unit, "ms"); }
    else { put_f1(num, secs); put_s(unit, "s"); }
}
static void hz_text(float hz, char *num, char *unit)
{
    if (hz < 1000.0f) { put_i(num, (int)(hz + 0.5f)); put_s(unit, "Hz"); }
    else { put_f1(num, hz * 0.001f); put_s(unit, "kHz"); }
}
static void ratio_text(int v, char *num)
{
    float q = RO_RATIO[v < 0 ? 0 : v >= RO_NRATIO ? RO_NRATIO - 1 : v];
    int h = (int)(q * 100.0f + 0.5f);
    char *e;
    if (h % 100 == 0)
        e = put_i(num, h / 100);
    else if (h % 10 == 0)
        e = put_f1(num, q);
    else {
        e = put_s(put_i(num, h / 100), ".");
        *e++ = (char)('0' + h / 10 % 10);
        *e++ = (char)('0' + h % 10);
    }
    put_s(e, ":1");
}

static void tp_text_i(const tp_info_t *i, int p, int v, int engine, char *num, char *unit)
{
    (void)engine;
    unit[0] = 0;
    if (p == TP_PORTA && v == 0) {
        put_s(num, "off");
        return;
    }
    switch (i->kind) {
    case PK_PCT:
        put_i(num, (v * 100 + 63) / 127);
        put_s(unit, "%");
        break;
    case PK_BIP:
        if (v - 64 > 0) *num++ = '+';
        put_i(num, v - 64);
        break;
    case PK_NAMES:
        if (i->names && v >= i->lo && v <= i->hi)
            put_s(num, i->names[v - i->lo]);
        else
            put_i(num, v);
        break;
    case PK_SEMI:
        put_i(num, v);
        put_s(unit, "st");
        break;
    case PK_SWITCH: put_s(num, v ? "on" : "off"); break;
    case PK_MS: ms_text(env_seconds((float)v * (1.0f / 127.0f)), num, unit); break;
    case PK_HZ_SYNC:
        if (v < LS_SYNC_N)
            put_s(num, SYNC_N[v]);
        else {
            put_f1(num, lfo_hz(v, 120.0f));
            put_s(unit, "Hz");
        }
        break;
    case PK_NN: {
        int d = (v * 100 + 64) / 128;
        num[0] = (char)('0' + d / 10);
        num[1] = (char)('0' + d % 10);
        num[2] = 0;
        break;
    }
    case PK_HZ: hz_text(50.0f * fm_exp2f((float)v * (8.64385619f / 127.0f)), num, unit); break;
    case PK_LOWCUT:
        if (v == 0) put_s(num, "off");
        else hz_text(20.0f * fm_exp2f((float)v * (6.64f / 127.0f)), num, unit);
        break;
    case PK_FADE:
        if (v == 64) put_s(num, "off");
        else if (v < 64) { put_i(put_s(num, "in "), (64 - v) * 100 / 64); put_s(unit, "%"); }
        else { put_i(put_s(num, "out "), (v - 64) * 100 / 63); put_s(unit, "%"); }
        break;
    case PK_DB: {
        int d = ((v - 76) * 50 + (v >= 76 ? 63 : -63)) / 127;
        if (d > 0) *num++ = '+';
        put_i(num, d);
        put_s(unit, "dB");
        break;
    }
    case PK_FADER: {
        int d;
        if (v <= 0) { put_s(num, "off"); break; }
        d = (int)(fm_log2f((float)v * 0.01f) * 180.617997f + (v >= 100 ? 0.5f : -0.5f));
        if (d > 0) *num++ = '+';
        else if (d < 0) *num++ = '-';
        d = d < 0 ? -d : d;
        num = put_i(num, d >= 100 ? (d + 5) / 10 : d / 10);
        if (d < 100 && d % 10) { *num++ = '.'; put_i(num, d % 10); }
        put_s(unit, "dB");
        break;
    }
    case PK_SAMPLE: put_s(num, smp_name(v)); break;
    case PK_BIPST: case PK_CENT:
        if (v - 64 > 0) *num++ = '+';
        put_i(num, v - 64);
        put_s(unit, i->kind == PK_CENT ? "ct" : "st");
        break;
    case PK_DMS: case PK_DECAY:
        if (i->kind == PK_DECAY && v >= 127) put_s(num, "off");
        else if (v <= 0 && i->kind == PK_DMS) { put_s(num, "0"); put_s(unit, "ms"); }
        else ms_text(env_seconds((float)v * (1.0f / 127.0f)), num, unit);
        break;
    case PK_LAGMS:
        put_i(num, (v * 60 + 63) / 127);
        put_s(unit, "ms");
        break;
    default: put_i(num, v); break;
    }
}
void tp_text(int p, int v, int engine, char *num, char *unit) { tp_text_i(tp_info(p, engine), p, v, engine, num, unit); }
void tp_text_par(int p, int v, const uint8_t *par, char *num, char *unit)
{
    int j = -1, q = tp_slot_of(p, &j), ef = q >= 0 ? par[TP_SLOT[q][SL_EF]] : EF_OFF;
    const tp_info_t *inf = tp_info_par(p, par);
    int hi = inf->hi;
    v = v > (hi > 127 ? hi : 127) ? (hi > 127 ? hi : 127) : v;
    if ((j == SL_K1 || j == SL_K2) && efx_is_char(ef)) {
        float hz = efx_char_hz(ef, j == SL_K2, (float)v * (1.0f / 127.0f));
        if (hz > 0.0f) { hz_text(hz, num, unit); return; }
        if (j == SL_K2 && ef == EF_RING) { put_s(num, RING_N[v * 16 / 128]); unit[0] = 0; return; }
    }
    if (q >= 0 && j == SL_K1 && ef == EF_DELAY) {
        int d = fx_delay_div(v);
        char *e = put_i(put_s(num, "1/"), FX_DL_NOTE[d]);
        if (FX_DL_MARK[d]) *e++ = FX_DL_MARK[d], *e = 0;
        unit[0] = 0;
        return;
    }
    if (p == TP_TILT && (v == 0 || v == 64)) {
        put_s(num, "flat");
        unit[0] = 0;
        return;
    }
    if (p >= TP_ME0 && (p - TP_ME0) % ME_N == ME_TGT) {   /* a mod envelope's target: its name ("-": not this
                                                  * engine's) */
        const int t = menv_target_par(v - 1);
        unit[0] = 0;
        put_s(num, !v ? "off" : !menv_target_ok(par[TP_ENGINE], v - 1) ? "-" : t == LD_PITCH ? "pitch"
                                                                         : tp_info_par(t, par)->name);
        return;
    }
    if (par[TP_ENGINE] == EG_FLORA) {
        int src = par[TP_E1] % NFL_SRC;
        if (p == TP_E2 && src == FL_FM) {
            ratio_text(v, num);
            unit[0] = 0;
            return;
        }
        if (p == TP_E2 && src == FL_WT && v >= WT_NTABLE) {
            const char *nm = 0;
            char *e = put_i(put_s(num, "U"), v - WT_NTABLE + 1);
            if (smp_wt(v - WT_NTABLE, 0, &nm) && nm && nm[0])
                put_s(put_s(e, " "), nm);
            unit[0] = 0;
            return;
        }
        if (p == TP_X1 && par[TP_O2WAVE] % NFG2 == FG2_NOISE) {
            put_i(num, ((v - 40) * 100 + 24) / 48);
            put_s(unit, "%");
            return;
        }
    }
    tp_text_i(inf, p, v, par[TP_ENGINE], num, unit);
}

void sound_default(uint8_t *par, int engine)
{
    if (engine < 0 || engine >= NENGINE)
        engine = EG_FLORA;
    for (int p = 0; p < TP_DRUM0; p++)
        par[p] = tp_info(p, engine)->def;
    par[TP_ENGINE] = (uint8_t)engine;
    for (int k = 0; k < DL_NSOUND; k++) {
        for (int p = 0; p < DP_N; p++)
            par[TP_DRUM(k, p)] = DL_DEFAULT_KIT[k][p];
        for (int p = 0; p < DPX_N; p++)
            par[TP_DRUMX(k, p)] = DM_DEFAULT2[DL_DEFAULT_KIT[k][DP_MODEL] % NDM][p];
    }
    if (engine == EG_DRUMLINE)
        par[TP_FTYPE] = FT_DYNAMIC;
    par[TP_O2FINE] = 64;
    par[TP_RUP] = 0;
    par[TP_O2WAVE] = FG2_OFF;
    par[TP_O2SHAPE] = 64;
    par[TP_KSYNC] = 0;
    par[TP_KSWEEP] = 64; /* bipolar 0 */
    par[TP_KCROSS] = FMD_TIMBRE;
    par[TP_KSUB] = KS_SINE;
    par[TP_ROPS] = par[TP_RRATIO] = par[TP_RDEPTH] = par[TP_RFB] = 0;
    par[TP_KANALOG] = 0;
    par[TP_ITYPE] = par[TP_I1] = par[TP_I2] = par[TP_I3] = 0;
    par[TP_HPF] = 0;
    par[TP_S1K3] = 0;
    par[TP_S2MIX] = 127;
    for (int k = 0; k < 4; k++)
        par[TP_S1X1 + k] = par[TP_S2X1 + k] = 0;
    menv_defaults(par);
}
void menv_defaults(uint8_t *par)                 /* the mod envelopes off, at their defaults */
{
    for (int p = TP_ME0; p < NTP; p++)
        par[p] = (uint8_t)menv_def(p - TP_ME0);
}
int menv_def(int f) { return ME_P[f % ME_N].def; }

/* -------------------------------------------------------------- presets --- */
const uint8_t *(*presets_res_get)(uint32_t *len);
#ifdef PLAT_HOST
#include "presets.h"
const int NPRESETS = (int)(sizeof PRESETS / sizeof PRESETS[0]);
#endif

const uint16_t PS_X[PS_N - NTP_SOUND] = {TP_O2FINE, TP_O2WAVE, TP_O2SHAPE, TP_KSYNC, TP_KSWEEP, TP_KCROSS, TP_KSUB,
                                         TP_ROPS, TP_RRATIO, TP_RDEPTH, TP_RFB, TP_KANALOG, TP_ITYPE, TP_I1, TP_I2,
                                         TP_I3, TP_HPF, TP_S1K3, TP_S1X1, TP_S1X2, TP_S1X3, TP_S1X4, TP_S2MIX,
                                         TP_S2X1, TP_S2X2, TP_S2X3, TP_S2X4, TP_ME0, TP_ME0 + 1, TP_ME0 + 2,
                                         TP_ME0 + 3, TP_ME0 + 4, TP_ME0 + 5, TP_ME0 + 6, TP_ME0 + 7, TP_ME0 + 8,
                                         TP_ME0 + 9, TP_ME0 + 10, TP_ME0 + 11, TP_ME0 + 12, TP_ME0 + 13};
static uint16_t prs_rd16(const uint8_t *p) { return (uint16_t)(p[0] | (uint16_t)p[1] << 8); }
static uint32_t prs_rd32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static const uint8_t *prs_blob(uint32_t *cnt, uint32_t *tpl_o, uint32_t *row_o, uint32_t *dat_o, uint32_t *str_o,
                               uint32_t *len)
{
    uint32_t n = 0;
    const uint8_t *p = presets_res_get ? presets_res_get(&n) : 0;
    if (!p || n < 20u || p[2] != NENGINE || p[3] != PS_N)
        return 0;
    *cnt = prs_rd16(p);
    *tpl_o = prs_rd32(p + 4);
    *row_o = prs_rd32(p + 8);
    *dat_o = prs_rd32(p + 12);
    *str_o = prs_rd32(p + 16);
    *len = n;
    if (*tpl_o + (uint32_t)NENGINE * PS_N > n || *row_o + 8u * *cnt > n || *dat_o > n || *str_o >= n)
        return 0;
    return p;
}
int preset_count(void)
{
    uint32_t cnt, to, ro, da, so, n;
    if (prs_blob(&cnt, &to, &ro, &da, &so, &n))
        return (int)cnt;
#ifdef PLAT_HOST
    return NPRESETS;
#else
    return 0;
#endif
}
const char *preset_name_of(int k)
{
    uint32_t cnt, to, ro, da, so, n;
    const uint8_t *p = prs_blob(&cnt, &to, &ro, &da, &so, &n);
    if (p) {
        if (k < 0 || (uint32_t)k >= cnt)
            return "";
        uint32_t no = prs_rd16(p + ro + 8u * (uint32_t)k + 4u);
        return so + no < n ? (const char *)(p + so + no) : "";
    }
#ifdef PLAT_HOST
    return k >= 0 && k < NPRESETS ? PRESETS[k].name : "";
#else
    return "";
#endif
}
int preset_engine_of(int k)
{
    uint32_t cnt, to, ro, da, so, n;
    const uint8_t *p = prs_blob(&cnt, &to, &ro, &da, &so, &n);
    if (p)
        return k >= 0 && (uint32_t)k < cnt ? p[ro + 8u * (uint32_t)k] : 0;
#ifdef PLAT_HOST
    return k >= 0 && k < NPRESETS ? PRESETS[k].engine : 0;
#else
    return 0;
#endif
}
int preset_role_of(int k)
{
    uint32_t cnt, to, ro, da, so, n;
    const uint8_t *p = prs_blob(&cnt, &to, &ro, &da, &so, &n);
    if (p)
        return k >= 0 && (uint32_t)k < cnt ? p[ro + 8u * (uint32_t)k + 1u] : 0;
#ifdef PLAT_HOST
    return k >= 0 && k < NPRESETS ? PRESETS[k].role : 0;
#else
    return 0;
#endif
}
static void preset_unpack(uint8_t *par, const uint8_t *t, const uint8_t *d)
{
    const uint8_t *v = d + 4;
    uint8_t m[PS_MASK];                          /* (its mask unpacked: bytes 0..2, then the head's bit j: byte 3 + j
                                                  * follows, else 0; tools/gen_presets.py table) */
    for (int j = 0; j < PS_MASK; j++)
        m[j] = j < 3 ? d[j] : d[3] >> (j - 3) & 1u ? *v++ : 0u;
    for (int i = 0; i < PS_N; i++)
        par[i < NTP_SOUND ? i : PS_X[i - NTP_SOUND]] = m[i >> 3] >> (i & 7) & 1u ? *v++ : t[i];
}
#ifdef PLAT_HOST
void preset_sound(uint8_t *par, const preset_t *pr)
{
    preset_unpack(par, PRESET_TPL[pr->engine % NENGINE], PRESET_DATA + pr->at);
}
#endif
void preset_sound_at(uint8_t *par, int k)
{
    uint32_t cnt, to, ro, da, so, n;
    const uint8_t *p = prs_blob(&cnt, &to, &ro, &da, &so, &n);
    if (p) {
        if (k < 0 || (uint32_t)k >= cnt)
            return;
        const uint8_t *e = p + ro + 8u * (uint32_t)k;
        uint32_t at = prs_rd16(e + 2);
        if (da + at + PS_MASK <= n)
            preset_unpack(par, p + to + (uint32_t)(e[0] % NENGINE) * PS_N, p + da + at);
        return;
    }
#ifdef PLAT_HOST
    if (k >= 0 && k < NPRESETS)
        preset_sound(par, &PRESETS[k]);
#endif
}
int preset_first(int engine)
{
    int n = preset_count();
    for (int i = 0; i < n; i++)
        if (preset_engine_of(i) == engine)
            return i;
    return -1;
}
