/* SPDX-License-Identifier: MPL-2.0 */
/* The analog oscillator's fast path (synth.c wave_class, wave_sample, osc_add): the band-limiting residuals are computed
 * only near a wrap, and the waveform's branches are settled once per oscillator. Both must leave every sample as the
 * plain formula makes it, with the residuals added on every sample. The reference below is that plain formula. Checked
 * bit for bit over the whole waveform morph, steps from 1e-6 to 0.45 and phases on and either side of every wrap and
 * threshold; and through osc_add, the loop the voices run, mono and stereo, with its phase and its accumulation.
 * A build whose wrap test is too narrow must fail this (tests/host/osc_test.sh runs it so).
 *   tests/host/osc_test.sh */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../../app/dsp/synth.c"

static int bad;
static void check(const char *what, long n, long diff)
{
    printf("  %-70s %9ld cases %s\n", what, n, diff ? "FAIL" : "ok");
    if (diff) {
        printf("    %ld differ\n", diff);
        bad = 1;
    }
}

static float ref_blep(float t, float dt, float idt)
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
static float ref_blamp(float t, float dt, float idt)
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
static float ref_saw_pulse(float p, float dt, float idt, sawp_t k)
{
    float q = p + k.a;
    q = q >= 1.0f ? q - 1.0f : q;
    return 2.0f * p - k.m2 * q + k.c - ref_blep(p, dt, idt) + k.mix * ref_blep(q, dt, idt);
}
static float ref_wave(float p, float d, float id, float w)
{
    if (w <= 0.25f) {
        float s = sin_q7(p);
        if (w <= 0.002f)
            return s;
        float q = p < 0.5f ? p + 0.5f : p - 0.5f;
        float tri = (p < 0.5f ? 4.0f * p - 1.0f : 3.0f - 4.0f * p) + 5.0f * d * (ref_blamp(p, d, id) - ref_blamp(q, d, id));
        return s + (tri - s) * (w * 4.0f);
    }
    if (w <= 0.5f) {
        float t = (w - 0.25f) * 4.0f;
        float saw = 2.0f * p - 1.0f - ref_blep(p, d, id);
        if (t >= 0.998f)
            return saw;
        float q = p < 0.5f ? p + 0.5f : p - 0.5f;
        float tri = (p < 0.5f ? 4.0f * p - 1.0f : 3.0f - 4.0f * p) + 5.0f * d * (ref_blamp(p, d, id) - ref_blamp(q, d, id));
        return tri + (saw - tri) * t;
    }
    if (w <= 0.75f)
        return ref_saw_pulse(p, d, id, saw_pulse_k(0.5f, (w - 0.5f) * 4.0f));
    return ref_saw_pulse(p, d, id, saw_pulse_k(0.5f - (w - 0.75f) * 1.6f, 1.0f));
}

/* equal as numbers (a zero is a zero whichever its sign) */
static int same(float a, float b) { return a == b; }

static float frac01(unsigned *r)
{
    *r = *r * 1664525u + 1013904223u;
    return (float)(*r >> 8) * (1.0f / 16777216.0f);
}

/* the widths: the class edges, either side of each, and a spread */
static int widths(float *w)
{
    static const float edge[] = {0.0f, 0.002f, 0.25f, 0.5f, 0.75f, 1.0f, 0.4995f, 0.4994f, 0.4996f, 0.504f, 0.52f};
    int n = 0;
    for (unsigned i = 0; i < sizeof edge / sizeof edge[0]; i++) {
        w[n++] = edge[i];
        w[n++] = nextafterf(edge[i], 2.0f);
        w[n++] = nextafterf(edge[i], -1.0f);
    }
    for (int i = 0; i < 40; i++)
        w[n++] = (float)i / 39.0f;
    return n;
}

