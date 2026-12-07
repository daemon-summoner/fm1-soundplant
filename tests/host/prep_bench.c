/* SPDX-License-Identifier: MPL-2.0 */
/* The first core's fixed cost of a render stretch, in host instructions a call: synth_prepare (a block and an
 * eight-frame stretch), synth_order, synth_idle, synth_split_ready and synth_bus_join. The state is typical: eight tracks
 * with a chord each, every LFO kind, two mod envelopes on some, effects on some, the kick's duck on two, the split on.
 * A knob is turned now and then, so a cache keyed on the knobs is measured both ways. No audio is played.
 * The counter is proc_pid_rusage on macOS (clock ticks elsewhere).
 *   tests/host/prep_bench.sh */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "synth.h"
#include "efx.h"
#include "wt_res.h"
#include "fastmath.h"
#include "instr_count.h"

#define N 256
#define BLOCKS 400
static uint8_t par[NTRK + 1][NTP];          /* (+ the conductor's row: the shared LFO, off) */
static _Alignas(16) uint8_t smem[SYNTH_BYTES];
static synth_t *S = (synth_t *)smem;
static float L[N], R[N], S1[N], S2[N];

static void setup(void)
{
    int t, v;
    for (t = 0; t < NTRK; t++)
        sound_default(par[t], EG_FLORA);
    memset(par[NTRK], 0, NTP);
    par[0][TP_LTYPE] = LT_WAVE;   par[0][TP_LSPEED] = 70;  par[0][TP_LAMT] = 100; par[0][TP_LX] = 0; par[0][TP_LX2] = 1;
    par[1][TP_LTYPE] = LT_DRIFT;  par[1][TP_LSPEED] = 40;  par[1][TP_LAMT] = 90;  par[1][TP_LX] = 1; par[1][TP_LX2] = 64;
    par[2][TP_LTYPE] = LT_WOBBLE; par[2][TP_LSPEED] = 80;  par[2][TP_LAMT] = 90;  par[2][TP_LDEST] = 80;
    par[3][TP_LTYPE] = LT_PUMP;   par[3][TP_LSPEED] = 50;  par[3][TP_LAMT] = 100; par[3][TP_LX] = 60;
    par[5][TP_LTYPE] = LT_WAVE;   par[5][TP_LSPEED] = 90;  par[5][TP_LAMT] = 80;  par[5][TP_LX] = 2; par[5][TP_LX2] = 0;
    par[4][TP_DUCK] = 90;
    par[6][TP_DUCK] = 60;
    for (t = 0; t < NTRK; t += 2) {
        par[t][TP_ME(0, ME_TGT)] = 1;
        par[t][TP_ME(0, ME_A)] = 20; par[t][TP_ME(0, ME_D)] = 60; par[t][TP_ME(0, ME_S)] = 80; par[t][TP_ME(0, ME_R)] = 50;
        par[t][TP_ME(0, ME_AMT)] = 100;
    }
    par[1][TP_ME(1, ME_TGT)] = 2; par[1][TP_ME(1, ME_AMT)] = 30;
    par[1][TP_ME(1, ME_A)] = 10;  par[1][TP_ME(1, ME_D)] = 40;
    for (t = 0; t < NTRK; t++) {
        static const uint8_t FX[NTRK][2] = {{EF_CHORUS, EF_OFF}, {EF_DELAY, EF_DRIVE}, {EF_OFF, EF_OFF}, {EF_REVERB, EF_OFF},
                                            {EF_OFF, EF_OFF}, {EF_TAPE, EF_OFF}, {EF_OFF, EF_OFF}, {EF_PHASER, EF_OFF}};
        for (int q = 0; q < 2; q++) {
            par[t][TP_SLOT[q][SL_EF]] = FX[t][q];
            par[t][TP_SLOT[q][SL_MIX]] = FX[t][q] ? 70 : 0;
            par[t][TP_SLOT[q][SL_K1]] = 60;
        }
    }
    synth_init(S, par);
    synth_tempo(S, 124.0f);
    synth_split(S, 2);
    for (v = 0; v < 12; v++)
        synth_note_on(S, v % NTRK, 40 + 3 * v, 100, 0, (uint32_t)v + 1);
}

typedef struct { uint64_t n, sum; } acc_t;
static uint64_t probe_cost;                      /* (what reading the counter itself takes: taken off each call) */
static void add(acc_t *a, uint64_t d) { a->n++; a->sum += d > probe_cost ? d - probe_cost : 0; }
static double mean(const acc_t *a) { return a->n ? (double)a->sum / (double)a->n : 0.0; }

int main(void)
{
    acc_t prep = {0, 0}, prep_s = {0, 0}, ord = {0, 0}, idle = {0, 0}, ready = {0, 0}, join = {0, 0};
    int8_t o[NVOICE];
    int b, no;
    wt_host_init();
    setup();
    {
        uint64_t sum = 0;
        for (b = 0; b < 1000; b++) {
            uint64_t i0 = instr_now();
            sum += instr_now() - i0;
        }
        probe_cost = sum / 1000;
    }
    for (b = 0; b < BLOCKS; b++) {
        uint64_t i0;
        if (b % 8 == 0)
            synth_duck_kick(S, 110);
        if (b % 5 == 0) {                               /* a knob turned: an LFO's speed, a mod envelope's time */
            par[b / 5 % 4][TP_LSPEED] = (uint8_t)(30 + b % 50);
            par[(b / 5) % NTRK][TP_ME(0, ME_D)] = (uint8_t)(40 + b % 60);
        }
        memset(L, 0, sizeof L); memset(R, 0, sizeof R); memset(S1, 0, sizeof S1); memset(S2, 0, sizeof S2);
        i0 = instr_now();
        synth_prepare(S, N);
        if (b >= 20)
            add(&prep, instr_now() - i0);
        i0 = instr_now();
        no = synth_order(S, o);
        if (b >= 20)
            add(&ord, instr_now() - i0);
        i0 = instr_now();
        synth_idle(S, o, no, N);
        if (b >= 20)
            add(&idle, instr_now() - i0);
        i0 = instr_now();
        synth_split_ready(S, N);
        if (b >= 20)
            add(&ready, instr_now() - i0);
        synth_render(S, 0, NVOICE, L, R, S1, S2, N);
        i0 = instr_now();
        synth_bus_join(S, L, R, S1, S2, N);
        if (b >= 20)
            add(&join, instr_now() - i0);
        i0 = instr_now();
        synth_prepare(S, 8);                            /* the stretch a sequencer event cut: eight frames */
        if (b >= 20)
            add(&prep_s, instr_now() - i0);
        synth_render(S, 0, NVOICE, L, R, S1, S2, 8);
    }
    printf("-- the first core's fixed cost of a stretch, instructions a call\n");
    printf("  synth_prepare (n=%d)    %8.0f\n", N, mean(&prep));
    printf("  synth_prepare (n=8)     %8.0f\n", mean(&prep_s));
    printf("  synth_order             %8.0f\n", mean(&ord));
    printf("  synth_idle              %8.0f\n", mean(&idle));
    printf("  synth_split_ready       %8.0f\n", mean(&ready));
    printf("  synth_bus_join (n=%d)   %8.0f\n", N, mean(&join));
    return 0;
}
