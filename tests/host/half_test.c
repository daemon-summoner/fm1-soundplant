/* SPDX-License-Identifier: MPL-2.0 */
/* The half-rate voices (synth.c half_ok, voice_samples): a saw through a dark low-pass renders its oscillator and filter
 * at 22.05 kHz. Each case is the same note twice: as it plays (half rate) and with a pitch envelope of zero depth, which
 * leaves the sound and takes the voice to the full rate (its steps past the half rate's bound, from note 60 up). The half
 * render must
 *   - differ from the full one (the half rate is in use: not a bit alike) and stay near it (one level, a short delay),
 *   - leave its aliases and the interpolator's images under -60 dB of the signal (a harmonic fit's residue, and the
 *     band above 17.5 kHz),
 *   - cross the rate's threshold, up and down, with no sample step off the full render beyond half its largest step (a
 *     click: the half rate's own delay makes up to a quarter of it),
 *   - and a voice outside the half rate's set (a cutoff over its limit, a ladder with its feedback over the cap, the filter
 *     types left out) render bit for bit as at the full rate.
 * A build with a broken interpolator coefficient must fail this (tests/host/half_test.sh runs it so).
 *   tests/host/half_test.sh */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "synth.h"

#define SR 44100.0
#define BLK 256
#define LEN (14 * 44100 / 10 / BLK * BLK)               /* 1.4 s */
#define SWEEP_LEN (3 * 44100 / BLK * BLK)               /* 3 s */
#define PI 3.14159265358979323846
#define FIT 4096                               /* the analysed window */
#define T0 22050                               /* ... from 0.5 s */
#define ALIAS_DB -60.0
#define IMAGE_DB -60.0
#define STEP_MAX 0.5                           /* the half render's step off the full one's, over the full one's largest step */

