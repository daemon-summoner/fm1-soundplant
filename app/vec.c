/* SPDX-License-Identifier: MPL-2.0 */
/* The vector kit: anti-aliased integer drawing on the picture bands (gfx_soundplant.c pic_next), for pictures drawn as
 * shapes. Every call takes places in 1/16 px of the 240-wide picture, a colour (5-6-5; each shape spreads it over a word,
 * vec_sp: the fields kept apart, so one multiply a pixel blends all three) and a strength a of 32, and draws only the rows
 * the band holds, so a shape off the band costs a few compares. light adds the colour over what is there instead of
 * covering it. An edge is a pixel wide; its coverage comes from the squared distance, so no pixel takes a square root. */
#include "vec.h"
#define VEC_MASK 0x07E0F81Fu

static inline uint32_t vec_sp(uint16_t c) { return ((uint32_t)c | (uint32_t)c << 16) & VEC_MASK; }
static inline uint16_t vec_un(uint32_t q) { return (uint16_t)(q | q >> 16); }
static __attribute__((noinline)) void vec_px(uint16_t *px, uint32_t cs, unsigned a, int light)
{
    uint32_t p = vec_sp(swap16(*px)), o;
    if (light) {                                     /* a carry out of red or blue fills its field; out of green, its */
        uint32_t c, d;
        o = p + ((cs * a >> 5) & VEC_MASK);
        c = o & ((1u << 16) | (1u << 5)), d = o & 0x08000000u;
        o |= c - (c >> 5);
        o |= d - (d >> 6);
    } else
        o = (p * (32u - a) + cs * a) >> 5;
    *px = swap16(vec_un(o & VEC_MASK));
}
static int vec_lo(void) { return cv_y0 - cv_oy < 0 ? 0 : (int)(cv_y0 - cv_oy); }   /* the picture rows this band holds: [lo, hi) */
static int vec_hi(void) { return (int)(cv_y1 - cv_oy); }
static uint16_t *vec_row(int y)                      /* picture row y on the canvas, 0 when another band has it */
{
    int32_t r = y + cv_oy;
    return r < cv_y0 || r >= cv_y1 ? 0 : &cv_px[(uint32_t)r * cv_w];
}
static unsigned vec_isqrt(uint32_t n)
{
    unsigned r = 0, b = 1u << 30;
    while (b > n)
        b >>= 2;
    for (; b; b >>= 2)
        if (n >= r + b)
            n -= r + b, r = (r >> 1) + b;
        else
            r >>= 1;
    return r;
}
static inline int vec_min(int a, int b) { return a < b ? a : b; }
static inline int vec_max(int a, int b) { return a > b ? a : b; }

/* the part of the box [x0, x1] x [y0, y1] (pixels) on the picture and the band, as loop bounds */
static __attribute__((noinline)) int vec_box(int *x0, int *y0, int *x1, int *y1)
{
    *x0 = vec_max(*x0, 0), *x1 = vec_min(*x1, 239), *y0 = vec_max(*y0, vec_lo()), *y1 = vec_min(*y1, vec_hi() - 1);
    return *x0 <= *x1 && *y0 <= *y1;
}

/* picture row y, pixels [x0, x1) of it, covered by colour c (5-6-5) */
static __attribute__((noinline)) void vec_fill(int y, int x0, int x1, uint16_t c)
{
    uint16_t *row = vec_row(y), w = swap16(c);
    x0 = vec_max(x0, 0), x1 = vec_min(x1, 240);
    if (!row)
        return;
    for (int x = x0; x < x1; x++)
        row[x] = w;
}

/* the pixel at u along a stroke's longer axis and v across it (steep: the rows are the longer axis) */
static __attribute__((noinline)) void vec_tap(int u, int v, int steep, uint32_t cs, unsigned a)
{
    int x = steep ? v : u, y = steep ? u : v;
    uint16_t *row;
    if (!a || x < 0 || x > 239 || !(row = vec_row(y)))
        return;
    vec_px(&row[x], cs, a, 0);
}
/* a line from (x0, y0) to (x1, y1), a pixel wide, a of 32 at its core and a quarter of that on the pixel either side (soft:
 * half of it, a glow): one step a pixel along its longer axis, no square root and no division a pixel */
