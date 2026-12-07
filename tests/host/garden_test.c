/* SPDX-License-Identifier: MPL-2.0 */
/* The Garden page's state (app/garden.h, which has no screen in it): a sounding note sets a standing wave on the plate (lobes
 * from its pitch class, rings from its octave), seeds are thrown from the track's lantern and roll to the nodal lines, blooms
 * grow there only while the harmony is steady, shake back to seed when it changes violently and wither with a scene; the
 * state is small (one word a seed) and its budget is held here; the
 * overload guard prunes visibly; a garden at rest (motion still, or nothing sounding) changes nothing from one frame to the
 * next. The glitch schedule is the same for a seed (garden_test.sh checks it against an independent port of the hash:
 * "garden_test schedule" prints it), a glitch begins at most three times in any second (WCAG 2.3.1) and the guard is what
 * holds that. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "garden.h"

static int bad;
static void check(const char *what, int ok)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    bad |= !ok;
}

#define SEED_FIXED 0xC0FFEE11u
#define FRAME_MS 33u                                 /* the state's own step (GD_TICK_MS) */

/* a garden as the page opens it on a project: every track's patterns fed, the first look taken */
static void open_tracks(gd_t *g, gd_in_t *in, uint32_t user, int patterned)
{
    memset(g, 0, sizeof *g);
    for (int t = 0; t < GD_N; t++)
        gd_seed_feed(g, t, 0x1000u + 7u * (uint32_t)t, t < patterned, (uint8_t)user);
    memset(in, 0, sizeof *in);
    for (int t = 0; t < GD_N; t++)
        in->cut[t] = 80;
    in->vcap = GD_NM;
    in->now = 1000;
    in->step = 4;
    gd_step(g, in);
}
static void open_garden(gd_t *g, gd_in_t *in, uint32_t user)
{
    open_tracks(g, in, user, 6);
}

/* n frames on, the sixteenths of a 120 BPM song going by */
static void run(gd_t *g, gd_in_t *in, int n)
{
    for (int f = 0; f < n; f++) {
        in->now += FRAME_MS;
        in->step = 4u + (in->now - 1000u) / 125u;
        gd_step(g, in);
    }
}

/* track t sounds note n at velocity v, and its meter reads it */
static void strike(gd_in_t *in, int t, int n, int v)
{
    in->hit[t]++, in->vel[t] = (uint8_t)v, in->nn[t] = 1, in->note[t][0] = (uint8_t)n, in->lvl[t] = (uint8_t)(v + 20 > 255 ? 255 : v + 20);
}

static int seeds_of(const gd_t *g, int t)
{
    int n = 0;
    for (int i = t; i < GD_NS; i += GD_N)
        n += gd_sr(g, i) != GD_OFF;
    return n;
}
static int in_flight(const gd_t *g)
{
    int n = 0;
    for (int i = 0; i < GD_NS; i++)
        n += gd_sr(g, i) != GD_OFF && gd_flying(g, i);
    return n;
}
static int flier_of(const gd_t *g, int t)            /* the first of track t's seeds in flight, or -1 */
{
    for (int i = t; i < GD_NS; i += GD_N)
        if (gd_sr(g, i) != GD_OFF && gd_flying(g, i))
            return i;
    return -1;
}
static int mode_of(const gd_t *g, int n, int m)      /* the sounding mode with these lobes and rings, or -1 */
{
    for (int k = 0; k < GD_NM; k++)
        if (g->md[k].amp && g->md[k].n == n && g->md[k].m == m)
            return k;
    return -1;
}

/* how far the free seeds on the plate are from a nodal line: the mean of the plate's displacement there, of 256. RANDOM: the
 * same seeds put where a hash says instead (what the number is for seeds that know nothing of the plate) */
static int mean_off(const gd_t *g, uint32_t random)
{
    gd_t c = *g;
    unsigned amps = gd_strength(g);
    int n = 0, sum = 0;
    for (int i = 0; i < GD_NS && amps; i++) {
        int w;
        if (gd_sr(g, i) == GD_OFF || gd_flying(g, i) || gd_bloomed(g, i))
            continue;
        if (random) {
            uint32_t h = gd_hash(random, (uint32_t)i);
            gd_seed_put(&c, i, 1u + (h >> 8) % 125u, h >> 20, 0);
        }
        w = gd_seed_field(&c, i, 0, 0) * 2 / (int)amps;
        sum += w < 0 ? -w : w, n++;
    }
    return n ? sum / n : 0;
}

/* a steady chord (C E G on tracks 0 to 2) struck every beat until the garden has grown */
static const int CHORD[3] = {48, 52, 55};
static void steady(gd_t *g, gd_in_t *in, int secs)
{
    for (int s = 0; s < secs * 2; s++) {
        for (int t = 0; t < 3; t++)
            strike(in, t, CHORD[t], 100);
        run(g, in, 15);
    }
}
static unsigned bloom_sum(const gd_t *g)             /* how much is in bloom, the withering left out */
{
    unsigned n = 0;
    for (int b = 0; b < GD_NB; b++)
        n += g->bl[b].g & 128u ? 0u : (g->bl[b].g & 127u) + (g->bl[b].g ? 1u : 0u);
    return n;
}

/* ---- the schedule, printed for garden_test.sh to hold against its own hash */
static void print_schedule(void)
{
    for (int lvl = GG_SOFT; lvl < GG_N; lvl++)
        for (uint32_t beat = 0; beat < 512; beat++) {
            int k = gd_pick(SEED_FIXED, beat, lvl);
            if (k != GK_NONE)
                printf("%d %u %d %u\n", lvl, (unsigned)beat, k, gd_glitch_ms(SEED_FIXED, beat));
        }
}

