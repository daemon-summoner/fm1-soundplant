/* SPDX-License-Identifier: MPL-2.0 */
/* Level-meter ballistics with no canvas in it (pages.c draws the bars): a bank of meters stepped once a frame by the page
 * that shows them. A meter takes a louder input at once and lets go at a fixed rate in units a second, so the release is
 * the same at 30 and at 120 frames a second; its peak mark holds MET_HOLD_MS and then falls at twice that rate until it
 * is on the meter, which it then follows. Values are 1/256 of a unit (the pages use dB above MET_FLOOR_DB: 70 dB fit 16 bits). A meter that
 * was not stepped in the frame before starts from its input, so a page's meters begin clean when it is entered, and a
 * gap of MET_GAP_MS or more (the page was hidden) starts them all. Integers only. */
#pragma once
#include <stdint.h>

#define MET_N 14                        /* the meters of a bank (pages.c: a slot a track, then the pictures') */
#define MET_ONE 256u                    /* one unit */
#define MET_FLOOR_DB (-64)              /* the value 0, in dB */
#define MET_TOP (70u * MET_ONE)         /* the loudest input: 6 dB */
#define MET_HOLD_MS 1000u
#define MET_GAP_MS 250u

typedef struct {
    uint32_t ms;                        /* the time of this frame */
    uint16_t dt;                        /* ms since the frame before (0 after a gap) */
    uint16_t seen, now;                 /* bit i: meter i was stepped in the frame before, in this one */
    uint16_t lv[MET_N], pk[MET_N];      /* the meter, its peak mark */
    uint16_t age[MET_N];                /* ms the peak mark has been above the meter, up to 65,535 */
} met_t;

static inline void met_frame(met_t *m, uint32_t ms)
{
    uint32_t gap = ms - m->ms;
    m->ms = ms;
    m->seen = gap > MET_GAP_MS ? 0u : m->now;
    m->now = 0u;
    m->dt = gap > MET_GAP_MS ? 0u : (uint16_t)gap;
}
static inline uint32_t met_fall(uint32_t rate, uint32_t ms)   /* units a fall of `rate` a second takes in ms (at most 250) */
{
    return (ms * rate * MET_ONE + 500u) / 1000u;
}
/* meter i with `in` (0 .. MET_TOP) as this frame's loudest; rate: its fall, units a second. Once a frame: a second call
 * in the same frame returns the meter as it is. */
static inline uint16_t met_step(met_t *m, int i, uint16_t in, uint32_t rate)
{
    const uint16_t bit = (uint16_t)(1u << i);
    uint32_t lv, aged, over;
    if (m->now & bit)
        return m->lv[i];
    m->now |= bit;
    if (!(m->seen & bit)) {
        m->lv[i] = m->pk[i] = in;
        m->age[i] = 0u;
        return in;
    }
    lv = met_fall(rate, m->dt);
    lv = m->lv[i] > lv ? m->lv[i] - lv : 0u;
    if (in > lv)
        lv = in;
    m->lv[i] = (uint16_t)lv;
    if (in >= m->pk[i]) {                       /* (not lv: the mark that has come down to the meter is not held again) */
        m->pk[i] = in;
        m->age[i] = 0u;
        return (uint16_t)lv;
    }
    aged = (uint32_t)m->age[i] + m->dt;
    m->age[i] = aged > 0xFFFFu ? 0xFFFFu : (uint16_t)aged;
    over = aged > MET_HOLD_MS ? aged - MET_HOLD_MS : 0u;        /* the part of this frame after the hold */
    if (over) {
        uint32_t pk = met_fall(2u * rate, over < m->dt ? over : m->dt);
        pk = m->pk[i] > pk ? m->pk[i] - pk : 0u;
        m->pk[i] = (uint16_t)(pk > lv ? pk : lv);
    }
    return (uint16_t)lv;
}
/* meter i starts from its input at its next step (a thing other than the one it showed is shown by it) */
static inline void met_restart(met_t *m, int i) { m->seen &= (uint16_t)~(1u << i); }
/* value q's height in 1/16 px on a scale that is 0 at lo_db and px pixels at hi_db, held between */
static inline int32_t met_h16(uint32_t q, int lo_db, int hi_db, int32_t px)
{
    const int32_t lo = (lo_db - MET_FLOOR_DB) * (int32_t)MET_ONE, span = (hi_db - lo_db) * (int32_t)MET_ONE;
    int32_t d = (int32_t)q - lo;
    d = d < 0 ? 0 : d > span ? span : d;
    return d * px * 16 / span;
}
