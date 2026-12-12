/* SPDX-License-Identifier: MPL-2.0 */
/* The effects (dsp/fx.c) on their own: every send effect (and every reverb mode) takes an impulse and a
 * noise burst without NaN and stays bounded, at its defaults and at mid knobs; the delay's first echo lands
 * on the beat at 120 BPM (time 1/4 = 0.5 s, dotted 1/8 = 0.375 s) and ping-pongs; the delay and the reverb
 * return only the wet (plain send / return); the delay's tone brightens its repeats, the plate's damp darkens
 * its tail; the reverbs decay (the SPU modes too, each, and grow with size); the lofi's width spreads the
 * sides; the master is bit-transparent with the EQ flat and polish off (apart from the limiter's 64-sample
 * lookahead), its limiter holds the true peak (a 16x oracle meter) at the ceiling, gives the same samples
 * for any chunking and is exactly unity below the ceiling, its compressor pulls loud input down, its
 * EQ moves the bands; its polish cuts a peak in the 2 .. 5 kHz band and leaves tilts, roll-offs and balanced
 * material alone; its PUMP ducks by its depth on its source's hits and swells back with the release (at 0
 * it changes nothing, sample for sample; accented hits deeper); rat, juno and tape in a track's slot (rat's clip against the
 * exact one, its level and folded harmonics, a pair of equal sides run once, juno's delays, level and mode glide, a mix
 * moving without a step); and the cost of each in instructions a sample (macOS: proc_pid_rusage). Each effect's
 * burst at its defaults is written to build/host/fx_<name>.wav for inspection (nothing here plays audio).
 *   tests/host/fx_test.sh */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "fx.h"
#include "fx_old.h"
#include "fastmath.h"
#include "instr_count.h"                       /* instr_now, ns_now */