/* ---- a song's run: the glitch begins, as (time, kind, duration) */
typedef struct { uint32_t t, beat; int kind; unsigned dur; } begin_t;
#define MAXB 4096
static begin_t bg[MAXB];
static int nb;

/* run SECS seconds of a playing project at STEP_MS a sixteenth, at glitch knob LEVEL. SHORT: end each glitch the frame
 * it begins (a test of the guard alone: the real durations never ask it for much); NOGUARD: forget the guard's
 * record before every frame. Returns the begins in bg[] */
static void run_song(unsigned secs, unsigned step_ms, int level, int shorten, int noguard)
{
    gd_t g;
    gd_in_t in;
    uint32_t t0 = 1000;
    open_garden(&g, &in, 0);
    g.wseed = SEED_FIXED;
    nb = 0;
    in.playing = 1, in.level = (uint8_t)level;
    for (uint32_t now = t0; now < t0 + secs * 1000u; now += FRAME_MS) {
        uint8_t kind0;
        in.now = now;
        in.step = 4u + (now - t0) / step_ms;
        if (noguard)
            g.nflash = 0;
        kind0 = g.g_kind;
        gd_step(&g, &in);
        if (g.g_kind && !kind0 && nb < MAXB)
            bg[nb++] = (begin_t){now, in.step >> 2, g.g_kind, g.g_dur};
        if (shorten)
            g.g_kind = g.g_amt = 0;
    }
}

static int window_max(void)                          /* the most begins in any 1000 ms (half open) */
{
    int most = 0;
    for (int i = 0; i < nb; i++) {
        int n = 0;
        for (int j = i; j < nb && bg[j].t < bg[i].t + GD_FLASH_MS; j++)
            n++;
        if (n > most)
            most = n;
    }
    return most;
}

static void test_schedule(void)
{
    begin_t first[MAXB];
    int n1, same = 1, apart = 1, matches = 1;
    run_song(120, 125, GG_WILD, 0, 0);               /* 120 BPM, two minutes */
    n1 = nb;
    memcpy(first, bg, sizeof first);
    run_song(120, 125, GG_WILD, 0, 0);
    same = nb == n1 && !memcmp(first, bg, sizeof bg[0] * (size_t)nb);
    for (int i = 0; i < nb; i++) {
        matches &= bg[i].kind == gd_pick(SEED_FIXED, bg[i].beat, GG_WILD) &&
                   bg[i].dur == gd_glitch_ms(SEED_FIXED, bg[i].beat);
        if (i)
            apart &= bg[i].t - bg[i - 1].t >= 360u;
    }
    check("a seed's glitches are the same on a second run (times, kinds, lengths)", n1 > 20 && same);
    check("each glitch is the one its beat's hash picks, as long as it says", matches);
    check("no glitch begins while the last is running (at least 360 ms apart)", apart);

    run_song(120, 125, GG_OFF, 0, 0);
    check("glitch off: none", nb == 0);
    {
        gd_t g;
        gd_in_t in;
        int begun = 0;
        open_garden(&g, &in, 0);
        g.wseed = SEED_FIXED;
        in.playing = 0, in.level = GG_WILD;
        for (uint32_t now = 1000; now < 61000u; now += FRAME_MS) {
            in.now = now, in.step = 4u + (now - 1000u) / 125u;
            gd_step(&g, &in);
            begun |= g.g_kind;
        }
        check("nothing playing: none (the steps still count)", !begun);
    }
    run_song(120, 125, GG_SOFT, 0, 0);
    {
        int soft = nb;
        run_song(120, 125, GG_WILD, 0, 0);
        check("the knob is a rate: wild glitches more than soft", soft > 0 && nb > soft);
    }
}

static void test_flash(void)
{
    int seen_kinds = 0, w;
    run_song(300, 50, GG_WILD, 0, 0);                /* 300 BPM, the fastest, five minutes */
    w = window_max();
    for (int i = 0; i < nb; i++)
        seen_kinds |= 1 << bg[i].kind;
    check("at 300 BPM, wild, five minutes: some glitches, every kind among them",
          nb > 100 && seen_kinds == (1 << GK_TEAR | 1 << GK_FOLD | 1 << GK_HUE | 1 << GK_DERES));
    check("at 300 BPM, wild: at most 3 begin in any second", w <= (int)GD_FLASH_MAX);
    run_song(300, 50, GG_WILD, 1, 0);
    w = window_max();
    check("the guard alone (glitches ended at once): 3 in a second, not 4", nb > 200 && w == (int)GD_FLASH_MAX);
    run_song(300, 50, GG_WILD, 1, 1);
    w = window_max();
    check("control: with the guard's record wiped every frame, a second holds more than 3", w > (int)GD_FLASH_MAX);

    {                                                /* the guard's own rule, at its edges */
        gd_t g;
        memset(&g, 0, sizeof g);
        check("guard: empty, ok", gd_flash_ok(&g, 5000));
        gd_flash_note(&g, 5000), gd_flash_note(&g, 5100), gd_flash_note(&g, 5200);
        check("guard: three in the last second, not ok", !gd_flash_ok(&g, 5300));
        check("guard: not ok 1 ms short of the oldest's second", !gd_flash_ok(&g, 5999));
        check("guard: ok when the oldest is a second old", gd_flash_ok(&g, 6000));
        memset(&g, 0, sizeof g);
        gd_flash_note(&g, 65000), gd_flash_note(&g, 65100), gd_flash_note(&g, 65200);
        check("guard: not ok across the 16-bit clock's wrap, 1 ms short", !gd_flash_ok(&g, 65000u + 999u));
        check("guard: ok a second on, across the wrap", gd_flash_ok(&g, 65000u + 1000u));
    }
}

