/* SPDX-License-Identifier: MPL-2.0 */
/* The sub-pixel drawing and the springs (app/gfx_soundplant.c), and the vector kit's curve strokes, fades and dots
 * (app/vec.c): a shape or a line of text moved by a sixteenth of a pixel
 * keeps its ink and its centre moves by that sixteenth (so it fades from one pixel to the next); a whole-pixel
 * position draws as the integer primitive; a spring lands where it should whatever the frame time. The canvas is the
 * real one (base/device/gfx.c over gfx_soundplant.c); the fonts are the generated ones (tools/gen_font.py). The vector
 * kit's rounded shapes (app/vec.c) are drawn in the real bands and checked pixel by pixel against their definition. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define __attribute__(x)
#define APP_CANVAS_PX (240u * 60u)
static void lcd_sync(void) {}
#define VH 150                                       /* the vector kit's test picture: 240 x 150 px, its bands 60, 60 and 30 rows */
static uint16_t vshot[240u * VH];                    /* what the bands sent, as the panel would have them */
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    for (uint32_t r = 0; r < h; r++)
        if (x + w <= 240u && y + r < VH)
            memcpy(&vshot[(y + r) * 240u + x], &px[r * w], w * sizeof px[0]);
}
#include "gfx.c"
#define RES_TAG(a, b, c, d) ((uint32_t)(a) | (uint32_t)(b) << 8 | (uint32_t)(c) << 16 | (uint32_t)(d) << 24)
static uint8_t *face_l;                              /* face L as the resource region holds it (argv[1]) */
static uint32_t face_l_len;
static const uint8_t *res_data(uint32_t t, uint32_t n) { return t == RES_TAG('L', 'F', 'L', '1') && n == face_l_len ? face_l : NULL; }
static const char *gfx_audit_where(void) { return "gfx_test"; }
#include "gfx_soundplant.c"
#include "vec.c"

static int bad;
static void check(const char *what, int ok)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    bad |= !ok;
}

#define W 140
#define H 48
static const uint16_t WHITE_G = 63u << 5;            /* green at its most: coverage reads as g / 63 */
static void clear(void) { soundplant_begin(W, H, C_BLACK); }
static uint32_t green(int x, int y) { return (swap16(cv_px[y * W + x]) >> 5) & 63u; }

/* the ink drawn, in pixels (each pixel's green over 63; a partly covered pixel's cut-off half step added back), and
 * its centre */
typedef struct { double ink, cx, cy; int partial; } ink_t;
static ink_t measure(void)
{
    ink_t m = {0, 0, 0, 0};
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            uint32_t g = green(x, y);
            double v;
            if (!g)
                continue;
            v = (g < 63u ? (double)g + 0.5 : 63.0) / 63.0;
            m.partial += g < 63u;
            m.ink += v, m.cx += v * (x + 0.5), m.cy += v * (y + 0.5);
        }
    m.cx /= m.ink, m.cy /= m.ink;
    return m;
}

static void test_rectf(void)
{
    int worst_ink = 0, worst_cx = 0, worst_cy = 0;
    int exact = 1;
    for (int k = 0; k < 16; k++) {
        const int w = 20 * 16 + 5, h = 9 * 16 + 7;   /* 20.31 x 9.44 px */
        ink_t a, b;
        clear();
        cv_rectf(10 * 16 + k, 5 * 16, w, h, WHITE_G);
        a = measure();
        clear();
        cv_rectf(10 * 16, 5 * 16 + k, w, h, WHITE_G);
        b = measure();
        if (fabs(a.ink - w * h / 256.0) > a.partial * 0.5 / 63.0 + 0.01 || fabs(b.ink - w * h / 256.0) > b.partial * 0.5 / 63.0 + 0.01)
            worst_ink = 1;
        if (fabs(a.cx - (10.0 + k / 16.0 + w / 32.0)) > 0.02)
            worst_cx = 1;
        if (fabs(b.cy - (5.0 + k / 16.0 + h / 32.0)) > 0.02)
            worst_cy = 1;
    }
    check("cv_rectf: every sixteenth of a pixel keeps the area (to the blend's own rounding)", !worst_ink);
    check("cv_rectf: its centre moves by the offset, in x", !worst_cx);
    check("cv_rectf: its centre moves by the offset, in y", !worst_cy);
    for (int k = 0; k < 4; k++) {                    /* a whole-pixel place is cv_rect's */
        static uint16_t ref[W * H];
        clear();
        cv_rect(7 + k, 3, 25, 11, WHITE_G);
        memcpy(ref, cv_px, sizeof ref);
        clear();
        cv_rectf((7 + k) * 16, 3 * 16, 25 * 16, 11 * 16, WHITE_G);
        exact &= !memcmp(ref, cv_px, sizeof ref);
    }
    check("cv_rectf: a whole-pixel place is byte-identical to cv_rect", exact);
    clear();
    cv_rectf(8, 16, 16 * 16, 16 * 16, WHITE_G);     /* 16 px wide, half a pixel in: the edge columns at half */
    check("cv_rectf: half a pixel in lights the edge pixels at half", green(0, 1) == 31u && green(1, 1) == 63u && green(16, 1) == 31u && green(17, 1) == 0);
    clear();
    cv_rectf(-40, -40, 200 * 16, 200 * 16, WHITE_G);
    check("cv_rectf: bigger than and off the canvas is clipped, whole", green(0, 0) == 63u && green(W - 1, H - 1) == 63u);
}

static void test_pillf(void)
{
    int ok_area = 1, ok_shape = 1, ok_int = 1;
    double base = 0;
    for (int k = 0; k < 16; k++) {
        const int w = 30 * 16, h = 14 * 16, r = 7 * 16;   /* a pill */
        ink_t a;
        clear();
        cv_pillf(10 * 16 + k, 5 * 16 + k, w, h, r, WHITE_G);
        a = measure();
        if (!k)
            base = a.ink;
        if (fabs(a.ink - base) > 1.2)
            ok_area = 0;
        if (fabs(a.cx - (10.0 + k / 16.0 + 15.0)) > 0.03 || fabs(a.cy - (5.0 + k / 16.0 + 7.0)) > 0.03)
            ok_shape = 0;
    }
    /* the pill's area: a 30 x 14 box with its four corners cut to a 7 px radius */
    check("cv_pillf: the area is the pill's (30 x 14, radius 7) within 1 %", fabs(base - (30.0 * 14.0 - (4.0 - M_PI) * 49.0)) < 4.2);
    check("cv_pillf: a sixteenth of a pixel at a time keeps the area", ok_area);
    check("cv_pillf: its centre moves by the offset", ok_shape);
    clear();
    cv_pillf(10 * 16, 5 * 16, 30 * 16, 14 * 16, 0, WHITE_G);
    {
        static uint16_t ref[W * H];
        memcpy(ref, cv_px, sizeof ref);
        clear();
        cv_rect(10, 5, 30, 14, WHITE_G);
        ok_int &= !memcmp(ref, cv_px, sizeof ref);
    }
    check("cv_pillf: radius 0 is the rectangle", ok_int);
    clear();
    cv_pillf(10 * 16, 5 * 16, 30 * 16, 14 * 16, 7 * 16, WHITE_G);
    check("cv_pillf: the corner is rounded (its first pixel stays dark) and the middle is whole",
          green(10, 5) < 20u && green(25, 12) == 63u && green(12, 12) == 63u);
}

