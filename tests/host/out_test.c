/* SPDX-License-Identifier: MPL-2.0 */
/* The engine's output stage (app/out.h): the scan that finds the mix's peak and any NaN or infinity in it, the conversion
 * to the codec's words with MASTER's gain gliding as a line a block, and the scope's decimation across blocks of any
 * length. out_test.sh runs this against copies of out.h with one thing broken each: every one must fail it. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "out.h"

static int bad;
static void check(const char *what, int ok)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    bad |= !ok;
}

#define NMAX 256u
static float L[NMAX], R[NMAX];
static int32_t W[2u * NMAX];
static int16_t SC[SCOPE_N];
static volatile uint32_t SW;

static void fill(float l, float r, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++) {
        L[i] = l;
        R[i] = r;
    }
}
static float bits_float(uint32_t u)
{
    float f;
    memcpy(&f, &u, sizeof f);
    return f;
}
static int all_zero(uint32_t n)
{
    for (uint32_t i = 0; i < n; i++)
        if (L[i] != 0.0f || R[i] != 0.0f)
            return 0;
    return 1;
}
/* one block of the conversion on a stage `o`: the scan's peak is what the engine hands it */
static void convert(out_t *o, uint32_t n, float vol)
{
    uint8_t f = 0;
    const float pk = out_scan(L, R, n, &f);
    out_convert(o, W, L, R, n, vol, pk, SC, &SW);
}

static void test_scan(void)
{
    uint8_t f = 0;
    float pk;
    fill(0.0f, 0.0f, NMAX);
    L[40] = -0.75f;
    R[200] = 0.5f;
    pk = out_scan(L, R, NMAX, &f);
    check("the peak is the loudest sample of either side, a negative one by its size", pk == 0.75f && f == 0);
    R[7] = -1.25f;
    check("and a louder one on the other side takes it", out_scan(L, R, NMAX, &f) == 1.25f && f == 0);
    check("a clean block is left as it was", L[40] == -0.75f && R[200] == 0.5f && R[7] == -1.25f);
    fill(3.0e38f, -3.0e38f, NMAX);
    pk = out_scan(L, R, NMAX, &f);
    check("numbers too large to add together are still numbers: no fault", pk == 3.0e38f && f == 0 && L[0] == 3.0e38f);
    fill(-0.0f, 0.0f, NMAX);
    check("silence has peak 0", out_scan(L, R, NMAX, &f) == 0.0f && f == 0);
    check("an empty block has peak 0 and no fault", out_scan(L, R, 0, &f) == 0.0f && f == 0);

    {
        static const struct { const char *name; uint32_t bits; } bad_ones[] = {
            {"a quiet NaN", 0x7FC00000u}, {"a NaN with its sign set", 0xFFC00001u}, {"a signalling NaN", 0x7F800001u},
            {"+infinity", 0x7F800000u}, {"-infinity", 0xFF800000u}, {"the largest NaN", 0x7FFFFFFFu}};
        static const uint32_t at[] = {0, 1, 127, 255};
        for (uint32_t k = 0; k < sizeof bad_ones / sizeof bad_ones[0]; k++) {
            char what[96];
            int ok = 1;
            for (uint32_t side = 0; side < 2; side++)
                for (uint32_t a = 0; a < sizeof at / sizeof at[0]; a++) {
                    fill(0.25f, -0.25f, NMAX);
                    (side ? R : L)[at[a]] = bits_float(bad_ones[k].bits);
                    f = 0;
                    pk = out_scan(L, R, NMAX, &f);
                    ok &= f == 1 && pk == 0.0f && all_zero(NMAX);
                }
            snprintf(what, sizeof what, "%s on either side, first to last: the block is silent, the fault set, the peak 0",
                     bad_ones[k].name);
            check(what, ok);
        }
    }
    f = 1;
    fill(0.1f, 0.1f, 16);
    out_scan(L, R, 16, &f);
    check("a fault already waiting for the heal stays set through a clean block", f == 1);
    fill(0.5f, 0.5f, NMAX);
    L[20] = bits_float(0x7FC00000u);
    f = 0;
    out_scan(L, R, 8, &f);
    check("only the block's n samples are read (a NaN past it is not this block's)", f == 0 && R[3] == 0.5f && L[20] != L[20]);
}

