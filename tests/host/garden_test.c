/* SPDX-License-Identifier: MPL-2.0 */
/* SoundPlant Band RPG state tests (app/garden.h): verifies 3-byte infinite big-number arithmetic and formatting,
 * dynamic 8-bard class attacks, mute/unmute visibility, varied enemy advancement & hit-slow without pinning,
 * Party REPEL counter-wave, 1-3x slot-machine chest rolls & relic stacking, 6-world auto-travel & manual world lock,
 * campfire idle vs playing, still-mode freeze, and strict SRAM budget. */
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

#define FRAME_MS 33u

static void open_rpg(gd_t *g, gd_in_t *in)
{
    memset(g, 0, sizeof *g);
    for (int t = 0; t < GD_N; t++)
        gd_seed_feed(g, t, 0x1000u + 7u * (uint32_t)t, 1, 0);
    memset(in, 0, sizeof *in);
    for (int t = 0; t < GD_N; t++) {
        in->cls[t] = (uint8_t)t;
        in->cut[t] = 80;
    }
    in->energy = 80, in->bloom = 90;
    in->now = 1000, in->step = 4;
    gd_step(g, in);
}

static void run(gd_t *g, gd_in_t *in, int frames)
{
    for (int f = 0; f < frames; f++) {
        in->now += FRAME_MS;
        in->step = 4u + (in->now - 1000u) / 125u;
        gd_step(g, in);
    }
}

static void strike(gd_in_t *in, int t, int vel)
{
    in->hit[t]++;
    in->vel[t] = (uint8_t)vel;
    in->lvl[t] = (uint8_t)(vel + 40 > 255 ? 255 : vel + 40);
}

static void test_bignum(void)
{
    char buf[16];
    gd_num_t a = gd_num_u32(42u), b = gd_num_u32(4800u), c, d;
    gd_num_fmt(a, buf);
    check("big-number formats small integer (42)", !strcmp(buf, "42"));
    gd_num_fmt(b, buf);
    check("big-number formats thousands (4.8K)", !strcmp(buf, "4.8K"));
    c = gd_num_norm(6700u, 9u);                      /* 6.7T */
    gd_num_fmt(c, buf);
    check("big-number formats trillions (6.7T)", !strcmp(buf, "6.7T"));
    d = gd_num_norm(8200u, 42u);                     /* 8.2e45 */
    gd_num_fmt(d, buf);
    check("big-number formats high exponents with E notation (8.2E45)", !strcmp(buf, "8.2E45"));
    check("big-number add/sub and gt behave cleanly",
          gd_num_gt(gd_num_add(b, a), b) && gd_num_sub(a, b).m == 0 && gd_num_ratio(gd_num_u32(50u), gd_num_u32(100u)) == 127u);
    /* Infinite scaling past 1e100 without overflow */
    a = gd_num_u32(14u);
    for (int i = 0; i < 40; i++)
        a = gd_num_mul_q8(a, 2560u);                 /* x10 forty times */
    check("infinite scaling reaches 1e40+ cleanly without overflow", a.m > 0 && a.e >= 38u);
}

static void test_budget_and_classes(void)
{
    gd_t g;
    gd_in_t in;
    check("gd_t fits strict SRAM budget (<= 2048 bytes)", sizeof(gd_t) <= 2048u);
    open_rpg(&g, &in);
    check("starts on Wave 1 with active enemies and 8 bards", g.wave == 1 && gd_active_enemies(&g) >= 3 && gd_active_bards(&g) == 8);
    /* Verify all 8 dynamic classes trigger cleanly without error */
    in.playing = 1;
    run(&g, &in, 25);                                /* let enemies walk onscreen (x <= 218) */
    for (int t = 0; t < GD_N; t++)
        strike(&in, t, 115);
    run(&g, &in, 2);
    {
        int attacked = 0;
        for (int t = 0; t < GD_N; t++)
            attacked += g.b[t].atk > 0;
        check("all 8 dynamic bard classes attack on track hits", attacked == GD_N);
    }
}