static void test_add(void)
{
    clear();
    cv_rect(0, 0, 4, 1, RGB(120, 120, 120));
    cv_add(0, 0, RGB(255, 255, 255), 256);
    cv_add(1, 0, RGB(0, 0, 0), 256);
    cv_add(2, 0, RGB(255, 255, 255), 128);
    check("cv_add: a colour added to a light pixel stops at white, black adds nothing, half adds half",
          swap16(cv_px[0]) == 0xFFFFu && swap16(cv_px[1]) == RGB(120, 120, 120) &&
              (swap16(cv_px[2]) >> 11) == (RGB(120, 120, 120) >> 11) + 15u);
}

static void text_at(int x16, int y16, const soundplant_font_t *f, const char *s)
{
    clear();
    soundplant_text_f(x16, y16, f, s, WHITE_G);
}
static void test_text(void)
{
    static const soundplant_font_t *const FACES[3] = {&LFONT_S, &LFONT_L, &LFONT_L20};
    static const char *const NAMES[3] = {"face S", "face L", "face L20 (drawn from L)"};
    for (int f = 0; f < 3; f++) {
        const soundplant_font_t *face = FACES[f];
        ink_t a0, ak;
        int ink_ok = 1, cx_ok = 1, cy_ok = 1;
        char what[96];
        text_at(4 * 16, 4 * 16, face, "Wave 12");
        a0 = measure();
        for (int k = 1; k < 16; k++) {
            text_at(4 * 16 + k, 4 * 16, face, "Wave 12");
            ak = measure();
            if (fabs(ak.ink - a0.ink) > 0.015 * a0.ink)
                ink_ok = 0;
            if (fabs((ak.cx - a0.cx) - k / 16.0) > 0.04 || fabs(ak.cy - a0.cy) > 0.04)
                cx_ok = 0;
            text_at(4 * 16, 4 * 16 + k, face, "Wave 12");
            ak = measure();
            if (fabs(ak.ink - a0.ink) > 0.015 * a0.ink)
                ink_ok = 0;
            if (fabs((ak.cy - a0.cy) - k / 16.0) > 0.04 || fabs(ak.cx - a0.cx) > 0.04)
                cy_ok = 0;
        }
        snprintf(what, sizeof what, "soundplant_text_f %s: every sixteenth of a pixel, either way, keeps the ink within 1.5 %%", NAMES[f]);
        check(what, ink_ok);
        snprintf(what, sizeof what, "soundplant_text_f %s: the ink's centre moves by the offset, in x", NAMES[f]);
        check(what, cx_ok);
        snprintf(what, sizeof what, "soundplant_text_f %s: the ink's centre moves by the offset, in y", NAMES[f]);
        check(what, cy_ok);
    }
    {
        static uint16_t p0[W * H], p1[W * H], pi[W * H];
        int32_t end;
        text_at(4 * 16, 4 * 16, &LFONT_S, "Wave 12");
        memcpy(p0, cv_px, sizeof p0);
        clear();
        end = soundplant_text(4, 4, &LFONT_S, "Wave 12", WHITE_G);
        memcpy(pi, cv_px, sizeof pi);
        check("soundplant_text is soundplant_text_f at a whole pixel, and returns the pen's whole end", !memcmp(p0, pi, sizeof p0) && end == 4 + soundplant_text_w(&LFONT_S, "Wave 12"));
        text_at(5 * 16, 4 * 16, &LFONT_S, "Wave 12");
        memcpy(p1, cv_px, sizeof p1);
        text_at(4 * 16 + 16, 4 * 16, &LFONT_S, "Wave 12");
        check("soundplant_text_f: sixteen sixteenths is the next pixel, exactly", !memcmp(p1, cv_px, sizeof p1));
        text_at(4 * 16 + 8, 4 * 16, &LFONT_S, "Wave 12");
        check("soundplant_text_f: half a pixel is neither of its neighbours", memcmp(p0, cv_px, sizeof p0) && memcmp(p1, cv_px, sizeof p1));
    }
    {
        int clipped_ok;
        clear();
#ifdef GFX_AUDIT
        ga_on = 0;                                   /* (the audit would report the clip it is asked for) */
#endif
        soundplant_text_f(-3 * 16 - 5, -2 * 16 - 9, &LFONT_L, "Wave 12", WHITE_G);   /* partly off the canvas, fractionally */
        clipped_ok = measure().ink > 1.0;
        check("soundplant_text_f: text over the canvas's edge is clipped, not lost", clipped_ok);
    }
}

static void test_spring(void)
{
    spring_t a = {0, 0, 40}, b = {0, 0, 40}, c = {0, 0, 40};
    double worst = 0;
    int mono = 1, moving, still = 0;
    for (int i = 0; i < 4; i++)                      /* 64 ms in 16 ms, in 8 ms, and in one step */
        spring_step(&a, 0.016f, 40.0f);
    for (int i = 0; i < 8; i++)
        spring_step(&b, 0.008f, 40.0f);
    spring_step(&c, 0.064f, 40.0f);
    worst = fmax(fabs(a.x - b.x), fabs(a.x - c.x));
    check("spring: 64 ms in frames of 16, of 8 and in one lands on the same place (within 1e-3 px)", worst < 1e-3);
    check("spring: the velocity agrees too", fabs(a.v - b.v) < 0.05 && fabs(a.v - c.v) < 0.05);
    {
        spring_t s = {0, 0, 40};                     /* from rest it only ever approaches */
        double prev = 0;
        for (int i = 0; i < 100; i++) {
            moving = spring_step(&s, 0.016f, 22.0f);
            mono &= s.x >= prev - 1e-6 && s.x <= 40.0f + 1e-6;
            prev = s.x;
            if (!moving && !still)
                still = i + 1;
        }
        check("spring: from rest it never passes its target", mono);
        check("spring: 40 px at rate 22 is settled within 0.6 s, and exactly on its target", still > 0 && still * 0.016 < 0.6 && s.x == 40.0f && s.v == 0.0f);
    }
    {
        spring_t s = {0, 0, 40};
        int n = 0;
        while (spring_step(&s, 0.016f, 40.0f) && n < 100)
            n++;
        check("spring: 40 px at rate 40 is settled within 0.3 s", n * 0.016 < 0.3 && s.x == 40.0f);
    }
    {
        spring_t s = {0, 0, 100};                    /* retargeted back at its fastest: it turns without passing the new target */
        double over = 0;
        for (int i = 0; i < 4; i++)
            spring_step(&s, 0.016f, 22.0f);
        s.to = 0.0f;
        for (int i = 0; i < 100; i++) {
            spring_step(&s, 0.016f, 22.0f);
            if (s.x < over)
                over = s.x;
        }
        check("spring: a retarget back the way it came ends on the target, the overshoot under the speed over the rate",
              s.x == 0.0f && -over < 1.2 * 200.0 / 22.0 + 0.5);
    }
    {
        spring_t s = {5, 0, 5};
        check("spring: at its target it is still, and stays", !spring_step(&s, 0.016f, 40.0f) && s.x == 5.0f);
    }
}

static void test_ring(void)
{
    double worst = 0, over = 0;
    int signs = 0, last = 0, rest_at = 0;
    for (int ms = 0; ms <= 700; ms++) {              /* a pluck of 3 px, 7 Hz, tau 120 ms */
        double want = 3.0 * exp(-ms / 120.0) * sin(2.0 * M_PI * 7.0 * ms * 0.001), got = ring_at((float)ms, 3.0f, 7.0f, 120.0f);
        double env = 3.0 * exp(-ms / 120.0);
        if (env >= 0.03)                             /* (under 1/32 px the form is cut to nothing) */
            worst = fmax(worst, fabs(got - want));
        over = fmax(over, fabs(got) - env);
        if (got != 0.0 && ms > 0) {
            int sg = got > 0.0 ? 1 : -1;
            signs += sg != last && last != 0;
            last = sg;
            rest_at = ms;
        }
    }
    check("ring_at: it is the decaying sine, e^(-t/tau) sin(2 pi f t), to 1e-3 px", worst < 1e-3);
    check("ring_at: it never passes its envelope", over < 1e-4);
    check("ring_at: it rings (the sign turns over and over before it rests), unlike a critically damped spring", signs >= 3);
    check("ring_at: 3 px at tau 120 ms moves to 553 ms (where the envelope meets 1/32 px) and is exactly 0 after it", rest_at >= 540 && rest_at <= 554);
    check("ring_at: before the pluck (negative time) it is 0, and a negated pluck mirrors it",
          ring_at(-5.0f, 3.0f, 7.0f, 120.0f) == 0.0f && ring_at(40.0f, -3.0f, 7.0f, 120.0f) == -ring_at(40.0f, 3.0f, 7.0f, 120.0f));
}