/* ---- a note is a wave */
static void test_waves(void)
{
    gd_t g;
    gd_in_t in;
    int k, third;
    open_garden(&g, &in, 0);
    in.playing = 1;
    strike(&in, 0, 60, 100);                         /* C4: one lobe, three rings */
    run(&g, &in, 12);
    k = mode_of(&g, 1, 3);
    check("a note sets a standing wave: its pitch class the lobes, its octave the rings", k >= 0 && gd_modes(&g) == 1 && g.md[k].trk == 0);
    strike(&in, 1, 64, 100);                         /* E4 */
    run(&g, &in, 12);
    check("a second note superposes: two waves, each with its own lobes", mode_of(&g, 1, 3) >= 0 && mode_of(&g, 5, 3) >= 0 && gd_modes(&g) == 2);
    strike(&in, 2, 72, 100);                         /* C5: the same lobes as C4, one more ring */
    run(&g, &in, 12);
    third = mode_of(&g, 1, 4);
    check("the same pitch class an octave up is its own wave (more rings), not the first one louder", third >= 0 && mode_of(&g, 1, 3) >= 0 && gd_modes(&g) == 3);

    {                                                /* the field is the sum, and a nodal line is where it is zero */
        int w0 = gd_field(&g, 0, 0, 0, 0), plain = 0;
        for (int j = 0; j < GD_NM; j++)
            if (g.md[j].amp) {
                gd_t one;
                memset(&one, 0, sizeof one);
                one.md[0] = g.md[j];
                plain += gd_field(&one, 0, 0, 0, 0);
            }
        check("the plate's displacement is the waves' sum", w0 == plain);
    }

    open_garden(&g, &in, 0);
    in.playing = 1, in.chord[0] = 57, in.chord[1] = 61, in.nchord = 2;
    run(&g, &in, 12);
    check("a held chord (conductor) sets its waves with no track striking", gd_modes(&g) == 2 && mode_of(&g, 10, 2) >= 0 && mode_of(&g, 2, 3) >= 0);

    open_garden(&g, &in, 0);
    in.playing = 1;
    run(&g, &in, 60);
    check("control: nothing struck, no wave and nothing thrown", gd_modes(&g) == 0 && in_flight(&g) == 0);
}

static int random_off(const gd_t *g)                 /* mean_off for places a hash picks, over 16 draws */
{
    int sum = 0;
    for (uint32_t k = 1; k <= 16; k++)
        sum += mean_off(g, k * 2654435761u);
    return sum / 16;
}

/* ---- the seed's word, and the budget it is held to */
static void test_word(void)
{
    gd_t g;
    int ok = 1;
    memset(&g, 0, sizeof g);
    for (unsigned r = 0; r < GD_OFF; r++)
        for (unsigned a = 0; a < 256; a += 5)
            for (unsigned f = 0; f < 2; f++) {
                gd_seed_put(&g, 7, r, a, f);
                ok &= gd_sr(&g, 7) == r && gd_sa(&g, 7) == a && gd_flying(&g, 7) == (int)f && gd_sr(&g, 7) != GD_OFF;
            }
    check("a seed's word holds a radius 0 .. 126, an angle and flight, none of them read as off the plate", ok);
    {
        gd_in_t in;
        int n;
        open_garden(&g, &in, 0);
        n = gd_seeds(&g);
        check("the page opens with seed 0 on the plate", gd_sr(&g, 0) != GD_OFF && n > 0);
        gd_seed_put(&g, 0, GD_OFF, 9, 0);
        check("a radius of 127 is off the plate: not counted", gd_sr(&g, 0) == GD_OFF && gd_seeds(&g) == n - 1);
        gd_seed_put(&g, 0, 60, 9, 0);
        check("and put back on, it is counted again", gd_sr(&g, 0) == 60 && gd_seeds(&g) == n);
    }
    check("a radius as the plate takes it spans it (1 .. 253 of 255), never the rim", gd_r8(0) == 1 && gd_r8(GD_OFF - 1) == 253);
    check("the state is within its SRAM budget (324 bytes: a word a seed, the rest packed)", sizeof(gd_t) <= 324);
    check("a track has the same number of seeds as every other", GD_NS % GD_N == 0 && GD_NS / GD_N >= 8);
}

