/* SPDX-License-Identifier: MPL-2.0 */
/* The vector kit's part with no canvas in it: a sine good to 12 bits. vec.c draws with it (anti-aliased strokes, arcs,
 * dots) on the picture bands. Places are 1/16 px, angles 65536 to the turn. Integers only. */
#pragma once
#include <stdint.h>

/* sin(k pi / 128) * 4096, k = 0 .. 64, and the last twice (vec_sin reads one past the quarter) */
static const uint16_t VEC_QS[66] = {
    0,    101,  201,  301,  401,  501,  601,  700,  799,  897,  995,  1092, 1189, 1285, 1380, 1474, 1567, 1660, 1751, 1842, 1931, 2019,
    2106, 2191, 2276, 2359, 2440, 2520, 2598, 2675, 2751, 2824, 2896, 2967, 3035, 3102, 3166, 3229, 3290, 3349, 3406, 3461, 3513, 3564,
    3612, 3659, 3703, 3745, 3784, 3822, 3857, 3889, 3920, 3948, 3973, 3996, 4017, 4036, 4052, 4065, 4076, 4085, 4091, 4095, 4096, 4096};
static inline int vec_sin(unsigned a)                /* -4096 .. 4096, interpolated between the table's 256ths of a turn */
{
    unsigned p = a & 0x3FFFu, i, f;
    int v;
    if (a & 0x4000u)
        p = 0x4000u - p;
    i = p >> 8, f = p & 255u;
    v = (int)VEC_QS[i] + (((int)VEC_QS[i + 1] - (int)VEC_QS[i]) * (int)f >> 8);
    return a & 0x8000u ? -v : v;
}
static inline int vec_cos(unsigned a) { return vec_sin(a + 0x4000u); }
