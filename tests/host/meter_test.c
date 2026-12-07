/* SPDX-License-Identifier: MPL-2.0 */
/* The level meters' ballistics (app/meter.h, which has no screen in it): a louder input is taken in the frame it comes in,
 * the release is the same number of dB a second at every frame rate and however the frame interval varies, a peak mark
 * holds a second and then falls at the same rate, a still input or a silent bank changes nothing from one frame to the next,
 * and a meter that was not looked at starts clean. meter_test.sh runs this against copies of meter.h with the release tied to
 * the frame and with a short hold: both must fail it. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "meter.h"

static int bad;
static void check(const char *what, int ok)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    bad |= !ok;
}
static uint16_t db_in(int db) { return (uint16_t)((db - MET_FLOOR_DB) * (int)MET_ONE); }
static double units_db(double u) { return u / (double)MET_ONE; }
#define RATE 24u                                     /* dB a second: what the pages use */

typedef struct { met_t m; uint32_t t; } rig_t;
static void rig_start(rig_t *r)
{
    memset(r, 0, sizeof *r);
    r->t = 5000;
    met_frame(&r->m, r->t);
}
/* a frame of ms with meter 0 given `in`: returns the meter */
static uint16_t frame(rig_t *r, uint32_t ms, uint16_t in)
{
    r->t += ms;
    met_frame(&r->m, r->t);
    return met_step(&r->m, 0, in, RATE);
}
/* frames of `ms` (a list of its own, cycled) until `total` ms have gone; the input as given */
static uint32_t run(rig_t *r, const uint32_t *pat, int np, uint32_t total, uint16_t in)
{
    uint32_t el = 0;
    for (int i = 0; el < total; i++) {
        uint32_t ms = pat[i % np];
        frame(r, ms, in);
        el += ms;
    }
    return el;
}

static void test_attack(void)
{
    rig_t r;
    rig_start(&r);
    for (int i = 0; i < 10; i++)
        frame(&r, 16, 0);
    check("a quiet meter takes a loud input in the frame it comes", frame(&r, 16, db_in(-10)) == db_in(-10));
    check("and its peak mark is there too", r.m.pk[0] == db_in(-10));
    check("a louder input still takes over at once", frame(&r, 16, db_in(-3)) == db_in(-3));
    check("a quieter input than the meter changes nothing in the frame (the meter lets go by the clock)",
          frame(&r, 16, db_in(-20)) == db_in(-3) - met_fall(RATE, 16));
}

/* the same fall at 60, 120, 30 frames a second and with the frame varying: units a second of the meter, in dB */
static double fall_rate(const uint32_t *pat, int np)
{
    rig_t r;
    uint32_t el;
    uint16_t a, b;
    rig_start(&r);
    for (int i = 0; i < 4; i++)
        frame(&r, 16, db_in(-6));
    a = r.m.lv[0];
    el = run(&r, pat, np, 400, 0);
    b = r.m.lv[0];
    return units_db((double)(a - b)) * 1000.0 / (double)el;
}
static void test_release(void)
{
    static const uint32_t f60[2] = {16, 17}, f120[1] = {8}, f30[1] = {33}, f240[1] = {4}, jit[8] = {5, 41, 16, 23, 9, 37, 12, 19};
    const double r60 = fall_rate(f60, 2), r120 = fall_rate(f120, 1), r30 = fall_rate(f30, 1), r240 = fall_rate(f240, 1),
                 rj = fall_rate(jit, 8);
    printf("  release: %.2f dB/s at 60 fps, %.2f at 120, %.2f at 30, %.2f at 240, %.2f with the frame varying 5 to 41 ms\n",
           r60, r120, r30, r240, rj);
    check("the release is 24 dB a second at 60 frames a second", r60 > 23.8 && r60 < 24.2);
    check("... at 120", r120 > 23.8 && r120 < 24.2);
    check("... at 30", r30 > 23.8 && r30 < 24.2);
    check("... at 240 (a frame's fall is 25 of 1/256 dB there: the rounding is 2%)", r240 > 23.5 && r240 < 24.6);
    check("... and when the frame interval varies from 5 to 41 ms", rj > 23.8 && rj < 24.2);
    check("so the rate at 120 frames a second is the rate at 30 (a release tied to the frame would differ four times)",
          r120 - r30 < 0.3 && r30 - r120 < 0.3);
}