static uint32_t lcg(uint32_t *s) { return *s = *s * 1664525u + 1013904223u; }

static void test_scope(void)
{
    static int16_t ring[256];
    const uint32_t mask = 255u, span = 256u - SC_GUARD;
    int oracle_ok = 1, range_ok = 1, edge_ok = 1;
    uint32_t seed = 7u, w;
    for (uint32_t i = 0; i < 256u; i++)               /* a tone of 40 samples a cycle, written up to w = 1000 */
        ring[i] = 0;
    for (uint32_t i = 0; i < 1000u; i++)
        ring[i & mask] = (int16_t)lround(1000.0 * sin(2.0 * M_PI * i / 40.0 + 0.3));
    {
        uint32_t c = scope_trig(ring, mask, 1000u, 100u);
        check("scope_trig: it lands on a rising zero crossing", ring[(c - 1u) & mask] < 0 && ring[c & mask] >= 0);
        check("scope_trig: with the samples asked for after it, and the newest such crossing (under one cycle past the least)",
              1000u - c >= 100u && 1000u - c < 100u + 40u);
        for (uint32_t i = 1000u; i < 1040u; i++)
            ring[i & mask] = (int16_t)lround(1000.0 * sin(2.0 * M_PI * i / 40.0 + 0.3));
        check("scope_trig: a steady tone starts in the same place a cycle on (the picture holds still)",
              scope_trig(ring, mask, 1040u, 100u) == c + 40u);
    }
    for (int round = 0; round < 400; round++) {      /* the newest crossing in the allowed reach, by the plain scan */
        uint32_t need = 20u + lcg(&seed) % 200u, want = 0, found = 0, c;
        int dc = (int)(lcg(&seed) % 3u) - 1;
        w = lcg(&seed);
        for (uint32_t i = 0; i < 256u; i++)
            ring[i] = (int16_t)((int)(lcg(&seed) >> 20) - 2048 + dc * 900);
        for (c = w - span + 1u; c != w - need + 1u; c++)   /* (c from the oldest, upward: the last hit is the newest) */
            if (ring[(c - 1u) & mask] < 0 && ring[c & mask] >= 0)
                want = c, found = 1;
        c = scope_trig(ring, mask, w, need);
        if (!found)
            want = w - span;
        oracle_ok &= c == want;
        range_ok &= w - c >= need && w - c <= span;
    }
    check("scope_trig: on 400 random rings it is the newest crossing with room (the plain scan agrees), else the oldest start", oracle_ok);
    check("scope_trig: and it never reaches before the oldest allowed sample or past the newest", range_ok);
    for (uint32_t i = 0; i < 256u; i++)
        ring[i] = 0;
    check("scope_trig: silence has no crossing: the oldest start", scope_trig(ring, mask, 5000u, 120u) == 5000u - span);
    for (uint32_t i = 0; i < 256u; i++)
        ring[i] = (int16_t)(i & 1u ? -300 : 300);   /* it rises on every even sample: the newest with room is `need` back, exactly */
    edge_ok &= scope_trig(ring, mask, 4096u, 120u) == 4096u - 120u;
    check("scope_trig: on 300, -300, 300 ... it lands on the rise `need` back (a fall is not a trigger: the odd sample before it is -300)", edge_ok);
    {
        uint32_t big = 0xFFFFFFF0u;                  /* the write count wraps at 2^32, past the ring's size: the indices stay right */
        for (uint32_t i = 0; i < 256u; i++)
            ring[(big - 255u + i) & mask] = (int16_t)lround(1000.0 * sin(2.0 * M_PI * (big - 255u + i) / 40.0));
        uint32_t c = scope_trig(ring, mask, big + 30u, 100u);   /* (the ring written to big; +30 reads 30 old samples as new: still in range) */
        check("scope_trig: across the 32-bit wrap it still returns a start with room, inside the reach", big + 30u - c >= 100u && big + 30u - c <= span);
    }
    check("scope_trig: asking for the most it can give (need = the reach) is the oldest start, not a read past the newest",
          scope_trig(ring, mask, 9000u, span) == 9000u - span);
}

static void test_fade(void)
{
    uint16_t bg = RGB(8, 16, 32), want[3];
    int mono = 1, first = 0;
    for (int k = 0; k < 3; k++) {
        clear();
        cv_rect(0, 0, W, H, RGB(200, 120, 248));
        cv_fade(bg, k == 0 ? 0u : k == 1 ? 16u : 32u);
        want[k] = swap16(cv_px[3 * W + 3]);
    }
    check("cv_fade: 0/32 is the ground exactly, 32/32 leaves the picture as it was",
          want[0] == bg && want[2] == RGB(200, 120, 248));
    check("cv_fade: 16/32 is halfway in each channel (within one step of 5-6-5)",
          abs((int)(want[1] >> 11) - (int)(((bg >> 11) + (RGB(200, 120, 248) >> 11)) / 2u)) <= 1 &&
              abs((int)(want[1] >> 5 & 63u) - (int)(((bg >> 5 & 63u) + (RGB(200, 120, 248) >> 5 & 63u)) / 2u)) <= 1);
    for (uint32_t a = 0; a < 32; a++) {
        uint32_t g;
        clear();
        cv_rect(0, 0, W, H, WHITE_G);
        cv_fade(C_BLACK, a);
        g = green(5, 5);
        if (g < (uint32_t)first)
            mono = 0;
        first = (int)g;
    }
    check("cv_fade: the picture's share only grows with a", mono);
}

static void test_glow(void)
{
    int sym = 1, dark_out = 1, shift = 1;
    clear();
    cv_glow(30.0f, 20.0f, 8.0f, WHITE_G, 256u);
    for (int d = 1; d < 8; d++)
        if (green(29 - d, 19) != green(30 + d, 20) && green(29 - d, 19) != green(30 + d, 19))
            sym = 0;
    check("cv_glow: the same light either side of its centre", sym);
    check("cv_glow: brightest at the centre and falling with distance", green(29, 19) > green(26, 19) && green(26, 19) > green(23, 19) &&
                                                                       green(23, 19) > 0u);
    for (int j = 0; j < H; j++)
        for (int i = 0; i < W; i++)
            if (((float)i + 0.5f - 30.0f) * ((float)i + 0.5f - 30.0f) + ((float)j + 0.5f - 20.0f) * ((float)j + 0.5f - 20.0f) >= 64.0f &&
                green(i, j))
                dark_out = 0;
    check("cv_glow: nothing past its radius", dark_out);
    for (int k = 0; k < 16; k++) {
        ink_t m;
        clear();
        cv_glow(30.0f + (float)k / 16.0f, 20.0f, 8.0f, WHITE_G, 256u);
        m = measure();
        if (fabs(m.cx - (30.0 + k / 16.0)) > 0.06)
            shift = 0;
    }
    check("cv_glow: a sixteenth of a pixel at a time moves its centre by as much", shift);
    clear();
    cv_rect(0, 0, W, H, WHITE_G);
    cv_glow(30.0f, 20.0f, 8.0f, WHITE_G, 256u);
    check("cv_glow: added to a full pixel it stays full (no wrap)", green(30, 20) == 63u);
}