static void test_unity(void)
{
    out_t o = {1.0f, 0.0f, 0u};
    fill(0.5f, -0.5f, 16);
    convert(&o, 16, 1.0f);
    check("full gain: 0.5 is 2097151, the word's own scale, and a negative sample truncates toward zero",
          W[0] == 2097151 && W[1] == -2097151 && W[30] == 2097151 && W[31] == -2097151);
    check("left in the even words, right in the odd", W[2] == 2097151 && W[3] == -2097151);
    check("a settled gain stays where the knob is", o.vol == 1.0f);

    fill(0.25f, 0.125f, 8);
    o.vol = 0.5f;
    convert(&o, 8, 0.5f);
    check("half gain: 0.25 is a quarter of the scale less one-half word, truncated", W[0] == 524287 && W[1] == 262143);
}

/* the gain's line: a block closes 0.6848 of the way to the knob (the one-pole of 0.0045 a frame it replaces) */
static void test_glide(void)
{
    out_t o = {0.0f, 0.0f, 0u};
    int mono = 1, line = 1;
    int32_t last1;
    fill(1.0f, 1.0f, NMAX);
    convert(&o, NMAX, 1.0f);
    check("a knob turned up: the first block ends 0.6848 of the way", fabsf(o.vol - 0.684816f) < 1e-5f);
    check("the block starts at the gain it left (silence) and has not jumped to the knob", W[0] < 4000 && W[2 * NMAX - 2] < 2900000);
    for (uint32_t i = 1; i < NMAX; i++) {
        mono &= W[2u * i] >= W[2u * (i - 1)];
        line &= fabs((double)W[2u * i] - (double)i * (double)OUT_GLIDE * (double)OUT_FULL) <= 16.0;
    }
    check("it rises without a step...", mono);
    check("...as a straight line (every frame within 16 words of 4 million of the same increase: the sum of float steps drifts a few)", line);
    last1 = W[2 * NMAX - 2];
    {
        const float end1 = o.vol;
        fill(1.0f, 1.0f, NMAX);
        convert(&o, NMAX, 1.0f);
        check("the next block starts where the last one ended, one frame's step on (none at the block's edge)",
              labs((long)(W[0] - (int32_t)(end1 * OUT_FULL))) <= 1 && W[0] - last1 > 0 && W[0] - last1 < 12000);
        check("and closes 0.6848 of what was left", fabsf(o.vol - (end1 + (1.0f - end1) * 0.684816f)) < 1e-5f);
    }
    for (int b = 0; b < 12; b++) {
        fill(1.0f, 1.0f, NMAX);
        convert(&o, NMAX, 1.0f);
    }
    check("a few blocks later it is on the knob, exactly", o.vol == 1.0f && W[0] == 4194303 && W[2 * NMAX - 1] == 4194303);

    o.vol = 1.0f;
    for (int b = 0; b < 12; b++) {
        fill(1.0f, 1.0f, NMAX);
        convert(&o, NMAX, 0.0f);
    }
    check("turned all the way down it is silent, exactly (not a tail that never ends)", o.vol == 0.0f && W[0] == 0 && W[1] == 0 &&
          W[2 * NMAX - 1] == 0);

    o.vol = 1.0f;
    fill(1.0f, 1.0f, NMAX);
    convert(&o, NMAX, 0.0f);
    {
        int down = 1;
        for (uint32_t i = 1; i < NMAX; i++)
            down &= W[2u * i] <= W[2u * (i - 1)];
        check("a knob turned down falls without a step, from where it was", down && W[0] > 4000000 && W[2 * NMAX - 2] < 1500000);
    }

    o.vol = 0.0f;
    fill(1.0f, 1.0f, 64);
    convert(&o, 64, 1.0f);
    check("a shorter block closes the same fraction a frame (64 frames: 0.1715 of the way)", fabsf(o.vol - 0.171204f) < 1e-4f);
}

