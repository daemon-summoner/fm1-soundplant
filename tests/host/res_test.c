/* SPDX-License-Identifier: MPL-2.0 */
/* app/res.c against regions it may be given: this build's (tools/gen_res.py), none, an older version's without a
 * section, and damaged ones. Every section found lies inside the region. (On the FM-1 the platform already refuses a
 * region that is not this build's: fm1-base device/res.c checks its length and CRC.)
 *   res_test RES.BIN */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const uint8_t *region;
static uint32_t region_n;
static const uint8_t *plat_res(uint32_t *len)
{
    *len = region ? region_n : 0u;
    return region;
}
#include "../../app/res.c"
#include "wavetables.h"                             /* (WT: what the region must hold, byte for byte) */

static int fails;
static void check(const char *what, int ok)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fails += !ok;
}
#define T_909 RES_TAG('N', '9', 'S', '1')
#define T_L RES_TAG('L', 'F', 'L', '1')
#define T_WT RES_TAG('W', 'T', 'B', '1')
static int inside(const uint8_t *p, uint32_t n) { return p >= region && n <= region_n && p <= region + region_n - n; }
/* the readers the app takes the rest of the region by, each its own section */
static const struct { const char *tag, *name; const uint8_t *(*get)(uint32_t *); } SEC[] = {
    {"WTB1", "the wavetables", res_wavetables}, {"DMS1", "the demo songs", res_demos}, {"KIT1", "the kits", res_kits},
    {"HLP1", "the help cards", res_cards}, {"PRS1", "the presets", res_presets}, {"RPG1", "the Bard RPG sprites", res_rpg}};
#define NSEC ((uint32_t)(sizeof SEC / sizeof SEC[0]))
static uint32_t sec_tag(uint32_t k) { return RES_TAG(SEC[k].tag[0], SEC[k].tag[1], SEC[k].tag[2], SEC[k].tag[3]); }

int main(int argc, char **argv)
{
    static uint8_t full[1 << 17], b[1 << 17];
    uint32_t n, len, i, k, j;
    const uint8_t *p;
    char msg[96];
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : 0;
    if (!f) {
        printf("res_test RES.BIN\n");
        return 2;
    }
    n = (uint32_t)fread(full, 1, sizeof full, f);
    fclose(f);

    check("no region: nothing", !res_section(T_L, &len) && !len && !res_data(T_L, 1) && !res_samples(&len) && !len);
    for (k = 0; k < NSEC; k++) {
        len = 1u;
        snprintf(msg, sizeof msg, "  %s: missing", SEC[k].name);
        check(msg, !SEC[k].get(&len) && !len);
    }
    region = full, region_n = n;
    p = res_section(T_L, &len);
    check("this build's region: the letters, inside it", p && len > 4000u && inside(p, len));
    check("  asked for as many bytes as it has, and for one more", res_data(T_L, len) == p && !res_data(T_L, len + 1u));
    p = res_samples(&len);
    check("  the 909 cymbals, inside it", p && len > 60000u && inside(p, len));

    p = res_section(T_WT, &len);
    check("  the wavetable engine's tables, inside it, each byte the synth's own table", p && len == sizeof WT && inside(p, len) &&
          !memcmp(p, WT, sizeof WT));
    check("  asked for as many bytes as they are, and for one more", res_data(T_WT, sizeof WT) == p && !res_data(T_WT, sizeof WT + 1u));

    for (k = 0; k < NSEC; k++) {
        uint32_t want;
        p = SEC[k].get(&len);
        snprintf(msg, sizeof msg, "  %s: the section tagged %s, inside it", SEC[k].name, SEC[k].tag);
        check(msg, p && len > 0u && inside(p, len) && p == res_section(sec_tag(k), &want) && len == want);
    }

    for (k = 0; k < NSEC; k++) {                     /* a region lacking one of them: that reader finds nothing, the rest theirs */
        memcpy(b, full, n);
        region = b;
        for (i = 8; memcmp(b + i, SEC[k].tag, 4); i += 12)
            ;
        b[i + 3] = '0';
        for (j = 0; j < NSEC; j++) {
            p = SEC[j].get(&len);
            snprintf(msg, sizeof msg, "a region without %s: %s %s", SEC[k].name, SEC[j].name, j == k ? "missing" : "there");
            check(msg, j == k ? !p && !len : p && len > 0u && inside(p, len));
        }
    }

    memcpy(b, full, n);                              /* an older version's: large type's three faces, no letters of L */
    region = b;
    for (i = 8; memcmp(b + i, "LFL1", 4); i += 12)
        ;
    memcpy(b + i, "LFT1", 4);
    check("a region without the letters: missing, the cymbals there", !res_data(T_L, 1) && res_samples(&len));

    memcpy(b, full, n);
    memset(b + i + 8, 0xFF, 4);                      /* the section's length past the region's end */
    check("a section too long: missing", !res_section(T_L, &len) && !len);
    memcpy(b, full, n);
    memset(b + i + 4, 0xFF, 4);                      /* its place past the end */
    check("a section past the end: missing", !res_section(T_L, &len));
    memcpy(b, full, n);
    b[0] ^= 1;
    check("another magic: nothing", !res_section(T_L, &len) && !res_samples(&len));
    for (j = 0, k = 0; k < NSEC; k++)
        j += SEC[k].get(&len) != 0 || len != 0u;
    check("  and none of the others' either", !j);
    memset(b, 0xFF, n);
    check("erased flash: nothing", !res_section(T_L, &len));
    memcpy(b, full, n);
    b[4] = b[5] = 0xFF;                              /* more sections than fit */
    check("a count past the end: nothing", !res_section(T_L, &len));
    for (region_n = 0, i = 1, memcpy(b, full, n); region_n < 64u; region_n++)   /* cut short anywhere in its head */
        if (res_section(T_L, &len))
            i = 0;
    check("cut short in its head: nothing", (int)i);
    printf(fails ? "res: %d FAILED\n" : "res: all ok\n", fails);
    return fails != 0;
}