static __attribute__((noinline)) void vec_stroke(int x0, int y0, int x1, int y1, uint16_t c, unsigned a, int soft)
{
    int steep = vec_max(y0 - y1, y1 - y0) > vec_max(x0 - x1, x1 - x0), dx, dy, slope, g = (int)(a >> (soft ? 1 : 2));
    uint32_t cs = vec_sp(c);
    if (vec_max(y0, y1) < vec_lo() * 16 - 48 || vec_min(y0, y1) > vec_hi() * 16 + 48)
        return;
    if (steep) {
        int t = x0;
        x0 = y0, y0 = t, t = x1, x1 = y1, y1 = t;
    }
    if (x1 < x0) {
        int t = x0;
        x0 = x1, x1 = t, t = y0, y0 = y1, y1 = t;
    }
    dx = x1 - x0, dy = y1 - y0;
    slope = dx ? dy * 4096 / dx : 0;
    for (int u = x0 >> 4; u <= x1 >> 4; u++) {
        int xc = vec_min(vec_max(u * 16 + 8, x0), x1), yy = y0 + (slope * (xc - x0) >> 12) - 8, v = yy >> 4, f = yy - v * 16;
        vec_tap(u, v, steep, cs, (a * (unsigned)(16 - f) + 8u) >> 4);
        vec_tap(u, v + 1, steep, cs, (a * (unsigned)f + 8u) >> 4);
        vec_tap(u, v - 1, steep, cs, ((unsigned)g * (unsigned)(16 - f) + 8u) >> 4);
        vec_tap(u, v + 2, steep, cs, ((unsigned)g * (unsigned)f + 8u) >> 4);
    }
}

/* what one wire keeps across its columns: steep (its rows are the long axis), sc = sqrt(1 + slope^2) and k = 1 / sc (1/4096),
 * and its colour spread */
typedef struct { int steep, k, sc; uint32_t cs; } vec_ln_t;
/* the pixels across a wire at u along it (steep: its row), centred on yc (1/16 px): each takes the share of a (512 is 32) that
 * its distance to the line leaves under e (half a width and a pixel's edge), at most a pixel */
static __attribute__((noinline)) void vec_run(const vec_ln_t *l, int u, int yc, int e, int a)
{
    int r = e * l->sc >> 12, v0 = vec_max((yc - r) >> 4, l->steep ? 0 : vec_lo()), v1 = vec_min((yc + r) >> 4, l->steep ? 239 : vec_hi() - 1),
        s = l->steep ? 1 : (int)cv_w;
    uint16_t *p;
    if (v0 > v1)
        return;
    p = l->steep ? vec_row(u) + v0 : vec_row(v0) + u;
    for (int v = v0; v <= v1; v++, p += s) {
        int d = v * 16 + 8 - yc, c = vec_min(e - ((d < 0 ? -d : d) * l->k >> 12), 16);
        if (c > 0)
            vec_px(p, l->cs, (unsigned)(a * c + 128) >> 8, 0);
    }
}
/* a stroke of a curve: from (x0, y0) to (x1, y1), hw (1/16 px) the half-width of its core, and with halo a light one of the
 * same colour 2.5 px either side under it. Each pixel along its longer axis takes its share of the stroke by its distance
 * across it. Half-open by the pixel's middle, so a curve of strokes blends each column once; end_only: just the column the
 * stroke leaves out (a curve turning to the other axis would notch there). Returns 1 if it walked the rows. */
