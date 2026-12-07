/* SPDX-License-Identifier: MPL-2.0 */
/* The custom slices' points edited while notes play (dsp/synth.c fl_slice_bounds): a voice finds its slice once, when
 * it starts it, and keeps that slice's start and end until it starts another. The reviewed cases, then a table of
 * every edit under every event, each compared sample for sample:
 *   with the same run without the edit, up to where the next slice starts, and
 *   from there, with a run that had the new points from the start (its first note a slice as long as the kept one, so
 *   that it sounds at the same moment).
 * The voice's filter is off: it would carry the old slice's samples into the new one's. A slice starts at its first
 * sample (no fade out of the old one, no offset into the new): the slices of eight and sixteen are worked out as ever. */
#include <math.h>
#include "live.h"

static const uint16_t E8[8] = {0, 8192, 16384, 24576, 32768, 40960, 49152, 57344};
static void reviewed(void)
{
    static const uint16_t NOSTART[7] = {0, 8192, 24576, 32768, 40960, 49152, 57344};
    static const uint16_t LATER[8] = {0, 8192, 20000, 24576, 32768, 40960, 49152, 57344};
    static const uint16_t SPLIT[9] = {0, 4096, 8192, 20000, 24576, 32768, 40960, 49152, 57344};
    static const uint16_t NO1[7] = {0, 16384, 24576, 32768, 40960, 49152, 57344};
    static float ref[LEN];
    const smp_t *s = smp_get(smp_factory());
    char what[200];
    int32_t pos, was;
    int k;
    for (int moved = 0; moved < 2; moved++)
        for (int gap = 0; gap < 3; gap++) {      /* (no render between, a block, ten) */
            const int g = gap == 0 ? 0 : gap == 1 ? 37 : 370, want = (moved ? 40960 : 49152) / 4 + 150 / 2;
            start(0, VM_LEGATO);
            set(0, s, E8, 8);
            synth_note_on(S, 0, 62, 127, 0, 1);
            go(1500);
            set(0, s, moved ? LATER : NOSTART, moved ? 8 : 7);
            go(g);
            synth_note_on(S, 0, 65, 127, 0, 2);
            go(150);
            k = where(0, &pos);
            snprintf(what, sizeof what, "1. its start %s, %d frames, then legato 65: slice %d (5) at %d (%d, from its start)",
                    moved ? "moved to 5000" : "removed", g, k, (int)pos, want);
            check(what, k == 5 && abs((int)pos - want) <= 1);
        }
    for (int ed = 0; ed < 2; ed++) {
        start(0, VM_POLY);
        set(0, s, E8, 8);
        synth_note_on(S, 0, 62, 127, 0, 1);
        go(1000);
        if (ed)
            set(0, s, LATER, 8);
        go(3300);                                /* (to past its end: 4096 frames) */
        if (!ed)
            memcpy(ref, out, sizeof ref);
    }
    for (k = 0; k < at && ref[k] == out[k]; k++)
        ;
    snprintf(what, sizeof what, "2. its start moved to 5000: the same samples (they differ from frame %d of %d)", k, at);
    check(what, k == at && ref[2000] != 0.0f);
    for (int ed = 0; ed < 2; ed++) {
        start(0, VM_POLY);
        set(0, s, E8, 8);
        synth_note_on(S, 0, 62, 127, 0, 1);
        go(1500);
        if (ed)
            set(0, s, LATER, 8);
        go(37);
        if (ed)
            set(0, s, SPLIT, 9);
        go(4000);
        if (!ed)
            memcpy(ref, out, sizeof ref);
    }
    for (k = 0; k < at && ref[k] == out[k]; k++)
        ;
    snprintf(what, sizeof what, "3. its start moved past it, then an earlier slice split: the same samples (they differ from %d of %d)", k, at);
    check(what, k == at && ref[2000] != 0.0f);
    start(0, VM_LEGATO);
    set(0, s, E8, 8);
    synth_note_on(S, 0, 63, 127, 0, 1);          /* (slice 3: 6144) */
    go(700);
    set(0, s, NO1, 7);                           /* (63 is number 2 now) */
    go(37);
    synth_note_on(S, 0, 62, 127, 0, 2);          /* (number 2: the slice 63 was, started again) */
    go(200);
    where(0, &was);
    synth_note_off(S, 0, 2);
    go(150);
    k = where(0, &pos);
    snprintf(what, sizeof what, "4. 63 held, the first cut removed, legato 62 (slice 2: at %d, %d), let go: 63's slice now, %d (3) at %d (%d)",
            (int)was, 6144 + 200 / 2, k, (int)pos, 8192 + 150 / 2);
    check(what, abs((int)was - (6144 + 200 / 2)) <= 1 && k == 3 && abs((int)pos - (8192 + 150 / 2)) <= 1);
    {   /* a new sound's mono retrigger starts the voice afresh (o[] zeroed), then another track steals it, no render
         * between (ui.c: engine_sound_new, then the interrupt's notes before engine_set_all) */
        static const uint16_t A[3] = {0, 39322, 52429}, B[5] = {0, 8000, 20000, 30000, 60000};
        int first = LEN, sounds = 0;
        for (int from = 900; from < 964; from++)
            for (int thief = 0; thief < 3; thief++) {   /* (its points: none, some; 8 even slices) */
                start(0, VM_MONO);
                synth_limit(S, 1);
                set(0, s, A, 3);
                set(1, s, B, thief == 1 ? 5 : 0);
                par[1][TP_E4] = thief == 2 ? FSM_SLICE8 : FSM_SLICEC;
                synth_note_on(S, 0, 61, 127, 0, 1);
                go(from);
                synth_sound_new(0);
                synth_note_on(S, 0, 61, 127, 0, 2);
                synth_note_on(S, 1, 62, 127, 0, 3);
                go(100);
                if (!thief)
                    memcpy(ref, out, sizeof ref);
                else {
                    for (k = 0; k < at && ref[k] == out[k]; k++)
                        ;
                    if (k < at && k - from < first)
                        first = k - from;
                    for (k = from; k < at; k++)
                        sounds += out[k] != 0.0f;
                }
            }
        snprintf(what, sizeof what, "5. a new sound's retrigger, then a steal, no render between: the thief's points are not in its fade "
                      "(they change it from frame %d; %d frames sound)", first == LEN ? -1 : first, sounds);
        check(what, first == LEN && sounds > 200);
    }
}