/* ---- seeds: thrown from the lantern, rolling to the nodal lines */
static void chord_plate(gd_in_t *in)                 /* a held chord: waves that stay as they are */
{
    in->nchord = 3, in->chord[0] = 52, in->chord[1] = 59, in->chord[2] = 66;
}
static void test_seeds(void)
{
    gd_t g;
    gd_in_t in;
    int off0, off1, off_rand, lant, f3;
    open_garden(&g, &in, 0);
    check("the page opens with half of each patterned track's bed sown, none where a track has nothing", seeds_of(&g, 0) == GD_NS / GD_N / 2 && seeds_of(&g, 7) == 0);
    in.playing = 1, in.pan[3] = 0;
    strike(&in, 3, 60, 100);
    run(&g, &in, 1);
    f3 = flier_of(&g, 3);
    lant = (GD_LANTERN + 32 * 3) & 255;
    check("a hit throws three seeds (velocity 100) from the rim, from that track's lantern, each its own seed",
          in_flight(&g) == 3 && f3 >= 0 && gd_sr(&g, f3) >= GD_LAND - 6 && abs((int)gd_sa(&g, f3) - lant) <= 8);
    in.pan[3] = -64;
    in.hit[3]++;
    run(&g, &in, 1);
    {
        int d = 0;
        for (int i = 3; i < GD_NS; i += GD_N)
            if (gd_flying(&g, i) && gd_sr(&g, i) >= GD_LAND - 6)
                d = (int)gd_sa(&g, i) - lant;
        check("the track's pan swings where on the rim it is thrown from", d < -4 && d >= -28);
    }
    in.pan[3] = 0;
    run(&g, &in, 60);
    check("a thrown seed flies in and lands (none in flight a second on)", in_flight(&g) == 0);

    open_garden(&g, &in, 0);
    in.playing = 1;
    for (int t = 0; t < GD_N; t++)
        strike(&in, t, 55 + t, 127);
    run(&g, &in, 1);
    {
        int sum = 0;
        for (int t = 0; t < GD_N; t++)
            sum += seeds_of(&g, t) > 0;
        check("hard hits (velocity 127) throw three seeds each, from all eight lanterns", sum == GD_N && in_flight(&g) == 3 * GD_N);
    }
    {                                                /* the bed is a ring of slots: a full bed recycles, and never takes a seed a bloom holds */
        gd_t h;
        gd_in_t ih;
        int held = 0, same = 1;
        uint16_t was[GD_NS];
        open_garden(&h, &ih, 0);
        ih.playing = 1, ih.bloom = 64, ih.scene = 1;
        h.scene = 1;
        steady(&h, &ih, 30);
        for (int b = 0; b < GD_NB; b++)
            held += h.bl[b].g != 0;
        memcpy(was, h.sd, sizeof was);
        for (int r = 0; r < 12; r++) {
            for (int t = 0; t < 3; t++)
                strike(&ih, t, CHORD[t], 127);
            run(&h, &ih, 2);
        }
        for (int b = 0; b < GD_NB; b++)
            if (h.bl[b].g)
                same &= h.sd[h.bl[b].i] == was[h.bl[b].i];
        check("a rooted seed is never thrown again, however hard its track is struck", held >= 3 && same);
    }
    {                                                /* the plate moves on (the same pitch classes an octave up: no unrest): seeds a bloom holds stay put, the rest roll */
        gd_t h;
        gd_in_t ih;
        uint16_t was[GD_NS];
        int bi[GD_NB], held = 0, same = 1, rolled = 0;
        open_garden(&h, &ih, 0);
        ih.playing = 1, ih.bloom = 64, ih.scene = 1;
        h.scene = 1;
        steady(&h, &ih, 30);
        memcpy(was, h.sd, sizeof was);
        for (int b = 0; b < GD_NB; b++)
            bi[b] = h.bl[b].g ? h.bl[b].i : -1;
        for (int s = 0; s < 6; s++) {
            for (int t = 0; t < 3; t++)
                strike(&ih, t, CHORD[t] + 12, 100);
            run(&h, &ih, 15);
        }
        for (int b = 0; b < GD_NB; b++)
            if (bi[b] >= 0 && h.bl[b].g && h.bl[b].i == bi[b])
                held++, same &= h.sd[bi[b]] == was[bi[b]];
        for (int i = 0; i < GD_NS; i++)
            rolled += !gd_bloomed(&h, i) && gd_sr(&h, i) != GD_OFF && !gd_flying(&h, i) && h.sd[i] != was[i];
        check("a bloom holds its seed still while the plate moves on", held >= 3 && same);
        check("control: the seeds no bloom holds roll to the new plate's lines", rolled >= 5);
    }
    {                                                /* one track cannot take the garden: it blooms on GD_PER of its seeds at most */
        gd_t h;
        gd_in_t ih;
        int own = 0;
        open_tracks(&h, &ih, 0, 1);
        ih.playing = 1, ih.bloom = 127, ih.scene = 1;
        h.scene = 1;
        for (int s = 0; s < 60; s++) {
            strike(&ih, 0, CHORD[0], 127);
            run(&h, &ih, 15);
        }
        for (int b = 0; b < GD_NB; b++)
            own += h.bl[b].g && (h.bl[b].i & 7) == 0;
        check("a track that sounds on its own blooms on GD_PER of its seeds, no more", own == GD_PER && seeds_of(&h, 0) > GD_PER);
    }

    open_garden(&g, &in, 0);
    in.playing = 1, in.energy = 64;
    for (int t = 0; t < 3; t++)
        strike(&in, t, CHORD[t], 100);
    run(&g, &in, 1);
    off0 = mean_off(&g, 0);
    off_rand = random_off(&g);
    steady(&g, &in, 10);
    off1 = mean_off(&g, 0);
    check("sown seeds know nothing of the plate (put anywhere they sit 40 of 256 or more from its lines)", off_rand > 40);
    check("seeds roll down the plate's energy to its nodal lines (a frame on they are pulled in, ten seconds on they lie on them)",
          off0 * 2 < off_rand && off1 * 4 < off0 && gd_resting(&g) > 0);

    {                                                /* a held plate: the seeds come to rest on its lines, and stay there */
        gd_t h;
        gd_in_t ih;
        int rest_at[3], seeds, at_start;
        open_garden(&h, &ih, 0);
        ih.playing = 1;
        chord_plate(&ih);
        run(&h, &ih, 1);
        seeds = gd_seeds(&h);
        at_start = gd_resting(&h);
        for (int k = 0; k < 3; k++) {
            run(&h, &ih, 30);
            rest_at[k] = gd_resting(&h);
        }
        check("on a held plate, the frame it starts to ring, most seeds are not yet on its lines", seeds >= 25 && at_start * 3 < seeds);
        check("they come to rest on its nodal lines within a second (eight in ten), then nine in ten, and stay", rest_at[0] * 10 >= seeds * 8 && rest_at[2] * 10 >= seeds * 9);
        check("at rest they are on the lines: the mean displacement under them is a tenth of a random place's", mean_off(&h, 0) * 10 < random_off(&h));
    }
    {                                                /* the ENERGY knob is how briskly they roll */
        gd_t slow, quick;
        gd_in_t is, iq;
        open_garden(&slow, &is, 0), open_garden(&quick, &iq, 0);
        is.playing = iq.playing = 1, is.energy = 0, iq.energy = 127;
        chord_plate(&is), chord_plate(&iq);
        run(&slow, &is, 8), run(&quick, &iq, 8);
        check("a higher ENERGY brings the seeds to the lines sooner", gd_resting(&quick) > gd_resting(&slow));
    }
    {                                                /* a steady arpeggio moves the plate every few frames: the seeds still keep to its lines */
        static const int ARP[8] = {48, 52, 55, 52, 48, 60, 55, 64};
        gd_t h;
        gd_in_t ih;
        long real = 0, rand_ = 0, rest = 0;
        int samples = 0, last = -1000, ni = 0;
        open_garden(&h, &ih, 0);
        ih.playing = 1;
        for (int f = 0; f < 1800; f++) {             /* a minute of eighth notes at 200 BPM on track 3 */
            int age = (int)(ih.now - 1000u) - last;
            if (age >= 150)
                strike(&ih, 3, ARP[ni++ & 7], 110), last = (int)(ih.now - 1000u);
            ih.lvl[3] = (uint8_t)(age < 400 ? 200 - age / 2 : 0);
            run(&h, &ih, 1);
            if (f > 300 && f % 3 == 0 && gd_strength(&h)) {
                real += mean_off(&h, 0), rand_ += mean_off(&h, (uint32_t)f), rest += gd_resting(&h), samples++;
            }
        }
        check("a steady arpeggio: the free seeds sit nearer the nodal lines than random places by more than half (mean displacement)", samples > 300 && real * 2 < rand_);
        check("and some of them lie on a line at most moments", rest > samples);
    }

    {                                                /* control: the same seeds with nothing sounding do not move */
        gd_t h;
        uint16_t a[GD_NS];
        open_garden(&h, &in, 0);
        in.playing = 1;
        memcpy(a, h.sd, sizeof a);
        run(&h, &in, 300);
        check("control: with nothing sounding the seeds lie where they were sown", !memcmp(a, h.sd, sizeof a) && gd_seeds(&h) > 20);
    }
}