static __attribute__((noinline)) int vec_wire(int x0, int y0, int x1, int y1, uint16_t c, int hw, int halo, int end_only)
{
    int steep = vec_max(y0 - y1, y1 - y0) > vec_max(x0 - x1, x1 - x0), back = 0, slope, lo, hi;
    vec_ln_t l;
    if (vec_max(y0, y1) < vec_lo() * 16 - 96 || vec_min(y0, y1) > vec_hi() * 16 + 96 || vec_max(x0, x1) < -96 || vec_min(x0, x1) > 3936)
        return steep;
    if (steep) {
        int t = x0;
        x0 = y0, y0 = t, t = x1, x1 = y1, y1 = t;
    }
    if (x0 > x1) {
        int t = x0;
        x0 = x1, x1 = t, t = y0, y0 = y1, y1 = t;
        back = 1;
    }
    slope = x1 > x0 ? (y1 - y0) * 4096 / (x1 - x0) : 0;
    l.steep = steep, l.cs = vec_sp(c);
    l.sc = 4096 + (1697 * (slope * slope >> 12) >> 12);   /* sqrt(1 + k^2), to within a percent */
    l.k = 16777216 / l.sc;
    lo = back ? ((x0 - 8) >> 4) + 1 : (x0 + 7) >> 4;
    hi = back ? (x1 - 8) >> 4 : ((x1 + 7) >> 4) - 1;
    if (end_only)
        lo = hi = back ? lo - 1 : hi + 1;
    for (int u = vec_max(lo, steep ? vec_lo() : 0); u <= vec_min(hi, steep ? vec_hi() - 1 : 239); u++) {
        int yc = y0 + (slope * (u * 16 + 8 - x0) >> 12);
        if (halo)
            vec_run(&l, u, yc, 48, 88);
        vec_run(&l, u, yc, hw + 8, 512);
    }
    return steep;
}
/* the ink c over h rows from row y of column x, fading from the top (foot: from the foot) to the other end, 7/16 of c at its
 * strongest; a share to 1/256 of each field, as a long soft slope shows no step at 1/32 */
static __attribute__((noinline)) void vec_fade(int x, int y, int h, int foot, uint16_t c)
{
    int i0 = vec_max(0, vec_lo() - y), i1 = vec_min(h, vec_hi() - y), inv = 65536 / (h > 0 ? h : 1);
    uint32_t crb = (c & 31u) | (uint32_t)(c >> 11) << 16, cg = c >> 5 & 63u;   /* red and blue 16 bits apart: one multiply for both */
    uint16_t *p;
    if (i0 >= i1 || x < 0 || x > 239)
        return;
    p = vec_row(y + i0) + x;
    for (int i = i0; i < i1; i++, p += cv_w) {
        unsigned t = (unsigned)((foot ? i + 1 : h - i) * inv >> 8), a = ((t * t >> 8) + t) * 56u >> 8, bg = swap16(*p);
        uint32_t rb = ((bg & 31u) | (bg >> 11) << 16) * (256u - a) + crb * a, g = ((bg >> 5 & 63u) * (256u - a) + cg * a) >> 8;
        *p = swap16((uint16_t)((rb >> 8 & 31u) | (rb >> 24 & 31u) << 11 | g << 5));
    }
}

/* a dot of radius r (1/16 px) at (cx, cy), its edge a pixel wide */
static __attribute__((noinline)) void vec_disc(int cx, int cy, int r, uint16_t c, unsigned a, int light)
{
    uint32_t cs = vec_sp(c);
    int ro = r + 8, ri = r > 8 ? r - 8 : 0, ro2 = ro * ro, ri2 = ri * ri, inv = 2097152 / (ro2 - ri2), xa = (cx - ro) >> 4, xb = (cx + ro) >> 4,
        ya = (cy - ro) >> 4, yb = (cy + ro) >> 4;
    if (!vec_box(&xa, &ya, &xb, &yb))
        return;
    for (int y = ya; y <= yb; y++) {
        uint16_t *row = vec_row(y);
        int dy = y * 16 + 8 - cy, dy2 = dy * dy;
        for (int x = xa; x <= xb; x++) {
            int dx = x * 16 + 8 - cx, d2 = dx * dx + dy2, c;
            if (d2 >= ro2)
                continue;
            c = (d2 <= ri2 ? 32 : (ro2 - d2) * inv >> 16) * (int)a >> 5;
            if (c)
                vec_px(&row[x], cs, (unsigned)c, light);
        }
    }
}

/* light round (cx, cy): four dots one inside another, each adding a, their radii (r at most) as a square's falloff has them */
static void vec_glow(int cx, int cy, int r, uint16_t c, unsigned a)
{
    for (int k = 0; k < 4; k++)
        vec_disc(cx, cy, r * (13 - 3 * k) >> 4, c, a, 1);
}

/* the arc of radius r round (cx, cy) from angle a0 on, sweep of 256 to the turn (256: all of it): strokes, a 32nd of a turn each */
static __attribute__((noinline)) void vec_arc(int cx, int cy, int r, unsigned a0, unsigned sweep, uint16_t c, unsigned a)
{
    int x = cx + (r * vec_cos(a0 << 8) >> 12), y = cy + (r * vec_sin(a0 << 8) >> 12);
    for (unsigned k = 0; k < sweep;) {
        int nx, ny;
        k = k + 8u < sweep ? k + 8u : sweep;
        nx = cx + (r * vec_cos((a0 + k) << 8) >> 12), ny = cy + (r * vec_sin((a0 + k) << 8) >> 12);
        vec_stroke(x, y, nx, ny, c, a, 0);
        x = nx, y = ny;
    }
}