static void test_hold(void)
{
    rig_t r;
    uint32_t t = 0;
    const uint16_t burst = db_in(-6);
    uint16_t pk_at_900 = 0, pk_at_1100 = 0, pk_at_1500 = 0, prev;
    int smooth = 1, mono = 1, on_bar = 1, caught = 0;
    rig_start(&r);
    for (int i = 0; i < 5; i++)
        frame(&r, 16, 0);
    frame(&r, 16, burst);
    prev = r.m.pk[0];
    while (t < 4000) {
        frame(&r, 16, 0);
        t += 16;
        if (t == 896)
            pk_at_900 = r.m.pk[0];
        if (t == 1104)
            pk_at_1100 = r.m.pk[0];
        if (t == 1504)
            pk_at_1500 = r.m.pk[0];
        if (t > 1100) {
            mono &= r.m.pk[0] <= prev;
            if (r.m.pk[0] > r.m.lv[0])
                smooth &= prev - r.m.pk[0] == met_fall(2u * RATE, 16) || prev - r.m.pk[0] == met_fall(2u * RATE, 16) + 1u ||
                          prev - r.m.pk[0] == met_fall(2u * RATE, 16) - 1u;
        }
        if (r.m.pk[0] == r.m.lv[0])
            caught = 1;
        else
            on_bar &= !caught;                       /* once on the meter the mark stays on it: no second hold */
        prev = r.m.pk[0];
    }
    check("the peak mark holds its value for 900 ms", pk_at_900 == burst);
    check("it has let go by 1100 ms: 104 ms past the hold at 48 dB a second is 5 dB",
          units_db((double)(burst - pk_at_1100)) > 4.4 && units_db((double)(burst - pk_at_1100)) < 5.6);
    check("it falls at 48 dB a second (24 dB in the 504 ms after the hold)",
          units_db((double)(burst - pk_at_1500)) > 23.5 && units_db((double)(burst - pk_at_1500)) < 25.0);
    check("the fall is smooth: a step of the release in every frame, never a jump", smooth && mono);
    check("the mark comes down onto the meter, and once on it stays on it (it is not held a second time)", caught && on_bar);
    check("and both end at nothing", r.m.pk[0] == 0 && r.m.lv[0] == 0);
    {   /* a louder input after the hold starts a new one; the same input as the mark holds it where it is */
        rig_start(&r);
        frame(&r, 16, 0);
        frame(&r, 16, burst);
        for (int i = 0; i < 40; i++)
            frame(&r, 16, 0);
        frame(&r, 16, burst);
        check("an input as loud as the mark renews the hold", r.m.pk[0] == burst && r.m.age[0] == 0);
        for (int i = 0; i < 50; i++)
            frame(&r, 16, 0);
        check("... which then runs a full second from there", r.m.pk[0] == burst);
    }
    {   /* an input between the meter and the mark that has begun to fall: the mark goes on falling */
        uint16_t before;
        rig_start(&r);
        frame(&r, 16, 0);
        frame(&r, 16, burst);
        for (int i = 0; i < 70; i++)
            frame(&r, 16, 0);                        /* 1120 ms: the mark is falling */
        before = r.m.pk[0];
        frame(&r, 16, db_in(-30));
        check("an input under the falling mark does not stop it", r.m.pk[0] < before && r.m.lv[0] >= db_in(-30));
    }
}

static void test_rest(void)
{
    rig_t r;
    uint32_t s = 12345u;
    uint16_t lv0 = 0, pk0 = 0;
    int same = 1;
    rig_start(&r);
    for (int i = 0; i < 3; i++)
        frame(&r, 16, db_in(-20));
    lv0 = r.m.lv[0], pk0 = r.m.pk[0];
    for (int i = 0; i < 300; i++) {
        s = s * 1664525u + 1013904223u;
        frame(&r, 5 + (s >> 24) % 40u, db_in(-20));
        same &= r.m.lv[0] == lv0 && r.m.pk[0] == pk0 && r.m.age[0] == 0;
    }
    check("a steady input changes the meter and its mark in no frame, however the frames fall", same);
    {   /* the whole bank silent: nothing in it moves */
        rig_t q;
        met_t first;
        int still = 1;
        rig_start(&q);
        for (int f = 0; f < 3; f++) {
            q.t += 16;
            met_frame(&q.m, q.t);
            for (int i = 0; i < MET_N; i++)
                met_step(&q.m, i, 0, RATE);
        }
        memcpy(first.lv, q.m.lv, sizeof first.lv), memcpy(first.pk, q.m.pk, sizeof first.pk), memcpy(first.age, q.m.age, sizeof first.age);
        for (int f = 0; f < 500; f++) {
            s = s * 1664525u + 1013904223u;
            q.t += 5 + (s >> 24) % 40u;
            met_frame(&q.m, q.t);
            for (int i = 0; i < MET_N; i++)
                met_step(&q.m, i, 0, RATE);
            still &= !memcmp(first.lv, q.m.lv, sizeof first.lv) && !memcmp(first.pk, q.m.pk, sizeof first.pk) &&
                     !memcmp(first.age, q.m.age, sizeof first.age);
        }
        check("a silent bank is the same bytes after 500 frames: nothing to draw, nothing to dirty", still);
    }
    {   /* a meter that falls to silence stops changing: its shown place is the same from then on */
        rig_t q;
        uint16_t at = 0;
        int still = 1;
        rig_start(&q);
        frame(&q, 16, db_in(-6));
        for (int i = 0; i < 400; i++)
            frame(&q, 16, 0);
        at = q.m.lv[0];
        for (int i = 0; i < 100; i++) {
            frame(&q, 16, 0);
            still &= q.m.lv[0] == at && q.m.pk[0] == at;
        }
        check("a meter that has fallen to nothing and its mark stay there", at == 0 && still);
    }
}