static void test_clip(void)
{
    out_t o = {1.0f, 0.0f, 0u};
    fill(8.0f, -8.0f, 16);
    L[5] = 1.0f;
    R[5] = -1.9f;
    convert(&o, 16, 1.0f);
    check("a sample past 2.0 after the gain is clipped to it, either sign", W[0] == 8388606 && W[1] == -8388606);
    check("a sample under it is left as it was", W[10] == 4194303 && W[11] == (int32_t)(-1.9f * OUT_FULL));
    fill(1.9f, -1.9f, 16);
    convert(&o, 16, 1.0f);
    check("a peak under 2.0 is not touched", W[0] == (int32_t)(1.9f * OUT_FULL) && W[1] == -(int32_t)(1.9f * OUT_FULL));
    o.vol = 0.5f;
    fill(3.0f, 3.0f, 16);
    convert(&o, 16, 0.5f);
    check("the gain counts: 3.0 at half gain is 1.5, no clip", W[0] == (int32_t)(1.5f * OUT_FULL));
}

/* the scope: the mean of SCOPE_DECIM frames (both sides, before the gain) in Q14, whatever the blocks' lengths */
static void test_scope(void)
{
    out_t o = {0.0f, 0.0f, 0u};
    static const uint32_t lens[] = {5, 11, 8, 1, 7, 256, 3, 64, 13, 100, 256, 2};
    uint32_t t = 0, frames = 0, made = 0;
    int ok = 1, idx_ok = 1;
    static float xs[4096], ys[4096];
    memset(SC, 0, sizeof SC);
    SW = 0;
    for (uint32_t b = 0; b < sizeof lens / sizeof lens[0]; b++) {
        const uint32_t n = lens[b];
        for (uint32_t i = 0; i < n; i++, t++) {
            xs[t] = 0.4f * sinf((float)t * 0.37f);
            ys[t] = 0.3f * cosf((float)t * 0.11f) - 0.05f;
            L[i] = xs[t];
            R[i] = ys[t];
        }
        convert(&o, n, 0.0f);
        frames += n;
        made = frames / SCOPE_DECIM;
        idx_ok &= SW == made;
    }
    for (uint32_t k = 0; k < made; k++) {
        double s = 0.0;
        for (uint32_t j = 0; j < SCOPE_DECIM; j++)
            s += (double)xs[k * SCOPE_DECIM + j] + (double)ys[k * SCOPE_DECIM + j];
        ok &= labs((long)(SC[k & (SCOPE_N - 1u)] - (int16_t)(s * 16383.5 / (double)SCOPE_DECIM))) <= 1;
    }
    check("the write index counts one scope sample for every SCOPE_DECIM frames across blocks of every length", idx_ok);
    check("each scope sample is the mean of its frames' two sides, a partial one carried over the block's edge", ok && made > 80);
    check("the scope shows the mix before MASTER (this ran at gain 0, the words are silent)", W[0] == 0 && SC[0] != 0);

    {
        out_t p = {1.0f, 0.0f, 0u};
        fill(0.25f, 0.25f, 8);
        SW = 0;
        convert(&p, 8, 1.0f);
        check("a steady 0.25 on both sides reads 8191 (Q14 of the mean 0.5)", SW == 1 && SC[0] == 8191);
        fill(-0.25f, 0.0f, 8);
        convert(&p, 8, 1.0f);
        check("and its sign is kept", SC[1] == -4095);
    }
    {
        out_t p = {1.0f, 0.0f, 0u};
        SW = 250u;
        memset(SC, 0, sizeof SC);
        for (int b = 0; b < 3; b++) {
            fill(0.5f, 0.5f, 256);
            convert(&p, 256, 1.0f);
        }
        check("the ring wraps: the 256th scope sample lands on slot 0", SW == 250u + 96u && SC[0] != 0 && SC[(250u + 95u) & 255u] != 0);
    }
}

int main(void)
{
    printf("scan\n");
    test_scan();
    printf("unity\n");
    test_unity();
    printf("glide\n");
    test_glide();
    printf("clip\n");
    test_clip();
    printf("scope\n");
    test_scope();
    printf("out_test: %s\n", bad ? "FAILED" : "all passed");
    return bad;
}
