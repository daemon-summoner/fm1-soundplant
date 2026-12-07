/* SPDX-License-Identifier: MPL-2.0 */
/* The engine's last stage with no engine in it (engine_render calls it once a block; tests/host/out_test.c plays it): the
 * mix's peak, which is also the check that every sample is a number, MASTER's gain, the conversion to the codec's 24-bit
 * words, and the scope's decimation. The gain glides as a straight line a block, ending where a one-pole smoother of
 * OUT_GLIDE a frame would be at the block's end (each block closes 0.685 of the way to the knob: ~5 ms to most of a
 * turn, the one-pole's own); the whole block is one gain when the knob is still, and the conversion is a multiply and a
 * truncation a sample. */
#pragma once
#include <stdint.h>
#include "fastmath.h"

#define SCOPE_N 256u
#define SCOPE_DECIM 8u
#define OUT_FULL 4194303.0f             /* 1.0 in the codec's word: Felucca's -6 dBFS ceiling (2^22) */
#define OUT_CEIL 2.0f                   /* the loudest sample the gain leaves: 2.0 is the word's full scale */
#define OUT_GLIDE (0.6848164f / 256.0f) /* MASTER's gain: the fraction of the way to the knob it closes in a frame */
#define OUT_SNAP 1.52587891e-5f         /* a gain this near its knob is there (2^-16: under the codec's last bit) */
#define OUT_NONFINITE 0x7F800000u       /* a NaN's or an infinity's bits, sign off, and above */

typedef struct {
    float vol;                          /* MASTER's gain as it glides */
    float acc;                          /* the scope sample being summed ... */
    uint32_t k;                         /* ... and the frames in it */
} out_t;

static inline float out_float(uint32_t bits)
{
    union { uint32_t u; float f; } b = {bits};
    return b.f;
}

/* The loudest sample of both sides, as a float; a NaN or an infinity anywhere (a fault in a voice or an effect, which
 * would stay in its state and silence everything until a restart): the block silent, 0.0 and *fault set. Integer bits
 * of a magnitude order as the floats do, a NaN or an infinity above every number. */
static inline float out_scan(float *l, float *r, uint32_t n, uint8_t *fault)
{
    uint32_t i, pk = 0;
    for (i = 0; i < n; i++) {
        union { float f; uint32_t u; } a = {l[i]}, b = {r[i]};
        uint32_t m = a.u & 0x7FFFFFFFu, s = b.u & 0x7FFFFFFFu;
        if (s > m)
            m = s;
        if (m > pk)
            pk = m;
    }
    if (pk < OUT_NONFINITE)
        return out_float(pk);
    for (i = 0; i < n; i++) {
        l[i] = 0.0f;
        r[i] = 0.0f;
    }
    *fault = 1;
    return 0.0f;
}

/* l and r (the scan's, peak pk) at gain `vol` into dst, interleaved, ending as 24-bit words (1.0 is OUT_FULL), and
 * their mean over SCOPE_DECIM frames into scope, *sw the count so far (the screen's: written once the block is done;
 * a scope sample spans blocks). A sample past OUT_CEIL after the gain is clipped there, as the block's two sides in
 * place. Its own function: in the engine's, the loop's constants spill to the stack. */
static __attribute__((noinline)) void out_convert(out_t *o, int32_t *dst, float *l, float *r, uint32_t n, float vol,
                                                  float pk, int16_t *scope, volatile uint32_t *sw)
{
    float d = vol - o->vol, step, g, end, top;
    uint32_t i = 0, j, w = *sw;
    if (fm_fabsf(d) <= OUT_SNAP) {
        o->vol = vol;
        d = 0.0f;
    }
    end = o->vol + d * (OUT_GLIDE * (float)n);
    top = end > o->vol ? end : o->vol;
    if (pk * top > OUT_CEIL) {
        const float lim = OUT_CEIL / top;
        for (j = 0; j < n; j++) {
            l[j] = fm_clampf(l[j], -lim, lim);
            r[j] = fm_clampf(r[j], -lim, lim);
        }
    }
    g = o->vol * OUT_FULL;
    step = d * (OUT_GLIDE * OUT_FULL);
    o->vol = end;
    while (i < n) {
        uint32_t len = SCOPE_DECIM - o->k;
        float acc = o->acc;
        if (len > n - i)
            len = n - i;
        for (j = 0; j < len; j++, i++) {
            const float x = l[i], y = r[i];
            acc += x + y;
            dst[2u * i] = (int32_t)(x * g);
            dst[2u * i + 1u] = (int32_t)(y * g);
            g += step;
        }
        o->k += len;
        if (o->k == SCOPE_DECIM) {
            scope[w++ & (SCOPE_N - 1u)] = (int16_t)(acc * (16383.5f / (float)SCOPE_DECIM));
            acc = 0.0f;
            o->k = 0u;
        }
        o->acc = acc;
    }
    *sw = w;
}