/* ---- the table */
static const uint16_t OLD[6] = {0, 8192, 16384, 32768, 40960, 49152};   /* note 62's and 68's slice: 16384..32768, 8192 frames;
                                                  * the last is as long, and stays so in every edit but one (short) */
enum { K_PTS, K_OWN, K_EVEN8, K_UNDO, K_OTHER, K_BANK };
static const struct { const char *what; int kind, n; uint16_t f[8]; } ED[] = {
    {"a slice before it split", K_PTS, 7, {0, 4096, 8192, 16384, 32768, 40960, 49152}},
    {"it split ahead of it", K_PTS, 7, {0, 8192, 16384, 28000, 32768, 40960, 49152}},
    {"it split behind it", K_PTS, 7, {0, 8192, 16384, 18000, 32768, 40960, 49152}},
    {"a slice after it split", K_PTS, 7, {0, 8192, 16384, 32768, 40960, 45000, 49152}},
    {"its start removed", K_PTS, 5, {0, 8192, 32768, 40960, 49152}},
    {"its end removed", K_PTS, 5, {0, 8192, 16384, 40960, 49152}},
    {"another's start removed", K_PTS, 5, {0, 16384, 32768, 40960, 49152}},
    {"its start later", K_PTS, 6, {0, 8192, 18000, 32768, 40960, 49152}},
    {"its start past it", K_PTS, 6, {0, 8192, 30000, 32768, 40960, 49152}},
    {"its start sooner", K_PTS, 6, {0, 8192, 10000, 32768, 40960, 49152}},
    {"its end behind it", K_PTS, 6, {0, 8192, 16384, 17000, 40960, 49152}},
    {"its end sooner", K_PTS, 6, {0, 8192, 16384, 31000, 40960, 49152}},
    {"its end later", K_PTS, 6, {0, 8192, 16384, 36000, 40960, 49152}},
    {"another's start moved", K_PTS, 6, {0, 8192, 16384, 32768, 44000, 49152}},
    {"START FROM 4", K_PTS, 4, {0, 16384, 32768, 49152}},
    {"cleared to the sample's own", K_OWN, 3, {0, 10000, 49152}},
    {"cleared to the 8 even ones", K_EVEN8, 8, {0, 8192, 16384, 24576, 32768, 40960, 49152, 57344}},
    {"an edit and its undo", K_UNDO, 6, {0, 8192, 16384, 32768, 40960, 49152}},
    {"another track's points", K_OTHER, 6, {0, 8192, 16384, 32768, 40960, 49152}},
    {"the bank sent again", K_BANK, 6, {0, 8192, 16384, 32768, 40960, 49152}}};