static void waves(void)
{
    float w[96];
    const int nw = widths(w);
    long n = 0, diff = 0, first = 1;
    unsigned r = 12345u;
    for (int di = 0; di < 70; di++) {
        const float d = di == 69 ? 0.45f : 1e-6f * powf(0.45f / 1e-6f, (float)di / 68.0f);
        const float id = 1.0f / d;
        for (int wi = 0; wi < nw; wi++) {
            sawp_t k = {0.0f, 0.0f, 0.0f, 0.0f};
            const int wc = wave_class(w[wi], &k);
            float ph[4096 + 24];
            int np = 0;
            for (int i = 0; i < 4096; i++)
                ph[np++] = frac01(&r);
            /* on and beside the wrap, the step's reach on both sides, and the pulse's second edge (p + a wraps) */
            const float at[] = {0.0f, d, 1.0f - d, 0.5f, 1.0f - k.a, k.a};
            for (unsigned a = 0; a < sizeof at / sizeof at[0]; a++) {
                float c = at[a];
                if (c < 0.0f || c >= 1.0f)
                    c = 0.0f;
                ph[np++] = c;
                ph[np++] = fminf(nextafterf(c, 2.0f), 0.99999994f);
                ph[np++] = fmaxf(nextafterf(c, -1.0f), 0.0f);
                ph[np++] = fmodf(c + d, 1.0f);
            }
            for (int i = 0; i < np; i++) {
                float want = ref_wave(ph[i], d, id, w[wi]), got = wave_sample(wc, ph[i], d, id, w[wi], k);
                n++;
                if (!same(want, got)) {
                    diff++;
                    if (first) {
                        printf("    first: d %.9g w %.9g p %.9g class %d want %.9g got %.9g\n", (double)d, (double)w[wi],
                               (double)ph[i], wc, (double)want, (double)got);
                        first = 0;
                    }
                }
            }
        }
    }
    check("wave_sample = the plain formula (all classes, steps, phases)", n, diff);
}

/* the voices' loop: a run of samples with its phase, accumulated into mono or stereo buffers */
static void loops(void)
{
    float w[96];
    const int nw = widths(w);
    long n = 0, diff = 0, first = 1;
    unsigned r = 777u;
    for (int stereo = 0; stereo < 2; stereo++)
        for (int di = 0; di < 24; di++) {
            const float d = di == 23 ? 0.45f : 4e-5f * powf(0.45f / 4e-5f, (float)di / 22.0f);
            const float id = 1.0f / d;
            for (int wi = 0; wi < nw; wi++) {
                float xl[16], xr[16], rl[16], rr[16];
                float p = frac01(&r), rp = p;
                const float gl = 0.2f + frac01(&r), gr = 0.2f + frac01(&r);
                sawp_t k = {0.0f, 0.0f, 0.0f, 0.0f};
                const int wc = wave_class(w[wi], &k);
                for (int rep = 0; rep < 6; rep++) {
                    for (int i = 0; i < 16; i++)
                        xl[i] = rl[i] = frac01(&r) - 0.5f, xr[i] = rr[i] = frac01(&r) - 0.5f;
                    osc_add(wc, &k, stereo, xl, xr, 16, &p, d, id, w[wi], gl, gr);
                    for (int i = 0; i < 16; i++) {
                        rp = step1(rp, d);
                        float s = ref_wave(rp, d, id, w[wi]);
                        rl[i] += s * gl;
                        if (stereo)
                            rr[i] += s * gr;
                    }
                    for (int i = 0; i < 16; i++) {
                        n += 2;
                        diff += !same(xl[i], rl[i]) + !same(xr[i], rr[i]);
                    }
                    n++;
                    if (!same(p, rp)) {
                        diff++;
                        if (first) {
                            printf("    first: phase d %.9g w %.9g stereo %d\n", (double)d, (double)w[wi], stereo);
                            first = 0;
                        }
                    }
                }
            }
        }
    check("osc_add = the plain loop (mono and stereo, phase and sums)", n, diff);
}

int main(void)
{
    waves();
    loops();
    printf("osc_test: %s\n", bad ? "FAIL" : "ok");
    return bad;
}