/* ---- muted, soloed and trimmed tracks */
static void test_tracks(void)
{
    gd_t g;
    gd_in_t in;
    int base;
    open_garden(&g, &in, 0);
    in.playing = 1, in.mute = 1 << 2;
    base = seeds_of(&g, 2);
    for (int r = 0; r < 8; r++) {
        strike(&in, 2, 60, 127), strike(&in, 0, 67, 127);
        run(&g, &in, 6);
    }
    check("a muted track plants nothing: no seed thrown, no wave", seeds_of(&g, 2) == base && mode_of(&g, 1, 3) < 0);
    check("control: the track beside it, unmuted, does", seeds_of(&g, 0) > base && mode_of(&g, 8, 3) >= 0);
    run(&g, &in, 60);
    check("a muted track's lantern goes dark", g.wilt[2] > 240 && g.wilt[0] == 0);

    open_garden(&g, &in, 0);
    in.playing = 1, in.mute = (uint8_t)~(1u << 5), in.solo = 1 << 5;
    run(&g, &in, 60);
    check("a solo: the rest wilt, the soloed track stands, its lantern is marked", g.wilt[5] == 0 && g.wilt[0] > 240 && g.solo == 1 << 5);

    open_garden(&g, &in, 0);                         /* a trimmed track's blooms wilt, the others' stand */
    in.playing = 1, in.bloom = 64, in.scene = 1;
    g.scene = 1;
    steady(&g, &in, 30);
    {
        int before = 0, after_trimmed = 0, after_free = 0;
        for (int b = 0; b < GD_NB; b++)
            before += (g.bl[b].g & 127u) > 12u && (g.bl[b].i & 7) < 3;
        in.vcap = 1;
        for (int s = 0; s < 14; s++) {
            for (int t = 0; t < 3; t++)
                strike(&in, t, CHORD[t], 100);
            run(&g, &in, 15);
        }
        for (int b = 0; b < GD_NB; b++) {
            int t = g.bl[b].i & 7, big = (g.bl[b].g & 127u) > 12u && !(g.bl[b].g & 128u);
            after_trimmed += big && g.trim >> t & 1u;
            after_free += big && t < 3 && !(g.trim >> t & 1u);
        }
        check("the voice cap cuts the tracks' waves and their blooms wilt away with them", g.trim != 0 && before >= 2 && after_trimmed == 0);
        check("control: the track the cap leaves sounding keeps its blooms", after_free >= 1);
    }
    open_garden(&g, &in, 0);                         /* the overload guard prunes: its cap is the voices the engine has left */
    in.playing = 1, in.vcap = 2;
    for (int t = 0; t < 5; t++)
        strike(&in, t, 48 + 2 * t, 100);
    run(&g, &in, 30);
    check("the voice guard's cap of 2 leaves two waves", gd_modes(&g) == 2);
    check("and shows it: the pruned tracks are marked as trimmed", __builtin_popcount(g.trim) >= 1 && __builtin_popcount(g.trim) <= 3);
    {
        int fading = 0;
        for (int k = 0; k < GD_NM; k++)
            fading += g.md[k].trk < GD_N && g.trim >> g.md[k].trk & 1u && g.md[k].to > 0 && g.md[k].amp == 0;
        check("a trimmed track's wave has faded out though its note is held", fading >= 1);
    }
    open_garden(&g, &in, 0);
    in.playing = 1, in.vcap = GD_NM;
    for (int t = 0; t < 5; t++)
        strike(&in, t, 48 + 2 * t, 100);
    run(&g, &in, 30);
    check("control: with all the voices free five waves stand and nothing is trimmed", gd_modes(&g) == 5 && g.trim == 0);
}

