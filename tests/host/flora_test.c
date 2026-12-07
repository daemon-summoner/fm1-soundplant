/* SPDX-License-Identifier: MPL-2.0 */
/* Comprehensive unit test & benchmark for SoundPlant's unified EG_FLORA modular synth engine. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "synth.h"
#include "efx.h"
#include "sample.h"
#include "presets_full.h"

static uint8_t wt_buf[WT_NTABLE * WT_NFRAME * WT_N];
static const uint8_t *wt_get(uint32_t *len) { *len = sizeof wt_buf; return wt_buf; }

static uint8_t par[NTRK + 1][NTP];
static _Alignas(16) uint8_t smem[SYNTH_BYTES];
static synth_t *S = (synth_t *)smem;
static int bad;
extern int synth_sizeof(void);

static void check(const char *what, int ok)
{
    printf("  %-68s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}

static void init_fresh(void)
{
    for (int t = 0; t <= NTRK; t++)
        sound_default(par[t], EG_FLORA);
    memset(efx_pool, 0, sizeof efx_pool);
    efx_send_used = (efx_mask_t){{0}};
    synth_init(S, par);
    synth_tempo(S, 120.0f);
}

static void render_blocks(int nb, float *peak, float *rms, int *nans, float *lr_diff)
{
    static float l[256], r[256], s1[256], s2[256];
    double sum = 0.0, diff = 0.0;
    float pk = 0.0f;
    int nan_c = 0;
    for (int b = 0; b < nb; b++) {
        memset(l, 0, sizeof l);
        memset(r, 0, sizeof r);
        memset(s1, 0, sizeof s1);
        memset(s2, 0, sizeof s2);
        synth_prepare(S, 256);
        synth_render(S, 0, NVOICE, l, r, s1, s2, 256);
        for (int i = 0; i < 256; i++) {
            if (!isfinite(l[i]) || !isfinite(r[i]) || !isfinite(s1[i]) || !isfinite(s2[i]))
                nan_c++;
            float al = fabsf(l[i]), ar = fabsf(r[i]);
            if (al > pk) pk = al;
            if (ar > pk) pk = ar;
            sum += (double)l[i] * (double)l[i] + (double)r[i] * (double)r[i];
            diff += fabs((double)l[i] - (double)r[i]);
        }
    }
    *peak = pk;
    *rms = (float)sqrt(sum / (double)(nb * 256 * 2));
    *nans = nan_c;
    if (lr_diff) *lr_diff = (float)(diff / (double)(nb * 256));
}

/* a voice of 3 + un + (gen 2) + (sub) units: synth_voice_cost's host estimate of an analog patch */
static void patch_units(int trk, int un, int g2, int sub)
{
    par[trk][TP_E1] = FL_ANALOG;
    par[trk][TP_E4] = (uint8_t)un;
    par[trk][TP_O2WAVE] = (uint8_t)(g2 ? FG2_ANALOG : FG2_OFF);
    par[trk][TP_X2] = (uint8_t)(g2 ? 64 : 0);
    par[trk][TP_X3] = (uint8_t)(sub ? 64 : 0);
    par[trk][TP_R] = 0;
}

/* n notes, alternately on tracks 0 and 1 (a track takes at most NVOICE_TRK): the voices that sound */
static int play_notes(int n)
{
    for (int k = 0; k < n; k++)
        synth_note_on(S, k & 1, 40 + k, 100, 0, (uint32_t)k + 1);
    return synth_voices_used(S);
}