#define SR 44100
#define BLK 64
static int bad;
static void check(const char *what, int ok)
{
    printf("%-64s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}

static uint8_t fxb[FXSLOT_BYTES] __attribute__((aligned(8)));
static uint8_t msb[MASTER_BYTES] __attribute__((aligned(8)));
static fxslot_t *fx = (fxslot_t *)fxb;
static master_t *ms = (master_t *)msb;
/* a master at its defaults but for polish, which is off: the mechanics tests below read the bus's levels and its
 * bit-exactness, and a default-on polish would trim their noise; polish has its own tests */
#define MS_INIT() do { master_init(ms); master_set(ms, MS_POLISH, 0); } while (0)

static uint32_t rng = 12345;
static float noise(void)
{
    rng = rng * 1664525u + 1013904223u;
    return (float)(int32_t)rng * (1.0f / 2147483648.0f);
}

static void wav_open(FILE **f, const char *name)
{
    static const uint8_t hdr[44] = {'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0,
        0x44,0xAC,0,0,0x10,0xB1,2,0,4,0,16,0,'d','a','t','a',0,0,0,0};
    *f = fopen(name, "wb");
    if (*f)
        fwrite(hdr, 1, 44, *f);
}
static void wav_put(FILE *f, const float *l, const float *r, int n)
{
    int i;
    for (i = 0; f && i < n; i++) {
        int16_t s[2];
        s[0] = (int16_t)fm_clampf(l[i] * 32767.0f, -32767.0f, 32767.0f);
        s[1] = (int16_t)fm_clampf(r[i] * 32767.0f, -32767.0f, 32767.0f);
        fwrite(s, 2, 2, f);
    }
}
static void wav_close(FILE *f)
{
    uint32_t len;
    if (!f)
        return;
    len = (uint32_t)ftell(f);
    fseek(f, 4, SEEK_SET);
    { uint32_t v = len - 8; fwrite(&v, 4, 1, f); }
    fseek(f, 40, SEEK_SET);
    { uint32_t v = len - 44; fwrite(&v, 4, 1, f); }
    fclose(f);
}

/* run an effect on an impulse then 0.2 s of noise at 0.5, 3 s in all: peak, NaN, the RMS of the
 * second after the noise and of the last second, where the left's and right's peaks fall */
typedef struct { float peak, rms, rms_after, rms_end; int nan; int peak_l_at, peak_r_at; } run_t;
static void run_fx(int type, const uint8_t knob[4], run_t *r, const char *wav)
{
    static float in[BLK], ol[BLK], orr[BLK];
    int b, i, nb = 3 * SR / BLK;
    float pl = 0.0f, pr = 0.0f;
    FILE *w = 0;
    memset(r, 0, sizeof *r);
    fxo_init(fx);
    fx_tempo(fx, 120.0f);
    fxo_set(type, knob);
    if (wav)
        wav_open(&w, wav);
    for (b = 0; b < nb; b++) {
        int t0 = b * BLK;
        for (i = 0; i < BLK; i++) {
            int t = t0 + i;
            in[i] = t == 0 ? 1.0f : (t >= 2205 && t < 2205 + SR / 5) ? 0.5f * noise() : 0.0f;
        }
        memset(ol, 0, sizeof ol);
        memset(orr, 0, sizeof orr);
        fx_process(fx, in, ol, orr, BLK);
        wav_put(w, ol, orr, BLK);
        for (i = 0; i < BLK; i++) {
            int t = t0 + i;
            float al = fm_fabsf(ol[i]), ar = fm_fabsf(orr[i]);
            if (ol[i] != ol[i] || orr[i] != orr[i])
                r->nan = 1;
            r->rms += 0.5f * (ol[i] * ol[i] + orr[i] * orr[i]);
            if (al > r->peak) r->peak = al;
            if (ar > r->peak) r->peak = ar;
            if (t >= 1000 && t < 2205) {              /* before the noise: only the impulse's echoes */
                if (al > pl) { pl = al; r->peak_l_at = t; }
                if (ar > pr) { pr = ar; r->peak_r_at = t; }
            }
            if (t >= 2205 + SR / 5 && t < 2205 + SR / 5 + SR)
                r->rms_after += ol[i] * ol[i];
            if (t >= 2 * SR)
                r->rms_end += ol[i] * ol[i];
        }
    }
    wav_close(w);
    r->rms = fm_sqrtf(r->rms / (float)(nb * BLK));
    r->rms_after = fm_sqrtf(r->rms_after / (float)SR);
    r->rms_end = fm_sqrtf(r->rms_end / (float)SR);
}

static float db(float x) { return 20.0f * 0.30103f * fm_log2f(x + 1e-12f); }

/* an impulse into the slot, then n samples of L and R */
static int imp_width = 127;                              /* the delay's PING WIDTH for impulse() */
static void impulse(int type, const uint8_t knob[4], float *l, float *r, int n)
{
    static float in[BLK], ol[BLK], orr[BLK];
    int b, i;
    fxo_init(fx);
    fx_tempo(fx, 120.0f);
    fxo_set(type, knob);
    if (imp_width != 127)
        fxo_width(imp_width);
    for (b = 0; type > FXT_REVERB && b < 40; b++) {       /* an SPU mode clears its area first (silent) */
        memset(in, 0, sizeof in);
        fx_process(fx, in, ol, orr, BLK);
    }
    for (b = 0; b < n / BLK; b++) {
        memset(in, 0, sizeof in);
        if (b == 0)
            in[0] = 1.0f;
        memset(ol, 0, sizeof ol);
        memset(orr, 0, sizeof orr);
        fx_process(fx, in, ol, orr, BLK);
        for (i = 0; i < BLK; i++) {
            l[b * BLK + i] = ol[i];
            r[b * BLK + i] = orr[i];
        }
    }
}
/* brightness: the first difference's energy over the energy, in a window */
static float bright(const float *y, int from, int to)
{
    float e = 0.0f, d = 0.0f;
    int i;
    for (i = from; i < to; i++) {
        e += y[i] * y[i];
        d += (y[i] - y[i - 1]) * (y[i] - y[i - 1]);
    }
    return d / (e + 1e-20f);
}
static float imp_l[3 * SR], imp_r[3 * SR];

/* the SPU mode's impulse response: its energy's centre in time (s) over 4 s */
static float centre_time(int pick, const uint8_t kn[4])
{
    static float in[BLK], ol[BLK], orr[BLK];
    float e = 0.0f, et = 0.0f;
    int b, i;
    fxo_init(fx);
    fxo_set(pick, kn);
    for (b = 0; b < 40; b++) {                           /* its area cleared */
        memset(in, 0, sizeof in);
        fx_process(fx, in, ol, orr, BLK);
    }
    for (b = 0; b < 4 * SR / BLK; b++) {
        memset(in, 0, sizeof in);
        if (b == 0)
            in[0] = 1.0f;
        memset(ol, 0, sizeof ol);
        memset(orr, 0, sizeof orr);
        fx_process(fx, in, ol, orr, BLK);
        for (i = 0; i < BLK; i++) {
            float v = ol[i] * ol[i] + orr[i] * orr[i];
            e += v;
            et += v * (float)(b * BLK + i) / SR;
        }
    }
    return et / (e + 1e-20f);
}

/* the master's PUMP on a steady 0.1 (DC on the melodic group: below the limiter, the EQ out, so the
 * output is 0.1 x the gain, 64 samples late): g[b] = the block's lowest gain in dB, keyed (src, vel) at block k0
 * (and again at k1 if >= 0) */
static void pump_trace(float *g, int nb, int k0, int k1, int src, int vel)
{
    static float z[BLK], dc[BLK], ol[BLK], orr[BLK];
    int b, i;
    for (i = 0; i < BLK; i++)
        z[i] = 0.0f;
    for (b = 0; b < nb; b++) {
        float lo = 1e9f;
        if (b == k0 || b == k1)
            master_key(ms, src, vel, src == PB_KICK);
        for (i = 0; i < BLK; i++)
            dc[i] = 0.1f;
        master_process(ms, z, z, dc, dc, ol, orr, BLK);
        for (i = 0; i < BLK; i++)
            lo = fm_minf(lo, ol[i]);
        g[b] = 20.0f * 0.30103f * fm_log2f(fm_maxf(lo, 1e-9f) * 10.0f);
    }
}
static float trace_min(const float *g, int a, int b)
{
    float m = 1e9f;
    for (; a < b; a++)
        m = fm_minf(m, g[a]);
    return m;
}

/* The true-peak meter the limiter is held to: x interpolated 16x (a 64-tap Blackman-Harris windowed sinc, far
 * longer and finer than the limiter's own 2x detector), the largest |value| of it and of x itself. The first and
 * last 32 samples are not read. */
#define OV 16
#define OT 64
static float ov_h[OV][OT];
static void ov_init(void)
{
    const float pi = 3.14159265f;
    int p, k;
    for (p = 1; p < OV; p++)
        for (k = 0; k < OT; k++) {
            float d = (float)(k - (OT / 2 - 1)) - (float)p * (1.0f / OV), u = d * (1.0f / (OT / 2));
            float w = 0.35875f + 0.48829f * fm_cosf(pi * u) + 0.14128f * fm_cosf(2.0f * pi * u) + 0.01168f * fm_cosf(3.0f * pi * u);
            ov_h[p][k] = fm_sinf(pi * d) / (pi * d) * w;
        }
}
static float tp_meter(const float *x, int n)
{
    float pk = 0.0f;
    int i, p, k;
    for (i = OT / 2; i < n - OT / 2; i++) {
        pk = fm_maxf(pk, fm_fabsf(x[i]));
        for (p = 1; p < OV; p++) {
            float y = 0.0f;
            for (k = 0; k < OT; k++)
                y += x[i + k - (OT / 2 - 1)] * ov_h[p][k];
            pk = fm_maxf(pk, fm_fabsf(y));
        }
    }
    return pk;
}

/* a stereo signal through the master (the groups at unity, no melodic group), in chunks of `chunk` samples */
#define NS 24000
static void run_master(const float *il, const float *ir, float *ol, float *orr, int n, int chunk)
{
    static float pl[256], pr[256], zl[256], zr[256];
    int i, j;
    for (i = 0; i < n; i += chunk) {
        int c = n - i < chunk ? n - i : chunk;
        for (j = 0; j < c; j++) {
            pl[j] = il[i + j];
            pr[j] = ir[i + j];
            zl[j] = zr[j] = 0.0f;
        }
        master_process(ms, pl, pr, zl, zr, ol + i, orr + i, (uint32_t)c);
    }
}

/* the output's level over the input's (64 samples earlier) across the 10 ms from sample a */
static float rms_ratio(const float *in, const float *out, int a)
{
    float e_in = 0.0f, e_out = 0.0f;
    int j;
    for (j = a; j < a + 441; j++) {
        e_in += in[j - 64] * in[j - 64];
        e_out += out[j] * out[j];
    }
    return fm_sqrtf(e_out / e_in);
}

/* the limiter's test signals: each loud enough to need limiting, each with inter-sample peaks over its samples */
enum { SG_QUARTER, SG_NEAR_NYQ, SG_CLIPPED, SG_NOISE_BURSTS, SG_DRUMS, NSG };
static const char *const SG_NAME[NSG] = {"fs/4 sine at 45 deg", "17.6 kHz burst", "hard-clipped 2 kHz", "noise bursts",
                                         "kick + hats + bass"};
static void sig_fill(int kind, float *l, float *r, int n)
{
    float ph = 0.0f, hat_prev = 0.0f;
    int i;
    rng = 4242;
    for (i = 0; i < n; i++) {
        float v = 0.0f, w = 0.0f;
        switch (kind) {
        case SG_QUARTER:                         /* amplitude 1.0: its samples all read 0.707, its peaks 1.0 */
            v = i >= 800 ? fm_sin_turns(0.25f * (float)i + 0.125f) : 0.0f;
            w = 0.1f * noise();
            break;
        case SG_NEAR_NYQ:                        /* 0.8 of Nyquist: the 2x grid's own limit shows */
            v = i >= 800 && i < 1300 ? 1.1f * fm_sin_turns(0.4f * (float)(i - 800) + 0.3f) : 0.0f;
            w = -v;
            break;
        case SG_CLIPPED:
            v = fm_clampf(3.0f * fm_sin_turns(0.0476f * (float)i), -1.15f, 1.15f);
            w = 0.5f * v;
            break;
        case SG_NOISE_BURSTS:
            v = (i % 1300) < 300 ? noise() : 0.0f;
            w = (i % 1700) < 400 ? noise() : 0.0f;
            break;
        default: {                               /* 5512 samples a beat: a kick, 1/2-beat hats, a 55 Hz bass */
            float tk = (float)(i % 5512) / SR, th = (float)(i % 2756) / SR, hat = noise() * fm_expf(-th * 50.0f);
            ph += (50.0f + 100.0f * fm_expf(-tk * 33.0f)) * (1.0f / SR);
            if (ph >= 1.0f)
                ph -= 1.0f;
            v = 1.3f * fm_sin_turns(ph) * fm_expf(-tk * 8.0f) + 0.7f * (hat - hat_prev) + 0.6f * fm_sin_turns((float)i * (55.0f / SR));
            hat_prev = hat;
            w = 0.8f * v + 0.2f * noise() * fm_expf(-th * 50.0f);
        }
        }
        l[i] = v;
        r[i] = w;
    }
}

/* polish's test signals and meter. pink_fill: pink noise (Kellet's filter on the test noise), mono, with a 3.5 kHz sine
 * at tone_db (0.5 x 10^(db/20)) on top (tone_db < -90: none), all times `scale`: kept low enough that the limiter is idle */
static void pink_fill(float *l, float *r, int n, float tone_db, float scale)
{
    float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f, p1 = 0.0f, p2 = 0.0f;
    const float tone = tone_db < -90.0f ? 0.0f : 0.5f * fm_db2lin(tone_db);
    int i;
    rng = 777;
    for (i = 0; i < n; i++) {
        float w = 0.3f * noise(), v;
        b0 = 0.99886f * b0 + w * 0.0555179f;
        b1 = 0.99332f * b1 + w * 0.0750759f;
        b2 = 0.96900f * b2 + w * 0.1538520f;
        p1 = 0.86650f * p1 + w * 0.3104856f;
        p2 = 0.55000f * p2 + w * 0.5329522f;
        v = (b0 + b1 + b2 + p1 + p2 + w * 0.5362f + tone * fm_sin_turns((float)i * (3500.0f / SR))) * scale;
        l[i] = r[i] = v;
    }
}
/* the energy of x[a..n) through a 3.5 kHz band-pass, Q 1.2 (the polish band) */
static float band_energy(const float *x, int a, int n)
{
    const float w0 = 2.0f * 3.14159265f * 3500.0f / SR, al = fm_sinf(w0) / 2.4f, g = al / (1.0f + al),
                c = -2.0f * fm_cosf(w0) / (1.0f + al), d = (1.0f - al) / (1.0f + al);
    float x1 = 0.0f, x2 = 0.0f, y1 = 0.0f, y2 = 0.0f, e = 0.0f;
    int i;
    for (i = 0; i < n; i++) {
        const float y = g * (x[i] - x2) - c * y1 - d * y2;
        x2 = x1;
        x1 = x[i];
        y2 = y1;
        y1 = y;
        if (i >= a)
            e += y * y;
    }
    return e;
}
/* the band's level out of polish at `amount` against polish off, dB, over x[a..n), on the signal (tl, tr); `off` is
 * the polish-off output the caller keeps (sized NP) */
#define NP (2 * SR)
static float polish_cut(const float *tl, const float *tr, int amount, int chunk, float *ol_on, float *or_on)
{
    static float ol_off[NP], or_off[NP];
    MS_INIT();
    run_master(tl, tr, ol_off, or_off, NP, BLK);
    MS_INIT();
    master_set(ms, MS_POLISH, amount);
    run_master(tl, tr, ol_on, or_on, NP, chunk);
    return db(fm_sqrtf(band_energy(ol_on, SR, NP) / (band_energy(ol_off, SR, NP) + 1e-20f)));
}

/* the master as the engine runs it (engine.c render_sub): the drums' filter on their pair (and their sends, s1 s2:
 * 0 none), the melodic group's on its pair, then the master */
static void mst_run(float *pl, float *pr, float *ml, float *mr, float *s1, float *s2, float *ol, float *orr, int n)
{
    master_group_filter(ms, MF_DRUMS, pl, pr, s1, s2, (uint32_t)n);
    master_group_filter(ms, MF_MEL, ml, mr, 0, 0, (uint32_t)n);
    master_process(ms, pl, pr, ml, mr, ol, orr, (uint32_t)n);
}
static const uint8_t MF_K[NMF] = {MS_DFILT, MS_MELF, MS_MFILT};
/* the master filter (fx.h MS_DFILT ..): a sine of hz at amplitude amp on the drums (k MF_DRUMS: on their pair, or
 * send 1: on their first send, the output that send) or the melodic group (MF_MEL, MF_MIX), filter k at knob v,
 * resonance r; the output's RMS after 0.3 s (the bus at unity here, the limiter never reached) */
static float mf_tone(int k, int v, int r, float hz, float amp, int send)
{
    static float pl[BLK], pr[BLK], ml[BLK], mr[BLK], ol[BLK], orr[BLK], s1[BLK], s2[BLK];
    float e = 0.0f;
    int b, i, nb = SR / BLK, n = 0;
    MS_INIT();
    master_set(ms, MF_K[k], v);
    master_set(ms, MS_FRES, r);
    for (b = 0; b < nb; b++) {
        for (i = 0; i < BLK; i++) {
            float x = amp * fm_sin_turns((float)(b * BLK + i) * (hz / SR));
            pl[i] = pr[i] = k == MF_DRUMS && !send ? x : 0.0f;
            ml[i] = mr[i] = k != MF_DRUMS ? x : 0.0f;
            s1[i] = send ? x : 0.0f;
            s2[i] = 0.0f;
        }
        mst_run(pl, pr, ml, mr, s1, s2, ol, orr, BLK);
        if (send)
            for (i = 0; i < BLK; i++)
                ol[i] = orr[i] = s1[i];
        if (b * BLK > SR * 3 / 10)
            for (i = 0; i < BLK; i++, n++)
                e += ol[i] * ol[i] + orr[i] * orr[i];
    }
    return 10.0f * 0.30103f * fm_log2f(e / (2.0f * (float)n) + 1e-20f);
}


/* ---- every catalog effect in a track's slot (efx_slot_run, as on its bus) at its knobs' defaults against the dry: pink
 * noise and a held note (a filtered saw at 110 Hz), each at -18 dBFS RMS (a track's level, about), at full mix and at
 * 100 (slot 1's when an effect is picked); the level of the last 2 s of 2.5 against the dry's, dB. The tremolo by its
 * average (its power); rumble adds its tail to the dry (on a held sound it is louder: on a kick the hit is as dry,
 * synth_test) ---- */
static efx_slot_t lm_sl;
static float lm_p[7];
static float lm_pink(void)                     /* Paul Kellet's pink noise filter on the white */
{
    float w = noise(), o;
    lm_p[0] = 0.99886f * lm_p[0] + w * 0.0555179f;
    lm_p[1] = 0.99332f * lm_p[1] + w * 0.0750759f;
    lm_p[2] = 0.96900f * lm_p[2] + w * 0.1538520f;
    lm_p[3] = 0.86650f * lm_p[3] + w * 0.3104856f;
    lm_p[4] = 0.55000f * lm_p[4] + w * 0.5329522f;
    lm_p[5] = -0.7616f * lm_p[5] - w * 0.0168980f;
    o = lm_p[0] + lm_p[1] + lm_p[2] + lm_p[3] + lm_p[4] + lm_p[5] + lm_p[6] + w * 0.5362f;
    lm_p[6] = w * 0.115926f;
    return o * 0.0703f;                        /* (-18 dBFS RMS) */
}
static float level_db(int ef, int note, int mix)
{
    static float L[256], R[256];
    const int nb = (int)(2.5f * SR / 256.0f);
    double e = 0.0, d = 0.0;
    float ph = 0.0f, lp = 0.0f;
    int16_t *mem;
    memset(&lm_sl, 0, sizeof lm_sl);
    memset(efx_pool, 0, sizeof efx_pool);
    memset(lm_p, 0, sizeof lm_p);
    rng = 1;
    lm_sl.ef = (uint8_t)ef;
    lm_sl.mix = (uint8_t)mix;
    for (int j = 0; j < 3; j++)
        lm_sl.k[j] = (float)EFX[ef].def[j];
    for (int j = 0; j < 4; j++)
        lm_sl.xt[j] = EFX[ef].xdef[j];
    mem = efx_need(ef, lm_sl.xt[0], 0) ? efx_pool[0] : 0;
    for (int b = 0; b < nb; b++) {
        float eb = 0.0f, db_ = 0.0f;
        for (int i = 0; i < 256; i++) {
            float x;
            if (!note)
                x = lm_pink();
            else {
                ph += 110.0f / SR;
                ph -= ph >= 1.0f ? 1.0f : 0.0f;
                lp += 0.35f * (2.0f * ph - 1.0f - lp);
                x = lp * 0.2218f;              /* (-18 dBFS RMS) */
            }
            L[i] = R[i] = x;
            db_ += x * x;
        }
        efx_slot_run(&lm_sl, 0, 120.0f, 0, mem, L, R, 256);
        for (int i = 0; i < 256; i++)
            eb += 0.5f * (L[i] * L[i] + R[i] * R[i]);
        if (b >= nb / 5)
            e += (double)eb, d += (double)db_;
    }
    return 3.0103f * fm_log2f((float)(e / d) + 1e-30f);
}
static void level_match(void)
{
    int ok = 1;
    printf("-- every effect in a track's slot at its defaults against the dry, dB (pink noise / a note at -18 dBFS;\n"
           "   full mix, mix 100): within 1.5 dB on average, 3 dB each\n");
    for (int ef = 1; ef < NEF; ef++) {
        float a = level_db(ef, 0, 127), b = level_db(ef, 1, 127), c = level_db(ef, 0, 100), d = level_db(ef, 1, 100);
        int good = fm_fabsf(a + b) <= 3.0f && fm_fabsf(c + d) <= 3.0f && fm_fabsf(a) <= 3.0f && fm_fabsf(b) <= 3.0f &&
                   fm_fabsf(c) <= 3.0f && fm_fabsf(d) <= 3.0f;
        if (ef == EF_RUMBLE)                   /* (the dry whole and a tail added: its hit as dry, synth_test) */
            good = 1;
        printf("  %-8s %+5.1f %+5.1f  %+5.1f %+5.1f%s\n", EFX[ef].name, (double)a, (double)b, (double)c, (double)d,
               ef == EF_RUMBLE ? "  (its tail added to the dry: on a kick, the hit as dry)" : good ? "" : "  <-");
        ok &= good;
    }
    check("every effect at its defaults as loud as the dry (within 1.5 dB)", ok);
}


/* ---- rat, juno and tape in a track's slot: the contracts of their cut-down loops. rat's clip against the exact
 * curve, its level and aliasing (steady sines of whole cycles in a power-of-two window: every harmonic on a bin, so
 * what is off a bin is folded), a pair of equal sides run once, juno's delays, level and mode glide, a mix moving
 * without a step ---- */
#define TN 32768                               /* the analysis window (the FFT's size) */
#define TW 16384                               /* the warm-up before it */
#define TLEN (TW + TN)
static float ti_l[TLEN], ti_r[TLEN], to_l[TLEN], to_r[TLEN], ti_keep[TLEN];
static efx_slot_t ti_sl;
static int16_t *ti_mem;

static void ti_start(int ef, int k0, int k1, int k2, int mix)
{
    memset(&ti_sl, 0, sizeof ti_sl);
    memset(efx_pool, 0, sizeof efx_pool);
    ti_sl.ef = (uint8_t)ef;
    ti_sl.mix = (uint8_t)mix;
    ti_sl.k[0] = (float)k0, ti_sl.k[1] = (float)k1, ti_sl.k[2] = (float)k2;
    for (int j = 0; j < 4; j++)
        ti_sl.xt[j] = EFX[ef].xdef[j];
    ti_mem = efx_need(ef, ti_sl.xt[0], 0) ? efx_pool[0] : 0;
}
static void ti_blocks(int from, int to)        /* ti_l, ti_r from..to through the slot (256 frames a call) into to_l, to_r */
{
    for (int i = from; i < to; i += 256) {
        const int n = to - i < 256 ? to - i : 256;
        memcpy(to_l + i, ti_l + i, (size_t)n * sizeof(float));
        memcpy(to_r + i, ti_r + i, (size_t)n * sizeof(float));
        efx_slot_run(&ti_sl, 0, 120.0f, 0, ti_mem, to_l + i, to_r + i, (uint32_t)n);
    }
}
static void ti_sine(int m, double amp)         /* m whole cycles in TN frames, both sides */
{
    for (int i = 0; i < TLEN; i++)
        ti_l[i] = ti_r[i] = (float)(amp * sin(6.283185307179586 * (double)m * (double)(i % TN) / (double)TN));
}
static double ti_rms(const float *y, int a, int n)
{
    double e = 0.0;
    for (int i = a; i < a + n; i++)
        e += (double)y[i] * (double)y[i];
    return sqrt(e / (double)n);
}
static float ti_step(const float *y, int a, int b)   /* the largest step between neighbours in a..b */
{
    float m = 0.0f;
    for (int i = a; i + 1 < b; i++)
        m = fm_maxf(m, fm_fabsf(y[i + 1] - y[i]));
    return m;
}
static void ti_fft(double *re, double *im)
{
    for (int i = 1, j = 0; i < TN; i++) {
        int bit = TN >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j) {
            const double a = re[i], b = im[i];
            re[i] = re[j], im[i] = im[j], re[j] = a, im[j] = b;
        }
    }
    for (int len = 2; len <= TN; len <<= 1)
        for (int k = 0; k < len / 2; k++) {
            const double wr = cos(-6.283185307179586 * (double)k / (double)len), wi = sin(-6.283185307179586 * (double)k / (double)len);
            for (int i = k; i < TN; i += len) {
                const int j = i + len / 2;
                const double tr = re[j] * wr - im[j] * wi, ti = re[j] * wi + im[j] * wr;
                re[j] = re[i] - tr, im[j] = im[i] - ti;
                re[i] += tr, im[i] += ti;
            }
        }
}
/* the window's energy off the harmonics' bins (the folded ones) against the fundamental's (bin m), dB */
static double ti_alias_db(const float *y, int m)
{
    static double re[TN], im[TN];
    double fund = 0.0, off = 0.0;
    for (int i = 0; i < TN; i++)
        re[i] = (double)y[TW + i], im[i] = 0.0;
    ti_fft(re, im);
    for (int b = 1; b < TN / 2; b++) {
        const double p = re[b] * re[b] + im[b] * im[b];
        if (b == m)
            fund = p;
        else if (b % m)
            off += p;
    }
    return 10.0 * log10(off / fund + 1e-30);
}
static double ti_rclip(double u) { return u / sqrt(sqrt(1.0 + u * u * u * u)); }
/* rat's chain on ti_l in doubles, the exact clip: the dB between its output and the slot's, each at unit RMS (the
 * make-up gain is the slot's own) over the window */
static double ti_rat_err_db(int drive, int tone)
{
    static double y[TLEN];
    const double k0 = drive / 127.0, g = 1.0 + 2000.0 * k0 * k0 * k0, wc = 6.283185307179586 / (double)SR;
    const double chp = 1.0 - exp(-wc * 300.0), cg = 1.0 - exp(-wc * fmin(1.0e6 / g, 18000.0)),
                 ct = 1.0 - exp(-wc * 20000.0 * pow(2.0, -5.3 * tone / 127.0));
    double lo = 0.0, op = 0.0, pv = 0.0, tn = 0.0, a = 0.0, b = 0.0, d = 0.0;
    for (int i = 0; i < TLEN; i++) {
        const double x = (double)ti_l[i];
        lo += chp * (x - lo);
        op += cg * (x + g * (x - lo) - op);
        tn += ct * (0.5 * (ti_rclip(0.5 * (pv + op)) + ti_rclip(op)) - tn);
        pv = op;
        y[i] = tn;
    }
    for (int i = TW; i < TLEN; i++)
        a += y[i] * y[i], b += (double)to_l[i] * (double)to_l[i];
    for (int i = TW; i < TLEN; i++) {
        const double e = y[i] / sqrt(a) - (double)to_l[i] / sqrt(b);
        d += e * e;
    }
    return 10.0 * log10(d + 1e-30);
}
/* the slot's pair of sides, n frames: the sine in both, side idx of the right moved by dx */
static float ti_bl[256], ti_br[256];
static int ti_pair(int ef, int k0, int k1, int n, int idx, float dx)
{
    ti_start(ef, k0, k1, 80, 127);
    for (int i = 0; i < n; i++)
        ti_bl[i] = ti_br[i] = 0.3f * fm_sinf(0.14f * (float)i);
    ti_br[idx] += dx;
    efx_slot_run(&ti_sl, 0, 120.0f, 0, ti_mem, ti_bl, ti_br, (uint32_t)n);
    return fm_fabsf(ti_br[idx] - ti_bl[idx]) > 1e-4f;
}

static int ti_peak(const float *y, int n, double *sum)   /* where the impulse response peaks; its area in *sum */
{
    int at = 0;
    *sum = 0.0;
    for (int i = 0; i < n; i++) {
        *sum += (double)y[i];
        if (fm_fabsf(y[i]) > fm_fabsf(y[at]))
            at = i;
    }
    return at;
}
static void ti_impulse(int mode, int tone, int mix)
{
    memset(ti_l, 0, sizeof ti_l);
    memset(ti_r, 0, sizeof ti_r);
    ti_l[0] = ti_r[0] = 1.0f;
    ti_start(EF_JUNO, mode, tone, 0, mix);
    ti_blocks(0, 1024);
}
/* a slot's mix halved at a block's end: the largest step across it against the steady ones either side */
static void ti_mix_step(int ef, int k0, int k1, int k2, float *across, float *steady)
{
    ti_sine(743, 0.4);
    ti_start(ef, k0, k1, k2, 127);
    ti_blocks(0, 8192);
    ti_sl.mix = 64;
    ti_blocks(8192, 16384);
    *across = ti_step(to_l, 8191, 8192 + 2048);
    *steady = fm_maxf(ti_step(to_l, 2048, 8192), ti_step(to_l, 12288, 16384));
}
static void track_inserts(void)
{
    static const int RATS[4][3] = {{14, 50, -35}, {22, 90, -40}, {70, 50, -37}, {127, 0, -31}};   /* (drive, tone, the dB that
                                                  * the 3% clip may stand from the exact one's) */
    int ok;

    printf("-- rat, juno, tape in a track's slot: curve, level, aliasing, pairs, delays, glide, mix steps\n");
    ok = 1;
    for (int c = 0; c < 4; c++) {
        double e;
        ti_sine(743, 0.3);
        ti_start(EF_RAT, RATS[c][0], RATS[c][1], 80, 127);
        ti_blocks(0, TLEN);
        e = ti_rat_err_db(RATS[c][0], RATS[c][1]);
        printf("  rat drive %3d tone %3d: output against the exact clip %+6.1f dB, level %+5.2f dB\n", RATS[c][0],
               RATS[c][1], e, 20.0 * log10(ti_rms(to_l, TW, TN) / ti_rms(ti_l, TW, TN)));
        ok &= e < (double)RATS[c][2] && fabs(20.0 * log10(ti_rms(to_l, TW, TN) / ti_rms(ti_l, TW, TN))) < 0.5;
    }
    check("rat: its output close to the exact clip's (-31 .. -40 dB by the drive), at level 80 as loud as the dry (0.5 dB)", ok);

    ok = 1;
    for (int c = 0; c < 2; c++) {
        const int m = c ? 3713 : 743;
        double a;
        ti_sine(m, 0.5);
        ti_start(EF_RAT, 127, 0, 80, 127);
        ti_blocks(0, TLEN);
        a = ti_alias_db(to_l, m);
        printf("  rat drive 127 tone 0, %4d Hz: folded harmonics %6.1f dB under the fundamental\n",
               (int)((double)m * SR / TN + 0.5), a);
        ok &= a < (c ? -12.0 : -20.0);
    }
    check("rat: folded harmonics at full drive no worse than the 2x clip's (-20 dB at 1 kHz, -12 at 5 kHz)", ok);

    ok = 1;
    ti_sine(743, 0.4);
    ti_start(EF_RAT, 70, 50, 80, 127);
    ti_blocks(0, TLEN);
    ok &= !memcmp(to_l, to_r, sizeof to_l);
    memcpy(ti_keep, to_l, sizeof to_l);
    for (int i = 0; i < TLEN; i++)
        ti_r[i] = -ti_l[i];
    ti_start(EF_RAT, 70, 50, 80, 127);
    ti_blocks(0, TLEN);
    {
        double d = 0.0, e = ti_rms(ti_keep, TW, TN);
        for (int i = TW; i < TLEN; i++)
            d += ((double)to_l[i] - (double)ti_keep[i]) * ((double)to_l[i] - (double)ti_keep[i]);
        d = 10.0 * log10(d / (e * e * TN) + 1e-30);
        printf("  rat equal sides run once: left against the left of the same run with the right inverted: %+6.1f dB\n", d);
        ok &= d < -90.0;
    }
    check("rat: equal sides: one pass, the right a copy, the left as when the sides differ", ok);

    ok = 1;
    ti_sine(743, 0.4);
    ti_start(EF_RAT, 70, 50, 80, 127);
    ti_blocks(0, 40 * 256);
    for (int i = 40 * 256; i < 41 * 256; i++)
        ti_r[i] *= 0.5f;
    ti_blocks(40 * 256, 42 * 256);
    for (int i = 41 * 256, n = 0; i < 41 * 256 + 64; i++) {
        n += to_l[i] != to_r[i];
        ok &= i < 41 * 256 + 63 || n > 0;
    }
    check("rat: the sides equal again after a block they differed: the right keeps its own states", ok);

    ok = 1;
    for (int c = 0; c < 2; c++) {
        static const int IDX[5] = {0, 3, 4, 248, 249};
        const int ef = c ? EF_TAPE : EF_RAT;
        for (int j = 0; j < 5; j++)
            ok &= ti_pair(ef, c ? 90 : 5, c ? 60 : 50, 250, IDX[j], 0.2f);
    }
    check("rat and tape: a pair differing at one frame (any, tail of 250 too) is run as two sides", ok);

    ok = 1;
    ti_sine(743, 0.4);
    ti_start(EF_TAPE, 90, 60, 0, 127);
    ti_blocks(0, 8192);
    ok &= !memcmp(to_l, to_r, 8192 * sizeof(float));
    memcpy(ti_keep, to_l, 8192 * sizeof(float));
    for (int i = 0; i < 8192; i++)
        ti_r[i] = -ti_l[i];
    ti_start(EF_TAPE, 90, 60, 0, 127);
    ti_blocks(0, 8192);
    ok &= !memcmp(to_l, ti_keep, 8192 * sizeof(float));
    check("tape: equal sides: right = left bit for bit, left as when the sides differ", ok);

    ok = 1;
    for (int mode = 0; mode < 3; mode++) {
        static const int AT[3][2] = {{74, 235}, {74, 235}, {147, 162}};     /* (frames: 1.66 / 5.35 ms, 1.66 / 5.35, 3.3 / 3.7) */
        static const float PK[3][2] = {{0.424f, 0.619f}, {0.500f, 0.452f}, {0.519f, 0.642f}};
        double sl, sr;
        const int pl = (ti_impulse(mode, 70, 127), ti_peak(to_l, 1024, &sl)), pr = ti_peak(to_r, 1024, &sr);
        ok &= pl == AT[mode][0] && pr == AT[mode][1] && fm_fabsf(to_l[pl] - PK[mode][0]) < 0.01f &&
              fm_fabsf(to_r[pr] - PK[mode][1]) < 0.01f && fabs(sl - 1.0) < 0.02 && fabs(sr - 1.0) < 0.02;
    }
    check("juno: an impulse comes back at each side's delay, as tall as the tone's pole leaves it, of unit area", ok);

    ok = 1;
    for (int mode = 0; mode < 3; mode++)
        for (int mix = 64; mix <= 127; mix += 63) {
            double e = 0.0, d = 0.0;
            rng = 7;
            for (int i = 0; i < TLEN; i++)
                ti_l[i] = 0.3f * noise(), ti_r[i] = 0.3f * noise();
            ti_start(EF_JUNO, mode, 70, 0, mix);
            ti_blocks(0, TLEN);
            for (int i = TW; i < TLEN; i++)
                e += (double)to_l[i] * (double)to_l[i] + (double)to_r[i] * (double)to_r[i],
                d += (double)ti_l[i] * (double)ti_l[i] + (double)ti_r[i] * (double)ti_r[i];
            ok &= fabs(10.0 * log10(e / d) - (mix == 64 ? -3.65 : -7.0)) < 0.3;
        }
    check("juno: noise through each mode at mix 64 / 127 at -3.65 / -7.0 dB of the dry (0.3 dB)", ok);

    {
        float lo, hi;
        ti_sine(149, 0.3);
        ti_start(EF_JUNO, 0, 70, 0, 64);
        ti_blocks(0, 8192);
        lo = ti_step(to_l, 4096, 8192);
        ti_sl.k[0] = 2.0f;
        ti_blocks(8192, 16384);
        hi = ti_step(to_l, 8191, 8192 + 1024);
        printf("  juno mode 0 -> 2 on a 200 Hz sine: largest step across %.4f, steady %.4f\n", (double)hi, (double)lo);
        check("juno: the mode changed under a sine: the reads glide, no step (under 0.02, a jump is 0.2)", hi < 0.02f);
    }
    {
        static const int MK[2][3] = {{70, 127, 80}, {0, 70, 0}};
        static const int MEF[2] = {EF_RAT, EF_JUNO};
        ok = 1;
        for (int c = 0; c < 2; c++) {
            float across, steady;
            ti_mix_step(MEF[c], MK[c][0], MK[c][1], MK[c][2], &across, &steady);
            printf("  %s mix 127 -> 64 under a sine: largest step across %.4f, steady %.4f\n", EFX[MEF[c]].name, (double)across,
                   (double)steady);
            ok &= across < 1.35f * steady;
        }
        check("rat, juno: the mix halved at a block's end: no step beyond the signal's own (1.35x)", ok);
    }
}
int main(void)
{
    static float in[BLK], ol[BLK], orr[BLK];
    int i, b, t;
    char name[160];
    run_t r;

    printf("-- every effect at its defaults on an impulse and a noise burst (peak, RMS of the 3 s, the second\n"
           "   after the burst, the last second; dBFS), written to build/host/fx_<name>.wav\n");
    for (t = 0; t < NFXPICK; t++) {
        const uint8_t *def = t > FXT_REVERB ? RV_SPU_DEFAULT : FXT_DEFAULT[fx_pick_type(t)];
        snprintf(name, sizeof name, "build/host/fx_%s.wav", fx_pick_name(t));
        for (i = 0; name[i]; i++)
            if (name[i] == ' ')
                name[i] = '_';
        run_fx(t, def, &r, name);
        snprintf(name, sizeof name, "  %-10s %6.1f  %6.1f  %6.1f  %6.1f", fx_pick_name(t), (double)db(r.peak),
                 (double)db(r.rms), (double)db(r.rms_after), (double)db(r.rms_end));
        check(name, !r.nan && r.peak > 0.001f && r.peak < 4.0f);
    }
    printf("-- and at mid knobs (64)\n");
    for (t = 0; t < NFXPICK; t++) {
        static const uint8_t mid[4] = {64, 64, 64, 64};
        run_fx(t, mid, &r, 0);
        snprintf(name, sizeof name, "  %-10s %6.1f  %6.1f  %6.1f  %6.1f", fx_pick_name(t), (double)db(r.peak),
                 (double)db(r.rms), (double)db(r.rms_after), (double)db(r.rms_end));
        check(name, !r.nan && r.peak > 0.001f && r.peak < 4.0f);
    }
    {   /* the defaults and the knobs' names */
        static const uint8_t want[NFXT][4] = {{50, 86, 20, 127}, {83, 64, 56, 64}, {80, 80, 64, 40},
                                              {50, 90, 50, 80},  {100, 40, 44, 72}};
        static const char *const names[NFXT][4] = {
            {"rate", "depth", "feedback", "width"}, {"time", "fine", "repeats", "tone"},
            {"rate", "bits", "smooth", "width"},    {"freq", "depth", "rate", "feedback"},
            {"size", "motion", "tone", "damp"}};
        static const char *const picks[NFXPICK] = {"chorus", "delay", "lofi", "phaser", "plate", "PSX room",
                                                   "PSX studio S", "PSX studio M", "PSX studio L", "PSX hall",
                                                   "PSX half echo", "PSX space echo", "PSX chaos echo", "PSX one echo",
                                                   "lush", "shimmer", "lush S"};   /* (PSX: the console's, named so
                                                   * 2026-11-27; lush S the same day) */
        int ok = 1, k;
        check("five send effects (no distortion), the reverb with thirteen modes", NFXT == 5 && NRV == 13 && NFXPICK == 17 &&
                                                                              !strcmp(FXT_NAME[FXT_REVERB], "reverb"));
        for (t = 0; t < NFXT; t++)
            for (k = 0; k < 4; k++)
                ok &= FXT_DEFAULT[t][k] == want[t][k];
        check("FXT_DEFAULT: chorus 50 86 20 127, delay 83 64 56 64, ... plate 100 40 44 72", ok);
        ok = 1;
        for (t = 0; t < NFXPICK; t++) {                  /* (a pick's four knobs: where the slot has them, named so) */
            static const uint8_t AT[NFXT][4] = {{0, 1, 2, 3}, {0, 3, 1, 2}, {0, 1, 2, 3}, {0, 1, 2, 3}, {0, 1, 2, 4}};
            const int ty = fx_pick_type(t), ef = ty == FXT_REVERB ? EF_REVERB : ty == FXT_DELAY ? EF_DELAY
                           : ty == FXT_LOFI ? EF_LOFI : ty == FXT_PHASER ? EF_PHASER : EF_CHORUS;
            ok &= !strcmp(fx_pick_name(t), picks[t]);
            for (k = 0; k < 4; k++) {
                const char *w = efx_knob_word(ef, fx_pick_mode(t), AT[ty][k]);
                ok &= w && !strcmp(w, t == FXT_REVERB + RV_SHIMMER && k == 3 ? "shimmer"
                                      : t > FXT_REVERB ? (const char *[]){"size", "decay", "tone", "damp"}[k]
                                                      : names[ty][k]) && strlen(w) <= 8;
            }
        }
        check("picks: chorus .. phaser, plate .. shimmer; their knobs the catalog's, named as before (at most 8 letters)", ok);
    }
    {   /* the memory each needs of the pool on a send (2 KB blocks): the reverb's modes their own */
        static const uint8_t want[NFXPICK] = {2, 46, 2, 0, 12, 5, 4, 10, 14, 22, 4, 31, 32, 32, 26, 28, 11};
        int ok = 1;
        for (t = 0; t < NFXPICK; t++) {
            uint8_t o[9];
            fx_pick_slot(t, FXT_DEFAULT[fx_pick_type(t)], 127, 0, 0, o);
            const int md = o[0] == EF_DELAY ? 0 : o[5];   /* (a delay's mode: the blocks it asks for; 0: its longest) */
            ok &= efx_need(o[0], md, 1) == want[t];
            if (efx_need(o[0], md, 1) != want[t])
                printf("  %s: %d blocks\n", fx_pick_name(t), efx_need(o[0], md, 1));
        }
        check("the pool: delay 46 blocks at its longest, plate 12, room 5 .. chaos echo 32, lush 26, shimmer 28, chorus 2", ok);
        fxo_init(fx);
        fx_memory(fx, 0, 0);
        check("no memory: silent, not awake", !fx_room(fx) && !fx_awake(fx));
    }
    {   /* the knobs at their ends, every effect: still finite and bounded */
        int ok = 1, k;
        for (t = 0; t < NFXPICK && ok; t++)
            for (k = 0; k < 2 && ok; k++) {
                uint8_t kn[4] = {(uint8_t)(k ? 127 : 0), (uint8_t)(k ? 127 : 0), (uint8_t)(k ? 0 : 127), (uint8_t)(k ? 127 : 0)};
                run_fx(t, kn, &r, 0);
                ok = !r.nan && r.peak < 8.0f;
                if (!ok)
                    printf("  %s knobs %d: peak %.2f nan %d\n", fx_pick_name(t), k, (double)r.peak, r.nan);
            }
        check("knobs at their ends: finite, under +18 dBFS", ok);
    }

    printf("-- delay at 120 BPM: time 1/4 = 0.5 s, dotted 1/8 = 0.375 s\n");
    {
        /* time 121: (121 * 10) >> 7 = 9, 1/4; time 108: 8, 1/8D; fine 64 (none); repeats 0.47; tone open.
         * The impulse's echoes are looked for in a run longer than run_fx's window */
        static const uint8_t kn[2][4] = {{121, 64, 64, 127}, {108, 64, 64, 127}};
        static const int at[2] = {22050, 16538};
        int s;
        for (s = 0; s < 2; s++) {
            float pl = 0.0f, pr = 0.0f;
            int at_l = 0, at_r = 0;
            fxo_init(fx);
            fx_tempo(fx, 120.0f);
            fxo_set(FXT_DELAY, kn[s]);
            for (b = 0; b < 50000 / BLK; b++) {
                memset(in, 0, sizeof in);
                if (b == 0)
                    in[0] = 1.0f;
                memset(ol, 0, sizeof ol);
                memset(orr, 0, sizeof orr);
                fx_process(fx, in, ol, orr, BLK);
                for (i = 0; i < BLK; i++) {
                    int tt = b * BLK + i;
                    if (tt > 100 && fm_fabsf(ol[i]) > pl) { pl = fm_fabsf(ol[i]); at_l = tt; }
                    if (tt > 100 && fm_fabsf(orr[i]) > pr) { pr = fm_fabsf(orr[i]); at_r = tt; }
                }
            }
            snprintf(name, sizeof name, "  %s: first echo left at %d (%d), right at %d (%d)", s ? "1/8D" : "1/4 ",
                     at_l, at[s], at_r, 2 * at[s]);
            check(name, at_l >= at[s] - 2 && at_l <= at[s] + 3 && at_r >= 2 * at[s] - 2 && at_r <= 2 * at[s] + 4 &&
                        pl > 0.3f && pr > 0.1f);
        }
        {   /* the times too long for the longest line (1.01 s) halved: 1/4 below 60 BPM, 1/4D below 90, 1/8D below 45,
             * fine counted */
            int ok = fx_delay_halves(121, 64, 60.0f, 0) == 0 && fx_delay_halves(121, 64, 59.0f, 0) == 1 &&
                     fx_delay_halves(121, 64, 29.0f, 0) == 2 && fx_delay_halves(124, 64, 90.0f, 0) == 0 &&
                     fx_delay_halves(124, 64, 89.0f, 0) == 1 && fx_delay_halves(108, 64, 45.0f, 0) == 0 &&
                     fx_delay_halves(108, 64, 44.0f, 0) == 1 && fx_delay_halves(108, 127, 55.0f, 0) == 1 &&
                     fx_delay_halves(6, 0, 30.0f, 0) == 0 && fx_delay_div(121) == 9 && fx_delay_div(122) == 10 &&
                     fx_delay_div(115) == 8;
            for (i = 0; i < 128; i++)                        /* every knob a time, in order */
                ok &= fx_delay_div(i) >= 0 && fx_delay_div(i) < FX_DL_N && (!i || fx_delay_div(i) >= fx_delay_div(i - 1));
            check("delay: 1/4 halved below 60 BPM, 1/4D below 90, 1/8D below 45; the knob's eleven times in order", ok);
        }
        {   /* the delay returns only its echoes: the send itself is not passed through */
            static const uint8_t kd[4] = {100, 64, 127, 127};
            impulse(FXT_DELAY, kd, imp_l, imp_r, 2048);
            check("delay: no dry in the return", imp_l[0] == 0.0f && imp_r[0] == 0.0f);
        }
        {   /* tone: the right's first echo (once through the repeats' low-pass) is brighter at 110 than at 20 */
            static const uint8_t kt[2][4] = {{83, 64, 100, 20}, {83, 64, 100, 110}};
            float br[2];
            int s2;
            for (s2 = 0; s2 < 2; s2++) {                     /* 1/8 at 120 BPM: 11025 samples; right at 22050 */
                impulse(FXT_DELAY, kt[s2], imp_l, imp_r, 24064);
                br[s2] = bright(imp_r, 22050 - 16, 22050 + 2000);
            }
            snprintf(name, sizeof name, "  tone 20 -> 110: the repeats brighter (%.4f -> %.4f)", (double)br[0], (double)br[1]);
            check(name, br[1] > br[0] * 4.0f);
        }
        {   /* PING WIDTH: 127 as fx_init has it (the bounce hard left and right), 0 the echoes centred (left = right),
             * 64 between; the same power at each */
            static const uint8_t kw[4] = {83, 64, 100, 64};
            static float l127[24064], r127[24064];
            static const int ws[3] = {127, 64, 0};
            float e[3], side[3];
            int s2, i, same = 1;
            for (s2 = 0; s2 < 3; s2++) {
                imp_width = ws[s2];
                impulse(FXT_DELAY, kw, imp_l, imp_r, 24064);
                e[s2] = side[s2] = 0.0f;
                for (i = 0; i < 24064; i++) {
                    e[s2] += imp_l[i] * imp_l[i] + imp_r[i] * imp_r[i];
                    side[s2] += (imp_l[i] - imp_r[i]) * (imp_l[i] - imp_r[i]);
                    if (s2 == 0) {
                        l127[i] = imp_l[i];
                        r127[i] = imp_r[i];
                    }
                }
            }
            imp_width = 127;
            {   /* 127 set by fx_width: the same samples as without it */
                fxo_init(fx);
                fxo_width(64);
                fxo_width(127);
                impulse(FXT_DELAY, kw, imp_l, imp_r, 24064);
                for (i = 0; i < 24064; i++)
                    same &= imp_l[i] == l127[i] && imp_r[i] == r127[i];
            }
            snprintf(name, sizeof name, "  width 127 / 64 / 0: power %.4f / %.4f / %.4f, sides %.4f / %.4f / %.4f",
                     (double)e[0], (double)e[1], (double)e[2], (double)side[0], (double)side[1], (double)side[2]);
            check(name, same && side[2] == 0.0f && side[1] > 0.1f * side[0] && side[1] < 0.9f * side[0] &&
                        fm_fabsf(e[1] - e[0]) < 0.02f * e[0] && fm_fabsf(e[2] - e[0]) < 0.02f * e[0]);
        }
    }

    printf("-- reverb decays, and is silent when left alone; no dry; its damp\n");
    {
        static const uint8_t kn[4] = {64, 40, 40, 72};
        int d;
        float br[2];
        for (d = 0; d < 2; d++) {                                /* damp 0 and 127: the send never passes */
            uint8_t kd[4] = {64, 40, 64, (uint8_t)(d ? 127 : 0)};
            impulse(FXT_REVERB, kd, imp_l, imp_r, SR);           /* the combs answer ~550 samples later */
            check(d ? "  reverb damp 127: no dry in the return" : "  reverb damp 0: no dry in the return",
                  imp_l[0] == 0.0f && imp_r[0] == 0.0f);
            br[d] = bright(imp_l, 4410, SR);                     /* the tail from 0.1 s */
        }
        snprintf(name, sizeof name, "  damp 0 -> 127: the tail darker (%.4f -> %.4f)", (double)br[0], (double)br[1]);
        check(name, br[1] < br[0] * 0.5f);
        run_fx(FXT_REVERB, kn, &r, 0);
        snprintf(name, sizeof name, "  after the burst %.1f dB, two seconds on %.1f dB", (double)db(r.rms_after),
                 (double)db(r.rms_end));
        check(name, r.rms_after > 0.001f && r.rms_end < r.rms_after * 0.1f);
        for (b = 0; b < 20 * SR / BLK; b++) {                    /* 20 s of silence: it must empty */
            memset(in, 0, sizeof in);
            memset(ol, 0, sizeof ol);
            memset(orr, 0, sizeof orr);
            fx_process(fx, in, ol, orr, BLK);
        }
        {
            float pk = 0.0f;
            for (i = 0; i < BLK; i++)
                pk = fm_maxf(pk, fm_fabsf(ol[i]));
            check("reverb tail gone after 20 s", pk < 1e-5f);
        }
    }

    printf("-- the slot's filter page and a change of effect\n");
    {
        static const uint8_t kn[4] = {127, 127, 0, 0};             /* the lofi at 44.1 kHz, 16 bits, unsmoothed: a wire */
        float lo = 0.0f, hi = 0.0f, lo2 = 0.0f, hi2 = 0.0f;
        fxo_init(fx);
        fxo_set(FXT_LOFI, kn);
        fx_filter(fx, 0, 127);
        for (b = 0; b < 40; b++) {
            for (i = 0; i < BLK; i++)
                in[i] = 0.3f * fm_sin_turns((float)(b * BLK + i) * (60.0f / SR)) +
                        0.3f * fm_sin_turns((float)(b * BLK + i) * (8000.0f / SR));
            memset(ol, 0, sizeof ol);
            memset(orr, 0, sizeof orr);
            fx_process(fx, in, ol, orr, BLK);
        }
        fx_filter(fx, 100, 127);                                 /* a high-pass at ~1.6 kHz */
        for (b = 0; b < 60; b++) {
            for (i = 0; i < BLK; i++)
                in[i] = 0.3f * fm_sin_turns((float)(b * BLK + i) * (60.0f / SR));
            memset(ol, 0, sizeof ol);
            memset(orr, 0, sizeof orr);
            fx_process(fx, in, ol, orr, BLK);
            if (b >= 40)
                for (i = 0; i < BLK; i++)
                    lo += ol[i] * ol[i];
        }
        for (b = 0; b < 60; b++) {
            for (i = 0; i < BLK; i++)
                in[i] = 0.3f * fm_sin_turns((float)(b * BLK + i) * (8000.0f / SR));
            memset(ol, 0, sizeof ol);
            memset(orr, 0, sizeof orr);
            fx_process(fx, in, ol, orr, BLK);
            if (b >= 40)
                for (i = 0; i < BLK; i++)
                    hi += ol[i] * ol[i];
        }
        check("high-pass 100: 60 Hz under 8 kHz by 20 dB", lo < hi * 0.01f && hi > 0.01f);
        fx_filter(fx, 0, 40);                                    /* a low-pass at ~165 Hz */
        for (b = 0; b < 60; b++) {
            for (i = 0; i < BLK; i++)
                in[i] = 0.3f * fm_sin_turns((float)(b * BLK + i) * (60.0f / SR));
            memset(ol, 0, sizeof ol);
            memset(orr, 0, sizeof orr);
            fx_process(fx, in, ol, orr, BLK);
            if (b >= 40)
                for (i = 0; i < BLK; i++)
                    lo2 += ol[i] * ol[i];
        }
        for (b = 0; b < 60; b++) {
            for (i = 0; i < BLK; i++)
                in[i] = 0.3f * fm_sin_turns((float)(b * BLK + i) * (8000.0f / SR));
            memset(ol, 0, sizeof ol);
            memset(orr, 0, sizeof orr);
            fx_process(fx, in, ol, orr, BLK);
            if (b >= 40)
                for (i = 0; i < BLK; i++)
                    hi2 += ol[i] * ol[i];
        }
        check("low-pass 40: 8 kHz under 60 Hz by 20 dB", hi2 < lo2 * 0.01f && lo2 > 0.01f);
        {   /* switch to the reverb mid-stream: no NaN, no leftover */
            static const uint8_t kr[4] = {64, 64, 64, 127};
            int ok = 1;
            fxo_set(FXT_REVERB, kr);
            for (b = 0; b < 100; b++) {
                memset(in, 0, sizeof in);
                memset(ol, 0, sizeof ol);
                memset(orr, 0, sizeof orr);
                fx_process(fx, in, ol, orr, BLK);
                for (i = 0; i < BLK; i++)
                    ok &= ol[i] == ol[i] && fm_fabsf(ol[i]) < 0.01f;
            }
            check("a change of effect starts quiet", ok);
        }
    }

    printf("-- lofi: width spreads the sides\n");
    {
        int c;
        for (c = 0; c < 2; c++) {                                /* width 0: L = R exactly; width 127: they differ */
            uint8_t kn[4] = {64, 93, 78, (uint8_t)(c ? 127 : 0)};
            float diff = 0.0f, e2 = 0.0f;
            int same = 1;
            fxo_init(fx);
            fxo_set(FXT_LOFI, kn);
            for (b = 0; b < 60; b++) {
                for (i = 0; i < BLK; i++)
                    in[i] = 0.3f * noise();
                memset(ol, 0, sizeof ol);
                memset(orr, 0, sizeof orr);
                fx_process(fx, in, ol, orr, BLK);
                for (i = 0; i < BLK; i++) {
                    same &= ol[i] == orr[i];
                    diff += (ol[i] - orr[i]) * (ol[i] - orr[i]);
                    e2 += ol[i] * ol[i];
                }
            }
            snprintf(name, sizeof name, "  lofi width %d: the sides %s (L-R at %.1f dB of L)", c ? 127 : 0,
                     c ? "differ" : "are the same", (double)(10.0f * 0.30103f * fm_log2f(diff / e2 + 1e-12f)));
            check(name, c ? (!same && diff > e2 * 0.5f) : same);
        }
    }

    printf("-- master\n");
    {
        static float pl[BLK], pr[BLK], mll[BLK], mlr[BLK], ol2[BLK], or2[BLK], hist_l[BLK * 4], hist_r[BLK * 4];
        int ok = 1, n = 0;
        MS_INIT();
        memset(hist_l, 0, sizeof hist_l);
        memset(hist_r, 0, sizeof hist_r);
        for (b = 0; b < 200; b++) {
            for (i = 0; i < BLK; i++) {
                pl[i] = 0.2f * noise(); pr[i] = 0.2f * noise(); mll[i] = 0.2f * noise(); mlr[i] = 0.2f * noise();   /* (a side's
                                                 * sum at most 0.4: under the limiter's ceiling on any 2x read) */
                hist_l[(n + i) % (BLK * 4)] = pl[i] + mll[i];
                hist_r[(n + i) % (BLK * 4)] = pr[i] + mlr[i];
            }
            master_process(ms, pl, pr, mll, mlr, ol2, or2, BLK);
            for (i = 0; i < BLK; i++) {
                int t0 = n + i - 64;                               /* the limiter looks 64 samples ahead */
                if (t0 >= 0)
                    ok &= ol2[i] == hist_l[t0 % (BLK * 4)] && or2[i] == hist_r[t0 % (BLK * 4)];
            }
            n += BLK;
        }
        check("EQ flat (64): bit-transparent (drums + melodic, 64 samples late)", ok);
        /* the EQ set: the bands move */
        {
            float lo0 = 0.0f, lo1 = 0.0f, hi0 = 0.0f, hi1 = 0.0f;
            int pass;
            for (pass = 0; pass < 2; pass++) {
                master_set(ms, MS_EQ_LO, pass ? 127 : 64);
                master_set(ms, MS_EQ_HI, pass ? 0 : 64);
                for (b = 0; b < 120; b++) {
                    for (i = 0; i < BLK; i++) {
                        pl[i] = pr[i] = 0.2f * fm_sin_turns((float)(b * BLK + i) * (60.0f / SR));
                        mll[i] = mlr[i] = 0.0f;
                    }
                    master_process(ms, pl, pr, mll, mlr, ol2, or2, BLK);
                    if (b >= 60)
                        for (i = 0; i < BLK; i++)
                            *(pass ? &lo1 : &lo0) += ol2[i] * ol2[i];
                }
                for (b = 0; b < 120; b++) {
                    for (i = 0; i < BLK; i++) {
                        pl[i] = pr[i] = 0.2f * fm_sin_turns((float)(b * BLK + i) * (10000.0f / SR));
                        mll[i] = mlr[i] = 0.0f;
                    }
                    master_process(ms, pl, pr, mll, mlr, ol2, or2, BLK);
                    if (b >= 60)
                        for (i = 0; i < BLK; i++)
                            *(pass ? &hi1 : &hi0) += ol2[i] * ol2[i];
                }
            }
            snprintf(name, sizeof name, "EQ low 127, high 0: low +12 dB (%.1f dB), high -12 dB (%.1f dB)",
                     (double)(10.0f * 0.30103f * fm_log2f(lo1 / lo0)), (double)(10.0f * 0.30103f * fm_log2f(hi1 / hi0)));
            check(name, lo1 > lo0 * 10.0f && lo1 < lo0 * 20.0f && hi1 < hi0 * 0.1f && hi1 > hi0 * 0.05f);
        }
        MS_INIT();
        {   /* the limiter: a signal at 4x full scale never passes 1.0 */
            float pk = 0.0f;
            master_set(ms, MS_LEVEL, 127);
            for (b = 0; b < 400; b++) {
                for (i = 0; i < BLK; i++) {
                    pl[i] = pr[i] = 2.0f * noise();
                    mll[i] = mlr[i] = 2.0f * ((b & 8) ? 1.0f : -1.0f);
                }
                master_process(ms, pl, pr, mll, mlr, ol2, or2, BLK);
                for (i = 0; i < BLK; i++) {
                    ok &= ol2[i] == ol2[i];
                    pk = fm_maxf(pk, fm_maxf(fm_fabsf(ol2[i]), fm_fabsf(or2[i])));
                }
            }
            snprintf(name, sizeof name, "limiter on a 4x signal: peak %.3f, no NaN", (double)pk);
            check(name, ok && pk <= 1.0f);
        }
        {   /* the true-peak limiter: what comes out never reads over -1 dBTP on the 16x meter (0.1 dB allowed; 0.5 dB
             * for full-scale white noise and near Nyquist, 0.75 dB for hats: the 2x detector reads a peak between its two
             * points low by up to cos(pi f / 2 fs), 3 dB at Nyquist), and it limits to the ceiling rather than muting */
            static float tl[NS], tr[NS], ol3[NS], or3[NS];
            const float ceil_lin = 0.89125f;
            ov_init();
            for (t = 0; t < NSG; t++) {
                float tin, tout;
                sig_fill(t, tl, tr, NS);
                MS_INIT();
                run_master(tl, tr, ol3, or3, NS, BLK);
                tin = fm_maxf(tp_meter(tl, NS), tp_meter(tr, NS));
                tout = fm_maxf(tp_meter(ol3, NS), tp_meter(or3, NS));
                snprintf(name, sizeof name, "  true peak, %-20s %5.2f -> %5.2f dBTP", SG_NAME[t], (double)db(tin), (double)db(tout));
                check(name, tin > 1.0f && tout <= ceil_lin * (t == SG_DRUMS ? 1.0902f : t == SG_NEAR_NYQ || t == SG_NOISE_BURSTS ? 1.0593f : 1.0116f) && tout > 0.8f);
            }
        }
        {   /* the gain moves in a ramp, never a step: a 200 Hz sine at 1.0 jumps to 3.0 at sample 5000 and is limited
             * down to 0.3. The gain is the output over the input 64 samples before it, read where both are well off
             * zero; it ramps before the loud samples come out, over the quieter ones still in the line */
            static float tl[NS], tr[NS], ol3[NS], or3[NS];
            float step = 0.0f, g_lo = 9.0f;
            for (i = 0; i < 8000; i++)
                tl[i] = tr[i] = (i < 5000 ? 1.0f : 3.0f) * fm_sin_turns((float)i * (200.0f / SR));
            MS_INIT();
            run_master(tl, tr, ol3, or3, 8000, BLK);
            for (i = 4100; i < 8000; i++) {
                float a = tl[i - 64], a1 = tl[i - 65];
                if (fm_fabsf(a) > 0.5f && fm_fabsf(a1) > 0.5f) {
                    float g = ol3[i] / a, g1 = ol3[i - 1] / a1;
                    step = fm_maxf(step, fm_fabsf(g - g1));
                    g_lo = fm_minf(g_lo, g);
                }
            }
            snprintf(name, sizeof name, "  the gain ramps: its largest step %.4f a sample, down to %.2f", (double)step, (double)g_lo);
            check(name, step < 0.02f && g_lo < 0.34f && g_lo > 0.25f);
        }
        {   /* the release follows the program: a 5 ms burst is let go of within 0.3 s; after 0.5 s of limiting the gain
             * has not snapped back 0.1 s later (no pumping) and is back within 2 s */
            static float tl[3 * SR], tr[3 * SR], ol3[3 * SR], or3[3 * SR];
            float r_short = 0.0f, r_long_a = 0.0f, r_long_b = 0.0f;
            for (int c = 0; c < 2; c++) {
                int len = c ? SR / 2 : 220;
                for (i = 0; i < 3 * SR; i++)
                    tl[i] = tr[i] = (i < len ? 2.0f : 0.1f) * fm_sin_turns((float)i * (200.0f / SR));
                MS_INIT();
                run_master(tl, tr, ol3, or3, 3 * SR, BLK);
                if (!c)
                    r_short = rms_ratio(tl, ol3, len + (int)(0.3f * SR));
                else {
                    r_long_a = rms_ratio(tl, ol3, len + (int)(0.1f * SR));
                    r_long_b = rms_ratio(tl, ol3, len + 2 * SR);
                }
            }
            snprintf(name, sizeof name, "  release: 5 ms burst back to %.3f at 0.3 s; 0.5 s burst %.2f at 0.1 s, %.3f at 2 s",
                     (double)r_short, (double)r_long_a, (double)r_long_b);
            check(name, r_short > 0.97f && r_long_a < 0.9f && r_long_b > 0.97f);
        }
        {   /* however the samples are cut into blocks the output is the same, to the bit */
            static float tl[NS], tr[NS], ol3[NS], or3[NS], ol4[NS], or4[NS];
            static const int chunk[4] = {1, 7, 100, 256};
            int same = 1;
            sig_fill(SG_DRUMS, tl, tr, NS);
            MS_INIT();
            master_set(ms, MS_COMP, 60);
            run_master(tl, tr, ol3, or3, NS, BLK);
            for (int c = 0; c < 4; c++) {
                MS_INIT();
                master_set(ms, MS_COMP, 60);
                run_master(tl, tr, ol4, or4, NS, chunk[c]);
                same &= memcmp(ol3, ol4, sizeof ol3) == 0 && memcmp(or3, or4, sizeof or3) == 0;
            }
            check("  the same output in blocks of 1, 7, 100, 256 as in 64 (bit for bit)", same);
        }
        {   /* the quiet skip holds to its bound: eight samples that alternate as a sinc does between its 4th and 5th (the
             * worst case for the 8-tap detector: 2.15x their level) read 0.86 at 0.40, under the ceiling, and pass as
             * they are; at 0.44 they read 0.94 and are limited */
            static float tl[NS], tr[NS], ol3[NS], or3[NS];
            static const float sg[8] = {-1.0f, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f, -1.0f};
            static const float amp[2] = {0.40f, 0.44f};
            const float ceil_lin = 0.89125f;
            for (int c = 0; c < 2; c++) {
                float tin, tout;
                for (i = 0; i < NS; i++)
                    tl[i] = tr[i] = 0.0f;
                for (i = 0; i < 8; i++)
                    tl[1000 + i] = tr[1000 + i] = amp[c] * sg[i];
                MS_INIT();
                run_master(tl, tr, ol3, or3, NS, BLK);
                tin = tp_meter(tl, NS);
                tout = fm_maxf(tp_meter(ol3, NS), tp_meter(or3, NS));
                snprintf(name, sizeof name, "  worst-case burst at %.2f: %.2f -> %.2f dBTP", (double)amp[c], (double)db(tin), (double)db(tout));
                check(name, c == 0 ? tin < ceil_lin && tout > 0.99f * tin : tin > ceil_lin * 1.03f && tout <= ceil_lin * 1.0116f);
            }
        }
        {   /* master_clear leaves a master that has limited hard and taken a burst far off the bus's scale as a new one */
            static float tl[NS], tr[NS], ol3[NS], or3[NS], ol4[NS], or4[NS];
            sig_fill(SG_DRUMS, tl, tr, NS);
            for (i = 500; i < 600; i++)
                tl[i] = tr[i] = 1.0e6f;
            MS_INIT();
            run_master(tl, tr, ol3, or3, NS, BLK);
            master_clear(ms);
            sig_fill(SG_QUARTER, tl, tr, NS);
            run_master(tl, tr, ol3, or3, NS, BLK);
            MS_INIT();
            run_master(tl, tr, ol4, or4, NS, BLK);
            check("  master_clear after hard limiting and a 1e6 burst: as a new master (bit for bit)",
                  memcmp(ol3, ol4, sizeof ol3) == 0 && memcmp(or3, or4, sizeof or3) == 0);
        }
        {   /* polish: a de-harsh band. The 2 .. 5 kHz band is cut when it stands over its two neighbours (a peak sticking
             * out of the spectrum), by how far, at the knob's say; balanced material, roll-offs and tilts are left alone,
             * the stage never boosts, at 0 it is not there, and its output does not depend on the block size */
            static float tl[NP], tr[NP], ol3[NP], or3[NP], ol4[NP], or4[NP], ol5[NP], or5[NP];
            static const int chunk[4] = {1, 7, 100, 256};
            float c127, c40, c20, pk_off = 0.0f;
            int same = 1, flat = 1, k;
            pink_fill(tl, tr, NP, 6.0f, 0.25f);                       /* a 3.5 kHz tone 6 dB over pink noise */
            MS_INIT();
            run_master(tl, tr, ol4, or4, NP, BLK);
            pk_off = fm_maxf(tp_meter(ol4, NP), tp_meter(or4, NP));
            snprintf(name, sizeof name, "  polish: the signals leave the limiter idle (the polish-off peak %.2f)", (double)pk_off);
            check(name, pk_off < 0.8f);
            c127 = polish_cut(tl, tr, 127, BLK, ol3, or3);
            c40 = polish_cut(tl, tr, POLISH_DEF, BLK, ol5, or5);
            c20 = polish_cut(tl, tr, 20, BLK, ol5, or5);
            snprintf(name, sizeof name, "  polish: a tone 6 dB over pink: the band %.1f dB at 127, %.1f at %d, %.1f at 20", (double)c127,
                     (double)c40, POLISH_DEF, (double)c20);
            check(name, c127 < -6.0f && c127 > -10.0f && c40 < -1.5f && c40 > -4.5f && c20 < -0.5f && c20 > c40 && c40 > c127);
            for (k = 0; k < 4; k++) {
                polish_cut(tl, tr, 127, chunk[k], ol4, or4);
                same &= memcmp(ol3, ol4, sizeof ol3) == 0 && memcmp(or3, or4, sizeof or3) == 0;
            }
            check("  polish: the same output in blocks of 1, 7, 100, 256 as in 64 (bit for bit)", same);
            master_init(ms);                                           /* a master as it starts: polish on by default */
            run_master(tl, tr, ol4, or4, NP, BLK);
            MS_INIT();
            run_master(tl, tr, ol5, or5, NP, BLK);
            c40 = db(fm_sqrtf(band_energy(ol4, SR, NP) / (band_energy(ol5, SR, NP) + 1e-20f)));
            snprintf(name, sizeof name, "  polish: on at the master's start (the same tone: the band %.1f dB)", (double)c40);
            check(name, c40 < -1.5f && c40 > -4.5f);
            {   /* at 0 the stage releases its cut and stops: once the cut is gone (0.85 s on) a stretch run with polish on,
                 * then off, comes out as one that never had it, bit for bit */
                static float ol6[NP], or6[NP];
                const int gone = NP / 2 + SR * 17 / 20;
                MS_INIT();
                run_master(tl, tr, ol6, or6, NP, BLK);
                MS_INIT();
                master_set(ms, MS_POLISH, 127);
                run_master(tl, tr, ol4, or4, NP / 2, BLK);
                master_set(ms, MS_POLISH, 0);
                run_master(tl + NP / 2, tr + NP / 2, ol4 + NP / 2, or4 + NP / 2, NP / 2, BLK);
                snprintf(name, sizeof name, "  polish: at 0 the bus passes bit for bit (the tail of a stretch it was on for)");
                check(name, memcmp(ol4 + gone, ol6 + gone, (NP - gone) * sizeof(float)) == 0 &&
                            memcmp(or4 + gone, or6 + gone, (NP - gone) * sizeof(float)) == 0);
            }
            {   /* a cut in force when the knob reaches 0 is let go over the release, not dropped: the band does not step, and
                 * where the stage stops does not depend on the block size */
                const int sw = NP / 2, w = 512;
                float step;
                int same6 = 1;
                MS_INIT();
                master_set(ms, MS_POLISH, 127);
                run_master(tl, tr, ol4, or4, sw, BLK);
                master_set(ms, MS_POLISH, 0);
                run_master(tl + sw, tr + sw, ol4 + sw, or4 + sw, NP - sw, BLK);
                step = db(fm_sqrtf(band_energy(ol4 + sw, 0, w) / (band_energy(ol4 + sw - w, 0, w) + 1e-20f)));
                snprintf(name, sizeof name, "  polish: to 0 with the band cut %.1f dB: the band steps %+.1f dB, not back up", (double)c127,
                         (double)step);
                check(name, fm_fabsf(step) < 2.0f);
                for (k = 0; k < 4; k++) {
                    MS_INIT();
                    master_set(ms, MS_POLISH, 127);
                    run_master(tl, tr, ol5, or5, sw, chunk[k]);
                    master_set(ms, MS_POLISH, 0);
                    run_master(tl + sw, tr + sw, ol5 + sw, or5 + sw, NP - sw, chunk[k]);
                    same6 &= memcmp(ol4, ol5, sizeof ol4) == 0 && memcmp(or4, or5, sizeof or4) == 0;
                }
                check("  polish: the release to 0 gives the same output in blocks of 1, 7, 100, 256 as in 64 (bit for bit)", same6);
            }
            {   /* turning it on starts it from nothing: a master that ran it hot on a loud tone, and sat at 0 through some
                 * silence (long enough for its cut to let go), comes back as one that was never on, whatever the stage's
                 * states were when it stopped */
                static float ol6[NP], or6[NP];
                const int ta = SR / 4, tz = ta + 40000, te = tz + 8192;
                int w;
                pink_fill(tl, tr, NP, 6.0f, 0.25f);
                for (i = ta; i < tz; i++)
                    tl[i] = tr[i] = 0.0f;
                for (w = 0; w < 2; w++) {                              /* w 0: on through the tone, w 1: never */
                    float *oa = w ? ol6 : ol4, *ob = w ? or6 : or4;
                    MS_INIT();
                    master_set(ms, MS_POLISH, w ? 0 : 127);
                    run_master(tl, tr, oa, ob, ta, BLK);
                    master_set(ms, MS_POLISH, 0);
                    run_master(tl + ta, tr + ta, oa + ta, ob + ta, tz - ta, BLK);
                    master_set(ms, MS_POLISH, 127);
                    run_master(tl + tz, tr + tz, oa + tz, ob + tz, te - tz, BLK);
                }
                check("  polish: on again after a hot stretch: as if it had never run (bit for bit)",
                      memcmp(ol4 + tz, ol6 + tz, (te - tz) * sizeof(float)) == 0 &&
                      memcmp(or4 + tz, or6 + tz, (te - tz) * sizeof(float)) == 0);
            }
            {   /* a burst far off the bus's scale (its square overflows) does not leave the detector dead: the tone is cut
                 * as it was, read before the limiter (which would spend seconds letting go of such a burst) */
                pink_fill(tl, tr, NP, 6.0f, 0.25f);
                for (i = 100; i < 164; i++)
                    tl[i] = tr[i] = 1.0e20f;
                fx_host_stage = 3;
                c127 = polish_cut(tl, tr, 127, BLK, ol3, or3);
                fx_host_stage = 9;
                snprintf(name, sizeof name, "  polish: after a 1e20 burst the tone is still cut: the band %.1f dB at 127", (double)c127);
                check(name, c127 < -6.0f && c127 > -10.0f);
            }
            for (t = 0; t < 8; t++) {                                  /* what it leaves alone, at the knob's top */
                static const char *const nm[8] = {"pink noise", "white noise", "pink + tone 18 dB under", "kick + hats + bass",
                                                  "a 1 kHz sine", "pink rolled off over 6 kHz", "sub bass + a faint tone",
                                                  "a tone over pink, -50 dBFS"};
                int a;
                if (t == 0)
                    pink_fill(tl, tr, NP, -99.0f, 0.25f);
                else if (t == 1) {
                    rng = 99;
                    for (a = 0; a < NP; a++)
                        tl[a] = tr[a] = 0.25f * noise();
                } else if (t == 2)
                    pink_fill(tl, tr, NP, -18.0f, 0.25f);
                else if (t == 3) {
                    sig_fill(SG_DRUMS, tl, tr, NS);
                    for (a = 0; a < NP; a++) {
                        tl[a] = tl[a % NS] * 0.3f;
                        tr[a] = tr[a % NS] * 0.3f;
                    }
                } else if (t == 4)
                    for (a = 0; a < NP; a++)
                        tl[a] = tr[a] = 0.4f * fm_sin_turns((float)a * (1000.0f / SR));
                else if (t == 6)                                       /* a 20 Hz sine and a 3.5 kHz tone 30 dB under it: a peak
                                                                        * in the spectrum, but a thousandth of the mix */
                    for (a = 0; a < NP; a++)
                        tl[a] = tr[a] = 0.4f * fm_sin_turns((float)a * (20.0f / SR)) + 0.0126f * fm_sin_turns((float)a * (3500.0f / SR));
                else if (t == 7)                                       /* the 6 dB tone over pink, far under the floor */
                    pink_fill(tl, tr, NP, 6.0f, 0.003f);
                else {                                                 /* four one-pole low-passes at 6 kHz */
                    float lp[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                    pink_fill(tl, tr, NP, -99.0f, 0.6f);
                    for (a = 0; a < NP; a++) {
                        float v = tl[a];
                        for (k = 0; k < 4; k++) {
                            lp[k] += (v - lp[k]) * 0.575f;
                            v = lp[k];
                        }
                        tl[a] = tr[a] = v;
                    }
                }
                c127 = polish_cut(tl, tr, 127, BLK, ol3, or3);
                snprintf(name, sizeof name, "  polish at 127 leaves %-24s alone: its band %+.2f dB", nm[t], (double)c127);
                check(name, c127 > -0.5f && c127 < 0.05f);
            }
            for (i = 0; i < NP; i++)
                tl[i] = tr[i] = 0.0f;
            c127 = polish_cut(tl, tr, 127, BLK, ol3, or3);
            for (i = 0; i < NP; i++)
                flat &= ol3[i] == 0.0f && or3[i] == 0.0f;
            check("  polish on silence: silence", flat);
        }
        MS_INIT();
        {   /* CLIP: a soft clip before the limiter. At 127 a 4x signal still never passes 1.0; a -12 dBFS sine
             * (0.25 peak, this build's bus at unity: MST_HEADROOM=1.0f) comes out louder by more than 6 dB */
            float pk = 0.0f, e0 = 0.0f, e1 = 0.0f;
            int pass;
            master_set(ms, MS_CLIP, 127);
            master_set(ms, MS_LEVEL, 127);
            for (b = 0; b < 400; b++) {
                for (i = 0; i < BLK; i++) {
                    pl[i] = pr[i] = 2.0f * noise();
                    mll[i] = mlr[i] = 2.0f * ((b & 8) ? 1.0f : -1.0f);
                }
                master_process(ms, pl, pr, mll, mlr, ol2, or2, BLK);
                for (i = 0; i < BLK; i++) {
                    ok &= ol2[i] == ol2[i];
                    pk = fm_maxf(pk, fm_maxf(fm_fabsf(ol2[i]), fm_fabsf(or2[i])));
                }
            }
            snprintf(name, sizeof name, "clip 127 on a 4x signal: peak %.3f, no NaN", (double)pk);
            check(name, ok && pk <= 1.0f);
            for (pass = 0; pass < 2; pass++) {
                float ph = 0.0f, *e = pass ? &e1 : &e0;
                MS_INIT();
                master_set(ms, MS_CLIP, pass ? 127 : 0);
                for (b = 0; b < 200; b++) {
                    for (i = 0; i < BLK; i++) {
                        ph += 220.0f / SR;
                        if (ph >= 1.0f) ph -= 1.0f;
                        pl[i] = pr[i] = 0.0f;
                        mll[i] = mlr[i] = 0.25f * fm_sin_turns(ph);    /* 0.25 peak on the bus */
                    }
                    master_process(ms, pl, pr, mll, mlr, ol2, or2, BLK);
                    if (b >= 100)
                        for (i = 0; i < BLK; i++)
                            *e += ol2[i] * ol2[i];
                }
            }
            snprintf(name, sizeof name, "clip 127 on a -12 dB sine: %+.1f dB", (double)(10.0f * 0.30103f * fm_log2f(e1 / e0)));
            check(name, e1 > e0 * 4.0f);
        }
        MS_INIT();
        {   /* the compressor at 100: a loud sine is pulled down, the meter shows it */
            float g0 = 0.0f, g1 = 0.0f;
            master_set(ms, MS_COMP, 100);
            for (b = 0; b < 400; b++) {
                for (i = 0; i < BLK; i++) {
                    pl[i] = pr[i] = 0.0f;
                    mll[i] = mlr[i] = 0.5f * fm_sin_turns((float)(b * BLK + i) * (200.0f / SR));
                }
                master_process(ms, pl, pr, mll, mlr, ol2, or2, BLK);
                if (b >= 300)
                    for (i = 0; i < BLK; i++)
                        g1 += ol2[i] * ol2[i];
            }
            snprintf(name, sizeof name, "compressor 100 on a -6 dB sine: %.1f dB of reduction shown", (double)master_gr_db(ms));
            check(name, master_gr_db(ms) > 3.0f);
            master_set(ms, MS_COMP, 0);
            for (b = 0; b < 400; b++) {
                for (i = 0; i < BLK; i++) {
                    pl[i] = pr[i] = 0.0f;
                    mll[i] = mlr[i] = 0.05f * fm_sin_turns((float)(b * BLK + i) * (200.0f / SR));
                }
                master_process(ms, pl, pr, mll, mlr, ol2, or2, BLK);
                if (b >= 300)
                    for (i = 0; i < BLK; i++)
                        g0 += ol2[i] * ol2[i];
            }
            master_set(ms, MS_COMP, 100);
            g1 = 0.0f;
            for (b = 0; b < 400; b++) {
                for (i = 0; i < BLK; i++) {
                    pl[i] = pr[i] = 0.0f;
                    mll[i] = mlr[i] = 0.05f * fm_sin_turns((float)(b * BLK + i) * (200.0f / SR));
                }
                master_process(ms, pl, pr, mll, mlr, ol2, or2, BLK);
                if (b >= 300)
                    for (i = 0; i < BLK; i++)
                        g1 += ol2[i] * ol2[i];
            }
            check("compressor 100 lifts a quiet signal (makeup)", g1 > g0 * 2.0f);
        }
        {   /* group levels: perc at 0 mutes the percussion group */
            float e = 0.0f;
            MS_INIT();
            master_set(ms, MS_PERC, 0);
            for (b = 0; b < 200; b++) {
                for (i = 0; i < BLK; i++) {
                    pl[i] = pr[i] = 0.3f * noise();
                    mll[i] = mlr[i] = 0.0f;
                }
                master_process(ms, pl, pr, mll, mlr, ol2, or2, BLK);
                if (b >= 150)                                      /* the level glides ~10 ms, then lands */
                    for (i = 0; i < BLK; i++)
                        e += ol2[i] * ol2[i];
            }
            check("perc level 0 silences the percussion group (after its glide)", e == 0.0f);
        }
        {   /* PUMP (X0X's): a kick ducks the mix by the depth and swells back over the release */
            static float g[700], g2[700];
            static float ref_l[200 * BLK], ref_r[200 * BLK];
            int same = 1;
            float d, d2, at;
            /* depth 0 (a new project's): a hit changes nothing, sample for sample, at the compressor's 30 too */
            for (int c = 0; c < 2; c++) {
                MS_INIT();
                master_set(ms, MS_COMP, 30);
                rng = 777;
                for (b = 0; b < 200; b++) {
                    if (c && b % 20 == 3)
                        for (int s2 = 0; s2 < NPB; s2++)
                            master_key(ms, s2, 127, s2 == PB_KICK);
                    for (i = 0; i < BLK; i++) {
                        pl[i] = 0.3f * noise(); pr[i] = 0.3f * noise(); mll[i] = 0.3f * noise(); mlr[i] = 0.3f * noise();
                    }
                    master_process(ms, pl, pr, mll, mlr, ol2, or2, BLK);
                    for (i = 0; i < BLK; i++) {
                        if (!c) {
                            ref_l[b * BLK + i] = ol2[i];
                            ref_r[b * BLK + i] = or2[i];
                        } else
                            same &= ol2[i] == ref_l[b * BLK + i] && or2[i] == ref_r[b * BLK + i];
                    }
                }
            }
            check("pump 0: hits change nothing (bit-identical, compressor at 30)", same);
            /* 24 dB (127), accent off, by the kick, the compressor off: down 24 dB within ~30 ms, back with the
             * release (107 ms: a third of the dip left after one time constant), whole after ~0.7 s */
            MS_INIT();
            master_set(ms, MS_PUMP, 127);
            master_set(ms, MS_PUMP_ACC, 0);
            pump_trace(g, 700, 20, -1, PB_KICK, 64);
            d = trace_min(g, 20, 60);
            for (b = 20; b < 700 && g[b] > -21.6f; b++)    /* (block 0 is the limiter's lookahead: silence) */
                ;
            at = (float)(b - 20) * (float)BLK * 1000.0f / SR;
            snprintf(name, sizeof name, "pump 24 dB: a kick ducks %.1f dB, 90 %% of it in %.0f ms", (double)-d, (double)at);
            check(name, d < -23.0f && d > -24.5f && at < 45.0f && trace_min(g, 2, 20) > -0.01f);
            for (b = 20; b < 700 && g[b] > d + 0.01f; b++)
                ;
            {
                int tb = b + (int)(master_pump_ms(MS_PUMP_REL_DEF) * 0.001f * SR / BLK + 0.5f);
                snprintf(name, sizeof name, "  release 107 ms: %.1f dB of the dip left one time constant on", (double)-g[tb]);
                check(name, g[tb] < -6.5f && g[tb] > -11.0f);
                snprintf(name, sizeof name, "  swelled back: %.2f dB after 0.8 s", (double)-g[20 + (int)(0.8f * SR / BLK)]);
                check(name, g[20 + (int)(0.8f * SR / BLK)] > -0.1f);
            }
            /* a longer release swells back slower */
            MS_INIT();
            master_set(ms, MS_PUMP, 127);
            master_set(ms, MS_PUMP_ACC, 0);
            master_set(ms, MS_PUMP_REL, 100);
            pump_trace(g2, 700, 20, -1, PB_KICK, 64);
            snprintf(name, sizeof name, "  release %.0f ms: %.1f dB left at 300 ms (107 ms: %.1f)", (double)master_pump_ms(100),
                     (double)-g2[20 + (int)(0.3f * SR / BLK)], (double)-g[20 + (int)(0.3f * SR / BLK)]);
            check(name, g2[20 + (int)(0.3f * SR / BLK)] < g[20 + (int)(0.3f * SR / BLK)] - 3.0f);
            /* accent on: a soft hit pumps less than a full one (0.5 .. 1 of the depth) */
            MS_INIT();
            master_set(ms, MS_PUMP, 127);
            pump_trace(g, 100, 10, -1, PB_KICK, 127);
            MS_INIT();
            master_set(ms, MS_PUMP, 127);
            pump_trace(g2, 100, 10, -1, PB_KICK, 40);
            d = trace_min(g, 10, 60);
            d2 = trace_min(g2, 10, 60);
            snprintf(name, sizeof name, "  accent: velocity 127 ducks %.1f dB, 40 ducks %.1f dB", (double)-d, (double)-d2);
            check(name, d < -23.0f && d2 > -17.5f && d2 < -15.0f);
            /* 12 dB (64) by track 3: the kick and track 2 leave it, track 3 ducks it 12 dB, the metronome not */
            MS_INIT();
            master_set(ms, MS_PUMP, 64);
            master_set(ms, MS_PUMP_BY, PB_T1 + 2);
            pump_trace(g, 60, 10, 30, PB_KICK, 127);
            d = trace_min(g, 2, 60);
            pump_trace(g, 60, 10, 30, PB_T1 + 1, 127);
            d = fm_minf(d, trace_min(g, 2, 60));
            pump_trace(g, 60, 10, 30, PB_METRO, 127);
            d = fm_minf(d, trace_min(g, 2, 60));
            pump_trace(g2, 60, 10, -1, PB_T1 + 2, 127);
            d2 = trace_min(g2, 10, 60);
            snprintf(name, sizeof name, "  pump by T3: others %.2f dB, T3 %.1f dB (12.1)", (double)d, (double)d2);
            check(name, d > -0.01f && d2 < -11.5f && d2 > -12.5f);
            check("  the duck shown (master_pump_db)", master_pump_db(ms) > 1.0f);
            {   /* a kit's hit keys it: the drums (the kick itself) not ducked, the melodic group ducked; a melodic
                 * track's note: the drums ducked too */
                static float zz[BLK], dd[BLK], o1[BLK], o2[BLK];
                float lo_k = 1e9f, lo_m = 1e9f;
                for (int pass = 0; pass < 2; pass++) {
                    MS_INIT();
                    master_set(ms, MS_PUMP, 127);
                    master_set(ms, MS_PUMP_ACC, 0);
                    if (pass)
                        master_set(ms, MS_PUMP_BY, PB_T1 + 1);
                    for (b = 0; b < 60; b++) {
                        if (b == 20)
                            master_key(ms, pass ? PB_T1 + 1 : PB_KICK, 127, !pass);
                        for (i = 0; i < BLK; i++)
                            zz[i] = 0.0f, dd[i] = 0.1f;
                        master_process(ms, dd, dd, zz, zz, o1, o2, BLK);
                        for (i = 0; i < BLK; i++)
                            if (b > 20)
                                *(pass ? &lo_m : &lo_k) = fm_minf(pass ? lo_m : lo_k, o1[i]);
                    }
                }
                snprintf(name, sizeof name, "  a kit's hit leaves the drums whole (%.2f), a melodic note ducks them (%.3f)",
                         (double)lo_k, (double)lo_m);
                check(name, lo_k > 0.099f && lo_m < 0.02f);
            }
            /* with the compressor: the pump adds to its reduction */
            MS_INIT();
            master_set(ms, MS_COMP, 60);
            pump_trace(g, 60, -1, -1, PB_KICK, 127);
            master_set(ms, MS_PUMP, 127);
            pump_trace(g2, 60, 10, -1, PB_KICK, 127);
            snprintf(name, sizeof name, "  under the compressor: %.1f dB, with a kick %.1f dB", (double)g[59],
                     (double)trace_min(g2, 10, 60));
            check(name, trace_min(g2, 10, 60) < g[59] - 18.0f);
        }
    }

    printf("-- the master filter (drums, melodic, mix)\n");
    {
        static float pl[BLK], pr[BLK], mll[BLK], mlr[BLK], ol2[BLK], or2[BLK], hl[BLK * 4], hr[BLK * 4];
        int k;
        for (k = 0; k < NMF; k++) {              /* the drums' (MF_DRUMS), the melodic group's, the mix's */
            const int fk = MF_K[k], rk = MS_FRES;
            const char *wh = k == MF_DRUMS ? "drums" : k == MF_MEL ? "melodic" : "mix";
            /* the centre and its dead zone (62..66), any resonance: bit-transparent; on and back: transparent again
             * once it has faded out */
            {
                static const int V[4] = {64, 62, 66, 64};
                int ok = 1, n = 0, j;
                MS_INIT();
                master_set(ms, rk, 127);
                for (b = 0; b < 400; b++) {
                    j = b < 100 ? b / 25 : b < 200 ? -1 : 3;
                    master_set(ms, fk, j < 0 ? 20 : V[j]);     /* (blocks 100..199: a low-pass, then 64) */
                    for (i = 0; i < BLK; i++) {
                        pl[i] = 0.2f * noise(); pr[i] = 0.2f * noise(); mll[i] = 0.2f * noise(); mlr[i] = 0.2f * noise();
                        hl[(n + i) % (BLK * 4)] = pl[i] + mll[i];
                        hr[(n + i) % (BLK * 4)] = pr[i] + mlr[i];
                    }
                    mst_run(pl, pr, mll, mlr, 0, 0, ol2, or2, BLK);
                    for (i = 0; i < BLK; i++) {
                        int t0 = n + i - 64;
                        if (t0 >= 0 && (b < 100 || b >= 260))      /* (60 blocks, 87 ms, to fade out) */
                            ok &= ol2[i] == hl[t0 % (BLK * 4)] && or2[i] == hr[t0 % (BLK * 4)];
                    }
                    n += BLK;
                }
                snprintf(name, sizeof name, "%s filter at 62..66 (res 127): bit-transparent; again once turned back", wh);
                check(name, ok);
            }
            /* a quarter of the way left: a low-pass; a tone an octave above its cutoff ~12 dB down from one three
             * octaves below. A quarter right: a high-pass, an octave below its cutoff likewise */
            {
                float hz = master_filter_hz(48), pass = mf_tone(k, 48, 0, hz * 0.125f, 0.1f, 0), at = mf_tone(k, 48, 0, hz * 2.0f, 0.1f, 0);
                snprintf(name, sizeof name, "%s low-pass at 48 (%.0f Hz): an octave above %.1f dB", wh, (double)hz,
                         (double)(at - pass));
                check(name, at - pass < -10.0f && at - pass > -18.0f);
                hz = -master_filter_hz(80);
                pass = mf_tone(k, 80, 0, hz * 8.0f, 0.1f, 0);
                at = mf_tone(k, 80, 0, hz * 0.5f, 0.1f, 0);
                snprintf(name, sizeof name, "%s high-pass at 80 (%.0f Hz): an octave below %.1f dB", wh, (double)hz,
                         (double)(at - pass));
                check(name, at - pass < -10.0f && at - pass > -18.0f);
                if (k == MF_DRUMS) {             /* their sends through it as their pair (the low-pass at 48) */
                    float h2 = master_filter_hz(48), sp = mf_tone(k, 48, 0, h2 * 0.125f, 0.1f, 1),
                          sa = mf_tone(k, 48, 0, h2 * 2.0f, 0.1f, 1);
                    snprintf(name, sizeof name, "  the drums' sends too: an octave above %.1f dB", (double)(sa - sp));
                    check(name, sa - sp < -10.0f && sa - sp > -18.0f);
                }
                /* the resonance made up for: at the cutoff a peak, the pass band a little lower, never a jump */
                {
                    float p0 = mf_tone(k, 48, 127, master_filter_hz(48) * 0.125f, 0.1f, 0);
                    float pk = mf_tone(k, 48, 127, master_filter_hz(48), 0.1f, 0);
                    snprintf(name, sizeof name, "  res 127: pass band %+.1f dB, the cutoff %+.1f dB", (double)(p0 - pass),
                             (double)(pk - pass));
                    check(name, p0 - pass > -12.0f && p0 - pass < 0.5f && pk - pass < 9.0f && pk - pass > 3.0f);
                }
            }
            /* full resonance on full-scale noise, the knob at its ends and swept across: never past the limiter's
             * ceiling, no NaN */
            {
                float pk = 0.0f;
                int ok = 1;
                MS_INIT();
                master_set(ms, rk, 127);
                master_set(ms, MS_LEVEL, 127);
                for (b = 0; b < 1400; b++) {
                    int v = b < 200 ? 0 : b < 400 ? 127 : (b * 7) % 255;
                    master_set(ms, fk, v > 127 ? 255 - v : v);
                    for (i = 0; i < BLK; i++) {
                        pl[i] = pr[i] = noise();
                        mll[i] = noise();
                        mlr[i] = noise();
                    }
                    mst_run(pl, pr, mll, mlr, 0, 0, ol2, or2, BLK);
                    for (i = 0; i < BLK; i++) {
                        ok &= ol2[i] == ol2[i] && or2[i] == or2[i];
                        pk = fm_maxf(pk, fm_maxf(fm_fabsf(ol2[i]), fm_fabsf(or2[i])));
                    }
                }
                snprintf(name, sizeof name, "  res 127 on full-scale noise, swept: peak %.3f, no NaN", (double)pk);
                check(name, ok && pk <= 1.0f);
            }
        }
    }

    printf("-- the reverb's SPU modes\n");
    {
        int ok = 1;
        for (t = FXT_REVERB + RV_ROOM; t < NFXPICK; t++) {   /* each decays (the chaos echo: at decay 0) */
            uint8_t kn[4] = {RV_SPU_DEFAULT[0], RV_SPU_DEFAULT[1], RV_SPU_DEFAULT[2], RV_SPU_DEFAULT[3]};
            int chaos = t == FXT_REVERB + RV_CHAOS_ECHO;
            float pk = 0.0f;
            if (chaos)
                kn[1] = 0;
            run_fx(t, kn, &r, 0);
            for (b = 0; b < 20 * SR / BLK; b++) {             /* 20 s of silence: it empties */
                memset(in, 0, sizeof in);
                memset(ol, 0, sizeof ol);
                memset(orr, 0, sizeof orr);
                fx_process(fx, in, ol, orr, BLK);
            }
            for (i = 0; i < BLK; i++)
                pk = fm_maxf(pk, fm_fabsf(ol[i]) + fm_fabsf(orr[i]));
            snprintf(name, sizeof name, "  %-10s after the burst %6.1f dB, a second on %6.1f dB, 20 s on %s", fx_pick_name(t),
                     (double)db(r.rms_after), (double)db(r.rms_end), pk < 1e-5f ? "silent" : "NOT silent");
            check(name, !r.nan && r.peak < 4.0f && r.rms_after > 0.001f && r.rms_end < r.rms_after * (chaos ? 0.5f : 0.9f) &&
                        pk < 1e-5f);
        }
        {   /* the chaos echo at its own decay: almost endless, still bounded */
            static const uint8_t kn[4] = {127, 127, 64, 0};
            float pk = 0.0f;
            fxo_init(fx);
            fxo_set(FXT_REVERB + RV_CHAOS_ECHO, kn);
            for (b = 0; b < 30 * SR / BLK; b++) {
                for (i = 0; i < BLK; i++)
                    in[i] = b * BLK + i < SR ? 0.5f * noise() : 0.0f;
                memset(ol, 0, sizeof ol);
                memset(orr, 0, sizeof orr);
                fx_process(fx, in, ol, orr, BLK);
                for (i = 0; i < BLK; i++) {
                    ok &= ol[i] == ol[i] && orr[i] == orr[i];
                    pk = fm_maxf(pk, fm_maxf(fm_fabsf(ol[i]), fm_fabsf(orr[i])));
                }
            }
            snprintf(name, sizeof name, "  chaos echo at decay 127, 30 s: peak %.2f, no NaN", (double)pk);
            check(name, ok && pk < 4.0f);
        }
        {   /* size: the hall's tail later at x4 (the console's) than at x1 (psxverb's) */
            static const uint8_t k0[4] = {0, 64, 64, 0}, k1[4] = {127, 64, 64, 0};
            float c0 = centre_time(FXT_REVERB + RV_HALL, k0), c1 = centre_time(FXT_REVERB + RV_HALL, k1);
            snprintf(name, sizeof name, "  hall size 0 -> 127: the energy's centre %.3f s -> %.3f s", (double)c0, (double)c1);
            check(name, c1 > c0 * 2.0f);
        }
        {   /* damp darkens the tail */
            static const uint8_t k0[4] = {127, 64, 64, 0}, k1[4] = {127, 64, 64, 127};
            float br[2];
            impulse(FXT_REVERB + RV_STUDIO_L, k0, imp_l, imp_r, SR);
            br[0] = bright(imp_l, 4410, SR);
            impulse(FXT_REVERB + RV_STUDIO_L, k1, imp_l, imp_r, SR);
            br[1] = bright(imp_l, 4410, SR);
            snprintf(name, sizeof name, "  studio L damp 0 -> 127: the tail darker (%.4f -> %.4f)", (double)br[0], (double)br[1]);
            check(name, br[1] < br[0] * 0.7f);
        }
        {   /* another mode mid-tail: the area emptied, the new one starts quiet */
            static const uint8_t kn[4] = {127, 64, 64, 0};
            float pk = 0.0f;
            run_fx(FXT_REVERB + RV_HALL, kn, &r, 0);
            fxo_set(FXT_REVERB + RV_ROOM, kn);
            for (b = 0; b < 100; b++) {
                memset(in, 0, sizeof in);
                memset(ol, 0, sizeof ol);
                memset(orr, 0, sizeof orr);
                fx_process(fx, in, ol, orr, BLK);
                for (i = 0; i < BLK; i++)
                    pk = fm_maxf(pk, fm_fabsf(ol[i]));
            }
            snprintf(name, sizeof name, "  hall -> room mid-tail: the room starts quiet (peak %.6f)", (double)pk);
            check(name, pk < 1e-4f);
        }
    }

    printf("-- cost, instructions a sample\n");
    {
        static float in2[256], a[256], c[256], p1[256], p2[256], m1[256], m2[256];
        uint64_t i0, di;
        for (t = 0; t < NFXPICK; t++) {
            static const uint8_t mid[4] = {64, 64, 64, 64};
            fxo_init(fx);
            fxo_set(t, t > FXT_REVERB ? RV_SPU_DEFAULT : mid);
            for (b = 0; b < 40; b++)                          /* (an SPU mode clears its area first) */
                fx_process(fx, in2, a, c, 256);
            for (b = 0; b < 20; b++) {
                for (i = 0; i < 256; i++)
                    in2[i] = 0.3f * noise();
                fx_process(fx, in2, a, c, 256);
            }
            i0 = instr_now();
            for (b = 0; b < 20; b++)
                fx_process(fx, in2, a, c, 256);
            di = instr_now() - i0;
            printf("  %-11s %5.0f\n", fx_pick_name(t), (double)di / (20.0 * 256.0));
        }
        MS_INIT();
        for (i = 0; i < 256; i++) {
            p1[i] = p2[i] = 0.3f * noise();
            m1[i] = m2[i] = 0.3f * noise();
        }
        for (b = 0; b < 10; b++)
            master_process(ms, p1, p2, m1, m2, a, c, 256);
        i0 = instr_now();
        for (b = 0; b < 20; b++)
            master_process(ms, p1, p2, m1, m2, a, c, 256);
        di = instr_now() - i0;
        printf("  master off  %5.0f  (levels and the limiter)\n", (double)di / (20.0 * 256.0));
        master_set(ms, MS_EQ_LO, 80);
        master_set(ms, MS_COMP, 80);
        for (b = 0; b < 10; b++)
            master_process(ms, p1, p2, m1, m2, a, c, 256);
        i0 = instr_now();
        for (b = 0; b < 20; b++)
            master_process(ms, p1, p2, m1, m2, a, c, 256);
        di = instr_now() - i0;
        printf("  master all  %5.0f  (EQ, compressor, limiter)\n", (double)di / (20.0 * 256.0));
        master_set(ms, MS_POLISH, POLISH_DEF);
        for (b = 0; b < 10; b++)
            master_process(ms, p1, p2, m1, m2, a, c, 256);
        i0 = instr_now();
        for (b = 0; b < 20; b++)
            master_process(ms, p1, p2, m1, m2, a, c, 256);
        di = instr_now() - i0;
        printf("  master +pol %5.0f  (all, and polish on)\n", (double)di / (20.0 * 256.0));
        master_set(ms, MS_POLISH, 0);
        master_set(ms, MS_PUMP, 64);
        for (b = 0; b < 10; b++)
            master_process(ms, p1, p2, m1, m2, a, c, 256);
        i0 = instr_now();
        for (b = 0; b < 20; b++) {
            if (!(b & 3))
                master_key(ms, PB_KICK, 127, 1);
            master_process(ms, p1, p2, m1, m2, a, c, 256);
        }
        di = instr_now() - i0;
        printf("  master pump %5.0f  (all, and the pump pumping)\n", (double)di / (20.0 * 256.0));
        MS_INIT();
        master_set(ms, MS_COMP, 80);
        master_set(ms, MS_DFILT, 40);
        master_set(ms, MS_MELF, 30);
        master_set(ms, MS_MFILT, 90);
        master_set(ms, MS_FRES, 60);
        for (b = 0; b < 10; b++)
            mst_run(p1, p2, m1, m2, 0, 0, a, c, 256);
        i0 = instr_now();
        for (b = 0; b < 20; b++)
            mst_run(p1, p2, m1, m2, 0, 0, a, c, 256);
        di = instr_now() - i0;
        printf("  master filt %5.0f  (comp, the three filters)\n", (double)di / (20.0 * 256.0));
        for (b = 0; b < 20; b++) {
            master_set(ms, MS_MFILT, 90 + (b & 1));
            mst_run(p1, p2, m1, m2, 0, 0, a, c, 256);
        }
        i0 = instr_now();
        for (b = 0; b < 20; b++) {
            master_set(ms, MS_MFILT, 90 + (b & 1) * 20);
            master_set(ms, MS_DFILT, 40 - (b & 1) * 20);
            master_set(ms, MS_MELF, 30 + (b & 1) * 10);
            mst_run(p1, p2, m1, m2, 0, 0, a, c, 256);
        }
        di = instr_now() - i0;
        printf("  master move %5.0f  (the same, the filters gliding)\n", (double)di / (20.0 * 256.0));
        MS_INIT();
        master_set(ms, MS_EQ_LO, 80);
        master_set(ms, MS_COMP, 80);
        master_set(ms, MS_POLISH, POLISH_DEF);
        for (i = 0; i < 256; i++) {           /* (a bus well under the limiter's reach: its detector never runs) */
            p1[i] = p2[i] = 0.05f * noise();
            m1[i] = m2[i] = 0.05f * noise();
        }
        for (b = 0; b < 10; b++)
            master_process(ms, p1, p2, m1, m2, a, c, 256);
        i0 = instr_now();
        for (b = 0; b < 20; b++)
            master_process(ms, p1, p2, m1, m2, a, c, 256);
        di = instr_now() - i0;
        printf("  master rest %5.0f  (all and polish, a quiet bus: the limiter at rest)\n", (double)di / (20.0 * 256.0));
    }
    {   /* the engine runs the chorus, the delay and the plate a block behind (fx_process_lag): their output must be
         * where it was, but for the lines' rounding (a noise burst, then its tail; the send a block late) */
        static float xa[SR * 3], ya_l[SR * 3], ya_r[SR * 3], yb_l[SR * 3], yb_r[SR * 3];
        static const int picks[3] = {FXT_CHORUS, FXT_DELAY, FXT_REVERB};
        static const uint8_t kn[3][4] = {{50, 86, 90, 127}, {40, 64, 86, 100}, {100, 40, 44, 72}};   /* (the
                                                   * delay's repeats 86: 0.82, the 110 of before format 27) */
        const int L = 256, n = SR * 3;
        printf("-- a block behind (fx_process_lag, 256 samples): the same output, but for the lines' rounding\n");
        for (i = 0; i < n; i++)               /* (never silent: a sleeping line would skip a block in one run only) */
            xa[i] = (i < SR / 3 ? 0.4f : 0.001f) * noise();
        for (t = 0; t < 3; t++) {
            float pk = 0.0f, err = 0.0f;
            for (b = 0; b < 2; b++) {
                float *yl = b ? yb_l : ya_l, *yr = b ? yb_r : ya_r;
                fxo_init(fx);
                fxo_set(picks[t], kn[t]);
                fx_tempo(fx, 120.0f);
                for (i = 0; i < n; i++)
                    yl[i] = yr[i] = 0.0f;
                for (i = 0; i + L <= n; i += L) {
                    static float blk[256];
                    int j;
                    for (j = 0; j < L; j++)
                        blk[j] = b ? (i + j >= L ? xa[i + j - L] : 1e-30f) : xa[i + j];   /* (not 0: awake) */
                    fx_process_lag(fx, blk, yl + i, yr + i, (uint32_t)L, b ? L : 0);
                }
            }
            for (i = 0; i < n; i++) {
                pk = fm_maxf(pk, fm_maxf(fm_fabsf(ya_l[i]), fm_fabsf(ya_r[i])));
                err = fm_maxf(err, fm_maxf(fm_fabsf(ya_l[i] - yb_l[i]), fm_fabsf(ya_r[i] - yb_r[i])));
            }
            snprintf(name, sizeof name, "  %-8s peak %6.1f dB, the largest difference %6.1f dB under it", FXT_NAME[picks[t]],
                     (double)db(pk), (double)(db(pk) - db(err)));
            check(name, pk > 0.01f && db(pk) - db(err) > (picks[t] == FXT_REVERB ? 45.0f : 60.0f));   /* (the plate's
                                                   * 12-bit combs: its own rounding, recirculated, is of that size) */
        }
    }
    printf("-- the delay's REPEATS held, WOBBLE, SMEAR (format 27)\n");
    {   /* a pluck (20 ms of noise) into a 1/8 delay at 120 (0.25 s), tone 100: render 16 bars (32 s). env[r]: each
         * repeat's peak (r 1..127, the 0.25 s after it) */
        static float l[SR * 32], r_[SR * 32];
        static float env[4][128];
        static const uint8_t wob[4] = {0, 0, 127, 0}, smr[4] = {0, 0, 0, 127}, rep[4] = {56, 127, 127, 127};
        const int slot = SR / 4, n = SR * 32;
        for (int q = 0; q < 4; q++) {
            uint8_t kn[4] = {83, 64, 0, 100};          /* (83: 1/8) */
            kn[2] = rep[q];
            fxo_init(fx);
            fxo_mod(wob[q], smr[q]);
            fxo_set(FXT_DELAY, kn);
            fx_tempo(fx, 120.0f);
            for (i = 0; i < n; i += BLK) {
                for (int j = 0; j < BLK; j++)
                    in[j] = i + j < SR / 50 ? 0.5f * noise() : 0.0f;
                memset(ol, 0, sizeof ol);
                memset(orr, 0, sizeof orr);
                fx_process(fx, in, ol, orr, BLK);
                for (int j = 0; j < BLK; j++)
                    l[i + j] = ol[j], r_[i + j] = orr[j];
            }
            for (int k = 0; k < 128; k++) {
                float pk = 0.0f;
                for (i = k * slot; i < (k + 1) * slot && i < n; i++)
                    pk = fm_maxf(pk, fm_maxf(fm_fabsf(l[i]), fm_fabsf(r_[i])));
                env[q][k] = pk;
            }
        }
        snprintf(name, sizeof name, "repeats 56: repeat 8 %.1f dB under the first (7.95 to -60 dB: ~-50)",
                 (double)(db(env[0][1]) - db(env[0][8])));
        check(name, db(env[0][1]) - db(env[0][8]) > 35.0f && db(env[0][1]) - db(env[0][8]) < 65.0f);
        {
            float top = 0.0f;
            for (int k = 2; k < 128; k++)
                top = fm_maxf(top, env[1][k]);
            snprintf(name, sizeof name, "repeats 127 (held): after 16 bars %.1f dB under the first, never above it (%.1f)",
                     (double)(db(env[1][1]) - db(env[1][127])), (double)(db(top) - db(env[1][1])));
            check(name, db(env[1][1]) - db(env[1][127]) < 40.0f && db(top) <= db(env[1][1]) + 1.0f);
        }
        for (int q = 2; q < 4; q++) {
            float dn, top = 0.0f;
            for (int k = 2; k < 128; k++)
                top = fm_maxf(top, env[q][k]);
            dn = db(env[q][64]);
            snprintf(name, sizeof name, "%s 127, held: after 8 bars %.1f dB under the first, never above it (%.1f)",
                     q == 2 ? "wobble" : "smear", (double)(db(env[q][1]) - dn), (double)(db(top) - db(env[q][1])));
            check(name, db(env[q][1]) - dn < 40.0f && db(top) <= db(env[q][1]) + 1.0f);
        }
    }
    {   /* the first repeat: with wobble or smear off it is the plain delay's; smear on keeps it on the beat (its
         * allpasses' delay taken off the time: the first repeat's peak within 2 ms of the plain one's) */
        static float a[SR + BLK], c[SR + BLK];
        int at[2] = {0, 0};
        for (int q = 0; q < 2; q++) {
            uint8_t kn[4] = {70, 64, 100, 100};
            float *y = q ? c : a, pk = 0.0f;
            fxo_init(fx);
            fxo_mod(0, q ? 127 : 0);
            fxo_set(FXT_DELAY, kn);
            fx_tempo(fx, 120.0f);
            for (i = 0; i < SR; i += BLK) {
                for (int j = 0; j < BLK; j++)
                    in[j] = i + j == 0 ? 0.8f : 0.0f;
                memset(ol, 0, sizeof ol);
                memset(orr, 0, sizeof orr);
                fx_process(fx, in, ol, orr, BLK);
                for (int j = 0; j < BLK; j++)
                    y[i + j] = ol[j] + orr[j];
            }
            for (i = SR / 8; i < SR * 3 / 8; i++)
                if (fm_fabsf(y[i]) > pk)
                    pk = fm_fabsf(y[i]), at[q] = i;
        }
        snprintf(name, sizeof name, "smear: the first repeat at %.1f ms (plain %.1f)", (double)at[1] * 1000.0 / SR,
                 (double)at[0] * 1000.0 / SR);
        check(name, (at[1] > at[0] ? at[1] - at[0] : at[0] - at[1]) < SR / 500);
    }
    printf("-- shimmer: lush with its output an octave up fed back\n");
    {   /* a 220 Hz tone for half a second into lush and into shimmer (the same knobs, its own at the top): the tail's
         * energy at 440 Hz (the octave) over its 220 Hz grows with shimmer; finite, bounded, it ends */
        static float l[4 * SR], rr[4 * SR];
        static const int modes[2] = {RV_LUSH, RV_SHIMMER};
        (void)rr;
        double oct[2];
        float pk[2] = {0.0f, 0.0f}, end = 0.0f;
        for (int q = 0; q < 2; q++) {
            uint8_t kn[4] = {64, 100, 72, 127};
            int n = 0;
            fxo_init(fx);
            fxo_set(FXT_REVERB + modes[q], kn);
            for (b = 0; b < 30; b++) {                       /* (the line cleared first: a new mode is silent a while) */
                memset(in, 0, sizeof in);
                fx_process(fx, in, ol, orr, BLK);
            }
            for (b = 0; b < 4 * SR / BLK; b++) {
                for (i = 0; i < BLK; i++)
                    in[i] = n + i < SR / 2 ? 0.3f * fm_sinf(6.2831853f * 220.0f * (float)(n + i) / (float)SR) : 0.0f;
                memset(ol, 0, sizeof ol);
                memset(orr, 0, sizeof orr);
                fx_process(fx, in, ol, orr, BLK);
                for (i = 0; i < BLK; i++) {
                    l[n + i] = ol[i];
                    rr[n + i] = orr[i];
                    pk[q] = fm_maxf(pk[q], fm_maxf(fm_fabsf(ol[i]), fm_fabsf(orr[i])));
                }
                n += BLK;
            }
            {   /* the tail, 1 .. 2.5 s: 440 over 220 (Goertzel) */
                double e1 = 0.0, e2 = 0.0;
                for (int f = 0; f < 2; f++) {
                    double w = 6.283185307 * (f ? 440.0 : 220.0) / SR, c = 2.0 * (double)fm_cosf((float)w), s1 = 0.0, s2 = 0.0;
                    for (i = SR; i < 5 * SR / 2; i++) {
                        double s0 = (double)l[i] + c * s1 - s2;
                        s2 = s1;
                        s1 = s0;
                    }
                    *(f ? &e2 : &e1) = s1 * s1 + s2 * s2 - c * s1 * s2;
                }
                oct[q] = e2 / (e1 + 1e-12);
            }
            if (q)
                for (i = 7 * SR / 2; i < 4 * SR; i++)
                    end = fm_maxf(end, fm_fabsf(l[i]));
        }
        snprintf(name, sizeof name, "  the octave over the note in the tail: lush %.3g, shimmer %.3g; peaks %.2f, %.2f",
                 oct[0], oct[1], (double)pk[0], (double)pk[1]);
        check(name, oct[1] > oct[0] * 4.0 && pk[1] < 2.0f && end < pk[1]);
    }
    printf("-- the master's slot (Master FX: the one effects list, its memory the pool's)\n");
    {   /* an impulse on the melodic group through the master's delay (what its time needs of the pool, cleared a slice a call:
         * fx.h master_memory), and the same with no memory (dry, sample for sample as off); tape's wow a block there,
         * none on a track; mix 0 while it sounds: the delay a block more (fading to dry, its memory kept), then off, no
         * memory asked */
        static float pl[BLK], pr[BLK], ml[BLK], mr[BLK], ol2[BLK], or2[BLK], ref[SR + BLK];
        float late[2] = {0.0f, 0.0f};
        int calls = 0, dry_same = 1;
        for (int c = 0; c < 3; c++) {           /* c 0: off; 1: the delay with no memory; 2: with its memory */
            MS_INIT();
            master_tempo(ms, 120.0f);
            if (c) {
                master_set(ms, MS_CTYPE, EF_DELAY);
                master_set(ms, MS_CAMT, EFX[EF_DELAY].def[0]);
                master_set(ms, MS_CTONE, EFX[EF_DELAY].def[1]);
                master_set(ms, MS_CK3, EFX[EF_DELAY].def[2]);
                master_set(ms, MS_CMIX, 64);
            }
            if (c == 2)
                for (calls = 1; master_memory(ms, efx_pool[0], master_need(ms)); calls++)
                    ;
            for (b = 0; b * BLK < SR; b++) {
                for (i = 0; i < BLK; i++)
                    pl[i] = pr[i] = mr[i] = 0.0f, ml[i] = b == 0 && i == 0 ? 0.5f : 0.0f;
                master_process(ms, pl, pr, ml, mr, ol2, or2, BLK);
                for (i = 0; i < BLK; i++) {
                    if (!c)
                        ref[b * BLK + i] = ol2[i];
                    else if (c == 1)
                        dry_same &= ol2[i] == ref[b * BLK + i];
                    if (c && b * BLK + i > SR / 10)
                        late[c - 1] += ol2[i] * ol2[i];
                }
            }
        }
        snprintf(name, sizeof name, "delay on the master: %d blocks, cleared in %d calls; an echo %.2g, none without memory",
                 master_need(ms), calls, (double)late[1]);
        /* (a delay takes what its time needs at the tempo, 2026-11-27: its default time at 120 BPM) */
        const int dneed = efx_delay_blocks(EFX[EF_DELAY].def[0], 0, 120.0f, 0, 2);   /* (its extras left at 0 here:
                                                  * fine -25 %) */
        check(name, master_need(ms) == dneed && dneed < efx_need(EF_DELAY, 0, 0) &&
                    calls == (master_need(ms) + EFX_CLR - 1) / EFX_CLR &&
                    late[1] > 1e-4f && late[0] == 0.0f && dry_same && master_room(ms));
        master_set(ms, MS_CMIX, 0);             /* (while it sounds: the delay a block more, fading to dry, then off) */
        for (b = 0; b < 2; b++) {
            for (i = 0; i < BLK; i++)
                pl[i] = pr[i] = ml[i] = mr[i] = 0.0f;
            if (!b)
                check("  at mix 0: the delay a block more (its fade), its memory kept",
                      master_need(ms) == dneed);
            master_memory(ms, efx_pool[0], master_need(ms));
            master_process(ms, pl, pr, ml, mr, ol2, or2, BLK);
        }
        check("  at mix 0: off, no memory asked", master_need(ms) == 0);
        master_set(ms, MS_CTYPE, EF_TAPE);
        master_set(ms, MS_CMIX, 127);
        master_memory(ms, efx_pool[0], master_need(ms));
        check("  tape: its wow's line a block on the master and a send, none on a track",
              master_need(ms) == 1 && efx_need(EF_TAPE, 0, 1) == 1 && efx_need(EF_TAPE, 0, 0) == 0);
    }
    printf("-- Boutique Master Bus flavors, A/B bypass, mono-sub, idle fast-path & hot switching\n");
    {
        static float pl[BLK], pr[BLK], ml[BLK], mr[BLK], ol2[BLK], or2[BLK];
        static float clean_l[SR], clean_r[SR], ab0_l[SR], ab0_r[SR];
        const int nb = SR / BLK;
        float clean_sub_side = 0.0f, bout_sub_side = 0.0f;
        int flavors_ok = 1, active_differ = 1, idle_ok = 1, hot_ok = 1;

        for (int fl = 0; fl < NMBUS; fl++) {
            float pk = 0.0f, rms_acc = 0.0f, dc_l = 0.0f, dc_r = 0.0f, diff_clean = 0.0f;
            float lp_side = 0.0f, sub_side_e = 0.0f;
            int nans = 0;
            MS_INIT();
            master_set_bus(ms, fl, 1);
            for (b = 0; b < nb; b++) {
                for (i = 0; i < BLK; i++) {
                    int n = b * BLK + i;
                    float tsec = (float)n / (float)SR;
                    /* 60 Hz anti-phase sub (pure side energy at 60 Hz) + 310 Hz mono mid + 10 kHz stereo sparkle */
                    float sub = 0.24f * fm_sin_turns(60.0f * tsec);
                    float mid = 0.22f * fm_sin_turns(310.0f * tsec);
                    float air = 0.14f * fm_sin_turns(10000.0f * tsec);
                    float kick = (n % 22050) < 441 ? 0.35f * (1.0f - (float)(n % 22050) / 441.0f) : 0.0f;
                    pl[i] = kick;
                    pr[i] = kick;
                    ml[i] = sub + mid + air;
                    mr[i] = -sub + mid - air * 0.5f;
                }
                master_process(ms, pl, pr, ml, mr, ol2, or2, BLK);
                for (i = 0; i < BLK; i++) {
                    int n = b * BLK + i;
                    float al = fm_fabsf(ol2[i]), ar = fm_fabsf(or2[i]);
                    if (ol2[i] != ol2[i] || or2[i] != or2[i] || al > 1e6f || ar > 1e6f) nans++;
                    if (al > pk) pk = al;
                    if (ar > pk) pk = ar;
                    rms_acc += 0.5f * (ol2[i] * ol2[i] + or2[i] * or2[i]);
                    dc_l += ol2[i];
                    dc_r += or2[i];
                    if (fl == MB_CLEAN) {
                        clean_l[n] = ol2[i];
                        clean_r[n] = or2[i];
                    } else {
                        diff_clean += fm_fabsf(ol2[i] - clean_l[n]) + fm_fabsf(or2[i] - clean_r[n]);
                    }
                    /* Track sub-150 Hz side energy in second half (post-settle) */
                    lp_side += 0.02f * (0.5f * (ol2[i] - or2[i]) - lp_side);
                    if (n >= SR / 2)
                        sub_side_e += lp_side * lp_side;
                }
            }
            float rms = fm_sqrtf(rms_acc / (float)(nb * BLK));
            float dc = fm_maxf(fm_fabsf(dc_l), fm_fabsf(dc_r)) / (float)(nb * BLK);
            if (fl == MB_CLEAN) clean_sub_side = sub_side_e;
            if (fl == MB_BOUTIQUE) bout_sub_side = sub_side_e;
            if (nans || pk > 1.05f || rms < 0.05f || dc > 0.015f) {
                printf("  bus %s bad: nans=%d pk=%.3f rms=%.3f dc=%.4f\n", MBUS_NAME[fl], nans, (double)pk, (double)rms, (double)dc);
                flavors_ok = 0;
            }
            if (fl != MB_CLEAN && diff_clean < 10.0f) {
                printf("  bus %s had no audible effect vs clean (diff=%.3f)\n", MBUS_NAME[fl], (double)diff_clean);
                active_differ = 0;
            }
        }
        check("all 8 bus flavors finite, bounded <= 1.05, low DC, audible", flavors_ok);
        check("all 7 active bus flavors measurably shape audio vs MB_CLEAN", active_differ);
        snprintf(name, sizeof name, "MB_BOUTIQUE mono-sub tightens 60 Hz side (%.2f -> %.2f)",
                 (double)clean_sub_side, (double)bout_sub_side);
        check(name, bout_sub_side < clean_sub_side * 0.5f);

        /* A/B bypass (ab=0) must be bit-exact with MB_CLEAN */
        MS_INIT();
        master_set_bus(ms, MB_BOUTIQUE, 0);
        for (b = 0; b < nb; b++) {
            for (i = 0; i < BLK; i++) {
                int n = b * BLK + i;
                float tsec = (float)n / (float)SR;
                float sub = 0.24f * fm_sin_turns(60.0f * tsec);
                float mid = 0.22f * fm_sin_turns(310.0f * tsec);
                float air = 0.14f * fm_sin_turns(10000.0f * tsec);
                float kick = (n % 22050) < 441 ? 0.35f * (1.0f - (float)(n % 22050) / 441.0f) : 0.0f;
                pl[i] = kick;
                pr[i] = kick;
                ml[i] = sub + mid + air;
                mr[i] = -sub + mid - air * 0.5f;
            }
            master_process(ms, pl, pr, ml, mr, ab0_l + b * BLK, ab0_r + b * BLK, BLK);
        }
        check("live A/B bypass (MB_BOUTIQUE, ab=0) bit-exact with MB_CLEAN",
              !memcmp(ab0_l, clean_l, (size_t)(nb * BLK) * sizeof(float)) &&
              !memcmp(ab0_r, clean_r, (size_t)(nb * BLK) * sizeof(float)));

        /* Silent idle fast-path: exact 0.0f output across all 5 flavors */
        for (int fl = 0; fl < NMBUS; fl++) {
            MS_INIT();
            master_set_bus(ms, fl, 1);
            for (b = 0; b < 32; b++) {
                memset(pl, 0, sizeof pl); memset(pr, 0, sizeof pr);
                memset(ml, 0, sizeof ml); memset(mr, 0, sizeof mr);
                master_process(ms, pl, pr, ml, mr, ol2, or2, BLK);
                for (i = 0; i < BLK; i++)
                    if (ol2[i] != 0.0f || or2[i] != 0.0f) idle_ok = 0;
            }
        }
        check("silent idle fast-path outputs exact 0.0f for every bus flavor", idle_ok);

        /* Hot flavor & A/B switching mid-stream stays finite and peak-bounded */
        MS_INIT();
        for (b = 0; b < 120; b++) {
            if ((b & 7) == 0)
                master_set_bus(ms, (b >> 3) % NMBUS, ((b >> 3) & 1) ^ 1);
            for (i = 0; i < BLK; i++) {
                float x = 0.4f * noise();
                pl[i] = pr[i] = x * 0.5f;
                ml[i] = x;
                mr[i] = -x * 0.8f;
            }
            master_process(ms, pl, pr, ml, mr, ol2, or2, BLK);
            for (i = 0; i < BLK; i++)
                if (ol2[i] != ol2[i] || or2[i] != or2[i] || fm_fabsf(ol2[i]) > 1.05f || fm_fabsf(or2[i]) > 1.05f)
                    hot_ok = 0;
        }
        check("hot flavor & A/B toggling mid-stream stays finite and <= 1.05", hot_ok);

        /* Editable master bus trims + LoFi Vinyl high roll-off and signal-gated dust */
        {
            static float lf_d0[BLK * 64], lf_d1[BLK * 64], lf_hi[BLK * 32], cl_hi[BLK * 32];
            float hi_lf = 0.0f, hi_cl = 0.0f, dust_diff = 0.0f, tail_max = 0.0f;
            MS_INIT();
            master_set_bus(ms, MB_CLEAN, 1);
            for (b = 0; b < 32; b++) {
                for (i = 0; i < BLK; i++) {
                    float s = 0.25f * fm_sin_turns((float)(b * BLK + i) * (10000.0f / SR));
                    pl[i] = pr[i] = 0.0f; ml[i] = mr[i] = s;
                }
                master_process(ms, pl, pr, ml, mr, cl_hi + b * BLK, or2, BLK);
            }
            MS_INIT();
            master_set_bus(ms, MB_LOFI, 1);
            master_set_bus_param(ms, MBP_DUST, 0);
            for (b = 0; b < 32; b++) {
                for (i = 0; i < BLK; i++) {
                    float s = 0.25f * fm_sin_turns((float)(b * BLK + i) * (10000.0f / SR));
                    pl[i] = pr[i] = 0.0f; ml[i] = mr[i] = s;
                }
                master_process(ms, pl, pr, ml, mr, lf_hi + b * BLK, or2, BLK);
            }
            for (i = BLK * 16; i < BLK * 32; i++) {
                hi_cl += cl_hi[i] * cl_hi[i];
                hi_lf += lf_hi[i] * lf_hi[i];
            }
            check("MB_LOFI rolls off 10 kHz glare smoothly vs MB_CLEAN", hi_lf < hi_cl * 0.72f);

            /* Dust=0 vs Dust=100 on live signal, then fades to true silence when audio stops */
            MS_INIT();
            master_set_bus(ms, MB_LOFI, 1);
            master_set_bus_param(ms, MBP_DUST, 0);
            for (b = 0; b < 64; b++) {
                for (i = 0; i < BLK; i++) {
                    float s = 0.20f * fm_sin_turns((float)(b * BLK + i) * (220.0f / SR));
                    pl[i] = pr[i] = 0.0f; ml[i] = mr[i] = s;
                }
                master_process(ms, pl, pr, ml, mr, lf_d0 + b * BLK, or2, BLK);
            }
            MS_INIT();
            master_set_bus(ms, MB_LOFI, 1);
            master_set_bus_param(ms, MBP_DUST, 100);
            for (b = 0; b < 64; b++) {
                for (i = 0; i < BLK; i++) {
                    float s = 0.20f * fm_sin_turns((float)(b * BLK + i) * (220.0f / SR));
                    pl[i] = pr[i] = 0.0f; ml[i] = mr[i] = s;
                }
                master_process(ms, pl, pr, ml, mr, lf_d1 + b * BLK, or2, BLK);
            }
            for (i = BLK * 16; i < BLK * 64; i++) {
                float df = lf_d1[i] - lf_d0[i];
                dust_diff += df * df;
            }
            /* Feed 3 s of silence: signal-gated vinyl dust must fade back to dead silence */
            for (b = 0; b < 600; b++) {
                memset(pl, 0, sizeof pl); memset(pr, 0, sizeof pr);
                memset(ml, 0, sizeof ml); memset(mr, 0, sizeof mr);
                master_process(ms, pl, pr, ml, mr, ol2, or2, BLK);
            }
            for (i = 0; i < BLK; i++)
                tail_max = fm_maxf(tail_max, fm_maxf(fm_fabsf(ol2[i]), fm_fabsf(or2[i])));
            check("MB_LOFI editable dust adds audible vinyl texture on live audio", dust_diff > 1e-6f);
            check("MB_LOFI vinyl dust gates down cleanly to silence when idle", tail_max < 1e-5f);
        }
    }
    level_match();
    track_inserts();
    printf("%s\n", bad ? "FX TESTS FAILED" : "fx tests passed");
    return bad != 0;
}
