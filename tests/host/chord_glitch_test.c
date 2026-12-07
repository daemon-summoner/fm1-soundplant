/* SPDX-License-Identifier: MPL-2.0 */
/* Comprehensive unit test for SoundPlant's Chord Studio (Split Keyboard + Hold-to-Embellish +
 * Scaler-2 Voice-Leading + Orb Chord-Tone Gravity + Clocked Perform Articulations)
 * and Glitch Lab (24-Key Combo-Stackable MIDI Glitch/Stutter Engine + Reverse Buffer + Bake). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "seq.h"

#define L16 ((uint32_t)(SEQ_FS * 60 / 120 / 4))

static patterns_t P;
uint32_t pat_lock(void) { return 0; }   /* (pattern.c's page lock: no interrupt here) */
void pat_unlock(uint32_t f) { (void)f; }
static step_t *stw(int t, int p, int i) { return pat_stw(&P, &P.pat[t][p], i); }
static const step_t *stq(int t, int p, int i) { return pat_st(&P, &P.pat[t][p], i); }
static uint8_t par[NALLTRK][NTP];
static seq_t S;
static int bad;

enum { E_ON, E_OFF, E_DRUM, E_BEND, E_MIDI };
typedef struct { uint32_t t; int kind, trk, a, b; } ev_t;
static ev_t ev[8192];
static int nev;
static uint32_t now_s;

static void add_ev(int kind, int trk, int a, int b)
{
    if (nev < (int)(sizeof ev / sizeof ev[0]))
        ev[nev++] = (ev_t){now_s, kind, trk, a, b};
}
static void s_on(void *x, int trk, int note, int vel, int g, uint32_t tag)
{
    (void)x; (void)g; (void)tag;
    add_ev(E_ON, trk, note, vel);
}
static void s_off(void *x, int trk, uint32_t tag)
{
    (void)x;
    add_ev(E_OFF, trk, (int)(tag & 0x7Fu), 0);
}
static void s_drum(void *x, int trk, int snd, int vel, int semi, int sg, int lt)
{
    (void)x; (void)semi; (void)sg; (void)lt;
    add_ev(E_DRUM, trk, snd, vel);
}
static void s_bend(void *x, int trk, int cents)
{
    (void)x;
    add_ev(E_BEND, trk, cents, 0);
}
static void s_midi(void *x, uint8_t b0, uint8_t b1, uint8_t b2)
{
    (void)x;
    add_ev(E_MIDI, b0, b1, b2);
}
static const seq_sink_t sink = {
    .note_on = s_on, .note_off = s_off, .drum = s_drum, .bend = s_bend, .midi = s_midi,
};