/* a rounded box: the box [x0, x1] x [y0, y1] grown by r, its edge a pixel wide (a bar or a tick: a line grown; a dot: a
 * point). w > 0: only the outline, w deep inside the edge. Along the straight part of a row every pixel has the same
 * coverage, so that is worked out once a row, and an outline's inside is skipped at the cost of one test */
typedef struct { int ro2, ri2, inv, qo2, qi2, qinv; } vec_pl_t;
static inline __attribute__((always_inline)) int vec_pk(const vec_pl_t *s, int d2)     /* coverage 0 .. 32 at squared distance d2 */
{
    int k;
    if (d2 >= s->ro2)
        return 0;
    k = d2 <= s->ri2 ? 32 : (s->ro2 - d2) * s->inv >> 16;
    if (s->qo2)
        k -= d2 <= s->qi2 ? 32 : d2 >= s->qo2 ? 0 : (s->qo2 - d2) * s->qinv >> 16;
    return k;
}
static inline __attribute__((always_inline)) void vec_put(uint16_t *px, uint32_t cs, uint16_t c, int k)
{
    if (k >= 32)
        *px = swap16(c);
    else if (k > 0)
        *px = swap16(vec_un(((vec_sp(swap16(*px)) * (32u - (unsigned)k) + cs * (unsigned)k) >> 5) & VEC_MASK));
}
static __attribute__((noinline)) void vec_pill(int x0, int y0, int x1, int y1, int r, int w, uint16_t c)
{
    uint32_t cs = vec_sp(c);
    int ro = r + 8, ri = r > 8 ? r - 8 : 0, qo = r - w + 8, qi = qo > 16 ? qo - 16 : 0, xa = (x0 - ro) >> 4, xb = (x1 + ro) >> 4,
        ya = (y0 - ro) >> 4, yb = (y1 + ro) >> 4, rl, rr;
    vec_pl_t s = {ro * ro, ri * ri, 0, w && qo > 0 ? qo * qo : 0, qi * qi, 0};
    s.inv = 2097152 / (s.ro2 - s.ri2);
    s.qinv = s.qo2 ? 2097152 / (s.qo2 - s.qi2) : 0;
    if (!vec_box(&xa, &ya, &xb, &yb))
        return;
    rl = vec_max((x0 + 7) >> 4, xa), rr = vec_min((x1 - 8) >> 4, xb);
    for (int y = ya; y <= yb; y++) {
        uint16_t *row = vec_row(y);
        int py = y * 16 + 8, dy = py < y0 ? y0 - py : py > y1 ? py - y1 : 0, dy2 = dy * dy, km = vec_pk(&s, dy2);
        for (int x = xa; x <= xb; x++) {
            if (x == rl && rl <= rr) {
                if (km >= 32)
                    for (uint16_t wc = swap16(c); x <= rr; x++)
                        row[x] = wc;
                else if (km > 0)
                    for (; x <= rr; x++)
                        vec_put(&row[x], cs, c, km);
                x = rr;
                continue;
            }
            {
                int px = x * 16 + 8, dx = px < x0 ? x0 - px : px > x1 ? px - x1 : 0;
                vec_put(&row[x], cs, c, vec_pk(&s, dx * dx + dy2));
            }
        }
    }
}

/* cv_round's shape (whole pixels, a corner radius of r pixels) with the kit's edge: vec_round filled, vec_ring its outline a pixel wide */
static void vec_rr(int x, int y, int w, int h, int r, int w16, uint16_t c)
{
    int q = vec_min(r * 16, vec_min(w, h) * 8);
    vec_pill(x * 16 + q, y * 16 + q, (x + w) * 16 - q, (y + h) * 16 - q, q, w16, c);
}
#define vec_round(x, y, w, h, r, c) vec_rr(x, y, w, h, r, 0, c)
#define vec_ring(x, y, w, h, r, c) vec_rr(x, y, w, h, r, 16, c)