/* ---- blooms */
static void test_blooms(void)
{
    gd_t g;
    gd_in_t in;
    int grown;
    open_garden(&g, &in, 0);
    in.playing = 1, in.bloom = 64, in.scene = 1;
    g.scene = 1;
    steady(&g, &in, 30);
    grown = gd_blooms(&g);
    check("a steady harmony grows blooms on seeds resting on a nodal line", grown >= 3);
    {
        int on_line = 1, n = 0;
        unsigned amps = gd_strength(&g);
        for (int b = 0; b < GD_NB; b++)
            if (g.bl[b].g & 127u) {
                int w = gd_seed_field(&g, g.bl[b].i, 0, 0);
                on_line &= gd_within(w, amps, GD_STAY + 24u) && gd_bloomed(&g, g.bl[b].i);
                n++;
            }
        check("every bloom is on a rooted seed still near a nodal line", n >= grown && on_line);
    }

    {                                                /* violent change: six pitch classes the harmony has not had, at once */
        static const int NEW[6] = {50, 54, 58, 49, 53, 56};
        for (int j = 0; j < 6; j++)
            strike(&in, 3 + j % 5, NEW[j], 127), in.nn[3 + j % 5] = 1;
        run(&g, &in, 1);
        check("six new pitch classes at once: the unrest is past the point where a bloom holds", g.jolt > GD_SHAKE);
        run(&g, &in, 45);
        check("and the blooms are shaken back to seed", gd_blooms(&g) == 0);
        check("their seeds are still on the plate, free to roll again", gd_seeds(&g) >= grown && !gd_bloomed(&g, 0));
    }
    {                                                /* growth waits for calm */
        int held = 0, grew = 0, calm = 0;
        unsigned prev = bloom_sum(&g);
        for (int f = 0; f < 240; f++) {
            unsigned sum;
            if (f % 15 == 0)
                for (int t = 0; t < 3; t++)
                    strike(&in, t, CHORD[t], 100);
            run(&g, &in, 1);
            sum = bloom_sum(&g);
            held += g.jolt >= GD_CALM;
            grew += g.jolt >= GD_CALM && sum > prev;
            calm += g.jolt < GD_CALM && sum > prev;
            prev = sum;
        }
        check("while the unrest is past calm no bloom grows and none is born", held > 10 && grew == 0);
        check("control: once it has calmed they grow again", calm > 0);
    }
    {                                                /* a milder change: three new pitch classes, past calm but short of a shake */
        gd_t y;
        gd_in_t iy;
        int held = 0, grew = 0, calm = 0, shrunk = 0;
        unsigned prev;
        open_garden(&y, &iy, 0);
        iy.playing = 1, iy.bloom = 64, iy.scene = 1;
        y.scene = 1;
        steady(&y, &iy, 5);
        for (int j = 0; j < 3; j++)
            strike(&iy, 3 + j, 50 + 4 * j, 100);
        run(&y, &iy, 1);
        prev = bloom_sum(&y);
        check("three new pitch classes: unrest past calm and short of a shake", y.jolt >= GD_CALM && y.jolt <= GD_SHAKE && prev > 3);
        for (int f = 0; f < 240; f++) {
            unsigned sum;
            if (f % 15 == 0)
                for (int t = 0; t < 3; t++)
                    strike(&iy, t, CHORD[t], 100);
            run(&y, &iy, 1);
            sum = bloom_sum(&y);
            held += y.jolt >= GD_CALM;
            grew += y.jolt >= GD_CALM && sum > prev;
            shrunk += prev > sum + 6u;
            calm += y.jolt < GD_CALM && sum > prev;
            prev = sum;
        }
        check("a milder change holds the beds still: no growth while past calm, and no shaking apart", held > 10 && grew == 0 && shrunk == 0);
        check("control: they grow on once calm", calm > 0);
    }
}

static void test_scenes(void)
{
    gd_t g, h;
    gd_in_t in, in2;
    int grown, seeds;
    open_garden(&g, &in, 0);
    in.playing = 1, in.bloom = 64, in.scene = 1;
    g.scene = 1;
    steady(&g, &in, 30);
    grown = gd_blooms(&g);
    seeds = gd_seeds(&g);
    h = g, in2 = in;
    in.scene = 2;
    run(&g, &in, 1);
    {
        int all = 1;
        for (int b = 0; b < GD_NB; b++)
            all &= !g.bl[b].g || (g.bl[b].g & 128u);
        check("a scene change sets every bloom withering and starts the dust's wind", grown >= 3 && all && g.wt > 200);
    }
    {
        int none_new = 1;
        for (int f = 0; f < 20; f++) {
            for (int t = 0; t < 3; t++)
                strike(&in, t, 48 + 4 * t, 100);
            run(&g, &in, 3);
            for (int b = 0; b < GD_NB; b++)
                none_new &= !g.bl[b].g || (g.bl[b].g & 128u);
        }
        check("nothing blooms while the dust blows (the new season's beds wait)", none_new);
    }
    run(&g, &in, 90);
    check("the beds are gone once the dust has blown away: their seeds with them", g.wt == 0 && gd_seeds(&g) < seeds);
    steady(&g, &in, 40);
    check("and the new season grows again", gd_blooms(&g) >= 1);

    run(&h, &in2, 120);                              /* control: no scene change, nothing withers */
    check("control: without a scene change the blooms stay", h.wt == 0 && gd_blooms(&h) >= grown);

    {                                                /* the seasons grow at their own rates */
        int n[4];
        for (int s = 0; s < 4; s++) {
            open_garden(&g, &in, 0);
            in.playing = 1, in.bloom = 64, in.scene = (uint8_t)s;
            g.scene = (uint8_t)s;
            steady(&g, &in, 3);
            n[s] = 0;
            for (int b = 0; b < GD_NB; b++)
                n[s] += g.bl[b].g & 127u;
        }
        check("blooms grow faster in spring and summer than autumn, and slowest in winter (the scene is the season)", n[0] >= n[1] && n[1] > n[2] && n[2] > n[3]);
    }
}

