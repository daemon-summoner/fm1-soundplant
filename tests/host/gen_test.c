/* SPDX-License-Identifier: MPL-2.0 */
/* Comprehensive unit test for SoundPlant's Per-Track Multi-Mode Generative Suite,
 * Timbre Gen overlay, Auto-Progression Conductor, Garden Macros, and 1-press Freeze/Bake. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "seq.h"

#define L16 ((uint32_t)(SEQ_FS * 60 / 120 / 4))

static patterns_t P;
uint32_t pat_lock(void) { return 0; }   /* (pattern.c's page lock: no interrupt here) */
void pat_unlock(uint32_t f) { (void)f; }
static const step_t *stq(int t, int p, int i) { return pat_st(&P, &P.pat[t][p], i); }
static uint8_t par[NALLTRK][NTP];
static seq_t S;
static int bad;

enum { E_ON, E_DRUM, E_LOCK };
typedef struct { uint32_t t; int kind, trk, a, b; } ev_t;
static ev_t ev[4096];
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
static void s_drum(void *x, int trk, int snd, int vel, int semi, int sg, int lt)
{
    (void)x; (void)semi; (void)sg; (void)lt;
    add_ev(E_DRUM, trk, snd, vel);
}
static void s_lock(void *x, int trk, int param, int val)
{
    (void)x;
    add_ev(E_LOCK, trk, param, val);
}
static const seq_sink_t sink = {.note_on = s_on, .drum = s_drum, .lock = s_lock};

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
        par[t][TP_ENGINE] = EG_FLORA;
        par[t][TP_CUT] = 64;
        par[t][TP_E3] = 64;
        par[t][TP_PAN] = 64;
    }
    seq_init(&S, &P, par);
    S.clock = SEQ_CLK_INTERNAL;
    S.bpm = 120.0f;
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
        if (ev[i].kind == kind && ev[i].trk == trk)
            c++;
    return c;
}