#define NED (int)(sizeof ED / sizeof ED[0])
enum { EV_NONE, EV_MONO, EV_LEGATO, EV_BACK_MONO, EV_BACK_LEGATO, EV_OFF, EV_STEAL, EV_STEAL_OTHER, EV_STEAL_ANALOG, EV_POLY, NEV };
static const char *const EVN[NEV] = {"poly, none", "a mono note", "a legato note", "back to a held note (mono)",
    "back to a held note (legato)", "let go", "stolen by its track", "stolen by another", "stolen by an analog track",
    "another poly note"};
enum { PH_FIRST, PH_MID, NPH };
static const char *const PHN[NPH] = {"before its first render", "mid slice"};
static const int GAPS[3] = {0, 37, 370};
static float ra[LEN + N], rb[LEN + N], rc[LEN + N];

static void edit(int e)
{
    const smp_t *s = smp_get(smp_factory() + (ED[e].kind == K_OWN));
    static const uint16_t X[3] = {0, 20000, 60000};
    switch (ED[e].kind) {
    case K_PTS: set(0, s, ED[e].f, ED[e].n); break;
    case K_OWN: case K_EVEN8: set(0, s, 0, 0); break;
    case K_UNDO: set(0, s, X, 3); set(0, s, OLD, 6); break;
    case K_OTHER: set(2, s, X, 3); break;
    default: bank_make(1); break;
    }
}
/* a note for the last slice of six and of n at once: the same note in every run (its pitch, whatever remembers it) */
static int last_note(int n)
{
    int x = 5;
    while (x % n != n - 1)
        x += 6;
    return 60 + x;
}
/* one run into buf: which 0 without the edit, 1 with it, 2 the points it makes from the start. *when: the event's frame */
static void run(float *buf, int which, int e, int ev, int ph, int gap, int tgt, int key, int *when)
{
    static const uint16_t B[5] = {0, 8000, 20000, 30000, 60000};
    const int back = ev == EV_BACK_MONO || ev == EV_BACK_LEGATO, own = ED[e].kind == K_OWN;
    const int mono = ev == EV_MONO || ev == EV_BACK_MONO, last = last_note(ED[e].n);
    const int legato = ev == EV_LEGATO || ev == EV_BACK_LEGATO;
    start(own, mono ? VM_MONO : legato ? VM_LEGATO : VM_POLY);
    set(0, smp_get(smp_factory() + own), OLD, 6);
    set(1, smp_get(smp_factory() + own), B, 5);
    if (ev >= EV_STEAL && ev <= EV_STEAL_ANALOG)
        synth_limit(S, 1);
    if (which == 2)
        edit(e);
    if (back)
        synth_note_on(S, 0, 60 + tgt, 127, 0, 5);
    synth_note_on(S, 0, ph == PH_FIRST || which != 2 ? key : last, 127, 0, 1);
    if (ph != PH_FIRST)
        go(3000);
    if (which == 1)
        edit(e);
    go(gap);
    *when = at;
    switch (ev) {
    case EV_NONE: break;
    case EV_OFF: synth_note_off(S, 0, 1); break;
    case EV_STEAL_OTHER: synth_note_on(S, 1, 61, 127, 0, 2); break;
    case EV_STEAL_ANALOG: synth_note_on(S, 3, 61, 127, 0, 2); break;
    case EV_BACK_MONO: case EV_BACK_LEGATO: synth_note_off(S, 0, 1); break;
    default:
        if (ev == EV_STEAL || ev == EV_POLY)
            par[0][TP_VMODE] = VM_POLY;
        synth_note_on(S, 0, 60 + tgt, 127, 0, 2);
        break;
    }
    go(2600);
    if (ev == EV_NONE)
        go(LEN - at > 7000 ? 7000 : LEN - at);   /* (to its end) */
    memset(buf, 0, sizeof ra);
    memcpy(buf, out, (size_t)at * sizeof out[0]);
    if (ED[e].kind == K_OTHER)
        set(2, smp_get(smp_factory()), 0, 0);
}
static void table(void)
{
    static const int TGT[2] = {0, 3};
    long n = 0, whole = 0, split = 0, first = 0, skipped = 0, silent = 0, changed = 0, bad = 0;
    for (int e = 0; e < NED; e++)
        for (int ev = 0; ev < NEV; ev++) {
            long was = bad;
            for (int ph = 0; ph < NPH; ph++)
                for (int g = 0; g < 3; g++)
                    for (int w = 0; w < 4; w++) {
                        const int q = w & 1, key = w & 2 ? 68 : 62;
                        const int tgt = TGT[q], to = tgt % ED[e].n, gap = GAPS[g];
                        /* this track's slices start after the edit: by the event */
                        const int own = ev == EV_MONO || ev == EV_LEGATO || ev == EV_BACK_MONO || ev == EV_BACK_LEGATO ||
                                        ev == EV_STEAL;
                        int when, p, z, end, ok = 1, i;
                        float pk = 0.0f;
                        if (q && !own && ev != EV_POLY)
                            continue;            /* (the target isn't played) */
                        run(ra, 0, e, ev, ph, gap, tgt, key, &when);
                        run(rb, 1, e, ev, ph, gap, tgt, key, &when);
                        end = at;
                        for (p = 0; p < end && ra[p] == rb[p]; p++)
                            ;
                        for (i = 0; i < end; i++)
                            pk = rb[i] > pk ? rb[i] : pk;
                        silent += pk < 0.02f && ph != PH_FIRST;
                        n++;
                        if (ED[e].kind >= K_UNDO) {   /* (nothing of its own changes) */
                            ok = p == end;
                            whole++;
                        } else if (ev == EV_POLY && ph != PH_FIRST) {
                            ok = p >= when;      /* (the first note sounds on under the new one: up to it, the same) */
                            split++;
                        } else if (!own && ph != PH_FIRST) {
                            ok = p == end;       /* what sounds is untouched to its end, or its thief's note after it */
                            whole++;
                        } else if (ph != PH_FIRST && to == ED[e].n - 1) {
                            ok = p >= when;      /* (the reference plays it already) */
                            skipped++;
                        } else {
                            run(rc, 2, e, ev, ph, gap, tgt, key, &i);
                            for (z = end; z > 0 && rb[z - 1] == rc[z - 1]; z--)
                                ;
                            if (ph == PH_FIRST) {
                                ok = z == 0;     /* (its slice starts at its first render: with the new points) */
                                first++;
                            } else {
                                /* the same as without the edit up to the new slice, as with its points from there */
                                ok = z <= p && p >= when;
                                split++;
                                changed += p < end;
                            }
                        }
                        if (!ok && (bad++ < 25 || getenv("ALL")))
                            printf("    %s (key %d), %s, %s, %d frames between, note %d: differs at %d (the event at %d)\n",
                                   ED[e].what, key, PHN[ph], EVN[ev], gap, 60 + tgt, p, when);
                    }
            if (bad != was)
                printf("FAIL  %s, %s: %ld\n", ED[e].what, EVN[ev], bad - was);
        }
    printf("    %ld cases: %ld the same to the end as without the edit, %ld before it starts as with the new points, "
           "%ld the same up to the next slice and as with the new points from it (%ld of them differ from no edit there), "
           "%ld only up to the event, %ld silent\n", n, whole, first, split, changed, skipped, silent);
    check("every edit, event, moment and time between: what sounds is never touched, what starts next is the new", !bad);
    check("(each compares sound, and most next slices differ from the old ones)", !silent && changed > split / 4 && n > 2000);
}