static void test_beam(void)
{
    uint32_t mid, near1, far3;
    clear();
    cv_beam(40.5f, 4, 40, WHITE_G, WHITE_G, 128u);
    mid = green(40, 22), near1 = green(42, 22), far3 = green(44, 22);
    check("cv_beam: the core is at full colour on its column", mid == 63u);
    check("cv_beam: the halo falls off each side and is gone by four pixels", near1 > far3 && near1 > 0u && green(45, 22) == 0u &&
                                                                              green(35, 22) == 0u);
    check("cv_beam: both ends taper (the first row is dimmer than the middle, the row past the end is dark)",
          green(40, 4) < mid && green(40, 3) == 0u && green(40, 40) == 0u);
    clear();
    cv_beam(40.5f, 4, 40, WHITE_G, WHITE_G, 128u);
    {
        uint32_t a = green(39, 22) + green(40, 22) + green(41, 22);
        clear();
        cv_beam(40.9f, 4, 40, WHITE_G, WHITE_G, 128u);
        check("cv_beam: a sub-pixel move shifts the light across the neighbouring columns",
              green(41, 22) > green(39, 22) && a > 0u);
    }
}

static void test_line_a(void)
{
    uint32_t top = 0, full = 0;
    uint16_t ref[W * H];
    clear();
    cv_line_a(10.0f, 10.0f, 100.0f, 30.0f, WHITE_G, 5.0f, 0, 64u);
    for (int i = 0; i < W * H; i++)
        top = top > (swap16(cv_px[i]) >> 5 & 63u) ? top : (swap16(cv_px[i]) >> 5 & 63u);
    check("cv_line_a: a halo at 64/256 never lights a pixel past a quarter", top > 0u && top <= 16u);
    clear();
    cv_line_a(10.0f, 10.0f, 100.0f, 30.0f, WHITE_G, 1.7f, 0, 256u);
    memcpy(ref, cv_px, sizeof ref);
    clear();
    cv_line_ex(10.0f, 10.0f, 100.0f, 30.0f, WHITE_G, 1.7f, 0);
    check("cv_line_ex is cv_line_a at full strength, byte for byte", !memcmp(ref, cv_px, sizeof ref));
    clear();
    cv_line_ex(10.0f, 10.0f, 100.0f, 30.0f, WHITE_G, 1.7f, 0);
    for (int i = 0; i < W * H; i++)
        full += (swap16(cv_px[i]) >> 5 & 63u) == 63u;
    check("cv_line_ex: the core reaches full colour", full > 40u);
}

/* ---- the vector kit: a 240-wide picture of VPH rows drawn in bands, as pic_next lays them */
#define VPW 240
#define VPH 100
#define PL(v) ((v) * 16 + 8)                         /* the middle of pixel v, in places */
static uint16_t vpic[VPW * VPH];
static void vdraw(void (*draw)(void), int rows)
{
    for (int row = 0; row < VPH; row += rows) {
        int n = VPH - row < rows ? VPH - row : rows;
        soundplant_begin(VPW, (uint32_t)n, C_BLACK);
        cv_oy = -row, cv_y0 = 0, cv_y1 = n;
        draw();
        memcpy(&vpic[row * VPW], cv_px, (size_t)n * VPW * sizeof cv_px[0]);
    }
}
static unsigned vg(int x, int y) { return swap16(vpic[y * VPW + x]) >> 5 & 63u; }
static int vlit(void)
{
    int n = 0;
    for (int i = 0; i < VPW * VPH; i++)
        n += vpic[i] != 0;
    return n;
}
static double col_ink(int x, int y0, int y1)         /* the green over 63 down column x, rows [y0, y1) */
{
    double t = 0;
    for (int y = y0; y < y1; y++)
        t += vg(x, y) / 63.0;
    return t;
}
static double col_mid(int x, int y0, int y1)         /* where that ink's middle is, in pixels */
{
    double t = 0, m = 0;
    for (int y = y0; y < y1; y++)
        t += vg(x, y) / 63.0, m += vg(x, y) / 63.0 * (y + 0.5);
    return m / t;
}
static double row_ink(int y, int x0, int x1)
{
    double t = 0;
    for (int x = x0; x < x1; x++)
        t += vg(x, y) / 63.0;
    return t;
}
static int near_g(unsigned g, unsigned want, unsigned tol) { return g + tol >= want && g <= want + tol; }

static void d_flat(void) { vec_wire(PL(40), PL(20), PL(200), PL(20), WHITE_G, 14, 0, 0); }
static void d_halo(void) { vec_wire(PL(40), PL(20), PL(200), PL(20), WHITE_G, 14, 1, 0); }
static void d_sub_a(void) { vec_wire(PL(40) + 1, PL(20), PL(200) + 1, PL(20), WHITE_G, 14, 0, 0); }
static void d_sub_b(void) { vec_wire(PL(40) - 1, PL(20), PL(200) - 1, PL(20), WHITE_G, 14, 0, 0); }
static void d_vert(void) { vec_wire(PL(100), PL(10), PL(100), PL(90), WHITE_G, 14, 0, 0); }
static void d_diag(void) { vec_wire(PL(20), PL(10), PL(80), PL(70), WHITE_G, 14, 0, 0); }
static void d_back(void) { vec_wire(PL(80), PL(70), PL(20), PL(10), WHITE_G, 14, 0, 0); }
static void d_chain(void)
{
    vec_wire(PL(20), PL(10), PL(50), PL(40), WHITE_G, 14, 0, 0);
    vec_wire(PL(50), PL(40), PL(80), PL(70), WHITE_G, 14, 0, 0);
}
static void d_turn(void) { vec_wire(PL(0), PL(0), PL(40), PL(10), WHITE_G, 14, 0, 0); }
static void d_turn_end(void)
{
    d_turn();
    vec_wire(PL(0), PL(0), PL(40), PL(10), WHITE_G, 14, 0, 1);
}
static void d_edge(void) { vec_wire(PL(200), PL(20), PL(300), PL(20), WHITE_G, 14, 0, 0); }
static void d_edge_l(void) { vec_wire(PL(0), PL(10), PL(0), PL(90), WHITE_G, 14, 0, 0); }
static void d_edge_r(void) { vec_wire(PL(239), PL(10), PL(239), PL(90), WHITE_G, 14, 0, 0); }