/* ---- the effects */
static void test_effects(void)
{
    gd_t g;
    gd_in_t in;
    int rings = 0;
    open_garden(&g, &in, 0);
    in.playing = 1, in.dms = 300, in.dfb = 128, in.dsend[0] = 200;
    strike(&in, 0, 60, 100);
    run(&g, &in, 1);
    for (int j = 0; j < GD_NR; j++)
        rings += g.rp[j].amp != 0;
    check("a delayed note starts a ripple on the plate", rings == 1);
    {
        int ages = 0;
        run(&g, &in, 5);
        for (int j = 0; j < GD_NR; j++)
            ages |= g.rp[j].age > 0;
        check("it spreads over one repeat", ages);
    }
    run(&g, &in, 120);
    rings = 0;
    for (int j = 0; j < GD_NR; j++)
        rings += g.rp[j].amp != 0;
    check("each repeat comes fainter and the ripple dies away", rings == 0);

    open_garden(&g, &in, 0);
    in.playing = 1, in.dms = 300, in.dfb = 128, in.dsend[0] = 0;
    strike(&in, 0, 60, 100);
    run(&g, &in, 3);
    check("control: no delay send, no ripple", g.rp[0].amp == 0 && g.rp[1].amp == 0);
    open_garden(&g, &in, 0);
    in.playing = 1, in.dms = 0, in.dsend[0] = 200;
    strike(&in, 0, 60, 100);
    run(&g, &in, 3);
    check("control: no delay running, no ripple", g.rp[0].amp == 0);

    open_garden(&g, &in, 0);
    in.playing = 1, in.master = 200, in.rev = 160, in.cho = 120;
    strike(&in, 0, 60, 180);
    run(&g, &in, 90);
    check("reverb is haze that follows the tail, chorus is wind", g.haze > 120 && g.wind > 90);
    in.rev = 0, in.cho = 0;
    run(&g, &in, 150);
    check("and both fade when the returns do", g.haze < 40 && g.wind < 10);
    in.master = 255, in.lvl[0] = 255;
    run(&g, &in, 60);
    check("the moon rides the master level (the rim fills to the top)", g.lv[GD_N] > 240);
    in.master = 0;
    run(&g, &in, 90);
    check("and the lantern follows its track's meter", g.lv[0] > 190 && g.lv[1] < 60);
}

/* ---- the counters, bytes that wrap */
static void test_wrap(void)
{
    uint8_t seen = 250;
    int s0;
    gd_t g;
    gd_in_t in;
    check("gd_hits: 3 more is 3", gd_hits(253, &seen) == 3 && seen == 253);
    check("gd_hits: no change is none", gd_hits(253, &seen) == 0);
    seen = 254;
    check("gd_hits: 254 to 1, over the wrap, is 3", gd_hits(1, &seen) == 3 && seen == 1);
    seen = 7;
    check("gd_hits: a full turn (256 between two looks) reads as none, the one blind spot", gd_hits(7, &seen) == 0);

    open_garden(&g, &in, 0);
    in.playing = 1;
    memset(in.hit, 255, sizeof in.hit);              /* the counters stand at 255 when the page opens: no hits */
    memset(&g, 0, sizeof g);
    for (int t = 0; t < GD_N; t++)
        gd_seed_feed(&g, t, 0x1000u + 7u * (uint32_t)t, 1, 0);
    in.now = 2000;
    gd_step(&g, &in);
    s0 = seeds_of(&g, 0);
    check("opened with the counters at 255: no wave, nothing thrown", gd_modes(&g) == 0 && in_flight(&g) == 0);
    in.hit[0] = 0, in.vel[0] = 90;                   /* 255 -> 0 */
    in.now += FRAME_MS;
    gd_step(&g, &in);
    check("one hit over the wrap (255 to 0) sets a wave and throws two seeds (velocity 90)", gd_modes(&g) == 1 && in_flight(&g) == 2 && seeds_of(&g, 0) == s0 + 2);
    in.now += FRAME_MS;
    gd_step(&g, &in);
    check("and only once", in_flight(&g) == 2 && seeds_of(&g, 0) == s0 + 2);
}