/* ---- the rest under a note: the slice modes, steals, samples, banks, a project loaded */
static int same(const float *a, const float *b, int n)
{
    int k;
    for (k = 0; k < n && a[k] == b[k]; k++)
        ;
    return k;
}
static void others(void)
{
    static const uint16_t P[4] = {0, 5000, 30000, 49152};
    static const uint8_t EVEN[2] = {FSM_SLICE8, FSM_SLICE16};
    const smp_t *s = smp_get(smp_factory());
    char what[220];
    int ok = 1, n = 0, k, cnt;
    int32_t pos;
    for (cnt = 0; cnt < 4; cnt++) {              /* an even note, the mode to custom, then another note: custom's slice, from
                                                  * its start; the same note struck again in mono: custom's, from its start */
        const int mono = cnt >= 2;
        start(0, mono ? VM_MONO : VM_LEGATO);
        set(0, s, P, 4);
        par[0][TP_E4] = EVEN[cnt % 2];
        synth_note_on(S, 0, 61, 127, 0, 1);      /* (its slice: 1) */
        go(300);
        par[0][TP_E4] = FSM_SLICEC;
        go(50);
        synth_note_on(S, 0, mono ? 61 : 62, 127, 0, 2);
        go(150);
        k = where(0, &pos);
        ok &= mono ? k == 1 && abs((int)pos - (5000 / 4 + 150 / 2)) < 3 : k == 2 && abs((int)pos - (30000 / 4 + 150 / 2)) < 3;
        n++;
    }
    snprintf(what, sizeof what, "an even note, the mode to custom, then another note or a mono retrigger: custom's slice (%d)", n);
    check(what, ok);
    for (ok = 1, n = 0; n < 40; n++) {           /* stolen before its first render: its fade has none of the thief's points */
        static const uint16_t B[5] = {0, 8000, 20000, 30000, 60000};
        for (int thief = 0; thief < 2; thief++) {
            start(0, VM_POLY);
            synth_limit(S, 1);
            set(1, s, B, thief ? 5 : 0);
            go(n);
            synth_note_on(S, 0, 62, 127, 0, 1);
            synth_note_on(S, 1, 63, 127, 0, 2);
            go(100);
            memcpy(thief ? rb : ra, out, sizeof ra);
        }
        for (k = cnt = 0; k < at; k++)
            cnt += ra[k] != 0.0f;
        if (n == 20)
            printf("    stolen before its first render: %d of 100 frames sound\n", cnt);
        ok &= same(ra, rb, at) == at;
    }
    check("a note stolen before its first render: none of the thief's points", ok);
    {   /* another bank of the same number (the same sound, its root a semitone up), no render between: the note's slice there */
        start(0, VM_POLY);
        par[0][TP_E4] = FSM_SLICE8;
        synth_note_on(S, 0, 62, 127, 0, 1);
        go(500);
        smp_user_drop();
        bank_reset();
        bank_add("none", gen, 8 * SL, 61, 0, SMP_RATE);
        bank_add("own", gen, 8 * SL, 61, 0, SMP_RATE);
        bank_seal();
        bank_attach();
        smp_user_scan();
        go(700);
        k = where(0, &pos);
        snprintf(what, sizeof what, "another bank, the same sample number with another root: the note's slice, %d (1) at %d (%d)", k,
                 (int)pos, 2048 + 700 / 2);
        check(what, k == 1 && pos >= 2048 && pos <= 2048 + 700 / 2 + 3);
        bank_make(0);
    }
    {   /* a bank with a longer sample of the same number and root, no render between: a custom note's slice is the one it
         * started in, to its end there */
        start(0, VM_POLY);
        set(0, s, P, 4);
        synth_note_on(S, 0, 62, 127, 0, 1);      /* (7500..12288) */
        go(500);
        smp_user_drop();
        bank_reset();
        bank_add("none", gen, 8 * 2100, 60, 0, SMP_RATE);
        bank_seal();
        bank_attach();
        smp_user_scan();
        for (n = -1; n < 0 && at < 20000;) {
            go(1);
            if (!synth_sounding(S, 0, NVOICE))
                n = at;
        }
        {   /* (the knob at 64 of 127 plays 0.19 semitones up: the sample's rate is 1/2, flora_prep's (knob / 127 - 1/2) * 48) */
            const int len = (int)ceilf((float)(12288 - 7500) / (0.5f * exp2f((64.0f / 127.0f - 0.5f) * 4.0f)));
            snprintf(what, sizeof what, "another bank, a longer sample of the same number: a custom note plays to the end it had, %d (%d)",
                     n, len);
            check(what, abs(n - len) < 3);
        }
        bank_make(0);
    }
    {   /* stolen by a track with other settings: it sounds through its whole fade, the same whatever they are */
        static const char *const TH[5] = {"the same settings", "8 even slices", "another sample", "an octave up", "an analog track"};
        for (int own = 0; own < 2; own++)
            for (int th = 0; th < 5; th++) {
                int quiet = 0, r;
                for (int t0 = 900; t0 < 964; t0 += 5) {
                    start(0, VM_POLY);
                    synth_limit(S, 1);
                    set(0, s, P, own ? 4 : 0);
                    par[1][TP_E4] = th == 1 ? FSM_SLICE8 : FSM_SLICEC;
                    par[1][TP_E2] = (uint8_t)(smp_factory() + (th == 2));
                    par[1][TP_E3] = th == 3 ? 76 : 64;
                    synth_note_on(S, 0, 62, 127, 0, 1);
                    go(t0);
                    synth_note_on(S, th == 4 ? 3 : 1, 61, 127, 0, 2);
                    go(120);                     /* (a steal's fade is 6 ms from full level) */
                    for (r = 0, k = at - 120; k < at; k++)
                        r = out[k] == 0.0f ? r + 1 : 0, quiet = r > quiet ? r : quiet;
                }
                snprintf(what, sizeof what, "a custom note (%s) stolen by %s: it sounds on through its fade (%d frames silent)",
                         own ? "its track's points" : "8 even", TH[th], quiet);
                check(what, quiet < 4);
            }
    }
    for (ok = 1, n = k = 0; k < 64; k++) {       /* an even note stolen by a custom track: it plays on in its fade, as if its
                                                  * thief were at its mode */
        for (int lap = 0; lap < 2; lap++) {
            start(0, VM_POLY);
            synth_limit(S, 1);
            par[0][TP_E4] = FSM_SLICE16;
            par[1][TP_E4] = lap ? FSM_SLICEC : FSM_SLICE16;
            synth_note_on(S, 0, 60 + 20, 127, 0, 1);
            go(130 + k);
            synth_note_on(S, 1, 61, 127, 0, 2);
            go(120);
            memcpy(lap ? rb : ra, out, sizeof ra);
        }
        ok &= same(ra, rb, at) == at && ra[at - 1] != 0.0f;
        n++;
    }
    snprintf(what, sizeof what, "16 even slices stolen by a custom track (%d): its fade plays on in its slice", n);
    check(what, ok);
    for (int how = 0; how < 3; how++) {          /* its points' memory gone: a project loaded, or a lane freed and used again */
        for (int lap = 0; lap < 2; lap++) {
            start(0, VM_POLY);
            set(0, s, P, 4);
            synth_note_on(S, 0, 62, 127, 0, 1);
            go(700);
            if (lap) {
                synth_cuts[0] = 0;
                memset(&lane[0], 0xA5, sizeof lane[0]);
                if (how)
                    synth_cuts[0] = lane[0].v;   /* (something else there) */
            }
            go(9000);
            memcpy(lap ? rb : ra, out, sizeof ra);
        }
        ok = same(ra, rb, at) == at;
        snprintf(what, sizeof what, "a project loaded under it (its points %s): the same to its end", how ? "other bytes" : "gone");
        check(what, ok && ra[2000] != 0.0f);
    }
    for (ok = 1, n = k = 0; k < 400; k++) {      /* other samples and banks under a note, after an edit, at any moment: finite,
                                                  * in the sample (ASan), and it ends */
        uint32_t r = (uint32_t)k * 2654435761u;
        start(0, (int)(r >> 8) % 3);
        set(0, s, P, 4);
        synth_note_on(S, 0, 60 + (int)(r >> 16) % 5, 127, 0, 1);
        go(1 + (int)(r >> 4) % 1500);
        if (k & 1)
            set(0, s, P, 2 + (k >> 1) % 2);
        if (k % 4 < 2)
            par[0][TP_E2] = (uint8_t)(smp_factory() + 1 + (k & 1) * 5);   /* (the other sample, or none) */
        else {
            if (k & 8)
                smp_user_drop();
            if (k & 16)
                go(37);                          /* (none, for a block) */
            bank_reset();
            bank_add(k & 4 ? "none" : "new", gen, k & 32 ? 1200 : 70, 61, 0, SMP_RATE);
            bank_seal();
            bank_attach();
            smp_user_scan();
        }
        go(30);
        synth_note_on(S, 0, 61, 127, 0, 2);
        for (int lap = 0; lap < 5; lap++) {      /* (the longest slice of two: 30,720 frames) */
            go(9000);
            for (int i = 0; i < at; i++)
                if (!(out[i] < 1.0f && out[i] > -1.0f) && ok) {
                    ok = 0;
                    printf("    case %d: %g at %d\n", k, (double)out[i], i);
                }
            at = 0;
        }
        if (synth_sounding(S, 0, NVOICE)) {
            if (ok)
                printf("    case %d: still sounding\n", k);
            ok = 0;
        }
        if (k % 4 >= 2)
            bank_make(0);
        n++;
    }
    snprintf(what, sizeof what, "another sample, none or another bank under a note, after an edit (%d): in range, and it ends", n);
    check(what, ok);
    {   /* samples so short that 8 even slices are under 32 samples each: a note on the slice that plays doesn't switch */
        bank_reset();
        bank_add("tiny", gen, 200, 60, 0, SMP_RATE);
        bank_seal();
        bank_attach();
        smp_user_scan();
        for (int lap = 0; lap < 2; lap++) {
            start(0, VM_LEGATO);
            synth_note_on(S, 0, 61, 127, 0, 1);
            go(8);
            if (lap)
                synth_note_on(S, 0, 69, 127, 0, 2);
            go(400);
            memcpy(lap ? rb : ra, out, sizeof ra);
        }
        check("8 even slices of 25 samples: a legato note on the slice that plays doesn't switch", same(ra, rb, at) == at);
        bank_make(0);
    }
}