static void test_vec_wire(void)
{
    int exact = 1, calm = 1, quiet = 1;
    double lo = 9, hi = 0;
    vdraw(d_flat, 60);
    for (int x = 40; x < 200; x++)
        exact &= vg(x, 20) == 63u && near_g(vg(x, 19), 23u, 2u) && near_g(vg(x, 21), 23u, 2u) && !vg(x, 18) && !vg(x, 22);
    check("vec_wire: a level wire is a pixel of full colour with 12/32 either side, two and a half pixels' ink", exact);
    check("vec_wire: half-open by the pixel's middle (its first column drawn, the column its end falls in not)",
          vg(40, 20) == 63u && !vg(39, 20) && vg(199, 20) == 63u && !vg(200, 20));
    check("vec_wire: ink to a pixel is 1.75 across a level wire", fabs(col_ink(120, 10, 30) - 1.75) < 0.04);
    vdraw(d_sub_a, 60);
    check("vec_wire: a wire starting a sixteenth past a pixel's middle leaves that pixel to the stroke before it (and takes the one its end passes)",
          !vg(40, 20) && vg(41, 20) == 63u && vg(200, 20) == 63u && !vg(201, 20));
    vdraw(d_sub_b, 60);
    check("vec_wire: one starting a sixteenth short of it takes that pixel (and leaves the one its end falls short of)",
          vg(40, 20) == 63u && !vg(39, 20) && vg(199, 20) == 63u && !vg(200, 20));

    vdraw(d_vert, 60);
    exact = 1;
    for (int y = 10; y < 90; y++)
        exact &= vg(100, y) == 63u && near_g(vg(99, y), 23u, 2u) && near_g(vg(101, y), 23u, 2u) && !vg(98, y) && !vg(102, y);
    check("vec_wire: a plumb wire is the level one turned (a column of full colour, 12/32 either side)", exact);
    check("vec_wire: plumb, it is half-open by the row's middle", vg(100, 10) == 63u && !vg(100, 9) && vg(100, 89) == 63u && !vg(100, 90));

    vdraw(d_diag, 60);
    for (int x = 25; x < 75; x++) {
        double ink = col_ink(x, 0, VPH), mid = col_mid(x, 0, VPH), want = x - 9.5;
        lo = ink < lo ? ink : lo, hi = ink > hi ? ink : hi;
        calm &= fabs(mid - want) < 0.1;
    }
    check("vec_wire: a wire at 45 degrees keeps its ink a column (1.75 across, times the square root of two) to a tenth", lo > 2.3 && hi < 2.6);
    check("vec_wire: and its ink is centred on the line, a column at a time, to a tenth of a pixel", calm);
    check("vec_wire: no ink a few pixels off the line", !vg(40, 20) && !vg(40, 40) && vg(40, 30) > 40u);

    vdraw(d_chain, 60);
    {
        uint16_t chain[VPW * VPH];
        memcpy(chain, vpic, sizeof chain);
        vdraw(d_diag, 60);
        check("vec_wire: strokes end to end blend every column once (the same as one stroke over both)", !memcmp(chain, vpic, sizeof chain));
    }
    vdraw(d_back, 60);
    {
        uint16_t back[VPW * VPH];
        int same = 1;
        memcpy(back, vpic, sizeof back);
        vdraw(d_diag, 60);
        for (int x = 21; x < 80 && same; x++)
            for (int y = 0; y < VPH; y++)
                same &= back[y * VPW + x] == vpic[y * VPW + x];
        check("vec_wire: drawn from its other end it is the same wire, its half-open end on the other side", same && !vg(80, 70) && vg(21, 11));
    }

    vdraw(d_flat, 60);
    {
        uint16_t flat[VPW * VPH];
        int hold = 1;
        memcpy(flat, vpic, sizeof flat);
        vdraw(d_halo, 60);
        for (int x = 41; x < 199; x++)
            hold &= vg(x, 20) >= vg(x, 19) && vg(x, 19) > vg(x, 18) && vg(x, 18) > 0u && vg(x, 18) == vg(x, 22) && !vg(x, 17) && !vg(x, 23);
        check("vec_wire: with a halo, light falls off by the row (core, 12/32, then 5/32 two rows out), nothing three out", hold);
        check("vec_wire: a flat wire has no halo, and the halo's core is lighter than the flat one's only where the halo lies under it",
              !flat[18 * VPW + 100] && vg(100, 18) > 0u && vg(100, 19) > 23u && vg(100, 20) == 63u);
    }

    vdraw(d_turn, 60);
    {
        double plain = col_ink(40, 0, 14);
        vdraw(d_turn_end, 60);
        check("vec_wire: end_only draws just the column the wire's end falls in (what a curve turning to the other axis needs)",
              plain == 0.0 && col_ink(40, 0, 14) > 1.0 && vg(41, 10) == 0u && vg(39, 9) > 0u);
        {
            uint16_t both[VPW * VPH];
            int cols = 1;
            memcpy(both, vpic, sizeof both);
            vdraw(d_turn, 60);
            for (int x = 0; x < 40; x++)
                for (int y = 0; y < 20; y++)
                    cols &= both[y * VPW + x] == vpic[y * VPW + x];
            check("vec_wire: and end_only touches no column before it", cols);
        }
    }

    vdraw(d_edge, 60);
    for (int y = 0; y < VPH; y++)
        for (int x = 0; x < VPW; x++)
            quiet &= (y == 19 || y == 20 || y == 21) || !vpic[y * VPW + x];
    check("vec_wire: past the picture's right edge it stops there, and does not wrap onto the next row", quiet && vg(239, 20) == 63u &&
                                                                                                        !vpic[19 * VPW] && !vpic[20 * VPW] &&
                                                                                                        !vpic[21 * VPW]);

    vdraw(d_edge_l, 60);
    for (int y = 10; y < 90; y++)
        quiet &= vg(0, y) == 63u && near_g(vg(1, y), 23u, 2u) && !vg(239, y) && !vg(239, y - 1);
    check("vec_wire: a plumb wire on the picture's left column keeps to the picture (nothing on the row above's right end)", quiet);
    vdraw(d_edge_r, 60);
    for (int y = 10; y < 90; y++)
        quiet &= vg(239, y) == 63u && near_g(vg(238, y), 23u, 2u) && !vg(0, y) && !vg(0, y + 1);
    check("vec_wire: and on the right column, nothing on the row below's left end", quiet);
}

static void d_above(void) { vec_wire(PL(10), PL(10), PL(230), PL(40), WHITE_G, 14, 1, 0); }
static void d_above_v(void) { vec_wire(PL(100), PL(0), PL(104), PL(50), WHITE_G, 14, 1, 0); }
static void d_above_f(void) { vec_fade(50, 5, 30, 0, WHITE_G); }
static void d_above_d(void) { vec_disc(PL(60), PL(20), 40, WHITE_G, 32, 0), vec_glow(PL(60), PL(20), 160, WHITE_G, 3); }

static void test_vec_off_band(void)
{
    int n = 0;
    soundplant_begin(VPW, 40, C_BLACK);
    cv_oy = -60, cv_y0 = 0, cv_y1 = 40;
    d_above();
    d_above_v();
    d_above_f();
    d_above_d();
    for (uint32_t i = 0; i < 40u * VPW; i++)
        n += cv_px[i] != 0;
    check("vec: a wire, a fade, a dot and a glow wholly above the band (rows 60 to 99 of the picture) touch no pixel", n == 0);
    soundplant_begin(VPW, 40, C_BLACK);
    cv_oy = 0, cv_y0 = 0, cv_y1 = 40;
    d_above_f();
    for (uint32_t i = 0; i < 40u * VPW; i++)
        n += cv_px[i] != 0;
    check("vec: the same fade on a band that holds it does draw (the test above is not blind)", n > 20);
}

static void d_scene(void)
{
    vec_wire(PL(10), PL(5), PL(230), PL(95), WHITE_G, 14, 1, 0);
    vec_wire(PL(230), PL(10), PL(10), PL(90), RGB(40, 200, 120), 14, 1, 0);
    vec_wire(PL(100), PL(5), PL(110), PL(95), RGB(200, 80, 40), 14, 0, 0);
    vec_wire(PL(30), PL(59), PL(180), PL(61), WHITE_G, 14, 1, 0);
    vec_wire(PL(150), PL(40), PL(190), PL(52), WHITE_G, 14, 1, 0);
    vec_wire(PL(150), PL(40), PL(190), PL(52), WHITE_G, 14, 1, 1);
    vec_wire(PL(190), PL(52), PL(194), PL(80), WHITE_G, 14, 1, 0);
    vec_fade(20, 40, 50, 0, RGB(40, 200, 120));
    vec_fade(22, 30, 50, 1, RGB(40, 200, 120));
    vec_disc(PL(120), PL(60), 56, WHITE_G, 32, 0);
    vec_glow(PL(40), 60 * 16, 160, RGB(255, 200, 100), 3);
    vec_glow(PL(200), PL(99), 160, WHITE_G, 3);
}