static int bad;
static void check(const char *what, int ok)
{
    printf("  %-76s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}

static uint8_t par[NTRK + 1][NTP];
static _Alignas(16) uint8_t smem[SYNTH_BYTES];
static synth_t *S = (synth_t *)smem;
static float xh[LEN], xf[LEN], sh[SWEEP_LEN], sf[SWEEP_LEN];

/* a saw (one oscillator) through filter type ft, cutoff knob cut (a sweep: from cut to cut_to and back, a block each
 * step); full: the pitch envelope's zero depth that keeps the voice at full rate */
static void render(int note, int ft, int cut, int cut_to, int res, int full, int n, float *out)
{
    static float L[BLK], R[BLK], S1[BLK], S2[BLK];
    for (int t = 0; t <= NTRK; t++)
        sound_default(par[t], EG_FLORA);
    par[0][TP_FL_SRC] = FL_ANALOG;
    par[0][TP_E2] = 64;
    par[0][TP_E3] = 0;
    par[0][TP_E4] = 1;
    par[0][TP_CUT] = (uint8_t)cut;
    par[0][TP_RES] = (uint8_t)res;
    par[0][TP_FTYPE] = (uint8_t)ft;
    par[0][TP_FENV] = 64;
    par[0][TP_KTRK] = 0;
    par[0][TP_A] = 0;
    par[0][TP_D] = 64;
    par[0][TP_S] = 127;
    par[0][TP_KCROSS] = full ? FMD_PITCH : 0;
    par[0][TP_KSWEEP] = 64;
    par[0][TP_VOLUME] = 127;
    synth_init(S, par);
    synth_tempo(S, 120.0f);
    synth_note_on(S, 0, note, 100, 0, 1);
    for (int pos = 0; pos < n; pos += BLK) {
        if (cut_to != cut) {
            const double ph = (double)pos / (double)n, tri = ph < 0.5 ? ph * 2.0 : 2.0 - ph * 2.0;
            synth_lock(S, 0, TP_CUT, (int)lround((double)cut + (double)(cut_to - cut) * tri));
        }
        memset(L, 0, sizeof L);
        memset(R, 0, sizeof R);
        memset(S1, 0, sizeof S1);
        memset(S2, 0, sizeof S2);
        synth_prepare(S, BLK);
        synth_render(S, 0, NVOICE, L, R, S1, S2, BLK);
        memcpy(out + pos, L, sizeof L);
    }
}

static double energy(const float *x, int n)
{
    double e = 0.0;
    for (int i = 0; i < n; i++)
        e += (double)x[i] * (double)x[i];
    return e;
}

/* the share of the window's energy that no harmonic of f0 (below 12 kHz) and no constant (the ladder's saturation
 * leaves an offset) carries, in dB: a least-squares fit of the harmonics' sines and cosines (normal equations,
 * Cholesky) */
static double inharm_db(const float *x, double f0)
{
    enum { MAXK = 190 };
    static double M[2 * MAXK + 1][2 * MAXK + 1], b[2 * MAXK + 1], c[2 * MAXK + 1];
    const int K = (int)fmin(12000.0 / f0, (double)MAXK), m = 2 * K + 1;
    const double w = 2.0 * PI * f0 / SR;
    double tot = 0.0, res;
    memset(M, 0, sizeof M);
    memset(b, 0, sizeof b);
    for (int n = 0; n < FIT; n++) {
        double s[2 * MAXK + 1];
        const double v = (double)x[T0 + n];
        s[0] = 1.0;
        for (int k = 0; k < K; k++) {
            s[2 * k + 1] = cos(w * (double)(k + 1) * (double)n);
            s[2 * k + 2] = sin(w * (double)(k + 1) * (double)n);
        }
        for (int i = 0; i < m; i++) {
            b[i] += s[i] * v;
            for (int j = 0; j <= i; j++)
                M[i][j] += s[i] * s[j];
        }
        tot += v * v;
    }
    for (int j = 0; j < m; j++) {                       /* M = L L^T, in place in the lower triangle */
        for (int i = j; i < m; i++) {
            double a = M[i][j];
            for (int k = 0; k < j; k++)
                a -= M[i][k] * M[j][k];
            M[i][j] = i == j ? sqrt(a) : a / M[j][j];
        }
    }
    for (int i = 0; i < m; i++) {
        double a = b[i];
        for (int k = 0; k < i; k++)
            a -= M[i][k] * c[k];
        c[i] = a / M[i][i];
    }
    for (int i = m - 1; i >= 0; i--) {
        double a = c[i];
        for (int k = i + 1; k < m; k++)
            a -= M[k][i] * c[k];
        c[i] = a / M[i][i];
    }
    res = 0.0;
    for (int n = 0; n < FIT; n++) {
        double fit = c[0];
        for (int k = 0; k < K; k++)
            fit += c[2 * k + 1] * cos(w * (double)(k + 1) * (double)n) + c[2 * k + 2] * sin(w * (double)(k + 1) * (double)n);
        res += ((double)x[T0 + n] - fit) * ((double)x[T0 + n] - fit);
    }
    return 10.0 * log10(res / tot + 1e-30);
}

/* the share of the window's energy above 17.5 kHz (a Hann-windowed DFT), in dB */
static double image_db(const float *x)
{
    double band = 0.0, tot = 0.0;
    static double xw[FIT];
    for (int n = 0; n < FIT; n++) {
        xw[n] = (double)x[T0 + n] * (0.5 - 0.5 * cos(2.0 * PI * (double)n / (double)FIT));
        tot += xw[n] * xw[n];
    }
    for (int k = (int)(17500.0 / SR * FIT); k < FIT / 2; k++) {
        double re = 0.0, im = 0.0;
        for (int n = 0; n < FIT; n++) {
            re += xw[n] * cos(2.0 * PI * (double)k * (double)n / (double)FIT);
            im -= xw[n] * sin(2.0 * PI * (double)k * (double)n / (double)FIT);
        }
        band += re * re + im * im;
    }
    return 10.0 * log10(2.0 * band / ((double)FIT * tot) + 1e-30);
}

/* the largest sample step of x - y (y = 0: of x) between t0 and t1 s */
static double max_step(const float *x, const float *y, double t0, double t1)
{
    double m = 0.0;
    for (int i = (int)(t0 * SR) + 1; i < (int)(t1 * SR); i++) {
        const double a = (double)x[i] - (y ? (double)y[i] : 0.0), b = (double)x[i - 1] - (y ? (double)y[i - 1] : 0.0);
        m = fmax(m, fabs(a - b));
    }
    return m;
}

int main(void)
{
    static const struct { int note, ft, cut, res; const char *name; } C[] = {
        {60, FT_LP24, 78, 0, "LP24 2 kHz,  C4"},
        {72, FT_LP24, 78, 0, "LP24 2 kHz,  C5"},
        {60, FT_LP12, 72, 0, "LP12 1.3 kHz, C4"},
        {60, FT_LP24, 86, 0, "LP24 3 kHz,  C4"},
        {60, FT_LADDER, 70, 20, "LADDER 1.4 kHz, res 20, C4"},
        {60, FT_LADDER, 70, 44, "LADDER 1.4 kHz, res 44, C4"},
    };
    static const struct { int ft, cut, res; const char *name; } N[] = {
        {FT_LP24, 92, 0, "LP24 3.7 kHz (over its limit)"},
        {FT_LP12, 80, 0, "LP12 2.2 kHz (over its limit)"},
        {FT_LADDER, 70, 70, "LADDER res 70 (feedback over the cap)"},
        {FT_LADDER, 80, 20, "LADDER 2.2 kHz (over its limit)"},
        {FT_HP12, 70, 0, "HP12"},
        {FT_BP12, 70, 0, "BP12"},
        {FT_ACID, 64, 20, "ACID"},
    };
    char what[160];
    for (int i = 0; i < (int)(sizeof C / sizeof C[0]); i++) {
        const double f0 = 440.0 * pow(2.0, (double)(C[i].note - 69) / 12.0);
        double d = 0.0, ref = 0.0, ih, ii, lh, lf;
        render(C[i].note, C[i].ft, C[i].cut, C[i].cut, C[i].res, 0, LEN, xh);
        render(C[i].note, C[i].ft, C[i].cut, C[i].cut, C[i].res, 1, LEN, xf);
        for (int n = T0; n < T0 + FIT; n++) {
            const double e = (double)xh[n] - (double)xf[n];
            d += e * e;
            ref += (double)xf[n] * (double)xf[n];
        }
        d = sqrt(d / ref);
        lh = 10.0 * log10(energy(xh + T0, FIT)), lf = 10.0 * log10(energy(xf + T0, FIT));
        ih = inharm_db(xh, f0);
        ii = image_db(xh);
        snprintf(what, sizeof what, "%s: half differs from full (rms %.1f %% of it)", C[i].name, d * 100.0);
        check(what, d > 0.001 && d < 0.15);
        snprintf(what, sizeof what, "%s: level within 0.3 dB (%+.2f)", C[i].name, lh - lf);
        check(what, fabs(lh - lf) < 0.3);
        snprintf(what, sizeof what, "%s: aliases %.1f dB (full %.1f)", C[i].name, ih, inharm_db(xf, f0));
        check(what, ih < ALIAS_DB);
        snprintf(what, sizeof what, "%s: images above 17.5 kHz %.1f dB", C[i].name, ii);
        check(what, ii < IMAGE_DB);
    }
    for (int i = 0; i < (int)(sizeof N / sizeof N[0]); i++) {
        render(60, N[i].ft, N[i].cut, N[i].cut, N[i].res, 0, LEN, xh);
        render(60, N[i].ft, N[i].cut, N[i].cut, N[i].res, 1, LEN, xf);
        snprintf(what, sizeof what, "%s: at the full rate, bit for bit", N[i].name);
        check(what, !memcmp(xh, xf, sizeof xh));
    }
    /* a cutoff sweeps up past the limit the voice enters the half rate under and back: the voice leaves it at a cutoff 4/3
     * of that (the low-pass at 4 kHz, the ladder at 2 kHz) and returns under the limit itself; the windows (s) hold the
     * two switches */
    static const struct { int ft, from, to, res; double win[2][2]; } W[] = {
        {FT_LP24, 78, 94, 38, {{1.25, 1.55}, {2.05, 2.35}}},
        {FT_LP24, 78, 94, 102, {{1.25, 1.55}, {2.05, 2.35}}},
        {FT_LADDER, 64, 86, 44, {{0.85, 1.15}, {2.30, 2.60}}},
    };
    for (int r = 0; r < (int)(sizeof W / sizeof W[0]); r++) {
        render(60, W[r].ft, W[r].from, W[r].to, W[r].res, 0, SWEEP_LEN, sh);
        render(60, W[r].ft, W[r].from, W[r].to, W[r].res, 1, SWEEP_LEN, sf);
        for (int w = 0; w < 2; w++) {
            const double e = max_step(sh, sf, W[r].win[w][0], W[r].win[w][1]) / max_step(sf, NULL, W[r].win[w][0], W[r].win[w][1]);
            snprintf(what, sizeof what, "%s sweep, resonance %d, %s: steps off the full render by %.2f of its largest",
                     W[r].ft == FT_LADDER ? "ladder" : "LP24", W[r].res, w ? "back into the half rate" : "out of the half rate", e);
            check(what, e < STEP_MAX);
        }
    }
    if (bad)
        printf("half-rate test: %d FAILED\n", bad);
    else
        printf("half-rate test: all ok\n");
    return bad != 0;
}