static void test_start(void)
{
    rig_t r;
    rig_start(&r);
    for (int i = 0; i < 5; i++)
        frame(&r, 16, db_in(-3));
    r.t += 400;                                      /* the page was hidden */
    met_frame(&r.m, r.t);
    check("after a gap of 400 ms a meter starts from its input, not from what piled up", met_step(&r.m, 0, db_in(-30), RATE) == db_in(-30));
    check("and so does its mark", r.m.pk[0] == db_in(-30));
    {   /* meter 1 is stepped in one frame and not the next: a thing the page shows later starts clean */
        rig_start(&r);
        for (int i = 0; i < 4; i++) {
            r.t += 16;
            met_frame(&r.m, r.t);
            met_step(&r.m, 0, db_in(-6), RATE);
            met_step(&r.m, 1, db_in(-6), RATE);
        }
        r.t += 16;
        met_frame(&r.m, r.t);
        met_step(&r.m, 0, 0, RATE);                  /* (1 is not stepped in this frame) */
        r.t += 16;
        met_frame(&r.m, r.t);
        met_step(&r.m, 0, 0, RATE);
        check("a meter left out of a frame starts from its input at its next", met_step(&r.m, 1, db_in(-40), RATE) == db_in(-40));
        check("while the one that was stepped goes on falling", r.m.lv[0] == db_in(-6) - 2 * met_fall(RATE, 16));
    }
    {   /* restart: the track shown changed */
        rig_start(&r);
        frame(&r, 16, db_in(-6));
        frame(&r, 16, db_in(-6));
        r.t += 16;
        met_frame(&r.m, r.t);
        met_restart(&r.m, 0);
        check("a restarted meter starts from its input", met_step(&r.m, 0, db_in(-30), RATE) == db_in(-30));
        check("and it falls from there in the frames after", (r.t += 16, met_frame(&r.m, r.t), met_step(&r.m, 0, 0, RATE)) ==
              db_in(-30) - met_fall(RATE, 16));
    }
    {   /* a second step in the frame does not fall twice */
        uint16_t a, b;
        rig_start(&r);
        frame(&r, 16, db_in(-6));
        frame(&r, 16, 0);
        a = r.m.lv[0];
        b = met_step(&r.m, 0, 0, RATE);
        check("a meter stepped twice in a frame falls once", a == b && b == db_in(-6) - met_fall(RATE, 16));
    }
}

static void test_scale(void)
{
    check("the scale: 0 at its low end, the full height at its high end",
          met_h16(db_in(-48), -48, 6, 80) == 0 && met_h16(db_in(6), -48, 6, 80) == 80 * 16);
    check("held between: under the low end 0, over the high end full", met_h16(db_in(-60), -48, 6, 80) == 0 &&
          met_h16(MET_TOP, -48, 6, 80) == 80 * 16 && met_h16(0, -45, -9, 7) == 0);
    check("a quarter of the span is a quarter of the height", met_h16(db_in(-45) + 9 * MET_ONE, -45, -9, 36) == 9 * 16);
}

int main(void)
{
    printf("meter bank: %u bytes (met_t)\n", (unsigned)sizeof(met_t));
    test_attack();
    test_release();
    test_hold();
    test_rest();
    test_start();
    test_scale();
    puts(bad ? "meter_test: FAILED" : "meter_test: all passed");
    return bad;
}