static void test_vec_bands(void)
{
    static uint16_t whole[VPW * VPH];
    const int heights[] = {60, 31, 17, 7, 1};
    vdraw(d_scene, 60);
    memcpy(whole, vpic, sizeof whole);
    check("vec bands: the scene (wires level, steep and turning, fades up and down, dots, glows) puts ink on the picture", vlit() > 1500);
    for (int i = 0; i < 5; i++) {
        char what[96];
        vdraw(d_scene, heights[i]);
        snprintf(what, sizeof what, "vec bands: the picture is the same drawn in bands of %d rows as of 60, to the bit", heights[i]);
        check(what, !memcmp(whole, vpic, sizeof whole));
    }
}

static void d_fade_top(void) { vec_fade(50, 10, 40, 0, WHITE_G); }
static void d_fade_foot(void) { vec_fade(50, 10, 40, 1, WHITE_G); }

static void test_vec_fade(void)
{
    int down = 1, up = 1, clean = 1;
    vdraw(d_fade_top, 60);
    for (int y = 11; y < 50; y++)
        down &= vg(50, y) <= vg(50, y - 1);
    check("vec_fade: from the curve down the ink only weakens (7/16 of the colour at most, nothing at the foot)",
          down && near_g(vg(50, 10), 27u, 1u) && vg(50, 49) == 0u && vg(50, 30) > 3u && vg(50, 30) < vg(50, 10));
    for (int y = 0; y < VPH; y++)
        for (int x = 0; x < VPW; x++)
            clean &= (x == 50 && y >= 10 && y < 50) || !vpic[y * VPW + x];
    check("vec_fade: only its column, only its rows", clean);
    vdraw(d_fade_foot, 60);
    for (int y = 11; y < 50; y++)
        up &= vg(50, y) >= vg(50, y - 1);
    check("vec_fade: from the foot (a fill hanging from the foot up) the strongest ink is the last row", up && near_g(vg(50, 49), 27u, 1u) &&
                                                                                                           vg(50, 10) == 0u);
}

static void d_disc(void) { vec_disc(PL(60) + 5, PL(50) - 3, 40, WHITE_G, 32, 0); }
static void d_glow(void) { vec_glow(PL(100), PL(30), 160, WHITE_G, 3); }
static void d_glow_white(void)
{
    for (int y = 20; y < 40; y++)
        vec_fill(y, 90, 110, 0xFFFFu);
    vec_glow(PL(100), PL(30), 160, 0xFFFFu, 3);
}

static void test_vec_dots(void)
{
    double ink = 0, mx = 0, my = 0;
    int fine = 1;
    vdraw(d_disc, 60);
    for (int y = 40; y < 60; y++)
        for (int x = 50; x < 70; x++) {
            double v = vg(x, y) / 63.0;
            ink += v, mx += v * (x + 0.5), my += v * (y + 0.5);
        }
    check("vec_disc: a dot of radius 2.5 px holds the ink of its area (19.6 px) to a pixel", fabs(ink - 19.63) < 1.0);
    check("vec_disc: and its middle is where it was put, to a twentieth of a pixel (a sixteenth's steps)",
          fabs(mx / ink - (60.5 + 5 / 16.0)) < 0.05 && fabs(my / ink - (50.5 - 3 / 16.0)) < 0.05);
    check("vec_disc: no ink further out than its radius and an edge", !vg(50, 50) && !vg(70, 50) && vg(60, 50) == 63u);
    vdraw(d_glow, 60);
    check("vec_glow: four light dots stacked, 5 of 63 each at the middle (20), falling by 5 a step out to nothing past the radius",
          near_g(vg(100, 30), 20u, 1u) && near_g(vg(103, 30), 15u, 1u) && near_g(vg(105, 30), 10u, 1u) && near_g(vg(107, 30), 5u, 1u) && !vg(109, 30));
    for (int d = 1; d < 9; d++)
        fine &= vg(100 + d, 30) == vg(100 - d, 30) && vg(100, 30 + d) == vg(100, 30 - d) && vg(100 + d, 30) == vg(100, 30 + d);
    check("vec_glow: round (the same light each side, above and below, along either axis)", fine);
    vdraw(d_glow_white, 60);
    check("vec_glow: added to a full pixel it stays full, its colour neither wraps nor spills into another field", vpic[30 * VPW + 100] == 0xFFFFu &&
                                                                                                                    vpic[30 * VPW + 105] == 0xFFFFu);
}

static void test_palette_measures(void)
{
    uint16_t white = RGB(255, 255, 255), black = RGB(0, 0, 0), red = RGB(255, 0, 0), grey = RGB(128, 128, 128);
    check("ga_contrast: white on black is 21:1, a colour on itself 1:1",
          fabs(ga_contrast(white, black) - 21.0) < 0.05 && fabs(ga_contrast(red, red) - 1.0) < 1e-9);
    check("ga_contrast: the same either way round", ga_contrast(red, grey) == ga_contrast(grey, red));
    check("ga_contrast: pure red on white is the known 4.0:1, pure blue on white 8.59:1",
          fabs(ga_contrast(red, white) - 4.0) < 0.01 && fabs(ga_contrast(RGB(0, 0, 255), white) - 8.59) < 0.02);
    check("ga_contrast: mid grey (the 5-6-5 one nearest 128) on white is 3.84:1 (the gamma curve's middle)",
          fabs(ga_contrast(grey, white) - 3.8365) < 0.01);
    check("ga_contrast: a nearer colour reads lower", ga_contrast(RGB(40, 40, 40), black) < ga_contrast(RGB(160, 160, 160), black));
    check("ga_delta_e: black to white is 100, a colour to itself 0",
          fabs(ga_delta_e(black, white) - 100.0) < 0.5 && ga_delta_e(red, red) == 0.0);
    check("ga_delta_e: pure red and green are the known 170.6 apart (CIE76, D65)", fabs(ga_delta_e(red, RGB(0, 255, 0)) - 170.6) < 1.0);
    check("ga_delta_e: blue and yellow are 235.2 apart (the b axis's scale), mid grey from black 54.4 (the gamma curve's middle)",
          fabs(ga_delta_e(RGB(0, 0, 255), RGB(255, 255, 0)) - 235.16) < 0.5 && fabs(ga_delta_e(grey, black) - 54.44) < 0.3);
    check("ga_delta_e: the same either way round, and a near colour is nearer than a far one",
          ga_delta_e(red, grey) == ga_delta_e(grey, red) && ga_delta_e(red, RGB(240, 0, 0)) < ga_delta_e(red, RGB(120, 0, 0)));
}

/* The vector kit's rounded shapes (app/vec.c vec_pill, vec_round, vec_ring): every pixel of a 240 x 150 picture, drawn in its
 * bands (60, 60 and 30 rows: the shapes cross both seams) and sent, against the shape's definition worked out in doubles: a
 * pixel's coverage falls linearly in the squared distance from the shape's core between the radius less half a pixel and
 * the radius plus half a pixel. Places are 1/16 px. */