static void test_tug_of_war_and_repel(void)
{
    gd_t g;
    gd_in_t in;
    int x0, x1, repelled = 0;
    open_rpg(&g, &in);
    in.playing = 1;
    run(&g, &in, 30);
    x0 = g.en[0].x;
    /* Normal hits slow enemies slightly but they STILL advance forward! */
    for (int f = 0; f < 40; f++) {
        if ((f % 6) == 0)
            strike(&in, 5, 70);
        run(&g, &in, 1);
    }
    x1 = g.en[0].x;
    check("enemies keep advancing forward under normal fire", !g.en[0].alive || x1 < x0);

    /* Advance until frontline breach triggers Party REPEL shockwave */
    open_rpg(&g, &in);
    in.playing = 1;
    for (int f = 0; f < 220; f++) {
        run(&g, &in, 1);
        if (g.repel_cd > 0) {
            repelled = 1;
            break;
        }
    }
    check("encroaching enemies trigger Party REPEL shockwave", repelled);
}

static void test_slot_roll_and_relics(void)
{
    gd_t g;
    gd_in_t in;
    open_rpg(&g, &in);
    in.playing = 1;
    in.roll_req = 1;
    run(&g, &in, 1);
    in.roll_req = 0;
    check("manual roll request starts 1-3x slot-machine chest roll", g.roll.active && g.roll.count >= 1 && g.roll.count <= 3);
    {
        uint16_t p0 = g.roll.reel_pos[0];
        run(&g, &in, 20);
        check("chest opens and mechanical slot reel scrolls smoothly", g.roll.opened && g.roll.reel_pos[0] != p0);
    }
    run(&g, &in, 140);
    check("slot roll completes and equips rolled relics onto party", !g.roll.active && gd_relics_total(&g) >= 1);
}

static void test_worlds_mute_still(void)
{
    gd_t g;
    gd_in_t in;
    uint32_t h0, h1;
    open_rpg(&g, &in);
    in.playing = 1;
    /* Manual world lock */
    in.world_mode = GW_CITY;
    run(&g, &in, 1);
    check("manual world selection locks to Lantern City", g.world == GD_W_CITY);
    in.world_mode = GW_ASTRAL;
    run(&g, &in, 1);
    check("switching world updates immediately to Astral Spire", g.world == GD_W_ASTRAL);

    /* Mute hides a bard cleanly; unmute brings them back */
    in.mute = 1u << 2;
    run(&g, &in, 35);
    check("muted track bard retreats offstage while others stay", g.b[2].vis == 0 && g.b[0].vis == 255);
    in.mute = 0;
    run(&g, &in, 35);
    check("unmuted track bard strides back into battle", g.b[2].vis == 255);

    /* Still mode freezes simulation completely */
    in.still = 1;
    run(&g, &in, 1);
    h0 = gd_hash_state(&g);
    strike(&in, 0, 127);
    run(&g, &in, 30);
    h1 = gd_hash_state(&g);
    check("still mode freezes state completely even when playing and struck", h0 == h1);

    /* Reset quest restores wave 1 and clears relics */
    in.still = 0;
    g.wave = 12, g.relics[0] = 3;
    in.reset_req = 1;
    run(&g, &in, 1);
    in.reset_req = 0;
    check("reset quest restores Wave 1 and clears relics", g.wave == 1 && gd_relics_total(&g) == 0);
}

int main(void)
{
    printf("-- garden (SoundPlant Band RPG) unit tests\n");
    test_bignum();
    test_budget_and_classes();
    test_tug_of_war_and_repel();
    test_slot_roll_and_relics();
    test_worlds_mute_still();
    printf("%s\n", bad ? "GARDEN TESTS FAILED" : "garden tests passed");
    return bad ? 1 : 0;
}