int main(void)
{
    FILE *f = fopen("build/gen/wavetables.bin", "rb");
    if (!f || fread(wt_buf, 1, sizeof wt_buf, f) != sizeof wt_buf) {
        fprintf(stderr, "missing build/gen/wavetables.bin\n");
        return 1;
    }
    fclose(f);
    wt_res_get = wt_get;

    printf("EG_FLORA synth tests (sizeof synth = %d / %d B)\n", synth_sizeof(), SYNTH_BYTES);
    check("sizeof(synth_t) fits in SYNTH_BYTES", synth_sizeof() <= SYNTH_BYTES);

    /* 1. Every Gen 1 source produces clean audio with zero NaNs */
    for (int src = 0; src < NFL_SRC; src++) {
        init_fresh();
        par[0][TP_E1] = (uint8_t)src;
        if (src == FL_ANALOG) { par[0][TP_E2] = 64; par[0][TP_E3] = 48; par[0][TP_E4] = 5; par[0][TP_X4] = 90; }
        if (src == FL_WT)     { par[0][TP_E2] = 3;  par[0][TP_E3] = 64; par[0][TP_E4] = 80; par[0][TP_X4] = 80; }
        if (src == FL_FM)     { par[0][TP_E2] = 3;  par[0][TP_E3] = 72; par[0][TP_E4] = 96; par[0][TP_X4] = 64; }
        if (src == FL_CHORD)  { par[0][TP_E2] = 3;  par[0][TP_E3] = 64; par[0][TP_E4] = 64; par[0][TP_X4] = 96; }
        if (src == FL_MODAL)  { par[0][TP_E2] = 0;  par[0][TP_E3] = 72; par[0][TP_E4] = 32; par[0][TP_X4] = 80; }
        if (src == FL_SAMPLE) { par[0][TP_E2] = 5;  par[0][TP_E3] = 0;  par[0][TP_E4] = FSM_LOOP; }
        synth_note_on(S, 0, 60, 110, 0, 1);
        float pk, rms, lrd;
        int nans;
        render_blocks(40, &pk, &rms, &nans, &lrd);
        char msg[80];
        snprintf(msg, sizeof msg, "Gen 1 source %-10s audible (rms=%.3f pk=%.3f lrd=%.3f)", FL_SRC_N[src], (double)rms, (double)pk, (double)lrd);
        check(msg, nans == 0 && rms > 0.01f && pk < 3.0f);
    }

    /* 2. All 6 FL_MODAL materials */
    for (int mat = 0; mat < NFL_MAT; mat++) {
        init_fresh();
        par[0][TP_E1] = FL_MODAL;
        par[0][TP_E2] = (uint8_t)mat;
        par[0][TP_E3] = 80;
        par[0][TP_E4] = 30;
        par[0][TP_X4] = 80;
        synth_note_on(S, 0, 57, 115, 0, 1);
        float pk, rms, lrd;
        int nans;
        render_blocks(30, &pk, &rms, &nans, &lrd);
        char msg[80];
        snprintf(msg, sizeof msg, "FL_MODAL material %d audible (rms=%.3f pk=%.3f)", mat, (double)rms, (double)pk);
        check(msg, nans == 0 && rms > 0.005f && pk < 3.0f);
    }

    /* 3. All 6 FL_SAMPLE modes (including slice 8, slice 16, grain) */
    for (int mode = 0; mode < NFSM; mode++) {
        init_fresh();
        par[0][TP_E1] = FL_SAMPLE;
        par[0][TP_E2] = 5; /* piano */
        par[0][TP_E3] = (mode == FSM_SLICE8 || mode == FSM_SLICE16) ? 64 : 16;
        par[0][TP_E4] = (uint8_t)mode;
        par[0][TP_X4] = 80;
        synth_note_on(S, 0, 60, 110, 0, 1);
        float pk, rms;
        int nans;
        render_blocks(25, &pk, &rms, &nans, 0);
        char msg[80];
        snprintf(msg, sizeof msg, "FL_SAMPLE mode %d audible (rms=%.3f pk=%.3f)", mode, (double)rms, (double)pk);
        check(msg, nans == 0 && rms > 0.005f && pk < 3.0f);
    }

    /* a grain cloud's two grains each keep their own decoded window: sharing one made every 16-sample slice decode
     * a window again from its checkpoint (the two cost twice what an analog voice does) */
    {
        init_fresh();
        par[0][TP_E1] = FL_SAMPLE;
        par[0][TP_E2] = 5;
        par[0][TP_E3] = 16;
        par[0][TP_E4] = FSM_GRAIN;
        par[0][TP_X4] = 80;
        synth_note_on(S, 0, 60, 110, 0, 1);
        float pk, rms;
        int nans;
        render_blocks(2, &pk, &rms, &nans, 0);
        uint32_t f0 = smp_fills;
        render_blocks(40, &pk, &rms, &nans, 0);
        char msg[96];
        snprintf(msg, sizeof msg, "grain cloud: %.1f windows decoded per 256-frame block", (double)(smp_fills - f0) / 40.0);
        check(msg, (smp_fills - f0) < 40u * 14u);
    }

    /* 4. All 5 Gen 2 modes + Dedicated Sub + Pre-filter Shaper + Drift */
    for (int g2 = 1; g2 < NFG2; g2++) {
        init_fresh();
        par[0][TP_O2WAVE] = (uint8_t)g2;
        par[0][TP_X1] = 71; /* +7 st */
        par[0][TP_O2SHAPE] = 64;
        par[0][TP_X2] = 96;
        par[0][TP_X3] = 80; /* dedicated sub */
        par[0][TP_KSYNC] = 100; /* wavefolder */
        par[0][TP_KANALOG] = 64; /* organic drift */
        synth_note_on(S, 0, 48, 115, 0, 1);
        float pk, rms;
        int nans;
        render_blocks(30, &pk, &rms, &nans, 0);
        char msg[80];
        snprintf(msg, sizeof msg, "Gen 2 %-8s + Sub + Wavefolder + Drift (rms=%.3f pk=%.3f)", FG2_N[g2], (double)rms, (double)pk);
        check(msg, nans == 0 && rms > 0.02f && pk < 3.5f);
    }

    /* 4b. FG2_CHIP 4 sub-modes (NES tri, GB pulse, SID LFSR, 4-bit quantizer) & Prophet Hard Sync */
    {
        static const uint8_t chip_sh[4] = {12, 40, 78, 114};
        for (int m = 0; m < 4; m++) {
            init_fresh();
            par[0][TP_O2WAVE] = FG2_CHIP;
            par[0][TP_O2SHAPE] = chip_sh[m];
            par[0][TP_X1] = 64;
            par[0][TP_X2] = 108;
            par[0][TP_X4] = 80; /* stereo */
            synth_note_on(S, 0, 57, 115, 0, 1);
            float pk, rms;
            int nans;
            render_blocks(25, &pk, &rms, &nans, 0);
            char msg[80];
            snprintf(msg, sizeof msg, "FG2_CHIP sub-mode %d (shape=%u) clean (rms=%.3f pk=%.3f)", m, chip_sh[m], (double)rms, (double)pk);
            check(msg, nans == 0 && rms > 0.02f && pk < 3.5f);
        }
        init_fresh();
        par[0][TP_O2WAVE] = FG2_XMOD;
        par[0][TP_O2SHAPE] = 112; /* Prophet-5 Hard Sync */
        par[0][TP_X1] = 71;
        par[0][TP_X2] = 96;
        par[0][TP_KSWEEP] = 116;
        par[0][TP_KCROSS] = FMD_GEN2;
        synth_note_on(S, 0, 52, 115, 0, 1);
        float pk, rms;
        int nans;
        render_blocks(30, &pk, &rms, &nans, 0);
        check("FG2_XMOD Prophet Hard Sync sweep clean", nans == 0 && rms > 0.02f && pk < 3.5f);
    }

    /* 5. All Filter Types including FT_ACID (mono and stereo) */
    for (int ft = 0; ft < NFT; ft++) {
        init_fresh();
        par[0][TP_FTYPE] = (uint8_t)ft;
        par[0][TP_CUT] = 56;
        par[0][TP_RES] = 92;
        par[0][TP_FENV] = 110;
        par[0][TP_E4] = 3;
        par[0][TP_X4] = 80;
        synth_note_on(S, 0, 45, 115, 0, 1);
        float pk, rms;
        int nans;
        render_blocks(30, &pk, &rms, &nans, 0);
        char msg[80];
        snprintf(msg, sizeof msg, "Filter type %d resonant sweep clean (rms=%.3f pk=%.3f)", ft, (double)rms, (double)pk);
        check(msg, nans == 0 && rms > 0.005f && pk < 4.0f);
    }

    /* 6. Bipolar Env>Mod across all 4 destinations */
    for (int dst = 0; dst < NFMD; dst++) {
        init_fresh();
        par[0][TP_E1] = dst == FMD_TIMBRE ? FL_WT : FL_ANALOG;
        par[0][TP_O2WAVE] = FG2_XMOD;
        par[0][TP_X2] = 32;
        par[0][TP_KSWEEP] = 120;
        par[0][TP_KCROSS] = (uint8_t)dst;
        synth_note_on(S, 0, 60, 115, 0, 1);
        float pk, rms;
        int nans;
        render_blocks(25, &pk, &rms, &nans, 0);
        char msg[80];
        snprintf(msg, sizeof msg, "Env>Mod dest %d clean (rms=%.3f pk=%.3f)", dst, (double)rms, (double)pk);
        check(msg, nans == 0 && rms > 0.01f && pk < 3.5f);
    }

    /* 7. All factory presets decode bit-exact and render cleanly */
    {
        int dec_ok = 1, snd_ok = 1;
        for (int k = 0; k < NPRESETS; k++) {
            uint8_t p[NTP];
            sound_default(p, EG_FLORA);
            preset_sound_at(p, k);
            for (int i = 0; i < PS_N; i++) {
                int idx = i < NTP_SOUND ? i : PS_X[i - NTP_SOUND];
                if (p[idx] != PRESET_FULL[k][i])
                    dec_ok = 0;
            }
            if (p[TP_E1] == FL_SAMPLE && !smp_get(p[TP_E2]))
                continue; /* skip external bank break if not loaded */
            init_fresh();
            memcpy(par[0], p, NTP);
            synth_note_on(S, 0, 60, 110, 0, 1);
            float pk, rms;
            int nans;
            render_blocks(20, &pk, &rms, &nans, 0);
            if (nans || rms < 0.001f || pk > 5.0f) {
                printf("    preset %s failed: rms=%.4f pk=%.4f nans=%d\n", PRESETS[k].name, (double)rms, (double)pk, nans);
                snd_ok = 0;
            }
        }
        check("all factory presets unpack bit-identically to PRESET_FULL", dec_ok);
        check("all factory presets render cleanly (audible, zero NaNs)", snd_ok);
    }

    /* 8. Split-core determinism (0..8 + 8..16 == 0..16 bit-exact) */
    {
        static float l0[256], r0[256], s10[256], s20[256];
        static float l1[256], r1[256], s11[256], s21[256];
        init_fresh();
        par[0][TP_E1] = FL_ANALOG; par[0][TP_E4] = 5; par[0][TP_X4] = 90;
        synth_note_on(S, 0, 48, 100, 0, 1);
        synth_note_on(S, 0, 55, 100, 0, 2);
        synth_note_on(S, 0, 60, 100, 0, 3);
        memset(l0, 0, sizeof l0); memset(r0, 0, sizeof r0); memset(s10, 0, sizeof s10); memset(s20, 0, sizeof s20);
        synth_prepare(S, 256);
        synth_render(S, 0, NVOICE, l0, r0, s10, s20, 256);

        init_fresh();
        par[0][TP_E1] = FL_ANALOG; par[0][TP_E4] = 5; par[0][TP_X4] = 90;
        synth_note_on(S, 0, 48, 100, 0, 1);
        synth_note_on(S, 0, 55, 100, 0, 2);
        synth_note_on(S, 0, 60, 100, 0, 3);
        memset(l1, 0, sizeof l1); memset(r1, 0, sizeof r1); memset(s11, 0, sizeof s11); memset(s21, 0, sizeof s21);
        synth_prepare(S, 256);
        synth_render(S, 0, 8, l1, r1, s11, s21, 256);
        synth_render(S, 8, NVOICE, l1, r1, s11, s21, 256);

        int eq = !memcmp(l0, l1, sizeof l0) && !memcmp(r0, r1, sizeof r0);
        check("dual-core voice split (0..8 + 8..16) bit-exact with single-core", eq);
    }

    /* 9. Voice-reuse regression: FL_SAMPLE (long sample) -> FL_ANALOG must never leak end-frame into synth_voice_cost */
    {
        int bowl = 0, max_cost_pre = 0, max_cost_post = 0, nans = 0;
        float pk = 0.0f, rms = 0.0f;
        uint32_t max_len = 0;
        for (int i = 0; i < smp_factory(); i++) {
            const smp_t *sm = smp_get(i);
            if (sm && sm->n > max_len) { max_len = sm->n; bowl = i; }
        }
        init_fresh();
        par[0][TP_E1] = FL_SAMPLE;
        par[0][TP_E2] = (uint8_t)bowl;
        par[0][TP_E3] = 0;
        par[0][TP_E4] = FSM_ONESHOT;
        par[0][TP_A] = 0;
        par[0][TP_R] = 0;
        synth_note_on(S, 0, 60, 110, 0, 1);
        render_blocks(4, &pk, &rms, &nans, 0);
        synth_note_off(S, 0, 1);
        for (int b = 0; b < 40 && synth_sounding(S, 0, NVOICE); b++)
            render_blocks(1, &pk, &rms, &nans, 0);
        /* Reuse the same voice slot immediately for FL_ANALOG (unison 3) and inspect cost BEFORE rendering */
        sound_default(par[0], EG_FLORA);
        par[0][TP_E1] = FL_ANALOG;
        par[0][TP_E4] = 3;
        synth_note_on(S, 0, 60, 110, 0, 2);
        for (int vi = 0; vi < NVOICE; vi++) {
            int c = synth_voice_cost(S, vi);
            if (c > max_cost_pre) max_cost_pre = c;
        }
        render_blocks(8, &pk, &rms, &nans, 0);
        for (int vi = 0; vi < NVOICE; vi++) {
            int c = synth_voice_cost(S, vi);
            if (c > max_cost_post) max_cost_post = c;
        }
        char msg[112];
        snprintf(msg, sizeof msg, "FL_SAMPLE(%u frames) -> FL_ANALOG voice-reuse cost bounded (%d / %d)",
                 max_len, max_cost_pre, max_cost_post);
        check(msg, max_len > 10000 && nans == 0 && max_cost_pre >= 4 && max_cost_pre <= 12 &&
                   max_cost_post >= 4 && max_cost_post <= 12);
    }

    /* 10. 8-track full-engine polyphonic soak & voice-stealing stress across all 6 FL_* sources */
    {
        static const uint8_t src_for[8] = {FL_ANALOG, FL_WT, FL_FM, FL_CHORD, FL_MODAL, FL_SAMPLE, FL_ANALOG, FL_WT};
        static const uint8_t ins_for[8] = {EF_DRIVE, EF_TAPE, EF_TILT, EF_AUTOWAH, EF_RAT, EF_OFF, EF_DRIVE, EF_TILT};
        int nans = 0, worst_cost = 0, total_nans = 0;
        float worst_pk = 0.0f;
        init_fresh();
        for (int t = 0; t < NTRK; t++) {
            par[t][TP_E1] = src_for[t];
            par[t][TP_E2] = (uint8_t)(t == 5 ? 5 : (t % 4));
            par[t][TP_E3] = 64;
            par[t][TP_E4] = (uint8_t)(t == 5 ? FSM_LOOP : (t == 0 ? 5 : 48));
            par[t][TP_O2WAVE] = (uint8_t)(1 + (t % (NFG2 - 1)));
            par[t][TP_X2] = 72;
            par[t][TP_X3] = 48;
            par[t][TP_X4] = 80;
            par[t][TP_S1TYPE] = ins_for[t];
            par[t][TP_S1MIX] = ins_for[t] ? 70 : 0;
            par[t][TP_A] = 4;
            par[t][TP_R] = 28;
        }
        for (int step = 0; step < 32; step++) {
            int t = step & 7;
            int note = 36 + ((step * 7) % 36);
            synth_note_on(S, t, note, 108, 0, step + 1);
            if (step >= 3)
                synth_note_off(S, (step - 3) & 7, step - 2);
            /* Sweep filter cutoff & timbre live while playing */
            par[t][TP_CUT] = (uint8_t)(24 + ((step * 19) % 100));
            par[t][TP_RES] = (uint8_t)(20 + ((step * 23) % 80));
            for (int vi = 0; vi < NVOICE; vi++) {
                int c = synth_voice_cost(S, vi);
                if (c > worst_cost) worst_cost = c;
            }
            float pk, rms;
            render_blocks(5, &pk, &rms, &nans, 0);
            total_nans += nans;
            if (pk > worst_pk) worst_pk = pk;
        }
        synth_all_off(S, -1);
        for (int b = 0; b < 400 && synth_sounding(S, 0, NVOICE); b++) {
            float pk, rms;
            render_blocks(1, &pk, &rms, &nans, 0);
            total_nans += nans;
        }
        int still_on = synth_sounding(S, 0, NVOICE);
        char msg[112];
        snprintf(msg, sizeof msg, "8-track soak & voice stealing: finite, pk=%.2f, max_cost=%d, silence=%d",
                 (double)worst_pk, worst_cost, !still_on);
        check(msg, total_nans == 0 && worst_pk > 0.05f && worst_pk < 8.0f && worst_cost <= 16 && !still_on);
    }

    /* 11. Phase 1 DSP upgrades: FT_FORMANT vowels, TP_FL_PENV transient pitch drop, TP_FL_VEL, TP_DUCK, TP_TILT */
    {
        /* FT_FORMANT across vowels A-E-I-O-U (mono & stereo) */
        int f_ok = 1;
        for (int v = 0; v < 5; v++) {
            init_fresh();
            par[0][TP_FTYPE] = FT_FORMANT;
            par[0][TP_CUT] = (uint8_t)(v * 31);
            par[0][TP_RES] = 96;
            par[0][TP_X4] = v & 1 ? 80 : 0;
            synth_note_on(S, 0, 48, 110, 0, 1);
            float pk, rms; int nans;
            render_blocks(25, &pk, &rms, &nans, 0);
            if (nans || rms < 0.005f || pk > 3.5f) f_ok = 0;
        }
        check("FT_FORMANT 5-vowel filter (mono & stereo) audible & finite", f_ok);

        /* TP_FL_PENV: attack pitch envelope changes early waveform vs penv=0 */
        float l_off[256], l_on[256], r0[256], s10[256], s20[256];
        init_fresh();
        par[0][TP_A] = 0; par[0][TP_CUT] = 127; par[0][TP_FL_PENV] = 0;
        synth_note_on(S, 0, 48, 110, 0, 1);
        memset(l_off, 0, sizeof l_off); memset(r0, 0, sizeof r0); memset(s10, 0, sizeof s10); memset(s20, 0, sizeof s20);
        synth_prepare(S, 256); synth_render(S, 0, NVOICE, l_off, r0, s10, s20, 256);

        init_fresh();
        par[0][TP_A] = 0; par[0][TP_CUT] = 127; par[0][TP_FL_PENV] = 100;
        synth_note_on(S, 0, 48, 110, 0, 1);
        memset(l_on, 0, sizeof l_on); memset(r0, 0, sizeof r0); memset(s10, 0, sizeof s10); memset(s20, 0, sizeof s20);
        synth_prepare(S, 256); synth_render(S, 0, NVOICE, l_on, r0, s10, s20, 256);
        float penv_diff = 0.0f;
        for (int i = 0; i < 256; i++) penv_diff += fabsf(l_on[i] - l_off[i]);
        check("TP_FL_PENV transient pitch drop audibly shapes attack", penv_diff > 5.0f);

        /* TP_FL_VEL: soft vs loud note opens filter when vel sens > 0 */
        float pk_lo, rms_lo, pk_hi, rms_hi; int n1, n2;
        init_fresh();
        par[0][TP_CUT] = 44; par[0][TP_FL_VEL] = 120;
        synth_note_on(S, 0, 48, 28, 0, 1);
        render_blocks(20, &pk_lo, &rms_lo, &n1, 0);
        init_fresh();
        par[0][TP_CUT] = 44; par[0][TP_FL_VEL] = 120;
        synth_note_on(S, 0, 48, 124, 0, 1);
        render_blocks(20, &pk_hi, &rms_hi, &n2, 0);
        check("TP_FL_VEL velocity sensitivity scales filter/timbre cleanly", n1 == 0 && n2 == 0 && rms_hi > rms_lo * 2.5f);

        /* TP_DUCK: synth_duck_kick ducks track even with LFO off */
        float rms_dry, rms_duck, pk_d; int nd;
        init_fresh();
        par[0][TP_A] = 0; par[0][TP_S] = 127; par[0][TP_LTYPE] = LT_OFF; par[0][TP_DUCK] = 120;
        synth_note_on(S, 0, 48, 110, 0, 1);
        render_blocks(10, &pk_d, &rms_dry, &nd, 0);
        synth_duck_kick(S, 127);
        render_blocks(4, &pk_d, &rms_duck, &nd, 0);
        check("TP_DUCK per-track kick sidechain ducks cleanly (LFO free)", nd == 0 && rms_duck < rms_dry * 0.55f);

        /* TP_TILT: 0 and 64 are bit-identical flat bypass; warm (16) and bright (112) differ cleanly */
        float rms_flat, rms_warm, rms_bright, pk_t; int nt = 0, nt2 = 0;
        init_fresh();
        par[0][TP_A] = 0; par[0][TP_S] = 127; par[0][TP_CUT] = 120; par[0][TP_TILT] = 0;
        synth_note_on(S, 0, 60, 110, 0, 1);
        render_blocks(15, &pk_t, &rms_flat, &nt, 0);
        init_fresh();
        par[0][TP_A] = 0; par[0][TP_S] = 127; par[0][TP_CUT] = 120; par[0][TP_TILT] = 116;
        synth_note_on(S, 0, 60, 110, 0, 1);
        render_blocks(15, &pk_t, &rms_bright, &nt2, 0);
        init_fresh();
        par[0][TP_A] = 0; par[0][TP_S] = 127; par[0][TP_CUT] = 120; par[0][TP_TILT] = 12;
        synth_note_on(S, 0, 60, 110, 0, 1);
        render_blocks(15, &pk_t, &rms_warm, &nt, 0);
        check("TP_TILT per-track Baxandall tilt EQ finite & shapes spectrum",
              nt == 0 && nt2 == 0 && rms_flat > 0.02f && fabsf(rms_bright - rms_warm) > 0.005f);
    }

    /* the analog unison budget: the notes a track holds share it, and each keeps the count it started with */
    {
        static const int CH[6] = {48, 55, 60, 64, 67, 72}, WANT[6] = {7, 7, 5, 5, 5, 3};
        float pk, rms;
        int nans, ok = 1, knob_wins = 1, frozen = 1, sevens = 0;
        for (int k = 1; k <= 6; k++) {
            int n = 0;
            init_fresh();
            par[0][TP_E1] = FL_ANALOG; par[0][TP_E4] = 7; par[0][TP_X2] = 0; par[0][TP_X3] = 0;
            for (int j = 0; j < k; j++)
                synth_note_on(S, 0, CH[j], 100, 0, (uint32_t)j + 1);
            render_blocks(2, &pk, &rms, &nans, 0);
            for (int i = 0; i < NVOICE; i++)
                if (synth_voice_cost(S, i)) {
                    n++;
                    ok &= synth_voice_cost(S, i) == 3 + WANT[k - 1];
                }
            ok &= n == k;
        }
        check("analog unison: 1-2 held notes keep the knob's 7, 3-5 share 5 each, 6 get 3, a chord's notes alike", ok);
        init_fresh();
        par[0][TP_E1] = FL_ANALOG; par[0][TP_E4] = 3; par[0][TP_X2] = 0; par[0][TP_X3] = 0;
        for (int j = 0; j < 6; j++)
            synth_note_on(S, 0, CH[j], 100, 0, (uint32_t)j + 1);
        render_blocks(2, &pk, &rms, &nans, 0);
        for (int i = 0; i < 6; i++)
            knob_wins &= synth_voice_cost(S, i) == 3 + 3;
        init_fresh();
        par[0][TP_E1] = FL_ANALOG; par[0][TP_E4] = 4; par[0][TP_X2] = 0; par[0][TP_X3] = 0;
        for (int j = 0; j < 4; j++)
            synth_note_on(S, 0, CH[j], 100, 0, (uint32_t)j + 1);
        render_blocks(2, &pk, &rms, &nans, 0);
        for (int i = 0; i < 4; i++)
            knob_wins &= synth_voice_cost(S, i) == 3 + 4;
        check("analog unison: a knob under the budget's count still wins (3 of 6 notes, 4 of 4)", knob_wins);
        init_fresh();
        par[0][TP_E1] = FL_ANALOG; par[0][TP_E4] = 7; par[0][TP_X2] = 0; par[0][TP_X3] = 0; par[0][TP_R] = 100;
        for (int j = 0; j < 4; j++)
            synth_note_on(S, 0, CH[j], 100, 0, (uint32_t)j + 1);
        render_blocks(2, &pk, &rms, &nans, 0);
        for (int j = 2; j <= 4; j++)
            synth_note_off(S, 0, (uint32_t)j);
        render_blocks(4, &pk, &rms, &nans, 0);
        frozen &= synth_voice_cost(S, 0) == 3 + 5;
        synth_note_on(S, 0, 76, 100, 0, 5);
        render_blocks(2, &pk, &rms, &nans, 0);
        for (int i = 0; i < NVOICE; i++)
            sevens += synth_voice_cost(S, i) == 3 + 7;
        frozen &= synth_voice_cost(S, 0) == 3 + 5 && sevens == 1;
        check("analog unison: a held note keeps its count as the chord thins; a new note starts with the thinner chord's", frozen);
    }

    /* 12. synth_limit is a cost budget: a note plays while the sounding voices' cost stays within it */
    {
        const int budget = 4 * SY_VOICE_UNITS;
        float pk, rms;
        int nans, light, heavy, typical, lone, free_pool, resound, held, tail;

        init_fresh();
        patch_units(0, 1, 0, 1);                         /* 5 units: one saw and a sub */
        patch_units(1, 1, 0, 1);
        synth_limit(S, budget);
        light = play_notes(8);
        init_fresh();
        patch_units(0, 5, 1, 1);                         /* 10 units: five saws, gen 2 and a sub */
        patch_units(1, 5, 1, 1);
        synth_limit(S, budget);
        heavy = play_notes(8);
        init_fresh();
        patch_units(0, 2, 1, 1);                         /* 7 units: SY_VOICE_UNITS, the cap's "typical voice" */
        patch_units(1, 2, 1, 1);
        synth_limit(S, budget);
        typical = play_notes(8);
        init_fresh();
        patch_units(0, 5, 1, 1);
        patch_units(1, 5, 1, 1);
        synth_limit(S, 1);
        lone = play_notes(3);
        init_fresh();
        patch_units(0, 5, 1, 1);
        patch_units(1, 5, 1, 1);
        synth_limit(S, SY_NO_LIMIT);
        free_pool = play_notes(12);
        init_fresh();
        patch_units(0, 1, 0, 1);
        patch_units(1, 1, 0, 1);
        synth_limit(S, budget);
        patch_units(0, 5, 1, 1);                         /* the sound changes under the budget: the next block's start prices it */
        patch_units(1, 5, 1, 1);
        render_blocks(1, &pk, &rms, &nans, 0);
        resound = play_notes(8);
        char msg[112];
        snprintf(msg, sizeof msg, "cost budget %d: light %d, heavy %d, typical %d voices (a new sound: %d); a lone one plays (%d); none: %d",
                 budget, light, heavy, typical, resound, lone, free_pool);
        check(msg, light == 5 && heavy == 2 && typical == 4 && resound == 2 && lone == 1 && free_pool == 12);

        init_fresh();
        patch_units(0, 5, 1, 1);
        for (int k = 0; k < 6; k++)
            synth_note_on(S, 0, 40 + k, 100, 0, (uint32_t)k + 1);
        synth_limit(S, 40);
        held = synth_held(S);
        render_blocks(40, &pk, &rms, &nans, 0);
        check("a budget under the held notes' cost lets the two newest go (60 units to 40), the oldest four stay",
              held == 4 && synth_voices_used(S) == 4 && synth_sounding(S, 0, 4) && !synth_sounding(S, 4, NVOICE) && nans == 0);
        synth_limit(S, 5);
        render_blocks(40, &pk, &rms, &nans, 0);
        tail = synth_voices_used(S);
        check("however small the budget, the oldest held note keeps sounding", tail == 1 && synth_sounding(S, 0, 1));
        synth_limit(S, SY_NO_LIMIT);
        render_blocks(4, &pk, &rms, &nans, 0);
        check("lifting the budget lets nothing go", synth_voices_used(S) == 1 && play_notes(4) == 5);
    }

    printf("%s\n", bad ? "FLORA TESTS FAILED" : "flora tests passed");
    return bad ? 1 : 0;
}