/* ---- at rest, the garden changes nothing */
static void test_rest(void)
{
    gd_t g;
    gd_in_t in;
    uint32_t f0, sig, deco = 7000;
    int moved = 0, sigs = 0;
    open_garden(&g, &in, 0);
    in.still = 1, in.playing = 1, in.level = GG_WILD;
    for (int f = 0; f < 4; f++) {                    /* a few frames to land (the first leaves the opening's values) */
        in.now += FRAME_MS, in.step += 2;
        gd_step(&g, &in);
    }
    f0 = gd_hash_state(&g), sig = gd_sig(&g, 1, deco);
    for (int f = 0; f < 300; f++) {                  /* motion still, hits arriving, a song at 300 BPM, wild: nothing moves */
        for (int t = 0; t < GD_N; t++)
            strike(&in, t, 48 + t, 127), in.lvl[t] = 255;
        in.now += FRAME_MS, in.step += 2, in.master = 255, in.rev = 200, in.cho = 200;
        gd_step(&g, &in);
        moved |= gd_hash_state(&g) != f0;
        sigs |= gd_sig(&g, 1, deco) != sig;
    }
    check("still: every byte of the state is the same after 300 frames of hits, a loud song and glitches", !moved);
    check("still: the picture's signature never moves", !sigs);
    check("still: no wave, no seed in flight, no glitch", gd_modes(&g) == 0 && in_flight(&g) == 0 && g.g_kind == 0);

    open_garden(&g, &in, 0);                         /* silent and not still: it settles, then holds */
    run(&g, &in, 200);
    f0 = gd_hash_state(&g), sig = gd_sig(&g, 1, deco), moved = 0, sigs = 0;
    for (int f = 0; f < 300; f++) {
        run(&g, &in, 1);
        moved |= gd_hash_state(&g) != f0;
        sigs |= gd_sig(&g, 1, deco) != sig;
    }
    check("nothing sounding: once settled, every byte of the state and the signature hold", !moved && !sigs);

    strike(&in, 3, 55, 100);                         /* control: a hit moves it */
    run(&g, &in, 1);
    check("control: a hit wakes it (the state and the signature move)", gd_hash_state(&g) != f0 && gd_sig(&g, 1, deco) != sig);
    open_garden(&g, &in, 0);
    in.still = 1;
    run(&g, &in, 1);
    f0 = gd_hash_state(&g);
    in.still = 0, in.playing = 1;
    strike(&in, 3, 55, 127);
    run(&g, &in, 1);
    check("control: the same hit with motion on moves it", gd_hash_state(&g) != f0 && gd_modes(&g) == 1);
}

/* ---- the genes and determinism */
static void test_genes(void)
{
    gd_t a, b, c;
    gd_in_t in;
    uint16_t before[4];
    int mutated = 0, popped = 0, held = 0;
    uint32_t spr = 0;
    open_garden(&a, &in, 0);
    open_garden(&b, &in, 0);
    open_garden(&c, &in, 1);
    check("the same patterns: the same seed and genes", a.seed == b.seed && !memcmp(a.gene, b.gene, sizeof a.gene));
    {
        int differs = 0;
        for (int k = 0; k < 4; k++)
            differs |= gd_gene_to(&a, k) != gd_gene_to(&c, k);
        check("a different SEED knob: another plate and other genes", a.wseed != c.wseed && differs);
    }
    memcpy(before, a.gene, sizeof before);
    in.playing = 1;
    for (int f = 0; f < 4000; f++) {                 /* about 130 s at 120 BPM: thirty bars, so seven or eight mutations */
        uint16_t was[4];
        memcpy(was, a.gene, sizeof was);
        in.now += FRAME_MS, in.step = 4u + (in.now - 1000u) / 125u;
        gd_step(&a, &in);
        for (int k = 0; k < 4; k++) {
            int d = (int)a.gene[k] - (int)was[k];
            popped |= d > 1500 || d < -1500;         /* more than 2.3 % of a gene's range in a frame */
            spr += d != 0;
        }
    }
    for (int k = 0; k < 4; k++)
        mutated |= a.gene[k] != before[k];
    check("while playing a gene mutates every four bars and eases there", mutated && a.ne[0] + a.ne[1] + a.ne[2] + a.ne[3] >= 6);
    check("no frame moves a gene by more than 1500 of 65535 (it never pops)", !popped && spr > 40);

    open_garden(&b, &in, 0);
    in.playing = 0;
    for (int f = 0; f < 4000; f++) {
        in.now += FRAME_MS, in.step = 4u + (in.now - 1000u) / 125u;
        gd_step(&b, &in);
    }
    held = b.ne[0] + b.ne[1] + b.ne[2] + b.ne[3] == 0;
    check("stopped: the genes stay", held);

    {                                                /* the whole motion is a function of the inputs: no clock, no rand */
        gd_t x, y, z;
        gd_in_t ix, iy, iz;
        open_garden(&x, &ix, 0), open_garden(&y, &iy, 0), open_garden(&z, &iz, 1);
        ix.playing = iy.playing = iz.playing = 1;
        steady(&x, &ix, 6), steady(&y, &iy, 6), steady(&z, &iz, 6);
        check("determinism: the same inputs give the same plate, seeds and blooms, byte for byte",
              gd_hash_state(&x) == gd_hash_state(&y) && !memcmp(x.sd, y.sd, sizeof x.sd));
        check("control: another SEED knob rolls the seeds elsewhere", memcmp(x.sd, z.sd, sizeof x.sd) != 0 && gd_hash_state(&x) != gd_hash_state(&z));
    }
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "schedule")) {
        print_schedule();
        return 0;
    }
    printf("garden state: %u bytes (gd_t)\n", (unsigned)sizeof(gd_t));
    test_schedule();
    test_flash();
    test_waves();
    test_word();
    test_seeds();
    test_tracks();
    test_blooms();
    test_scenes();
    test_effects();
    test_wrap();
    test_rest();
    test_genes();
    puts(bad ? "garden_test: FAILED" : "garden_test: all passed");
    return bad;
}