#define P(n) ((n) * 16)
typedef struct { int x0, y0, x1, y1, r, w; } vcase_t;
static const vcase_t VCASES[] = {
    {P(10) + 5, P(10) + 3, P(60) + 3, P(10) + 3, 24, 0},     /* a bar: a run of solid pixels, its edge rows partly covered */
    {P(10) + 5, P(2) + 7, P(60) + 3, P(2) + 7, 24, 0},       /* a bar whose edge row is covered to 30/32: not solid */
    {P(70) + 3, P(8) + 3, P(70) + 3, P(40) + 13, 16, 0},     /* a tick: no pixel centre in the straight part of a row */
    {P(90) + 8, P(20) + 8, P(90) + 8, P(20) + 8, 40, 0},     /* a dot on a pixel's centre: a run of one */
    {P(100) + 3, P(20) + 3, P(100) + 3, P(20) + 3, 40, 0},   /* a dot between pixels: no run */
    {P(110) + 7, P(10) + 3, P(150) + 11, P(10) + 3, 8, 0},   /* a hairline bar: its run is partly covered all along */
    {P(10) + 8, P(30) + 8, P(60) + 8, P(40) + 8, 112, 16},   /* an outline round a box */
    {P(80) + 8, P(30) + 8, P(120) + 8, P(40) + 8, 80, 0},    /* a rounded box */
    {P(150) + 8, P(60) + 8, P(150) + 8, P(60) + 8, 160, 16}, /* a ring over the first seam */
    {P(30) + 3, P(120) + 5, P(30) + 3, P(120) + 5, 128, 0},  /* a disc over the second seam */
    {P(190) + 8, P(45) + 8, P(190) + 8, P(75) + 8, 24, 0},   /* a tall bar over the first seam */
    {-P(3) + 5, P(135) + 8, P(20) + 8, P(135) + 8, 24, 0},   /* off the left edge */
    {P(225) + 8, P(140) + 8, P(243) + 8, P(140) + 8, 24, 0}, /* off the right edge */
    {P(200) + 8, -P(2) + 8, P(220) + 8, -P(2) + 8, 40, 0},   /* off the top */
    {P(60) + 8, P(148) + 8, P(100) + 8, P(148) + 8, 40, 0},  /* off the foot */
    {P(40) + 8, P(100) + 8, P(50) + 8, P(100) + 8, 8, 16},   /* an outline as deep as the shape: filled */
    {P(100) + 8, P(100) + 8, P(120) + 8, P(105) + 8, 48, 8}, /* an outline half a pixel deep */
};
#define NVCASES ((int)(sizeof VCASES / sizeof VCASES[0]))

static double vramp(double d2, double outer, double inner)
{
    return d2 <= inner * inner ? 1.0 : d2 >= outer * outer ? 0.0 : (outer * outer - d2) / (outer * outer - inner * inner);
}
static double vcov(const vcase_t *c, int x, int y)
{
    double px = x * 16 + 8, py = y * 16 + 8, dx = px < c->x0 ? c->x0 - px : px > c->x1 ? px - c->x1 : 0.0,
           dy = py < c->y0 ? c->y0 - py : py > c->y1 ? py - c->y1 : 0.0, d2 = dx * dx + dy * dy, qo = c->r - c->w + 8,
           k = vramp(d2, c->r + 8, c->r > 8 ? c->r - 8 : 0);
    if (c->w && qo > 0)
        k -= vramp(d2, qo, qo > 16 ? qo - 16 : 0);
    return k < 0 ? 0 : k;
}
static int vcol(uint16_t c, int i) { return i == 0 ? c >> 11 : i == 1 ? (c >> 5 & 63) : (c & 31); }   /* red, green, blue of a 5-6-5 colour */
static int vch(uint16_t sw, int i) { return vcol(swap16(sw), i); }                                    /* ... of a pixel as the canvas holds it */

/* the pixels buf holds for picture rows [0, rows): where no shape reaches, the ground exactly; where one covers a pixel
 * wholly, the colour exactly; between, the blend to within the kit's 1/32 steps. Counts the pixels of each kind. */
static int vmatch(const uint16_t *buf, int rows, uint16_t bg, uint16_t col, const vcase_t *cs, int n, int *partial, int *solid)
{
    int wrong = 0;
    *partial = *solid = 0;
    for (int y = 0; y < rows; y++)
        for (int x = 0; x < 240; x++) {
            double e[3] = {vcol(bg, 0), vcol(bg, 1), vcol(bg, 2)}, ksum = 0;
            int touched = 0;
            for (int j = 0; j < n; j++) {
                double k = vcov(&cs[j], x, y);
                if (k <= 0)
                    continue;
                for (int i = 0; i < 3; i++)
                    e[i] += (vcol(col, i) - e[i]) * k;
                touched++, ksum = k;
            }
            *partial += touched && ksum < 1.0, *solid += touched && ksum >= 1.0;
            for (int i = 0; i < 3; i++) {
                int got = vch(buf[y * 240 + x], i), gnd = vcol(bg, i), want = vcol(col, i);
                int ok = !touched                      ? got == gnd
                         : touched == 1 && ksum >= 1.0 ? got == want
                                                       : fabs(got - e[i]) <= abs(want - gnd) / 32.0 + 1.2;
                if (!ok && !wrong++)
                    printf("    first miss at (%d, %d) channel %d: %d, wanted %.2f (ground %d, colour %d)\n", x, y, i, got, e[i], gnd, want);
            }
        }
    return wrong;
}
static void vcdraw(const vcase_t *cs, int n, uint16_t col)
{
    for (int i = 0; i < n; i++)
        vec_pill(cs[i].x0, cs[i].y0, cs[i].x1, cs[i].y1, cs[i].r, cs[i].w, col);
}
static void vpicture(uint16_t bg, uint16_t col, const vcase_t *cs, int n)
{
    memset(vshot, 0x5A, sizeof vshot);
    for (pic_begin(0, VH, bg); pic_next(); pic_send())
        vcdraw(cs, n, col);
}
static int vink(int x, int y, int w, int h)           /* the pixels of vshot's box with any green */
{
    int n = 0;
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            n += vch(vshot[j * 240 + i], 1) != 0;
    return n;
}

static int vec_same_in_bands(void)
{
    static const vcase_t D[] = {{P(50) + 5, P(20) + 7, P(50) + 5, P(20) + 7, 56, 0}, {P(50) + 5, P(80) + 7, P(50) + 5, P(80) + 7, 56, 0}};
    vpicture(RGB(0, 0, 0), RGB(255, 255, 255), D, 2);
    for (int y = 0; y < 11; y++)
        if (memcmp(&vshot[(15 + y) * 240 + 45], &vshot[(75 + y) * 240 + 45], 11 * sizeof vshot[0]))
            return 0;
    return vink(45, 15, 11, 11) > 20;
}