int main(void)
{
    printf("SoundPlant Generative Suite & Garden Perform Desk tests\n");

    /* 1. Seed mode: determinism, all 7 roles, kit multi-drum groove, kick-pocket tracking */
    {
        int roles_ok = 1;
        for (int r = 0; r < NGEN_ROLE; r++) {
            reset();
            par[0][TP_ENGINE] = (r == GR_KICK || r == GR_PERC) ? EG_DRUMLINE : EG_FLORA;
            gen_trk_defaults(&P.gen.trk[0], 0, GEN_SEED);
            P.gen.trk[0].p1 = (uint8_t)r;
            P.gen.trk[0].p2 = 75;
            P.gen.trk[0].seed = 42;
            seq_start(&S, 1);
            run(64 * L16);
            int c = (r == GR_KICK || r == GR_PERC) ? count_ev(E_DRUM, 0) : count_ev(E_ON, 0);
            if (c < 2)
                roles_ok = 0;
        }
        check("GEN_SEED: all 7 roles (kick..pad) generate notes/drums cleanly", roles_ok);

        /* Determinism: same seed produces identical event stream */
        reset();
        gen_trk_defaults(&P.gen.trk[1], 1, GEN_SEED);
        P.gen.trk[1].p1 = GR_BASS;
        P.gen.trk[1].seed = 77;
        seq_start(&S, 1);
        run(32 * L16);
        int n1 = nev;
        ev_t snap[256];
        int copy_n = n1 < 256 ? n1 : 256;
        memcpy(snap, ev, (size_t)copy_n * sizeof ev[0]);

        reset();
        gen_trk_defaults(&P.gen.trk[1], 1, GEN_SEED);
        P.gen.trk[1].p1 = GR_BASS;
        P.gen.trk[1].seed = 77;
        seq_start(&S, 1);
        run(32 * L16);
        int det_ok = (nev == n1 && n1 > 4);
        for (int i = 0; det_ok && i < copy_n; i++)
            if (ev[i].a != snap[i].a || ev[i].b != snap[i].b || ev[i].t != snap[i].t)
                det_ok = 0;
        check("GEN_SEED: identical seed reproduces bit-identical phrase", det_ok);
    }

    /* 2. Turing mode: polymetric length, lock, mutation, EVOLVE=0 freeze, Anchor & Snap-Back */
    {
        reset();
        gen_trk_defaults(&P.gen.trk[0], 0, GEN_TURING);
        P.gen.trk[0].p1 = 5;   /* 5-step polymetric loop */
        P.gen.trk[0].p2 = 64;  /* locked */
        P.gen.trk[0].seed = 19;
        seq_start(&S, 1);
        run(20 * L16);
        uint32_t g0 = S.gen[0].sr_gate;
        uint8_t p0[32];
        memcpy(p0, S.gen[0].sr_pitch, 32);
        /* Run another 20 steps: locked register must not mutate */
        run(20 * L16);
        int lock_ok = (S.gen[0].sr_gate == g0 && !memcmp(S.gen[0].sr_pitch, p0, 32) && count_ev(E_ON, 0) > 8);
        check("GEN_TURING: locked (mutate=64) repeats polymetric loop unchanged", lock_ok);

        /* EVOLVE=0 (Garden freeze) must halt mutation even when mutate=127 */
        P.gen.trk[0].p2 = 127;
        P.gen.evolve = 0;
        run(32 * L16);
        int freeze_ok = (S.gen[0].sr_gate == g0 && !memcmp(S.gen[0].sr_pitch, p0, 32));
        check("GEN_TURING: Garden EVOLVE=0 freezes mutation even at mutate=127", freeze_ok);

        /* Anchor -> mutate wildly -> Snap-Back restores bit-exact register */
        seq_gen_cmd(&S, 0, GCMD_ANCHOR);
        run(L16);
        P.gen.evolve = 127;
        run(48 * L16);
        int mutated = (S.gen[0].sr_gate != g0 || memcmp(S.gen[0].sr_pitch, p0, 32) != 0);
        seq_gen_cmd(&S, 0, GCMD_SNAPBACK);
        P.gen.evolve = 0;
        run(2 * L16);
        int snapped = (S.gen[0].sr_gate == g0 && !memcmp(S.gen[0].sr_pitch, p0, 32));
        check("GEN_TURING: mutate drifts register and Anchor/Snap-Back restores exact", mutated && snapped);
    }

    /* 3. Euclid mode: exact E(5,16) hit count + Drift rotation */
    {
        reset();
        gen_trk_defaults(&P.gen.trk[0], 0, GEN_EUCLID);
        P.gen.trk[0].p1 = 5;
        P.gen.trk[0].p2 = 16;
        P.gen.trk[0].p3 = 0;
        P.gen.trk[0].p4 = 0; /* no drift */
        seq_start(&S, 1);
        run(16 * L16 - 10);
        check("GEN_EUCLID: E(5,16) emits exactly 5 hits in one bar", count_ev(E_ON, 0) == 5);
    }

    /* 4. Contour mode: chord gravity keeps notes inside active conductor chord */
    {
        reset();
        P.gen.prog = HP_POP;
        gen_trk_defaults(&P.gen.trk[2], 2, GEN_CONTOUR);
        P.gen.trk[2].p1 = GC_ARCH;
        P.gen.trk[2].p2 = 90;
        P.gen.trk[2].p3 = 100; /* 100% chord gravity */
        seq_start(&S, 1);
        run(16 * L16 - 10);
        uint32_t cw = S.brain_chord;
        int n = 0, in_ch = 1;
        for (int i = 0; i < nev; i++) {
            if (ev[i].kind != E_ON || ev[i].trk != 2)
                continue;
            n++;
            int pc = ev[i].a % 12, ok = 0;
            for (int k = 0; k < SN; k++) {
                int t = (int)(cw >> (8 * k) & 0xFFu);
                if (t && (t % 12) == pc)
                    ok = 1;
            }
            if (!ok)
                in_ch = 0;
        }
        check("GEN_CONTOUR: 100% gravity keeps every note in conductor chord", n >= 4 && in_ch);
    }

    /* 5. Auto-Progression Conductor advances chords on bar schedule & formats name */
    {
        reset();
        P.gen.prog = HP_NEOSOUL; /* ii7 - V7 - Imaj7 - vi7 */
        P.gen.prog_rate = 0;     /* 1 bar per chord */
        seq_start(&S, 1);
        run(2 * L16);
        uint32_t c0 = S.brain_chord;
        char n0[16], n1[16];
        seq_gen_chord_name(&S, n0);
        run(16 * L16);
        uint32_t c1 = S.brain_chord;
        seq_gen_chord_name(&S, n1);
        run(16 * L16);
        uint32_t c2 = S.brain_chord;
        check("Auto-Progression Conductor advances distinct chords each bar",
              c0 != 0 && c1 != c0 && c2 != c1 && n0[0] != 0 && n1[0] != 0);
    }

    /* 6. Global Garden ENERGY scales hit density across active generators */
    {
        int lo_hits, hi_hits;
        reset();
        gen_trk_defaults(&P.gen.trk[0], 0, GEN_SEED);
        P.gen.trk[0].p1 = GR_ARP;
        P.gen.trk[0].p2 = 50;
        P.gen.energy = 10;
        seq_start(&S, 1);
        run(32 * L16);
        lo_hits = count_ev(E_ON, 0);

        reset();
        gen_trk_defaults(&P.gen.trk[0], 0, GEN_SEED);
        P.gen.trk[0].p1 = GR_ARP;
        P.gen.trk[0].p2 = 50;
        P.gen.energy = 120;
        seq_start(&S, 1);
        run(32 * L16);
        hi_hits = count_ev(E_ON, 0);
        check("Garden ENERGY macro scales generative density cleanly", hi_hits > lo_hits + 4);
    }

    /* 7. Timbre & FX Gen overlay emits live parameter locks and releases on stop */
    {
        reset();
        gen_trk_defaults(&P.gen.trk[0], 0, GEN_SEED);
        P.gen.trk[0].p1 = GR_BASS;
        P.gen.trk[0].p2 = 85;
        P.gen.trk[0].timbre = GT_ALL; /* TP_CUT, TP_E3, TP_PAN */
        P.gen.trk[0].tamt = 100;
        seq_start(&S, 1);
        run(16 * L16);
        int cut_locks = 0, e3_locks = 0, pan_locks = 0;
        for (int i = 0; i < nev; i++)
            if (ev[i].kind == E_LOCK && ev[i].trk == 0 && ev[i].b != (int)LOCK_NONE) {
                cut_locks += ev[i].a == TP_CUT;
                e3_locks += ev[i].a == TP_E3;
                pan_locks += ev[i].a == TP_PAN;
            }
        nev = 0;
        seq_stop(&S);
        run(L16);
        int rel = 0;
        for (int i = 0; i < nev; i++)
            if (ev[i].kind == E_LOCK && ev[i].trk == 0 && ev[i].b == (int)LOCK_NONE)
                rel++;
        check("Timbre Gen GT_ALL emits Cut/Timbre/Pan locks and releases on stop",
              cut_locks > 0 && e3_locks > 0 && pan_locks > 0 && rel >= 3);
    }

    /* 8. 1-press Freeze/Bake writes steps + timbre locks into editable pattern & turns GEN_OFF */
    {
        reset();
        gen_trk_defaults(&P.gen.trk[0], 0, GEN_SEED);
        P.gen.trk[0].p1 = GR_BASS;
        P.gen.trk[0].p2 = 80;
        P.gen.trk[0].timbre = GT_CUT;
        P.gen.trk[0].tamt = 96;
        int ok_b = seq_gen_bake(&S, 0, 0);
        int steps_written = 0;
        for (int i = 0; i < 16; i++)
            if (!step_empty(stq(0, 0, i)))
                steps_written++;
        int kl = lane_find(P.lane, 0, 0, TP_CUT, 0);
        int locks_written = 0;
        if (kl >= 0)
            for (int i = 0; i < 16; i++)
                if (P.lane[kl].val[i] != LOCK_NONE)
                    locks_written++;
        /* Playing the baked pattern with GEN_OFF must play the exact baked notes & locks */
        seq_start(&S, 1);
        run(16 * L16 - 10);
        check("Freeze/Bake writes steps + timbre lock lanes and plays with GEN_OFF",
              ok_b && P.gen.trk[0].mode == GEN_OFF && steps_written >= 3 &&
              locks_written == steps_written && count_ev(E_ON, 0) == steps_written &&
              count_ev(E_LOCK, 0) >= 2);
    }

    /* 9. Style-aware scene generator produces active track subsets + Flora types across all 10 styles */
    {
        int all_ok = 1;
        for (int st = 0; st < NGEN_STYLE; st++) {
            uint8_t ft[NTRK];
            uint16_t mute = 0;
            reset();
            int n = seq_gen_style_seed(&S, st, 0x12345u + (uint32_t)st * 997u, ft, &mute);
            int unmuted = 0;
            for (int t = 0; t < NTRK; t++)
                if (!(mute & (1u << t)))
                    unmuted++;
            if (n < 3 || unmuted != n || P.gen.prog == HP_MANUAL)
                all_ok = 0;
        }
        check("Style scene generator populates active subsets & progressions across all 9 genres + any", all_ok);
    }

    /* 9b. A planted roll fits the CPU: groove scenes (tracks 2-4) and the peak (2-6) stay inside the cost budget in
     * every style and seed, the bass keeps its style's voice, and the heavy hyperpop chord track steps down */
    {
        static const uint8_t BASS[NGEN_STYLE] = {0, 0, 0, 0, 0, 0, 3, 5, 1, 2}; /* any (random) is not checked */
        int fits = 1, bass_ok = 1, worst_core = 0, worst_peak = 0;
        for (int st = 1; st < NGEN_STYLE; st++)
            for (uint32_t k = 0; k < 64u; k++) {
                uint8_t ft[NTRK];
                uint16_t mute = 0;
                reset();
                seq_gen_style_seed(&S, st, 0x9E3779B1u * (k + 1u), ft, &mute);
                int core = seq_gen_plant_cost(ft, st, 3), peak = seq_gen_plant_cost(ft, st, 5);
                worst_core = core > worst_core ? core : worst_core;
                worst_peak = peak > worst_peak ? peak : worst_peak;
                if (core > SEQ_PLANT_CORE_MAX || peak > SEQ_PLANT_PEAK_MAX || ft[0] != 0xFF)
                    fits = 0;
                if (ft[1] != BASS[st])
                    bass_ok = 0;
            }
        uint8_t hpop[NTRK];
        reset();
        seq_gen_style_seed(&S, GST_HYPERPOP, 1u, hpop, NULL);
        uint8_t heavy[NTRK] = {0xFF, 1, 3, 2, 0, 5, 4, 1}; /* hyperpop as tabled: fm chords + 303 bass */
        check("Planted rolls fit the CPU budget in every genre; bass keeps its voice; heavy hyperpop chords step down",
              fits && bass_ok && hpop[2] == 2 && seq_gen_plant_cost(heavy, GST_HYPERPOP, 3) > SEQ_PLANT_CORE_MAX &&
              seq_gen_plant_cost(hpop, GST_HYPERPOP, 3) < seq_gen_plant_cost(heavy, GST_HYPERPOP, 3));
        printf("  plant budget: worst core %d of %d, worst peak %d of %d\n", worst_core, SEQ_PLANT_CORE_MAX, worst_peak,
               SEQ_PLANT_PEAK_MAX);
    }

    /* 9c. Genre-distinct drum skeletons, per-track GEN_LOCK, single-track reroll, live BREAK & FILL NOW */
    {
        seq_gen_prev_t pv_house, pv_trap, pv_dnb, pv_brk, pv_fill;
        uint8_t ft[NTRK];
        uint16_t mute = 0;
        reset();
        seq_gen_style_seed(&S, GST_HOUSE, 0x101u, ft, &mute);
        seq_gen_preview(&S, 0, 0, &pv_house);
        reset();
        seq_gen_style_seed(&S, GST_TRAP, 0x101u, ft, &mute);
        seq_gen_preview(&S, 0, 0, &pv_trap);
        reset();
        seq_gen_style_seed(&S, GST_DNB, 0x101u, ft, &mute);
        seq_gen_preview(&S, 0, 0, &pv_dnb);
        int distinct = (pv_house.gate != pv_trap.gate || pv_house.pitch[4] != pv_trap.pitch[4]) &&
                       (pv_house.gate != pv_dnb.gate || pv_house.pitch[10] != pv_dnb.pitch[10]);
        /* Live BREAK drops bass completely */
        seq_gen_preview(&S, 1, 0, &pv_fill);
        GEN_FLAGS(P.gen) |= GEN_FL_BREAK;
        seq_gen_preview(&S, 1, 0, &pv_brk);
        GEN_FLAGS(P.gen) &= (uint8_t)~GEN_FL_BREAK;
        int brk_ok = (pv_fill.gate != 0) && (pv_brk.gate == 0);
        /* Per-track lock preserves track 1 seed & mode across whole-scene reroll, and reroll_track only changes target */
        uint8_t saved_seed = P.gen.trk[1].seed;
        uint8_t saved_t2 = P.gen.trk[2].seed;
        GEN_LOCK(P.gen) = 1u << 1;
        seq_gen_style_seed(&S, GST_SYNTHWAVE, 0x7777u, ft, &mute);
        int lock_ok = (P.gen.trk[1].seed == saved_seed);
        GEN_LOCK(P.gen) = 0;
        uint8_t before_t3 = P.gen.trk[3].seed;
        seq_gen_reroll_track(&S, 2, 0x9999u);
        int reroll_ok = (P.gen.trk[2].seed != saved_t2) && (P.gen.trk[3].seed == before_t3);
        check("9-genre drums differ idiomatically; BREAK drops bass; GEN_LOCK & reroll_track isolate tracks",
              distinct && brk_ok && lock_ok && reroll_ok);
    }

    /* 10. Grow Song generates 4 contrasting scenes (Intro/Groove/Break/Peak) wired into Song Mode */
    {
        uint8_t ft[NTRK];
        reset();
        int nsc = seq_gen_grow_song(&S, GST_SYNTHWAVE, 0xABCDu, ft);
        int p1_notes = 0, p3_notes = 0;
        for (int t = 0; t < NTRK; t++)
            for (int i = 0; i < 16; i++) {
                p1_notes += !step_empty(stq(t, 0, i));
                p3_notes += !step_empty(stq(t, 2, i));
            }
        check("GROW SONG builds 4 contrasting scenes wired into looping Song Mode",
              nsc == 4 && P.song.len == 4 && P.song.loop == 1 &&
              P.scene[0].used && P.scene[1].used && P.scene[2].used && P.scene[3].used &&
              P.scene[0].mute != P.scene[3].mute && P.scene[2].mute != P.scene[3].mute &&
              p1_notes >= 8 && p3_notes >= 8);
    }

    /* 11. 8-slot Rolling History wraps cleanly & restores exact Turing registers, seeds, Flora types & mutes */
    {
        gen_hist_t H;
        uint8_t ft[NTRK] = {0xFF, 1, 2, 3, 4, 5, 0, 8}, ft_out[NTRK];
        uint16_t m_out = 0;
        reset();
        seq_gen_hist_init(&H);
        for (int k = 0; k < 10; k++) {
            gen_trk_defaults(&P.gen.trk[1], 1, GEN_TURING);
            P.gen.trk[1].seed = (uint8_t)(10 + k);
            S.gen[1].sr_gate = (uint16_t)(0xA500u + (uint16_t)k);
            S.gen[1].sr_pitch[0] = (uint8_t)(30 + k);
            ft[1] = (uint8_t)(k % 6);
            seq_gen_hist_push(&H, &S, ft, (uint16_t)(0xC0u | (uint16_t)k));
        }
        /* Oldest surviving entry after 10 pushes into 8-slot ring is k=2; newest is k=9 */
        int ok_step = seq_gen_hist_step(&H, &S, -3, ft_out, &m_out); /* pos 7-3 = 4 -> k=6 */
        int ok_k6 = ok_step && H.count == NGEN_HIST && H.cursor == 4 &&
                    P.gen.trk[1].seed == 16 && S.gen[1].sr_gate == 0xA506u &&
                    S.gen[1].sr_pitch[0] == 36 && ft_out[1] == (6 % 6) && m_out == (0xC0u | 6u);
        int ok_old = seq_gen_hist_restore(&H, &S, 0, ft_out, &m_out); /* oldest -> k=2 */
        int ok_k2 = ok_old && P.gen.trk[1].seed == 12 && S.gen[1].sr_gate == 0xA502u && m_out == (0xC0u | 2u);
        check("Rolling 8-slot Gen History wraps cleanly and restores exact Turing state & mutes", ok_k6 && ok_k2);
    }

    printf("%s\n", bad ? "GEN TESTS FAILED" : "all generative tests passed");
    return bad ? 1 : 0;
}
