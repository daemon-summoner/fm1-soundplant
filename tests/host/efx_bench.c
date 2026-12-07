/* SPDX-License-Identifier: MPL-2.0 */
/* Each catalog effect in a track's slot (efx_slot_run, as on its bus): host instructions a sample, steady (after 100
 * blocks), at its defaults, on stereo noise, at full mix and at mix 90, and at full mix on mono noise (both sides the
 * same: a track's own sound); the first row, no effect, is the loop's floor. On the FM-1 (2026-11-26, 396 MHz) a slot cost
 * about 4.4 of its cycles per host instruction: lofi 92 here, ~400 cycles there (tests/host/efx_bench.sh).
 * Then the sends' own effects (chorus, delay, lofi, phaser, every reverb mode) as a send runs them (fx_process_lag, the
 * engine's 256-frame block and lag, the lofi and the phaser in time), at their catalog defaults on mono noise */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "fx.h"
#include "fastmath.h"
#include "instr_count.h"
static uint32_t rng = 1;
static float noise(void) { rng = rng * 1664525u + 1013904223u; return (float)(int32_t)rng * (1.0f / 2147483648.0f); }
static efx_slot_t sl;
static double run(int ef, int mix, int mono)
{
    static float L[256], R[256];
    int16_t *mem;
    memset(&sl, 0, sizeof sl);
    memset(efx_pool, 0, sizeof efx_pool);
    sl.ef = (uint8_t)ef; sl.mix = (uint8_t)mix;
    for (int j = 0; j < 3; j++) sl.k[j] = (float)EFX[ef].def[j];
    for (int j = 0; j < 4; j++) sl.xt[j] = EFX[ef].xdef[j];
    mem = efx_need(ef, sl.xt[0], 0) ? efx_pool[0] : 0;
    uint64_t i0 = 0, tot = 0;
    for (int b = 0; b < 400; b++) {
        for (int i = 0; i < 256; i++) { L[i] = 0.1f * noise(); R[i] = mono ? L[i] : 0.1f * noise(); }
        if (b == 100) i0 = instr_now();
        efx_slot_run(&sl, 0, 120.0f, 0, mem, L, R, 256);
    }
    tot = instr_now() - i0;
    return (double)tot / (300.0 * 256.0);
}
static __attribute__((aligned(8))) uint8_t fxb[FXSLOT_BYTES];
static double run_send(int ef, int mode)
{
    static float in[256], ol[256], orr[256];
    fxslot_t *f = (fxslot_t *)fxb;
    uint8_t k[3], x[4];
    uint64_t i0 = 0;
    fx_init(f);
    for (int j = 0; j < 3; j++) k[j] = EFX[ef].def[j];
    for (int j = 0; j < 4; j++) x[j] = EFX[ef].xdef[j];
    if (ef == EF_REVERB) x[0] = (uint8_t)mode;
    memset(efx_pool, 0, sizeof efx_pool);
    fx_set(f, ef, k, x);
    fx_memory(f, efx_pool[0], fx_need(f));
    while (fx_memory(f, efx_pool[0], fx_need(f)))
        ;
    const int lag = fx_lags(f) ? 256 : 0;
    for (int b = 0; b < 400; b++) {
        for (int i = 0; i < 256; i++) in[i] = 0.1f * noise();
        memset(ol, 0, sizeof ol);
        memset(orr, 0, sizeof orr);
        if (b == 100) i0 = instr_now();
        fx_process_lag(f, in, ol, orr, 256, lag);
    }
    return (double)(instr_now() - i0) / (300.0 * 256.0);
}
int main(void)
{
    for (int ef = 0; ef < NEF; ef++)
        printf("%-10s %7.1f %7.1f %7.1f\n", EFX[ef].name, run(ef, 127, 0), run(ef, 90, 0), run(ef, 127, 1));
    printf("\nsends (mono noise in, fx_process_lag, lag 256 where the engine lags the effect)\n");
    static const int SEND[] = {EF_CHORUS, EF_DELAY, EF_LOFI, EF_PHASER};
    for (int i = 0; i < 4; i++)
        printf("%-12s %7.1f\n", EFX[SEND[i]].name, run_send(SEND[i], 0));
    for (int m = 0; m < NRV; m++)
        printf("%-12s %7.1f\n", RV_NAME[m], run_send(EF_REVERB, m));
    return 0;
}