static void check(const char *what, int ok)
{
    printf("  %-68s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}

static void reset(void)
{
    patterns_init(&P);
    memset(par, 0, sizeof par);
    for (int t = 0; t < NTRK; t++) {
        par[t][TP_ENGINE] = t == 0 ? EG_DRUMLINE : EG_FLORA;
        par[t][TP_CUT] = 80;
        par[t][TP_E3] = 64;
        par[t][TP_PAN] = 64;
    }
    seq_init(&S, &P, par);
    S.clock = SEQ_CLK_INTERNAL;
    S.bpm = 120.0f;
    S.brain_key = 0;
    S.brain_scale = 0;
    nev = 0;
    now_s = 0;
}

static void run(uint32_t n)
{
    while (n) {
        uint32_t k = seq_until_event(&S, n);
        now_s += k;
        seq_advance(&S, k, &sink);
        n -= k;
    }
}

static int count_ev(int kind, int trk)
{
    int c = 0;
    for (int i = 0; i < nev; i++)
        if (ev[i].kind == kind && (trk < 0 || ev[i].trk == trk))
            c++;
    return c;
}

int main(void)
{
    printf("SoundPlant Chord Studio & Glitch Lab unit tests\n");

    /* 1. All 16 Chord Banks x 7 Degrees x 5 Complexity levels produce valid ascending chords */
    {
        int all_ok = 1;
        for (int b = 0; b < NCBANK; b++) {
            for (int c = 0; c < NCCOMPLEX; c++) {
                reset();
                P.chord.on = CS_MEL;
                P.chord.bank = (uint8_t)b;
                P.chord.complex = (uint8_t)c;
                for (int d = 0; d < 7; d++) {
                    uint8_t out[6];
                    int n = 0;
                    char nm[16];
                    seq_chord_preview(&S, d, 0, -1, out, &n, nm);
                    if (n < 3 || n > 6 || nm[0] == 0)
                        all_ok = 0;
                    for (int i = 0; i < n; i++) {
                        if (out[i] < 24 || out[i] > 108)
                            all_ok = 0;
                        if (i > 0 && out[i] <= out[i - 1])
                            all_ok = 0;
                    }
                }
            }
        }
        check("chord: all 16 banks x 7 degrees x 5 complexities valid & ascending", all_ok);
    }

    /* 2. Scaler-2 Voice-Leading Lock reduces total pitch movement across I-IV-V-I */
    {
        int jump[2] = {0, 0};
        static const int PROG[4] = {0, 5, 7, 0}; /* white keys w0, w3, w4, w0 (key indices 0, 5, 7, 0) */
        for (int vl = 0; vl < 2; vl++) {
            reset();
            P.chord.on = CS_MEL;
            P.chord.bank = CB_POPPUNK;
            P.chord.complex = CC_7TH;
            P.chord.vlead = (uint8_t)vl;
            int prev_mean = -1;
            for (int i = 0; i < 4; i++) {
                seq_chord_key(&S, PROG[i], 1, 100);
                run(L16 / 4);
                int sum = 0;
                for (int j = 0; j < S.cs.nchord; j++)
                    sum += S.cs.chord_notes[j];
                int mean = S.cs.nchord ? sum / S.cs.nchord : 0;
                if (prev_mean >= 0) {
                    int diff = mean - prev_mean;
                    jump[vl] += diff < 0 ? -diff : diff;
                }
                prev_mean = mean;
                seq_chord_key(&S, PROG[i], 0, 0);
                run(L16 / 4);
            }
        }
        check("chord: Scaler-2 voice-leading lock reduces pitch jump vs root pos", jump[1] < jump[0]);
    }

    /* 3. Left-Hand Hold-to-Embellish: 5 Black Modifiers + BOTH Neighbor Modes (Slash & Chop) */
    {
        reset();
        P.chord.on = CS_MEL;
        P.chord.bank = CB_POPPUNK;
        P.chord.complex = CC_TRIAD;
        P.chord.perform = CP_BLOCK;
        P.chord.vlead = 0;
        P.chord.ch_trk = 2; /* T3 */

        /* Hold I chord (key 0 = w0) */
        seq_chord_key(&S, 0, 1, 100);
        run(L16 / 4);
        int base_n = S.cs.nchord;
        uint8_t base_notes[6];
        memcpy(base_notes, S.cs.chord_notes, 6);

        /* +Color (b0 = key 1): adds 9th/11th extension */
        seq_chord_key(&S, 1, 1, 100);
        run(L16 / 4);
        int color_ok = S.cs.nchord > base_n;
        seq_chord_key(&S, 1, 0, 0);
        run(L16 / 4);

        /* Sus2/4 (b1 = key 3): alters 3rd */
        seq_chord_key(&S, 3, 1, 100);
        run(L16 / 4);
        int sus_ok = memcmp(S.cs.chord_notes, base_notes, (size_t)base_n) != 0 && strstr(S.cs.live_name, "sus") != NULL;
        seq_chord_key(&S, 3, 0, 0);
        run(L16 / 4);

        /* Invert Up (b2 = key 6): lowest note rises */
        seq_chord_key(&S, 6, 1, 100);
        run(L16 / 4);
        int inv_ok = S.cs.chord_notes[0] > base_notes[0];
        seq_chord_key(&S, 6, 0, 0);
        run(L16 / 4);

        /* Borrow / Modal Interchange (b3 = key 8): alters chord quality */
        seq_chord_key(&S, 8, 1, 100);
        run(L16 / 4);
        int borrow_ok = memcmp(S.cs.chord_notes, base_notes, (size_t)base_n) != 0;
        seq_chord_key(&S, 8, 0, 0);
        run(L16 / 4);

        /* Re-Strum (b4 = key 10): staggered note onset times */
        nev = 0;
        seq_chord_key(&S, 10, 1, 100);
        run(L16 * 2);
        int strum_t0 = -1, strum_t1 = -1;
        for (int i = 0; i < nev; i++) {
            if (ev[i].kind == E_ON && ev[i].trk == 2) {
                if (strum_t0 < 0) strum_t0 = (int)ev[i].t;
                else if (strum_t1 < 0 && (int)ev[i].t > strum_t0) strum_t1 = (int)ev[i].t;
            }
        }
        int strum_ok = strum_t0 >= 0 && strum_t1 > strum_t0;
        seq_chord_key(&S, 10, 0, 0);
        run(L16 / 4);

        /* Neighbor White Key Mode 1: Slash Bass Walk (CN_SLASH) */
        P.chord.l_nbr = CN_SLASH;
        seq_chord_key(&S, 7, 1, 100); /* press w4 (V) while holding w0 (I) -> I/V */
        run(L16 / 4);
        int slash_bass = S.cs.chord_notes[0];
        int slash_ok = strchr(S.cs.live_name, '/') != NULL && slash_bass < base_notes[0];
        seq_chord_key(&S, 7, 0, 0);
        run(L16 / 4);
        int slash_restored = strchr(S.cs.live_name, '/') == NULL && S.cs.chord_notes[0] == base_notes[0];

        /* Neighbor White Key Mode 2: Rhythm Chop / Re-Hit (CN_CHOP) */
        P.chord.l_nbr = CN_CHOP;
        nev = 0;
        seq_chord_key(&S, 2, 1, 100); /* tap w1 while holding w0 -> rhythmic chord re-hit */
        run(L16 / 4);
        int chop_ons = count_ev(E_ON, 2), chop_deg = S.cs.lh_deg;
        int chop_ok = chop_ons >= base_n && chop_deg == 0;
        seq_chord_key(&S, 2, 0, 0);
        seq_chord_key(&S, 0, 0, 0);
        run(L16 / 4);

        if (!(slash_ok && slash_restored && chop_ok))
            printf("    diag3: slash_ok=%d slash_restored=%d chop_ons=%d base_n=%d chop_deg=%d\n",
                   slash_ok, slash_restored, chop_ons, base_n, chop_deg);
        check("chord: LH 5 black modifiers (+Color, Sus, Invert, Borrow, Strum)",
              color_ok && sus_ok && inv_ok && borrow_ok && strum_ok);
        check("chord: LH neighbor white keys BOTH modes (Slash Bass + Rhythm Chop)",
              slash_ok && slash_restored && chop_ok);
    }

    /* 4. Conductor (AUX_BRAIN) coupling + all 8 Clocked Perform Articulations + clean release */
    {
        reset();
        P.chord.on = CS_MEL;
        P.chord.ch_trk = 2;
        P.chord.brain_lock = 1;
        seq_chord_key(&S, 0, 1, 104); /* I */
        run(L16 / 4);
        int r0 = seq_brain_root(&S);
        seq_chord_key(&S, 0, 0, 0);
        run(L16 / 4);
        seq_chord_key(&S, 5, 1, 104); /* IV */
        run(L16 / 4);
        int r1 = seq_brain_root(&S);
        seq_chord_key(&S, 5, 0, 0);
        run(L16 / 4);
        check("chord: Conductor (AUX_BRAIN) lock updates root live with LH chords", r0 != r1 && S.brain_chord != 0);

        int perf_ok = 1;
        for (int p = 0; p < NCPERFORM; p++) {
            reset();
            P.chord.on = CS_MEL;
            P.chord.ch_trk = 2;
            P.chord.perform = (uint8_t)p;
            seq_start(&S, 1);
            seq_chord_key(&S, 0, 1, 104);
            run(L16 * 16); /* 1 full bar */
            int ons = count_ev(E_ON, 2);
            if (p >= CP_HARP_UP && ons < 4)
                perf_ok = 0;
            if (p < CP_HARP_UP && ons < 3)
                perf_ok = 0;
            seq_chord_key(&S, 0, 0, 0);
            run(L16);
            if (S.cs.nsounding != 0)
                perf_ok = 0;
        }
        check("chord: all 8 clocked Perform articulations fire & release cleanly", perf_ok);
    }

    /* 5. Right-Hand Split: Orb Chord-Tone Gravity + CS_MEL & CS_ARP + 6 Black Embellishers + Negative Case */
    {
        reset();
        P.chord.on = CS_OFF;
        seq_chord_key(&S, 0, 1, 100);
        run(L16);
        check("chord: negative case CS_OFF emits zero notes", count_ev(E_ON, -1) == 0);

        reset();
        P.chord.on = CS_MEL;
        P.chord.bank = CB_POPPUNK;
        P.chord.complex = CC_TRIAD;
        P.chord.perform = CP_BLOCK;
        P.chord.ch_trk = 2;
        P.chord.mel_trk = 3;
        P.chord.gravity = 100;
        seq_chord_key(&S, 0, 1, 100); /* hold C major chord on LH */
        run(L16 / 4);
        uint16_t cmask = 0;
        for (int i = 0; i < S.cs.nchord; i++)
            cmask |= (uint16_t)(1u << (S.cs.chord_notes[i] % 12));
        int grav_ok = 1;
        for (int wi = 0; wi < 8; wi++) {
            int n = seq_chord_rh_note(&S, wi);
            if (!((cmask >> (n % 12)) & 1u))
                grav_ok = 0;
        }
        check("chord: Orb Chord-Tone Gravity (100%) locks RH keys to chord tones", grav_ok);

        /* CS_MEL + RM_HARM (b6=15), RM_OCT (b7=18), RM_TRILL (b5=13), RM_SCOOP (b10=25) */
        nev = 0;
        seq_chord_key(&S, 12, 1, 108); /* RH w7 -> mel_trk (3) */
        run(L16 / 4);
        int base_mel = ev[0].a;
        int split_ok = count_ev(E_ON, 3) == 1 && count_ev(E_ON, 2) == 0;

        /* Harmony 3rd/5th (key 15 = b6) */
        nev = 0;
        seq_chord_key(&S, 15, 1, 100);
        run(L16 / 4);
        int harm_ok = count_ev(E_ON, 3) >= 2;
        seq_chord_key(&S, 15, 0, 0);
        run(L16 / 4);

        /* +Oct Sparkle (key 18 = b7) */
        nev = 0;
        seq_chord_key(&S, 18, 1, 100);
        run(L16 / 4);
        int oct_ok = count_ev(E_ON, 3) >= 1 && ev[nev - 1].a == base_mel + 12;
        seq_chord_key(&S, 18, 0, 0);
        run(L16 / 4);

        /* Trill (key 13 = b5) */
        nev = 0;
        seq_chord_key(&S, 13, 1, 100);
        run(L16 * 3);
        int trill_ok = count_ev(E_ON, 3) >= 4;
        seq_chord_key(&S, 13, 0, 0);
        run(L16 / 4);

        /* Pitch Scoop (key 25 = b10) sends -200 cents and resets to 0 on release */
        nev = 0;
        seq_chord_key(&S, 25, 1, 100);
        run(L16 / 4);
        int scoop_down = 0, scoop_up = 0;
        for (int i = 0; i < nev; i++)
            if (ev[i].kind == E_BEND && ev[i].trk == 3 && ev[i].a == -200)
                scoop_down = 1;
        nev = 0;
        seq_chord_key(&S, 25, 0, 0);
        run(L16 / 4);
        for (int i = 0; i < nev; i++)
            if (ev[i].kind == E_BEND && ev[i].trk == 3 && ev[i].a == 0)
                scoop_up = 1;
        seq_chord_key(&S, 12, 0, 0);
        seq_chord_key(&S, 0, 0, 0);
        run(L16 / 4);

        if (!(split_ok && harm_ok && oct_ok && trill_ok && scoop_down && scoop_up))
            printf("    diag5: split=%d harm=%d oct=%d trill=%d scoop_down=%d scoop_up=%d\n",
                   split_ok, harm_ok, oct_ok, trill_ok, scoop_down, scoop_up);
        check("chord: RH CS_MEL split + Trill + Harmony + Oct + Pitch Scoop reset",
              split_ok && harm_ok && oct_ok && trill_ok && scoop_down && scoop_up);

        /* CS_ARP single-finger chord-aware arp + Speed Surge (b8=20) + Pattern Flip (b9=22) */
        reset();
        P.chord.on = CS_ARP;
        P.chord.ch_trk = 2;
        P.chord.mel_trk = 3;
        P.chord.r_arp_spd = 1; /* 1/16 */
        P.chord.r_arp_pat = 0; /* Up */
        seq_chord_key(&S, 0, 1, 100);
        run(L16 / 4);
        nev = 0;
        seq_chord_key(&S, 12, 1, 108); /* single finger RH arp */
        run(L16 * 4);
        int arp_norm = count_ev(E_ON, 3);
        int n_first = -1, n_second = -1;
        for (int i = 0; i < nev; i++) {
            if (ev[i].kind == E_ON && ev[i].trk == 3) {
                if (n_first < 0) n_first = ev[i].a;
                else if (n_second < 0) n_second = ev[i].a;
            }
        }
        /* Engage Speed Surge (key 20 = b8) -> 2x rate! */
        nev = 0;
        seq_chord_key(&S, 20, 1, 100);
        run(L16 * 4);
        int arp_surge = count_ev(E_ON, 3);
        seq_chord_key(&S, 20, 0, 0);
        /* Engage Pattern Flip (key 22 = b9) -> Down! */
        nev = 0;
        seq_chord_key(&S, 22, 1, 100);
        run(L16 * 4);
        int flip_desc = 0;
        int prev_n = -1;
        for (int i = 0; i < nev; i++) {
            if (ev[i].kind == E_ON && ev[i].trk == 3) {
                if (prev_n >= 0 && ev[i].a < prev_n)
                    flip_desc = 1;
                prev_n = ev[i].a;
            }
        }
        seq_chord_key(&S, 22, 0, 0);
        seq_chord_key(&S, 12, 0, 0);
        seq_chord_key(&S, 0, 0, 0);
        run(L16);
        check("chord: RH CS_ARP single-finger + 2x Surge + Pattern Flip",
              arp_norm >= 3 && n_second > n_first && arp_surge > arp_norm && flip_desc);
    }

    /* 6. Glitch Lab: Reverse MIDI Buffer captures & replays in exact reverse chronological order */
    {
        reset();
        P.glitch.mode = GLM_LAB;
        P.glitch.target = GLT_T2; /* Track 2 (index 1) */
        static const uint8_t SEQ4[4] = {60, 64, 67, 72};
        for (int i = 0; i < 4; i++) {
            stw(1, 0, i)->note[0] = SEQ4[i];
            stw(1, 0, i)->vel = 100;
            stw(1, 0, i)->len = 4;
        }
        seq_start(&S, 1);
        run(L16 * 4 - 20); /* play steps 0..3 -> fills 4-event history ring */
        int captured = S.gl.rev_cnt[1];
        nev = 0;
        seq_glitch_key(&S, GL_REV, 1); /* engage Reverse MIDI Buffer! */
        run(L16 * 4);
        int got[4] = {0, 0, 0, 0}, ng = 0;
        for (int i = 0; i < nev && ng < 4; i++)
            if (ev[i].kind == E_ON && ev[i].trk == 1)
                got[ng++] = ev[i].a;
        seq_glitch_key(&S, GL_REV, 0);
        run(L16);
        check("glitch: Reverse MIDI Buffer captures & replays 72,67,64,60 backwards",
              captured == 4 && ng == 4 && got[0] == 72 && got[1] == 67 && got[2] == 64 && got[3] == 60);
    }

    /* 7. Glitch Lab: Ratchet 1/32, Buzz 1/64, Dead-Stop, Target Isolation */
    {
        reset();
        P.glitch.mode = GLM_LAB;
        P.glitch.target = GLT_T2;
        stw(1, 0, 0)->note[0] = 60; stw(1, 0, 0)->vel = 100; stw(1, 0, 0)->len = 4;
        stw(2, 0, 0)->note[0] = 48; stw(2, 0, 0)->vel = 100; stw(2, 0, 0)->len = 4;
        stw(2, 0, 2)->note[0] = 50; stw(2, 0, 2)->vel = 100; stw(2, 0, 2)->len = 4;
        seq_start(&S, 1);
        run(L16); /* capture initial note on T2 */

        /* Ratchet 1/32 fires 2x per sixteenth on T2 only; T3 untouched */
        nev = 0;
        seq_glitch_key(&S, GL_RATCH32, 1);
        run(L16 * 2);
        int r32_t2 = count_ev(E_ON, 1);
        int r32_t3 = count_ev(E_ON, 2);
        seq_glitch_key(&S, GL_RATCH32, 0);

        /* Buzz 1/64 fires ~4x per sixteenth */
        nev = 0;
        seq_glitch_key(&S, GL_BUZZ64, 1);
        run(L16 * 2);
        int b64_t2 = count_ev(E_ON, 1);
        seq_glitch_key(&S, GL_BUZZ64, 0);

        /* Dead-Stop mutes T2 */
        stw(1, 0, 6)->note[0] = 62; stw(1, 0, 6)->vel = 100; stw(1, 0, 6)->len = 4;
        nev = 0;
        seq_glitch_key(&S, GL_STOP, 1);
        run(L16 * 3);
        int stop_t2 = count_ev(E_ON, 1);
        seq_glitch_key(&S, GL_STOP, 0);

        check("glitch: Ratchet 1/32, Buzz 1/64, Dead-Stop & target scope isolation",
              r32_t2 >= 3 && r32_t3 >= 1 && b64_t2 > r32_t2 && stop_t2 == 0);
    }

    /* 8. Glitch Lab: Combo Stacking (Pitch Up, Tape Stop + MIDI 0xE0 reset, Echo, Swell, Oct Flip) */
    {
        reset();
        P.glitch.mode = GLM_LAB;
        P.glitch.target = GLT_T2;
        P.glitch.stair_mode = 1; /* semitones */
        P.glitch.intensity = 96;
        stw(1, 0, 0)->note[0] = 60; stw(1, 0, 0)->vel = 100; stw(1, 0, 0)->len = 4;
        seq_start(&S, 1);
        run(L16);

        /* Stut 1/16 + Pitch Up + Echo */
        nev = 0;
        seq_glitch_key(&S, GL_STUT16, 1);
        seq_glitch_key(&S, 12 + GM_PITCH_UP, 1);
        seq_glitch_key(&S, 12 + GM_ECHO, 1);
        run(L16 * 4);
        int p0 = -1, p1 = -1, v0 = -1, v1 = -1;
        for (int i = 0; i < nev; i++) {
            if (ev[i].kind == E_ON && ev[i].trk == 1) {
                if (p0 < 0) { p0 = ev[i].a; v0 = ev[i].b; }
                else { p1 = ev[i].a; v1 = ev[i].b; }
            }
        }
        seq_glitch_key(&S, 12 + GM_PITCH_UP, 0);
        seq_glitch_key(&S, 12 + GM_ECHO, 0);

        /* Swell crescendo */
        nev = 0;
        seq_glitch_key(&S, 12 + GM_SWELL, 1);
        run(L16 * 4);
        int sv0 = -1, sv1 = -1;
        for (int i = 0; i < nev; i++) {
            if (ev[i].kind == E_ON && ev[i].trk == 1) {
                if (sv0 < 0) sv0 = ev[i].b;
                else sv1 = ev[i].b;
            }
        }
        seq_glitch_key(&S, 12 + GM_SWELL, 0);

        /* Tape Stop pitch bend + MIDI 0xE0 + clean reset to 0 on release */
        nev = 0;
        seq_glitch_key(&S, 12 + GM_TAPE, 1);
        run(L16 * 3);
        int tape_neg = 0, tape_midi = 0, tape_reset = 0;
        for (int i = 0; i < nev; i++) {
            if (ev[i].kind == E_BEND && ev[i].trk == 1 && ev[i].a < -100) tape_neg = 1;
            if (ev[i].kind == E_MIDI && (ev[i].trk & 0xF0) == 0xE0) tape_midi = 1;
        }
        nev = 0;
        seq_glitch_key(&S, 12 + GM_TAPE, 0);
        seq_glitch_key(&S, GL_STUT16, 0);
        run(L16 / 2);
        for (int i = 0; i < nev; i++)
            if (ev[i].kind == E_BEND && ev[i].trk == 1 && ev[i].a == 0)
                tape_reset = 1;

        check("glitch: combo stack Pitch Up + Echo + Swell + Tape Stop & reset",
              p1 > p0 && v1 < v0 && sv1 > sv0 && tape_neg && tape_midi && tape_reset);
    }

    /* 9. THROW track sequenced Glitch Lab steps (notes 33..56) + Bake-to-Steps */
    {
        reset();
        P.glitch.mode = GLM_LAB;
        P.glitch.target = GLT_T2;
        stw(1, 0, 0)->note[0] = 60; stw(1, 0, 0)->vel = 100; stw(1, 0, 0)->len = 4;
        /* Program THROW (AUX_PUNCH) step 1 with stacked GL_RATCH32 (35) + GM_PITCH_UP (45) */
        stw(AUX_PUNCH, 0, 1)->note[0] = (uint8_t)(GLITCH_NOTE_BASE + GL_RATCH32);
        stw(AUX_PUNCH, 0, 1)->note[1] = (uint8_t)(GLITCH_NOTE_BASE + 12 + GM_PITCH_UP);
        stw(AUX_PUNCH, 0, 1)->len = 8; /* 2 sixteenths */
        stw(AUX_PUNCH, 0, 1)->vel = 100;
        seq_start(&S, 1);
        run(L16);
        nev = 0;
        run(L16); /* mid-step: glitch step (len=8 = 2 sixteenths) is actively firing */
        uint32_t mask_was = seq_glitch_active(&S);
        run(L16 + L16 / 4); /* finish glitch step & verify clean auto-release */
        uint32_t mask_after = seq_glitch_active(&S);
        int seq_hits = count_ev(E_ON, 1);
        int climbs = 0, last_n = -1;
        for (int i = 0; i < nev; i++) {
            if (ev[i].kind == E_ON && ev[i].trk == 1) {
                if (last_n >= 0 && ev[i].a > last_n)
                    climbs = 1;
                last_n = ev[i].a;
            }
        }
        if (!((mask_was & (1u << GL_RATCH32)) != 0 && mask_after == 0 && seq_hits >= 3 && climbs))
            printf("    diag9: mask_was=0x%x mask_after=0x%x seq_hits=%d climbs=%d\n",
                   mask_was, mask_after, seq_hits, climbs);
        check("glitch: THROW sequenced steps (33..56) fire stacked pitched ratchets",
              (mask_was & (1u << GL_RATCH32)) != 0 && mask_after == 0 && seq_hits >= 3 && climbs);

        /* Bake-to-Steps: Reverse + Ratchet + Pitch Up + Tape Stop */
        reset();
        tp_len_set(&P.pat[1][0], 4);
        stw(1, 0, 0)->note[0] = 60; stw(1, 0, 0)->vel = 100; stw(1, 0, 0)->len = 4;
        stw(1, 0, 1)->note[0] = 64; stw(1, 0, 1)->vel = 100; stw(1, 0, 1)->len = 4;
        stw(1, 0, 2)->note[0] = 67; stw(1, 0, 2)->vel = 100; stw(1, 0, 2)->len = 4;
        stw(1, 0, 3)->note[0] = 72; stw(1, 0, 3)->vel = 100; stw(1, 0, 3)->len = 4;
        seq_glitch_bake(&S, 1, 0, 0, (1u << GL_REV));
        int rev_baked = (stq(1, 0, 0)->note[0] == 72 && stq(1, 0, 1)->note[0] == 67 &&
                         stq(1, 0, 2)->note[0] == 64 && stq(1, 0, 3)->note[0] == 60);
        seq_glitch_bake(&S, 1, 0, 0, (1u << GL_RATCH32) | (1u << (12 + GM_PITCH_UP)));
        int comp_baked = (stq(1, 0, 0)->comp == SC_MULTIPLY && stq(1, 0, 0)->comp2 == SC_RAMP_UP);
        check("glitch: seq_glitch_bake permanently bakes Reverse & SC_* components",
              rev_baked && comp_baked);
    }

    /* 10. Chord Progression Generator: all 8 styles x 8 timing patterns, Re-Time, Mutate, Conductor sync */
    {
        int all_ok = 1;
        for (int ct = 0; ct < NCTYPE; ct++) {
            for (int cr = 0; cr < NCRHYTHM; cr++) {
                reset();
                P.chord.ch_trk = 2;
                P.chord.prog_type = (uint8_t)ct;
                P.chord.prog_rhythm = (uint8_t)cr;
                P.chord.prog_bars = (uint8_t)((ct + cr) % 3); /* 2, 4, and 8 bars */
                P.chord.prog_spice = 72;
                P.chord.prog_seed = (uint8_t)(ct * 7 + cr + 3);
                int w = seq_chord_gen_prog(&S, 2, 0, 0);
                if (w < 2)
                    all_ok = 0;
                int non_empty = 0;
                for (int i = 0; i < tp_len(&P.pat[2][0]); i++) {
                    if (stq(2, 0, i)->note[0]) {
                        non_empty++;
                        for (int k = 0; k < SN; k++) {
                            int n = stq(2, 0, i)->note[k];
                            if (n && (n < 24 || n > 108))
                                all_ok = 0;
                        }
                    }
                }
                if (non_empty < 2)
                    all_ok = 0;
            }
        }
        check("prog-gen: all 8 styles x 8 timing patterns x 2/4/8 bars valid", all_ok);

        /* Re-Timing preserves chord pitches while changing rhythm; Mutate keeps bars 1-2 & alters 3-4 */
        reset();
        P.chord.ch_trk = 2;
        P.chord.brain_lock = 1;
        P.chord.prog_type = CT_DARK;
        P.chord.prog_rhythm = CR_1BAR;
        P.chord.prog_bars = 1; /* 4 bars */
        P.chord.prog_spice = 64;
        P.chord.prog_seed = 11;
        int w1 = seq_chord_gen_prog(&S, 2, 0, 0);
        uint8_t bar1_notes[SN], bar3_notes[SN];
        memcpy(bar1_notes, stq(2, 0, 0)->note, SN);
        memcpy(bar3_notes, stq(2, 0, 32)->note, SN);
        int brain_synced = stq(AUX_BRAIN, 0, 0)->note[0] == bar1_notes[0] && tp_len(&P.pat[AUX_BRAIN][0]) == 16;

        /* Re-Time to CR_332: beat 1 chord unchanged, total hits jump from 4 -> 12! */
        P.chord.prog_rhythm = CR_332;
        int w2 = seq_chord_gen_prog(&S, 2, 0, 1);
        int retime_ok = (w1 == 4 && w2 == 12 && memcmp(stq(2, 0, 0)->note, bar1_notes, SN) == 0 &&
                         stq(2, 0, 6)->note[0] != 0 && stq(2, 0, 12)->note[0] != 0);

        /* Mutate (mode 2) on CR_1BAR: bar 1 stays anchored, bars 3-4 mutate */
        P.chord.prog_rhythm = CR_1BAR;
        seq_chord_gen_prog(&S, 2, 0, 2);
        int mut_anchor = memcmp(stq(2, 0, 0)->note, bar1_notes, SN) == 0;
        int mut_changed = memcmp(stq(2, 0, 32)->note, bar3_notes, SN) != 0 ||
                          stq(2, 0, 48)->note[0] != 0;

        /* Negative case: drum track refused cleanly */
        int drum_refused = seq_chord_gen_prog(&S, 0, 0, 0) == 0;

        check("prog-gen: Re-Time keeps chords, Mutate anchors bar 1, Conductor syncs",
              retime_ok && mut_anchor && mut_changed && brain_synced && drum_refused);
    }

    /* 9. FILL / !FILL step conditions + Manual Fill + Auto-Fill (every 4 bars) */
    {
        /* Manual fill_live gates COND_FILL on and COND_NFILL off */
        reset();
        uint8_t n_fill[SN] = {72, 0, 0, 0}, n_main[SN] = {60, 0, 0, 0};
        tp_len_set(&P.pat[2][0], 16);
        step_set_notes(stw(2, 0, 0), n_main, 1, 100);
        stw(2, 0, 0)->cond = COND_NFILL;
        step_set_notes(stw(2, 0, 4), n_fill, 1, 100);
        stw(2, 0, 4)->cond = COND_FILL;
        S.fill_live = 0;
        P.glitch.rsv[0] = 0; /* auto-fill off */
        seq_start(&S, 1);
        run(L16 * 16); /* 1 bar without fill */
        int m0 = 0, f0 = 0;
        for (int i = 0; i < nev; i++)
            if (ev[i].kind == E_ON && ev[i].trk == 2) {
                if (ev[i].a == 60) m0++;
                if (ev[i].a == 72) f0++;
            }
        nev = 0;
        S.fill_live = 1;
        run(L16 * 16); /* 1 bar WITH manual fill */
        int m1 = 0, f1 = 0;
        for (int i = 0; i < nev; i++)
            if (ev[i].kind == E_ON && ev[i].trk == 2) {
                if (ev[i].a == 60) m1++;
                if (ev[i].a == 72) f1++;
            }
        check("fill: manual FILL gates COND_FILL on and suppresses COND_NFILL",
              m0 == 1 && f0 == 0 && m1 == 0 && f1 == 1);

        /* Auto-Fill every 4 bars (rsv[0] = 1): bars 1..3 play main, bar 4 plays fill */
        reset();
        tp_len_set(&P.pat[2][0], 16);
        step_set_notes(stw(2, 0, 0), n_main, 1, 100);
        stw(2, 0, 0)->cond = COND_NFILL;
        step_set_notes(stw(2, 0, 4), n_fill, 1, 100);
        stw(2, 0, 4)->cond = COND_FILL;
        S.fill_live = 0;
        P.glitch.rsv[0] = 1; /* every 4 bars */
        seq_start(&S, 1);
        run(L16 * 64); /* 4 bars */
        int am = 0, af = 0;
        for (int i = 0; i < nev; i++)
            if (ev[i].kind == E_ON && ev[i].trk == 2) {
                if (ev[i].a == 60) am++;
                if (ev[i].a == 72) af++;
            }
        check("fill: auto-fill 4-bar fires COND_FILL only on bar 4 (3 main, 1 fill)", am == 3 && af == 1);
    }

    printf("%s (%d failures)\n", bad ? "FAIL" : "PASS", bad);
    return bad != 0;
}