/* ---- the mode changed and a note in the same call (a step's lock and its note), at every frame of a chunk. A voice reads
 * its settings at its chunks (every SY_CHUNK frames from its start): a new voice at its first render, so its note's slice is
 * by the mode that came with it at once; a note on a voice that sounds (mono, legato, back to a held note) is by the old
 * mode till its next chunk, then by the new one, which restarts it at that slice (the index differs between the modes) */
static void mode_note(int lock, int v)
{
    if (lock)
        synth_lock(S, 0, TP_E4, v);
    else
        par[0][TP_E4] = (uint8_t)v;
}
static void locks(void)
{
    static const uint16_t P[4] = {0, 5000, 30000, 49152};
    static const char *const KN[4] = {"a new poly note", "a mono note", "a legato note", "back to a held note (mono)"};
    static const char *const DN[2] = {"8 to custom", "custom to 8"};
    const smp_t *s = smp_get(smp_factory());
    char what[200];
    for (int d = 0; d < 2; d++)
        for (int kind = 0; kind < 4; kind++) {
            int n = 0, bad = 0, first = -1, got = 0, exp = 0;
            for (int lock = 0; lock < 2; lock++)
                for (int off = 0; off < SY_CHUNK; off++) {
                    const int even = d == 0, back = kind == 3, legato = kind == 2;
                    /* 62 is slice 2 of 4 and of 8; 65 is custom's slice 1 (5 % 4) and even slice 5 (of 8): the slice of the
                     * mode that came with the note starts at custom's 1 of 4 (5000 / 4) or at even 5 of 8 */
                    const int a = even ? 5000 / 4 : 5 * SL;
                    const int F = 10 * SY_CHUNK + off;
                    const int wait = kind == 0 ? 0 : (SY_CHUNK - F % SY_CHUNK) % SY_CHUNK;   /* (till the voice's next chunk) */
                    int32_t pos;
                    start(0, kind == 0 ? VM_POLY : legato ? VM_LEGATO : VM_MONO);
                    set(0, s, P, 4);
                    par[0][TP_E4] = (uint8_t)(even ? FSM_SLICE8 : FSM_SLICEC);
                    if (back)
                        synth_note_on(S, 0, 65, 127, 0, 5);
                    synth_note_on(S, 0, 62, 127, 0, 1);
                    go(F);
                    mode_note(lock, even ? FSM_SLICEC : FSM_SLICE8);
                    if (back)
                        synth_note_off(S, 0, 1);
                    else
                        synth_note_on(S, 0, 65, 127, 0, 2);
                    go(150);
                    where(0, &pos);
                    n++;
                    if (abs((int)pos - a - (150 - wait) / 2) > 2) {
                        if (!bad++) {
                            first = off;
                            got = (int)pos;
                            exp = a + (150 - wait) / 2;
                        }
                    }
                }
            snprintf(what, sizeof what, "the mode %s with %s, no render between, %d: %d wrong (the first, %d frames in: at %d, %d)", DN[d],
                     KN[kind], n, bad, first, got, exp);
            check(what, !bad);
        }
}
/* ---- a bank read again while a built-in sample plays (the simulator, the emulator), after an edit: the sample is the same */
static void builtin(void)
{
    static const uint16_t P[4] = {0, 20000, 40000, 50000}, Q[3] = {0, 40000, 50000};
    const smp_t *s = 0;
    int idx, best = -1, k = 0;
    for (idx = 0; idx < smp_factory(); idx++)    /* (the longest; none of these is the bank's: "none", "own") */
        if (smp_get(idx) && (!s || smp_get(idx)->n > s->n))
            s = smp_get(best = idx);
    idx = best;
    for (int lap = 0; lap < 2 && s; lap++) {
        start(0, VM_POLY);
        par[0][TP_E2] = (uint8_t)idx;
        set(0, s, P, 4);
        synth_note_on(S, 0, s->root + 1, 127, 0, 1);
        go(500);
        set(0, s, Q, 3);
        if (lap)
            smp_user_scan();
        go(2000);
        memcpy(lap ? rb : ra, out, sizeof ra);
        for (k = 0; k < at && ra[k] == out[k]; k++)
            ;
    }
    printf("    built-in sample %d (%s, %u long): they differ from frame %d of %d\n", idx, s ? s->name : "-", s ? (unsigned)s->n : 0u, k, at);
    check("a bank read again under a built-in sample's note, after an edit: the same samples", s && k == at && ra[600] != 0.0f);
}

int main(void)
{
    bank_make(0);
    printf("-- the reviewed cases\n");
    reviewed();
    bank_make(0);
    printf("-- the rest\n");
    others();
    printf("-- a mode and a note at once\n");
    locks();
    builtin();
    printf("-- the table\n");
    table();
    printf("%d checks, %d FAILED\n", checks, fails);
    return fails != 0;
}
