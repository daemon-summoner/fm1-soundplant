/* SPDX-License-Identifier: MPL-2.0 */
/* A fingerprint of each of many even-slice runs in which no track has points of its own, a line each: what must stay as it
 * was at 5dba138 (tests/fixtures/slices_5dba138.txt, made by live_test.sh base from that commit's dsp/ with -DBASE).
 *   every live change of the slice count (8 or 16), by the knob, a lock and back, at many moments, in every voice mode
 *   with legato notes, retriggers, sample changes and a pitch turned
 *   a lock or the knob and a note in the same call, at every frame of a chunk: every count to every other
 * Left out: steals, which the port made differ on purpose for every engine (the fade is 6 ms from full level, its thief
 * starts at full gain): live_test.c */
#include "live.h"

static uint32_t sum(void)
{
    uint32_t h = 2166136261u;
    for (int i = 0; i < at; i++) {
        uint32_t u;
        memcpy(&u, &out[i], 4);
        h = (h ^ (u == 0x80000000u ? 0u : u)) * 16777619u;
    }
    return h;
}
int main(void)
{
    static const int AT[5] = {0, 700, 2000, 3990, 4060};
    static const uint8_t EVEN[2] = {FSM_SLICE8, FSM_SLICE16};
    static const char *const EV[8] = {"nothing", "legato", "the same slice again", "mono back", "off", "sample", "pitch",
                                      "sample, a later slice"};
    bank_make(0);
    for (int smp = 0; smp < 2; smp++)
        for (int from = 0; from < 2; from++)
            for (int to = 0; to < 3; to++)       /* the count it turns to; 2: it stays */
                for (int ev = 0; ev < 8; ev++)
                    for (int mode = 0; mode < 3; mode++) {
                        uint32_t h = 17;
                        for (int a = 0; a < 5; a++)
                            for (int lock = 0; lock < (to < 2 ? 3 : 1); lock++) {
                                start(smp, mode == 0 ? VM_POLY : mode == 1 ? VM_MONO : VM_LEGATO);
                                for (int t = 0; t < 3; t++)
                                    par[t][TP_E4] = EVEN[from];
                                if (ev == 7)
                                    par[0][TP_E3] = 67;   /* (a fraction of a sample a frame) */
                                synth_note_on(S, 0, 67, 100, 0, 9);
                                synth_note_on(S, 0, ev == 7 ? 66 : 62, 100, 0, 1);
                                go(AT[a]);
                                if (to < 2) {
                                    if (lock)
                                        synth_lock(S, 0, TP_E4, EVEN[to]);
                                    else
                                        par[0][TP_E4] = EVEN[to];
                                    if (lock == 2) {   /* (and let go again) */
                                        go(50);
                                        synth_lock(S, 0, TP_E4, (int)LOCK_NONE);
                                    }
                                }
                                go((a * 13) % 40);
                                switch (ev) {
                                case 1: synth_note_on(S, 0, 64, 100, 0, 2); break;
                                case 2: synth_note_on(S, 0, 62 + 96 / 2, 100, 0, 2); break;
                                case 3: synth_note_off(S, 0, 1); break;
                                case 4: synth_note_off(S, 0, 1), synth_note_off(S, 0, 9); break;
                                case 5: case 7: par[0][TP_E2] = (uint8_t)(smp_factory() + !smp); break;
                                case 6: par[0][TP_E3] = 76; break;
                                default: break;
                                }
                                go(2500);
                                if (ev == 1) {
                                    synth_note_off(S, 0, 2);
                                    go(700);
                                }
                                h = (h ^ sum()) * 16777619u;
                            }
                        printf("sample %s, mode %d, %s%d, %s, voice mode %d: %08x\n", smp ? "own" : "none", EVEN[from],
                               to < 2 ? "to " : "kept ", to < 2 ? EVEN[to] : EVEN[from], EV[ev], mode, (unsigned)h);
                    }
    {
        static const char *const K[6] = {"poly", "mono", "mono again", "legato", "back mono", "back legato"};
        for (int from = 0; from < 2; from++)
            for (int to = 0; to < 2; to++)
                for (int kind = 0; kind < 6; kind++) {
                    uint32_t h = 17;
                    for (int lock = 0; lock < 2; lock++)
                        for (int off = 0; off < 64; off++) {
                            start(0, kind == 0 ? VM_POLY : kind == 3 || kind == 5 ? VM_LEGATO : VM_MONO);
                            par[0][TP_E4] = EVEN[from];
                            if (kind >= 4)
                                synth_note_on(S, 0, 66, 100, 0, 9);
                            synth_note_on(S, 0, 61, 100, 0, 1);
                            go(320 + off);
                            if (lock)
                                synth_lock(S, 0, TP_E4, EVEN[to]);
                            else
                                par[0][TP_E4] = EVEN[to];
                            if (kind >= 4)
                                synth_note_off(S, 0, 1);
                            else
                                synth_note_on(S, 0, kind == 2 ? 61 : 66, 100, 0, 2);
                            go(300);
                            h = (h ^ sum()) * 16777619u;
                        }
                    printf("at every frame of a chunk, mode %d to %d and a note, %s: %08x\n", EVEN[from], EVEN[to], K[kind],
                           (unsigned)h);
                }
    }
    return 0;
}