static void test_vec_pill(void)
{
    static const struct { uint16_t bg, col; const char *what; } PASS[] = {
        {RGB(0, 0, 0), RGB(255, 255, 255), "white on black"},
        {RGB(80, 40, 24), RGB(232, 48, 248), "a colour on a ground: some channels rise and some fall"},
    };
    int partial, solid;
    for (unsigned p = 0; p < sizeof PASS / sizeof PASS[0]; p++) {
        char what[160];
        vpicture(PASS[p].bg, PASS[p].col, VCASES, NVCASES);
        snprintf(what, sizeof what, "vec_pill, %s: every pixel of the picture is its shape's coverage, the ground where none reaches", PASS[p].what);
        check(what, !vmatch(vshot, VH, PASS[p].bg, PASS[p].col, VCASES, NVCASES, &partial, &solid));
        snprintf(what, sizeof what, "vec_pill, %s: the test reaches 400+ partly covered and 600+ wholly covered pixels", PASS[p].what);
        check(what, partial > 400 && solid > 600);
    }

    vpicture(RGB(0, 0, 0), RGB(255, 255, 255), VCASES, NVCASES);
    check("vec_pill: a tall bar over the band seam is the same row after row (rows 59, 60 and 61)",
          vink(185, 60, 11, 1) == 3 && !memcmp(&vshot[59 * 240 + 185], &vshot[60 * 240 + 185], 11 * sizeof vshot[0]) &&
              !memcmp(&vshot[60 * 240 + 185], &vshot[61 * 240 + 185], 11 * sizeof vshot[0]));
    check("vec_pill: a bar's row 17/16 px from its core is covered 30/32 all along its run (green 59 of 63), its core row wholly",
          vch(vshot[3 * 240 + 30], 1) == 59 && vch(vshot[3 * 240 + 31], 1) == 59 && vch(vshot[2 * 240 + 30], 1) == 63);
    check("vec_pill: the same dot in the first band and in the second is the same picture", vec_same_in_bands());

    {   /* a shape off the picture or off the band draws nothing */
        static const vcase_t OFF[] = {{-P(30), P(20), -P(20), P(20), 24, 0}, {P(300), P(20), P(310), P(20), 24, 0},
                                      {P(50), -P(30), P(60), -P(30), 24, 0}, {P(50), P(190), P(60), P(190), 24, 0}};
        vpicture(RGB(0, 0, 0), RGB(255, 255, 255), OFF, 4);
        check("vec_pill: a shape wholly off the left, right, top or foot of the picture draws nothing", !vink(0, 0, 240, VH));
    }
}

static void test_vec_round(void)
{
    uint16_t white = RGB(255, 255, 255);
    double area = 0;
    int exact = 1;
    memset(vshot, 0x5A, sizeof vshot);
    for (pic_begin(0, VH, RGB(0, 0, 0)); pic_next(); pic_send()) {
        vec_round(10, 100, 30, 12, 0, white);        /* a square-cornered box on whole pixels */
        vec_round(50, 100, 30, 12, 4, white);
        vec_ring(90, 100, 30, 12, 4, white);
        vec_round(130, 100, 10, 10, 20, white);      /* a corner radius past half the box: a disc */
        vec_ring(150, 100, 3, 3, 1, white);
    }
    for (int y = 96; y < 116; y++)
        for (int x = 6; x < 46; x++)
            exact &= vch(vshot[y * 240 + x], 1) == (x >= 10 && x < 40 && y >= 100 && y < 112 ? 63 : 0);
    check("vec_round: a corner radius of 0 is exactly the box's pixels", exact);
    for (int y = 96; y < 116; y++)
        for (int x = 46; x < 86; x++) {
            int g = vch(vshot[y * 240 + x], 1);
            area += (g < 63 ? g + 0.5 : 63.0) / 63.0 * (g != 0);
        }
    check("vec_round: a corner radius of 4 keeps the box's area less the corners' (346.3 px)", fabs(area - (30 * 12 - (4 - 3.14159265) * 16)) < 6.0);
    check("vec_round: its corner pixel is uncovered, the middle of its edge and the pixels inside it are wholly covered, those just outside not",
          vch(vshot[100 * 240 + 50], 1) == 0 && vch(vshot[100 * 240 + 65], 1) == 63 && vch(vshot[106 * 240 + 65], 1) == 63 &&
              vch(vshot[99 * 240 + 65], 1) == 0 && vch(vshot[106 * 240 + 49], 1) == 0);
    check("vec_ring: its edge is one pixel deep and its inside is empty (the row below the top edge, the centre)",
          vch(vshot[100 * 240 + 105], 1) == 63 && vch(vshot[101 * 240 + 105], 1) == 0 && vch(vshot[106 * 240 + 105], 1) == 0 &&
              vch(vshot[106 * 240 + 90], 1) == 63 && vch(vshot[106 * 240 + 91], 1) == 0 && vch(vshot[99 * 240 + 105], 1) == 0);
    area = 0;
    for (int y = 96; y < 116; y++)
        for (int x = 126; x < 146; x++) {
            int g = vch(vshot[y * 240 + x], 1);
            area += (g < 63 ? g + 0.5 : 63.0) / 63.0 * (g != 0);
        }
    check("vec_round: a corner radius past half the box is a disc of the box's size (78.5 px), centred in it",
          fabs(area - 3.14159265 * 25.0) < 3.0 && vch(vshot[100 * 240 + 130], 1) == 0 && vch(vshot[100 * 240 + 139], 1) == 0 &&
              vch(vshot[109 * 240 + 130], 1) == 0 && vch(vshot[109 * 240 + 139], 1) == 0 && vch(vshot[104 * 240 + 134], 1) == 63 &&
              vch(vshot[105 * 240 + 135], 1) == 63);
    check("vec_ring: a 3 x 3 box with a corner radius of 1 is its edge pixels, the middle empty",
          vch(vshot[101 * 240 + 151], 1) == 0 && vch(vshot[100 * 240 + 151], 1) == 63 && vch(vshot[101 * 240 + 150], 1) == 63);
}

static void test_vec_band(void)
{
    static const vcase_t EDGES[] = {{-P(3) + 5, P(8) + 8, P(20) + 8, P(8) + 8, 24, 0}, {P(225) + 8, P(12) + 8, P(243) + 8, P(12) + 8, 24, 0},
                                    {P(100) + 8, -P(2) + 8, P(120) + 8, -P(2) + 8, 40, 0}, {P(60) + 8, P(19) + 8, P(100) + 8, P(19) + 8, 40, 0},
                                    {P(150) + 8, P(10) + 8, P(150) + 8, P(40) + 8, 24, 0}};
    int partial, solid, clean = 1;
    cv_begin(240, 20, RGB(0, 0, 0));
    for (uint32_t i = 240u * 20u; i < CV_MAX; i++)
        cv_px[i] = 0xA5A5u;
    vcdraw(EDGES, 5, RGB(255, 255, 255));
    for (uint32_t i = 240u * 20u; i < CV_MAX; i++)
        clean &= cv_px[i] == 0xA5A5u;
    check("vec_pill: shapes over the left, right, top and foot of a band write nothing past it (nor into the next row)", clean);
    check("vec_pill: and inside it they are what they should be, the rows the band holds",
          !vmatch(cv_px, 20, RGB(0, 0, 0), RGB(255, 255, 255), EDGES, 5, &partial, &solid) && solid > 100);
}

int main(int argc, char **argv)
{
    FILE *fp = argc == 2 ? fopen(argv[1], "rb") : NULL;
    if (!fp) {
        fprintf(stderr, "usage: gfx_test FACE_L.bin (tools/gen_font.py in_region(\"L\"))\n");
        return 2;
    }
    face_l = malloc(LFONT_L_LEN);
    face_l_len = LFONT_L_LEN;
    if (!face_l || fread(face_l, 1, LFONT_L_LEN, fp) != LFONT_L_LEN || fgetc(fp) != EOF) {
        fprintf(stderr, "gfx_test: %s is not %u bytes\n", argv[1], (unsigned)LFONT_L_LEN);
        return 2;
    }
    fclose(fp);
    soundplant_faces_load();
    if (!LFONT_L.p) {
        fprintf(stderr, "gfx_test: face L not found\n");
        return 2;
    }
    test_rectf();
    test_pillf();
    test_add();
    test_text();
    test_spring();
    test_ring();
    test_scope();
    test_fade();
    test_glow();
    test_beam();
    test_line_a();
    test_vec_wire();
    test_vec_off_band();
    test_vec_bands();
    test_vec_fade();
    test_vec_dots();
    test_vec_pill();
    test_vec_round();
    test_vec_band();
    test_palette_measures();
    printf(bad ? "gfx_test: FAILED\n" : "gfx_test: all ok\n");
    return bad;
}
