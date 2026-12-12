/* SPDX-License-Identifier: MPL-2.0 */
/* SoundPlant's pages: the state the input layer (ui.c) and the screen share, and the drawing. Part of the unity
 * build, after project.c and before ui.c; the host simulator includes it too. Polly's framework: a header
 * (the page, the tempo, REC, unsaved; messages and questions in an alert box), the main band (the page's
 * picture), the tag (where you are: track > pattern > scene, the page dots), the four knobs' strip (with
 * the track's ink under the values), the encoders' line and the footer (what the keys do here).
 * Each band is drawn only when what it shows changed (a hash of it). Over the main band: a help card (a
 * button held alone), a list (SEL). The look: below. */

/* The look: a theme (THEMES[]), and in every theme each instrument track its own ink, so the steps, the arrange
 * rows and the mix say whose they are at a glance. On a track's pages its ink is K_NOW (solid: sounding now, the
 * playhead, the picture's line, the background's colour as text on it) and K_TINT (its ink thinned over the
 * background: the steps with notes). Red (K_REC) only for recording, locks and questions. */
typedef struct {
    const char *name;
    uint16_t bg, panel, panel2, line, faint, dim, text, now_m, rec, aux;
    uint16_t ink[NTRK];
    uint8_t tint, mid;                                /* the ink's share over the background, of 16 */
    uint8_t glow;                                     /* neon: soft light round what is lit (knob heads, the playhead) */
} theme_t;
/* the themes (Setup: THEME; the project keeps it in rsv[1]: theme_ix); prism is the default */
static const theme_t THEMES[] = {
    {"tape deck", RGB(24, 18, 14), RGB(44, 34, 26), RGB(70, 56, 42), RGB(74, 60, 46), RGB(120, 100, 80),
     RGB(190, 170, 140), RGB(244, 230, 200), RGB(150, 130, 104), RGB(230, 70, 40), RGB(240, 220, 180),
     {RGB(230, 180, 50), RGB(214, 96, 48), RGB(160, 170, 70), RGB(70, 170, 160), RGB(110, 150, 200), RGB(180, 110, 150),
      RGB(210, 170, 120), RGB(150, 190, 150)}, 6, 9, 0},
    {"blueprint", RGB(16, 48, 104), RGB(24, 62, 128), RGB(40, 84, 156), RGB(60, 100, 170), RGB(110, 140, 200),
     RGB(170, 195, 235), RGB(240, 246, 255), RGB(130, 160, 215), RGB(255, 110, 90), RGB(255, 255, 255),
     {RGB(255, 150, 190), RGB(120, 240, 230), RGB(255, 200, 80), RGB(180, 240, 120), RGB(255, 170, 110),
      RGB(210, 180, 255), RGB(240, 120, 120), RGB(200, 230, 200)}, 7, 11, 0},
    {"b/w", RGB(0, 0, 0), RGB(30, 30, 34), RGB(58, 58, 64), RGB(60, 60, 66), RGB(96, 96, 102),
     RGB(150, 150, 156), RGB(235, 235, 238), RGB(130, 130, 138), RGB(232, 44, 38), RGB(215, 215, 220),
     {RGB(255, 92, 170), RGB(40, 204, 192), RGB(244, 200, 60), RGB(104, 152, 255), RGB(255, 136, 64),
      RGB(110, 216, 110), RGB(178, 136, 255), RGB(214, 176, 136)}, 6, 9, 0},
    {"prism", RGB(6, 7, 16), RGB(14, 16, 34), RGB(26, 29, 58), RGB(36, 40, 76), RGB(70, 76, 128),
     RGB(142, 150, 205), RGB(238, 241, 255), RGB(120, 128, 190), RGB(255, 40, 40), RGB(230, 236, 255),
     {RGB(255, 64, 129), RGB(255, 145, 30), RGB(255, 230, 40), RGB(60, 255, 120), RGB(0, 225, 255),
      RGB(60, 120, 255), RGB(160, 92, 255), RGB(235, 64, 255)}, 6, 10, 1},
    {"flora", RGB(6, 7, 16), RGB(13, 16, 34), RGB(24, 28, 56), RGB(36, 42, 82), RGB(70, 78, 132),
     RGB(142, 156, 214), RGB(240, 246, 255), RGB(122, 138, 206), RGB(255, 48, 64), RGB(32, 220, 255),
     {RGB(255, 72, 208), RGB(40, 255, 178), RGB(255, 232, 120), RGB(32, 220, 255), RGB(82, 138, 255),
      RGB(189, 90, 255), RGB(166, 255, 92), RGB(255, 166, 238)}, 6, 10, 1},
    {"biolume", RGB(5, 9, 18), RGB(11, 20, 36), RGB(20, 36, 62), RGB(32, 56, 92), RGB(62, 98, 138),
     RGB(132, 190, 214), RGB(232, 252, 255), RGB(94, 234, 212), RGB(255, 48, 64), RGB(94, 234, 212),
     {RGB(64, 244, 204), RGB(255, 108, 224), RGB(156, 255, 96), RGB(72, 176, 255), RGB(255, 228, 96),
      RGB(184, 108, 255), RGB(214, 236, 255), RGB(255, 172, 116)}, 6, 10, 1},
    {"acid lab", RGB(7, 10, 8), RGB(15, 22, 17), RGB(26, 38, 29), RGB(40, 58, 44), RGB(74, 104, 80),
     RGB(148, 198, 156), RGB(234, 255, 236), RGB(120, 224, 132), RGB(255, 44, 48), RGB(164, 255, 72),
     {RGB(164, 255, 72), RGB(255, 208, 56), RGB(64, 244, 184), RGB(255, 128, 216), RGB(96, 224, 255),
      RGB(196, 132, 255), RGB(104, 156, 255), RGB(240, 248, 176)}, 6, 10, 1},
    {"studio", RGB(18, 16, 15), RGB(34, 30, 28), RGB(54, 48, 44), RGB(68, 60, 56), RGB(112, 100, 92),
     RGB(184, 168, 156), RGB(246, 238, 228), RGB(218, 136, 98), RGB(232, 52, 44), RGB(242, 186, 122),
     {RGB(238, 142, 82), RGB(96, 204, 184), RGB(242, 208, 92), RGB(108, 176, 238), RGB(218, 124, 198),
      RGB(148, 204, 108), RGB(156, 136, 226), RGB(228, 212, 184)}, 6, 9, 0},
};
#define NTHEMES (sizeof THEMES / sizeof THEMES[0])
#define THEME_DEFAULT 4
#define THEME_SET 0x80u                               /* rsv[1]: a theme picked since 0.11 (before: 0 the default, then the
                                                       * tape deck, then b/w, then prism, now soundplant; 1 and 2 as they were) */
#define LARGE_TYPE 0x40u                              /* rsv[1] with THEME_SET: large type (Setup > SEL > LARGE TYPE) */
static int theme_ix(void)
{
    uint32_t v = proj.rsv[1];
    return (int)(v & THEME_SET ? (v & 0x3Fu) % NTHEMES : v == 1u || v == 2u ? v : THEME_DEFAULT);
}
static void theme_step(int d)
{
    proj.rsv[1] = (uint8_t)(THEME_SET | (proj.rsv[1] & THEME_SET ? proj.rsv[1] & LARGE_TYPE : 0u) |
                            (uint32_t)(theme_ix() + (int)NTHEMES + d) % NTHEMES);
}
static int large_type(void) { return (proj.rsv[1] & (THEME_SET | LARGE_TYPE)) == (THEME_SET | LARGE_TYPE); }
static void large_type_set(int on)
{
    proj.rsv[1] = (uint8_t)(THEME_SET | (on ? LARGE_TYPE : 0u) | (uint32_t)theme_ix());
}
static const theme_t *theme = &THEMES[THEME_DEFAULT];
#define THEME_OF_PROJ() (&THEMES[theme_ix()])
#define AUTOSAVE_OFF 4u                              /* proj.rsv[2]: SoundPlant saves only when SAVE is pressed */
#define LOOP_FREE 8u                                  /* proj.rsv[2]: a loop throw let go drifts (seq.loop_free) */
#define SCENES_AT_END 2u                              /* proj.rsv[2]: a scene's key waits for T1's pattern's end (bit 0: REC's mode) */
#define CC_OUT_OFF 16u                                /* proj.rsv[2]: no MIDI CCs out (midicc.c; on by default) */
#define SCENES_OUT 32u                                 /* proj.rsv[2]: a scene change's Program Change out (midicc.c;
                                                        * off by default, old and new projects alike) */
#define CC_IN_ENDLESS 1u                               /* proj.rsv[3]: CCs in from endless encoders, each a turn
                                                        * (midicc.c cc_delta; absolute by default) */
#define REC_EXTEND 32u                                 /* proj.rsv[3]: REC's MODE extend (rsv[2] bit 0 replace; seq.rec_extend) */
#define REC_OVERDUB 64u                                /* proj.rsv[3]: REC's MODE overdub (none of the three: auto) */
#define OTHER_CH_OFF 128u                              /* proj.rsv[3]: MIDI on channels no track, FX or master is on is ignored */
#define MOD_VIEW_OFF 2u                                /* proj.rsv[3]: no MOD VIEW (on by default, old FM-1s too) */
#define MOTION_STILL 32u                               /* proj.rsv[3]: no easing, glide or fade: every move lands at once */
/* proj.rsv[9]: KNOB GLIDE, the bars a turned knob's value takes to get there while the sequencer plays (0 off) */
static int glide_bars(void) { return proj.rsv[9] <= GLIDE_BARS_MAX ? proj.rsv[9] : 0; }
#define K_BG theme->bg
#define K_PANEL theme->panel
#define K_PANEL2 theme->panel2
#define K_LINE theme->line
#define K_DIM theme->dim
#define K_FAINT theme->faint
#define K_TEXT theme->text
#define K_NOW_M theme->now_m
#define K_REC theme->rec
#define K_SEL K_TEXT                                  /* the cursor, a held step, the knob last turned */
#define K_NOW k_now
#define K_TINT k_tint
#define K_NOW_T k_mid                                 /* the playhead on an empty step: the ink half thinned */
static uint16_t k_now, k_tint, k_mid;
static const theme_t *k_th;                           /* the theme k_now .. were made in */
static uint16_t trk_ink(int t) { return t >= 0 && t < NTRK ? theme->ink[t] : theme->aux; }
static uint16_t ink_mix(uint16_t ink, uint32_t a)    /* the ink at a/16 over the background */
{
    uint32_t pr = K_BG >> 11, pg = K_BG >> 5 & 63u, pb = K_BG & 31u;
    uint32_t r = ink >> 11, g = ink >> 5 & 63u, b = ink & 31u;
    return (uint16_t)(((r * a + pr * (16u - a)) / 16u) << 11 | ((g * a + pg * (16u - a)) / 16u) << 5 |
                      (b * a + pb * (16u - a)) / 16u);
}
static uint16_t trk_tint(int t) { return ink_mix(trk_ink(t), theme->tint); }
static uint16_t col_mix(uint16_t a, uint16_t b, uint32_t s)   /* a moved s/16 of the way to b */
{
    uint32_t ar = a >> 11, ag = a >> 5 & 63u, ab = a & 31u, br = b >> 11, bg = b >> 5 & 63u, bb = b & 31u;
    return (uint16_t)(((ar * (16u - s) + br * s) / 16u) << 11 | ((ag * (16u - s) + bg * s) / 16u) << 5 |
                      (ab * (16u - s) + bb * s) / 16u);
}

/* Motion: a mover follows a target on a critically damped spring (gfx_soundplant.c spring_step), timed by the clock and not
 * by the frame count. Each draw function steps its movers before it hashes its band (never inside the band: the body
 * only draws) and hashes where they are shown, in 1/16 px, so a band redraws while something on it moves and rests
 * when nothing does. Motion still, a first sight of a thing (its key changed) and a long gap (the band was hidden)
 * put the mover on its target at once. */
#define W_SNAP 40.0f                                  /* the rates, 1/s: a settle in about 120, 220 and 400 ms */
#define W_GLIDE 22.0f
#define W_SOFT 12.0f
#define MV_GAP_MS 250u
typedef struct { spring_t s; uint32_t ms, key; } mover_t;
/* an.deco: the decorations' clock, ms. It runs while the output is audible (eng_quiet counts the blocks since it was
 * not, DECO_HOLD_MS of them is the tail's length) and stands still when nothing sounds and in Motion still. */
#define DECO_HOLD_MS 300u
static struct { uint32_t now, deco; uint8_t still; } an;
static void an_view(void);
static void an_frame(void)
{
    uint32_t t = plat_ms(), gap = t - an.now;
    an.still = (proj.rsv[3] & MOTION_STILL) != 0;
    if (!an.still && gap <= MV_GAP_MS && eng_quiet < DECO_HOLD_MS * 441u / (10u * APP_BLOCK))
        an.deco += gap;
    an.now = t;
    an_view();
}
static float mv_to(mover_t *m, uint32_t key, float to, float w)   /* where m is now, on its way to `to` */
{
    uint32_t gap = an.now - m->ms;
    if (m->key != key || !m->ms || an.still || gap > MV_GAP_MS) {
        m->s.x = m->s.to = to;
        m->s.v = 0.0f;
        m->key = key;
        m->ms = an.now ? an.now : 1u;
        return to;
    }
    m->s.to = to;
    if (gap) {
        spring_step(&m->s, (float)gap * 0.001f, w);
        m->ms = an.now;
    }
    return m->s.x;
}
/* The playhead's clock: the engine says which step plays, not how far into it; this is the time since the step changed
 * over the length of the one before (clamped to 1: a swung step that runs long waits at its end) */
typedef struct { uint16_t step; uint32_t t0, per; } phclk_t;
static int playing(void);
static float ph_frac(phclk_t *c, int step)
{
    float f;
    if (!playing() || an.still) {
        c->step = (uint16_t)step;
        c->t0 = an.now;
        return 0.0f;
    }
    if (c->step != step) {
        uint32_t d = an.now - c->t0;
        c->per = d >= 30u && d <= 2000u ? d : 125u;
        c->t0 = an.now;
        c->step = (uint16_t)step;
    }
    f = (float)(an.now - c->t0) / (float)(c->per ? c->per : 125u);
    return f > 1.0f ? 1.0f : f;
}
/* A step the playhead has lit stays lit and fades (AFG_MS): the playhead leaves a trail */
#define AFG_MS 260u
static phclk_t pclk[NSEQT];
static struct { uint8_t e[NSTEP]; uint16_t t[NSTEP]; uint16_t key, at; uint32_t ms; } afg;   /* t: when the playhead reached a step; at: the step it is on, plus 1 (0: none) */
static uint32_t afg_share(uint32_t e) { return (e + 16u) >> 5; }   /* the 0 .. 8 steps a fade is drawn in */
static void afg_tick(int key, int step)
{
    uint32_t d = an.now - afg.ms, dec = d > AFG_MS ? 255u : d * 255u / AFG_MS;
    afg.ms = an.now;
    if (afg.key != (uint16_t)key || an.still) {
        memset(afg.e, 0, sizeof afg.e);
        afg.key = (uint16_t)key;
    } else
        for (uint32_t i = 0; i < NSTEP; i++)
            afg.e[i] = afg.e[i] > dec ? (uint8_t)(afg.e[i] - dec) : 0u;
    if (step >= 0 && step < NSTEP) {
        if (afg.at != (uint16_t)(step + 1))
            afg.t[step] = (uint16_t)an.now;
        else if ((uint16_t)((uint16_t)an.now - afg.t[step]) > 1000u)   /* a held step's age stops short of the 16-bit wrap */
            afg.t[step] = (uint16_t)(an.now - 1000u);
        afg.e[step] = 255u;
    }
    afg.at = step >= 0 && step < NSTEP ? (uint16_t)(step + 1) : 0u;
}
static float ph_pos(int tr, int len)                 /* the playhead along a pattern: 0 .. 1 of its length */
{
    return ((float)(eng_step[tr] % len) + ph_frac(&pclk[tr], eng_step[tr])) / (float)len;
}
static int32_t mv16(float v) { return (int32_t)(v * 16.0f + (v < 0.0f ? -0.5f : 0.5f)); }   /* v in 1/16 px */
static int32_t mv16s(float v)                        /* a shown size or place in 1/16 px: whole pixels in Motion still */
{
    int32_t q = mv16(v);
    return an.still ? (q + 8) & ~15 : q;
}

#include "garden.h"
/* the pages (the spec's Buttons table): a button opens its first page; SELECT turns them. EDIT: the engine
 * (a drum track: the shown key's knobs) and Play (a drum track: the key's model, random, pan, volume); ENV: the
 * envelope, the filter, the filter envelope (a drum track: the shown key's envelope and filter, then the kit's
 * envelope and the kit's bus filter: four pages); FX: the track's own: its two inserts (a kit's on the whole
 * kit, after its bus filter), its sends and the throws (FX I and FX II are GLO's since 2026-11-26, after Mix:
 * page_group, grp_page); ARP three with the arp (its page 2, then hold). EDIT on a synth
 * track: the sound first, then how it plays: Engine, Sub where the engine has a second page of knobs (TP_X1..X4:
 * rayon's fall, acid's drive), Play (mode, glide, bend, octave), Play 2 (volume); rayon: Engine, Sub, Ops (P_KMOD),
 * Play, Play 2; knit: Engine, Osc 2 (osc 2's interval, fine, wave, shape), Mod (P_KMOD: sync, sweep, cross, the sub's
 * type), Levels (the Sub page: osc 2's level, sub, noise, analog), Play, Play 2; a kit or an FX track
 * Engine and Play; the conductor Engine, Play (routing), Sub (Follow) */
enum { P_ARRANGE, P_SONG, P_STEPS, P_BAR, P_ENGINE, P_PLAY, P_PLAY2, P_SUB, P_OSC2, P_KMOD, P_SLICES, P_ENV, P_FILTER, P_ENV2, P_KITF, P_MENV1, P_MENV2, P_CHARACTER, P_INSERT, P_SENDS,
       P_FX1, P_FX2, P_THROWS, P_LFO, P_LFO2, P_PLAYERS, P_PLAYERS2, P_PLAYERS3, P_WEAVE, P_MIX, P_MASTER, P_MASTER2, P_MFILT, P_MASTER3, P_GLFO, P_SETUP,
       P_STATUS, P_GARDEN, P_MOD, P_GEN, P_GEN2, P_CHORD, P_CHORD2, NPAGES };   /* (P_MOD: MOD; P_GEN*: gen; P_CHORD*: Chord Studio) */
static __attribute__((noinline)) const char *str_nth(const char *s, int i)
{
    while (i-- > 0)
        while (*s++) {}
    return s;
}
static const char PAGE_NAMES[] =
    "Arrange\0Song\0Steps\0Steps 2\0Engine\0Play\0Play 2\0Sub\0Osc 2\0Mod\0Slices\0"
    "Envelope\0Filter\0Filter env\0Kit filter\0Mod env 1\0Mod env 2\0Insert 1\0Insert 2\0Sends\0FX I\0"
    "FX II\0Throws\0LFO\0LFO 2\0Players\0Players 2\0Hold\0Weave\0Mix\0"
    "Master EQ\0Master FX\0Master filter\0Master out\0LFO\0Setup\0"
    "Debug\0Garden\0Lanes\0Gen\0Gen timbre\0Chord Studio\0Chord Split";
/* the Garden page's knobs: how often a glitch comes, and the song's seed moved (this session's: not in the project) */
static const char *const WORLD_NAME[GW_N] = {"auto", "deepwood", "coast", "city", "valley", "forge", "astral"};
static uint8_t garden_world = GW_AUTO, garden_seed, garden_roll_req, garden_reset_req;
static gen_hist_t gen_hist;
/* A drawing function with one caller, kept out of line: inlined into draw_page their frames add up past 2 KB, and every
 * sp-relative access in the page code takes the long encoding (2.4 KB of flash at -Oz). */
#define DRAW_FN static __attribute__((noinline))
DRAW_FN void draw_garden(void);
static char *s_cat(char *b, const char *s);
static char *num_s(uint32_t v, char *b);
static const char *const GLFO_SHAPE[NGS + 1] = {"off", "sine", "triangle", "saw up", "saw down", "square", "random"};
static const char *const GLFO_DEST[NGD] = {"cutoff", "reso", "pitch", "pan", "volume", "FX I", "FX II", "insert 1"};
static void glfo_rate_text(int v, char *t)       /* synth.c glfo_hz: 16 bars .. 1/16 synced, then 0.02 .. 10 Hz */
{
    static const char SYNC[] = "16 bars\0" "8 bars\0" "4 bars\0" "2 bars\0" "1 bar\0" "1/2\0" "1/4\0" "1/8\0" "1/16";
    if (v < GL_SYNC_N) {
        s_cat(t, str_nth(SYNC, v));
        return;
    }
    {
        uint32_t c = (uint32_t)(0.02f * fm_exp2f((float)(v - GL_SYNC_N) * (8.96578428f / 118.0f)) * 100.0f + 0.5f);
        char *e = num_s(c / 100u, t);
        *e++ = '.';
        *e++ = (char)('0' + c / 10u % 10u);
        *e++ = (char)('0' + c % 10u);
        s_cat(e, " Hz");
    }
}
static uint32_t glfo_route(void)                 /* the tracks it moves: bit t */
{
    const uint8_t *g = proj.trk[AUX_BRAIN].par;
    return (uint32_t)(g[TP_LX] & 15u) | (uint32_t)(g[TP_LX2] & 15u) << 4;
}
/* a master page's knob k: its value (fx.h MS_*); Master FX's are its slot's (slot_knobs) */
static int mst_m(int p, int k) { return p == P_MASTER ? MS_EQ_LO + k : p == P_MFILT ? MS_DFILT + k : MS_PERC + k; }
/* Master FX's slot as a track's slot 1 (synth.h TP_SLOT[0]): its knobs' names, ranges and texts as a track's are */
static const uint8_t MS_SLOT[SL_N] = {MS_CTYPE, MS_CAMT, MS_CTONE, MS_CK3, MS_CMIX, MS_CX1, MS_CX2, MS_CX3, MS_CX4};
static void mst_par(uint8_t *par)
{
    for (int i = 0; i < NTP; i++)
        par[i] = 0;
    for (int j = 0; j < SL_N; j++)
        par[TP_SLOT[0][j]] = proj.master[MS_SLOT[j]];
}
static const struct { uint8_t btn, first, n; } PAGE_BTN[] = {
    {B_HOME, P_ARRANGE, 2}, {B_SEQ, P_STEPS, 2}, {B_EDIT, P_ENGINE, 7}, {B_ENV, P_ENV, 6}, {B_FX, P_CHARACTER, 6},
    {B_LFO, P_LFO, 2}, {B_ARP, P_PLAYERS, 4}, {B_GLO, P_MIX, 8}, {B_SEQ, P_MOD, 1}};   /* (ranges; FX I and FX II
                                                     * are GLO's: page_group) */   /* (the last: the MOD track's,
                                                     * page_button) */
#define NPAGE_BTN (sizeof PAGE_BTN / sizeof PAGE_BTN[0])
#define G_GLO 7                                      /* (PAGE_BTN's GLO) */
static int page_group(int p)
{
    if (p == P_GARDEN)
        return 0;                                    /* (HOME's third page, past the run of its first two) */
    if (p == P_GEN || p == P_GEN2 || p == P_CHORD || p == P_CHORD2)
        return 6;                                    /* (ARP's generative suite & Chord Studio pages) */
    if (p == P_FX1 || p == P_FX2)                    /* (FX I and FX II: GLO's, after Mix) */
        return G_GLO;
    for (uint32_t i = 0; i < NPAGE_BTN; i++)
        if (p >= PAGE_BTN[i].first && p < PAGE_BTN[i].first + PAGE_BTN[i].n)
            return (int)i;
    return 0;
}
static int group_n(int g);                           /* the pages a button has now (the track decides) */
static const char *const BTN_LABEL[NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ",
                                          "PLAY", "REC", "OCT-", "OCT+"};

/* the tracks: 1-8, then the aux tracks (the tag's short names, the pages' long ones) */
static const char *const TRACK_NAME[NALLTRK] = {"T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8", "COND", "THROW",
                                                "FX I", "FX II", "WEAVE"};
static const char *const NOTE_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
/* the step components (SC_*: the OP-XY's 14, on the white keys with HOME and a step held), their letter on
 * the grid and their name */
static const char *const COMP_NAME[NSC] = {"none", "pulse", "hold", "ratchet", "velocity", "ramp up", "ramp down",
                                           "random", "glide", "bend", "tonality", "jump", "cycle lock",
                                           "cycle trick", "cycle step", "flam"};
static const char COMP_GLYPH[NSC] = "\0PHMV^v?~BTJLCSF";
static const char VEL_VALS[] = "4\0" "8\0" "16\0" "32\0" "64\0" "100\0" "112\0" "127\0" "0\0random";
static const char RAMP_VALS[] = "2 in 1 oct\0" "3 in 1 oct\0" "4 in 1 oct\0" "5 in 1 oct\0" "6 in 1 oct\0" "2 in 3 oct\0" "3 in 3 oct\0" "4 in 3 oct\0"
                                "5 in 3 oct\0random";
static const char PORTA_VALS[] = "10%\0" "20%\0" "30%\0" "40%\0" "50%\0" "60%\0" "70%\0" "80%\0off\0random";
static const char BEND_VALS[] = "down-up\0up-down\0bump down\0bump up\0spring out\0spring in\0"
                                "fade down\0fade up\0random 1\0random 2";
static const char TON_VALS[] = "ignore\0transpose\0oct up\0" "5th up\0" "3rd up\0semi up\0semi down\0"
                               "snap 33%\0snap 66%\0snap 100%";
static const char JUMP_MOVES[] = "forward\0back\0fwd or back\0stay\0align\0random";   /* 4..9 */
static const char *const TS_NAME[NTS] = {"1/2", "1", "2", "3", "4", "5", "6", "8", "16"};
static const char *const LIGHTS_NAME[3] = {"off", "on", "keys"};
/* Setup's CLOCK: the knob's order (internal, receive, send) and the stored SEQ_CLK_* (0, 1 were off, on) */
static const char *const CLOCK_NAME[SEQ_NCLK] = {"internal", "receive", "send"};
static const uint8_t CLOCK_POS[SEQ_NCLK] = {0, 2, 1};                  /* SEQ_CLK_* -> the knob's position */
static const uint8_t CLOCK_AT[SEQ_NCLK] = {SEQ_CLK_INTERNAL, SEQ_CLK_RECEIVE, SEQ_CLK_SEND};
static const char *const CLOCK_ROW[SEQ_NCLK] = {"internal", "sends", "receive"};
static const char *const METRO_NAME[3] = {"off", "rec only", "on"};
static const char *const ONOFF[2] = {"off", "on"};
static const char *const LINK_NAME[9] = {"off", "T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8"};
static const char *const FOLLOW_NAME[NBM] = {"no", "diatonic", "transpose", "harmony", "degree"};
static const char *const CORE2_NAME[4] = {"one core", "two cores", "lost", "barred"};
static const char *const USBA_NAME[3] = {"follows volume", "full level", "stereo"};
static const char *const BRAIN_KNOB[4] = {"key", "scale", "keys to", "snap"};

/* the keys: 0 = F3; the white and the black ones in order */
static const uint8_t WHITE_K[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const uint8_t BLACK_K[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
#define KEY_BASE 53                                  /* F3 at octave 0 */
enum { KM_NONE, KM_PLAY, KM_STEP, KM_SCENE, KM_MUTE, KM_PUNCH, KM_BRAIN, KM_SOUND,
       KM_TRACK, KM_SAVE, KM_SOLO, KM_SCALE, KM_ROUTE, KM_STEPSOUND, KM_IDLE, KM_WEAVE, KM_BARK,
       KM_STEPCHORD, KM_CHORD, KM_GLITCH, KM_GDN };   /* KM_IDLE: does nothing */   /* what a held key does */

#define TOUCH_LIT_MS 900u                            /* a knob last turned stays lit this long (the last of it a fade) */
/* the input's and the screen's state */
static struct {
    uint32_t btn, keys, btn_used, btn_t[NB];
    uint32_t enc_t[NE];
    uint32_t act_t;
    char msg[2][32];                             /* (the second part up to 31: "set Weave on the ARP page") */
    uint32_t msg_until;
    uint32_t undo_tip;                               /* the footer says HOME+REC undo till then (an edit undo can take
                                                      * back: ui.c say_as; a tester never found the undo, 2026-12-04) */
    uint8_t msg_kind, msg_no;
    int8_t touched;
    uint32_t touch_until;                            /* (TOUCH_LIT_MS after the last turn) */
    uint32_t frame;
    uint8_t page;
    uint8_t any_btn;
    uint8_t card;                                    /* a help card on screen: its button + 1 */
    uint8_t ask;                                     /* a question on screen (SEL yes, HOME no) */
    char ask_q[48];
    void (*ask_yes)(void);
    void (*ask_no)(void);
    uint8_t ask_arg;
    uint8_t dirty;                                   /* the project changed since it was saved */
    uint8_t bar;                                     /* Steps: the bar shown 0..3 */
    uint8_t bar_want, bar_cut;                       /* the bar chosen, which a shorter track shows its last bar for
                                                      * (bar_cut: that bar as shown, 0xFF none): ui.c track_select */
    uint8_t dsound;                                  /* a drum track: the key shown 0..10 */
    int8_t oct;                                      /* the keys' octave -4..4 */
    uint8_t rem[SN], nrem;                           /* the remembered notes (the last keys held together) */
    uint8_t rem_fx;                                  /* PUNCH: the remembered effect + 1 */
    uint8_t chord[8], nchord;                        /* the keys held together now (notes) */
    uint16_t held;                                   /* Steps: the white keys down as steps (bit = cell) */
    uint8_t held_first;                              /* the first held step (the one edited) */
    uint8_t held_used;                               /* a held step was edited: its release toggles nothing */
    uint8_t held_multi;                              /* more than one step has been held since the first: no release
                                                      * toggles a step */
    uint8_t len_key;                                 /* a later step held with the first alone, + 1: let go with
                                                      * nothing edited, the first's length to it (0 none) */
    uint8_t trickpg;                                 /* a step held + ARP: its tricks on the knobs */
    uint8_t chordmode;                               /* a step held, SEQ tapped: the keys write its chord, and stay
                                                      * doing so even if the step is let go (chord_held is who they
                                                      * write to). SEQ tapped again turns it off */
    uint16_t chord_held;                             /* chord mode: the steps it writes to (ui.held's snapshot when
                                                      * it turned on), in chord_bar of pattern chord_pat: a scene
                                                      * change while it is on moves neither */
    uint8_t chord_bar, chord_pat;
    uint8_t chord_pool;                              /* chord mode on a random track: the keys pick the pattern's
                                                      * pool (pattern.h LANE_POOL), not a step's chord */
    uint8_t chord_down;                              /* chord mode: the chord's keys still down (0: the next key
                                                      * starts a fresh chord, replacing the held steps' notes) */
    uint16_t wv_held, wv_latched;                    /* the WEAVE track's keys: the tracks woven now (seq.wv_live) */
    uint16_t wv_last;                                /* the tracks last woven by a key: what a tapped WEAVE step takes */
    uint8_t wv_step;                                 /* WEAVE's Steps: the step held (0xFF none) */
    uint8_t lockpg;                                  /* a step held + EDIT / ENV / FX / LFO: the lock editor's page + 1 */
    uint8_t cursor;                                  /* step record: the step the keys write */
    uint8_t rec_armed;                               /* REC tapped while stopped: step record */
    uint8_t srec_down;                               /* step record: the keys of the chord being written still down */
    uint8_t rec_held, rec_latched;                   /* REC down while playing (momentary); REC + PLAY latched it */
    uint8_t kmode[NKEYS], knote[NKEYS];              /* each held key: KM_*, its note / scene / fx */
    uint32_t key_t[NKEYS];
    uint32_t play_t;
    uint32_t punch_latched;
    uint8_t last_inst;                               /* the instrument track selected last (the FX pages audition it) */
    uint16_t solo;                                   /* the black keys held on Mix: the tracks soloed at the mixer (bit t) */
    uint16_t solo_lat;                               /* the tracks a double tap soloed: they stay soloed, let go */
    uint8_t solo_tap_trk, solo_tap_mut;              /* Mix: the last tap's track, the state it changed + 1 (0: none),
                                                      * and when it was let go (a double tap) */
    uint32_t solo_tap_t;
    uint16_t preset_i, pick_preset;               /* (more than 255 presets and user slots) */
    uint8_t pick_engine, pick_ftype, pick_slot, pick_weave, pick_save;   /* (pick_save: SAVE TO's slot) */
    uint8_t pick_kit, pick_kslot;                    /* a kit track's KIT (0..3 factory, 4.. user) and SAVE KIT */
    uint8_t pick_bt;                                 /* Bluetooth audio's FORGET: the remembered device */
    uint8_t pick_euclid;                             /* Steps' EUCLID: the hits (0: four; read through euclid_hits) */
    uint8_t pick_clear, pick_paste;
    int8_t pick_shift, pick_rot;                     /* SHIFT NOTES' semitones (-24..24) and ROTATE's steps (-16 left ..
                                                      * 16 right), never 0 (0: the first's, 1) */        /* Steps' CLEAR (notes, locks, both), ROTATE (forward, back),
                                                      * PASTE (the copy, its locks only): kept from list to list */
    uint8_t name_slot;
    uint8_t playing;
    uint8_t scene_seen;
    uint8_t scene_pg;                                /* Arrange, Song: the white keys are scenes 1-16 (0) or 17-32 (1) */
    uint8_t scene_from, scene_made;                  /* a scene key's press: the scene playing before it (0xFF none),
                                                      * and whether the press made the scene (a copy) */
    uint32_t sig[7];
    uint8_t mod_pat;                                 /* the MOD page: the pattern it edits when the scene has none */
    uint8_t mod_lane;                                /* the lane picked (ALGORITHM), of the pattern's */
    uint8_t mod_from;                                /* the page the MOD track was reached from (ALGORITHM past it returns there) */
    uint16_t mod_tap;                                /* the step last tapped + 1 (KNOB 4 sets its value with no step
                                                      * held: mod_tap_step) and its lane (a pool index + 1) */
    uint8_t mod_tap_l;
    uint8_t mod_learn;                               /* LEARN armed: the next knob turned by hand is a new lane's
                                                      * target (1), the lane picked's new one (2) */
    uint8_t mpick_t, mpick_p, mpick_k;               /* its SEL list's ADD LANE: the track (T1-T8, FX I, FX II, the
                                                      * master), its page (of mod_pages), its knob */
    uint8_t glo_pg;                                  /* the GLO page last visited (GLO opens it again; 0: Mix) */
    uint8_t ctrl_all, pcat, perf_macro[4];           /* Control-All; Preset category filter; 4-slot live macro amounts */
    uint32_t sl_keys;                                /* Slices: the keys held that select (bit k) */
    uint8_t sl_k, sl_zoom, sl_start;                 /* its slice selected (from 0: one for every track, as dsound; past
                                                      * the last it is the last, sl_now), its picture x1 << sl_zoom,
                                                      * START FROM's choice (4 << sl_start) */
    uint8_t sl_new, sl_last;                         /* a key pressed, its slice to be selected once it has played (its
                                                      * number + 1), and the key whose slice is selected (+ 1; 0: not a
                                                      * key's) */
    uint8_t sl_on, sl_fixed;                         /* the page was there the last time; slice 1's "fixed" said */
    uint8_t cat_k, cat_n;                            /* the centre catch: the knob holding at the centre + 1, the
                                                      * detents it still holds for (centre_catch) */
} ui;

/* SEL: the screen as a list: the page's knobs, then its actions */
enum { LK_KNOB, LK_MORE, LK_ACTION, LK_PICK, LK_NOTE, LK_HEAD };   /* LK_NOTE: a line that says what to do; LK_HEAD:
                                                                    * a section's name (neither ever picked) */
enum { A_CLEAR_NOTES, A_CLEAR_LOCKS, A_CLEAR_BOTH, A_COPY_PAT, A_PASTE_PAT, A_ROT_FWD, A_ROT_BACK, A_DUP_BAR,
       A_ENGINE, A_PRESET, A_SCRAMBLE, A_SAVE_PRESET, A_INIT, A_FOLLOW, A_INSERT_SLOT, A_DELETE_SLOT, A_CLEAR_SONG,
       A_PLAY_SONG, A_NEW_PROJ, A_USB_AUDIO, A_CLEAR_SCENE, A_PANIC, A_EFFECT, A_REMOVE_NOTE,
       A_COUNT_IN, A_PLAYMODE, A_FTYPE, A_FX_HP, A_FX_LP, A_FX_SEND, A_WEAVE, A_THEME, A_PUMP_BY, A_PUMP_REL,
       A_PUMP_ACC, A_LEVEL, A_SCENE_AT, A_SAVE_TO, A_AUTOSAVE, A_RANDOM_SOUNDS, A_MIDI_OUT, A_LOOP_FREE, A_COPY_BAR,
       A_COPY_STEP, A_PASTE_BAR, A_PASTE_STEP, A_PASTE_LOCKS, A_DOUBLE, A_CLEAR_STEP_LOCKS, A_CC_OUT, A_SCENES_OUT,
       A_KIT, A_SAVE_KIT, A_MIDI_CC, A_USB_HOST, A_BT_MIDI, A_BT_AUDIO, A_BT_ADEV, A_BT_DEVICE, A_BT_DEV, A_BT_LOOK,
       A_BT_FORGET, A_BT_DISCONNECT, A_CLEAR, A_ROTATE, A_PASTE, A_COPY_EMPTY, A_CLEAR_BAR,
       A_COPY_SOUND, A_PASTE_SOUND, A_COPY_KEY, A_PASTE_KEY, A_COPY_SCENE, A_PASTE_SCENE, A_DUP_SLOT, A_KIT_FILTER,
       A_SHIFT, A_LARGE_TYPE, A_CC_IN, A_OTHER_CH, A_MOTION, A_EUCLID, A_GLIDE, A_MOD_VIEW, A_CPU, A_PROJ1, A_PROJ2, A_PROJ3,
       A_MOD_LANE, A_MOD_REMOVE, A_MOD_CLEAR, A_MOD_TRK, A_MOD_PG, A_MOD_KNOB, A_MOD_ADD, A_MOD_LEARN,
       A_MOD_KIND, A_MOD_TTRK, A_MOD_TPG, A_MOD_TKNOB, A_MOD_TLEARN, A_GO_FX1, A_GO_FX2, A_K1LEVEL, A_KSWTO, A_LOAD_PROJ, A_POLISH,
       A_GEN_BAKE, A_GEN_RESEED, A_GEN_ANCHOR, A_GEN_SNAP, A_GEN_OCT, A_GEN_MOTION,
       A_GDN_STYLE, A_GDN_PLANT, A_GDN_PLANT_STATIC, A_GDN_GROW_SONG, A_GDN_FREEZE, A_GDN_HIST,
       A_GDN_RESEED, A_GDN_ANCHOR, A_GDN_SNAP, A_GDN_PRATE, A_GDN_WORLD, A_GDN_ROLL, A_GDN_RESET, A_GDN_VSEED,
       A_GDN_MODE, A_GDN_SWAP, A_GDN_FILL, A_GDN_BREAK, A_GDN_UNLOCK, A_GDN_EVOLVE,
       A_FLORA_TYPE,
       A_CH_BRAIN, A_CH_LATCH, A_CH_OCT, A_CH_ASPD, A_CH_APAT, A_CH_GRAV,
       A_CH_GEN_PROG, A_CH_RETIME, A_CH_MUTATE, A_CH_RHYTHM, A_CH_CTYPE, A_CH_BARS, A_CH_SPICE, A_CH_SEED,
       A_GL_BAKE, A_GL_GATE, A_GL_STAIR,
       A_BUS_FLAVOR, A_BUS_AB, A_BUS_TONE, A_BUS_DRIVE, A_BUS_WIDTH, A_BUS_DUST,
       A_TRK_DUCK, A_TRK_TILT, A_FILL_LIVE, A_FILL_AUTO, A_CTRL_ALL, A_PERF_SNAP, A_PERF_RELOAD, A_PRESET_CAT,
       A_MACRO_0, A_MACRO_1, A_MACRO_2, A_MACRO_3,
       A_SLOT_X1, A_SLOT_X2, A_SLOT_X3, A_SLOT_X4,
       A_ME_TGT1, A_ME_SUS1, A_ME_LOOP1, A_ME_TGT2, A_ME_SUS2, A_ME_LOOP2, A_SUBWAVE,
       A_SL_ADD, A_SL_REMOVE, A_SL_START, A_SL_SAMPLE, A_MIDI_CH, A_LOOP_LEAD, A_RISE, A_TAIL, A_TEMPO, A_DEL_BAR, A_CLEAR_STEP, NACTIONS };   /* (A_SLOT_X*: a slot page's
                                                     * extras; A_ME_*, A_SUBWAVE: the mod envelopes' rows and Flora's sub wave, set as A_SLOT_X* are (pick_sets: A_SLOT_X1 up to A_SL_ADD); A_GO_FX*: Sends' way to GLO's FX I, FX II) */
static const char ACTION_NAMES[] =
    "CLEAR NOTES\0CLEAR LOCKS\0CLEAR NOTES AND LOCKS\0COPY PATTERN\0PASTE PATTERN\0ROTATE FORWARD\0"
    "ROTATE BACK\0DUPLICATE BAR\0ENGINE\0PRESET\0SCRAMBLE\0SAVE AS PRESET\0RESET SOUND\0FOLLOWS CONDUCTOR\0"
    "INSERT SLOT\0DELETE SLOT\0CLEAR SONG\0PLAY SONG\0NEW PROJECT\0USB AUDIO\0CLEAR SCENE\0"
    "ALL NOTES OFF\0EFFECT\0REMOVE\0COUNT-IN\0PLAY MODE\0FILTER TYPE\0HIGH-PASS\0LOW-PASS\0"
    "SEND TO FX II\0KEEP AS PATTERN\0THEME\0PUMP SOURCE\0RELEASE\0ACCENT\0MASTER LEVEL\0SWITCH SCENES AT\0SAVE TO\0AUTOSAVE\0"
    "RANDOMIZE SOUNDS\0MIDI OUT\0LOOP THROWS\0COPY BAR\0COPY STEP\0PASTE BAR\0PASTE STEP\0"
    "PASTE LOCKS ONLY\0DOUBLE PATTERN\0CLEAR LOCKS\0CC OUT\0PROGRAM CHANGE OUT\0KIT\0SAVE KIT\0KNOB CC\0"
    "USB PORT\0BT MIDI\0BT AUDIO\0AUDIO DEVICE\0MIDI DEVICE\0DEVICE\0LOOK AGAIN\0FORGET\0DISCONNECT\0"
    "CLEAR\0ROTATE\0PASTE\0COPY TO EMPTY\0CLEAR BAR\0COPY SOUND\0PASTE SOUND\0COPY DRUM\0PASTE DRUM\0"
    "COPY SCENE\0PASTE SCENE\0DUPLICATE SLOT\0KIT FILTER\0SHIFT NOTES\0LARGE TYPE\0CC IN\0OTHER CHANNELS\0MOTION\0"
    "EUCLID\0KNOB GLIDE\0MOD VIEW\0CPU\0PROJ 1\0PROJ 2\0PROJ 3\0LANE\0REMOVE LANE\0CLEAR LANE\0TRACK\0PAGE\0KNOB\0"
    "ADD LANE\0LEARN\0SHAPE\0TARGET TRACK\0TARGET PAGE\0TARGET KNOB\0LEARN TARGET\0FX I\0FX II\0OSC 1 LEVEL\0"
    "SWEEP TO\0LOAD PROJECT\0POLISH\0"
    "FREEZE TO PATTERN\0RE-SEED\0ANCHOR SNAPSHOT\0SNAP BACK\0OCTAVE\0TIMBRE MOTION\0"
    "STYLE\0ROLL BEAT\0COMMIT STEPS\0GROW SONG\0FREEZE ALL\0HISTORY\0"
    "RE-SEED ALL\0ANCHOR ALL\0SNAP BACK ALL\0CHORD RATE\0WORLD\0ROLL CHEST\0RESET QUEST\0QUEST SEED\0"
    "LOAD MODE\0SWAP SOUND\0FILL NOW\0BREAK / DROP\0UNLOCK ALL\0EVOLVE\0"
    "SYNTH TYPE\0"
    "CONDUCTOR LOCK\0CHORD LATCH\0CHORD OCTAVE\0RIGHT ARP SPEED\0RIGHT ARP PAT\0CHORD GRAVITY\0"
    "GENERATE PROG\0RE-TIME PROG\0MUTATE PROG\0PROG TIMING\0PROG STYLE\0PROG BARS\0PROG SPICE\0PROG SEED\0"
    "BAKE GLITCH TO BAR\0GATE PATTERN\0STAIR MODE\0"
    "BUS FLAVOR\0BUS A/B\0BUS TONE\0BUS DRIVE\0BUS WIDTH\0BUS DUST\0"
    "SC DUCK\0TILT EQ\0FILL NOW\0AUTO-FILL\0CONTROL ALL\0SNAP STATE\0RELOAD STATE\0CATEGORY\0"
    "RISER\0DROP\0MELT\0BREAKDOWN\0"
    "EXTRA 1\0EXTRA 2\0EXTRA 3\0EXTRA 4\0"
    "TARGET\0RELEASE\0LOOP\0TARGET\0RELEASE\0LOOP\0SUB WAVE\0SPLIT SLICE\0MERGE SLICE\0EVEN SLICES\0"
    "USE SAMPLE'S SLICES\0MIDI CHANNEL\0LOOP LEAD-IN\0RISER\0RISER TAIL\0TEMPO\0DELETE BAR\0CLEAR STEP";
static const char *const PCAT_N[8] = {"all", "bass", "lead", "chord", "pluck", "pad", "keys", "fx"};
static const char *const FILL_AUTO_N[4] = {"off", "4 bars", "8 bars", "16 bars"};
static int pcat_match(int cat, int role)
{
    switch (cat & 7) {
    case 1: return role == RL_BASS;
    case 2: return role == RL_LEAD || role == RL_BRASS || role == RL_STRINGS;
    case 3: return role == RL_CHORD || role == RL_STAB;
    case 4: return role == RL_PLUCK || role == RL_BELL;
    case 5: return role == RL_PAD || role == RL_VOICE;
    case 6: return role == RL_KEYS;
    case 7: return role == RL_FX || role == RL_LOOP || role == RL_DRUM;
    default: return 1;
    }
}
#define NFL_TYPE 9
static const char *const FL_TYPE_N[NFL_TYPE] = {
    "analog", "acid 303", "wtable", "fm 2-op", "chord", "modal", "sample", "slice 8", "grain"};
static uint8_t flora_type_id(const uint8_t *p)
{
    int src = p[TP_E1] % NFL_SRC;
    if (src == FL_ANALOG)
        return p[TP_FTYPE] == FT_ACID ? 1u : 0u;
    if (src == FL_WT)
        return 2u;
    if (src == FL_FM)
        return 3u;
    if (src == FL_CHORD)
        return 4u;
    if (src == FL_MODAL)
        return 5u;
    {
        int m = p[TP_E4] % NFSM;
        if (m == FSM_SLICE8 || m == FSM_SLICE16)
            return 7u;
        if (m == FSM_GRAIN)
            return 8u;
        return 6u;
    }
}
static const char *flora_type_tag(const uint8_t *p)
{
    int src = p[TP_E1] % NFL_SRC;
    if (src == FL_SAMPLE && p[TP_E4] % NFSM == FSM_SLICE16)
        return "slice 16";
    return FL_TYPE_N[flora_type_id(p)];
}
static const char *flora_short_tag(const uint8_t *p)
{
    int eg = p[TP_ENGINE] % NENGINE;
    if (eg == EG_DRUMLINE)
        return "KIT";
    if (eg == EG_MIDI)
        return "MID";
    static const char *const ST[NFL_TYPE] = {"ANA", "303", "WT", "FM", "CHD", "MOD", "SMP", "SLC", "GRN"};
    return ST[flora_type_id(p)];
}
static const char *act_name(int a) { return str_nth(ACTION_NAMES, a); }
_Static_assert(NPROJ == 3, "GLO's list: an action a slot (A_PROJ1..A_PROJ3)");
static const char *const CLEAR_WHAT[3] = {"notes", "locks", "notes and locks"};
/* a pick ALGORITHM sets at once (a setting: SEL only leaves the list), as against a choice SEL then carries out */
static int pick_sets(int a)
{
    if (a >= A_SLOT_X1 && a < A_SL_ADD)              /* (a slot's extras, the mod envelopes': out of the switch's
                                                      * table) */
        return 1;
    switch (a) {
    case A_FOLLOW: case A_USB_AUDIO: case A_COUNT_IN: case A_THEME: case A_LARGE_TYPE: case A_PLAYMODE: case A_FTYPE:
    case A_FX_HP: case A_FX_LP: case A_FX_SEND: case A_PUMP_BY: case A_PUMP_REL: case A_PUMP_ACC: case A_LEVEL: case A_POLISH:
    case A_SCENE_AT: case A_AUTOSAVE: case A_MIDI_OUT: case A_MIDI_CH: case A_LOOP_FREE: case A_CC_OUT: case A_SCENES_OUT: case A_MIDI_CC:
    case A_USB_HOST: case A_KIT_FILTER: case A_CC_IN: case A_OTHER_CH: case A_MOTION: case A_GLIDE: case A_MOD_VIEW: case A_CPU:
    case A_MOD_TRK: case A_MOD_PG: case A_MOD_KNOB: case A_MOD_KIND: case A_MOD_TTRK: case A_MOD_TPG: case A_MOD_TKNOB:
    case A_K1LEVEL: case A_KSWTO: case A_LOOP_LEAD: case A_RISE: case A_TAIL: case A_TEMPO:
    case A_GEN_OCT: case A_GEN_MOTION: case A_GDN_STYLE: case A_GDN_HIST: case A_GDN_PRATE: case A_GDN_WORLD: case A_GDN_VSEED:
    case A_GDN_MODE: case A_GDN_BREAK: case A_GDN_EVOLVE:
    case A_CH_BRAIN: case A_CH_LATCH: case A_CH_OCT: case A_CH_ASPD: case A_CH_APAT: case A_CH_GRAV:
    case A_CH_RHYTHM: case A_CH_CTYPE: case A_CH_BARS: case A_CH_SPICE: case A_CH_SEED:
    case A_GL_GATE: case A_GL_STAIR:
    case A_BUS_FLAVOR: case A_BUS_AB: case A_BUS_TONE: case A_BUS_DRIVE: case A_BUS_WIDTH: case A_BUS_DUST:
    case A_TRK_DUCK: case A_TRK_TILT: case A_FILL_LIVE: case A_FILL_AUTO: case A_CTRL_ALL: case A_PRESET_CAT:
    case A_MACRO_0: case A_MACRO_1: case A_MACRO_2: case A_MACRO_3:
        return 1;
    default:
        return 0;
    }
}
/* a MIDI track's eight rows of A_MIDI_CC: each knob's CC (ui.c list_midi_knob reads the digit back) */
static const char MIDI_CC_ROWS[] =
    "KNOB 1 CC\0KNOB 2 CC\0KNOB 3 CC\0KNOB 4 CC\0KNOB 5 CC\0KNOB 6 CC\0KNOB 7 CC\0KNOB 8 CC";
/* the weave's ways (pattern.h WV_*): what this pattern keeps of itself */
static const char *const WEAVE_NAME[NWV] = {"bars", "steps", "rhythm", "pitch"};
#define LIST_ROWS 54                  /* (HOME's, EDIT's, GLO's: their pages' knobs, their actions, the sections' names) */
#define LIST_SHOWN 10                 /* rows of LIST_RH on the screen (a section's name is LIST_HH) */
#define LIST_RH (LARGE ? 26 : 20)     /* (large type: taller rows, about seven on the screen) */
#define LIST_HH (LARGE ? 20 : 14)
static struct {
    uint8_t open, n, sel, top;
    uint8_t bt;                                      /* a Bluetooth list instead of the page's: 1 audio, 2 MIDI devices */
    struct { const char *name; char val[22]; uint8_t kind, id; } row[LIST_ROWS];
} lst SOUNDPLANT_CR;

/* A page change (another page, a list or a card up or away): the main picture and the knobs fade up from their ground
 * over TR_MS and the main picture rises TR_RISE rows into place. an_view moves the clock and makes both draw each frame
 * until it is over (and once more: the picture as it rests); the pictures ask for their share (pic_rise_req, gfx_soundplant.c) */
#define TR_MS 200u
#define TR_RISE 8
#define TR_FROM 8u                                    /* the fade's start, of 32: a page does not begin as a blank */
static struct { uint32_t t0; uint16_t key; uint8_t seen, go, on, a; int8_t rise; } pgx;
static void an_view(void)
{
    uint16_t key = (uint16_t)(ui.page | (lst.open ? 0x100u : 0u) | (ui.card ? 0x200u : 0u) | (lst.bt ? 0x400u : 0u));
    uint32_t d;
    int was = pgx.on;
    if (!pgx.seen) {
        pgx.key = key;
        pgx.seen = 1;
    }
    if (key != pgx.key) {
        pgx.key = key;
        if (!an.still)
            pgx.t0 = an.now, pgx.go = 1;
    }
    d = an.now - pgx.t0;
    pgx.go = pgx.go && d < TR_MS;
    pgx.on = pgx.go;
    if (pgx.go) {
        float p = 1.0f - (float)d / (float)TR_MS, e = 1.0f - p * p * p;
        pgx.a = (uint8_t)(TR_FROM + (uint32_t)(e * (float)(32u - TR_FROM) + 0.5f));
        pgx.rise = (int8_t)(p * p * p * (float)TR_RISE + 0.5f);
    }
    if (pgx.on || was)
        ui.sig[1] = ui.sig[2] = 0;
}
static void pfx_main(void)
{
    if (pgx.on)
        pic_rise_req = pgx.rise, pic_fade_req = pgx.a;
}
static void pfx_knobs(void)
{
    if (pgx.on)
        pic_fade_req = pgx.a;
}

/* the undo: one stage, whatever was changed last (HOME + REC swaps it back, HOME + PLAY swaps again: redo): a
 * pattern with its locks, a track's sound (or T2-T8 at once), the master, the arrangement (song, scenes, weave), or a
 * track's slice points */
enum { U_PAT, U_SOUND, U_MASTER, U_ARR, U_CUTS };
#define UNDO_LANES 13                     /* (a pattern's 12 locks and its random pool) */
static struct {
    uint8_t valid, redo, kind, trk, n, pt, nl, rsv;
    uint32_t t;
    union {
        struct { tpat_t pat; step_t st[PAGE_STEPS]; lane_t lane[UNDO_LANES]; } p;   /* (pat's settings; its steps
                                                      * in st: pat.pg[0] 1 if it had them, pg[1..] unused) */
        trk_t s[NTRK - 1];
        struct { trk_t s; cuts_t cut; } sc;          /* U_CUTS: cut, a track's points (v[0] 0: none). PASTE SOUND's
                                                      * U_SOUND (nl 1): its sound and them */
        uint8_t master[NMS];
        struct { song_t song; scene_t scene[NSCENE]; wvpat_t weave[NPATT]; } a;
    } u;
} undo SOUNDPLANT_CR;
enum { CK_PAT, CK_BAR, CK_STEP };
static const char *const RISE_NAME[NRISE] = {"off", "1 bar", "2 bars", "4 bars"};   /* a song slot's riser (seq.c) */
static const char *const TAIL_NAME[NTAIL] = {"cut", "1 beat", "1 bar", "2 bars"};
static uint8_t loop_lead = 4;                    /* LOOP LEAD-IN: the bars before the change a loop of it plays
                                                 * (SEQ + PLAY on Song; 2, 4 or 8; not saved) */
static uint8_t clip_ok, clip_trk, clip_pat, clip_kind, clip_from;   /* COPY PATTERN / BAR / STEP: which (CK_*: the
                                                 * bar's or the step's first step), read at PASTE (no copy kept: the
                                                 * pool is short) */
static uint8_t snd_clip, key_clip, key_clip_k, scene_clip;   /* COPY SOUND (the track + 1), COPY DRUM (the kit track + 1,
                                                 * its key), COPY SCENE (the scene + 1): read at PASTE, as above */

/* ---------------------------------------------------------- helpers --- */
static int smp_index(const uint8_t *p)               /* its sample (TP_E2), past the last: the last, as the engine plays */
{
    return p[TP_E2] < smp_slots() ? p[TP_E2] : smp_slots() - 1;
}
static char *num_s(uint32_t v, char *b)
{
    char t[12];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}
static char *num_i(int32_t v, char *b)
{
    if (v < 0) {
        *b++ = '-';
        v = -v;
    }
    return num_s((uint32_t)v, b);
}
static char *s_cat(char *b, const char *s)
{
    while (*s)
        *b++ = *s++;
    *b = 0;
    return b;
}
static uint32_t hash_u(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint32_t hash_mem(uint32_t h, const void *p, size_t n)   /* n bytes as little-endian words, n a multiple of 4: read by copy,
                                                                   * for byte structs are not uint32_t objects (gcc hashed stale bytes) */
{
    const uint8_t *b = (const uint8_t *)p;
    for (size_t i = 0; i + 4u <= n; i += 4u) {
        uint32_t w;
        memcpy(&w, b + i, sizeof w);
        h = hash_u(h, w);
    }
    return h;
}
static uint32_t hash_s(uint32_t h, const char *s)
{
    while (s && *s)
        h = hash_u(h, (uint8_t)*s++);
    return h;
}
static uint32_t s_len(const char *s)
{
    uint32_t n = 0;
    while (s[n])
        n++;
    return n;
}
static int s_eq(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}
static char *upcase(char *s)
{
    for (char *c = s; *c; c++)
        if (*c >= 'a' && *c <= 'z')
            *c = (char)(*c - 32);
    return s;
}
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "bt.c"                                      /* Bluetooth audio and MIDI devices: their state, their words */
static char *note_name(int n, char *b)               /* "C4" (60), "Eb3" */
{
    char *e = s_cat(b, NOTE_NAME[(n % 12 + 12) % 12]);
    return num_i(n / 12 - 1, e);
}
static const int8_t SIN32[32] = {0, 20, 38, 56, 71, 83, 92, 98, 100, 98, 92, 83, 71, 56, 38, 20,
                                 0, -20, -38, -56, -71, -83, -92, -98, -100, -98, -92, -83, -71, -56, -38, -20};
static int32_t sin100(uint32_t k) { return SIN32[k & 31u]; }
static int32_t cos100(uint32_t k) { return SIN32[(k + 8u) & 31u]; }

/* a rounded box; the corners anti-aliased (each corner pixel by its distance from the corner's centre) */
static void cv_round(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
#ifdef GFX_AUDIT
    gfx_audit_box(x, y, w, h);
#endif
    if (r > h / 2)
        r = h / 2;
    if (r > w / 2)
        r = w / 2;
    if (r < 1) {
        cv_rect(x, y, w, h, c);
        return;
    }
    cv_rect(x, y + r, w, h - 2 * r, c);
    cv_rect(x + r, y, w - 2 * r, r, c);
    cv_rect(x + r, y + h - r, w - 2 * r, r, c);
    if (!(y + r + cv_oy > cv_y0 && y + cv_oy < cv_y1) && !(y + h + cv_oy > cv_y0 && y + h - r + cv_oy < cv_y1))
        return;                                      /* (the canvas shows neither pair of corners) */
    for (int32_t j = 0; j < r; j++)
        for (int32_t i = 0; i < r; i++) {
            float dx = (float)r - ((float)i + 0.5f), dy = (float)r - ((float)j + 0.5f), d2 = dx * dx + dy * dy;
            float cov = (float)r + 0.5f - (d2 > 1.0f ? f_sqrt1(d2) : 1.0f);
            uint32_t a = cov >= 1.0f ? 256u : cov <= 0.0f ? 0u : (uint32_t)(cov * 256.0f);
            cv_blend(x + i, y + j, c, a);                     /* the four corners, mirrored */
            cv_blend(x + w - 1 - i, y + j, c, a);
            cv_blend(x + i, y + h - 1 - j, c, a);
            cv_blend(x + w - 1 - i, y + h - 1 - j, c, a);
        }
}
static void cv_frame(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c, uint16_t in)
{
    cv_round(x, y, w, h, r, c);
    cv_round(x + 1, y + 1, w - 2, h - 2, r > 0 ? r - 1 : 0, in);
}
static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}
static void text_r(int32_t xr, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(xr - text_w(f, s), y, f, s, c);
}
static int32_t cap_y(int32_t top, int32_t h, const felucca_font_t *f)
{
    int32_t c2 = f == &FONT_L ? 28 : f == &FONT_M ? 21 : f->p || f == &LFONT_XS || f == &LFONT_B ? 14 : 2 * f->base - 15;   /* (large type's) */
    return (2 * top + h - 1 - c2) >> 1;
}
/* a rect, a rounded box and a text at a y in 1/16 px: the whole-pixel draws where it is a whole pixel (what is drawn at
 * rest is what always was), the anti-aliased ones between */
static void rect_y(int32_t x, int32_t y16, int32_t w, int32_t h, uint16_t c)
{
    if (y16 & 15)
        cv_rectf(x * 16, y16, w * 16, h * 16, c);
    else
        cv_rect(x, y16 >> 4, w, h, c);
}
static void round_y(int32_t x, int32_t y16, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    if (y16 & 15)
        cv_pillf(x * 16, y16, w * 16, h * 16, r * 16, c);
    else
        cv_round(x, y16 >> 4, w, h, r, c);
}
static int32_t text_y(int32_t x, int32_t y16, const felucca_font_t *f, const char *s, uint16_t c)   /* -> its end x */
{
    return y16 & 15 ? soundplant_text_f(x * 16, y16, f, s, c) >> 4 : cv_text(x, y16 >> 4, f, s, c);
}
static int32_t text_fit_y(int32_t x, int32_t y16, const felucca_font_t *f, const char *s, int32_t w, uint16_t c)
{
    char b[48];
    uint32_t n;
    for (n = 0; n < sizeof b - 1u && s[n]; n++)
        b[n] = s[n];
    b[n] = 0;
    soundplant_track |= (lt_on || !f->p) && text_w(f, b) > w;   /* (large type, or a face whose letters are missing: too wide, the letters 1 px closer first) */
    while (n && text_w(f, b) > w)
        b[--n] = 0;
#ifdef GFX_AUDIT
    if (s[n])                                        /* (the layout audit: a text cut to fit is cut off on the screen) */
        ga_report("CUT TO FIT", s, b, x, y16 >> 4);
#endif
    x = text_y(x, y16, f, b, c);
    soundplant_track = 0;
    return x;
}
static int32_t text_fit(int32_t x, int32_t y, const felucca_font_t *f, const char *s, int32_t w, uint16_t c)
{
    return text_fit_y(x, y * 16, f, s, w, c);
}
static uint32_t s_find_sp(const char *s)            /* the first space's place (the end: none) */
{
    uint32_t i = 0;
    while (s[i] && s[i] != ' ')
        i++;
    return i;
}
static uint32_t s_find_c(const char *s, char c)     /* the first c's place past the first letter (0: none) */
{
    for (uint32_t i = 1; s[0] && s[i]; i++)
        if (s[i] == c)
            return i;
    return 0;
}
static int upper_only(const char *s)
{
    while (*s)
        if ((uint8_t)*s++ > 95u)
            return 0;
    return 1;
}
static int32_t pill_o(int32_t x, int32_t y, int32_t w, const char *s, uint16_t c, uint16_t fg)
{
    if (!w)
        w = text_w(&FONT_S, s) + 16;
    cv_round(x, y, w, 20, 6, c);
    cv_round(x + 1, y + 1, w - 2, 18, 5, K_BG);
    text_c(x + w / 2, cap_y(y, 20, &FONT_S), &FONT_S, s, fg);
    return x + w;
}
static int32_t wrap_do(int32_t x, int32_t y, int32_t w, const felucca_font_t *f, const char *s, uint16_t c, int draw)
{
    char line[48];
    while (*s) {
        uint32_t n = 0, cut = 0;
        while (s[n] && n < sizeof line - 1u) {
            line[n] = s[n];
            line[n + 1] = 0;
            if (text_w(f, line) > w)
                break;
            n++;
            if (!s[n] || s[n] == ' ')
                cut = n;
        }
        if (!cut)
            cut = n ? n : 1;
        line[cut] = 0;
        if (draw)
            cv_text(x, y, f, line, c);
        y += f->h > 17 ? f->h + 1 : 17;           /* (a line's pitch: 17, a larger face its height) */
        s += cut;
        while (*s == ' ')
            s++;
    }
    return y;
}
static int32_t wrap(int32_t x, int32_t y, int32_t w, const felucca_font_t *f, const char *s, uint16_t c)
{
    return wrap_do(x, y, w, f, s, c, 1);
}
#define SEP_W 13
static int32_t segs_w(const felucca_font_t *f, const char *s)
{
    char b[48];
    int32_t w = 0;
    uint32_t n = 0;
    for (;; s++) {
        if (*s == '|' || *s == '>' || !*s) {
            b[n] = 0;
            w += text_w(f, b);
            n = 0;
            if (!*s)
                return w;
            w += SEP_W;
        } else if (n < sizeof b - 1u)
            b[n++] = *s;
    }
}
static int32_t segs(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    char b[48];
    uint32_t n = 0;
    for (;; s++) {
        if (*s == '|' || *s == '>' || !*s) {
            b[n] = 0;
            x = cv_text(x, y, f, b, c);
            n = 0;
            if (!*s)
                return x;
            if (*s == '>')
                for (int j = 0; j < 7; j++)
                    cv_rect(x + 4 + (j < 4 ? j : 6 - j), y + 6 + j, 2, 1, K_FAINT);
            else
                cv_round(x + 5, y + 8, 3, 3, 1, c);
            x += SEP_W;
        } else if (n < sizeof b - 1u)
            b[n++] = *s;
    }
}

/* --------------------------------------------------------- the model --- */
/* the bands, top to bottom: the header, the main band (a page's picture), the tag, the knobs, the hints (the
 * encoders' line, the footer). Large type (Setup > SEL > LARGE TYPE, gfx_soundplant.c soundplant_type) gives the header, the
 * tag and the knobs more room and the picture less; the hints stay where and as they are */
typedef struct { int16_t hdr_h, main_y, main_h, tag_y, tag_h, knb_y, knb_h, enc_y, foot_y; } bands_t;
static const bands_t BANDS[3] = {{24, 24, 120, 144, 14, 158, 50, 208, 224},
                                 {30, 30, 82, 112, 24, 136, 72, 208, 224},
                                 {30, 30, 98, 128, 24, 152, 72, 224, 224}};   /* (large, Steps: one hint row) */
static const bands_t *band = &BANDS[0];
static uint8_t large_on;                             /* the band is not BANDS[0] (a byte: 400 B smaller than comparing) */
#define HDR_H (band->hdr_h)
#define MAIN_Y (band->main_y)
#define MAIN_H (band->main_h)
#define TAG_Y (band->tag_y)
#define TAG_H (band->tag_h)                          /* the small font's descenders fit */
#define KNB_Y (band->knb_y)
#define KNB_H (band->knb_h)
#define ENC_Y (band->enc_y)
#define FOOT_Y (band->foot_y)
#define LARGE large_on                               /* large type on (gfx_soundplant.c lt_on) */
#define PIC_H (MAIN_H - 32)                          /* an engine's picture under its name (88 today) */
#define LY(a, b) (LARGE ? (b) : (a))                 /* a coordinate today, in large type */
#define MY(y) (LARGE ? (y) * 82 / 120 : (y))       /* a y in the main band, scaled to large type's shorter band */
#define F_CAP (&LFONT_XS)                            /* a page's explanation ("tracks that follow"): small in large type
                                                      * too, as the hints */
enum { AL_INFO, AL_DONE, AL_UNDO, AL_REDO, AL_ASK, AL_NO };

static int sel_trk(void) { return proj.trk_sel < NALLTRK ? proj.trk_sel : 0; }
static int mod_sel(void) { return proj.trk_sel == AUX_MOD; }   /* the MOD track picked (sel_trk: T1's, unused there) */
static int is_aux(int t) { return t >= NTRK; }
static int is_seqt(int t) { return t < NSEQT; }
static int steps_page(int p) { return p == P_STEPS || p == P_BAR; }   /* SEQ's pages: both write steps */
static int is_drum(int t) { return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_DRUMLINE; }
static int is_midi(int t) { return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_MIDI; }
static int is_flora(int t) { return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_FLORA; }
/* the Slices page (P_SLICES, EDIT's second on a Flora sample track in custom slices), there while its mode is custom
 * (never a lock's or an LFO's: not a lock editor's page either). Its sample (0: none, or too short for two slices: no edits), the points in
 * effect at custom, how many slices and the one selected (from 0) */
static int slices_on(int t)
{
    return t < NTRK && eg_is_slice(proj.trk[t].par) && proj.trk[t].par[TP_E4] == SL_CUSTOM && !ui.lockpg;
}
static int sl_page(void) { return ui.page == P_SLICES && slices_on(sel_trk()); }
static const smp_t *cuts_smp(int trk)
{
    const smp_t *sm = trk >= 0 && trk < NTRK && eg_is_slice(proj.trk[trk].par) ? smp_get(smp_index(proj.trk[trk].par)) : 0;
    return sm && sm->n >= 2u * SMP_CUT_MIN ? sm : 0;
}
#define SL_ZOOM 4                                    /* x1 << 4 at most */
typedef struct { const smp_t *s; smp_pts_t pt; int n, k, from; } sl_t;
static int sl_now(sl_t *v)                           /* 0: no such sample */
{
    v->s = cuts_smp(sel_trk());
    if (!v->s)
        return 0;
    v->pt = engine_cuts_pts(sel_trk(), v->s, &v->from);
    v->n = sl_slices(v->pt, SL_CUSTOM);
    v->k = ui.sl_k < v->n ? ui.sl_k : v->n - 1;
    return 1;
}
/* a page's name: a drum track's Play page is its Key page, its Filter env page the kit's envelope */
static const char *page_name_of(int p, int trk)
{
    if (is_drum(trk) && p == P_PLAY)
        return "Sound";
    if (is_drum(trk) && p == P_ENV2)
        return "Kit env";
    if (is_drum(trk) && p == P_PLAY2)
        return "Sends";
    if (trk == AUX_WEAVE && p == P_ENGINE)
        return "Weave";
    if (trk == AUX_BRAIN && p == P_SUB)
        return "Follow";
    if (trk < NTRK && !is_drum(trk) && !is_aux(trk) && p == P_PLAYERS3 && proj.trk[trk].par[TP_PLAYER] % NPL == PL_RAND)
        return "Players 3";
    if (is_flora(trk)) {
        if (p == P_ENGINE) return "Engine";
        if (p == P_OSC2) return "Osc 2";
        if (p == P_KMOD) return "Mod";
        if (p == P_SUB) return "Mix";
    }
    if ((is_drum(trk) || is_midi(trk)) && p == P_SUB)
        return "Engine 2";
    return str_nth(PAGE_NAMES, p % NPAGES);
}
/* the filter type the Filter pages' PRESET and their list turn: a drum track's key's own (its Envelope and
 * Filter pages), the kit bus's (Kit env, Kit filter), else the voice filter's */
static int ftype_param(int trk, int page)
{
    if (is_drum(trk) && (page == P_ENV || page == P_FILTER))
        return TP_DRUM(ui.dsound % DL_NSOUND, DP_FTYPE);
    return TP_FTYPE;
}
static int is_fx(int t) { return t == AUX_FX1 || t == AUX_FX2; }
static int cur_scene(void) { return seq.scene < NSCENE ? seq.scene : 0; }
static int cur_pat(int t) { return is_seqt(t) ? seq.ppat[t] % NPATT : 0; }
static tpat_t *tpat(int t) { return &pats.pat[is_seqt(t) ? t : 0][cur_pat(t)]; }
static int playing(void) { return seq.playing; }
#define NCIN 4                                       /* the count-in's choices (proj.rsv[0]): off, 1 bar, 2 bars, on note */
#define CIN_NOTE 3
static int recording(void) { return seq.rec || seq.rec_wait || ui.rec_armed; }
static int page_btn_held(int b);
/* a kit's EDIT pages: the white keys put the key shown (black keys pick it) on the bar's steps, as Steps does; while
 * recording, or with EDIT held, they play the kit as before */
static int kit_edit_steps(void)
{
    int t = sel_trk();
    return is_drum(t) && PAGE_BTN[page_group(ui.page)].btn == B_EDIT && !recording() && !page_btn_held(B_EDIT);
}
static int step_shown(int i) { return ui.bar * 16 + i; }
static step_t *chord_step(int t, int i)              /* chord mode's held cell i: in the bar and pattern it began in */
{
    return pat_stw(&pats, &pats.pat[is_seqt(t) ? t : 0][ui.chord_pat % NPATT], (ui.chord_bar * 16 + i) % NSTEP);
}
static int home_held(void) { return ui.btn >> B_HOME & 1u; }
/* REC's MODE: 0 auto (no bit: a project saved before it was there opens in it), 1 overdub (proj.rsv[3] REC_OVERDUB),
 * 2 replace (rsv[2] bit 0), 3 extend (rsv[3] REC_EXTEND): seq.rec_auto, rec_replace, rec_extend */
static int rec_mode(void)
{
    return proj.rsv[2] & 1u ? 2 : proj.rsv[3] & REC_EXTEND ? 3 : proj.rsv[3] & REC_OVERDUB ? 1 : 0;
}
static void rec_mode_set(int m)
{
    proj.rsv[2] = (uint8_t)((proj.rsv[2] & ~1u) | (m == 2));   /* (bit 1: SCENES_AT_END) */
    proj.rsv[3] = (uint8_t)((proj.rsv[3] & ~(REC_EXTEND | REC_OVERDUB)) | (m == 3 ? REC_EXTEND : m == 1 ? REC_OVERDUB : 0));
    seq.rec_auto = (uint8_t)(m == 0);
    seq.rec_replace = (uint8_t)(m == 2);
    seq.rec_extend = (uint8_t)(m == 3);
}
/* REC held: its knobs are the record settings while stopped and on Steps and Bar; on a sound page while playing,
 * the page's own, recorded as they turn (a punch-in of motion, as the keys punch in notes) */
static int rec_settings(void)
{
    return (ui.btn >> B_REC & 1u) && !home_held() && (!playing() || steps_page(ui.page));
}
static int kit_slot(int t)                           /* a kit track's place among the kits (scene_t kmute), -1 none */
{
    int k = 0;
    if (!is_drum(t))
        return -1;
    for (int i = 0; i < t; i++)
        k += is_drum(i);
    return k < NKITM ? k : -1;
}
static int pl_type(int t) { return is_aux(t) || is_drum(t) ? PL_OFF : proj.trk[t].par[TP_PLAYER] % NPL; }   /* (a kit has no player) */
static int inst_trk(void) { return is_aux(sel_trk()) ? ui.last_inst % NTRK : sel_trk(); }   /* the keys' instrument */
static int fx_page(int p) { return p == P_FX1 || p == P_FX2; }
/* the track a page's knobs edit: the FX pages their effect track, Character and Sends the instrument */
static int page_trk(int p)
{
    return p == P_FX1 ? AUX_FX1 : p == P_FX2 ? AUX_FX2 : p == P_SENDS || p == P_CHARACTER || p == P_INSERT ? inst_trk()
                                                                                                  : sel_trk();
}
/* the slot pages (one layout, one code: Insert 1 and 2, FX I and II, Master FX): a page's slot (0, 1) and track, Insert
 * 1 slot 1 and Insert 2 slot 2 of the instrument, FX I / II their effect track's slot 1, Master FX the master's (trk
 * -1); slot_vals its values (Master FX's into mp, mst_par) */
static int slot_page(int p, int *trk)
{
    *trk = p == P_FX1 ? AUX_FX1 : p == P_FX2 ? AUX_FX2 : p == P_MASTER2 ? -1 : inst_trk();
    return p == P_INSERT;
}
static int slot_pg(int p) { return p == P_CHARACTER || p == P_INSERT || fx_page(p) || p == P_MASTER2 ? p : -1; }
static int fx_pg(int t) { return t == AUX_FX1 ? P_FX1 : P_FX2; }   /* an effect track's own page */
static int list_slot_pg(void) { return slot_pg(ui.page) >= 0 ? ui.page : fx_pg(sel_trk()); }   /* (an FX track's EDIT) */
static void mst_par(uint8_t *par);
static const uint8_t *slot_vals(int pg, uint8_t *mp, int *trk, int *q)
{
    *q = slot_page(pg, trk);
    if (*trk >= 0)
        return proj.trk[*trk].par;
    mst_par(mp);
    return mp;
}
static const uint8_t *mod_shown(int trk, const uint8_t *par, uint8_t *buf, int n);
static int kit_x_page(int t)                         /* a kit whose key shown has eight knobs: its
                                                      * knobs 5..8 on Engine 2 (TP_DRUMX) */
{
    return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_DRUMLINE &&
           dm_knobs(proj.trk[t].par[TP_DRUM(ui.dsound % DL_NSOUND, DP_MODEL)] % NDM) > 4;
}
static int x_page(int t)                             /* the engine has a second page of knobs (TP_X1..X4) */
{
    return is_midi(t) || kit_x_page(t);
}
static int group_n(int g)
{
    int trk = sel_trk(), b = PAGE_BTN[g].btn;
    if (b == B_HOME)
        return 3;                                    /* Arrange, Song, Garden */
    if (b == B_SEQ && trk == AUX_WEAVE)
        return 1;                                    /* (WEAVE's steps: no Bar page) */
    if (b == B_EDIT)
        return trk == AUX_PUNCH || trk == AUX_WEAVE ? 1 : trk == AUX_BRAIN ? 3 : is_aux(trk) ? 2
             : is_flora(trk) ? 6 + slices_on(trk) : x_page(trk) ? 4 : 3;
    if (b == B_ARP)
        return is_aux(trk) ? 1
             : is_drum(trk) || pl_type(trk) == PL_OFF ? 6
             : pl_type(trk) == PL_ARP || pl_type(trk) == PL_RAND ? 8 : 7;
    if (b == B_ENV)
        return is_drum(trk) ? 4 : is_midi(trk) ? 1 : 5;   /* a kit: the key's envelope, filter; the kit's envelope, filter
                                                          * (a MIDI track: none, page_button stays); a synth: its envelope,
                                                          * filter, filter envelope, the two mod envelopes */
    if (b == B_LFO && is_midi(trk))
        return 1;
    if (b == B_FX)
        return is_midi(trk) ? 1 : 4;
    if (b == B_GLO)
        return DEBUG_BUILD ? 10 : 9;
    return PAGE_BTN[g].n;
}
/* a button's i-th page now (ARP's depend on the player: the arp has Hold before Weave; the conductor and the
 * throws only Weave), and a page's place among them (-1: not one of them now) */
/* a track's weave (its settings' rsv[0..2]): the track woven in + 1 (0: none), its pattern, the rule */
static int wv_from(int t) { return t < NSEQT && proj.trk[t].rsv[0] <= NSEQT ? proj.trk[t].rsv[0] : 0; }
static int wv_pat(int t) { return proj.trk[t].rsv[1] % NPATT; }
static int wv_rule(int t) { return proj.trk[t].rsv[2] % NWV; }
static int wv_cued(int t) { return proj.trk[t].rsv[3] & 1u; }   /* PLAYS: 0 always, 1 only on the WEAVE track */
/* a track's group, drums or melodic: the throws it takes, its fills, the master filter it goes through. A kit's always
 * drums; a synth track's Play 2 GROUP (proj.trk[t].rsv[3] bits 1-2: 0 its engine's, a slice track drums and the rest
 * melodic; 1 drums; 2 melodic: a project saved before has 0, the throws as they were) */
#define GRP_SHIFT 1
static int trk_drums(int t)
{
    unsigned g = proj.trk[t].rsv[3] >> GRP_SHIFT & 3u;
    return t < NTRK && (proj.trk[t].par[TP_ENGINE] == EG_DRUMLINE || g == 1u ||
                        (g != 2u && eg_is_slice(proj.trk[t].par)));
}
static int grp_knob(int t) { return t < NTRK && !is_drum(t) && !is_midi(t); }   /* (Play 2's KNOB 1) */
/* the arp's KEYS (its Hold page's KNOB 2; proj.trk[t].rsv[3] bit 3): notes, or chords: each key gives the arp the
 * strum's chord on that key (seq.h player_t arp_chords; #50) */
#define ARP_CHORDS 8u
static int arp_chords(int t) { return (proj.trk[t].rsv[3] & ARP_CHORDS) != 0; }
static int wv_kind(int t) { return t == AUX_PUNCH ? WK_FX : is_drum(t) ? WK_KIT : WK_MEL; }
/* "T2 P5": track t's pattern p (0-based); its end */
static __attribute__((noinline)) char *trk_pat(char *o, int t, int p)
{
    return num_s((uint32_t)p + 1u, s_cat(s_cat(o, TRACK_NAME[t]), " P"));
}
static int grp_page(int g, int i)
{
    if (PAGE_BTN[g].btn == B_HOME && i == 2)
        return P_GARDEN;
    if ((PAGE_BTN[g].btn == B_ENV || PAGE_BTN[g].btn == B_LFO) && is_midi(sel_trk()))
        return P_ENGINE;                             /* (a MIDI track has no sound to shape: its knobs instead) */
    if (PAGE_BTN[g].btn == B_ENV && !is_drum(sel_trk())) {   /* a synth: its envelope, its filter, the filter's envelope,
                                                      * the two mod envelopes */
        static const uint8_t ENP[5] = {P_ENV, P_FILTER, P_ENV2, P_MENV1, P_MENV2};
        return ENP[i >= 0 && i < 5 ? i : 0];
    }
    if (PAGE_BTN[g].btn == B_EDIT && sel_trk() == AUX_BRAIN)   /* Engine, Play (routing), Sub (Follow) */
        return i == 2 ? P_SUB : P_ENGINE + i;
    if (PAGE_BTN[g].btn == B_EDIT && is_flora(sel_trk())) {
        static const uint8_t FLP[7] = {P_ENGINE, P_SLICES, P_OSC2, P_KMOD, P_SUB, P_PLAY, P_PLAY2};
        const int n = group_n(g), at = i >= 0 && i < n ? i : 0;
        return FLP[at + (n < 7 && at > 0)];          /* (Slices: only in custom slices) */
    }
    if (PAGE_BTN[g].btn == B_EDIT && x_page(sel_trk())) {
        static const uint8_t SMPP[4] = {P_ENGINE, P_SUB, P_PLAY, P_PLAY2};
        return SMPP[i & 3];
    }
    if (PAGE_BTN[g].btn == B_FX) {                   /* the track's own (a MIDI track: no sound for the inserts or
                                                      * the sends) */
        static const uint8_t FXP[4] = {P_CHARACTER, P_INSERT, P_SENDS, P_THROWS};
        return is_midi(sel_trk()) ? P_THROWS : FXP[i & 3];
    }
    if (PAGE_BTN[g].btn == B_GLO) {                  /* Mix, the two effects, the master's, the LFO, Setup, Debug */
        static const uint8_t GLP[10] = {P_MIX, P_FX1, P_FX2, P_MASTER, P_MASTER2, P_MFILT, P_MASTER3, P_GLFO, P_SETUP,
                                        P_STATUS};
        return GLP[i >= 0 && i < 10 ? i : 0];
    }
    if (PAGE_BTN[g].btn == B_ARP) {
        static const uint8_t ARPP[8] = {P_PLAYERS, P_PLAYERS2, P_PLAYERS3, P_WEAVE, P_GEN, P_GEN2, P_CHORD, P_CHORD2};
        static const uint8_t OTHER[7] = {P_PLAYERS, P_PLAYERS2, P_WEAVE, P_GEN, P_GEN2, P_CHORD, P_CHORD2};
        static const uint8_t MINP[6] = {P_PLAYERS, P_WEAVE, P_GEN, P_GEN2, P_CHORD, P_CHORD2};
        int trk = sel_trk();
        if (is_aux(trk))
            return P_WEAVE;
        if (is_drum(trk) || pl_type(trk) == PL_OFF)
            return MINP[(i % 6 + 6) % 6];
        return pl_type(trk) == PL_ARP || pl_type(trk) == PL_RAND ? ARPP[(i % 8 + 8) % 8] : OTHER[(i % 7 + 7) % 7];
    }
    return PAGE_BTN[g].first + i;
}
static int grp_index(int p)
{
    int g = page_group(p), n = group_n(g);
    for (int i = 0; i < n; i++)
        if (grp_page(g, i) == p)
            return i;
    return -1;
}
/* the TP_* a page's knob k edits, -1 none */
static int tp_page_param(int p, int k, int trk)
{
    static const int8_t M[][4] = {                    /* (a row a page, from P_ENGINE to P_MIX) */
        {TP_E1, TP_E2, TP_E3, TP_E4}, {TP_VMODE, TP_PORTA, TP_BEND, TP_OCT}, {-1, -1, -1, TP_VOLUME},
        {TP_X1, TP_X2, TP_X3, TP_X4}, {-1, -1, -1, -1}, {-1, -1, -1, -1},   /* (Osc 2, Mod: knit's, below) */
        {-1, -1, -1, -1},                          /* (Slices: the track's points, sl_knobs) */
        {TP_A, TP_D, TP_S, TP_R},
        {TP_CUT, TP_RES, TP_FENV, TP_KTRK}, {TP_FA, TP_FD, TP_FS, TP_FR}, {TP_CUT, TP_RES, TP_FENV, TP_KTRK},
        {-1, -1, -1, -1}, {-1, -1, -1, -1},        /* (Mod env 1, 2: past the int8 table, below) */
        {-1, -1, -1, -1}, {-1, -1, -1, -1},        /* (Insert 1, 2: their slots', below) */
        {TP_SEND1, TP_SEND2, TP_PAN, TP_LEVEL},
        {TP_E1, TP_E2, TP_E3, TP_E4}, {TP_E1, TP_E2, TP_E3, TP_E4}, {-1, -1, -1, -1},
        {TP_LTYPE, TP_LSPEED, TP_LAMT, TP_LDEST},
        {TP_LX, TP_LX2, -1, -1}, {TP_PLAYER, TP_P1, TP_P2, TP_P3}, {TP_AP1, TP_AP2, TP_AP3, TP_AP4},
        {TP_P4, -1, -1, -1}, {-1, -1, -1, -1}, {TP_SEND1, TP_SEND2, TP_PAN, TP_LEVEL}};
    if (p < P_ENGINE || p > P_MIX || p == P_THROWS || p == P_WEAVE || k < 0 || k > 3)
        return -1;
    if (fx_page(p) || ((p == P_CHARACTER || p == P_INSERT) && !is_aux(trk)))   /* a slot's three knobs and its mix (the
                                                      * effect tracks' own whatever trk is) */
        return TP_SLOT[p == P_INSERT][k == 3 ? SL_MIX : SL_K1 + k];
    if (p == P_MENV1 || p == P_MENV2) {              /* attack, decay, release, amount (TARGET, SUSTAIN, LOOP: the
                                                      * SEL list's, list_menv): sustain 0 by default, so an ADR */
        static const uint8_t MK[4] = {ME_A, ME_D, ME_R, ME_AMT};
        return is_aux(trk) || is_drum(trk) || is_midi(trk) ? -1 : TP_ME(p - P_MENV1, MK[k]);
    }
    if (p == P_SENDS)                                /* (a kit's: the key's own, below) */
        return is_aux(trk) ? -1 : is_drum(trk) && k < 2 ? TP_DRUM(ui.dsound % DL_NSOUND, DP_SEND1 + k)
                                                        : M[p - P_ENGINE][k];
    if (p == P_CHARACTER || p == P_INSERT)
        return -1;
    if (is_aux(trk)) {
        if (p == P_MIX)                              /* (the conductor and the throws: no sound, no fader) */
            return k == 3 && is_fx(trk) ? TP_CMIX : -1;
        if (trk == AUX_BRAIN && (p == P_ENGINE || p == P_SUB))   /* key, scale, link, snap; the Follow page: its track */
            return p == P_SUB ? (k ? -1 : TP_E1) : k < 3 ? TP_E2 + k : TP_BSNAP;
        if (p == P_ENGINE)
            return is_fx(trk) ? tp_page_param(P_FX1, k, trk) : (trk == AUX_PUNCH || trk == AUX_WEAVE) && k ? -1 : TP_E1 + k;
        if (p == P_PLAY && is_fx(trk)) {             /* an FX track's page 2: high-pass, low-pass, the feed into FX II */
            static const int8_t F2[4] = {TP_FENV, TP_CUT, TP_SEND2, -1};
            return k == 2 && trk != AUX_FX1 ? -1 : F2[k];
        }
        return -1;
    }
    if (is_drum(trk)) {
        int key = ui.dsound % DL_NSOUND;
        if (p == P_ENGINE)
            return TP_DRUM(key, DP_K1 + k);
        if (p == P_SUB)                              /* the key's knobs 5..8 (a model's with eight) */
            return kit_x_page(trk) ? TP_DRUMX(key, k) : -1;
        if (p == P_PLAY) {
            static const uint8_t K2[4] = {DP_MODEL, DP_RANDOM, DP_PAN, DP_VOLUME};
            return TP_DRUM(key, K2[k]);
        }
        if (p == P_ENV) {                            /* the key's own envelope */
            static const uint8_t KE[4] = {DP_ATTACK, DP_HOLD, DP_DECAY, DP_LAG};
            return TP_DRUM(key, KE[k]);
        }
        if (p == P_FILTER) {                         /* and its filter (the type: PRESET) */
            static const uint8_t KF[4] = {DP_CUT, DP_RES, DP_FENV, DP_DRIVE};
            return TP_DRUM(key, KF[k]);
        }
        if (p == P_MIX)                              /* (a kit has no track sends: FX, Sends has its keys') */
            return k < 2 ? -1 : M[p - P_ENGINE][k];
        if (p == P_ENV2)                             /* the kit's envelope: lag, attack, random, length */
            return M[P_ENV - P_ENGINE][k];
        if (p == P_PLAY2)                            /* (a kit has no octave page: the key's sends, as FX's Sends) */
            return k < 2 ? TP_DRUM(key, DP_SEND1 + k) : -1;
    }
    if (is_midi(trk) && (p == P_PLAY || p == P_PLAY2)) {
        static const int8_t MP[2][4] = {{TP_VMODE, TP_PORTA, TP_BEND, TP_VOLUME}, {TP_OCT, -1, -1, -1}};
        return MP[p == P_PLAY2][k];
    }
    if (is_flora(trk)) {
        if (p == P_OSC2) {
            static const uint16_t G2[4] = {TP_O2WAVE, TP_X1, TP_O2SHAPE, TP_X2};
            return G2[k];
        }
        if (p == P_KMOD) {
            static const uint16_t KM[4] = {TP_KSYNC, TP_KSWEEP, TP_KCROSS, TP_KANALOG};
            return KM[k];
        }
        if (p == P_SUB) {
            static const uint16_t MX[4] = {TP_O2FINE, TP_X3, TP_X4, TP_HPF};
            return MX[k];
        }
        if (p == P_PLAY2) {
            static const int16_t P2[4] = {-1, TP_FL_PENV, TP_FL_VEL, TP_VOLUME};   /* (KNOB 1: GROUP; the sub wave is on Mix's list) */
            return P2[k];
        }
    }
    if (p == P_SUB && !x_page(trk))
        return -1;
    if (is_drum(trk) && (p == P_PLAYERS || p == P_PLAYERS2 || p == P_PLAYERS3))
        return -1;                                   /* a kit: no player (its page shows it off) */
    if (pl_type(trk) == PL_RAND) {                  /* random: P1..P3, AP1..AP4, octave */
        if (p == P_PLAYERS)
            return TP_PLAYER + k;
        if (p == P_PLAYERS2)
            return TP_AP1 + k;
        if (p == P_PLAYERS3)
            return k == 0 ? TP_P4 : k == 1 ? TP_RUP : -1;   /* the octaves down and up */
    }
    if (p == P_PLAYERS2 && pl_type(trk) != PL_ARP)
        return k == 0 ? TP_P4 : -1;
    if (p == P_PLAYERS3 && pl_type(trk) != PL_ARP)
        return -1;
    return M[p - P_ENGINE][k];
}

/* a pen for smooth curves: pen_to draws an anti-aliased stroke from the last point (pen_up lifts it) */
typedef struct { int x, y, px, py, down, steep, bare; } pen_t;   /* (places in 1/16 px; px, py: the last segment's start;
                                                                 * steep: its axis, -1 none yet; bare: no halo) */
static void pen_up(pen_t *p) { p->down = 0; }
static int pen_at(float v) { return (int)((fm_clampf(v, -2000.0f, 2000.0f) + 2048.0f) * 16.0f + 8.5f) - 32768; }   /* (a pixel's middle) */
static void pen_to(pen_t *p, float x, float y, uint16_t c)
{
    int xi = pen_at(x), yi = pen_at(y);
    if (p->down) {
        int st = vec_max(yi - p->y, p->y - yi) > vec_max(xi - p->x, p->x - xi);
        int lit = theme->glow && !p->bare && c != K_FAINT && c != K_LINE && c != K_DIM;   /* (a halo of the ink, under the stroke: laid
                                                                              * in the ink, so it adds to nothing it overlaps) */
        if (p->steep >= 0 && st != p->steep)     /* the curve turns to the other axis: the last segment's end column too */
            vec_wire(p->px, p->py, p->x, p->y, c, 14, lit, 1);
        p->steep = vec_wire(p->x, p->y, xi, yi, c, 14, lit, 0);
        p->px = p->x, p->py = p->y;
    } else
        p->steep = -1;
    p->x = xi, p->y = yi, p->down = 1;
}
/* a dot on a curve: its middle (x, y) and radius r in pixels, an anti-aliased disc; lit, in a theme with glow, with a soft
 * light round it */
static void pen_dot(float x, float y, float r, uint16_t c, int lit)
{
    int cx = pen_at(x), cy = pen_at(y), rr = (int)(r * 16.0f + 0.5f);
    if (lit && theme->glow)
        vec_glow(cx, cy, rr * 2 + 32, c, 3);
    vec_disc(cx, cy, rr, c, 32, 0);
}
/* a fill's column of h rows from y, under a curve at its top (at its foot when `foot`): the flat tint, and in a theme
 * with glow the ink fading from the curve to the ground */
static void under_col(int32_t x, int32_t y, int32_t h, int foot)
{
    if (h <= 0)
        return;
    if (theme->glow)
        vec_fade(x, y, h, foot, K_NOW);
    else
        cv_rect(x, y, 1, h, K_TINT);
}
/* the fill under a curve of n points (px, py) down to base, a column a pixel, and under one y a pixel from x0 for w */
static void under_pts(const float *px, const float *py, int n, int32_t base)
{
    for (int i = 1; i < n; i++)
        for (int32_t xi = f_floor(px[i - 1] + 0.5f); xi < f_floor(px[i] + 0.5f); xi++) {
            float u = px[i] > px[i - 1] ? (xi - px[i - 1]) / (px[i] - px[i - 1]) : 0.0f;
            int32_t yt = f_floor(py[i - 1] + (py[i] - py[i - 1]) * u + 1.5f);
            if (yt < base)
                under_col(xi, yt, base - yt, 0);
        }
}
static void under_ys(const float *ys, int32_t x0, int32_t w, int32_t base)
{
    for (int32_t x = 0; x < w; x++) {
        int32_t yt = f_floor(ys[x] + 1.5f);
        if (yt < base)
            under_col(x0 + x, yt, base - yt, 0);
    }
}
static void pen_pts(pen_t *pn, const float *px, const float *py, int n, uint16_t c)
{
    for (int i = 0; i < n; i++)
        pen_to(pn, px[i], py[i], c);
}
static void pen_ys(pen_t *pn, const float *ys, int32_t x0, int32_t w, uint16_t c)
{
    for (int32_t x = 0; x <= w; x++)
        pen_to(pn, (float)(x0 + x), ys[x], c);
}
/* a panel: its colour, and in a theme with glow a lit top edge, fading over GL_ROWS rows. The light is dithered (4x4) so
 * the fade does not band in 5-6-5. It is laid inset by the corner's radius, so the corners stay round. */
#define GL_ROWS 14
static void glass(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r)
{
    static const uint8_t BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    cv_round(x, y, w, h, r, K_PANEL);
    if (!theme->glow)
        return;
    for (int32_t j = 0; j < GL_ROWS && j < h - 2; j++)
        for (int32_t i = r; i < w - r; i++) {
            int32_t a = 200 * (GL_ROWS - j) / GL_ROWS + (int32_t)BAYER[(i & 3) | (j & 3) << 2] * 4 - 30;
            if (a > 0)
                cv_blend(x + i, y + j, K_LINE, a > 256 ? 256u : (uint32_t)a);
        }
}
static float ease_exp(float t)                       /* 1 -> 0 along an exponential, reaching 0 at t = 1 */
{
    static const float E4 = 0.0183156f;              /* exp(-4) */
    return (fm_expf(-4.0f * t) - E4) / (1.0f - E4);
}

/* ---------------------------------------------------------- alerts --- */
#define AL_X 28
static void alert_box(int kind)
{
    uint16_t fill = kind == AL_ASK ? K_REC : kind == AL_NO ? K_PANEL2 : K_PANEL;
    uint16_t edge = kind == AL_ASK ? K_TEXT : kind == AL_NO ? K_TEXT : K_DIM;
    uint16_t badge = kind == AL_ASK ? K_TEXT : kind == AL_NO ? K_TEXT : K_DIM;
    uint16_t mark = kind == AL_ASK ? K_REC : K_BG;
    int32_t bx = 6, by = (HDR_H - 16) / 2;
    vec_round(1, 1, 238, HDR_H - 2, 7, fill);
    vec_ring(1, 1, 238, HDR_H - 2, 7, edge);
    vec_round(bx, by, 16, 16, 8, badge);
    if (kind == AL_DONE) {
        for (int j = 0; j < 3; j++)
            cv_rect(bx + 4 + j, by + 7 + j, 2, 2, mark);
        for (int j = 0; j < 5; j++)
            cv_rect(bx + 7 + j, by + 9 - j, 2, 2, mark);
    } else if (kind == AL_UNDO || kind == AL_REDO) {
        int f = kind == AL_REDO, o = f ? -1 : 1;
        cv_rect(bx + 5 + o, by + 5, 6, 2, mark);
        cv_rect(bx + (f ? 4 : 10) + o, by + 5, 2, 6, mark);
        cv_rect(bx + 5 + o, by + 9, 6, 2, mark);
        for (int j = 0; j < 3; j++)
            cv_rect(bx + (f ? 13 - j : 2 + j) + o, by + 6 - j, 1, 2 * j + 1, mark);
    } else
        text_c(bx + 8, cap_y(by, 16, &LFONT_B), &LFONT_B, kind == AL_ASK ? "?" : kind == AL_NO ? "!" : "i", mark);
}
static void tempo_text(char *t)                      /* "120.0" */
{
    char *e = num_s(proj.tempo_x10 / 10u, t);
    *e++ = '.';
    num_s(proj.tempo_x10 % 10u, e);
}
/* the engine's meters (eng_peak, the loudest since the last look), taken once a frame for everything that reads them:
 * the header's meter, the Mix page, the engine pictures */
static uint16_t ui_peak[NALLTRK];
static uint8_t ui_ghost[NTRK];                   /* (eng_ghost, taken with the meters) */
/* Every level meter's ballistics (meter.h): a slot a track; Master's pump, CLIP and gain reduction use 8, 9 and 12, which
 * no other page steps; 13 is the engine pictures'. A page steps the slots it shows, so what it does not show starts
 * clean when it does. */
#define MET_PIC 13
#define MET_RATE 24u                             /* a level meter lets go 24 dB a second */
#define MET_DUCK 48u                             /* the master's duck, clip and reduction bars: they follow their engine values closely */
static met_t met;
static void meters_take(void)
{
    for (int t = 0; t < NALLTRK; t++) {
        ui_peak[t] = eng_peak[t];
        eng_peak[t] = 0;
    }
    for (int t = 0; t < NTRK; t++) {
        ui_ghost[t] = eng_ghost[t];
        eng_ghost[t] = 0;
    }
    met_frame(&met, an.now);
}
static float lin_db(float g);
static uint16_t met_db(float db)                 /* dB (to 6) in the bank's units */
{
    return (uint16_t)((fm_clampf(db, (float)MET_FLOOR_DB, 6.0f) - (float)MET_FLOOR_DB) * (float)MET_ONE);
}
static uint16_t met_peak(int t) { return ui_peak[t] ? met_db(lin_db((float)ui_peak[t] * (1.0f / 16383.5f))) : 0u; }
static uint16_t met_depth(float db, float top)   /* a duck or a reduction, 0 .. top dB, in the bank's units */
{
    return (uint16_t)(fm_clampf(db, 0.0f, top) * (float)MET_ONE);
}
/* met_step, but a meter that is silent and at rest is 0 without a step: its next step starts from its input, which is what
 * the step would have made of it */
static uint16_t met_run(int i, uint16_t in, uint32_t rate)
{
    return !in && !met.lv[i] && !met.pk[i] ? 0u : met_step(&met, i, in, rate);
}
static int32_t met_px16(uint32_t q, int lo_db, int hi_db, int32_t px)   /* a level's shown height, 1/16 px (whole pixels in Motion still) */
{
    int32_t v;
    if (!q)
        return 0;
    v = met_h16(q, lo_db, hi_db, px);
    return an.still ? (v + 8) & ~15 : v;
}
static int32_t met_depth16(uint32_t q, int top_db, int32_t px)          /* the same for a depth of 0 .. top_db */
{
    return met_px16(q, MET_FLOOR_DB, MET_FLOOR_DB + top_db, px);
}
static void glow_px(uint16_t *px, uint32_t cs, unsigned a)   /* vec_px's light, in line: the glows are the most pixels of a meter */
{
    uint32_t o = vec_sp(swap16(*px)), c, d;
    o += (cs * a >> 5) & VEC_MASK;
    c = o & ((1u << 16) | (1u << 5)), d = o & 0x08000000u;
    o |= c - (c >> 5);
    o |= d - (d >> 6);
    *px = swap16(vec_un(o & VEC_MASK));
}
/* a head lit, in a theme with glow: a halo of light of radius r (1/16 px) round it (vec_disc, light, at 6 of 32) */
static void met_glow(int32_t x16, int32_t y16, int32_t r, uint16_t c)
{
    const int ro = r + 8, ri = r > 8 ? r - 8 : 0, ro2 = ro * ro, ri2 = ri * ri, inv = 2097152 / (ro2 - ri2);
    int xa = (x16 - ro) >> 4, xb = (x16 + ro) >> 4, ya = (y16 - ro) >> 4, yb = (y16 + ro) >> 4;
    const uint32_t cs = vec_sp(c);
    if (!theme->glow || !vec_box(&xa, &ya, &xb, &yb))
        return;
    for (int y = ya; y <= yb; y++) {
        uint16_t *row = vec_row(y);
        const int dy = y * 16 + 8 - y16, dy2 = dy * dy;
        for (int x = xa; x <= xb; x++) {
            const int dx = x * 16 + 8 - x16, d2 = dx * dx + dy2;
            const unsigned a = d2 >= ro2 ? 0u : (unsigned)(d2 <= ri2 ? 32 : (ro2 - d2) * inv >> 16) * 6u >> 5;
            if (a)
                glow_px(&row[x], cs, a);
        }
    }
}
/* the header's meter, before the track's pill: what the track plays now (its level after the fader, falling 24 dB
 * a second, -45 to -9 dB: activity more than level; the aux tracks make no sound: what they do now lights it). 0 .. HM_H pixels, in 1/16 (a whole
 * pixel in Motion still) */
#define HM_H 17
static int hdr_meter(int trk)
{
    uint32_t v;
    if (trk >= NTRK && !is_fx(trk)) {            /* COND, THROW: a step with something on it, playing; WEAVE: a
                                                  * track weaving */
        const step_t *st;
        if (trk == AUX_WEAVE)
            return (seq.wv_live | (playing() ? seq.wv_rec : 0)) ? HM_H * 16 : 0;
        if (!playing() || trk >= NSEQT)
            return 0;
        st = pat_st(&pats, tpat(trk), eng_step[trk] % NSTEP);
        return step_empty(st) ? 0 : HM_H * 16;
    }
    v = met_run(trk, met_peak(trk), MET_RATE);
    return v <= met_db(-45.0f) ? 0 : 16 + met_px16(v, -45, -9, HM_H - 1);
}
static void hdr_meter_draw(int32_t x, int32_t py, int32_t ph, int mh, uint16_t ink)   /* the well and the level from its foot */
{
    const int32_t h16 = mh * ph / HM_H, top = (py + ph) * 16 - h16;
    cv_round(x, py, 5, ph, 2, K_PANEL);
    if (mh) {
        cv_pillf((x + 1) * 16, top, 3 * 16, h16, 24, ink);
        met_glow(x * 16 + 40, top + 24, 56, ink);
    }
}
/* the battery, small and upright at the header's right (plat_battery): three bars from the foot, red at one or none;
 * a USB host powering the FM-1, a bolt instead. 7 wide; -1 (not read yet): nothing */
#define BATT_W (LARGE ? 10 : 7)                 /* (large type: half as big again, rows 3..25) */
static void draw_batt(int32_t x, int b)
{
    static const int16_t BOLT[2][4][2] = {{{77, 120}, {35, 200}, {77, 168}, {32, 264}},     /* 1/16 px from the body's left and the top */
                                          {{106, 152}, {46, 272}, {106, 224}, {41, 376}}};
    uint16_t c = b >= 0 && b <= 1 ? K_REC : K_DIM;
    int big = LARGE != 0;                            /* the nub, the body (20 px large), three bars (4 px large); charging: the bolt */
    int32_t u = x * 16, ny = big ? 72 : 64, nr = big ? 24 : 16;
    vec_pill(u + 3 * nr, ny, u + 3 * nr + 16, ny, nr, 0, c);   /* (the nub; small: rows 3..17 all of it, by the tempo's digits at 6..16) */
    vec_ring(x, big ? 6 : 5, BATT_W, big ? 20 : 13, big ? 2 : 1, c);
    if (b == 4) {
        const int16_t(*p)[2] = BOLT[big];
        for (int j = 0; j < 2; j++)                  /* (each stroke twice, a half pixel apart: the bolt's weight) */
            for (int i = 0; i < 3; i++)
                vec_stroke(u + p[i][0] + j * 8, p[i][1], u + p[i + 1][0] + j * 8, p[i + 1][1], K_TEXT, 32, 0);
        return;
    }
    for (int i = 0; i < b && i < 3; i++)
        cv_rect(x + 2, big ? 20 - i * 6 : 14 - i * 3, BATT_W - 4, big ? 4 : 2, b <= 1 ? K_REC : K_TEXT);
}
#ifdef PLAT_HOST
static int msg_too_wide;                         /* hints and messages that did not fit (the host fails on them) */
#endif
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static void hdr_cut_(const felucca_font_t *f, const char *s, int32_t room)   /* a message's part cut in the header */
{
    static char last[64];
    if (text_w(f, s) <= room || !strncmp(last, s, sizeof last - 1u))
        return;
    strncpy(last, s, sizeof last - 1u);
    printf("  FAIL message cut in the header: %s\n", s);
    msg_too_wide++;
}
#endif
/* The header changing its face (the page's name, a message, a question, a count-in, a pairing code): the new face fades
 * up from the ground over HX_MS, and every face but the page's drops in HX_DROP rows from above. Stepped before the
 * header hashes, so the band redraws while it runs and rests after it. */
#define HX_MS 180u
#define HX_DROP 7
static struct { uint32_t t0; uint8_t mode, seen, go, a; int8_t drop; } hx;
static void hdr_fx(int mode)
{
    uint32_t d;
    if (!hx.seen) {
        hx.mode = (uint8_t)mode;
        hx.seen = 1;
    }
    if (mode != hx.mode) {
        hx.mode = (uint8_t)mode;
        if (!an.still)
            hx.t0 = an.now, hx.go = 1;
    }
    d = an.now - hx.t0;
    hx.go = hx.go && d < HX_MS;
    hx.a = 32, hx.drop = 0;
    if (hx.go) {
        float p = 1.0f - (float)d / (float)HX_MS, p3 = p * p * p;
        hx.a = (uint8_t)(32.0f - p3 * 32.0f + 0.5f);
        hx.drop = hx.mode ? (int8_t)(p3 * (float)HX_DROP + 0.5f) : 0;
    }
}
DRAW_FN void draw_header(void)
{
    char t[40];
    int mh = 0;
    int msg = plat_ms() < ui.msg_until, rec = recording(), ext = seq.ext, ask = ui.ask, cnt = seq.count_in;
    int pk = BT_PASSKEY();                     /* a pairing's code, waiting to be typed on the phone */
    uint32_t h = hash_u(2166136261u + (uint32_t)(pk + 1) + ((uint32_t)lst.bt << 24), ui.page | (uint32_t)msg << 8 | (uint32_t)ui.dirty << 9 | (uint32_t)rec << 11 |
                                         (uint32_t)ext << 12 | (uint32_t)ask << 14 | (uint32_t)proj.tempo_x10 << 16);
    h = hash_u(h, (uint32_t)(plat_battery() + 1));
    hdr_fx(pk >= 0 ? 1 : ask ? 2 : cnt && playing() ? 3 : msg ? (ui.msg_no ? 5 : 4) : seq.rec_wait && playing() ? 6 : 0);
    h = hash_u(h, (uint32_t)hx.a | (uint32_t)(uint8_t)hx.drop << 8);
    h = hash_u(h, (uint32_t)cnt | (uint32_t)playing() << 8 | (uint32_t)is_drum(sel_trk()) << 9 |
                      (uint32_t)page_trk(ui.page) << 10 | (uint32_t)trk_ink(page_trk(ui.page)) << 16);
    h = hash_u(h, (uint32_t)cur_scene() | (uint32_t)seq.rec_wait << 8);
    if (msg)
        h = hash_u(h, ui.msg_until ^ (uint32_t)ui.msg_no << 31);
    if (ask)
        h = hash_s(h, ui.ask_q);
    meters_take();
    if (((ui.page >= P_STEPS && ui.page <= P_PLAYERS3) || ui.page == P_WEAVE || ui.page == P_GEN || ui.page == P_GEN2 ||
         ui.page == P_CHORD || ui.page == P_CHORD2) && ui.page != P_THROWS)
        mh = hdr_meter(page_trk(ui.page));
    h = hash_u(h, (uint32_t)mh);
    if (h == ui.sig[0])
        return;
    ui.sig[0] = h;
    GA_HOLD(hx.go);
    cv_begin(240, HDR_H, K_BG);
    GA_HOLD(0);
    cv_oy = -hx.drop;
    if (pk >= 0) {                                   /* (first: a pairing waits only so long) */
        int32_t x;
        alert_box(AL_INFO);
        x = cv_text(AL_X, 4, &FONT_B, "PIN", K_TEXT);
        for (int i = 5, v = pk; i >= 0; i--, v /= 10)
            t[i] = (char)('0' + v % 10);
        t[6] = 0;
        cv_text(x + 8, 4, &FONT_B, t, K_TEXT);
    } else if (ask) {
        alert_box(AL_ASK);
        if (text_w(&FONT_B, ui.ask_q) <= 206)
            cv_text(AL_X, 4, &FONT_B, ui.ask_q, K_TEXT);
        else if (text_w(&FONT_S, ui.ask_q) <= 208)
            cv_text(AL_X, 5, &FONT_S, ui.ask_q, K_TEXT);
        else
            text_fit(AL_X, 5, &FONT_XS, ui.ask_q, 232 - AL_X, K_TEXT);
    } else if (cnt && playing()) {
        int32_t x = cv_text(8, 4, &FONT_B, "Count-in", K_TEXT);
        num_s((uint32_t)cnt, t);
        cv_text(x + 8, 4, &FONT_B, t, K_REC);
        vec_round(222, 8, 9, 9, 5, K_REC);
    } else if (msg) {
        int no = ui.msg_no;
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
#define hdr_cut(f, s, room) hdr_cut_(f, s, room)
#else
#define hdr_cut(f, s, room) ((void)0)
#endif
        int32_t x;
        alert_box(no ? AL_NO : ui.msg_kind);
        {   /* (large type: a long first part a size down, the second after it as room allows) */
            const felucca_font_t *mf = LARGE && text_w(&FONT_B, ui.msg[0]) > 140 ? &LFONT_B : &FONT_B;
            x = cv_text(AL_X, cap_y(0, HDR_H, mf), mf, ui.msg[0], K_TEXT);
        }
        {   /* the second part smaller when it does not fit (cut only past the smallest) */
            int32_t room = 232 - (x + 8);
            const felucca_font_t *f = text_w(&FONT_B, ui.msg[1]) <= room ? &FONT_B
                                    : text_w(&FONT_S, ui.msg[1]) <= room ? &FONT_S
                                    : !LARGE || text_w(&FONT_XS, ui.msg[1]) <= room ? &FONT_XS
                                    : text_w(&LFONT_S, ui.msg[1]) <= room ? &LFONT_S : &LFONT_XS;   /* (large: 15, 12) */
            if (LARGE && f == &LFONT_XS && text_w(f, ui.msg[1]) > room) {   /* (two lines of 12 px in the 30) */
                char l1[48];
                uint32_t n = 0, cut = 0;
                for (; ui.msg[1][n] && n < sizeof l1 - 1u; n++) {
                    l1[n] = ui.msg[1][n];
                    l1[n + 1] = 0;
                    if (l1[n] == ' ' && text_w(f, l1) <= room)
                        cut = n;
                }
                if (cut) {
                    l1[cut] = 0;
                    cv_text(x + 8, 2, f, l1, K_DIM);
                    hdr_cut(f, ui.msg[1] + cut + 1, room);
                    text_fit(x + 8, 14, f, ui.msg[1] + cut + 1, room, K_DIM);
                } else {
                    hdr_cut(f, ui.msg[1], room);
                    text_fit(x + 8, cap_y(0, HDR_H, f), f, ui.msg[1], room, K_DIM);
                }
            } else {
                if (LARGE)                           /* (the normal header's check: ui.c say_as) */
                    hdr_cut(f, ui.msg[1], room);
                text_fit(x + 8, LARGE ? cap_y(0, HDR_H, f) : f == &FONT_XS ? 6 : 4, f, ui.msg[1], room, K_DIM);
            }
        }
    } else if (seq.rec_wait && playing()) {      /* recording on the first note: waiting for it */
        cv_text(8, 4, &FONT_B, "Play a note", K_TEXT);
        vec_round(222, 8, 9, 9, 5, K_REC);
    } else {
        int32_t r = 232, x = 8, py = LARGE ? 3 : 4, ph = LARGE ? 24 : 17;   /* (large type: taller pills, 30 px) */
        const char *bn = BTN_LABEL[PAGE_BTN[page_group(ui.page)].btn];
        const char *pn = lst.open && lst.bt ? (lst.bt == 1 ? "Audio devices" : "MIDI devices") : page_name_of(ui.page, sel_trk());
        int32_t w = text_w(&FONT_XS, bn) + 6;
        if (((ui.page >= P_STEPS && ui.page <= P_PLAYERS3) || ui.page == P_WEAVE || ui.page == P_MOD ||
             ui.page == P_GEN || ui.page == P_GEN2 || ui.page == P_CHORD || ui.page == P_CHORD2) &&
            ui.page != P_THROWS) {                   /* a track's page (the MOD track's: its own pill) */
            int pt = ui.page == P_MOD ? AUX_BRAIN : page_trk(ui.page);
            const char *tn = ui.page == P_MOD ? "MOD" : TRACK_NAME[pt];
            int32_t tw = text_w(&FONT_XS, tn) + 10;
            uint16_t ink = pt == sel_trk() ? K_NOW : trk_ink(pt);   /* (the selected track's ink as it fades in) */
            hdr_meter_draw(x, py, ph, mh, ink);
            x += 9;
            vec_round(x, py, tw, ph, ph / 2, ink);
            cv_text(x + 5, cap_y(py, ph, &FONT_XS) - 1, &FONT_XS, tn, K_BG);
            x += tw + 5;
        }
        int32_t end;                                 /* (where the tempo starts, 8 px before it) */
        if (ext)
            s_cat(t, "ext");
        else
            tempo_text(t);
        end = r - (plat_battery() >= 0 ? BATT_W + 5 : 0) - text_w(&FONT_S, t) - 8;
        if (LARGE)
            w += 4;
        /* large type: the button's pill gives way when the page's name would not fit even a size down */
        if (!LARGE || x + w + 6 + text_w(&LFONT_B, pn) <= end) {
            vec_ring(x, py, w, ph, 3, K_DIM);
            cv_text(x + (LARGE ? 5 : 3), cap_y(py, ph, &FONT_XS) - 1, &FONT_XS, bn, K_DIM);
            x += w + 6;
        }
        {   /* the page's name (large type: a size down when it would meet the tempo, the battery) */
            const felucca_font_t *nf = &FONT_B;
            if (LARGE) {
                int32_t room = end - x - (rec ? 16 : 0);
                if (text_w(nf, pn) > room)
                    nf = &LFONT_B;
                if (text_w(nf, pn) > room) {         /* (still too long: as far as it goes) */
                    x = text_fit(x, cap_y(0, HDR_H, nf), nf, pn, room, K_TEXT);
                    nf = 0;
                }
            }
            if (nf)
                x = cv_text(x, cap_y(0, HDR_H, nf), nf, pn, K_TEXT);   /* (pn: page_name_of) */
        }
        if (plat_battery() >= 0) {               /* the battery at the right, by the tempo */
            r -= BATT_W;
            draw_batt(r, plat_battery());
            r -= 5;
        }
        r -= text_w(&FONT_S, t);
        cv_text(r, cap_y(0, HDR_H, &FONT_S), &FONT_S, t, K_TEXT);
        r -= 6;
        if (rec) {                                   /* (before the scene: the scene gives way) */
            r -= 10;
            vec_round(r, HDR_H / 2 - 4, 9, 9, 5, K_REC);
            r -= 6;
        }
        num_s((uint32_t)cur_scene() + 1u, s_cat(t, "S"));   /* the scene playing, on every page */
        if (r - text_w(&FONT_S, t) >= x + 6) {
            r -= text_w(&FONT_S, t);
            cv_text(r, cap_y(0, HDR_H, &FONT_S), &FONT_S, t, K_DIM);
            r -= 6;
        }
        if (ui.dirty && LARGE && r - 8 >= x + 4)    /* large type: unsaved, a dot */
            vec_round(r - 7, HDR_H / 2 - 3, 7, 7, 4, K_DIM);
        else if (ui.dirty && r - text_w(&FONT_XS, "unsaved") >= x + 6)   /* (where it fits: a long name before it) */
            cv_text(r - text_w(&FONT_XS, "unsaved"), 5, &FONT_XS, "unsaved", K_DIM);
    }
    if (hx.a < 32u)
        cv_fade(K_BG, hx.a);
    cv_blit(0, 0);
}

/* The spectrum rule: the last two rows of the header (below its pills and text), the eight track inks side by side, in
 * a theme with glow. It rests dim; playing, it lights on each quarter note (T1's step 1, 5, 9 ..) and settles back.
 * Its own band (ui.sig[6]) so a pulse sends two rows, not the header; it follows the header's signature (the header's
 * redraw wipes it) and gives way to a message or a question. */
#define RL_DIM 8u                                    /* the resting brightness, of 16 */
#define RL_MS 320u                                   /* a pulse's length */
static struct { uint8_t step; uint32_t t0; } rl;
/* The master's last SC_N samples (22 ms at the scope's 5.5 kHz), from a rising zero crossing so a steady tone stands
 * still, in 1/128 of full scale (-127 .. 127). Returns the loudest, or 0 with o flat when it is under -36 dB or Motion
 * is still: the scope is decoration, the meters are the information. The caller hashes and draws this copy, never the
 * ring: the sound's writer moves it between two reads. */
#define SC_N 120u
static unsigned scope_grab(int8_t *o)
{
    uint32_t w = eng_scope_w, s = scope_trig(eng_scope, SCOPE_N - 1u, w, SC_N), i;
    unsigned pk = 0;
    for (i = 0; i < SC_N; i++) {
        int v = eng_scope[(s + i) & (SCOPE_N - 1u)] >> 8;
        v = v > 127 ? 127 : v < -127 ? -127 : v;
        o[i] = (int8_t)v;
        pk = (unsigned)(v < 0 ? -v : v) > pk ? (unsigned)(v < 0 ? -v : v) : pk;
    }
    if (pk < 2u || an.still) {
        memset(o, 0, SC_N);
        return 0;
    }
    return pk;
}
static uint32_t scope_hash(uint32_t h, const int8_t *o)
{
    for (uint32_t i = 0; i < SC_N; i++)
        h = hash_u(h, (uint32_t)(uint8_t)o[i]);
    return h;
}
static void draw_rule(void)
{
    uint32_t lv = RL_DIM, h;
    int8_t sc[SC_N];
    unsigned pk;
    if (!theme->glow || hx.mode)
        return;
    if (!playing() || an.still)
        rl.t0 = 0, rl.step = 0xFFu;
    else if (eng_step[0] != rl.step) {
        rl.step = eng_step[0];
        if (!(rl.step & 3u))
            rl.t0 = an.now;
    }
    if (rl.t0 && an.now - rl.t0 < RL_MS) {
        float p = 1.0f - (float)(an.now - rl.t0) / (float)RL_MS;
        lv += (uint32_t)(p * p * (float)(16u - RL_DIM) + 0.5f);
    }
    lv = lv * hx.a / 32u;
    pk = scope_grab(sc);
    h = hash_u(hash_u(ui.sig[0], 0x7Cu), lv);
    if (pk)
        h = scope_hash(h, sc);
    if (h == ui.sig[6])
        return;
    ui.sig[6] = h;
    cv_begin(240, 2, K_BG);
    for (int32_t x = 0; x < 240; x++) {
        uint32_t u = (uint32_t)x * 7u * 16u / 239u, i = u >> 4, l0 = lv, l1 = lv * 5u / 16u;
        uint16_t c = col_mix(theme->ink[i], theme->ink[i < 7u ? i + 1u : 7u], u & 15u);
        if (pk) {                                    /* the wave under the column: a push lights the top row, a pull the foot's */
            int v = sc[x >> 1];
            uint32_t up = (uint32_t)(v > 0 ? v : -v) * 16u / 64u;
            up = (up > 16u ? 16u : up) * hx.a / 32u;
            if (v > 0)
                l0 += up * (16u - l0) / 16u;
            else
                l1 += up * (16u - l1) / 16u;
        }
        cv_rect(x, 0, 1, 1, ink_mix(c, l0));
        cv_rect(x, 1, 1, 1, ink_mix(c, l1));
    }
    cv_blit(0, HDR_H - 2);
}

/* ------------------------------------------------------- MOD VIEW --- */
/* MOD VIEW (Setup; proj.rsv[3] MOD_VIEW_OFF): what the LFOs and the envelopes do inside the selected track's newest
 * voice, drawn while it sounds (silent: what its free-running LFO and the shared LFO do): a tick on a knob an LFO
 * moves, the Filter page's curve at the cutoff as it sounds, a dot on the Envelope pages' curves. The engine writes it once a block (synth.h synth_mod); mv is the screen's
 * copy, taken every other frame (so the pictures redraw at 30 fps at most, and only for a change they show). Off
 * while the audio's load is high: over MV_GUARD_ON % until under MV_GUARD_OFF % (the guard's average) */
#define MV_GUARD_ON 80u
#define MV_GUARD_OFF 70u
static synth_mod_t mv = {.of = NTRK, .mp = {-1, -1}};
static uint8_t mv_guard;
static uint32_t mv_sus;                             /* (when the Envelope page's note reached its sustain, ms | 1; 0 not in it) */
static int32_t mv_fc, mv_dot = -1;                  /* (the host's checks: the Filter curve's cutoff, x; the
                                                     * Envelope page's dot, x, -1 none) */
static int mod_view(void) { return !(proj.rsv[3] & MOD_VIEW_OFF) && !mv_guard; }
static float mv_menv(int p)                         /* what the mod envelopes add to parameter p now (knob units) */
{
    return (p == mv.mp[0] ? mv.moff[0] : 0.0f) + (p == mv.mp[1] ? mv.moff[1] : 0.0f);
}
/* the MOD lanes' values as MOD VIEW shows them (the knobs' words and bars, the pictures): taken each frame, or four
 * times a second while the audio's load is over MV_SLOW % (a glide moves them every block: each frame the knob band
 * and a page's curves drawn again, the main loop's time the audio's busy blocks leave it) */
#define MV_SLOW 60u
static uint8_t mv_snap[NMODL];
static uint32_t mv_snap_ms;
static void mv_take(uint32_t ld)
{
    const uint32_t now = plat_ms();
    if (ld > MV_SLOW && now - mv_snap_ms < 250u)
        return;
    mv_snap_ms = now;
    for (int i = 0; i < NMODL; i++)
        mv_snap[i] = i < seq.mod_n ? seq.lrt[seq.mod_lane[i] % NLANE].applied : LOCK_NONE;
}
static int mv_value(int tgt, int p)                 /* the value MOD VIEW shows on (tgt, p), -1 none (seq_mod_value's) */
{
    const uint16_t key = (uint16_t)(tgt << 9 | p);
    for (int i = 0; i < seq.mod_n && i < NMODL; i++)
        if ((seq.mod_own >> i & 1u) && seq.mod_tgt[i] == key)
            return mv_snap[i] == LOCK_NONE ? -1 : mv_snap[i];
    return -1;
}
static void mod_take(void)
{
    int trk = sel_trk(), want;
    uint32_t ld = guard_avg_q8 >> 8;                 /* (engine.c: the load the overload guard averages) */
    if (ld > MV_GUARD_ON)
        mv_guard = 1;
    else if (ld < MV_GUARD_OFF)
        mv_guard = 0;
    mv_take(ld);
    want = mod_view() && trk < NTRK;                 /* (a kit or a MIDI track: no voice of its own sounds) */
    synth_mod.trk = (uint8_t)(want ? trk : 0xFF);
    if (ui.frame & 1u)
        return;
    mv = *(const synth_mod_t *)&synth_mod;           /* (torn by a block at worst: one odd frame) */
    if (!want || mv.of != trk)
        mv.of = NTRK;
}

/* ----------------------------------------------------------- knobs --- */
typedef struct {
    const char *name;
    char val[24];
    int32_t num, max;
    int32_t live;                                    /* (max > 0) a lock or a motion's value now, as num; -1 none: a dot */
    int32_t mod;                                     /* (max > 0) MOD VIEW: 1 + an LFO's value now, as num; 0 none: a tick */
    uint8_t ctr;                                     /* the bar from its centre (a master filter's: LP to the left, HP
                                                      * to the right, off a mark at the centre) */
} knob_t;
static void kv(knob_t *k, const char *name, const char *val, int32_t num, int32_t max)
{
    uint32_t i;
    k->name = name;
    for (i = 0; i < sizeof k->val - 1u && val[i]; i++)
        k->val[i] = val[i];
    k->val[i] = 0;
    k->num = num;
    k->max = max;
}
static void kn(knob_t *k, const char *name, int32_t v, int32_t max)
{
    k->name = name;
    num_i(v, k->val);
    k->num = v;
    k->max = max;
}
/* the master filter's three knobs (fx.h MS_DFILT, MS_MELF, MS_MFILT): which (0 drums, 1 melodic, 2 mix; -1 another) */
static int mfilt_k(int m) { return m == MS_DFILT ? 0 : m == MS_MELF ? 1 : m == MS_MFILT ? 2 : -1; }
/* a master filter's knob: "LP 5.8 kHz", "off", "HP 120 Hz" */
static void mfilt_text(int v, char *t)
{
    float hz = master_filter_hz(v);
    char *e;
    if (hz == 0.0f) {
        s_cat(t, "off");
        return;
    }
    e = s_cat(t, hz < 0.0f ? "HP " : "LP ");
    hz = fm_fabsf(hz);
    if (hz < 1000.0f) {
        s_cat(num_i((int32_t)(hz + 0.5f), e), " Hz");
    } else {
        int32_t d = (int32_t)(hz * 0.01f + 0.5f);   /* (tenths of a kHz) */
        e = num_i(d / 10, e);
        *e++ = '.';
        s_cat(num_i(d % 10, e), " kHz");
    }
}
/* its knob: "drums LP" "5.8 kHz", "melodic" "off", "mix HP" "120 Hz" */
static void mfilt_knob(knob_t *k, int m, int v)
{
    static const char *const NM[3][3] = {{"drums", "drums LP", "drums HP"}, {"melodic", "mel LP", "mel HP"},
                                         {"mix", "mix LP", "mix HP"}};
    const float hz = master_filter_hz(v);
    const int f = mfilt_k(m);
    char t[16];
    mfilt_text(v, t);
    kv(k, NM[f][hz > 0.0f ? 1 : hz < 0.0f ? 2 : 0], hz != 0.0f ? t + 3 : t, v, 127);
    k->ctr = 1;
}
/* the master's pump: its depth (0 .. 24 dB), its source, its release */
static void pump_text(int v, char *t)
{
    int d = (v * 240 + 63) / 127;
    char *e = num_i(d / 10, t);
    *e++ = '.';
    e = num_i(d % 10, e);
    s_cat(e, " dB");
}
static const char *pump_by_text(int v, char *t)
{
    if (v == PB_KICK)
        return "kick";
    if (v == PB_METRO)
        return "metronome";
    num_i(v - PB_T1 + 1, s_cat(t, "T"));
    return t;
}
static void kname(knob_t *k, const char *name, const char *const *names, int v, int n)
{
    kv(k, name, names[clampi(v, 0, n - 1)], v, 0);
}
static void kpct(knob_t *k, const char *name, uint32_t v)   /* "40%" on a 0 .. 100 bar */
{
    char t[8];
    s_cat(num_s(v, t), "%");
    kv(k, name, t, (int32_t)v, 100);
}
static int kcued(knob_t *k, const char *name, int trk)   /* a pattern cued: "1>2" until the bar (1: set) */
{
    char c[8], *ce;
    if (!(playing() && seq.pcue[trk] < NPATT && seq.pcue[trk] != cur_pat(trk)))
        return 0;
    ce = num_s((uint32_t)cur_pat(trk) + 1u, c);
    *ce++ = '>';
    num_s((uint32_t)seq.pcue[trk] + 1u, ce);
    kv(k, name, c, seq.pcue[trk] + 1, NPATT);
    return 1;
}
static void kname_m(knob_t *k, const char *name, const char *const *names, uint32_t v, uint32_t n)   /* v mod n */
{
    v %= n;
    kv(k, name, names[v], (int32_t)v, 0);
}
static const char *short_name(const char *n)        /* a knob name short enough for the strip */
{
    return s_eq(n, "frequency") ? "freq" : s_eq(n, "modulation") ? "mod" : s_eq(n, "feedback") ? "feedback"
           : s_eq(n, "envelope") ? "env" : s_eq(n, "keytrack") ? "keytrack" : n;
}
/* a track parameter's knob: its name and value as synth.c prints them (the value v, or the track's); kpar_val: of a
 * track's values par */
static void kpar_val(knob_t *k, const uint8_t *par, int p, int v);
static void ktp_val(knob_t *k, int trk, int p, int v)
{
    if (is_fx(trk) && p == TP_CMIX)                  /* (an FX track's mix: its return, a level as a track's fader) */
        p = TP_LEVEL;
    kpar_val(k, proj.trk[trk].par, p, v);
}
static void kpar_val(knob_t *k, const uint8_t *par, int p, int v)
{
    const tp_info_t *in;
    char num[16], unit[6], val[24], *e;
    in = tp_info_par(p, par);
    if (!in->name || !in->name[0] || s_eq(in->name, "-"))
        return;
    tp_text_par(p, v, par, num, unit);
    e = s_cat(val, num);
    if (unit[0]) {
        if (unit[0] != '%')
            e = s_cat(e, " ");
        s_cat(e, unit);
    }
    kv(k, short_name(in->name), val, v - in->lo,
       in->kind == PK_NAMES || in->kind == PK_SWITCH || in->kind == PK_SAMPLE ? 0 : in->hi - in->lo);
}
static void ktp(knob_t *k, int trk, int p)
{
    if (p >= 0 && p < NTP) {
        int lv = engine_live(trk, p);
        ktp_val(k, trk, p, proj.trk[trk].par[p]);
        if (lv >= 0 && k->max > 0) {             /* the base shown, the locked value now a dot on its bar */
            const tp_info_t *in = tp_info_par(p, proj.trk[trk].par);
            lv -= in->lo;
            k->live = lv < 0 ? 0 : lv > k->max ? k->max : lv;
        }
        if (mv.of == trk && k->max > 0) {            /* MOD VIEW: an LFO or a mod envelope moves it, a tick */
            int m = f_floor((p == mv.lp ? mv.loff : 0.0f) + (p == mv.gp ? mv.goff : 0.0f) + mv_menv(p) + 0.5f);
            if (p == mv.lp || p == mv.gp || p == mv.mp[0] || p == mv.mp[1])
                k->mod = 1 + clampi(m + (k->live >= 0 ? k->live : k->num), 0, k->max);
        }
    }
}
/* ---------------------------------------------------------- the MOD track --- */
/* its page (P_MOD) edits the scene's MOD pattern (a scene with none, "-": the one edited last, ui.mod_pat); ALGORITHM
 * picks one of its lanes (ui.mod_lane). A lane's target: a parameter of T1-T8, FX I or FX II, or the master's
 * (MODT_MST: fx.h MS_*) */
static int mod_pat_now(void)
{
    int m = pats.scene_mod[cur_scene()];
    return m ? (m - 1) % NPATT : ui.mod_pat % NPATT;
}
static int mod_none(void) { return !pats.scene_mod[cur_scene()]; }   /* the scene's MOD pattern "-": no lanes shown */
static const char *const LANE_SHAPE_NAME[NLS] = {"step", "ramp", "slow start", "slow end", "smooth"};   /* (LS_*) */
static int mod_lanes_now(uint8_t *ix) { return mod_none() ? 0 : mod_lanes(pats.lane, mod_pat_now(), ix); }
/* the step KNOB 4 sets with none held: the one last tapped on the lane picked (-1: none, or the lane or the length
 * changed since) */
static int mod_tap_step(int l)
{
    const int st = ui.mod_tap - 1;
    return l >= 0 && ui.mod_tap && ui.mod_tap_l == l + 1 && st < md_len(&pats.mod[mod_pat_now()]) ? st : -1;
}
static int mod_lane_now(void)                        /* the lane picked: its pool index, -1 none */
{
    uint8_t ix[NMODL];
    int n = mod_lanes_now(ix);
    return n ? ix[ui.mod_lane < n ? ui.mod_lane : n - 1] : -1;
}
static int mod_val(int tgt, int p) { return tgt == MODT_MST ? proj.master[p % NMS] : proj.trk[tgt % NALLTRK].par[p % NTP]; }
static int mod_lo(int tgt, int p) { return tgt == MODT_MST ? 0 : tp_info_par(p, proj.trk[tgt % NALLTRK].par)->lo; }
static int mod_hi(int tgt, int p) { return tgt == MODT_MST ? master_max(p) : tp_info_par(p, proj.trk[tgt % NALLTRK].par)->hi; }
/* a target a lane can take: a knob of a sound, an effect or the master (not what picks an engine, an effect, a
 * player, a type, a model, a channel, a route) */
static int mod_target_ok(int tgt, int p)
{
    const tp_info_t *in;
    if (tgt == MODT_MST)
        return p >= 0 && p < NMS && p != MS_CTYPE && p != MS_PUMP_BY && p != MS_PUMP_ACC;
    if ((tgt < 0 || tgt >= NTRK) && tgt != AUX_FX1 && tgt != AUX_FX2)
        return 0;
    if (p < 0 || p >= NTP || p == TP_ENGINE || p == TP_PLAYER || p == TP_CHAN || p == TP_BRAIN || p == TP_LTYPE ||
        p == TP_FTYPE || p == TP_SLOT[0][SL_EF] || p == TP_SLOT[1][SL_EF] ||
        (tp_is_dkey(p) && ((p - TP_DRUM0) % DP_N == DP_MODEL || (p - TP_DRUM0) % DP_N == DP_FTYPE)))
        return 0;
    in = tp_info_par(p, proj.trk[tgt].par);
    return in && in->name && in->name[0] && in->name[0] != '-' && in->kind != PK_NAMES && in->kind != PK_SAMPLE;
}
/* a target's knob: its name and the value v as its page shows them */
static void mod_knob_v(knob_t *k, int tgt, int p, int v)
{
    if (tgt != MODT_MST) {
        ktp_val(k, tgt, p, v);
        return;
    }
    for (int j = 0; j < SL_N; j++)
        if (MS_SLOT[j] == p) {                       /* Master FX's knobs: as its page says them */
            uint8_t mp[NTP];
            mst_par(mp);
            kpar_val(k, mp, TP_SLOT[0][j], v);
            if (k->name)
                return;
        }
    if (mfilt_k(p) >= 0)
        mfilt_knob(k, p, v);
    else if (p == MS_PUMP) {
        char t[12];
        pump_text(v, t);
        kv(k, MS_NAME[p], t, v, 127);
    } else
        kn(k, MS_NAME[p % NMS], v, master_max(p));
}
/* its name: "T2 cutoff", "T1 hat decay", "FX I time", "master mix" (the knob's name: drums LP / HP, mix LP / HP
 * name the filter's side now; the lane's is the knob's: "master melodic") */
static void mod_tgt_name(int tgt, int p, char *t)
{
    knob_t k;
    char *e;
    memset(&k, 0, sizeof k);
    mod_knob_v(&k, tgt, p, tgt == MODT_MST && mfilt_k(p) >= 0 ? MS_FILT_OFF : mod_val(tgt, p));
    e = s_cat(s_cat(t, tgt == MODT_MST ? "master" : TRACK_NAME[tgt % NALLTRK]), " ");
    if (tgt < NTRK && (tp_is_dkey(p) || tp_is_dknob2(p)))   /* a kit key's: which */
        e = s_cat(s_cat(e, DL_SOUND_NAME[(tp_is_dkey(p) ? (p - TP_DRUM0) / DP_N : (p - TP_DRUMX0) / DPX_N) % DL_NSOUND]), " ");
    s_cat(e, k.name ? k.name : "?");
}
/* the pages a lane's target is picked from (the SEL list's ADD LANE): a track's sound pages (EDIT's, ENV's, Insert 1
 * and 2, Sends, LFO's), an FX track's two, the master's four; each with a knob a lane can take */
static int mod_page_param(int tgt, int pg, int k)
{
    uint8_t keep = proj.trk_sel;
    int p;
    if (tgt == MODT_MST)
        return pg == P_MASTER2 ? MS_SLOT[k == 3 ? SL_MIX : SL_K1 + k] : mst_m(pg, k);
    proj.trk_sel = (uint8_t)tgt;                     /* (the pages' knobs are the track picked's) */
    p = tp_page_param(pg, k, tgt);
    proj.trk_sel = keep;
    return p;
}
/* knob k of the page shown: its target (*tgt a track, MODT_MST the master) and parameter, -1 none (a list, a lock or
 * step editor, a page of no sound) */
static int knob_target(int k, int *tgt)
{
    int pg = ui.page, trk = sel_trk();
    if (lst.open || ui.lockpg || ui.held || ui.trickpg || rec_settings() || k < 0 || k > 3)
        return -1;
    if (pg == P_MASTER || pg == P_MASTER2 || pg == P_MFILT || pg == P_MASTER3) {
        *tgt = MODT_MST;
        return mod_page_param(MODT_MST, pg, k);
    }
    if (pg == P_FX1 || pg == P_FX2)
        trk = pg == P_FX1 ? AUX_FX1 : AUX_FX2;
    *tgt = trk;
    return tp_page_param(pg, k, trk);
}
/* the MOD VIEW of a knob a MOD lane holds (mv_value): the value playing (its words, its bar), the knob's own a
 * tick on the bar */
static void kmod(knob_t *k, int tgt, int p)
{
    knob_t m;
    const int v = mv_value(tgt, p), own = k->num;
    if (v < 0 || k->max <= 0 || !k->name)
        return;
    memset(&m, 0, sizeof m);
    if (tgt == MODT_MST)
        mod_knob_v(&m, tgt, p, v);
    else
        ktp_val(&m, tgt, p, v);
    if (!m.name)
        return;
    memcpy(k->val, m.val, sizeof k->val);
    k->num = m.num;
    k->live = -1;
    k->mod = 1 + clampi(own, 0, k->max);
}
/* a track's values (or the master's: trk MODT_MST, NMS of them) with MOD VIEW's: the values the MOD lanes play on it
 * (the pictures': a filter's curve, a slot's picture at the value it sounds at) */
static const uint8_t *mod_shown(int trk, const uint8_t *par, uint8_t *buf, int n)
{
    int any = 0;
    if (!seq.mod_own || !mod_view())
        return par;
    for (int i = 0; i < seq.mod_n; i++) {
        const int tg = seq.mod_tgt[i] >> 9, p = seq.mod_tgt[i] & 511, v = i < NMODL ? mv_snap[i] : LOCK_NONE;
        if (!(seq.mod_own >> i & 1u) || tg != trk || p >= n || v == LOCK_NONE)
            continue;
        if (!any)
            memcpy(buf, par, (size_t)n);
        any = 1;
        buf[p] = (uint8_t)v;
    }
    return any ? buf : par;
}
static int mod_pages(int tgt, uint8_t *out)
{
    static const uint8_t BT[4] = {B_EDIT, B_ENV, B_FX, B_LFO}, MP[4] = {P_MASTER, P_MASTER2, P_MFILT, P_MASTER3};
    uint8_t keep = proj.trk_sel, all[24];
    int n = 0, m = 0;
    if (tgt == MODT_MST)
        for (int i = 0; i < 4; i++)
            all[n++] = MP[i];
    else if (tgt == AUX_FX1 || tgt == AUX_FX2) {
        all[n++] = P_ENGINE;
        all[n++] = P_PLAY;
    } else {
        proj.trk_sel = (uint8_t)tgt;
        for (uint32_t b = 0; b < 4; b++)
            for (uint32_t g = 0; g < NPAGE_BTN; g++)
                if (PAGE_BTN[g].btn == BT[b] && PAGE_BTN[g].first != P_MOD)
                    for (int i = 0; i < group_n((int)g) && n < 24; i++) {
                        int pg = grp_page((int)g, i);
                        if (pg != P_FX1 && pg != P_FX2 && pg != P_THROWS)
                            all[n++] = (uint8_t)pg;
                    }
        proj.trk_sel = keep;
    }
    for (int i = 0; i < n; i++) {
        int any = 0;
        for (int k = 0; k < 4; k++)
            any |= mod_target_ok(tgt, mod_page_param(tgt, all[i], k));
        if (any)
            out[m++] = all[i];
    }
    return m;
}
static int mod_tgt_at(int i)                         /* a target's place in TRACK's choices: T1-T8, FX I, FX II, the
                                                      * master */
{
    i %= NTRK + 3;
    return i < NTRK ? i : i == NTRK ? AUX_FX1 : i == NTRK + 1 ? AUX_FX2 : MODT_MST;
}
static int mod_tgt_place(int tgt) { return tgt == MODT_MST ? NTRK + 2 : tgt == AUX_FX1 ? NTRK : tgt == AUX_FX2 ? NTRK + 1 : tgt; }
static int mod_pick_tgt(void) { return mod_tgt_at(ui.mpick_t); }   /* ADD LANE's track */
/* target (tgt, p)'s page (its place among mod_pages, *pg the page) and knob (0..3), -1 none of them shows it */
static int mod_locate(int tgt, int p, int *pi, int *pg)
{
    uint8_t pl[24];
    const int n = mod_pages(tgt, pl);
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 4; k++)
            if (mod_page_param(tgt, pl[i], k) == p) {
                *pi = i;
                *pg = pl[i];
                return k;
            }
    return -1;
}
/* ADD LANE's target as picked: its parameter, -1 none (*pg: its page) */
static int mod_pick_param(int *pg)
{
    uint8_t pl[24];
    int tgt = mod_pick_tgt(), n = mod_pages(tgt, pl), p;
    *pg = n ? pl[ui.mpick_p % n] : -1;
    if (!n)
        return -1;
    p = mod_page_param(tgt, *pg, ui.mpick_k & 3);
    return mod_target_ok(tgt, p) ? p : -1;
}

/* a length in steps, from quarter steps: "1/2", "1", "1 1/2", "8"; 0: the pattern's note length, "1/2 auto" */
static void quarters_text(int q, char *t)
{
    static const char *const Q[4] = {"", "1/4", "1/2", "3/4"};
    char *e = t;
    *t = 0;
    if (q >= 4) {
        e = num_s((uint32_t)q / 4u, t);
        if (q & 3)
            e = s_cat(e, " ");
    }
    if (q & 3 || !q)
        s_cat(e, q ? Q[q & 3] : "0");
}
static void step_len_text(int len, char *t, int nlen)
{
    if (len) {
        quarters_text(step_len_q(len), t);
        return;
    }
    if (nlen == 25 || nlen == 50 || nlen == 75 || nlen == 100)
        quarters_text(nlen / 25, t);
    else
        s_cat(num_s((uint32_t)nlen, t), "%");
    s_cat(t + s_len(t), " auto");
}
static void cond_text(int c, char *t)
{
    if (!c)
        s_cat(t, "always");
    else if (c < COND_AB)
        s_cat(num_s((uint32_t)c, t), "%");
    else if (c == COND_NFILL)
        s_cat(t, "NOT FILL");
    else if (c >= COND_FILL) {
        t = s_cat(t, c < COND_LAST ? "FILL" : "LAST");
        if ((c - COND_FILL) & 3)
            s_cat(num_s(100u - 25u * (uint32_t)((c - COND_FILL) & 3), s_cat(t, " ")), "%");
    } else {
        int a, b;
        cond_ab(c - COND_AB, &a, &b);
        num_s((uint32_t)b, s_cat(num_s((uint32_t)a, t), ":"));
    }
}
static const char *comp_val_text(int comp, int v, char *t)
{
    int ci = clampi(v, 0, 9);
    switch (comp) {
    case SC_VELOCITY: return str_nth(VEL_VALS, ci);
    case SC_RAMP_UP: case SC_RAMP_DOWN: case SC_RANDOM: return str_nth(RAMP_VALS, ci);
    case SC_PORTAMENTO: return str_nth(PORTA_VALS, ci);
    case SC_BEND: return str_nth(BEND_VALS, ci);
    case SC_TONALITY: return str_nth(TON_VALS, ci);
    case SC_JUMP:                                    /* "to 13", "to 49": a beat (0..3, then 10..21), or a move */
        if (v >= 4 && v <= 9)
            return str_nth(JUMP_MOVES, v - 4);
        num_s((uint32_t)(v < 4 ? v * 4 : (clampi(v, 10, JUMP_LAST) - 6) * 4) + 1u, s_cat(t, "to "));
        return t;
    case SC_SKIP_LOCK: case SC_SKIP_COMP: case SC_SKIP: {   /* "on 4", "not 4", "1st/4" of the cycle */
        int n = (int)SK_N((uint32_t)v), m = (int)SK_MODE((uint32_t)v);
        char *e;
        if (n >= SC_RANDOM_VAL)
            return "random";
        e = s_cat(t, m == 0 ? "on " : m == 1 ? "not " : "1st of ");
        num_s((uint32_t)n + 1u, e);
        return t;
    }
    default:
        if (v >= SC_RANDOM_VAL)
            return "random";
        num_s((uint32_t)v + 1u, t);
        return t;
    }
}
/* ---- a kit's hits: each sound on a step its own chance and tricks (pattern.h LANE_HIT0 lanes into pats.hit) ---- */
static void hit_of_step(const step_t *st, hit_t *h)
{
    h->cond = st->cond;
    h->comp = st->comp;
    h->cval = st->cval;
    h->comp2 = st->comp2;
    h->cval2 = st->cval2;
}
/* sound snd (0..)'s settings on step s of pattern pt, as it plays: its own, or the step's */
static void hit_get(int trk, int pt, int s, int snd, hit_t *h)
{
    const hit_t *o = step_hit(&pats, trk, pt, s, snd);
    if (o)
        *h = *o;
    else
        hit_of_step(pat_st(&pats, &pats.pat[trk][pt], s), h);
}
/* a held step's chance and tricks are the sound shown's, on a kit step it is on; else the step's own (a synth's, an
 * empty kit step's: its jump) */
static int hit_edits(int trk, int s) { return is_drum(trk) && kit_has(pat_st(&pats, tpat(trk), s), ui.dsound % NDRUM + 1); }
static void hit_view(int trk, int s, hit_t *h)   /* what the knobs show for step s */
{
    if (hit_edits(trk, s))
        hit_get(trk, cur_pat(trk), s, ui.dsound % NDRUM, h);
    else
        hit_of_step(pat_st(&pats, tpat(trk), s), h);
}
/* what step s's cell marks: a chance on any of its sounds; the tricks of the sound shown, or of the first with any */
static void hit_marks(int trk, int pt, int s, const step_t *st, hit_t *h)
{
    uint32_t m = is_drum(trk) ? kit_mask(st) : 0u;
    int cond = 0, shown = ui.dsound % NDRUM;
    hit_t o;
    hit_of_step(st, h);
    if (!m)
        return;
    h->comp = h->comp2 = 0;
    if (m >> shown & 1u) {
        hit_get(trk, pt, s, shown, &o);
        h->comp = o.comp, h->cval = o.cval, h->comp2 = o.comp2, h->cval2 = o.cval2;
    }
    for (; m; m &= m - 1u) {
        hit_get(trk, pt, s, __builtin_ctz(m), &o);
        if (!cond)
            cond = o.cond;
        if (!h->comp && !h->comp2)
            h->comp = o.comp, h->cval = o.cval, h->comp2 = o.comp2, h->cval2 = o.cval2;
    }
    h->cond = (uint8_t)cond;          /* the first sound's with one (its mark) */
}
static int hit_same(const hit_t *a, const hit_t *b)
{
    return a->cond == b->cond && a->comp == b->comp && a->cval == b->cval && a->comp2 == b->comp2 && a->cval2 == b->cval2;
}
/* the entries no lane points at (the undo's pattern's lanes count: undoing brings them back) are free again */
static void hits_gc(void)
{
    uint64_t used = 0;
    for (int k = 0; k < NLANE; k++)
        if (pats.lane[k].used && lane_is_hit(pats.lane[k].param))
            for (int i = 0; i < PAGE_STEPS; i++)
                if (pats.lane[k].val[i] < NHIT)
                    used |= 1ull << pats.lane[k].val[i];
    if (undo.valid && undo.kind == U_PAT && undo.nl != 0xFFu)
        for (int k = 0; k < undo.nl && k < UNDO_LANES; k++)
            if (lane_is_hit(undo.u.p.lane[k].param))
                for (int i = 0; i < PAGE_STEPS; i++)
                    if (undo.u.p.lane[k].val[i] < NHIT)
                        used |= 1ull << undo.u.p.lane[k].val[i];
    for (int k = 0; k < NHIT; k++)
        if (!(used >> k & 1u))
            memset(&pats.hit[k], 0, sizeof pats.hit[k]);
}
/* the entry of these settings (an entry once pointed at never changes: the interrupt may be reading it), -1 none left */
static int hit_intern(const hit_t *h)
{
    int k, f = -1;
    for (k = 0; k < NHIT; k++) {
        if (hit_same(&pats.hit[k], h))
            return k;
        if (f < 0 && hit_plain(&pats.hit[k]))
            f = k;
    }
    if (f < 0) {
        hits_gc();
        for (k = 0; k < NHIT && f < 0; k++)
            if (hit_plain(&pats.hit[k]))
                f = k;
    }
    if (f >= 0)
        pats.hit[f] = *h;
    return f;
}
static void lane_drop_empty(int ln)              /* a lane with no step left on it goes (the lanes are few) */
{
    for (int i = 0; i < PAGE_STEPS; i++)
        if (pats.lane[ln].val[i] != LOCK_NONE)
            return;
    lane_clear(pats.lane, ln);
}
enum { HIT_OK, HIT_NO_LANE, HIT_NO_ROOM };
/* sound snd (0..) on step s of pattern pt gets these settings (plain: none of its own). The step's own settings,
 * while it still has any, go to each of its sounds first (as their own), so the others keep playing as they did */
static int hit_put(int trk, int pt, int s, int snd, const hit_t *h)
{
    step_t *st = pat_stw(&pats, &pats.pat[trk][pt], s);
    hit_t sh;
    int ln, k;
    hit_of_step(st, &sh);
    if (!hit_plain(&sh)) {
        uint32_t m = kit_mask(st);
        if ((k = hit_intern(&sh)) < 0)
            return HIT_NO_ROOM;
        for (; m; m &= m - 1u)
            if (!step_hit(&pats, trk, pt, s, __builtin_ctz(m))) {
                if ((ln = lane_alloc(pats.lane, trk, pt, (int)(LANE_HIT0 + (unsigned)__builtin_ctz(m)), s)) < 0)
                    return HIT_NO_LANE;
                pats.lane[ln].val[LV(s)] = (uint8_t)k;
            }
        st->comp = st->comp2 = SC_NONE;           /* (every sound has it now: the step's own goes) */
        st->cval = st->cval2 = 0;
        st->cond = 0;
    }
    ln = lane_find(pats.lane, trk, pt, (int)(LANE_HIT0 + (unsigned)snd), s);
    if (hit_plain(h)) {
        if (ln >= 0) {
            pats.lane[ln].val[LV(s)] = LOCK_NONE;
            lane_drop_empty(ln);
        }
        return HIT_OK;
    }
    if ((k = hit_intern(h)) < 0)
        return HIT_NO_ROOM;
    if (ln < 0 && (ln = lane_alloc(pats.lane, trk, pt, (int)(LANE_HIT0 + (unsigned)snd), s)) < 0)
        return HIT_NO_LANE;
    pats.lane[ln].val[LV(s)] = (uint8_t)k;
    return HIT_OK;
}
static void hit_sound_off(int trk, int pt, int s, int snd)   /* a sound taken off a step: its settings and pitch there go */
{
    for (int i = 0; i < 2; i++) {
        int ln = lane_find(pats.lane, trk, pt, (int)((i ? LANE_TUNE0 : LANE_HIT0) + (unsigned)snd), s);
        if (ln >= 0) {
            pats.lane[ln].val[LV(s)] = LOCK_NONE;
            lane_drop_empty(ln);
        }
    }
}

static void step_knobs(knob_t *k)
{
    const tpat_t *tp = tpat(sel_trk());
    const step_t *st = pat_st(&pats, tp, step_shown(ui.held_first));
    char t[16];
    if (is_drum(sel_trk())) {                         /* a kit: the velocity of the sound shown (its own, or the step's) */
        int own = kit_has(st, ui.dsound % NDRUM + 1) ? step_vel(pats.lane, sel_trk(), cur_pat(sel_trk()),
                                                              step_shown(ui.held_first), ui.dsound % NDRUM) : 0;
        kn(&k[0], "VELOCITY", own ? own : st->vel, 127);
    } else
        kn(&k[0], "VELOCITY", st->vel, 127);
    t[0] = 0;
    step_len_text(st->len, t, tp->nlen);
    kv(&k[1], "LENGTH", t, st->len, step_len_code(tp_len(tp) * 4));
    t[0] = 0;
    {
        hit_t h;
        hit_view(sel_trk(), step_shown(ui.held_first), &h);   /* (a kit: the sound shown's) */
        cond_text(h.cond, t);
    }
    kv(&k[2], "CHANCE", t, 0, 0);
    if (is_drum(sel_trk())) {                         /* the sound shown's pitch (its own, or the step's): semitones */
        int sh = step_shown(ui.held_first), own = kit_has(st, ui.dsound % NDRUM + 1) ?
            step_tune_own(pats.lane, sel_trk(), cur_pat(sel_trk()), sh, ui.dsound % NDRUM) : LOCK_NONE;
        int semi = own != LOCK_NONE ? own - TUNE_0 : step_tune(pats.lane, sel_trk(), cur_pat(sel_trk()), sh);
        char *e = t;
        if (semi > 0)
            e = s_cat(e, "+");
        s_cat(num_i(semi, e), " st");
        kv(&k[3], "PITCH", t, semi + TUNE_MAX, 2 * TUNE_MAX);
    } else {                                          /* the step's (first) note */
        int n = 0;
        for (int i = 0; i < SN && !n; i++)
            n = st->note[i];
        if (n && pl_type(sel_trk()) == PL_RAND)
            s_cat(t, "on");                           /* (a random slot: its pitch is drawn) */
        else if (n)
            note_name(n, t);
        else
            s_cat(t, "-");
        kv(&k[3], "PITCH", t, n, 127);
    }
}
/* HOME + a step held: the strip shows the step's components and their values */
static void comp_knobs(knob_t *k)
{
    hit_t h, *st = &h;                                /* (a kit: the sound shown's) */
    char t[16];
    hit_view(sel_trk(), step_shown(ui.held_first), &h);
    kv(&k[0], "TRICK 1", st->comp ? COMP_NAME[st->comp % NSC] : "-", 0, 0);
    kv(&k[1], "VALUE", st->comp ? comp_val_text(st->comp, st->cval, t) : "-", 0, 0);
    kv(&k[2], "TRICK 2", st->comp2 ? COMP_NAME[st->comp2 % NSC] : "-", 0, 0);
    kv(&k[3], "VALUE", st->comp2 ? comp_val_text(st->comp2, st->cval2, t) : "-", 0, 0);
}
/* the lock editor: a step held + EDIT / ENV / FX / LFO: that page's four, with the lock's value ("-": none) */
static void lock_knobs(knob_t *k)
{
    int trk = sel_trk(), pg = ui.lockpg - 1, step = step_shown(ui.held_first);   /* (lock pages are the track's own) */
    for (int i = 0; i < 4; i++) {
        int p = tp_page_param(pg, i, trk), ln;
        if (p < 0)
            continue;
        ktp(&k[i], trk, p);
        if (!k[i].name)
            continue;
        ln = lane_find(pats.lane, trk, cur_pat(trk), p, step);
        if (ln < 0 || pats.lane[ln].val[LV(step)] == LOCK_NONE)
            kv(&k[i], k[i].name, "-", 0, 0);
        else
            ktp_val(&k[i], trk, p, pats.lane[ln].val[LV(step)]);
    }
}
/* an FX track's effect (its slot 1's), and how the screen names it: "chorus", or "reverb hall" */
static int fx_ef(int trk) { return proj.trk[trk].par[TP_CTYPE] % NEF; }
static int fx_mode(int trk) { return proj.trk[trk].par[TP_S1X1] % NRV; }
static const char *fx_label(int trk)
{
    static char t[2][24];
    static uint8_t at;
    char *o = t[at++ & 1u];
    if (fx_ef(trk) != EF_REVERB)
        return EFX[fx_ef(trk)].name;
    o[0] = 0;
    s_cat(s_cat(s_cat(o, EFX[EF_REVERB].name), " "), RV_NAME[fx_mode(trk)]);
    return o;
}
/* an effect's four knobs, 00..99; the delay's time as a note ("1/8D", or what the line plays: "1/4 as 1/8") and its
 * fine in % */
static char *dl_name(char *o, int d, int h)
{
    o = num_s((uint32_t)FX_DL_NOTE[d] << h, s_cat(o, "1/"));
    if (FX_DL_MARK[d])
        *o++ = FX_DL_MARK[d], *o = 0;
    return o;
}
/* a slot page's knobs: its effect's three as the catalog names them and the mix (a send's: its return, a level as a
 * track's fader); the delay's time as what the line plays ("1/4 as 1/8": too long for it), its repeats at the top
 * "hold" */
static void slot_knobs(knob_t *k, int pg)
{
    uint8_t mp[NTP];
    int trk, q;
    const uint8_t *par = slot_vals(pg, mp, &trk, &q);
    const uint16_t *sl = TP_SLOT[q];
    for (int i = 0; i < 4; i++) {
        int p = sl[i == 3 ? SL_MIX : SL_K1 + i];
        if (trk < 0)
            kpar_val(&k[i], par, p, par[p]);
        else
            ktp(&k[i], trk, p);
    }
    if (trk >= 0 && is_fx(trk))
        k[3].name = "return";
    if (par[sl[SL_EF]] == EF_DELAY) {
        char t[24];
        int v = par[sl[SL_K1]], d = fx_delay_div(v);
        int h = fx_delay_halves(v, par[sl[SL_X1]], seq_tempo(&seq), engine_delay_len(trk, q));
        char *e = dl_name(t, d, h);                  /* (what it plays: the line too short, its time halved, "max") */
        if (h)
            s_cat(e, " capped");
        kv(&k[0], k[0].name, t, d, 0);              /* (a list's knob, as the arp's speed) */
        if (par[sl[SL_K2]] >= 127)                   /* repeats at the top: held (fx_delay_fb 1) */
            kv(&k[1], k[1].name, "hold", 127, 127);
    }
}
static void aux_engine_knobs(knob_t *k, int trk)
{
    const uint8_t *par = proj.trk[trk].par;
    if (trk == AUX_BRAIN) {
        kname(&k[0], BRAIN_KNOB[0], NOTE_NAME, par[TP_E2], 12);
        kname(&k[1], BRAIN_KNOB[1], BS_NAME, par[TP_E3], NBS);
        kname(&k[2], BRAIN_KNOB[2], LINK_NAME, par[TP_E4], 9);
        kname(&k[3], BRAIN_KNOB[3], ONOFF, par[TP_BSNAP] & 1, 2);
    } else if (trk == AUX_PUNCH || trk == AUX_WEAVE) {
        kname(&k[0], "latch", ONOFF, par[TP_E1], 2);
    } else
        slot_knobs(k, fx_pg(trk));
}
/* the MOD page's knobs: KNOB 1 the scene's MOD pattern ("-" none), 2 its length, 3 its scale, 4 the lane's target (its
 * own knob: the value a MOD lane holds now a dot); a step held: KNOB 4 the lane's value there ("-" none) */
static void mod_knobs(knob_t *k)
{
    const int pt = mod_pat_now(), sm = pats.scene_mod[cur_scene()], l = mod_lane_now();
    const modpat_t *mp = &pats.mod[pt];
    if (ui.held) {
        if (l >= 0) {
            const lane_t *L = &pats.lane[l];
            const int tg = lane_mod_tgt(L), v = mod_val_at(pats.lane, l, step_shown(ui.held_first));
            mod_knob_v(&k[3], tg, L->param, v == LOCK_NONE ? mod_val(tg, L->param) : v);
            if (v == LOCK_NONE)
                kv(&k[3], k[3].name, "-", 0, 0);
        }
        return;
    }
    {
        static char pn[6];
        pn[0] = 0;
        num_s((uint32_t)pt + 1u, s_cat(pn, "P"));
        kv(&k[0], "PATTERN", sm ? pn : "-", sm, NPATT);
    }
    if (!sm)                                         /* (none: KNOB 1 alone) */
        return;
    kn(&k[1], "LENGTH", md_len(mp), MOD_STEPS);
    kname(&k[2], "SCALE", TS_NAME, mp->scale, NTS);
    if (l >= 0 && !(seq.rec && playing())) {         /* KNOB 4 sets the lane's value on the step last tapped ("-" none
                                                      * there; "STEP -": none tapped) */
        static char sn[10];
        const lane_t *L = &pats.lane[l];
        const int tg = lane_mod_tgt(L), st = mod_tap_step(l), v = st < 0 ? LOCK_NONE : mod_val_at(pats.lane, l, st);
        mod_knob_v(&k[3], tg, L->param, v == LOCK_NONE ? mod_val(tg, L->param) : v);
        sn[0] = 0;
        if (st < 0)
            s_cat(sn, "STEP -");
        else
            num_s((uint32_t)st + 1u, s_cat(sn, "STEP "));
        k[3].name = sn;
        if (v == LOCK_NONE)
            kv(&k[3], sn, "-", 0, 0);
    } else if (l >= 0) {                             /* REC while playing: the target's own, written as it turns */
        const lane_t *L = &pats.lane[l];
        const int tg = lane_mod_tgt(L);
        mod_knob_v(&k[3], tg, L->param, mod_val(tg, L->param));
        if (mod_view())                              /* MOD VIEW: the value playing, the knob's own a tick */
            kmod(&k[3], tg, L->param);
        else if (tg != MODT_MST && k[3].max > 0) {   /* the MOD lane's value now: a dot on its bar */
            int lv = engine_live(tg, L->param);
            if (lv >= 0)
                k[3].live = clampi(lv - mod_lo(tg, L->param), 0, k[3].max);
        }
    }
}
static char *morph_pct(char *b) { return s_cat(num_s(seq.morph & 0xFFu, b), "%"); }
static void morph_view(knob_t *k)                    /* HOME held on Arrange and Song: K3 is the scene morph */
{
    char m[8];
    morph_pct(m);
    kv(k, "MORPH", m, seq.morph & 0xFFu, 100);
}
/* the Slices page's: the slice selected, its start as a time in the sample and as a fraction of it (of 65,536: what FINE
 * turns), the zoom */
static const char SL_NAME[] = "slice";           /* (the screen reader says the count after it: sp_knob) */
static void sl_knobs(knob_t *k)
{
    static const char *const NM[4] = {SL_NAME, "start", "fine", "zoom"};
    char t[16], *e;
    sl_t v;
    if (!sl_now(&v)) {
        for (int i = 0; i < 4; i++)
            kv(&k[i], NM[i], "-", 0, 0);
        return;
    }
    kn(&k[0], NM[0], v.k + 1, 0);
    k[0].num = v.k;
    k[0].max = v.n - 1;
    if (v.k || v.n < (int)SMP_NCUT) {
        uint32_t f = smp_cut_at(v.pt, 65536u, v.n, v.k);
        uint32_t ms = smp_cut_at(v.pt, v.s->n, v.n, v.k) * 1000u / v.s->rate;   /* (SMP_NMAX * 1000 fits) */
        e = num_s(ms / 1000u, t);
        *e++ = '.';                                  /* (four digits; large type three: one line with its unit) */
        for (uint32_t q = 100u, i = ms < 10000u ? LY(3, 2) : ms < 100000u ? LY(2, 1) : 1; i--; q /= 10u)
            *e++ = (char)('0' + ms / q % 10u);
        s_cat(e, " s");
        kv(&k[1], NM[1], t, (int32_t)(f >> 8), 255);
        kn(&k[2], NM[2], (int32_t)f, 0);
    } else {
        kv(&k[1], NM[1], "fixed", 0, 0);
        kv(&k[2], NM[2], "fixed", 0, 0);
    }
    num_s(1u << ui.sl_zoom, s_cat(t, "x"));
    kv(&k[3], NM[3], t, ui.sl_zoom, SL_ZOOM);
}
static void page_knobs(knob_t *k)
{
    int trk = sel_trk(), p = ui.page;
    tpat_t *tp = tpat(trk);
    char t[16];
    memset(k, 0, 4 * sizeof k[0]);
    for (int i = 0; i < 4; i++)
        k[i].live = -1;
    if (rec_settings()) {                            /* REC held: the record settings */
        static const char *const CIN[NCIN] = {"off", "1 bar", "2 bars", "first note"};
        static const char *const MODE[4] = {"auto", "overdub", "replace", "extend"};
        kname(&k[0], "CLICK", METRO_NAME, proj.metronome, 3);
        kname(&k[1], "COUNT", CIN, proj.rsv[0] < NCIN ? proj.rsv[0] : 0, NCIN);
        if (is_seqt(trk))
            kn(&k[2], "QUANT", tp->quant, 100);
        kname(&k[3], "MODE", MODE, rec_mode(), 4);
        return;
    }
    if (ui.lockpg) {
        lock_knobs(k);
        return;
    }
    if (p == P_MOD) {
        mod_knobs(k);
        return;
    }
    if (steps_page(p) && ui.trickpg && is_seqt(trk)) {
        comp_knobs(k);
        return;
    }
    if (steps_page(p) && ui.held && is_seqt(trk)) {
        step_knobs(k);
        return;
    }
    if (sl_page()) {
        sl_knobs(k);
        return;
    }
    if (trk == AUX_BRAIN && p == P_SUB) {            /* the Follow page: the track whose notes set the chords */
        kname_m(&k[0], "FOLLOW", LINK_NAME, proj.trk[AUX_BRAIN].par[TP_E1], 9);
        return;
    }
    switch (p) {
    case P_ARRANGE:
        tempo_text(t);
        kv(&k[0], "TEMPO", t, (int)proj.tempo_x10 / 10 - 40, 180);
        kname(&k[1], "GROOVE", GR_NAME, proj.groove, NGROOVE);
        if (mod_sel()) {                             /* the MOD track: its pattern in this scene ("-" none) */
            static char mpn[6];
            const int m = pats.scene_mod[cur_scene()];
            mpn[0] = 0;
            num_s((uint32_t)m, s_cat(mpn, "P"));
            kv(&k[3], "MOD PAT", m ? mpn : "-", m, NPATT);
        } else if (is_seqt(trk)) {
            static char pn[12];                      /* the track's pattern in this scene ("T2 PAT"; cued: "1>2";
                                                      * THROW's name too long for a knob: "PATTERN") */
            kn(&k[2], "AMOUNT", tp->groove, 0);
            pn[0] = 0;
            if (s_len(TRACK_NAME[trk]) > 3)      /* (COND PAT did not fit: the chip names the track) */
                s_cat(pn, "PATTERN");
            else
                s_cat(s_cat(pn, TRACK_NAME[trk]), " PAT");
            if (!kcued(&k[3], pn, trk))
                kn(&k[3], pn, cur_pat(trk) + 1, NPATT);
        }
        if (home_held())
            morph_view(&k[2]);
        break;
    case P_SONG: {
        const song_t *sg = &pats.song;
        int cur = ui.name_slot < sg->len ? ui.name_slot : sg->len;
        kn(&k[0], "SLOT", cur + 1, NSONG);
        if (cur < sg->len) {
            kn(&k[1], "SCENE", sg->slot[cur].scene + 1, NSCENE);
            kn(&k[2], "BARS", sg->slot[cur].rep, SONG_BARS);
        } else {
            kv(&k[1], "SCENE", "-", 0, 0);
            kv(&k[2], "BARS", "-", 0, 0);
        }
        kv(&k[3], "AT END", sg->loop ? "loop" : "stop", 0, 0);
        if (home_held())
            morph_view(&k[2]);
        break;
    }
    case P_STEPS:
        if (trk == AUX_WEAVE) {                      /* its pattern (the scene's) and length; a step held: the step's */
            const wvpat_t *wp = &pats.weave[pats.scene[cur_scene()].weave % NPATT];
            kn(&k[0], "PATTERN", pats.scene[cur_scene()].weave % NPATT + 1, NPATT);
            if (ui.wv_step < WV_NSTEP)
                kn(&k[1], "STEP LEN", wp->st[ui.wv_step].len ? wp->st[ui.wv_step].len : 1, WV_NSTEP);
            else
                kn(&k[1], "LENGTH", wp->len, WV_NSTEP);
            break;
        }
        if (!is_seqt(trk))
            break;
        if (!kcued(&k[0], "NEXT", trk))
            kn(&k[0], "PATTERN", cur_pat(trk) + 1, NPATT);
        kn(&k[1], "LENGTH", tp_len(tp), NSTEP);
        kname(&k[2], "SCALE", TS_NAME, tp->scale, NTS);
        kn(&k[3], "GROOVE", tp->groove, 0);
        break;
    case P_BAR:
        if (!is_seqt(trk))
            break;
        kn(&k[0], "QUANT", tp->quant, 100);
        kpct(&k[1], "GATE", tp->nlen);       /* (the note length of steps with none of their own) */
        kn(&k[2], "GROOVE", tp->groove, 0);
        kn(&k[3], "SHAPE", tp->shape, 100);
        break;
    case P_ENGINE:
        if (is_aux(trk))
            aux_engine_knobs(k, trk);
        else
            for (int i = 0; i < 4; i++)
                ktp(&k[i], trk, tp_page_param(p, i, trk));
        break;
    case P_FX1: case P_FX2: case P_CHARACTER: case P_INSERT: case P_MASTER2:   /* a slot (its effect: PRESETS, SEL) */
        slot_knobs(k, p);
        break;
    case P_SENDS: {                                  /* the instrument's sends (a kit's: the key's), pan and level */
        int it = inst_trk();
        ktp(&k[0], it, is_drum(it) ? TP_DRUM(ui.dsound % DL_NSOUND, DP_SEND1) : TP_SEND1);
        ktp(&k[1], it, is_drum(it) ? TP_DRUM(ui.dsound % DL_NSOUND, DP_SEND2) : TP_SEND2);
        ktp(&k[2], it, TP_PAN);
        ktp(&k[3], it, TP_LEVEL);
        k[0].name = "fx I";
        k[1].name = "fx II";
        break;
    }
    case P_PLAY:
        if (is_fx(trk)) {
            const uint8_t *par = proj.trk[trk].par;
            kn(&k[0], "LOW CUT", par[TP_FENV], 127);
            kn(&k[1], "HIGH CUT", par[TP_CUT], 127);
            if (trk == AUX_FX1)
                kn(&k[2], "SEND TO FX II", par[TP_SEND2], 127);
        } else if (!is_aux(trk))
            for (int i = 0; i < 4; i++)
                ktp(&k[i], trk, tp_page_param(p, i, trk));
        break;
    case P_WEAVE: {                                  /* the track's weave: the track and pattern woven in, the rule */
        int f = wv_from(trk);
        static char wt[8];
        kv(&k[0], "FROM", f ? TRACK_NAME[f - 1] : "off", f, NSEQT);
        num_s((uint32_t)wv_pat(trk) + 1u, s_cat(wt, "P"));
        kv(&k[1], "PATTERN", f ? wt : "-", wv_pat(trk), NPATT - 1);
        kname(&k[2], "KEEP", WEAVE_NAME, wv_rule(trk), NWV);
        if (f) {
            static const char *const PLAYS[2] = {"always", "on WEAVE"};
            kname(&k[3], "PLAYS", PLAYS, wv_cued(trk), 2);
        }
        break;
    }
    case P_THROWS: {
        static const char *const LATCH[2] = {"off", "on"};
        int lat = pats.glitch.mode == GLM_LAB ? (pats.glitch.latch & 1u) : (proj.trk[AUX_PUNCH].par[TP_E1] & 1u);
        kname(&k[0], "LATCH", LATCH, lat, 2);
        kname_m(&k[1], "MODE", GLM_N, pats.glitch.mode, NGLM);
        if (pats.glitch.mode == GLM_LAB) {
            kname_m(&k[2], "TARGET", GLT_N, pats.glitch.target, NGLT);
            kn(&k[3], "DEPTH", pats.glitch.intensity, 127);
        }
        break;
    }
    case P_MIX:
        if (is_fx(trk))
            ktp(&k[3], trk, TP_CMIX);
        else if (!is_aux(trk)) {                     /* (the conductor and the throws: no sound, no knobs; a kit's
                                                      * sends are its keys': FX, Sends) */
            if (!is_drum(trk)) {
                ktp(&k[0], trk, TP_SEND1);
                ktp(&k[1], trk, TP_SEND2);
            }
            ktp(&k[2], trk, TP_PAN);
            ktp(&k[3], trk, TP_LEVEL);
            k[0].name = "FX I";
            k[1].name = "FX II";
        }
        break;
    case P_MASTER: case P_MFILT: case P_MASTER3:
        for (int i = 0; i < 4; i++) {
            int m = mst_m(p, i);
            if (mfilt_k(m) >= 0)                     /* drums LP 5.8 kHz, melodic off, mix HP 120 Hz */
                mfilt_knob(&k[i], m, proj.master[m]);
            else if (m == MS_PUMP) {
                char t[12];
                pump_text(proj.master[m], t);
                kv(&k[i], MS_NAME[m], t, proj.master[m], 127);
            } else
                kn(&k[i], MS_NAME[m], proj.master[m], 127);
        }
        break;
    case P_GLFO: {                                   /* the shared LFO (synth.h GS_*, GD_*): the conductor's slots */
        const uint8_t *g = proj.trk[AUX_BRAIN].par;
        static char rt[12];
        glfo_rate_text(g[TP_LSPEED], rt);
        kname_m(&k[0], "SHAPE", GLFO_SHAPE, g[TP_LTYPE], NGS + 1);
        kv(&k[1], "RATE", rt, g[TP_LSPEED], 127);
        kn(&k[2], "AMOUNT", (int)g[TP_LAMT] - 64, 0);
        kname_m(&k[3], "TARGET", GLFO_DEST, g[TP_LDEST], NGD);
        break;
    }
    case P_SETUP:
        kname(&k[0], "LIGHTS", LIGHTS_NAME, proj.lights, 3);
        kname(&k[1], "CLOCK", CLOCK_NAME, CLOCK_POS[proj.clock % SEQ_NCLK], SEQ_NCLK);
        kname(&k[2], "NOTES", ONOFF, proj.send_notes != 0, 2);
        kv(&k[3], "THEME", THEME_OF_PROJ()->name, 0, 0);
        break;
    case P_STATUS:
        kv(&k[0], "CORES", proj.one_core ? "one" : "two", 0, 0);
        break;
    case P_GARDEN: {
        int pk = gen_pocket_val(GEN_POCKET(pats.gen));
        kn(&k[0], "ENERGY", pats.gen.energy, 127);
        k[0].ctr = 1;
        kn(&k[1], "POCKET", pk, 127);
        k[1].ctr = 1;
        kname_m(&k[2], "CHORDS", GEN_PROG_N, pats.gen.prog, NPROG);
        kn(&k[3], "BLOOM", pats.gen.bloom, 127);
        break;
    }
    case P_GEN:
        if (!is_aux(trk)) {
            const gen_trk_t *g = &pats.gen.trk[trk];
            char t1[16], t2[16];
            kname_m(&k[0], "MODE", GEN_MODE_N, g->mode, NGEN_MODE);
            if (g->mode == GEN_SEED) {
                kname_m(&k[1], "ROLE", GEN_ROLE_N, g->p1, NGEN_ROLE);
                kpct(&k[2], "DENS", g->p2);
                kname_m(&k[3], "PHRASE", GEN_PHRASE_N, g->p3, NGEN_PHRASE);
            } else if (g->mode == GEN_TURING) {
                kn(&k[1], "LEN", g->p1, 32);
                if (g->p2 == 64)
                    s_cat(t2, "lock");
                else if (g->p2 > 64)
                    s_cat(num_s((uint32_t)((g->p2 - 64) * 100 / 63), s_cat(t2, "+")), "%");
                else
                    num_s((uint32_t)((64 - g->p2) * 100 / 64), s_cat(t2, "mir "));
                kv(&k[2], "MUTATE", t2, g->p2, 127);
                k[2].ctr = 1;
                s_cat(num_s(g->p3, t1), " oct");
                kv(&k[3], "RANGE", t1, g->p3 - 1, 2);
            } else if (g->mode == GEN_EUCLID) {
                kn(&k[1], "HITS", g->p1, g->p2 ? g->p2 : 16);
                kn(&k[2], "STEPS", g->p2, 32);
                kn(&k[3], "ROT", g->p3, g->p2 > 1 ? g->p2 - 1 : 1);
            } else if (g->mode == GEN_CONTOUR) {
                kname_m(&k[1], "SHAPE", GEN_CONTOUR_N, g->p1, NGEN_CONTOUR);
                kpct(&k[2], "DENS", g->p2);
                kpct(&k[3], "GRAV", g->p3);
            }
        }
        break;
    case P_GEN2:
        if (!is_aux(trk)) {
            const gen_trk_t *g = &pats.gen.trk[trk];
            static const char *const DRIFT_N[4] = {"off", "2 bar", "4 bar", "8 bar"};
            if (g->mode == GEN_TURING) {
                kpct(&k[0], "GRAV", g->p4);
            } else if (g->mode == GEN_EUCLID) {
                kname(&k[0], "DRIFT", DRIFT_N, g->p4 & 3, 4);
            } else if (g->mode == GEN_CONTOUR) {
                kpct(&k[0], "SYNCOP", g->p4);
            } else {
                kn(&k[0], "SEED", g->seed, 127);
            }
            kname_m(&k[1], "TIMBRE", GEN_TIMBRE_N, g->timbre, NGEN_TIMBRE);
            kn(&k[2], "DEPTH", g->tamt, 127);
            kn(&k[3], "ACCENT", g->accent, 127);
        }
        break;
    case P_CHORD: {
        const chord_cfg_t *c = &pats.chord;
        kname_m(&k[0], "SPLIT", CS_MODE_N, c->on, NCS_MODE);
        kname_m(&k[1], "BANK", CBANK_N, c->bank, NCBANK);
        kname_m(&k[2], "VOICING", CCOMPLEX_N, c->complex, NCCOMPLEX);
        kname_m(&k[3], "PERFORM", CPERFORM_N, c->perform, NCPERFORM);
        break;
    }
    case P_CHORD2: {
        static const char *const VL_N[2] = {"root", "smooth"};
        const chord_cfg_t *c = &pats.chord;
        kname(&k[0], "V-LEAD", VL_N, c->vlead & 1u, 2);
        kname_m(&k[1], "L-NBR", CNBR_N, c->l_nbr, NCNBR);
        kname_m(&k[2], "CH TRK", TRACK_NAME, c->ch_trk, NTRK);
        kname_m(&k[3], "MEL TRK", TRACK_NAME, c->mel_trk, NTRK);
        break;
    }
    default:                                         /* the sound pages: every knob through tp_info_par */
        if (!is_aux(trk))
            for (int i = 0; i < 4; i++)
                ktp(&k[i], trk, tp_page_param(p, i, trk));
        if (p == P_PLAY2 && grp_knob(trk))           /* KNOB 1: the track's group (trk_drums) */
            kv(&k[0], "GROUP", trk_drums(trk) ? "drums" : "melodic", trk_drums(trk), 1);
        if (p == P_PLAYERS3 && pl_type(trk) == PL_ARP)   /* KNOB 2: the arp's keys (arp_chords) */
            kv(&k[1], "KEYS", arp_chords(trk) ? "chords" : "notes", arp_chords(trk), 1);
        break;
    }
    if (seq.mod_own && mod_view())                   /* MOD VIEW: a knob a MOD lane holds shows the value playing */
        for (int i = 0, tg; i < 4; i++) {
            int q = knob_target(i, &tg);
            if (q >= 0)
                kmod(&k[i], tg, q);
        }
}
static int knobs_shown(void)
{
    knob_t k[4];
    page_knobs(k);
    return k[0].name || k[1].name || k[2].name || k[3].name;
}
/* a knob in large type (72 px): its name in lower case at 18 px (two words too wide: a line each at 15; one word too
 * wide: 15), its value at 31 (a number with a unit: the unit at 15 after it; a word too wide: 23, then two lines, then
 * 18), the bar at the foot */
#define KL_LW 55                                     /* large type: a knob's label (with 2 px to spare), its value */
#define KL_VW 50                                     /* (no separators: the knobs 58 px apart, the gaps between them) */
static void knob_tick(const knob_t *k, int32_t x, int32_t w, int32_t y)   /* MOD VIEW's tick across a knob's bar (its top y, the
                                                                         * track x and w wide): where an LFO has it */
{
    int32_t tx, ty = y * 16 + 48;
    if (!k->mod)
        return;
    tx = x * 16 + 16 + w * 16 * (k->mod - 1) / k->max;
    vec_pill(tx, ty - 48, tx, ty + 48, 40, 0, K_PANEL);
    vec_pill(tx, ty - 56, tx, ty + 56, 20, 0, K_TEXT);
}
/* a lock's or a motion's value now (live, of max) on a knob's bar (its top y, x and w wide): a dot over a gap in the bar */
static void knob_live(int32_t x, int32_t y, int32_t w, int32_t live, int32_t max)
{
    int32_t lx = (x + 3) * 16 + (w - 6) * 16 * live / max, ly = y * 16 + 48;
    vec_pill(lx, ly - 16, lx, ly + 16, 56, 0, K_BG);
    vec_pill(lx, ly - 16, lx, ly + 16, 40, 0, K_REC);
}
static void knob_bar(int32_t x, int32_t y, int32_t w, float fill, uint16_t c, int ctr);
static void knob_large(int32_t cx, const knob_t *k, uint32_t hs, uint16_t vc, float fill)
{
    char nm[24], a[24];
    uint16_t lc = col_mix(K_DIM, K_TEXT, hs);
    const char *v = k->val;
    uint32_t i, sp;
    int32_t w;
    for (i = 0; k->name[i] && i < sizeof nm - 1u; i++)
        nm[i] = (char)(k->name[i] >= 'A' && k->name[i] <= 'Z' ? k->name[i] + 32 : k->name[i]);
    nm[i] = 0;
    if (i > 2 && nm[i - 1] == '%' && nm[i - 2] == ' ' && text_w(&FONT_XS, nm) > KL_LW - 2)
        nm[i - 2] = 0;                               /* ("new beat": the value says the %) */
    if (text_w(&FONT_XS, nm) > KL_LW - 2 && s_len(nm) > 4) {   /* a few pixels too wide: the letters 1 px closer */
        soundplant_track = 1;
        if (text_w(&FONT_XS, nm) > KL_LW - 2)
            soundplant_track = 0;
    }
    if (text_w(&FONT_XS, nm) <= KL_LW - 2) {
        text_c(cx, cap_y(1, 22, &FONT_XS), &FONT_XS, nm, lc);
        soundplant_track = 0;
    }
    else if (nm[sp = (uint32_t)s_find_sp(nm)]) {
        nm[sp] = 0;
        text_c(cx, 0, &LFONT_S, nm, lc);
        text_c(cx, 12, &LFONT_S, nm + sp + 1, lc);
    } else
        text_fit(cx - (text_w(&LFONT_S, nm) < KL_LW ? text_w(&LFONT_S, nm) : KL_LW) / 2, cap_y(1, 22, &LFONT_S), &LFONT_S,
                 nm, KL_LW, lc);
    sp = (uint32_t)s_find_sp(v);
    for (i = 0; i < sp && i < sizeof a - 1u; i++)
        a[i] = v[i];
    a[i] = 0;
    if (text_w(&FONT_M, v) <= KL_VW)
        text_c(cx, cap_y(26, 34, &FONT_M), &FONT_M, v, vc);
    else if (v[sp] && v[sp + 1] >= 'A' && s_len(v + sp + 1) <= 3 && (a[0] <= '9' || a[0] == '-' || a[0] == '+') &&
             text_w(&LFONT_M, a) + 2 + text_w(&LFONT_XS, v + sp + 1) - (int32_t)s_len(a) + 1 <= KL_VW) {
        /* a number and its unit (331 ms, 2.9 kHz: three letters at most): the number at 31 with the unit at 15, or
         * at 23 with the unit at 12 */
        int big = text_w(&FONT_M, a) + 3 + text_w(&LFONT_S, v + sp + 1) <= KL_VW;
        const felucca_font_t *f = big ? &FONT_M : &LFONT_M, *u = big ? &LFONT_S : &LFONT_XS;
        int32_t x, y = cap_y(26, 34, f), gap = big ? 3 : 2;
        if (!big && text_w(f, a) + gap + text_w(u, v + sp + 1) > KL_VW)
            soundplant_track = 1;                          /* (a pixel or two over: the digits 1 px closer) */
        w = text_w(f, a) + gap + text_w(u, v + sp + 1);
        x = cv_text(cx - w / 2, y, f, a, vc) + gap;
        soundplant_track = 0;
        cv_text(x, y + f->h - u->h - (big ? 3 : 2), u, v + sp + 1, K_DIM);
    } else if (text_w(&LFONT_M, v) <= KL_VW)
        text_c(cx, cap_y(26, 34, &LFONT_M), &LFONT_M, v, vc);
    else if (v[sp]) {                                /* two words: two lines */
        text_fit(cx - (text_w(&FONT_XS, a) < KL_VW ? text_w(&FONT_XS, a) : KL_VW) / 2, 25, &FONT_XS, a, KL_VW, vc);
        text_fit(cx - (text_w(&FONT_XS, v + sp + 1) < KL_VW ? text_w(&FONT_XS, v + sp + 1) : KL_VW) / 2, 42, &FONT_XS,
                 v + sp + 1, KL_VW, vc);
    } else if (text_w(&FONT_XS, v) <= KL_VW)
        text_c(cx, cap_y(26, 34, &FONT_XS), &FONT_XS, v, vc);
    else {                                           /* (15 px; a pixel or two over: the letters 1 px closer) */
        soundplant_track = text_w(&LFONT_S, v) > KL_VW;
        text_fit(cx - (text_w(&LFONT_S, v) < KL_VW ? text_w(&LFONT_S, v) : KL_VW) / 2, cap_y(26, 34, &LFONT_S), &LFONT_S,
                 v, KL_VW, vc);
        soundplant_track = 0;
    }
    if (k->max > 0) {
        knob_bar(cx - 24, 62, 48, fill, col_mix(K_NOW, K_SEL, hs), k->ctr);
        if (k->live >= 0)
            knob_live(cx - 24, 62, 48, k->live, k->max);
        knob_tick(k, cx - 24, 46, 62);
    }
}
/* a knob's bar: its track and the fill up to where the mover has got (round-capped lines; the fill ends between pixels) and,
 * in a theme with glow, a soft light at the fill's head. ctr: the fill runs from the centre to the value, a mark at the
 * centre itself */
#define KB_T 20                                      /* the track's radius, the fill's: 1/16 px */
#define KB_F 28
static void knob_bar(int32_t x, int32_t y, int32_t w, float fill, uint16_t c, int ctr)
{
    int32_t f = mv16(fill), x0 = x * 16, cy = y * 16 + 48, lo = 0, hi, head;
    vec_pill(x0 + KB_T, cy, x0 + w * 16 - KB_T, cy, KB_T, 0, col_mix(K_LINE, K_FAINT, 6));
    if (ctr) {
        const int32_t m = w * 8;                     /* the centre, in 1/16 px */
        vec_pill(x0 + m, cy - 48, x0 + m, cy + 48, 8, 0, K_DIM);
        if (f < m - 2 * KB_F)
            lo = f, hi = m, head = f + KB_F;
        else if (f > m + 2 * KB_F)
            lo = m, hi = f, head = f - KB_F;
        else
            lo = m - KB_F, hi = m + KB_F, head = m;
    } else {
        if (f <= 0)
            return;
        hi = f < 2 * KB_F ? 2 * KB_F : f;
        head = hi - KB_F;
    }
    vec_pill(x0 + lo + KB_F, cy, x0 + hi - KB_F, cy, KB_F, 0, c);
    vec_disc(x0 + head, cy, 40, c, 32, 0);
    if (theme->glow)
        for (int i = 0; i < 2; i++)
            vec_disc(x0 + head, cy, 104 - i * 48, c, 4u + 5u * (unsigned)i, 1);
}
#define TOUCH_FADE_MS 250u                            /* a knob last turned: lit for TOUCH_LIT_MS, the last of it a fade */
/* The strings between the knobs: turning one plucks the dividers either side of it, in opposite ways. Each rings as its
 * fundamental, KS_AMP px at KS_HZ, dying with a time constant of KS_TAU ms: at rest, straight, in about half a second.
 * A held turn plucks it again at every click, so it shivers while the knob moves. */
#define KS_AMP 2.5f
#define KS_HZ 7.0f
#define KS_TAU 120.0f
#define KS_SEG 8
static void knob_string(int32_t x, int32_t bend, uint32_t tint)   /* bend in 1/16 px, 0: straight */
{
    float xs = (float)x, d = (float)bend * (1.0f / 16.0f), y0 = 10.0f, len = (float)(KNB_H - 22);
    if (!bend) {
        cv_rect(x, 10, 1, KNB_H - 22, K_LINE);
        return;
    }
    for (int k = 0; k < KS_SEG; k++) {
        float s0 = (float)k / (float)KS_SEG, s1 = (float)(k + 1) / (float)KS_SEG;
        cv_linef(xs + d * fm_sin_turns(s0 * 0.5f), y0 + s0 * len, xs + d * fm_sin_turns(s1 * 0.5f), y0 + s1 * len,
                 col_mix(K_LINE, K_DIM, tint), 1.0f);
    }
}
DRAW_FN void draw_knobs(void)
{
    static mover_t mv[4];
    knob_t k[4];
    float fill[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    uint32_t h = hash_u(2166136261u, ui.page | (uint32_t)ui.touched << 8), i, hs[4] = {0, 0, 0, 0}, kt = 0;
    uint32_t left = ui.touch_until > an.now ? ui.touch_until - an.now : 0u;
    int32_t kd[4] = {0, 0, 0, 0};                    /* the dividers' (1 .. 3) bend, in 1/16 px */
    int32_t bwid = LARGE ? 48 : 44;
    page_knobs(k);
    for (i = 0; i < 4; i++) {
        h = hash_s(h, k[i].val);
        h = hash_s(h, k[i].name);
        h = hash_u(h, (uint32_t)k[i].num << 8 | (uint32_t)(k[i].name != 0) | (uint32_t)(k[i].live + 1) << 20);
        if (k[i].mod)
            h = hash_u(h, (uint32_t)k[i].mod);
        if (k[i].name && k[i].max > 0) {
            fill[i] = mv_to(&mv[i], 1u, (float)(bwid * k[i].num / k[i].max), W_SNAP);
            h = hash_u(h, (uint32_t)mv16(fill[i]));
        }
        if (left && ui.touched == (int)i)
            hs[i] = an.still || left >= TOUCH_FADE_MS ? 16u : left * 16u / TOUCH_FADE_MS;
        h = hash_u(h, hs[i]);
    }
    h = hash_u(h, (uint32_t)ui.lockpg);
    if (!LARGE && !an.still && left && ui.touched >= 0) {   /* the dividers' bend now (large type draws none) */
        float age = (float)(int32_t)(TOUCH_LIT_MS - left);
        int32_t bend = (int32_t)(ring_at(age, KS_AMP, KS_HZ, KS_TAU) * 16.0f);
        if (bend) {
            kt = (uint32_t)(10.0f * fm_expf(-age / KS_TAU));
            if (ui.touched >= 1)
                kd[ui.touched] = bend;
            if (ui.touched <= 2)
                kd[ui.touched + 1] = -bend;
            h = hash_u(hash_u(h, (uint32_t)bend), kt);
        }
    }
    if (h == ui.sig[2])
        return;
    ui.sig[2] = h;
    pfx_knobs();
    for (pic_begin(KNB_Y, KNB_H, K_BG); pic_next(); pic_send()) {
        if (!(k[0].name || k[1].name || k[2].name || k[3].name))
            continue;
        glass(4, 0, 232, KNB_H - 2, 6);
        for (i = 0; i < 4; i++) {
            int32_t x = (int32_t)i * 60, cx = LARGE ? 33 + (int32_t)i * 58 : x + 30, nw;   /* (large: 58 apart in the panel) */
            int lock = ui.lockpg && !s_eq(k[i].val, "-");
            uint16_t vc = hs[i] ? K_SEL : lock ? K_REC : K_TEXT, lc = col_mix(K_DIM, K_TEXT, hs[i]);
            if (i && !LARGE)                             /* (large type: the gaps alone) */
                knob_string(x, kd[i], kt);
            if (!k[i].name)
                continue;
            if (LARGE) {
                knob_large(cx, &k[i], hs[i], vc, fill[i]);
                continue;
            }
            nw = text_w(&FONT_XS, k[i].name);
            if (nw > 46)
                nw = 46;
            text_fit(cx - nw / 2, 0, &FONT_XS, k[i].name, 46, lc);
            if (upper_only(k[i].val) && text_w(&FONT_M, k[i].val) <= 48)   /* (48 px: clear of the panel's sides) */
                text_c(cx, cap_y(12, 28, &FONT_M), &FONT_M, k[i].val, vc);
            else if (text_w(&FONT_B, k[i].val) <= 48)
                text_c(cx, cap_y(12, 28, &FONT_B), &FONT_B, k[i].val, vc);
            else if (text_w(&FONT_XS, k[i].val) <= 48)
                text_c(cx, cap_y(12, 28, &FONT_XS), &FONT_XS, k[i].val, vc);
            else if (k[i].val[s_find_sp(k[i].val)] || s_find_c(k[i].val, '-')) {   /* two words: two lines ("ramp" / "down"; "ping-" / "pong") */
                char a[24];
                const char *sp = k[i].val + s_find_sp(k[i].val);
                if (!*sp)
                    sp = k[i].val + s_find_c(k[i].val, '-');
                uint32_t n = (uint32_t)(sp - k[i].val) + (*sp == '-');
                n = n < sizeof a - 1u ? n : sizeof a - 1u;
                for (uint32_t j = 0; j < n; j++)
                    a[j] = k[i].val[j];
                a[n] = 0;
                text_fit(cx - (text_w(&FONT_XS, a) < 48 ? text_w(&FONT_XS, a) : 48) / 2, 11, &FONT_XS, a, 48, vc);
                text_fit(cx - (text_w(&FONT_XS, sp + 1) < 48 ? text_w(&FONT_XS, sp + 1) : 48) / 2, 24, &FONT_XS, sp + 1, 48, vc);
            } else
                text_fit(cx - 24, cap_y(12, 28, &FONT_XS), &FONT_XS, k[i].val, 48, vc);
            if (k[i].max > 0) {
                knob_bar(cx - 22, 41, 44, fill[i], col_mix(K_NOW, K_SEL, hs[i]), k[i].ctr);
                if (k[i].live >= 0)                      /* a lock or a motion holds it now: where, a dot on the bar */
                    knob_live(cx - 22, 41, 44, k[i].live, k[i].max);
                knob_tick(&k[i], cx - 22, 42, 41);       /* an LFO moves it: where it is now, a tick across the bar */
            }
        }
    }
}

/* ------------------------------------------------- tag, footer, cards --- */
static void track_crumb(char *t)
{
    static const char *const FL_CRUMB[NFL_TYPE] = {
        "analog", "303", "wt", "fm", "chord", "modal", "sample", "slice", "grain"
    };
    int trk = sel_trk();
    char *e = s_cat(t, TRACK_NAME[trk]);
    if (!is_aux(trk)) {
        const uint8_t *p = proj.trk[trk].par;
        e = s_cat(e, " ");
        e = s_cat(e, p[TP_ENGINE] == EG_FLORA ? FL_CRUMB[flora_type_id(p)] : EG_NAME[p[TP_ENGINE] % NENGINE]);
    }
    if (is_seqt(trk)) {
        e = num_s((uint32_t)cur_pat(trk) + 1u, s_cat(e, ">P"));
        if (playing() && seq.pcue[trk] < NPATT && seq.pcue[trk] != cur_pat(trk))   /* cued: it comes at the bar */
            e = num_s((uint32_t)seq.pcue[trk] + 1u, s_cat(e, ">next P"));
        if (seq.wv_always >> trk & 1u)               /* its weave plays (PLAYS always): not all it plays is in its steps */
            e = trk_pat(s_cat(e, ">woven "), wv_from(trk) - 1, wv_pat(trk));
    }
    num_s((uint32_t)cur_scene() + 1u, s_cat(e, ">S"));
}
static void page_tag(char *t)
{
    char *e;
    *t = 0;
    if (ui.page == P_MOD) {                          /* MOD>P2>S3>T2 cutoff (a step held: >step 5) */
        int l = mod_lane_now();
        e = mod_none() ? s_cat(t, "MOD>none") : num_s((uint32_t)mod_pat_now() + 1u, s_cat(t, "MOD>P"));
        e = num_s((uint32_t)cur_scene() + 1u, s_cat(e, ">S"));
        if (ui.held)
            e = num_s((uint32_t)step_shown(ui.held_first) + 1u, s_cat(e, ">step "));
        if (l >= 0)
            mod_tgt_name(lane_mod_tgt(&pats.lane[l]), pats.lane[l].param, s_cat(e, ">"));
        return;
    }
    switch (ui.page) {
    case P_ARRANGE:
        e = num_s((uint32_t)cur_scene() + 1u, s_cat(t, "S"));
        if (seq.cue != 0xFFu && seq.cue != seq.scene)
            num_s((uint32_t)seq.cue + 1u, s_cat(e, ">next S"));
        else if (seq.morph)
            morph_pct(s_cat(num_s((uint32_t)(seq.morph >> 8) + 1u, s_cat(e, ">morph S")), " "));
        break;
    case P_SONG:
        e = num_s((uint32_t)pats.song.len, s_cat(t, "song>slots "));
        if (seq.morph)
            morph_pct(s_cat(e, ">morph "));
        break;
    case P_STEPS: case P_BAR:
        track_crumb(t);
        if (ui.lockpg) {
            int lp = ui.lockpg - 1;
            e = num_s((uint32_t)step_shown(ui.held_first) + 1u, s_cat(t + s_len(t), ">step "));
            if (is_drum(sel_trk()) && (lp == P_ENGINE || lp == P_SUB || lp == P_PLAY || lp == P_PLAY2 || lp == P_ENV ||
                                       lp == P_FILTER || lp == P_SENDS))
                e = s_cat(s_cat(e, ">"), DL_SOUND_NAME[ui.dsound % DL_NSOUND]);   /* the key the locks reach (its
                                                      * sends too: on a step with two sounds, PRESETS picks) */
            s_cat(s_cat(e, ">"), page_name_of(lp, sel_trk()));
        } else if (ui.held & (ui.held - 1u))     /* several held: how many (the knobs show the first's values) */
            s_cat(num_s((uint32_t)__builtin_popcount(ui.held), s_cat(t + s_len(t), ">")), " steps");
        else if (ui.held) {
            e = num_s((uint32_t)step_shown(ui.held_first) + 1u, s_cat(t + s_len(t), ">step "));
            if (hit_edits(sel_trk(), step_shown(ui.held_first)))   /* a kit: the sound its knobs reach */
                s_cat(s_cat(e, ">"), DL_SOUND_NAME[ui.dsound % DL_NSOUND]);
        }
        break;
    case P_ENGINE: case P_PLAY: case P_PLAY2: case P_SUB: case P_OSC2: case P_KMOD: case P_SLICES: case P_ENV: case P_FILTER:
    case P_ENV2: case P_KITF: case P_MENV1: case P_MENV2: case P_LFO: case P_LFO2:
        track_crumb(t);
        if (is_drum(sel_trk()))                      /* the key the knobs edit (the kit's own pages: the whole kit) */
            s_cat(s_cat(t + s_len(t), ">"), ui.page == P_ENV2 || ui.page == P_KITF ? "all sounds"
                                             : DL_SOUND_NAME[ui.dsound % DL_NSOUND]);
        break;
    case P_SENDS:
        e = s_cat(s_cat(t, TRACK_NAME[inst_trk()]), ">sends");
        if (is_drum(inst_trk()))                     /* a kit's sends are its keys': the one shown */
            s_cat(s_cat(e, ">"), DL_SOUND_NAME[ui.dsound % DL_NSOUND]);
        break;
    case P_CHARACTER: case P_INSERT: case P_FX1: case P_FX2: case P_MASTER2: {   /* T2>drive, FX II>reverb>hall */
        uint8_t mp[NTP];
        int st, q;
        const uint8_t *par = slot_vals(ui.page, mp, &st, &q);
        const int ef = par[TP_SLOT[q][SL_EF]] % NEF;
        e = s_cat(s_cat(s_cat(t, st < 0 ? "master" : TRACK_NAME[st]), ">"), EFX[ef].name);
        if (ef == EF_REVERB)
            s_cat(s_cat(e, ">"), RV_NAME[par[TP_SLOT[q][SL_X1]] % NRV]);
        break;
    }
    case P_MASTER: case P_MFILT: case P_MASTER3: case P_GLFO: case P_SETUP: case P_STATUS: case P_GARDEN:
        s_cat(t, "all tracks");
        break;
    default:
        track_crumb(t);
        break;
    }
}
static void steps_head(int trk, char *nm, char *t);
DRAW_FN void draw_tag(void)
{
    static mover_t dot_mv, trk_mv;
    static int last_trk = -1;
    static uint32_t trk_t0;
    char t[80], *v = t;
    int g = page_group(ui.page), n = group_n(g), d = grp_index(ui.page), trk = sel_trk();
    int32_t r = 232, x, w, dot16 = 0, acc_w = 0;
    uint32_t h;
    int big = LARGE, st = big && steps_page(ui.page) && is_seqt(trk) && trk != AUX_WEAVE;
    char nm[NAME_LEN + 2], hd[48];
    int nb = 0, pb = -1;
    if (last_trk != trk) {
        if (last_trk >= 0 && !an.still)
            trk_t0 = an.now;
        last_trk = trk;
    }
    if (n > 1)
        dot16 = mv16s(mv_to(&dot_mv, (uint32_t)g + 1u | (uint32_t)n << 8, (float)(d * 9), W_SNAP));
    {
        uint32_t age = trk_t0 && !an.still ? an.now - trk_t0 : 200u;
        float target = age < 140u ? 1.0f : 0.0f;
        acc_w = (int32_t)mv_to(&trk_mv, 1u, target * 24.0f, W_SNAP);
        if (age >= 140u && acc_w == 0)
            trk_t0 = 0;
    }
    page_tag(t);
    h = hash_s(hash_u(2166136261u, ui.page | (uint32_t)n << 8 | (uint32_t)big << 7 | (uint32_t)trk << 12), t);
    h = hash_u(h, (uint32_t)dot16 | (uint32_t)acc_w << 16);
    if (big && ui.page == P_ARRANGE) {               /* (the scenes there: which, cued, their use) */
        h = hash_u(h, seq.morph);
        h = hash_u(h, (uint32_t)cur_scene() | (uint32_t)seq.cue << 8 | (uint32_t)(seq_cue_left(&seq) + 1) << 16 |
                          (uint32_t)seq.cue_end << 31 | (uint32_t)(ui.scene_pg & 1) << 30);
        for (int i = 0; i < NSCENE; i++)
            h = hash_u(h, pats.scene[i].used);
    }
    if (st) {                                        /* large type, Steps: the sound and the bars here */
        const tpat_t *tp = tpat(trk);
        steps_head(trk, nm, hd);
        nb = (tp_len(tp) + 15) / 16;
        pb = playing() ? eng_step[trk] / 16 : -1;
        h = hash_s(hash_s(hash_u(h, (uint32_t)nb | (uint32_t)(pb + 1) << 8 | (uint32_t)ui.bar << 16), nm), hd);
    }
    if (h == ui.sig[3])
        return;
    ui.sig[3] = h;
    cv_begin(240, TAG_H, K_BG);
    if (n > 1) {
        int32_t dy = big ? 9 : 3;
        r -= n * 9 - 3;
        for (int i = 0; i < n; i++)
            vec_round(r + i * 9, dy, 6, 6, 3, K_LINE);
        vec_disc(r * 16 + dot16 + 48, dy * 16 + 48, 48, K_TEXT, 32, 0);
        r -= 8;
    }
    if (big && ui.page == P_ARRANGE) {
        int sc = cur_scene(), cue = seq.cue, left = seq_cue_left(&seq);
        char q[24], *e;
        for (int i = NSCENE - 1; i >= 0; i--) {      /* the 32 scenes, two rows of 16 (used: dim; this: bright) */
            int32_t dx = r - 96 + (i % 16) * 6, dy = 4 + (i / 16) * 8;
            cv_round(dx, dy, 5, 5, 1, pats.scene[i].used ? (i == sc ? K_NOW : K_DIM) : K_LINE);
            if (i == cue && cue != sc)
                cv_frame(dx, dy, 5, 5, 1, K_TEXT, K_BG);
        }
        cv_rect(r - 100, 4 + (ui.scene_pg & 1) * 8, 2, 5, K_TEXT);   /* (the white keys' 16, OCT: marked at the left) */
        e = num_s((uint32_t)sc + 1u, s_cat(q, "scene "));
        if (cue != 0xFF && cue != sc) {              /* a scene cued: to which, when (beats left; the pattern's end) */
            e = num_s((uint32_t)cue + 1u, s_cat(e, " > "));
            if (left >= 0)
                s_cat(num_s((uint32_t)(left + 4) / 4, s_cat(e, " in ")), "");
            else if (seq.cue_end)
                s_cat(e, " at end");
        } else if (seq.morph)                        /* a morph under way: toward which, how far */
            morph_pct(s_cat(num_s((uint32_t)(seq.morph >> 8) + 1u, s_cat(e, LARGE ? ">" : " > ")), LARGE ? " " : " morph "));
        {   /* (no room for all of it, on another track's narrower tag or in a wider face: without "scene ") */
            const char *qs = text_w(&FONT_S, q) > r - 104 ? q + 6 : q;
            text_fit(8, cap_y(0, TAG_H, &FONT_S), &FONT_S, qs, r - 104, (cue != 0xFF && cue != sc) || seq.morph ? K_TEXT : K_DIM);
        }
        cv_blit(0, TAG_Y);
        return;
    }
    if (st) {
        const int g = ui.bar / NBAR * NBAR;          /* (the four bars of the group shown: 1-4, 5-8 ..) */
        for (int b = g + NBAR - 1; b >= g; b--) {    /* the bars, right to left before the dots */
            uint16_t c = b < nb ? K_DIM : K_LINE, f = b == pb ? K_NOW : c;
            char q[4];
            r -= 20;
            cv_round(r, 2, 18, 20, 4, f);
            if (b == ui.bar)
                cv_frame(r, 2, 18, 20, 4, K_SEL, f);
            num_s((uint32_t)b + 1u, q);
            text_c(r + 9, cap_y(2, 20, &FONT_XS), &FONT_XS, q, b == ui.bar || b == pb ? K_BG : K_TEXT);
        }
        x = 8;
        if (nm[0]) {
            int32_t nw = r - 6 - x;
            const felucca_font_t *nf;
            if (hd[0]) {
                int32_t leave = nw - text_w(&FONT_S, hd) - 8;
                nw = leave > 64 ? leave : 64;
                if (nw > r - 6 - x)
                    nw = r - 6 - x;
            }
            nf = text_w(&FONT_S, nm) <= nw ? &FONT_S : text_w(&FONT_XS, nm) <= nw ? &FONT_XS : &LFONT_XS;
            x = text_fit(x, cap_y(0, TAG_H, nf), nf, nm, nw, K_TEXT) + 8;
        }
        if (hd[0]) {
            int32_t hw = r - 6 - x;
            const felucca_font_t *hf = text_w(&FONT_S, hd) <= hw ? &FONT_S
                                     : text_w(&FONT_XS, hd) <= hw ? &FONT_XS : &LFONT_XS;
            text_fit(x, cap_y(0, TAG_H, hf), hf, hd, hw, K_DIM);
        }
        cv_blit(0, TAG_Y);
        return;
    }
    while ((w = segs_w(&FONT_XS, v)) > r - 16 && *v) {
        char *c = v;
        while (*c && *c != '>')
            c++;
        if (*c)
            v = c + 1;
        else
            v[s_len(v) - 1] = 0;
    }
    x = r - w;
    segs(x, big ? 1 : -2, &FONT_XS, v, K_TEXT);
    if (x - 16 >= 24) {
        int32_t rw = x - 16, ry = big ? 12 : 6;
        vec_pill(136, ry * 16 + 8, (8 + rw) * 16 - 8, ry * 16 + 8, 8, 0, K_LINE);
        /* Track-colored accent tick on the rule: glides wide briefly on track switch */
        {
            int32_t aw = 10 + acc_w;
            if (aw > rw)
                aw = rw;
            vec_pill(136, ry * 16 + 8, (8 + aw) * 16 - 8, ry * 16 + 8, 8, 0, acc_w > 4 ? K_NOW : K_TINT);
        }
    }
    cv_blit(0, TAG_Y);
}

/* the footer: what the keys do here; a list, a question, a card: what does what */
/* a slot page's hint: what SEL has past the catalog, its effect's extras (a send's: its filter) */
static void slot_hint(char *t, int pg)
{
    uint8_t mp[NTP];
    int st, q, n = 0;
    const uint8_t *par = slot_vals(pg, mp, &st, &q);
    const int ef = par[TP_SLOT[q][SL_EF]] % NEF;
    char *e = s_cat(t, "PRESET effect");
    for (int x = 3; x < 7; x++) {
        const char *w = efx_knob_word(ef, par[TP_SLOT[q][SL_X1]], x);
        if (w)
            e = s_cat(s_cat(e, n++ ? ", " : "|SEL "), w);
    }
    if (!n && st >= 0 && is_fx(st))
        e = s_cat(e, "|SEL filter");
    if (n < 3)                                       /* (the delay's four: no room) */
        s_cat(e, "|KEYS play");
}
static void page_footer(char *t)
{
    int trk = sel_trk();
    *t = 0;
    if (ui.ask) {
        if (plat_ms() < ui.msg_until) {
            s_cat(s_cat(s_cat(t, ui.msg[0]), " "), ui.msg[1]);
            upcase(t);
        } else
            s_cat(t, "SEL yes|HOME no");
        return;
    }
    if (rec_settings()) {                            /* REC held: its knobs, and step record */
        s_cat(t, playing() ? "KNOBS set up recording|KEYS record|PLAY keep recording"   /* (REC + PLAY: it stays on) */
                           : "KNOBS set up recording|PLAY record");
        return;
    }
    if ((ui.btn >> B_REC & 1u) && !home_held()) {   /* (playing, a sound page: the knobs record) */
        s_cat(t, "KNOBS record motion|KEYS notes|PLAY keep recording");
        return;
    }
    if (ui.card) {
        s_cat(t, "let go to close the help");
        return;
    }
    if (lst.open && lst.n) {
        int k = lst.row[lst.sel].kind;
        if (lst.bt && k == LK_ACTION && lst.row[lst.sel].id == A_BT_DEV) {
            s_cat(t, "SEL connect|HOME back");
            return;
        }
        if (k == LK_NOTE) {
            s_cat(t, "HOME back");
            return;
        }
        if (lst.row[lst.sel].id == A_MOD_LANE) {   /* (a MOD lane's row: SEL picks it) */
            s_cat(t, "SEL choose lane|HOME back");
            return;
        }
        s_cat(t, k == LK_ACTION ? "SEL confirm|HOME back"                       /* (the menu's rules: an action, a */
               : k == LK_PICK && !pick_sets(lst.row[lst.sel].id) ? "ALGO set|SEL confirm|HOME back"   /* choice, a */
               : "ALGO change|SEL back");                /* setting or a knob's row) */
        return;
    }
    if (ui.undo_tip && (int32_t)(ui.undo_tip - plat_ms()) > 0 && !ui.btn && !ui.held && !lst.open) {
        s_cat(t, "HOME+REC undo");
        return;
    }
    if (!ui.any_btn && ui.page == P_STEPS && !ui.held && !ui.chordmode) {
        s_cat(t, "WHITE steps|PLAY play|hold a button for help");
        return;
    }
    if (home_held()) {
        s_cat(t, ui.page == P_ARRANGE ? "REC undo|PLAY redo|KNOB 1 fine tempo|3 morph"
               : ui.page == P_SONG ? "REC undo|PLAY redo|KNOB 3 morph" : "REC undo|PLAY redo|KNOBS reset");
        return;
    }
    if ((ui.btn >> B_EDIT & 1u) && PAGE_BTN[page_group(ui.page)].btn == B_EDIT && !is_aux(trk)) {
        s_cat(t, "KEYS play");                       /* (EDIT held on its pages: ALGORITHM turns the engine, enc_line) */
        return;
    }
    switch (ui.page) {
    case P_ARRANGE:
        for (int i = 0; i < NKEYS; i++)             /* a kit's black key held: its sounds' mutes on the white keys */
            if (ui.kmode[i] == KM_MUTE && (ui.keys >> i & 1u) && is_drum(ui.knote[i] & 0x7F)) {
                s_cat(t, ui.knote[i] & 0x80 ? "WHITE mute a sound|let go when done" : "WHITE mute a sound|let go to mute the kit");
                return;
            }
        s_cat(s_cat(t, proj.rsv[2] & SCENES_AT_END ? "WHITE cue scene at T1 end|BLACK mute|ALGO track|OCT "
                                                   : "WHITE cue scene, tap twice to jump|BLACK mute|ALGO track|OCT "),
              ui.scene_pg ? "1-16" : "17-32");          /* (the scenes OCT puts on the keys) */
        break;
    case P_SONG:
        s_cat(t, "WHITE add scene|PLAY song|OCT 1-16, 17-32");
        break;
    case P_STEPS: case P_BAR:
        if (trk == AUX_WEAVE && steps_page(ui.page))
            s_cat(t, ui.wv_step < WV_NSTEP ? "BLACK 1-10 choose tracks|WHITE set end" : "WHITE tap to add, again to clear");
        else if (!is_seqt(trk))
            s_cat(t, "ALGO choose another track");
        else if (ui.lockpg)
            s_cat(t, "KNOBS lock|SELECT page|SEL hold and turn to clear");
        else if (ui.trickpg)
            s_cat(t, "KNOB 1 3 trick|KNOB 2 4 value");
        else if (ui.chordmode && ui.page == P_STEPS)
            s_cat(t, ui.chord_pool ? "KEYS choose notes|SEQ exit" : "KEYS choose chord|SEQ exit");
        else if (ui.len_key && (ui.held >> (ui.len_key - 1) & 1u))
            s_cat(t, "let go to set length|KNOBS both steps");
        else if (ui.held && is_drum(trk))
            s_cat(t, "BLACK add sound|ARP tricks|EDIT ENV FX LFO lock");
        else if (ui.held & (ui.held - 1u))
            s_cat(t, "WHITE add steps|ARP tricks|EDIT ENV FX LFO lock|SEQ notes");
        else if (ui.held)
            s_cat(t, "WHITE set length|ARP tricks|EDIT ENV FX LFO lock|SEQ notes");
        else if (ui.rec_armed)
            s_cat(t, "KEYS write|OCT move|REC+OCT clear|REC done");
        else if (seq.rec || seq.rec_wait)
            s_cat(t, "KEYS record|REC stop");
        else if (ui.btn >> B_SEQ & 1u)
            s_cat(t, is_drum(trk) ? "KEYS choose sound" : "KEYS choose notes|OCT shift octave");
        else if (steps_page(ui.page) && tp_len(tpat(trk)) > 16)   /* a longer pattern: its other bars (a tester looked
                                                      * in SEL's list for the second) */
            s_cat(t, is_drum(trk) ? "WHITE steps|BLACK sound|OCT bars|SEQ hold to choose sound"
                                  : "WHITE steps|OCT bars|SEQ hold to choose notes");
        else if (is_drum(trk))
            s_cat(t, "WHITE steps|BLACK sound|SEQ hold to choose sound");
        else
            s_cat(t, "WHITE steps|SEQ hold to choose notes");
        break;
    case P_MIX:
        for (int i = 0; i < NKEYS; i++)             /* a kit's black key held: its keys' audio on the white keys */
            if (ui.kmode[i] == KM_SOLO && (ui.keys >> i & 1u) && (ui.knote[i] & 0x7F) < NTRK &&
                is_drum(ui.knote[i] & 0x7F)) {
                s_cat(t, "WHITE mute a sound|let go when done");
                return;
            }
        s_cat(t, "BLACK mute|SEL+BLACK wet only|hold to solo");
        break;
    case P_MOD:
        s_cat(t, ui.mod_learn ? "turn any knob to learn it|SEL lanes"
                 : mod_none() ? "KNOB 1 choose a MOD pattern"
                 : mod_lane_now() < 0 ? "SEL add a lane|SEL then turn a knob to learn"
                 : ui.held ? "KNOB 4 set step value|SEL clear it"
                 : "WHITE add a value|hold to set it|PRESET shape|OCT bar");
        break;
    case P_THROWS:
        if (pats.glitch.mode == GLM_LAB)
            s_cat(t, "LOW time glitch|HIGH stack mods|SEL bake to bar");
        else
            s_cat(t, "KEYS hold to throw|REC hold to record");
        break;
    case P_WEAVE:
        s_cat(t, "BLACK choose track to weave in|WHITE choose its pattern");
        break;
    case P_MASTER3:
        s_cat(t, "SEL set pump and level|KEYS play");
        break;
    case P_GLFO:
        s_cat(t, "BLACK choose tracks|WHITE kit sound, 12 for all");
        break;
    case P_SETUP:
        s_cat(t, "SEL Bluetooth|KEYS play");
        break;
    case P_MASTER: case P_MFILT: case P_STATUS: case P_SENDS:
        s_cat(t, "KEYS play");
        break;
    case P_GARDEN:
        s_cat(t, "BLACK mute|W1-8 roll/lock|W9-12 fill/snd/brk/beat");
        break;
    case P_GEN: case P_GEN2:
        s_cat(t, "PRESET re-seed|SEL freeze, anchor");
        break;
    case P_CHORD: case P_CHORD2:
        s_cat(t, "LEFT chord + hold mods|RIGHT melody/arp + mods|SEL setup");
        break;
    case P_CHARACTER: case P_INSERT: case P_FX1: case P_FX2: case P_MASTER2:
        slot_hint(t, ui.page);
        break;
    default:
        if (ui.rec_armed)
            s_cat(t, "KEYS write|OCT move|REC+OCT clear|REC done");
        else if (sl_page())
            s_cat(t, "hold a key, OCT+ splits, OCT- merges");
        else if (trk == AUX_BRAIN)
            s_cat(t, ui.page == P_PLAY ? "BLACK route track" : ui.page == P_SUB ? "BLACK choose source" : "KEYS chord");
        else if (trk == AUX_PUNCH)
            s_cat(t, "KEYS play throws|REC record");
        else if (trk == AUX_WEAVE)
            s_cat(t, "WHITE 1-10 weave a track|REC record");
        else if (is_aux(trk))
            s_cat(s_cat(t, "KEYS play "), TRACK_NAME[ui.last_inst % NTRK]);
        else if (ui.page >= P_PLAYERS && ui.page <= P_PLAYERS3 && pl_type(trk) == PL_STRUM)
            s_cat(t, "KEY strum the chord|KEYS together set chord");
        else if (ui.page >= P_PLAYERS && ui.page <= P_PLAYERS3 && pl_type(trk) == PL_ARP)
            s_cat(t, "KEYS hold notes to arpeggiate");
        else if (ui.page >= P_PLAYERS && ui.page <= P_PLAYERS3 && pl_type(trk) == PL_RAND)
            s_cat(t, "hold a step + SEQ for the pool|WHITE steps on or off");
        else if (is_drum(trk) && ui.page == P_FILTER)
            s_cat(t, "PRESET type|BLACK choose sound");
        else if (is_drum(trk) && (ui.page == P_ENV2 || ui.page == P_KITF))
            s_cat(t, ui.page == P_KITF ? "PRESET turn on or off|KEYS play" : "KEYS play");
        else if (is_drum(trk) && ui.page <= P_LFO2)
            s_cat(t, !kit_edit_steps() ? "BLACK choose sound|KEYS play"
                     : ui.held ? "KNOBS set locks|SEL hold and turn to clear" : "BLACK choose sound|WHITE set its steps");
        else if (ui.page == P_ENGINE)
            s_cat(t, "PRESET next sound|SEL engine");
        else if (ui.page == P_FILTER)
            s_cat(t, "PRESET filter type|KEYS play");
        else
            s_cat(t, "KEYS play|REC hold to record");
        break;
    }
}
static void enc_line(char *t)
{
    int g = page_group(ui.page), n = group_n(g), p = ui.page, trk = sel_trk();
    char *e = t;
    *t = 0;
    if (ui.ask || (lst.open && lst.n) || ui.card)
        return;
    if (home_held()) {
        s_cat(t, ui.page == P_ARRANGE ? "SELECT tempo|PRESET scene|KNOB 1 fine tempo" : "SELECT tempo|PRESET scene|KNOBS reset");
        return;
    }
    if ((ui.btn >> B_EDIT & 1u) && PAGE_BTN[g].btn == B_EDIT && !is_aux(trk)) {   /* EDIT held: ALGORITHM turns the
                                                      * engine (ui.c; a tester didn't find it, 2026-12-04) */
        s_cat(t, n > 1 ? "SELECT page|ALGO change engine" : "ALGO change engine");
        return;
    }
    if (p == P_ARRANGE)                              /* (ALGO track: with its own hints, page_footer) */
        return;
    if (n > 1)                        /* SELECT names what it turns to where that is the point of the page */
        e = s_cat(t, p == P_CHARACTER ? "SELECT insert 2" : p == P_INSERT ? "SELECT sends" : p == P_SENDS ? "SELECT throws" : p == P_ENV ? "SELECT filter"
                     : p == P_LFO ? "SELECT more knobs" : "SELECT page");
    if (p != P_SONG && p != P_THROWS && p < P_MASTER && !sl_page())   /* (Slices: no room; Arrange: its chip) */
        e = s_cat(e, *t ? "|ALGO track" : "ALGO track");
    if (p == P_MOD)
        e = s_cat(e, *t ? "|ALGO lane, track" : "ALGO next lane or track");
    {
        const char *a = p == P_ARRANGE ? "scene" : p == P_SONG ? "slot"
                        : steps_page(p) && is_drum(trk) ? "sound"
                        : steps_page(p) && is_seqt(trk) ? "pattern"
                        : (p == P_ENGINE || p == P_PLAY || p == P_ENV) && is_drum(trk) ? "key"
                        : p == P_ENGINE && is_fx(trk) ? "effect"
                        : sl_page() ? "slice" : p == P_MIX ? "track" : 0;   /* (Engine, Filter, the FX pages: the footer says it) */
        if (a)
            s_cat(s_cat(e, *t ? "|PRESET " : "PRESET "), a);
    }
}
#define BOT_LH 16
#define BOT_PH 15
#define BOT_PAD 3
#define BOT_PAD_E 5
#define BOT_JOB 3
#define BOT_GAP 10
#define BOT_X 6
#define BOT_W 228
#define BOT_PARTS 8
static int ctl_is(const char *s, uint32_t n)
{
    static const char CTL_WORDS[] =
        "SELECT\0ALGO\0PRESET\0SEL\0HOME\0REC\0PLAY\0OCT\0KEYS\0WHITE\0"
        "BLACK\0SAVE\0EDIT\0SEQ\0ENV\0FX\0LFO\0ARP\0GLO\0KNOBS\0";
    for (const char *w = CTL_WORDS; *w; ) {
        uint32_t j = 0;
        while (j < n && w[j] && w[j] == s[j])
            j++;
        if (j == n && !w[j])
            return 1;
        while (*w++) {}
    }
    return 0;
}
static uint32_t ctl_len(const char *s)
{
    uint32_t n = 0, a = 0;
    if (s[0] == 'O' && s[1] == 'C' && s[2] == 'T' && (s[3] == '+' || s[3] == '-') && (s[4] == ' ' || !s[4]))
        return 4;                                    /* "OCT+ rest": one control, its sign part of the name */
    for (;; n++)
        if (s[n] == '+' || s[n] == ' ' || !s[n]) {
            if (n == a || !ctl_is(s + a, n - a))
                return 0;
            if (s[n] != '+')
                return n;
            a = n + 1;
        }
}
static int s_has_q(const char *s)                   /* a label with a Q: its tail needs the pixel below */
{
    for (; *s; s++)
        if (*s == 'Q')
            return 1;
    return 0;
}
static int32_t bot_part(int32_t x, int32_t y, const char *s, uint32_t n, const felucca_font_t *job, int draw)
{
    char b[48];
    uint32_t c = ctl_len(s), a = 0, i;
    int32_t x0 = x;
    if (c > n)
        c = 0;
    for (i = 0; c && i <= c; i++)
        if (i == c || (s[i] == '+' && !(i == 3 && s[0] == 'O'))) {     /* ("OCT+": its sign is part of the name) */
            uint32_t k;
            int32_t w;
            for (k = 0; k < i - a && k < sizeof b - 1u; k++)
                b[k] = s[a + k];
            b[k] = 0;
            int enc = s_eq(b, "SELECT") || s_eq(b, "ALGO") || s_eq(b, "PRESET") || s_eq(b, "KNOBS");
            int32_t pad = enc ? BOT_PAD_E : BOT_PAD;
            w = text_w(&FONT_XS, b) + 2 * pad;
            if (draw) {
                vec_ring(x, y, w, BOT_PH, enc ? 7 : 2, K_TEXT);
                cv_text(x + pad, cap_y(y, BOT_PH, &FONT_XS) - (s_has_q(b) ? 1 : 0), &FONT_XS, b, K_TEXT);   /* (Q's tail) */
            }
            x += w;
            if (i < c) {
                if (draw)
                    cv_text(x + 2, cap_y(y, BOT_PH, &FONT_XS), &FONT_XS, "+", K_TEXT);
                x += text_w(&FONT_XS, "+") + 4;
            }
            a = i + 1;
        }
    if (c) {
        c++;
        if (c >= n)
            return x - x0;
        x += BOT_JOB;
    }
    for (i = 0; c + i < n && i < sizeof b - 1u; i++)
        b[i] = s[c + i];
    b[i] = 0;
    if (draw)
        cv_text(x, cap_y(y, BOT_PH, job), job, b, c ? K_TEXT : K_DIM);
    return x + text_w(job, b) - x0;
}
static int ne0(const char *e)
{
    int n = *e != 0;
    for (; *e; e++)
        n += *e == '|';
    return n;
}
typedef struct { const char *s[BOT_PARTS]; uint32_t n[BOT_PARTS]; int32_t w[BOT_PARTS]; int cnt; } bot_t;
static void bot_split(bot_t *p, const char *t, const felucca_font_t *job)
{
    while (*t && p->cnt < BOT_PARTS) {
        uint32_t n = 0;
        while (t[n] && t[n] != '|')
            n++;
        p->s[p->cnt] = t;
        p->n[p->cnt] = n;
        p->w[p->cnt] = bot_part(0, 0, t, n, job, 0);
        p->cnt++;
        t += n;
        if (*t)
            t++;
    }
}
static int32_t bot_w(const bot_t *p, int a, int b)
{
    int32_t w = 0;
    for (int i = a; i < b; i++)
        w += p->w[i] + (i > a ? BOT_GAP : 0);
    return w;
}
static void bot_line(const bot_t *p, int a, int b, int32_t y, const felucca_font_t *job)
{
    int32_t tw = 0, gap = 0, x = BOT_X;
    for (int i = a; i < b; i++)
        tw += p->w[i];
    if (b - a > 1) {
        gap = (BOT_W - tw) / (b - a - 1);
        gap = gap > 28 ? 28 : gap;
    }
    for (int i = a; i < b; i++)
        x += bot_part(x, y, p->s[i], p->n[i], job, 1) + gap;
}
static void draw_footer_as(void);
DRAW_FN void draw_footer(void)                        /* the hints keep today's faces in large type: they are hints */
{
    int was = lt_on;
    soundplant_type(0);
    draw_footer_as();
    soundplant_type(was);
}
static void draw_footer_as(void)
{
    char t[80], e[64];
    int list = lst.open && !ui.card, ne = 0, split = -1, k;
    const felucca_font_t *job = &FONT_S;
    bot_t p;
    uint32_t h = hash_u(2166136261u, (uint32_t)list);
    page_footer(t);
    enc_line(e);
    if (list)
        *e = 0;
    h = hash_s(h, t);
    h = hash_s(h ^ 0x80u, e);
    if (h == ui.sig[4])
        return;
    ui.sig[4] = h;
    if (ENC_Y == FOOT_Y && !list) {                  /* one row (large type, Steps): the page's own hints, the
                                                      * encoders' and "hold a button" in the cards */
        char *c, *o;
        for (c = o = t; *c; ) {                      /* (the footer's parts without "hold a button for help") */
            char *e2 = c;
            while (*e2 && *e2 != '|')
                e2++;
            if (!(e2 - c == 22 && c[0] == 'h' && c[5] == 'a' && c[7] == 'b')) {
                if (o != t)
                    *o++ = '|';
                while (c < e2)
                    *o++ = *c++;
            }
            c = *e2 ? e2 + 1 : e2;
        }
        *o = 0;
        for (int f = 0; f < 2; f++) {
            job = f ? &FONT_XS : &FONT_S;
            memset(&p, 0, sizeof p);
            bot_split(&p, t, job);
            if (bot_w(&p, 0, p.cnt) <= BOT_W)
                break;
        }
        while (p.cnt > 1 && bot_w(&p, 0, p.cnt) > BOT_W)
            p.cnt--;                                 /* (the rest: hold a button) */
        cv_begin(240, BOT_LH, K_BG);
        bot_line(&p, 0, p.cnt, 0, job);
        cv_blit(0, FOOT_Y);
        return;
    }
    for (int f = 0; f < 2 && split < 0; f++)
        for (int drop = 0; drop <= ne0(e) && split < 0; drop++) {
            job = f ? &FONT_XS : &FONT_S;
            memset(&p, 0, sizeof p);
            bot_split(&p, e, job);
            p.cnt -= drop;
            ne = p.cnt;
            bot_split(&p, t, job);
            if (bot_w(&p, 0, p.cnt) <= BOT_W)
                split = 0;
            else if (!list)
                for (int d = 0; d < p.cnt && split < 0; d++)
                    for (int sg = -1; sg <= 1 && split < 0; sg += 2) {
                        k = ne + sg * d;
                        if (k > 0 && k < p.cnt && bot_w(&p, 0, k) <= BOT_W && bot_w(&p, k, p.cnt) <= BOT_W)
                            split = k;
                    }
        }
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
    if (split < 0 || job != &FONT_S) {
        printf("  FAIL bottom lines too wide: %s / %s\n", e, t);
        msg_too_wide++;
    }
#endif
    if (split < 0)
        split = p.cnt > 1 ? ne > 0 && ne < p.cnt ? ne : 1 : 0;
    if (list) {
        cv_begin(240, BOT_LH, K_BG);
        bot_line(&p, 0, p.cnt, 0, job);
        cv_blit(0, FOOT_Y);
        return;
    }
    cv_begin(240, 2 * BOT_LH, K_BG);
    if (!split)
        bot_line(&p, 0, p.cnt, BOT_LH / 2, job);
    else {
        bot_line(&p, 0, split, 0, job);
        bot_line(&p, split, p.cnt, BOT_LH, job);
    }
    cv_blit(0, ENC_Y);
}

/* the help cards: a button held alone for a second says what it does on this page */
/* help cards read in place from the resource region (HLP1: tools/gen_res.py) */
static int card_count(void)
{
    uint32_t n = 0, cnt;
    const uint8_t *p = res_cards(&n);
    return p && n >= 4u && n >= 4u + 20u * (cnt = res_rd16(p)) ? (int)cnt : 0;
}
static int card_get(int i, const char **title, const char **l1, const char **l2)
{
    uint32_t n = 0, cnt, pool_off, to, o1, o2;
    const uint8_t *p = res_cards(&n), *e;
    if (!p || n < 4u || (uint32_t)i >= (cnt = res_rd16(p)) || n < (pool_off = 4u + 20u * cnt))
        return 0;
    e = p + 4u + 20u * (uint32_t)i;
    to = res_rd16(e + 12), o1 = res_rd16(e + 14), o2 = res_rd16(e + 16);
    if (pool_off + to >= n || pool_off + o1 >= n || (o2 && pool_off + o2 >= n))
        return 0;
    *title = (const char *)(p + pool_off + to);
    *l1 = (const char *)(p + pool_off + o1);
    *l2 = o2 ? (const char *)(p + pool_off + o2) : 0;
    return 1;
}
static int card_find(int btn)
{
    uint32_t n = 0, cnt;
    const uint8_t *p = res_cards(&n);
    if (!p || n < 4u || n < 4u + 20u * (cnt = res_rd16(p)))
        return -1;
    for (uint32_t i = 0; i < cnt; i++) {
        const uint8_t *e = p + 4u + 20u * i;
        uint64_t pg = (uint64_t)res_rd32(e + 4) | (uint64_t)res_rd32(e + 8) << 32;
        if (e[0] == (uint8_t)btn && (pg >> ui.page & 1u))
            return (int)i;
    }
    return -1;
}
/* a card's band: the main band (large type: down to the hints, over the tag and the knobs), its lines' pitch */
#define CARD_H (LARGE ? ENC_Y - MAIN_Y : MAIN_H)
#define CARD_LH (LARGE ? FONT_S.h + 1 : 17)
/* where card i's text ends (the box's top in *top): both lines wrapped at 200 px */
static int32_t card_end(int i, int32_t *top)
{
    const char *title, *l1, *l2;
    if (!card_get(i, &title, &l1, &l2)) {
        *top = 10;
        return 40;
    }
    int32_t n = wrap_do(0, 0, 200, &FONT_S, l1, 0, 0) / CARD_LH +
                (l2 ? wrap_do(0, 0, 200, &FONT_S, l2, 0, 0) / CARD_LH : 0);
    int32_t bh = 42 + (n - 1) * CARD_LH + (l2 ? 4 : 0), t = 4 + (CARD_H - 8 - bh) / 2;
    if (t < 10)
        t = 10;
    *top = t;
    return t + 30 + n * CARD_LH + (l2 ? 4 : 0);
}
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static void cards_audit(void)                  /* every card on every page it is shown: its text fits the box */
{
    int nc = card_count();
    for (int i = 0; i < nc; i++) {
        int32_t top;
        const char *title, *l1, *l2;
        if (card_get(i, &title, &l1, &l2) && card_end(i, &top) - 1 > CARD_H - 4) {
            printf("  FAIL card too long: %s (%s)\n", title, l1);
            msg_too_wide++;
        }
    }
}
#endif
static void card_paint(int i);
static void draw_card(void)
{
    int i = card_find(ui.card - 1);
    uint32_t h = hash_u(hash_u(2166136261u, 0xCAu), ui.card + ((uint32_t)ui.page << 8));
    if (h == ui.sig[1])
        return;
    ui.sig[1] = h;
    if (LARGE)
        ui.sig[2] = ui.sig[3] = 0;                   /* (the tag and the knobs under it: drawn again after it) */
    pfx_main();
    for (pic_begin(MAIN_Y, CARD_H, K_BG); pic_next(); pic_send())
        card_paint(i);
}
static void card_paint(int i)
{
    int32_t x, y;
    const char *title, *l1, *l2;
    glass(8, 4, 224, CARD_H - 8, 8);
    {
        int32_t top = 4 + (CARD_H - 8 - 20) / 2;
        if (i >= 0)
            card_end(i, &top);
        else if (top < 10)
            top = 10;
        x = pill_o(18, top, 0, BTN_LABEL[(ui.card - 1) % NB], K_TEXT, K_TEXT);
        y = top + 30;
    }
    if (i >= 0 && card_get(i, &title, &l1, &l2)) {
        cv_text(x + 10, cap_y(y - 30, 20, &FONT_B), &FONT_B, title, K_TEXT);
        cv_rect(18, y - 6, 204, 1, K_DIM);
        y = wrap(20, y, 200, &FONT_S, l1, K_TEXT);
        if (l2)
            y = wrap(20, y + 4, 200, &FONT_S, l2, K_DIM);
    }
}

/* ------------------------------------------------------------- lists --- */
static void list_add(const char *name, const char *val, int kind, int id)
{
    if (lst.n >= LIST_ROWS)
        return;
    lst.row[lst.n].name = name;
    lst.row[lst.n].val[0] = 0;
    if (val)
        for (int i = 0; i < 21 && val[i]; i++)
            lst.row[lst.n].val[i] = val[i], lst.row[lst.n].val[i + 1] = 0;
    lst.row[lst.n].kind = (uint8_t)kind;
    lst.row[lst.n].id = (uint8_t)id;
    lst.n++;
}
static __attribute__((noinline)) void list_act(int id, const char *val, int kind) { list_add(act_name(id), val, kind, id); }
static __attribute__((noinline)) void list_a(int id) { list_act(id, 0, LK_ACTION); }
static __attribute__((noinline)) void list_p(int id, const char *val) { list_act(id, val, LK_PICK); }
static void proj_slot_text(int slot, char *t)     /* "Proj 2", "Proj 3 (open)", "Proj 1 (empty)": a project is its slot
                                                   * (no names); past the slots, a built-in song: "Demo: Ambient", in
                                                   * large type just "Ambient" (no "(open)": the row's 92 px hold about 17
                                                   * letters, a name and its prefix; large type's label leaves 61 px) */
{
    char *e;
    if (slot >= NPROJ) {
        s_cat(large_type() ? t : s_cat(t, "Demo: "), project_demo_name(slot - NPROJ));
        return;
    }
    e = num_s((uint32_t)slot + 1u, s_cat(t, "Project "));
    if (slot == proj_slot)
        s_cat(e, " (open)");
    else if (!project_exists(slot))
        s_cat(e, " (empty)");
}
/* the kits (a kit track's SELECT list): the factory kits (SoundPlant, then tools/gen_kits.py's in res.bin KIT1), then the
 * user's (project.c user_kit_name) */
#define NGKITS 24
#define NFKITS (1 + NGKITS)
#define NKITS (NFKITS + NUSER_KITS)
static const uint8_t *gkit_data(int k)
{
    uint32_t n = 0, cnt;
    const uint8_t *p = res_kits(&n);
    if (!p || n < 4u || (uint32_t)k >= (cnt = res_rd16(p)) || n < 4u + 12u * cnt + 11u * 13u * cnt)
        return 0;
    return p + 4u + 12u * cnt + (uint32_t)k * 11u * 13u;
}
static const char *kit_name(int k)
{
    uint32_t n = 0, cnt;
    const uint8_t *p;
    if (k == 0)
        return "SoundPlant";
    p = res_kits(&n);
    if (!p || n < 4u || (uint32_t)(k - 1) >= (cnt = res_rd16(p)) || n < 4u + 12u * cnt)
        return "";
    return (const char *)(p + 4u + 12u * (uint32_t)(k - 1));
}
static void kit_label(int k, char *t)              /* "SoundPlant", "K2 deep", "K3 (empty)" */
{
    if (k < NFKITS) {
        s_cat(t, kit_name(k));
        return;
    }
    k -= NFKITS;
    t = num_s((uint32_t)k + 1u, s_cat(t, "K"));
    if (user_kit_name[k][0])
        s_cat(s_cat(t, " "), user_kit_name[k]);
    else
        s_cat(t, " (empty)");
}
static void list_midi_ch(int trk)                  /* the track's MIDI channel: its notes and CCs out, and in */
{
    static char v[4];
    num_s((uint32_t)tp_midi_ch(proj.trk[trk].par, trk) + 1u, v);
    list_p(A_MIDI_CH, v);
}
static void list_midi_out(int trk)                 /* the track's notes out, on its channel (with Setup's NOTES) */
{
    list_p(A_MIDI_OUT, proj.trk[trk].par[TP_CHAN] & 1u ? "on" : "off");
    list_midi_ch(trk);
}
static void list_clip_step(void)                   /* a held step's list, after its notes: clear it, copy it, paste a
                                                    * step, its locks cleared */
{
    list_a(A_CLEAR_STEP);
    list_a(A_COPY_STEP);
    if (clip_ok && clip_kind == CK_STEP) {
        list_a(A_PASTE_STEP);
        list_a(A_PASTE_LOCKS);
    }
    list_a(A_CLEAR_STEP_LOCKS);
}
/* the Bluetooth lists (GLO's AUDIO DEVICE and MIDI DEVICE, SEL): a first line that says what to do, then the
 * devices (audio: the remembered ones first), each labelled */
static char bt_note[32];
static void list_note(const char *t)
{
    bt_note[0] = 0;
    s_cat(bt_note, t);
    list_add(bt_note, 0, LK_NOTE, 0);
}
static void list_bt_audio(void)
{
    int st = BTA(state)(), n = 0, i, k, look = st == PLAT_BTA_SCANNING;
    list_note("");
    for (i = 0; n < BT_ROWS && BTA(known)(i, bt_nm[n]); i++, n++) {
        bt_ix[n] = (uint8_t)(0x80 | i);
        list_add(bt_nm[n], i == bt.cur && st != PLAT_BTA_OFF && st != PLAT_BTA_SCANNING && st != PLAT_BTA_NONE &&
                           st != PLAT_BTA_FOUND ? bt_state_word(st) : "paired", LK_ACTION, A_BT_DEV);
    }
    k = n;
    for (i = 0; n < BT_ROWS && BTA(found)(i, bt_nm[n]); i++) {
        int seen = 0;
        for (int j = 0; j < k; j++)                  /* (a remembered one found again: its row already) */
            seen |= s_eq(bt_nm[j], bt_nm[n]);
        if (seen)
            continue;
        bt_ix[n] = (uint8_t)i;
        list_add(bt_nm[n++], "new", LK_ACTION, A_BT_DEV);
    }
    s_cat(bt_note, look ? (n ? "choose one and press SEL" : "looking for devices...")
                        : n ? "choose one and press SEL" : "none found. Turn on pairing");
    list_act(A_BT_LOOK, look ? "looking" : "", LK_ACTION);
    if (k) {
        char nm[17];
        if (ui.pick_bt >= k)
            ui.pick_bt = 0;
        BTA(known)(ui.pick_bt, nm);
        list_p(A_BT_FORGET, nm);
    }
}
static void list_bt_dev(void)
{
    int n;
    if (btdev_busy()) {
        list_note(btdev_ready() ? "Press SEL to disconnect" : "connecting...");
        list_act(A_BT_DISCONNECT, btdev_name(), LK_ACTION);
        return;
    }
    list_note("");
    for (n = 0; n < BT_ROWS && btdev_found(n, bt_nm[n], 0); n++)
        list_add(bt_nm[n], "found", LK_ACTION, A_BT_DEV);
    s_cat(bt_note, n ? "choose one and press SEL" : plat_ms() - bt.t0 < 8000u ? "looking for MIDI devices..."
                                                     : "none found yet. Is it on?");
}
/* the first empty pattern of a track (its steps all empty), not the one shown; -1 none */
static int pat_first_empty(int trk)
{
    for (int p = 0; p < NPATT; p++) {
        int empty = p != cur_pat(trk);
        for (int i = 0; i < NSTEP && empty; i++)
            empty = step_empty(pat_st(&pats, &pats.pat[trk][p], i));
        if (empty)
            return p;
    }
    return -1;
}
static void list_head(const char *t) { list_add(t, 0, LK_HEAD, 0); }
/* GLO's list, first: the slots (the open one marked) with their tempo and scenes as saved, LOAD PROJECT (the slots
 * and the built-in songs), then SAVE TO and NEW PROJECT */
static const char PROJ_ROWS[] = "PROJ 1\0PROJ 2\0PROJ 3\0PROJ 1 (OPEN)\0PROJ 2 (OPEN)\0PROJ 3 (OPEN)";
static void proj_summary(int slot, char *t)        /* "122 bpm, 4 scenes", "98.5 bpm", "empty" */
{
    uint16_t tx;
    uint8_t ns;
    char *e;
    if (!project_slot_info(slot, &tx, &ns)) {
        s_cat(t, "empty");
        return;
    }
    e = num_s(tx / 10u, t);
    if (tx % 10u) {
        *e++ = '.';
        e = num_s(tx % 10u, e);
    }
    e = s_cat(e, " bpm");
    if (ns)                                        /* (0: saved before the count was kept) */
        s_cat(num_s(ns, s_cat(e, ", ")), ns == 1 ? " scene" : " scenes");
}
static void list_projects(void)
{
    static char val[NPROJ][24], save_t[24], load_t[24];
    list_head("projects");
    for (int s = 0; s < NPROJ; s++) {
        proj_summary(s, val[s]);
        list_add(str_nth(PROJ_ROWS, (s == proj_slot ? NPROJ : 0) + s), val[s], LK_ACTION, A_PROJ1 + s);
    }
    proj_slot_text(ui.pick_slot % (NPROJ + project_demos()), load_t);   /* (the slots, then the built-in songs) */
    list_p(A_LOAD_PROJ, load_t);
    proj_slot_text(ui.pick_save % NPROJ, save_t);
    list_p(A_SAVE_TO, save_t);
    list_a(A_NEW_PROJ);
}
static void list_page_knobs(int p, uint32_t mask)  /* page P's knobs (bit i: knob i) not listed yet */
{
    knob_t k[4];
    uint8_t keep = ui.page;
    ui.page = (uint8_t)p;
    page_knobs(k);
    ui.page = keep;
    for (int i = 0; i < 4; i++) {
        int seen = 0;
        if (!(mask >> i & 1u) || !k[i].name)
            continue;
        for (int j = 0; j < lst.n; j++)          /* (a knob twice on a page, or on Steps and Bar: GROOVE; on two
                                                  * pages of one name, two things: the filter envelope's attack) */
            seen |= lst.row[j].kind == LK_KNOB && ((lst.row[j].id >> 2) == p || (steps_page(lst.row[j].id >> 2) &&
                    steps_page(p))) && s_eq(lst.row[j].name, k[i].name) && s_eq(lst.row[j].val, k[i].val);
        if (!seen)
            list_add(k[i].name, k[i].val, LK_KNOB, p << 2 | i);
    }
}
static void list_page_section(int p)              /* a page's knobs under its name (none new: no name) */
{
    int n = lst.n;
    list_head(page_name_of(p, sel_trk()));
    list_page_knobs(p, 15u);
    if (lst.n == n + 1)
        lst.n = (uint8_t)n;
}
static int pick_amount(int v) { return v ? v : 1; }   /* SHIFT NOTES', ROTATE's amount (never 0) */
static int euclid_steps(int trk)                  /* the steps EUCLID spreads its hits over: the pattern's */
{
    return tp_len(tpat(trk));
}
static int euclid_hits(int trk)                   /* EUCLID's hits: the pick (four at first), the pattern's steps at most */
{
    int k = ui.pick_euclid ? ui.pick_euclid : 4, n = euclid_steps(trk);
    return k > n ? n : k;
}
static void list_slot_row(const uint8_t *par, int pr, char *nm, char *vt, int act);
static const uint8_t ME_ROW[3] = {ME_TGT, ME_S, ME_LOOP};   /* a mod envelope's SEL rows (A_ME_TGT1 ..: three each) */
static void list_menv(int e)                     /* mod envelope e's rows: TARGET, SUSTAIN, LOOP */
{
    static char nm[2][3][12], vt[2][3][16];
    for (int r = 0; r < 3; r++)
        list_slot_row(proj.trk[sel_trk()].par, TP_ME(e, ME_ROW[r]), nm[e][r], vt[e][r], A_ME_TGT1 + e * 3 + r);
}
/* the MOD page's list, in sections: "lanes" (each its target, glide or step; SEL picks it), "this lane: N, target"
 * (GLIDE / STEP; its target: TRACK, PAGE and KNOB, ALGORITHM moves the lane there at once, its steps and values kept;
 * LEARN: the next knob turned by hand; REMOVE, CLEAR), "new lane" (TRACK, PAGE and KNOB: ALGORITHM; ADD LANE; LEARN:
 * the next knob turned by hand). The scene's MOD pattern "-": a note */
static const char MOD_ROWS[] = "LANE 1\0LANE 2\0LANE 3\0LANE 4\0LANE 5\0LANE 6\0LANE 7\0LANE 8";
static void list_mod_target(int tg, int p, int ida)   /* TRACK, PAGE, KNOB of target (tg, p): ids ida, + 1, + 2 */
{
    char t[24];
    int pg = -1, pi;
    if (p >= 0 && ida == A_MOD_TTRK)
        mod_locate(tg, p, &pi, &pg);
    else if (ida == A_MOD_TRK)
        p = mod_pick_param(&pg);
    list_p(ida, tg == MODT_MST ? "master" : TRACK_NAME[tg]);
    list_p(ida + 1, pg < 0 ? "-" : page_name_of(pg, tg == MODT_MST ? 0 : tg));
    t[0] = 0;
    if (p >= 0)
        mod_tgt_name(tg, p, t);
    list_p(ida + 2, p >= 0 ? t + s_len(tg == MODT_MST ? "master " : TRACK_NAME[tg]) + (tg != MODT_MST) : "-");
}
static void list_mod(void)
{
    static char th[40];
    uint8_t ix[NMODL];
    char t[24], at[24];
    const int n = mod_lanes_now(ix), l = mod_lane_now();
    int pg, p;
    list_head("lanes");
    if (mod_none()) {
        list_add("NO MOD PATTERN YET", "turn KNOB 1", LK_NOTE, 0);
        return;
    }
    if (!n)
        list_add("NO LANES YET", "add one below", LK_NOTE, 0);
    for (int i = 0; i < n; i++) {                    /* "T2 cutoff, glide" */
        mod_tgt_name(lane_mod_tgt(&pats.lane[ix[i]]), pats.lane[ix[i]].param, t);
        s_cat(s_cat(t + s_len(t), ", "), LANE_SHAPE_NAME[lane_shape(&pats.lane[ix[i]])]);
        list_add(str_nth(MOD_ROWS, i), t, LK_ACTION, A_MOD_LANE);
    }
    if (l >= 0) {                                    /* "this lane: 2, T2 cutoff" (the heads' face has no middle dot) */
        const lane_t *L = &pats.lane[l];
        th[0] = 0;
        mod_tgt_name(lane_mod_tgt(L), L->param,
                     s_cat(num_s((uint32_t)ui.mod_lane % NMODL + 1u, s_cat(th, "lane ")), ", "));
        list_head(th);
        list_p(A_MOD_KIND, LANE_SHAPE_NAME[lane_shape(L)]);
        list_mod_target(lane_mod_tgt(L), L->param, A_MOD_TTRK);
        list_act(A_MOD_TLEARN, ui.mod_learn == 2 ? "turn a knob" : "from a knob", LK_ACTION);
        list_a(A_MOD_REMOVE);
        list_a(A_MOD_CLEAR);
    }
    list_head("new lane");
    list_mod_target(mod_pick_tgt(), -1, A_MOD_TRK);
    p = mod_pick_param(&pg);
    at[0] = 0;
    if (p >= 0)
        mod_tgt_name(mod_pick_tgt(), p, at);
    list_act(A_MOD_ADD, p < 0 ? "none on that knob" : n >= NMODL ? "all eight used" : at, LK_ACTION);
    list_act(A_MOD_LEARN, ui.mod_learn == 1 ? "turn a knob" : "from a knob", LK_ACTION);
}
/* Steps and Bar: the pattern's actions, then the bar's */
static void list_steps(int trk)
{
    static char empty_t[16], bar_t[8], rot_t[8], sh_t[8];
    int to = pat_first_empty(trk), paste = clip_ok && clip_kind != CK_STEP;   /* (a step pastes onto steps held) */
    list_head("pattern");
    if (to >= 0)
        num_s((uint32_t)to + 1u, s_cat(empty_t, "P"));
    else
        s_cat(empty_t, "all full");
    list_act(A_COPY_EMPTY, empty_t, LK_ACTION);
    list_a(A_COPY_PAT);
    if (paste && clip_kind == CK_PAT)
        list_p(A_PASTE, ui.pick_paste & 1u ? "locks only" : "pattern");
    list_p(A_CLEAR, CLEAR_WHAT[ui.pick_clear % 3u]);
    {
        static char eu_t[4];
        num_s((uint32_t)euclid_hits(trk), eu_t);
        list_p(A_EUCLID, eu_t);
    }
    {
        int r = pick_amount(ui.pick_rot);
        num_s((uint32_t)(r < 0 ? -r : r), s_cat(rot_t, r < 0 ? "L" : "R"));
        list_p(A_ROTATE, rot_t);
    }
    if (!is_drum(trk) && trk != AUX_PUNCH) {         /* (a kit's notes are its sounds, THROW's its effects) */
        int v = pick_amount(ui.pick_shift);
        num_s((uint32_t)(v < 0 ? -v : v), s_cat(sh_t, v < 0 ? "-" : "+"));
        list_p(A_SHIFT, sh_t);
    }
    list_a(A_DOUBLE);
    num_s((uint32_t)ui.bar + 1u, s_cat(bar_t, "bar "));
    list_head(bar_t);
    list_a(A_COPY_BAR);
    if (paste && clip_kind == CK_BAR)
        list_p(A_PASTE, ui.pick_paste & 1u ? "locks only" : "bar");
    list_a(A_CLEAR_BAR);
    list_a(A_DUP_BAR);
    list_a(A_DEL_BAR);
}
/* HOME: the page's own first (Song: the song; Arrange: the scenes), then RANDOMIZE SOUNDS and ALL NOTES OFF
 * (the projects moved to GLO's list) */
static void list_home(int keep)
{
    static char scl_t[12], vs_t[8], ht_t[12];
    if (keep == P_GARDEN) {
        static char ev_t[8];
        list_head("beat machine");
        list_p(A_GDN_STYLE, GEN_STYLE_N[pats.gen.style % NGEN_STYLE]);
        list_p(A_GDN_MODE, (GEN_FLAGS(pats.gen) & GEN_FL_GROOVE_ONLY) ? "groove only" : "full template");
        list_a(A_GDN_PLANT);
        list_a(A_GDN_PLANT_STATIC);
        list_a(A_GDN_GROW_SONG);
        list_a(A_GDN_FREEZE);
        list_head("perform");
        list_a(A_GDN_FILL);
        list_p(A_GDN_BREAK, (GEN_FLAGS(pats.gen) & GEN_FL_BREAK) ? "breakdown" : "drop (full)");
        list_a(A_GDN_SWAP);
        list_a(A_GDN_UNLOCK);
        if (!pats.gen.evolve)
            s_cat(ev_t, "freeze");
        else
            num_s(pats.gen.evolve, ev_t);
        list_p(A_GDN_EVOLVE, ev_t);
        list_p(A_GDN_PRATE, GEN_PRATE_N[pats.gen.prog_rate & 3]);
        list_head("history");
        if (gen_hist.count) {
            char *e = num_s((uint32_t)gen_hist.cursor + 1u, s_cat(ht_t, "H"));
            num_s(gen_hist.count, s_cat(e, "/"));
        } else
            s_cat(ht_t, "empty");
        list_p(A_GDN_HIST, ht_t);
        list_a(A_GDN_RESEED);
        list_a(A_GDN_ANCHOR);
        list_a(A_GDN_SNAP);
        list_head("quest");
        list_p(A_GDN_WORLD, WORLD_NAME[garden_world % GW_N]);
        list_a(A_GDN_ROLL);
        list_a(A_GDN_RESET);
        num_s(garden_seed, vs_t);
        list_p(A_GDN_VSEED, vs_t);
    }
    for (int i = keep == P_GARDEN ? 2 : 0; i < 2; i++)   /* (the Garden: no song, no scenes) */
        if ((i == 0) == (keep == P_SONG)) {
            list_head("song");
            list_a(A_PLAY_SONG);
            list_p(A_LOOP_LEAD, loop_lead == 2 ? "2 bars" : loop_lead == 8 ? "8 bars" : "4 bars");
            if (ui.name_slot < pats.song.len) {      /* the slot picked: a riser into it, its tail after */
                const song_slot_t *sl = &pats.song.slot[ui.name_slot];
                list_p(A_RISE, RISE_NAME[sl->rise]);
                if (sl->rise)
                    list_p(A_TAIL, TAIL_NAME[slot_tail(sl)]);
            }
            list_a(A_INSERT_SLOT);
            list_a(A_DUP_SLOT);
            list_a(A_DELETE_SLOT);
            list_a(A_CLEAR_SONG);
        } else {
            list_head("scenes");
            list_p(A_SCENE_AT, proj.rsv[2] & SCENES_AT_END ? "T1 end" : "next bar");
            list_a(A_COPY_SCENE);
            if (scene_clip && scene_clip - 1 != cur_scene() && pats.scene[scene_clip - 1].used) {
                num_s((uint32_t)scene_clip, s_cat(scl_t, "from S"));
                list_act(A_PASTE_SCENE, scl_t, LK_ACTION);
            }
            list_a(A_CLEAR_SCENE);
        }
    list_head("other");
    list_a(A_RANDOM_SOUNDS);
    list_a(A_PANIC);
}
/* EDIT: the sound's actions (EDIT only: the other buttons' lists are their knobs) */
static void list_sound(int trk)
{
    static char slot_t[24], fol_t[24], kit_t[24], nm[NTRK][16], from_t[24], key_t[24];
    int sc = snd_clip ? snd_clip - 1 : -1, paste = sc >= 0 && sc != trk && sc < NTRK && is_drum(sc) == is_drum(trk);
    if (trk == AUX_BRAIN) {
        list_head("follow");
        for (int t = 0; t < NTRK; t++) {
            s_cat(num_s((uint32_t)t + 1u, s_cat(nm[t], "T")), " FOLLOWS");
            list_add(nm[t], FOLLOW_NAME[proj.trk[t].par[TP_BRAIN] % NBM], LK_PICK, A_FOLLOW);
        }
    } else if (is_drum(trk)) {                     /* the key's play mode, then the kit's */
        list_head("key");
        list_p(A_PLAYMODE, PM_NAME[proj.trk[trk].par[TP_DRUM(ui.dsound % DL_NSOUND, DP_MODE)] % NPM]);
        list_act(A_COPY_KEY, DL_SOUND_NAME[ui.dsound % DL_NSOUND], LK_ACTION);
        if (key_clip && key_clip - 1 < NTRK && is_drum(key_clip - 1) &&
            (key_clip - 1 != trk || key_clip_k != ui.dsound % DL_NSOUND)) {
            char *e = s_cat(key_t, "from ");
            if (key_clip - 1 != trk)
                e = s_cat(num_s((uint32_t)key_clip, s_cat(e, "T")), " ");
            s_cat(e, DL_SOUND_NAME[key_clip_k % DL_NSOUND]);
            list_act(A_PASTE_KEY, key_t, LK_ACTION);
        }
        list_head("kit");
        kit_label(ui.pick_kit % NKITS, kit_t);
        list_p(A_KIT, kit_t);
        kit_label(NFKITS + ui.pick_kslot % NUSER_KITS, slot_t);
        list_p(A_SAVE_KIT, slot_t);
        list_a(A_SCRAMBLE);
        list_a(A_COPY_SOUND);
        if (paste) {
            num_s((uint32_t)sc + 1u, s_cat(from_t, "from T"));
            list_act(A_PASTE_SOUND, from_t, LK_ACTION);
        }
        list_p(A_ENGINE, EG_NAME[ui.pick_engine % NENGINE]);
        list_midi_out(trk);
    } else if (!is_aux(trk)) {
        list_head("sound");
        int np = preset_count();
        if (np > 0) {
            list_p(A_PRESET_CAT, PCAT_N[ui.pcat & 7]);
            list_p(A_PRESET, preset_name_of(ui.pick_preset % np));
        }
        if (is_flora(trk))
            list_p(A_FLORA_TYPE, FL_TYPE_N[ui.pick_ftype % NFL_TYPE]);
        list_p(A_ENGINE, EG_NAME[ui.pick_engine % NENGINE]);
        list_a(A_SCRAMBLE);
        {                                            /* "U3 BASS 2", "U4 (empty)": as the kits' */
            int u = ui.pick_slot % NUSER_PRESETS;
            char *e = num_s((uint32_t)u + 1u, s_cat(slot_t, "U"));
            if (user_name[u][0])
                s_cat(s_cat(e, " "), user_name[u]);
            else
                s_cat(e, " (empty)");
        }
        list_p(A_SAVE_PRESET, slot_t);
        list_a(A_INIT);
        list_a(A_COPY_SOUND);
        if (paste) {
            num_s((uint32_t)sc + 1u, s_cat(from_t, "from T"));
            list_act(A_PASTE_SOUND, from_t, LK_ACTION);
        }
        s_cat(fol_t, FOLLOW_NAME[proj.trk[trk].par[TP_BRAIN] % NBM]);
        list_p(A_FOLLOW, fol_t);
        if (is_midi(trk)) {                          /* its knobs' CCs (its notes always go out: no MIDI OUT) */
            list_head("MIDI");
            list_midi_ch(trk);
            for (int k = 0; k < 8; k++) {
                static char v[8][4];
                num_s(proj.trk[trk].par[midi_cc_par(k)] % NMIDI_CC, v[k]);
                list_add(str_nth(MIDI_CC_ROWS, k), v[k], LK_PICK, A_MIDI_CC);
            }
        } else
            list_midi_out(trk);
    }
}
/* a slot's value pr past its page's knobs (a track's values par; none: "-"), its name in capitals: its list row */
static void list_slot_row(const uint8_t *par, int pr, char *nm, char *vt, int act)
{
    const tp_info_t *in = tp_info_par(pr, par);
    char num[16], unit[6];
    if (in->name[0] == '-')
        return;
    for (int c = 0; c < 11 && in->name[c]; c++)
        nm[c] = (char)(in->name[c] >= 'a' && in->name[c] <= 'z' ? in->name[c] - 32 : in->name[c]), nm[c + 1] = 0;
    tp_text_par(pr, par[pr], par, num, unit);
    vt[0] = 0;
    s_cat(unit[0] ? s_cat(s_cat(vt, num), unit[0] == '%' ? "" : " ") : s_cat(vt, num), unit);
    list_add(nm, vt, LK_PICK, act);
}
/* effect ef (the reverb in mode md) would find its memory in a slot page's slot, its own counted free (engine_fits:
 * PRESETS and the list offer only these) */
static int slot_fits(int pg, int ef, int md)
{
    int st, q = slot_page(pg, &st);
    const int send = st < 0 ? 2 : is_fx(st);
    if (ef == EF_DELAY)                          /* (a delay: what its default time needs at the tempo now) */
        return engine_fits(st, q, efx_delay_blocks(EFX[EF_DELAY].def[0], EFX[EF_DELAY].xdef[0], seq_tempo(&seq), 0, send));
    return engine_fits(st, q, efx_need(ef, md, send));
}
/* a slot page's list: the catalog in its groups (the one in use marked; "no memory", dimmed and refused, beside what
 * would find none where the slot is: slot_fits), the effect's extras, a send's filter and FX I's feed into FX II */
static void list_slot(int pg)
{
    static char nm[4][12], vt[4][16], hp[8], lp[8], fd[8];
    uint8_t mp[NTP];
    int st, q, g = EFG_NONE;
    const uint8_t *par = slot_vals(pg, mp, &st, &q);
    const int cur = par[TP_SLOT[q][SL_EF]] % NEF;
    for (int ef = 0; ef < NEF; ef++) {
        if (EFX[ef].group != g)
            list_head(EFG_NAME[g = EFX[ef].group]);
        list_add(EFX[ef].name, ef == cur ? "in use" : slot_fits(pg, ef, EFX[ef].xdef[0]) ? 0 : "no memory", LK_ACTION,
                 A_EFFECT);
    }
    if (efx_knob_name(cur, 3))
        list_head("more knobs");
    for (int r = 0; r < 4; r++)
        list_slot_row(par, TP_SLOT[q][SL_X1 + r], nm[r], vt[r], A_SLOT_X1 + r);
    if (st >= 0 && is_fx(st)) {
        par = proj.trk[st].par;
        list_head("send");
        num_s(par[TP_FENV], hp);
        num_s(par[TP_CUT], lp);
        list_p(A_FX_HP, hp);
        list_p(A_FX_LP, lp);
        if (st == AUX_FX1) {
            num_s(par[TP_SEND2], fd);
            list_p(A_FX_SEND, fd);
        }
    }
}
/* GLO's pages but Setup: their knobs, page by page; Master out's settings with its knobs (Master FX's own list:
 * list_slot) */
static void list_mix(int g)
{
    static char by[8], rel[12], lev[8], pol[8], dk[12], tl[12], bt[8], bd[8], bw[8], bdu[8];
    int trk = sel_trk();
    for (int gi = 0; gi < group_n(g); gi++) {
        int p = grp_page(g, gi);
        if (p == P_SETUP || p == P_STATUS || fx_page(p))   /* (FX I and FX II: their own lists, the effects) */
            continue;
        list_page_section(p);
        if (p == P_MIX && !is_aux(trk) && !is_drum(trk)) {
            char un[8];
            tp_text_par(TP_DUCK, proj.trk[trk].par[TP_DUCK], proj.trk[trk].par, dk, un);
            if (un[0]) s_cat(dk, un);
            list_p(A_TRK_DUCK, dk);
            tp_text_par(TP_TILT, proj.trk[trk].par[TP_TILT], proj.trk[trk].par, tl, un);
            if (un[0]) s_cat(tl, un);
            list_p(A_TRK_TILT, tl);
            list_head("perform");
            list_p(A_CTRL_ALL, ui.ctrl_all ? "on" : "off");
            list_p(A_FILL_LIVE, seq.fill_live ? "on" : "off");
            list_p(A_FILL_AUTO, FILL_AUTO_N[pats.glitch.rsv[0] & 3u]);
            list_a(A_PERF_SNAP);
            list_a(A_PERF_RELOAD);
        }
        if (p == P_MASTER) {
            list_p(A_BUS_FLAVOR, MBUS_NAME[pats.glitch.bus_flavor % NMBUS]);
            list_p(A_BUS_AB, pats.glitch.bus_ab ? "B active" : "A bypass");
            num_i(pats.glitch.bus_tone, bt);
            num_i(pats.glitch.bus_drive, bd);
            num_i(pats.glitch.bus_width, bw);
            num_i(pats.glitch.bus_dust, bdu);
            list_p(A_BUS_TONE, bt);
            list_p(A_BUS_DRIVE, bd);
            list_p(A_BUS_WIDTH, bw);
            list_p(A_BUS_DUST, bdu);
            num_i(proj.master[MS_POLISH], pol);
            list_p(A_POLISH, pol);
        }
        if (p == P_MASTER3) {
            char *e = num_i((int32_t)(master_pump_ms(proj.master[MS_PUMP_REL]) + 0.5f), rel);
            s_cat(e, " ms");
            num_i(proj.master[MS_LEVEL], lev);
            list_p(A_PUMP_BY, pump_by_text(proj.master[MS_PUMP_BY], by));
            list_p(A_PUMP_REL, rel);
            list_p(A_PUMP_ACC, proj.master[MS_PUMP_ACC] ? "on" : "off");
            list_p(A_LEVEL, lev);
        }
    }
}
/* GLO's Setup and Debug: the FM-1's own settings, Bluetooth first */
static void list_setup(int g)
{
    static char bmid_t[24], baud_t[24], kg_t[12];
    list_add("VERSION " APP_VERSION, 0, LK_NOTE, 0);   /* (first, seen on opening: large type has no room for it on
                                                      * the page) */
    {                                                /* the project's tempo, where a tester looked for it first
                                                      * (2026-12-04; HOME's KNOB 1 too) */
        static char tt[16];
        const char tenth[2] = {(char)('0' + proj.tempo_x10 % 10u), 0};
        s_cat(s_cat(s_cat(num_i((int32_t)(proj.tempo_x10 / 10u), tt), "."), tenth), " BPM");
        list_p(A_TEMPO, tt);
    }
    list_head("Bluetooth");
    list_p(A_BT_MIDI, bt.midi ? "on" : "off");        /* (two pairs: on / off, then
                                                       * where devices are chosen) */
    bt_dev_text(bmid_t, "choose", "BT MIDI off");
    list_act(A_BT_DEVICE, bmid_t, LK_ACTION);
    list_p(A_BT_AUDIO, bt.want ? "on" : "off");
    bt_adev_text(baud_t);
    list_act(A_BT_ADEV, baud_t, LK_ACTION);
    list_head("USB and MIDI");
    list_p(A_USB_AUDIO, USBA_NAME[proj.usb_full < 3u ? proj.usb_full : 0u]);
#if FM1B_USB_HOST
    list_p(A_USB_HOST, plat_usb_host_state() ? "MIDI host" : "computer");
#endif
    list_page_knobs(P_SETUP, 6u);                    /* CLOCK, NOTES */
    list_p(A_CC_IN, proj.rsv[3] & CC_IN_ENDLESS ? "relative" : "absolute");
    list_p(A_OTHER_CH, proj.rsv[3] & OTHER_CH_OFF ? "ignore" : "selected track");
    list_p(A_CC_OUT, proj.rsv[2] & CC_OUT_OFF ? "off" : "on");
    list_p(A_SCENES_OUT, proj.rsv[2] & SCENES_OUT ? "on" : "off");
    list_head("SoundPlant");
    list_page_knobs(P_SETUP, 9u);                    /* LIGHTS, THEME */
    list_p(A_LARGE_TYPE, !large_type() ? "off" : LFONT_L.p ? "on" : "on (reinstall)");
    list_p(A_MOTION, proj.rsv[3] & MOTION_STILL ? "still" : "smooth");
    list_p(A_AUTOSAVE, proj.rsv[2] & AUTOSAVE_OFF ? "off" : "on");
    list_p(A_LOOP_FREE, proj.rsv[2] & LOOP_FREE ? "drift" : "in time");
    if (glide_bars())
        s_cat(s_cat(num_s((uint32_t)glide_bars(), kg_t), " bar"), glide_bars() > 1 ? "s" : "");
    list_p(A_GLIDE, glide_bars() ? kg_t : "off");
    list_p(A_MOD_VIEW, proj.rsv[3] & MOD_VIEW_OFF ? "off" : "on");
    {                                                /* the CPU's clock from the next start (project.c app_cpu_396): as
                                                      * chosen, "(restart)" while this start runs at the other */
        static const char *const CPU_TEXT[4] = {"360 MHz", "396 MHz", "360 MHz (restart)", "396 MHz (restart)"};
        const int want = (proj.rsv[3] & CPU_396) != 0;
        list_p(A_CPU, CPU_TEXT[want | (want != plat_cpu_396()) << 1]);
    }
    if (group_n(g) > 6)
        list_page_knobs(P_STATUS, 15u);
    list_a(A_PANIC);
}
static int list_is_setup(int p) { return p == P_SETUP || p == P_STATUS; }
static void list_build(void)
{
    int keep = ui.page, g = page_group(keep), trk = sel_trk(), b = PAGE_BTN[g].btn, knobs = 1, heads, i, j;
    static char rm[NDRUM][16], keep_t[12];
    lst.n = 0;
    if (lst.bt) {
        if (lst.bt == 1)
            list_bt_audio();
        else
            list_bt_dev();
        if (lst.sel >= lst.n)
            lst.sel = (uint8_t)(lst.n ? lst.n - 1 : 0);
        if (lst.row[lst.sel].kind == LK_NOTE && lst.n > 1)
            lst.sel = 1;                             /* (the note is never picked) */
        return;
    }
    if (steps_page(keep) && ui.held && is_seqt(trk)) {   /* a step held + SEL: its notes, to remove */
        const step_t *st = pat_st(&pats, tpat(trk), step_shown(ui.held_first));
        if (is_drum(trk)) {                           /* each sound on the step, by key */
            for (int i = 1, r = 0; i <= NDRUM; i++)
                if (kit_has(st, i)) {
                    s_cat(s_cat(rm[r], "REMOVE "), DL_SOUND_NAME[i - 1]);
                    list_add(rm[r++], 0, LK_ACTION, A_REMOVE_NOTE);
                }
            list_clip_step();
            return;
        }
        for (int i = 0; i < SN && st->note[i]; i++) {
            char *e = s_cat(rm[i], "REMOVE ");
            if (is_drum(trk))
                s_cat(e, DL_SOUND_NAME[(st->note[i] - 1) % DL_NSOUND]);
            else if (trk == AUX_PUNCH)
                s_cat(e, PX_VALID(st->note[i] - 1) ? PUNCH_NAME[(st->note[i] - 1) & 15] : "fx");
            else if (pl_type(trk) == PL_RAND)
                s_cat(e, "slot");
            else
                note_name(st->note[i], e);
            list_add(rm[i], 0, LK_ACTION, A_REMOVE_NOTE);
        }
        list_clip_step();
        return;
    }
    if (keep == P_MOD) {
        list_mod();
        knobs = 0;
    } else if (steps_page(keep) && trk == AUX_WEAVE) {     /* WEAVE: its pattern cleared */
        list_a(A_CLEAR_NOTES);
    } else if (steps_page(keep)) {
        if (is_seqt(trk))
            list_steps(trk);
    } else if (keep == P_GEN || keep == P_GEN2) {
        if (!is_aux(trk)) {
            const gen_trk_t *g = &pats.gen.trk[trk];
            static char oct_t[8], gh_t[12];
            list_head("generative");
            if (g->mode != GEN_OFF) {
                list_a(A_GEN_BAKE);
                list_a(A_GEN_RESEED);
                list_a(A_GEN_ANCHOR);
                if (seq.gen[trk].snap_valid)
                    list_a(A_GEN_SNAP);
            }
            if (gen_hist.count) {
                char *e = num_s((uint32_t)gen_hist.cursor + 1u, s_cat(gh_t, "H"));
                num_s(gen_hist.count, s_cat(e, "/"));
                list_p(A_GDN_HIST, gh_t);
            }
            num_i((int)(g->oct <= 4 ? g->oct : 2) - 2, oct_t);
            list_p(A_GEN_OCT, oct_t);
            list_p(A_GEN_MOTION, GEN_MOTION_N[g->trate % NGEN_MOTION]);
        }
    } else if (keep == P_CHORD || keep == P_CHORD2) {
        static const char *const ASPD_N[4] = {"1/8", "1/16", "1/16T", "1/32"};
        static const char *const APAT_N[6] = {"up", "down", "updn", "conv", "rand", "synco"};
        static const char *const BAR_N[3] = {"2 bars", "4 bars", "8 bars"};
        static char co_t[8], cg_t[8], sp_t[8], sd_t[8];
        const chord_cfg_t *c = &pats.chord;
        list_head("chord progression gen");
        list_a(A_CH_GEN_PROG);
        list_a(A_CH_RETIME);
        list_a(A_CH_MUTATE);
        list_p(A_CH_CTYPE, CTYPE_N[c->prog_type % NCTYPE]);
        list_p(A_CH_RHYTHM, CRHYTHM_N[c->prog_rhythm % NCRHYTHM]);
        list_p(A_CH_BARS, BAR_N[c->prog_bars % 3]);
        num_s(c->prog_spice, sp_t);
        list_p(A_CH_SPICE, sp_t);
        num_s(c->prog_seed, s_cat(sd_t, "#"));
        list_p(A_CH_SEED, sd_t);
        list_head("chord studio");
        list_p(A_CH_BRAIN, c->brain_lock ? "on" : "off");
        list_p(A_CH_LATCH, c->latch ? "on" : "off");
        num_i((int)(c->oct <= 4 ? c->oct : 2) - 2, co_t);
        list_p(A_CH_OCT, co_t);
        list_p(A_CH_ASPD, ASPD_N[c->r_arp_spd & 3]);
        list_p(A_CH_APAT, APAT_N[c->r_arp_pat % 6]);
        s_cat(num_s(c->gravity, cg_t), "%");
        list_p(A_CH_GRAV, cg_t);
    } else if (keep == P_THROWS) {
        static const char *const ST_N[3] = {"scale", "semi", "fifth"};
        static char gp_t[8];
        list_head("glitch lab");
        list_a(A_GL_BAKE);
        num_s((uint32_t)(pats.glitch.gate_pat & 7) + 1u, s_cat(gp_t, "G"));
        list_p(A_GL_GATE, gp_t);
        list_p(A_GL_STAIR, ST_N[pats.glitch.stair_mode % 3]);
        list_head("perform");
        list_p(A_FILL_LIVE, seq.fill_live ? "on" : "off");
        list_p(A_FILL_AUTO, FILL_AUTO_N[pats.glitch.rsv[0] & 3u]);
        list_p(A_CTRL_ALL, ui.ctrl_all ? "on" : "off");
        {
            static char mv[4][6];
            for (int mi = 0; mi < 4; mi++) {
                num_s(ui.perf_macro[mi], mv[mi]);
                list_p(A_MACRO_0 + mi, mv[mi]);
            }
        }
        list_a(A_PERF_SNAP);
        list_a(A_PERF_RELOAD);
    } else if (keep == P_WEAVE) {
        if (wv_from(trk)) {
            int to = pat_first_empty(trk);
            if (to >= 0)
                num_s((uint32_t)to + 1u, s_cat(keep_t, "P"));
            else
                s_cat(keep_t, "all full");
            list_act(A_WEAVE, keep_t, LK_ACTION);
        }
    } else if (keep == P_ARRANGE || keep == P_SONG || keep == P_GARDEN) {
        list_home(keep);
    } else if (slot_pg(keep) >= 0 || (b == B_EDIT && is_fx(trk))) {
        list_slot(slot_pg(keep) >= 0 ? keep : fx_pg(trk));
        knobs = 0;
    } else if (b == B_ENV && !is_aux(trk)) {
        int fq = ftype_param(trk, keep);
        const tp_info_t *fi = tp_info_par(fq, proj.trk[trk].par);
        if (is_drum(trk)) {                          /* the key's filter and the kit's bus (on: dynamic, or off), on
                                                      * all four pages */
            fq = TP_DRUM(ui.dsound % DL_NSOUND, DP_FTYPE);
            fi = tp_info_par(fq, proj.trk[trk].par);
            list_add("SOUND FILTER", fi->names[proj.trk[trk].par[fq] % (fi->hi + 1u)], LK_PICK, A_FTYPE);
            list_p(A_KIT_FILTER, proj.trk[trk].par[TP_FTYPE] == FT_DYNAMIC ? "on" : "off");
        } else
            list_p(A_FTYPE, fi->names[proj.trk[trk].par[fq] % (fi->hi + 1u)]);
    } else if (sl_page()) {
        sl_t v;
        char at[12], from[4];
        s_cat(at, "-");
        if (sl_now(&v))
            num_s((uint32_t)v.k + 1u, s_cat(at, "slice "));
        num_s(4u << ui.sl_start, from);
        list_act(A_SL_ADD, at, LK_ACTION);
        list_act(A_SL_REMOVE, at, LK_ACTION);
        list_p(A_SL_START, from);
        list_a(A_SL_SAMPLE);
        knobs = 0;
    } else if (b == B_EDIT) {
        list_sound(trk);
    } else if (b == B_GLO) {
        list_projects();
        if (list_is_setup(keep))
            list_setup(g);
        else
            list_mix(g);
        knobs = 0;
    }
    if (knobs) {                                     /* the button's knobs, page by page (FX: the page's own) */
        if (b == B_FX) {
            if (keep == P_SENDS) {                   /* (the two effects the sends feed: their pages, GLO's) */
                list_act(A_GO_FX1, fx_label(AUX_FX1), LK_ACTION);
                list_act(A_GO_FX2, fx_label(AUX_FX2), LK_ACTION);
            }
            list_page_section(keep);
        }
        else {
            for (int gi = 0; gi < group_n(g); gi++) {
                const int pg = grp_page(g, gi);
                if (pg == P_SLICES)                  /* (its knobs are its own page's) */
                    continue;
                list_page_section(pg);
                if (b == B_ENV && (pg == P_MENV1 || pg == P_MENV2))   /* (its target, sustain, loop) */
                    list_menv(pg - P_MENV1);
                if (b == B_EDIT && pg == P_SUB && is_flora(trk)) {   /* (Mix's sub level, and here its wave) */
                    static char nm[12], vt[16];
                    list_slot_row(proj.trk[trk].par, TP_KSUB, nm, vt, A_SUBWAVE);
                }
            }
        }
    }
    for (i = j = 0; i < lst.n; i++)
        j += lst.row[i].kind != LK_HEAD;
    heads = j > LIST_SHOWN || keep == P_MOD;         /* the sections' names only where the list is longer than the
                                                      * screen (and none with nothing under it); the MOD page's always
                                                      * (its "this lane" names the lane picked) */
    for (i = j = 0; i < lst.n; i++)
        if (lst.row[i].kind != LK_HEAD || (heads && i + 1 < lst.n && lst.row[i + 1].kind != LK_HEAD))
            lst.row[j++] = lst.row[i];
    lst.n = (uint8_t)j;
    if (lst.sel >= lst.n)
        lst.sel = (uint8_t)(lst.n ? lst.n - 1 : 0);
}
static void glyph_enter(int32_t x, int32_t y, uint16_t c)
{
    cv_rect(x + 8, y, 2, 7, c);
    cv_rect(x + 2, y + 5, 8, 2, c);
    cv_rect(x + 2, y + 3, 1, 6, c);
    cv_rect(x + 1, y + 4, 1, 4, c);
    cv_rect(x, y + 5, 1, 2, c);
}
static void glyph_pick(int32_t x, int32_t y, uint16_t c)
{
    for (int j = 0; j < 4; j++)
        cv_rect(x + j, y + j, 1, 9 - 2 * j, c);
}
#define LIST_Y HDR_H
#define LIST_H (FOOT_Y - LIST_Y)
#define LIST_VIS (LARGE ? LIST_H : LIST_SHOWN * LIST_RH)
static int list_rh(int i) { return lst.row[i].kind == LK_HEAD ? LIST_HH : LIST_RH; }
static int list_span(int a, int b)                /* rows a..b's height */
{
    int h = 0;
    for (int i = a; i <= b && i < lst.n; i++)
        h += list_rh(i);
    return h;
}
/* the row picked in view, with its section's name when it is the first of a section; open: from its section's
 * name, the list filling the screen (as far up as there is room) */
static void list_scroll(int open)
{
    int s = lst.sel, t = lst.top;
    if (open || t > s)
        t = s;
    if (t == s && s && lst.row[s - 1].kind == LK_HEAD)
        t--;
    if (open)
        while (t > 0 && list_span(t - 1, lst.n - 1) <= LIST_VIS)
            t--;
    while (t < s && list_span(t, s) > LIST_VIS)
        t++;
    lst.top = (uint8_t)t;
}
/* The selection's ring: a rounded outline of a box at a sub-pixel place (1/16 px), drawn from each pixel's distance to its
 * centre line (the box inset half a pixel): a core a pixel wide that stays a pixel wide as it moves and, in a theme with
 * glow, a halo outside it. A straight side is a run of one coverage a row (or a column), a corner a quarter of a circle
 * a pixel at a time, so a ring costs its perimeter and no more. */
typedef struct { uint32_t cs; unsigned g; } ring_t;      /* the colour spread (vec_sp) and the halo's strength of 32 */
static unsigned ring_cov(int d, unsigned g)              /* of 32 at d (1/16 px) outside the line (inside: below 0) */
{
    unsigned core = (unsigned)(d < 0 ? -d : d) < 16u ? 32u * (16u - (unsigned)(d < 0 ? -d : d)) >> 4 : 0u,
             halo = d > 0 && d < 32 ? g * (unsigned)(32 - d) >> 5 : 0u;
    return core + halo - (core * halo >> 5);
}
static void ring_px(uint16_t *px, uint32_t cs, unsigned a)
{
    uint32_t p = vec_sp(swap16(*px));
    *px = swap16(vec_un(((p * (32u - a) + cs * a) >> 5) & VEC_MASK));
}
static void ring_hside(int xa, int xb, int yl, int up, const ring_t *k)   /* between the centres xa and xb; the outside up or down */
{
    const int i0 = vec_max((xa + 7) >> 4, 0), i1 = vec_min((xb - 8) >> 4, 239);
    for (int j = vec_max((yl - 64) >> 4, vec_lo()); j <= vec_min((yl + 64) >> 4, vec_hi() - 1); j++) {
        const int jc = j * 16 + 8;
        const unsigned a = ring_cov(up ? yl - jc : jc - yl, k->g);
        uint16_t *row = vec_row(j);
        if (a && row)
            for (int i = i0; i <= i1; i++)
                ring_px(&row[i], k->cs, a);
    }
}
static void ring_vside(int ya, int yb, int xl, int left, const ring_t *k)
{
    const int i0 = (xl - 64) >> 4, n = ((xl + 64) >> 4) - i0 + 1;
    unsigned a[9];
    for (int c = 0; c < n; c++)
        a[c] = ring_cov(left ? xl - ((i0 + c) * 16 + 8) : (i0 + c) * 16 + 8 - xl, k->g);
    for (int j = vec_max((ya + 7) >> 4, vec_lo()); j <= vec_min((yb - 8) >> 4, vec_hi() - 1); j++) {
        uint16_t *row = vec_row(j);
        if (row)
            for (int c = 0; c < n; c++)
                if (a[c] && i0 + c >= 0 && i0 + c < 240)
                    ring_px(&row[i0 + c], k->cs, a[c]);
    }
}
static void ring_corner(int cx, int cy, int sx, int sy, int q, const ring_t *k)   /* the quarter of the circle at (cx, cy) that lies towards (sx, sy) */
{
    const int far = q + 32, near = q > 16 ? q - 16 : 0, inv = 65536 / (2 * q);   /* (inv: 65536/2q, for the distance below) */
    const int j0 = sy < 0 ? (cy - far) >> 4 : cy >> 4, j1 = sy < 0 ? cy >> 4 : (cy + far) >> 4;
    const int i0 = sx < 0 ? (cx - far) >> 4 : cx >> 4, i1 = sx < 0 ? cx >> 4 : (cx + far) >> 4;
    for (int j = vec_max(j0, vec_lo()); j <= vec_min(j1, vec_hi() - 1); j++) {
        const int dy = j * 16 + 8 - cy;
        uint16_t *row = vec_row(j);
        if (!row || dy * sy <= 0)
            continue;
        for (int i = vec_max(i0, 0); i <= vec_min(i1, 239); i++) {
            const int dx = i * 16 + 8 - cx, r2 = dx * dx + dy * dy;
            int d;
            unsigned a;
            if (dx * sx <= 0 || r2 >= far * far || r2 <= near * near)
                continue;
            d = (r2 - q * q) * inv >> 16;                    /* the distance to the circle: its first two terms in r2 - q^2 (a sixteenth of a pixel to 1/4 pixel out) */
            a = ring_cov(d - (d * d * inv >> 16), k->g);
            if (a)
                ring_px(&row[i], k->cs, a);
        }
    }
}
static void sel_ring(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    const ring_t k = {vec_sp(c), theme->glow ? 16u : 0u};
    const int l = x + 8, t = y + 8, rt = x + w - 8, b = y + h - 8, q = r - 8;
    if (t - 64 >= vec_hi() * 16 || b + 64 < vec_lo() * 16)
        return;
    ring_hside(l + q, rt - q, t, 1, &k);
    ring_hside(l + q, rt - q, b, 0, &k);
    ring_vside(t + q, b - q, l, 1, &k);
    ring_vside(t + q, b - q, rt, 0, &k);
    ring_corner(l + q, t + q, -1, -1, q, &k);
    ring_corner(rt - q, t + q, 1, -1, q, &k);
    ring_corner(rt - q, b - q, 1, 1, q, &k);
    ring_corner(l + q, b - q, -1, 1, q, &k);
}
/* The cursor glides: the strip, row, cell or bar tab that is selected is followed by a ring on a spring. The movers
 * are shared by the pages that have one (never two of them are on the screen); a page's key puts them on their
 * target at once when it is entered. The selection itself moves at once; the ring is only what is drawn. */
static mover_t cur_mv[3];
static int32_t cur16(int i, uint32_t key, int to)    /* where mover i is now, 1/16 px, on its way to the pixel `to` */
{
    mover_t *m = &cur_mv[i];
    if (m->ms && m->key == key && m->s.x == (float)to && m->s.to == m->s.x && m->s.v == 0.0f) {   /* (at rest on it: nothing to step) */
        m->ms = an.now;
        return to * 16;
    }
    return mv16(mv_to(m, key, (float)to, W_SNAP));
}
/* The list glides: the picked row's ring and the scroll each follow their row on a spring (one rate, so a ring that
 * holds its place while the list scrolls under it holds it exactly), the rows are drawn where they are in 1/16 px.
 * A list in motion is cut to the rows that fit when it rests; at rest (both on their rows) it is drawn as it always was. */
static mover_t lm_hl, lm_sc;
static int32_t lm_hl16, lm_sc16;                     /* shown: the picked row's and the top row's place in the list, 1/16 px */
static int lm_rest;
static void list_glide(void)
{
    uint32_t key = (uint32_t)ui.page | (uint32_t)lst.bt << 8 | (uint32_t)sel_trk() << 12 | (uint32_t)lst.n << 20 |
                   (uint32_t)LARGE << 28;
    float hl = (float)list_span(0, lst.sel - 1), sc = (float)list_span(0, lst.top - 1);
    lm_hl16 = mv16(mv_to(&lm_hl, key, hl, W_SNAP));
    lm_sc16 = mv16(mv_to(&lm_sc, key, sc, W_SNAP));
    lm_rest = lm_hl16 == mv16(hl) && lm_sc16 == mv16(sc);
}
static void list_paint(void)
{
    int32_t wend = 1, rh1 = LIST_RH - 1, hy16 = 16 + lm_hl16 - lm_sc16, sy0 = cv_y0, sy1 = cv_y1;
    int pill = lst.n && lst.row[lst.sel].kind != LK_HEAD && lst.row[lst.sel].kind != LK_NOTE;
    for (int i = lst.top; i < lst.n && wend - 1 + list_rh(i) <= LIST_VIS; i++)
        wend += list_rh(i);
    if (!lm_rest) {
        cv_y0 = sy0 > cv_oy ? sy0 : cv_oy;
        cv_y1 = sy1 < wend + cv_oy ? sy1 : wend + cv_oy;
    }
    for (int pass = 0; pass < 2; pass++) {
        int32_t cy = 0;
        for (int i = 0; i < lst.n; cy += list_rh(i), i++) {
            int32_t rh = list_rh(i), y16 = 16 + 16 * cy - lm_sc16, fy = y16 & 15, ty16;
            int k = lst.row[i].kind;
            const char *v = lst.row[i].val;
            const int no = k == LK_ACTION && lst.row[i].id == A_EFFECT && v[0] == 'n';   /* (an effect with no memory
                                                      * there: dimmed, SEL refuses it) */
            uint16_t fg;
            if (y16 + 16 * (rh - 1) <= 0 || y16 >= 16 * wend)
                continue;
            if (!pass) {                             /* the rows' panels, then the pill over them */
                if (k != LK_HEAD && k != LK_NOTE)
                    round_y(6, y16, 222, rh1, 5, K_PANEL);
                continue;
            }
            ty16 = 16 * (cap_y(y16 >> 4, LIST_RH - 1, &FONT_S) - 1) + fy;   /* (descenders clear the foot) */
            if (k == LK_HEAD) {                      /* a section's name: small, a rule after it */
                int32_t e = text_y(10, 16 * (cap_y(y16 >> 4, LIST_HH, &FONT_XS) - 1) + fy, &FONT_XS, lst.row[i].name,
                                   K_DIM);
                if (e + 6 < 226)
                    rect_y(e + 6, y16 + 16 * (LIST_HH / 2), 226 - (e + 6), 1, K_FAINT);
                continue;
            }
            if (k == LK_NOTE) {
                text_y(14, ty16, &FONT_S, lst.row[i].name, K_DIM);
                continue;
            }
            fg = no ? K_DIM : K_TEXT;
            {   /* every row alike: its name regular, in capitals; its value bold; at the right ↵ where SEL carries it out
                 * (an action, a choice), ▸ where ALGORITHM changes it at once and SEL only leaves (a setting, a knob) */
                char nm[24];
                uint32_t j;
                int now = k == LK_KNOB || (k == LK_PICK && pick_sets(lst.row[i].id));
                int32_t ne, room, w, gy = ((ty16 + 8) >> 4) + 3;
                for (j = 0; lst.row[i].name[j] && j < sizeof nm - 1u; j++)
                    nm[j] = (char)(lst.row[i].name[j] >= 'a' && lst.row[i].name[j] <= 'z' ? lst.row[i].name[j] - 32
                                                                                          : lst.row[i].name[j]);
                nm[j] = 0;
                const felucca_font_t *nf = &FONT_S;
                if (LARGE && *v && 202 - (14 + text_w(&FONT_S, nm) + 6) < text_w(&LFONT_XS, v)) {
                    nf = &FONT_XS;
                    if (202 - (14 + text_w(nf, nm) + 6) < text_w(&LFONT_XS, v))
                        nf = &LFONT_S;
                }
                ne = text_y(14, nf == &FONT_S ? ty16 : 16 * (cap_y(y16 >> 4, LIST_RH - 1, nf) - 1) + fy, nf, nm, fg);
                room = 202 - (ne + 6);
                if (*v && room > 8) {                /* (too long bold: regular, then 15 px, then cut) */
                    const felucca_font_t *vf = text_w(&FONT_B, v) <= room ? &FONT_B : text_w(&FONT_S, v) <= room ? &FONT_S
                                             : text_w(&LFONT_S, v) <= room ? &LFONT_S : &LFONT_XS;
                    w = text_w(vf, v);
                    text_fit_y(202 - (w < room ? w : room),
                               vf != &FONT_B && vf != &FONT_S ? 16 * (cap_y(y16 >> 4, LIST_RH - 1, vf) - 1) + fy
                                                              : ty16,
                               vf, v, room, fg);
                }
                if (now)
                    glyph_pick(213, gy, fg);
                else if (!no)
                    glyph_enter(208, gy, fg);
            }
        }
        if (!pass && pill)
            sel_ring(6 * 16, hy16, 222 * 16, rh1 * 16, 5 * 16, K_SEL);
    }
    cv_y0 = sy0, cv_y1 = sy1;
    {
        int32_t all = list_span(0, lst.n - 1);
        if (all > LIST_VIS) {
            int32_t th = LIST_VIS - 2, bh = th * LIST_VIS / all;
            int32_t by16 = lm_rest ? 16 * (th * (lm_sc16 >> 4) / all) : th * lm_sc16 / all;
            cv_round(232, 1, 4, th, 2, K_PANEL);
            round_y(232, 16 + by16, 4, bh, 2, K_FAINT);
        }
    }
}
static void draw_list(void)
{
    uint32_t h = hash_u(hash_u(2166136261u, 0x4Cu), lst.sel | (uint32_t)lst.top << 8), i;
    list_build();
    list_glide();
    h = hash_u(h, lst.n);
    h = hash_u(h, (uint32_t)lm_hl16 ^ (uint32_t)lm_sc16 << 16);
    for (i = 0; i < lst.n; i++) {
        h = hash_u(h, lst.row[i].kind | (uint32_t)lst.row[i].id << 4);
        h = hash_s(h, lst.row[i].name);
        h = hash_s(h, lst.row[i].val);
    }
    ui.sig[2] = ui.sig[3] = ui.sig[5] = 0;
    if (h == ui.sig[1])
        return;
    ui.sig[1] = h;
    {                                            /* the picture: the rows that fit MAIN_H and at most 120 more; under a short
                                                  * list the screen is left as it was */
        int32_t h1 = 1;
        for (int k = lst.top; k < lst.n && h1 + list_rh(k) <= MAIN_H; k++)
            h1 += list_rh(k);
        GA_HOLD(!lm_rest);
        pfx_main();
        for (pic_begin(LIST_Y, h1 + 120 < LIST_H ? h1 + 120 : LIST_H, K_BG); pic_next(); pic_send())
            list_paint();
        GA_HOLD(0);
    }
}

/* ------------------------------------------------------- the pages --- */
/* a page's gate: h hashes everything its picture shows; the picture is drawn when that changed, in bands
 * (MAIN_BANDS: the body runs once a band, gfx_soundplant.c pic_next) */
static int begin_main(uint32_t h)
{
    if (h == ui.sig[1])
        return 0;
    ui.sig[1] = h;
    ui.sig[5] = 0;                                   /* (the step record strip over it: drawn again) */
    return 1;
}
#define MAIN_BANDS for (pfx_main(), pic_begin(MAIN_Y, MAIN_H, K_BG); pic_next(); pic_send())
static uint32_t hash_pat(uint32_t h, const tpat_t *p) { return hash_mem(h, p, sizeof *p); }

/* Arrange: eleven rows (the tracks), each its pattern and a playhead, mutes dimmed; the scene big at the right */
#define AR_MH 7                                      /* Arrange's track meters: pixels tall */
/* Arrange in large type: the ten sequenced tracks in two rows of five cells, each its number on its ink (faint:
 * muted), its pattern, "mute" or the sounds the scene mutes, its meter at the right, and at the foot its pattern's
 * bar (the loop bright, the place playing) */
/* a playhead (a pattern's bar): a small pill at a sub-pixel place, lit in a theme with glow */
static void ph_head(int32_t x16, int32_t y, int32_t h, uint16_t c)
{
    cv_pillf(x16, y * 16, 48, h * 16, 16, c);
    met_glow(x16 + 24, y * 16 + h * 8, 56, c);
}
DRAW_FN void arrange_large(const int *mh, const int *amh, const float *ap, int32_t rx, int32_t ry)
{
    for (int tr = 0; tr < NSEQT; tr++) {
        int32_t cw = 44, ch = 38, x = 2 + (tr % 5) * (cw + 4), y = 2 + (tr / 5) * (ch + 4);
          int muted = seq.mute >> tr & 1u, pt = seq.ppat[tr] % NPATT, len = tp_len(tpat(tr)), lf, le;
        int m = tr < NTRK ? mh[tr] : amh[tr - NTRK];
        uint16_t ink = muted ? K_FAINT : trk_ink(tr);
        char nm[8], t[12];
        const felucca_font_t *pf;
        cv_round(x, y, cw, ch, 4, K_PANEL);
        nm[0] = 0;
        if (tr < NTRK)
            num_s((uint32_t)tr + 1u, nm);
        else
            s_cat(nm, tr == AUX_BRAIN ? "CO" : "TH");
        cv_round(x + 3, y + 3, 20, 17, 4, ink);
        text_c(x + 13, cap_y(y + 3, 17, &LFONT_S), &LFONT_S, nm, K_BG);
        num_s((uint32_t)pt + 1u, s_cat(t, "P"));
        pf = text_w(&FONT_XS, t) <= cw - 28 ? &FONT_XS : &LFONT_S;
        text_c(x + 33, cap_y(y + 3, 17, pf), pf, t, muted ? K_FAINT : K_TEXT);
        if (muted)
            cv_text(x + 4, y + 20, &LFONT_XS, "mute", K_DIM);
        else if (tr < NTRK && kit_slot(tr) >= 0 && seq.kmute[kit_slot(tr)]) {
            s_cat(num_s((uint32_t)__builtin_popcount(seq.kmute[kit_slot(tr)]), t), " off");
            cv_text(x + 4, y + 20, &LFONT_XS, t, K_DIM);
        } else if (tr < NTRK) {
            cv_text(x + 4, y + 20, &LFONT_XS, flora_short_tag(proj.trk[tr].par), tr == sel_trk() ? ink : K_DIM);
        }
        if (m > 0) {                                 /* its meter: a bar up the cell's right, under the pattern */
            const int32_t m16 = 10 * m / AR_MH;
            cv_pillf((x + cw - 6) * 16, (y + 32) * 16 - m16, 3 * 16, m16, 24, ink);
            if (m16 > 16)
                met_glow((x + cw - 6) * 16 + 24, (y + 32) * 16 - m16 + 24, 56, ink);
        }
        pat_loop(tpat(tr), &lf, &le);
        if (len > 0 && len <= NSTEP) {                /* the pattern's bar: its length of 64 steps, the loop bright */
            int32_t bw = (cw - 8) * len / NSTEP, bx = x + 4, by = y + ch - 5;
            cv_rect(bx, by, cw - 8, 2, K_PANEL2);
            cv_rect(bx, by, bw, 2, K_LINE);
            cv_rect(bx + bw * lf / len, by, bw * le / len - bw * lf / len, 2, muted ? K_FAINT : trk_tint(tr));
            if (ap[tr] >= 0.0f)
                ph_head((bx + 0) * 16 + mv16((float)(lf == 0 && le == len ? cw - 10 : bw - 3) * ap[tr]), by - 2, 6, trk_ink(tr));
        }
    }
    if (rx >= 0)
        sel_ring(rx, ry, 44 * 16, 38 * 16, 4 * 16, K_SEL);       /* (the selected cell's ring) */
}
static void draw_arrange(void)
{
    int sc = cur_scene(), cue = seq.cue, left = seq_cue_left(&seq), mh[NTRK];
    const int selr = !LARGE && mod_sel() ? NSEQT : sel_trk() < NSEQT ? sel_trk() : -1;   /* the row picked (the MOD row after the tracks) */
    int32_t rx = -1, ry = -1;                    /* its ring: a row's (normal type: ry), a cell's (large type), 1/16 px */
    if (selr >= 0 && LARGE) {
        rx = cur16(0, 0xA1, 2 + selr % 5 * 48);
        ry = cur16(1, 0xA1, 2 + selr / 5 * 42);
    } else if (selr >= 0)
        ry = cur16(0, 0xA0, 2 + selr * 10 + (selr >= NTRK ? 4 : 0) - 1);
    uint32_t h = hash_u(hash_u(2166136261u, 0xA0u), (uint32_t)sc | (uint32_t)cue << 8 | (uint32_t)playing() << 16 |
                                          (uint32_t)sel_trk() << 20 | (uint32_t)seq.cue_end << 24 |
                                          (uint32_t)ui.scene_pg << 25);
    h = hash_u(h, (uint32_t)(left + 1));
    h = hash_u(h, (uint32_t)ry | (uint32_t)rx << 16);
    for (int k = 0; k < NKITM; k++)
        h = hash_u(h, seq.kmute[k]);
    for (int t = 0; t < NTRK; t++) {             /* each track's meter: what it plays now (the header's range, -45 to
                                                  * -9 dB: activity more than level) */
        mh[t] = met_px16(met_run(t, met_peak(t), MET_RATE), -45, -9, AR_MH);
        h = hash_u(h, (uint32_t)mh[t]);
    }
    int amh[2];                                   /* COND and THROW make no sound: a step of theirs playing lights it */
    for (int a = 0; a < 2; a++) {
        const tpat_t *tp = tpat(NTRK + a);
          amh[a] = playing() && !step_empty(pat_st(&pats, tp, eng_step[NTRK + a] % NSTEP)) ? AR_MH * 16 : 0;
        h = hash_u(h, (uint32_t)amh[a] << 4 | (uint32_t)a);
    }
    char t[16];
    float ap[NSEQT];
    for (int tr = 0; tr < NSEQT; tr++) {
        ap[tr] = playing() && !(seq.mute >> tr & 1u) && tp_len(tpat(tr)) > 0 ? ph_pos(tr, tp_len(tpat(tr))) : -1.0f;
        h = hash_u(h, ap[tr] < 0.0f ? 0xFFFFu : (uint32_t)mv16(ap[tr] * 84.0f));
    }
    for (int tr = 0; tr < NSEQT; tr++)
        h = hash_u(h, (uint32_t)seq.ppat[tr] | (uint32_t)eng_step[tr] << 8 | (uint32_t)(seq.mute >> tr & 1u) << 16 |
                          (uint32_t)tp_len(tpat(tr)) << 20 | (uint32_t)tpat(tr)->lstart << 24 | (uint32_t)tpat(tr)->lend << 16);
    for (int tr = 0; tr < NTRK; tr++)
        h = hash_u(h, (uint32_t)proj.trk[tr].par[TP_ENGINE] | (uint32_t)proj.trk[tr].par[TP_E1] << 4 |
                          (uint32_t)proj.trk[tr].par[TP_FTYPE] << 8 | (uint32_t)proj.trk[tr].par[TP_X3] << 16);
    for (int i = 0; i < NSCENE; i++)
        h = hash_u(h, pats.scene[i].used);
    h = hash_u(h, (uint32_t)pats.scene_mod[sc] | (uint32_t)seq.mod_pos << 8 | (uint32_t)seq.mod_pat << 16 |
                      (uint32_t)mod_sel() << 24 | (uint32_t)(seq.mute >> MOD_BIT & 1u) << 25);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        if (LARGE) {                                     /* large type: the tracks as cells (the scenes: the tag) */
            arrange_large(mh, amh, ap, rx, ry);
            continue;
        }
        for (int tr = 0; tr < NSEQT; tr++) {
            int32_t y = 2 + tr * 10 + (tr >= NTRK ? 4 : 0);
            int muted = seq.mute >> tr & 1u, pt = seq.ppat[tr] % NPATT, len = tp_len(tpat(tr));
            uint16_t ink = muted ? K_FAINT : K_DIM;
            char nm[8];
            if (tr < NTRK)
                num_s((uint32_t)tr + 1u, nm);
            else
                s_cat(nm, tr == AUX_BRAIN ? "CO" : tr == AUX_PUNCH ? "TH" : "TP");
            text_r(22, y - 3, &FONT_XS, nm, tr == sel_trk() && !mod_sel() ? K_TEXT : ink);
            if (tr < NTRK ? mh[tr] > 0 : amh[tr - NTRK] > 0) {   /* (its meter, at the left of its number) */
                const int32_t m16 = tr < NTRK ? mh[tr] : AR_MH * 16;
                cv_pillf(4 * 16, (y + 5) * 16 - m16, 3 * 16, m16, 24, muted ? K_FAINT : trk_ink(tr));
                if (m16 > 16 && !muted)
                    met_glow(4 * 16 + 24, (y + 5) * 16 - m16 + 24, 56, trk_ink(tr));
            }
            num_s((uint32_t)pt + 1u, s_cat(t, "P"));
            text_c(37, y - 3, &FONT_XS, t, muted ? K_FAINT : trk_ink(tr));
            cv_rect(52, y + 3, 84, 2, K_PANEL2);         /* (84 px: "mute" fits before the rule at 168) */
            int lf, le, bw = 84 * len / NSTEP;
            pat_loop(tpat(tr), &lf, &le);
            if (len > 0 && len <= NSTEP) {
                if (lf == 0 && le == len)
                    cv_rect(52, y + 3, bw, 2, muted ? K_LINE : trk_tint(tr));
                else {                                   /* a cropped loop: bright inside, the rest of the pattern dim */
                    cv_rect(52, y + 3, bw, 2, K_LINE);
                    cv_rect(52 + bw * lf / len, y + 2, bw * le / len - bw * lf / len, 4, muted ? K_FAINT : trk_tint(tr));
                }
            }
            if (ap[tr] >= 0.0f)                          /* (inside a cropped loop: repeating) */
                ph_head(52 * 16 + mv16((float)(lf == 0 && le == len ? 82 : bw - 3) * ap[tr]), y + 1, 6, trk_ink(tr));
            if (muted)
                cv_text(140, y - 5, &FONT_XS, "mute", K_DIM);   /* (centred on its row's line) */
            else if (tr < NTRK && kit_slot(tr) >= 0 && seq.kmute[kit_slot(tr)]) {   /* its sounds the scene mutes: how many */
                char ko[12];
                s_cat(num_s((uint32_t)__builtin_popcount(seq.kmute[kit_slot(tr)]), ko), " off");
                cv_text(140, y - 5, &FONT_XS, ko, K_DIM);
            } else if (tr < NTRK) {
                cv_text(140, y - 5, &FONT_XS, flora_short_tag(proj.trk[tr].par),
                        tr == sel_trk() && !mod_sel() ? trk_ink(tr) : K_FAINT);
            }
        }
        {                                            /* the MOD track: the scene's MOD pattern ("-" none), its step */
            const int32_t y = 2 + NSEQT * 10 + 4;
            const int muted = seq.mute >> MOD_BIT & 1u, m = pats.scene_mod[sc] % (NPATT + 1);
            const int ml = m ? md_len(&pats.mod[m - 1]) : 0;
            text_r(22, y - 3, &FONT_XS, "MD", mod_sel() ? K_TEXT : muted ? K_FAINT : K_DIM);
            if (m) {                                 /* (the whole pattern across the row, as a track's) */
                num_s((uint32_t)m, s_cat(t, "P"));
                text_c(37, y - 3, &FONT_XS, t, muted ? K_FAINT : theme->aux);
                cv_rect(52, y + 3, 84, 2, muted ? K_LINE : K_DIM);
                if (playing() && !muted && seq.mod_pat == m - 1 && ml > 0)
                    cv_round(52 + 82 * (seq.mod_pos % ml) / (ml > 1 ? ml - 1 : 1), y + 1, 3, 6, 1, theme->aux);
            } else
                text_c(37, y - 3, &FONT_XS, "-", K_FAINT);
            if (muted)
                cv_text(140, y - 5, &FONT_XS, "mute", K_DIM);   /* (centred on its row's line) */
        }
        if (ry >= 0)
            sel_ring(1 * 16, ry, 166 * 16, 11 * 16, 4 * 16, K_SEL);   /* (the picked row's ring) */
        cv_rect(168, 4, 1, 112, K_LINE);
        text_c(204, 8, &FONT_XS, cue == 0xFF || cue == sc ? "scene" : seq.cue_end ? "at T1 end" : "next bar", K_DIM);
        num_s((uint32_t)sc + 1u, t);
        text_c(204, 24, &FONT_L, t, playing() ? K_NOW : K_TEXT);
        if (cue != 0xFF && cue != sc) {
            num_s((uint32_t)cue + 1u, t);
            text_c(204, 62, &FONT_B, t, K_TEXT);
            if (left >= 0) {                         /* when it comes: the beats left, a bar counting down */
                int span = seq.cue_end ? (int)seq.bar_len : 16, beats = (left + 4) / 4;
                s_cat(num_s((uint32_t)beats, s_cat(t, "in ")), beats == 1 ? " beat" : " beats");
                text_c(204, 74, &FONT_XS, t, K_DIM);
                cv_rect(180, 87, 48, 2, K_PANEL2);
                cv_rect(180, 87, 48 * (left + 1) / (span > 0 ? span : 16), 2, K_NOW);
            }
        }
        for (int i = 0; i < NSCENE; i++) {               /* the 32 scenes, the white keys' page marked at its left */
            int32_t x = 176 + (i % 8) * 7, y = 92 + (i / 8) * 7;
            cv_round(x, y, 5, 5, 1, pats.scene[i].used ? (i == sc ? K_NOW : K_DIM) : K_LINE);
            if (i == cue && cue != sc)
                cv_frame(x, y, 5, 5, 1, K_TEXT, K_BG);
        }
        cv_rect(172, 92 + ui.scene_pg * 14, 2, 12, K_DIM);
    }
}

DRAW_FN void draw_song(void)
{
    const song_t *sg = &pats.song;
    int cur = ui.name_slot <= sg->len ? ui.name_slot : sg->len, top = (cur / 16) * 16, pp = seq.song_pos;
    uint32_t h = hash_u(hash_u(2166136261u, 0x50u), (uint32_t)cur | (uint32_t)sg->len << 8 | (uint32_t)sg->loop << 16 |
                                          (uint32_t)(seq.song_on && playing() ? pp + 1 : 0) << 20);
    static mover_t fm;
    char t[16];
    float fill = 0.0f;                               /* the playing slot's way through, 0..40 px: its bars and the bar's sixteenths */
    if (seq.song_on && playing() && pp < sg->len) {
        int reps = sg->slot[pp].rep ? sg->slot[pp].rep : 1, left = seq.song_rep ? seq.song_rep : 1;
        int32_t six = (int32_t)(reps - (left > reps ? reps : left)) * 16 + (int32_t)(seq.bar16 & 15u);
        fill = mv_to(&fm, (uint32_t)pp + 1u, (float)(six * 40) / (float)(reps * 16), W_GLIDE);
    } else
        mv_to(&fm, 0u, 0.0f, W_GLIDE);
    h = hash_u(h, (uint32_t)mv16(fill) | (uint32_t)ui.scene_pg << 16 | (uint32_t)(seq.cl_on && playing()) << 24 |
                      (uint32_t)seq.cl_slot << 25);
    for (int i = top; i < top + 16 && i < sg->len; i++)
        h = hash_u(h, sg->slot[i].scene | (uint32_t)sg->slot[i].rep << 8 | (uint32_t)sg->slot[i].rise << 16);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        if (!sg->len) {
            text_c(120, LY(40, 18), &FONT_B, "No scenes in the song yet", K_TEXT);
            text_c(120, LY(62, 48), LY(&FONT_S, F_CAP), ui.scene_pg ? "Press a white key to add scene 17-32" : "Press a white key to add scene 1-16", K_DIM);
            continue;
        }
        for (int i = top; i < top + 16 && i <= sg->len; i++) {
            int32_t x = 8 + (i - top) % 4 * 57, y = 6 + (i - top) / 4 * 27;
            int on = seq.song_on && playing() && i == pp;
            if (i == sg->len) {
                                cv_frame(x, y, 52, 22, 5, i == cur ? K_SEL : K_LINE, K_BG);
                text_c(x + 26, cap_y(y, 22, F_CAP), F_CAP, sg->loop ? "loop" : "stop", K_DIM);
                continue;
            }
            cv_round(x, y, 52, 22, 5, on || i == cur ? (i == cur ? K_SEL : K_NOW) : K_PANEL);
            if (on || i == cur)                          /* (the frame: the playing one's ink, the picked one's) */
                cv_round(x + 2, y + 2, 48, 18, 4, K_PANEL);
            if (on) {                                    /* playing: a bar along its foot fills as it plays, to the step */
                cv_rect(x + 6, y + 17, 40, 3, K_PANEL2);
                cv_rectf((x + 6) * 16, (y + 17) * 16, mv16(fill), 48, K_NOW);
            }
            {
                const felucca_font_t *bf = LARGE ? &LFONT_B : &FONT_B;
                const felucca_font_t *xf = LARGE ? &LFONT_XS : &FONT_XS;
                num_s((uint32_t)sg->slot[i].scene + 1u, s_cat(t, "S"));
                cv_text(x + 6, cap_y(y, 22, bf), bf, t, K_TEXT);
                if (sg->slot[i].rise)                    /* a riser into it: a wedge rising to its left edge */
                    for (int c = 0; c < 5; c++)
                        cv_rect(x - 5 + c, y + 20 - (c * 2 + 2), 1, c * 2 + 2, K_NOW);
                num_s((uint32_t)sg->slot[i].rep, t);     /* its bars (the BARS knob names them) */
                text_r(x + 47, cap_y(y, 22, xf), xf, t, on ? K_TEXT : K_DIM);
            }
        }
        if (sg->len >= 16) {
            num_s((uint32_t)sg->len, s_cat(num_s((uint32_t)top + 1u, s_cat(t, "slots ")), " to "));
            text_r(232, 106, &FONT_XS, t, K_DIM);
        }
        if (seq.cl_on && playing() && seq.cl_slot < sg->len) {   /* a change looping (SEQ + PLAY): into which slot, under
                                                                  * the slots shown (four rows: no room, the header said it) */
            int rows = ((sg->len - top < 16 ? sg->len - top : 15) / 4) + 1;
            int32_t y = (int32_t)MAIN_H - (int32_t)FONT_XS.h;
            if (y >= 6 + (rows - 1) * 27 + 22 + 2) {
                num_s((uint32_t)seq.cl_slot + 1u, s_cat(t, "looping into slot "));
                cv_text(8, y, &FONT_XS, t, K_NOW);
            }
        }
    }
}

/* Steps: what a press writes and the bars' squares, then the bar's 16 cells */
#define ST_X 4
#define ST_CW 29
/* large type: the sound and the bars on the tag (tag_steps), the cells shorter and their rows closer (today's faces) */
#define ST_Y (LARGE ? 2 : 22)       /* (large type: 2 px under the header) */
#define ST_CH 46
#define ST_TW (ST_CW - 8)   /* a cell's line: at most this wide, clear of a held cell's two-pixel frame */
#define ST_MID ((ST_CW - 2) / 2)   /* a line's centre */
#define ST_NUM 0            /* the rows' text y in a cell (ink 3-11, 13-21, 23-31, 33-41; large type: no number, the
                             * lines at 15 px from 4 and 17, the marks from 31) */
#define ST_L1 (LARGE ? 11 : 10)
#define ST_L2 (LARGE ? 23 : 20)
#define ST_MK 30
#define ST_TICK (LARGE ? 29 : 26)  /* a kit's ticks' row */
/* the bar tabs, a row of squares ending at the cells' right edge: each bar's 16 steps as a 4 x 4 grid of 2 px dots (pitch 3),
 * one ring and one pixel of gap in from its edge */
#define TAB_W 15
#define TAB_P 17
#define TAB_X (ST_X + 8 * ST_CW - 2 - 3 * TAB_P - TAB_W)
/* a cell's line: 15 px in large type when it fits the cell (25 px: no number now), else today's */
static const felucca_font_t *st_font(const char *s) { return LARGE && text_w(&LFONT_S, s) <= 25 ? &LFONT_S : &FONT_XS; }
/* a cell's text: its notes or chord, the shown drum sound, a throw track's effect (draw_steps) */
static int step_on(const step_t *st, int trk)       /* the cell is "on" for the sound shown (drums) or any note */
{
    if (is_drum(trk))
        return kit_has(st, ui.dsound + 1);
    return !step_empty(st);
}
/* a chord from its notes (3 or more): its shape (CHORD_SHAPE's, +1; 0 = none) and its root's pitch class. The root is
 * a note whose intervals to the others match a shape (the lowest tried first: C E G A is C6, A C E G Am7). A cell
 * names it in full when that fits ("C", "Am", "G7", "Dm7", "Bdim7"), else by the short form ("CM7", "C+", "Co",
 * "Ds2"): draw_steps; the chord editor and the strum player name it in full (chord_name) */
static const struct { uint16_t mask; const char *suf, *sh; } CHORD_SHAPE[] = {
    {0x091, "", ""}, {0x089, "m", "m"}, {0x491, "7", "7"}, {0x891, "maj7", "M7"}, {0x489, "m7", "m7"},
    {0x049, "dim", "o"}, {0x111, "aug", "+"}, {0x085, "sus2", "s2"}, {0x0A1, "sus4", "s4"},
    {0x249, "dim7", "o7"}, {0x449, "m7b5", "m7b5"}, {0x291, "6", "6"}, {0x289, "m6", "m6"}, {0x095, "add9", "add9"},
    {0x08D, "madd9", "madd9"}, {0x4A1, "7sus4", "7s4"}, {0x889, "mMaj7", "mM7"}};
static int chord_shape(const uint8_t *notes, int n, int *root)
{
    uint16_t pcs = 0;
    int lo = 0;
    if (n < 3)
        return 0;
    for (int i = 0; i < n; i++) {
        pcs |= (uint16_t)(1u << (notes[i] % 12));
        if (notes[i] < notes[lo])
            lo = i;
    }
    for (int pass = 0; pass < 2; pass++)              /* the bass note as the root first, then the others */
        for (int i = 0; i < n; i++) {
            int r = notes[pass ? i : lo] % 12;
            uint16_t rot = (uint16_t)(((pcs >> r) | (pcs << (12 - r))) & 0xFFFu);
            for (uint32_t k = 0; k < sizeof CHORD_SHAPE / sizeof CHORD_SHAPE[0]; k++)
                if (rot == CHORD_SHAPE[k].mask) {
                    *root = r;
                    return (int)k + 1;
                }
            if (!pass)
                break;
        }
    return 0;
}
/* a chord's name ("Cm7", "Bdim7") after "chord: " and before its notes, or nothing when its notes make no shape */
static char *chord_name(const uint8_t *notes, int n, char *e)
{
    int root = 0, sh = chord_shape(notes, n, &root);
    return sh ? s_cat(s_cat(s_cat(e, NOTE_NAME[root]), CHORD_SHAPE[sh - 1].suf), "  ") : e;
}
static void cell_note(int n, char *b)               /* a note's name in a cell; the octave -1's "C#-1" too wide: "C#" */
{
    note_name(n, b);
    if (text_w(&FONT_XS, b) > ST_TW)
        b[b[1] == '#' || b[1] == 'b' ? 2 : 1] = 0;
}
/* how many steps a step's note covers (its length, rounded up; the pattern's note length is under a step) */
static int step_cover(const step_t *st) { return st->len ? (step_len_q(st->len) + 3) / 4 : 1; }
/* WEAVE's Steps: the bar of its pattern, each step the tracks it weaves (names; more: "+n") and how long (the bar) */
static void draw_weave_steps(void)
{
    const wvpat_t *wp = &pats.weave[pats.scene[cur_scene()].weave % NPATT];
    int len = wp->len < 1 ? 16 : wp->len, pos = playing() ? (int)((seq.step_tick + (uint32_t)len - 1u) % (uint32_t)len) : -1;
    uint32_t h = hash_u(hash_u(2166136261u, 0x5Bu), (uint32_t)ui.bar | (uint32_t)(pos + 1) << 4 | (uint32_t)ui.wv_step << 12 |
                                          (uint32_t)len << 20);
    char t[24];
    for (int i = 0; i < WV_NSTEP; i++)
        h = hash_u(h, wv_mask(&wp->st[i]) | (uint32_t)wp->st[i].len << 16);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        num_s((uint32_t)pats.scene[cur_scene()].weave % NPATT + 1u, s_cat(t, "WEAVE P"));
        if (!LARGE)                                      /* (large type: the cells from the top; the knob says the pattern) */
            cv_text(ST_X + 2, 0, &FONT_XS, t, K_TEXT);
        for (int i = 0; i < 16; i++) {
            int s = ui.bar % NBAR * 16 + i, in = s < len;   /* (its 64 steps: the bar of the four) */
            const wv_step_t *w = &wp->st[s];
            uint32_t m = wv_mask(w);
            int32_t x = ST_X + (i % 8) * ST_CW, y = ST_Y + (i / 8) * (ST_CH + 4);
            uint16_t bg = !in ? K_BG : s == pos ? K_NOW : m ? K_PANEL2 : K_PANEL;
            char n[4];
            cv_round(x, y, ST_CW - 2, ST_CH, 4, bg);
            if (s == ui.wv_step)
                cv_frame(x, y, ST_CW - 2, ST_CH, 4, K_SEL, bg);
            num_s((uint32_t)s + 1u, n);
            cv_text(x + 4, y + ST_NUM, &FONT_XS, n, bg == K_NOW ? K_BG : K_DIM);
            if (m) {                                     /* the first track woven, and how many more */
                int first = __builtin_ctz(m), more = __builtin_popcount(m) - 1;
                text_c(x + ST_MID, y + ST_L1, &FONT_XS, first < NTRK ? TRACK_NAME[first] : first == AUX_BRAIN ? "CO" : "TH",
                       bg == K_NOW ? K_BG : K_TEXT);
                if (more > 0) {
                    num_s((uint32_t)more, s_cat(t, "+"));
                    text_c(x + ST_MID, y + ST_L2, &FONT_XS, t, bg == K_NOW ? K_BG : K_DIM);
                }
            }
        }
        for (int i = 0; i < 16; i++) {                   /* the lengths, over the cells: a bar from each step on */
            const wv_step_t *w = &wp->st[ui.bar % NBAR * 16 + i];
            int32_t y = ST_Y + (i / 8) * (ST_CH + 4);
            if (!wv_mask(w) || ui.bar % NBAR * 16 + i >= len)
                continue;
            for (int j = 0; j < (w->len ? w->len : 1) && i + j < 16 && (i + j) / 8 == i / 8; j++)
                cv_rect(ST_X + ((i + j) % 8) * ST_CW + (j ? 0 : 3), y + ST_CH - 4, ST_CW - (j ? 0 : 3) - (j + 1 == (w->len ? w->len : 1) ? 3 : 0), 2, K_NOW);
        }
    }
}
/* the Steps page's head: an instrument's name (nm) and what a step takes (t: its sound, or the notes held); an aux
 * track's in t alone ("fx: ...", "chord: ...") */
static void steps_head(int trk, char *nm, char *t)
{
    char *e = t;
    nm[0] = t[0] = 0;
    if (!is_aux(trk)) {
        for (int i = 0; i < NAME_LEN; i++)
            nm[i] = proj.trk[trk].name[i];
        nm[NAME_LEN] = 0;
        if (!nm[0])
            s_cat(nm, EG_NAME[proj.trk[trk].par[TP_ENGINE] % NENGINE]);
        if (is_drum(trk)) {
            s_cat(t, DL_SOUND_NAME[ui.dsound % DL_NSOUND]);
            return;
        }
    } else if (trk == AUX_PUNCH) {
        e = s_cat(t, "fx: ");
        if (ui.rem_fx && PX_VALID(ui.rem_fx - 1))
            s_cat(s_cat(e, PUNCH_NAME[(ui.rem_fx - 1) & 15]),
                  ui.rem_fx - 1 >= PX_MEL ? (LARGE ? " (m)" : " (melodic)") : (LARGE ? " (d)" : " (drums)"));
        else
            s_cat(e, LARGE ? "use EDIT" : "play a key on EDIT first");
        return;
    } else
        e = s_cat(t, "chord: ");
    for (int i = 0; i < ui.nrem && i < SN && (is_aux(trk) || pl_type(trk) != PL_RAND); i++) {   /* (the random
                                                     * player: no notes held for its steps) */
        if (i)
            e = s_cat(e, " ");
        e = note_name(ui.rem[i], e);
    }
}
static int cell_on(const tpat_t *tp, int trk, int s)   /* the step is inside the pattern and sounds */
{
    return s < tp_len(tp) && (pl_type(trk) == PL_RAND ? step_slot_on(&pats, tp, s) : step_on(pat_st(&pats, tp, s), trk));
}
/* A struck cell hops up (HOP_AMP px) and rings out within about 125 ms, once, from the moment the playhead reached it */
#define HOP_AMP 3.0f
#define HOP_HZ 8.0f
#define HOP_TAU 70.0f
static int8_t cell_hop(int s, int on)
{
    float v;
    if (an.still || !on || !afg.e[s])
        return 0;
    v = ring_at((float)(uint16_t)((uint16_t)an.now - afg.t[s]), -HOP_AMP, HOP_HZ, HOP_TAU);
    return (int8_t)(v < 0.0f ? v - 0.5f : v + 0.5f);
}
static void draw_steps_as(void);
static void draw_steps(void)                         /* large type: the cells in today's faces (eight across) */
{
    int was = lt_on;
    soundplant_type(0);
    draw_steps_as();
    soundplant_type(was);
}
static void draw_steps_as(void)
{
    if (sel_trk() == AUX_WEAVE) {
        draw_weave_steps();
        return;
    }
    {
    int trk = sel_trk(), drum = is_drum(trk), pt = cur_pat(trk), ph = eng_step[trk];
    const tpat_t *tp = tpat(trk);
    uint32_t h = hash_u(hash_u(2166136261u, 0x57u), (uint32_t)trk | (uint32_t)pt << 4 | (uint32_t)ui.bar << 8 |
                                          (uint32_t)ui.held << 10 | (uint32_t)ui.dsound << 26);
    char t[40];
    float pf;
    int beam;
#ifdef GFX_AUDIT
    int hopping = 0;
#endif
    int8_t hop[16];
    h = hash_u(h, (uint32_t)ph | (uint32_t)playing() << 8 | (uint32_t)ui.rec_armed << 9 | (uint32_t)ui.cursor << 16 |
                      (uint32_t)ui.lockpg << 24 | (uint32_t)(seq.rec_wait != 0) << 30);
    h = hash_u(h, ui.trickpg | (uint32_t)ui.rem_fx << 16 | (uint32_t)(ui.frame / 8 & 1u) << 31);
    h = hash_pat(h, tp);
    h = hash_s(hash_u(h, proj.trk[trk].par[TP_ENGINE]), proj.trk[trk].name);   /* the sound's name, shown */
    for (int i = 0; i < 4; i++)
        h = hash_u(h, ui.rem[i]);
    h = hash_u(h, lane_count(pats.lane));
    if (!is_seqt(trk)) {
        h = hash_u(h, 0xFEu);
        if (!begin_main(h))
            return;
        MAIN_BANDS {
            text_c(120, 40, &FONT_B, TRACK_NAME[trk], K_TEXT);
            text_c(120, 62, &FONT_S, "has no steps. Turn ALGORITHM", K_DIM);
        }
        return;
    }
    for (int i = 0; i < 16; i++)
        h = hash_u(h, step_has_lock(pats.lane, trk, pt, ui.bar * 16 + i));
    afg_tick(trk | pt << 4, playing() ? ph : -1);
    for (int i = 0; i < 16; i++) {
        int s = ui.bar * 16 + i;
        hop[i] = cell_hop(s, cell_on(tp, trk, s));
#ifdef GFX_AUDIT
        hopping |= hop[i] != 0;
#endif
        h = hash_u(hash_u(h, afg_share(afg.e[s])), (uint32_t)(hop[i] + 4));
    }
    pf = ph_frac(&pclk[trk], ph);
    beam = playing() && !an.still && ph / 16 == ui.bar && ph < tp_len(tp);
    if (beam)
        h = hash_u(h, (uint32_t)mv16(pf * (float)(ST_CW - 4)));
    const int ring = ui.held ? __builtin_ctz(ui.held) : ui.rec_armed && ui.cursor / 16 == ui.bar ? ui.cursor % 16 : -1;   /* the cell the glide ring is on: the first held, else the record cursor */
    int32_t rx = -1, ry = -1, rt = -1;           /* the ring's place and the bar tab's, 1/16 px (the cursor glides) */
    if (ring >= 0) {
        rx = cur16(0, 0x57u | (uint32_t)LARGE << 8, ST_X + ring % 8 * ST_CW);
        ry = cur16(1, 0x57u | (uint32_t)LARGE << 8, ST_Y + ring / 8 * (ST_CH + 4));
    }
    if (!LARGE)
        rt = cur16(2, 0x57u | (uint32_t)(ui.bar / NBAR) << 8, TAB_X + ui.bar % NBAR * TAB_P);
    h = hash_u(h, (uint32_t)rx ^ (uint32_t)ry << 12 ^ (uint32_t)rt << 24);
    if (!begin_main(h))
        return;
    GA_HOLD(hopping);
    MAIN_BANDS {
        if (!LARGE) {                                    /* the sound and what a step takes (large type: on the tag) */
            char nm[NAME_LEN + 2];
            int32_t x = ST_X + 2;
            steps_head(trk, nm, t);
            if (nm[0])
                x = text_fit(x, 0, &FONT_XS, nm, 96, K_TEXT) + 8;
            if (t[0])
                text_fit(x, 0, &FONT_XS, t, (nm[0] ? TAB_X - 4 : 232) - x, K_DIM);
        }
        if (!LARGE) {                                    /* the bars of the group of four the bar viewed is in, each a
                                                          * miniature: a hit, a rest, the playhead, and outside the loop a
                                                          * hit thinner; the bar viewed in a white ring, the bar playing
                                                          * under a bar of ink */
            int lf, le;
            const int g = ui.bar / NBAR * NBAR;
            pat_loop(tp, &lf, &le);
            for (int b = g; b < g + NBAR; b++) {
                int32_t x = TAB_X + (b - g) * TAB_P;
                cv_round(x, 0, TAB_W, TAB_W, 3, K_PANEL);
                if (playing() && b == ph / 16)
                    cv_rect(x, TAB_W + 1, TAB_W, 2, K_NOW);
                for (int i = 0; i < 16; i++) {
                    int s = b * 16 + i;
                    if (s < tp_len(tp))
                        cv_rect(x + 2 + i % 4 * 3, 2 + i / 4 * 3, 2, 2,
                                playing() && s == ph ? K_NOW : !cell_on(tp, trk, s) ? K_LINE : s < lf || s >= le ? K_TINT : K_NOW_T);
                }
            }
            sel_ring(rt, 0, TAB_W * 16, TAB_W * 16, 3 * 16, K_SEL);
        }
        for (int i = 0; i < 16; i++) {
            int s = ui.bar * 16 + i, in = s < tp_len(tp), held = ui.held >> i & 1u, on, implicit, lit;
            uint32_t sh = afg_share(afg.e[s]);
            const step_t *st = pat_st(&pats, tp, s);
            int32_t x = ST_X + (i % 8) * ST_CW, y = ST_Y + (i / 8) * (ST_CH + 4) + hop[i];
            uint16_t bg, fg;
            hit_t hm;
            on = cell_on(tp, trk, s);
            implicit = on && pl_type(trk) == PL_RAND && !step_slot_set(&pats, tp, s);   /* none set: all on, shown plain */
            bg = !in ? K_BG : on && !implicit ? K_TINT : K_PANEL;
            if (in && sh)                                /* the playhead's light, fading */
                bg = col_mix(bg, on ? K_NOW : K_NOW_T, sh * 2u);
            lit = on && in && sh >= 5u;
            fg = lit ? K_BG : K_TEXT;
            cv_round(x, y, ST_CW - 2, ST_CH, 4, bg);
            if (!in)
                cv_frame(x, y, ST_CW - 2, ST_CH, 4, K_LINE, K_BG);
            if (held && i != ring)                       /* (more than one held: the rest, still) */
                sel_ring(x * 16, y * 16, (ST_CW - 2) * 16, ST_CH * 16, 4 * 16, K_SEL);
            else if (seq.rec_wait && s == 0 && (ui.frame / 8 & 1u))
                sel_ring(x * 16, y * 16, (ST_CW - 2) * 16, ST_CH * 16, 4 * 16, K_REC);
            num_s((uint32_t)s + 1u, t);
            cv_text(x + 4, y + ST_NUM, &FONT_XS, t, lit ? K_BG : K_DIM);
            /* the cell, top down, every row in the small font (ink rows from the cell's top): the number and the lock's
             * dot (3-11), line 1 (13-21), line 2 (23-31) or a kit's ticks (26-29), the marks (33-41: the chance's sign
             * at the left, the tricks' letters at the right), the length's bar (42-43). A line is at most ST_TW wide. */
            if (drum && !step_empty(st)) {               /* every sound on the step: a tick each, by key, the shown one bright */
                uint32_t have = kit_mask(st);
                int nt = __builtin_popcount(have), row1 = nt > 5 ? (nt + 1) / 2 : nt;
                for (int b = 0, j = 0; b < DL_NSOUND; b++)
                    if (have >> b & 1u) {                /* up to five a row of 4 px ticks; more: two rows of 3 px */
                        uint16_t tc = b == ui.dsound ? (lit ? K_BG : K_TEXT) : (lit ? K_PANEL2 : K_NOW_M);
                        if (nt <= 5) {
                            int32_t tx = x + (ST_CW - 2) / 2 - (nt * 5 - 1) / 2 + j * 5;
                            cv_round(tx, y + ST_TICK, 4, 4, 1, tc);   /* their own row, between the name and the marks */
                        } else {
                            int r = j >= row1, n = r ? nt - row1 : row1, c = r ? j - row1 : j;
                            int32_t tx = x + (ST_CW - 2) / 2 - (n * 4 - 1) / 2 + c * 4;
                            cv_rect(tx, y + ST_TICK - 1 + r * 4, 3, 3, tc);
                        }
                        j++;
                    }
                if (on) {
                    s_cat(t, DL_SOUND_NAME[ui.dsound % DL_NSOUND]);
                    t[3] = 0;
                    text_c(x + ST_MID, y + ST_L1, st_font(t), t, fg);
                }
            } else if (on) {
                uint16_t dim = lit ? K_BG : K_DIM;
                if (pl_type(trk) == PL_RAND) {
                    text_c(x + ST_MID, y + ST_L1, &FONT_XS, "on", implicit ? dim : fg);
                    if (!implicit) {                     /* its register: the octave its note sets (4: C4, a plain tap) */
                        char o[4];
                        num_i((st->note[0] ? st->note[0] : 60) / 12 - 1, o);
                        text_c(x + ST_MID, y + ST_L2, st_font(o), o, dim);
                    }
                } else if (trk == AUX_PUNCH) {
                    int fx = st->note[0] - 1;
                    /* the effect in capitals (no descender to meet the line under it), three letters, over its group */
                    static const char PX_CELL[] = "MUT\0STU\0REP\0ECH\0BLD\0FLR\0JMB\0WBL\0PAN\0OCT\0CHP\0RNG";
                    const char *a = PX_VALID(fx) ? str_nth(PX_CELL, (fx & 15) % NPUNCH) : "?", *b = PX_VALID(fx) && fx >= PX_MEL ? "mel" : "drm";
                    text_c(x + ST_MID, y + ST_L1, st_font(a), a, fg);
                    text_c(x + ST_MID, y + ST_L2, st_font(b), b, dim);
                } else {                                 /* notes: two lines, each one name (they never fit two a line) */
                    char l1[12], l2[12];
                    int nn = 0, lo = 0, root = 0, sh;
                    uint16_t c2 = fg;
                    for (int k = 0; k < SN && st->note[k]; k++) {
                        if (st->note[k] < st->note[lo])
                            lo = k;
                        nn++;
                    }
                    l2[0] = 0;
                    if ((sh = chord_shape(st->note, nn, &root)) != 0) {
                        /* a chord: its name, the bass note under it (dim). The quality in full when the name fits and
                         * the quality has no descender (it would touch the line under it), else short ("CM7", "C+", "Co",
                         * "Ds2"); when even that is too wide ("C#M7", "Ebm7", "F#s4"), the root over its quality (in full
                         * when it fits: "sus4"), the bass left out */
                        const char *suf = CHORD_SHAPE[sh - 1].suf, *q;
                        for (q = suf; *q; q++)
                            if (*q == 'g' || *q == 'j' || *q == 'p' || *q == 'q' || *q == 'y')
                                suf = CHORD_SHAPE[sh - 1].sh;
                        s_cat(s_cat(l1, NOTE_NAME[root]), suf);
                        if (text_w(&FONT_XS, l1) > ST_TW)
                            s_cat(s_cat(l1, NOTE_NAME[root]), CHORD_SHAPE[sh - 1].sh);
                        if (text_w(&FONT_XS, l1) > ST_TW) {
                            s_cat(l1, NOTE_NAME[root]);
                            s_cat(l2, suf);
                            if (text_w(&FONT_XS, l2) > ST_TW)
                                s_cat(l2, CHORD_SHAPE[sh - 1].sh);
                        } else
                            cell_note(st->note[lo], l2), c2 = dim;
                    } else {                             /* the first note; under it the second, or "+3": three more */
                        cell_note(st->note[0], l1);
                        if (nn == 2)
                            cell_note(st->note[1], l2);
                        else if (nn > 2)
                            num_s((uint32_t)nn - 1u, s_cat(l2, "+"));
                    }
                    text_c(x + ST_MID, y + ST_L1, st_font(l1), l1, fg);
                    if (l2[0])
                        text_c(x + ST_MID, y + ST_L2, st_font(l2), l2, c2);
                }
            }
            hit_marks(trk, pt, s, st, &hm);                  /* (a kit: its sounds' own too) */
            if (hm.comp || hm.comp2) {                   /* the tricks' letters, bottom right */
                char g[4] = {0}, *e = g;
                if (hm.comp)
                    *e++ = COMP_GLYPH[hm.comp % NSC];
                if (hm.comp2)
                    *e++ = COMP_GLYPH[hm.comp2 % NSC];
                *e = 0;
                text_r(x + ST_CW - 6, y + ST_MK, &FONT_XS, g, fg);
            }
            if (hm.cond) {                              /* a small percent sign (5 x 7): the font's is too wide beside two
                                                         * letters; F a fill, L a last pass, a crossed F not the fill */
                static const uint8_t MK[4][7] = {{0x19, 0x1A, 0x02, 0x04, 0x08, 0x0B, 0x13},
                                                 {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10},
                                                 {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F},
                                                 {0x1F, 0x11, 0x12, 0x1E, 0x18, 0x10, 0x10}};
                int mk = hm.cond == COND_NFILL ? 3 : hm.cond >= COND_LAST ? 2 : hm.cond >= COND_FILL ? 1 : 0;
                for (int r = 0; r < 7; r++)
                    for (int b = 0; b < 5; b++)
                        if (MK[mk][r] >> (4 - b) & 1u)
                            cv_rect(x + 3 + b, y + ST_MK + 4 + r, 1, 1, lit ? K_BG : K_DIM);
#ifdef GFX_AUDIT
                ga_text(mk == 0 ? "%" : mk == 2 ? "L" : "F", x + 3, y + ST_MK + 4, x + 7, y + ST_MK + 10, 0);   /* audited as a label */
#endif
            }
            if (step_has_lock(pats.lane, trk, pt, s))
                cv_round(x + ST_CW - 9, y + 3, 4, 4, 2, K_REC);
        }
        {   /* lengths: a bar from a step across the steps its note covers, past the bar and round from the pattern's end
             * to its start; an arrow where it goes on onto another bar (or round), one in where it came from one */
            int plen = tp_len(tp) < 1 ? 1 : tp_len(tp) > NSTEP ? NSTEP : tp_len(tp), b0 = ui.bar * 16;
            for (int s0 = 0; s0 < plen; s0++) {
                const step_t *st = pat_st(&pats, tp, s0);
                int c = step_cover(st);
                if (step_empty(st) || c < 2)
                    continue;
                if (c > plen)
                    c = plen;
                for (int k = 0; k < c; k++) {
                    int sj = (s0 + k) % plen, j = sj - b0, last = k == c - 1;
                    int32_t x, y, x0, x1;
                    if (j < 0 || j > 15)
                        continue;
                    x = ST_X + (j % 8) * ST_CW;
                    y = ST_Y + (j / 8) * (ST_CH + 4) + ST_CH - 4 + hop[j];
                    x0 = k == 0 ? x + 3 : x - 2;
                    x1 = last || j == 15 || j % 8 == 7 || sj == plen - 1 ? x + ST_CW - 5 : x + ST_CW;
                    cv_rect(x0, y, x1 - x0, 2, K_DIM);   /* rows 42-43, under the marks */
                    if (!last && (j == 15 || sj == plen - 1))   /* it goes on: past the bar, or round to the start */
                        for (int q = 0; q < 3; q++)
                            cv_rect(x + ST_CW - 5 + q, y - 2 + q, 1, 6 - 2 * q, K_TEXT);
                    if (k && (j == 0 || sj == 0))     /* it came from another bar (or round from the end) */
                        for (int q = 0; q < 3; q++)
                            cv_rect(x + q, y - 2 + q, 1, 6 - 2 * q, K_TEXT);
                }
            }
        }
        if (ring >= 0)
            sel_ring(rx, ry + hop[ring] * 16, (ST_CW - 2) * 16, ST_CH * 16, 4 * 16, ui.held ? K_SEL : K_REC);
        if (beam) {                                      /* the playhead: a lit line crossing its step */
            int32_t y0 = ST_Y + (ph % 16 / 8) * (ST_CH + 4) + hop[ph % 16];
            cv_beam((float)(ST_X + (ph % 8) * ST_CW + 1) + pf * (float)(ST_CW - 4), y0 + 1, y0 + ST_CH - 1, K_SEL,
                    K_NOW, theme->glow ? 130u : 0u);
        }
    }
    GA_HOLD(0);
    }
}


/* the engines' pictures */
static uint32_t pic_f;
static float pic_lvl;

static int8_t smp_col_lo[200], smp_col_hi[200];
static int smp_col_for = -1;
static uint32_t smp_col_bank;
#define SLV_W 200                                    /* (the three sample pictures' width) */
static void smp_columns(int idx, const smp_t *sm, int vw, int vx)   /* SLV_W columns from vx, of vw for the whole sample
                                                  * (3,200 at most: in 32 bits), kept till others are asked for */
{
    smp_cache_t c;
    const int key = idx | vw << 7 | vx << 19;
    if (key == smp_col_for && smp_gen == smp_col_bank)
        return;
    smp_col_for = key;
    smp_col_bank = smp_gen;
    smp_cache_reset(&c);
    for (int x = 0; x < SLV_W; x++) {
        int32_t i0 = (int32_t)((uint32_t)(vx + x) * sm->n / (uint32_t)vw);
        int32_t i1 = (int32_t)((uint32_t)(vx + x + 1) * sm->n / (uint32_t)vw);
        float lo = 0.0f, hi = 0.0f;
        for (int32_t i = i0; i < i1 || i == i0; i++) {
            float v = smp_one(&c, sm, i);
            lo = v < lo ? v : lo;
            hi = v > hi ? v : hi;
        }
        smp_col_lo[x] = (int8_t)(lo * 127.0f);
        smp_col_hi[x] = (int8_t)(hi * 127.0f);
    }
}
static const char *smp_missing(int idx)
{
    return idx >= smp_factory() ? "empty sample slot"
         : idx >= SMP_BREAK && idx < SMP_BREAK + SMP_NBREAK ? "install breaks"
         : "install sounds";
}
static __attribute__((noinline)) void smp_col(int32_t x0, int32_t x, int32_t cy, int32_t wh, uint16_t c)
{                                                /* (the waveform's column x, in color c) */
    int32_t yl = cy - smp_col_hi[x] * (wh / 2 - 1) / 127, yh = cy - smp_col_lo[x] * (wh / 2 - 1) / 127;
    cv_rect(x0 + x, yl, 1, yh - yl + 1, c);
}
static __attribute__((noinline)) void smp_none(int32_t xm, int32_t cy, int idx)   /* (the sample pictures') */
{
    text_c(xm, cy - 16, &FONT_S, smp_name(idx), K_DIM);
    text_c(xm, cy + 4, &FONT_XS, smp_missing(idx), K_DIM);
}
/* the slice modes' picture: the loop's waveform cut by its slice lines (where it plays them: smp_cut_at), what plays
 * tinted and bright (its own start and end), a line where it plays, a dot on slice 1. Above: the sample's name and bars
 * (or its own speed), the count or the slice playing. The Slices page's: the slice selected shaded, its start a line
 * with a dot, and of x1 .. x16 the part around it, an arrow at a side where there is more; above, "edited" (the track
 * has its own points) and "5 of 11". Its view moves by quarters of the picture, so the start moves in it as it is
 * turned and few turns decode another part */
typedef struct {
    const smp_t *sm;
    smp_pts_t pt;
    int idx, ns, from, sel, sl;                      /* the slice selected, the one playing (its start is in it), -1 none */
    int32_t vw, vx, px, a, b;                        /* the whole sample's columns, the first one shown; in the picture:
                                                      * the position (-1: none in it), what plays (b 0: nothing) */
    int16_t cx[SMP_NCUT + 1u];                       /* each cut's column in the picture, the end's too */
} slv_t;
static int32_t slv_col(const slv_t *v, int32_t at)   /* sample at's column: a cut's, where it is one */
{
    for (int k = 0; k <= v->ns; k++)
        if ((int32_t)smp_cut_at(v->pt, v->sm->n, v->ns, k) == at)
            return v->cx[k];
    return (int32_t)((float)at * (float)v->vw / (float)v->sm->n) - v->vx;
}
DRAW_FN uint32_t slv_make(slv_t *v, const uint8_t *p, int trk)   /* what the picture shows: all of it is in the hash */
{
    const int page = sl_page(), mode = page ? SL_CUSTOM : p[TP_E4] % NFSM;
    uint32_t h = 0;
    synth_slice_t q;
    v->idx = smp_index(page ? proj.trk[trk].par : p);   /* (the page's: the knob's, as its edits are for) */
    v->sm = smp_get(v->idx);
    if (!v->sm)
        return h;
    v->pt.n = 0;
    v->from = CUTS_EVEN;
    if (mode == SL_CUSTOM)
        v->pt = engine_cuts_pts(trk, v->sm, &v->from);
    v->ns = mode == SL_CUSTOM ? sl_slices(v->pt, SL_CUSTOM) : fl_slice_count(mode);   /* (read once, the last cut the
                                                  * picture's end: whatever a bank sent meanwhile does to the others,
                                                  * the columns stay within) */
    v->sel = v->sl = v->px = -1;
    v->a = v->b = v->vx = 0;
    v->vw = SLV_W;
    if (page && cuts_smp(trk)) {
        v->sel = ui.sl_k < v->ns ? ui.sl_k : v->ns - 1;
        v->vw <<= ui.sl_zoom;
        v->vx = clampi((int)smp_cut_at(v->pt, (uint32_t)v->vw, v->ns, v->sel) - SLV_W * 3 / 8, 0, v->vw - SLV_W) /
                (SLV_W / 4) * (SLV_W / 4);
    }
    for (int k = 0; k < v->ns; k++)
        h = hash_u(h, (uint32_t)(v->cx[k] = (int16_t)((int32_t)smp_cut_at(v->pt, (uint32_t)v->vw, v->ns, k) - v->vx)));
    v->cx[v->ns] = (int16_t)(v->vw - v->vx);
    if (engine_slice_at(trk, &q) && q.smp == v->idx) {
        while (v->sl + 1 < v->ns && (int32_t)smp_cut_at(v->pt, v->sm->n, v->ns, v->sl + 1) <= q.a)
            v->sl++;
        v->a = slv_col(v, q.a);
        v->b = slv_col(v, q.b);
        v->px = (int32_t)((float)q.pos * (float)v->vw / (float)v->sm->n) - v->vx;
        if (v->px >= SLV_W || v->px < 0)
            v->px = -1;
        if (v->a >= SLV_W || v->b <= 0)          /* (out of the picture: it is not drawn again for it) */
            v->a = v->b = 0;
    }
    h = hash_u(hash_u(h, (uint32_t)v->px), (uint32_t)v->a << 16 ^ (uint32_t)v->b);
    h = hash_u(h, (uint32_t)(v->sel + 1) | (uint32_t)(page ? 0 : v->sl + 1) << 8 | (uint32_t)v->ns << 16 |
                      (uint32_t)v->from << 24 | (uint32_t)page << 28);
    return hash_u(hash_u(h, (uint32_t)v->vx << 16 | (uint32_t)v->vw), (uint32_t)smp_gen);
}
static void slv_tint(int32_t x0, int32_t y, int32_t h, int32_t a, int32_t b, uint16_t c)   /* columns a .. b - 1 in it */
{
    a = a < 0 ? 0 : a;
    b = b > SLV_W ? SLV_W : b;
    if (b > a)
        cv_rect(x0 + a, y, b - a, h, c);
}
DRAW_FN void pic_slice(int32_t x0, int32_t y0, int32_t h, const slv_t *v)
{
    const int page = sl_page();
    const smp_t *sm = v->sm;
    const int16_t *cx = v->cx;
    const int32_t w = SLV_W;
    int32_t wy = y0 + 20 + LARGE, wh = h - 22, cy = wy + wh / 2, sx = 0;
    char t[40], *e;
    if (!sm) {
        smp_none(x0 + w / 2, cy, v->idx);
        return;
    }
    e = s_cat(t, sm->name);
    if (page) {
        if (v->from == CUTS_TRK)
            s_cat(e, ", edited");
    } else if (sm->bars) {
        e = num_s(sm->bars, s_cat(e, ", "));
        e = s_cat(e, sm->bars > 1 ? " bars" : " bar");
    } else {
        e = s_cat(e, ", own speed");
    }
    text_fit(x0, y0 + 2, &FONT_XS, t, w - 76, K_TEXT);
    if (page ? v->sel >= 0 : v->sl >= 0) {
        e = num_s((uint32_t)(page ? v->sel : v->sl) + 1u, s_cat(t, page ? "" : "slice "));
        num_s((uint32_t)v->ns, s_cat(e, " of "));
    } else {
        s_cat(num_s((uint32_t)v->ns, t), " slices");
    }
    text_r(x0 + w, y0 + 2, &FONT_XS, t, page || v->sl >= 0 ? K_TEXT : K_DIM);
    smp_columns(v->idx, sm, v->vw, v->vx);
    if (v->sel < 0)
        sx = cx[0];
    else {
        slv_tint(x0, wy, wh, cx[v->sel], cx[v->sel + 1], K_PANEL2);
        sx = cx[v->sel];
    }
    slv_tint(x0, wy, wh, v->a, v->b, K_TINT);
    cv_rect(x0, cy, w, 1, K_LINE);
    for (int32_t x = 0; x < w; x++)
        smp_col(x0, x, cy, wh, x >= v->a && x < v->b ? K_NOW : x < cx[0] ? K_FAINT : K_DIM);   /* (before slice 1: none) */
    for (int k = cx[0] <= 0; k < v->ns; k++)         /* the cuts: a gap through the wave, a tick above and below */
        if (cx[k] >= 0 && cx[k] < w) {
            cv_rect(x0 + cx[k], wy, 1, wh, K_BG);
            cv_rect(x0 + cx[k], wy, 1, 3, K_LINE);
            cv_rect(x0 + cx[k], wy + wh - 3, 1, 3, K_LINE);
        }
    if (v->sel >= 0)
        cv_rect(x0 + sx, wy, 1, wh, K_TEXT);
    if (v->px >= 0)
        cv_rect(x0 + v->px, wy, 1, wh, K_TEXT);
    cv_round(x0 + clampi(sx - 3, 0, w - 6), wy, 6, 6, 3, K_TEXT);   /* slice 1; the page's: the one selected */
    for (int32_t j = 0; j < 4; j++) {                /* more to its left, to its right */
        if (v->vx > 0)
            cv_rect(x0 - 8 + j, cy - j, 1, 2 * j + 1, K_DIM);
        if (v->vx < v->vw - w)
            cv_rect(x0 + w + 7 - j, cy - j, 1, 2 * j + 1, K_DIM);
    }
}
static float flora_wave_y(float fr, float w)
{
    if (w <= 0.25f) {
        float s = fm_sin_turns(fr);
        float tri = fr < 0.5f ? 4.0f * fr - 1.0f : 3.0f - 4.0f * fr;
        return s + (tri - s) * (w * 4.0f);
    }
    if (w <= 0.5f) {
        float tri = fr < 0.5f ? 4.0f * fr - 1.0f : 3.0f - 4.0f * fr;
        float saw = 2.0f * fr - 1.0f;
        return tri + (saw - tri) * ((w - 0.25f) * 4.0f);
    }
    if (w <= 0.75f) {
        float saw = 2.0f * fr - 1.0f, sq = fr < 0.5f ? 1.0f : -1.0f;
        return saw + (sq - saw) * ((w - 0.5f) * 4.0f);
    }
    {
        float pw = 0.5f - (w - 0.75f) * 1.6f;
        return fr < pw ? 1.0f : -1.0f;
    }
}
DRAW_FN void pic_flora(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p, uint32_t f, int page)
{
    const int src = p[TP_E1] % NFL_SRC;
    const float cy = (float)(y0 + h / 2), amp = (float)h * (0.35f + (an.still ? 0.0f : pic_lvl * 0.06f));
    if (page == P_KMOD) {
        /* Mod & Shape: shaper transfer / folded sine + env>mod & drift badges */
        float sh = (float)p[TP_KSYNC] / 127.0f;
        int em = (int)p[TP_KSWEEP] - 64;
        pen_t pa = {0}, pb = {0};
        char t[40], *e;
        cv_rect(x0, (int32_t)cy, w, 1, K_LINE);
        for (int32_t x = 0; x <= w; x += 2) {
            float v = fm_sin_turns((float)x / (float)w * 2.0f), u = v;
            if (sh > 0.005f) {
                if (sh <= 0.5f) {
                    float d = sh * 2.0f, g = 1.0f + 2.8f * d, y = fm_clampf((v + 0.08f * d) * g, -1.5f, 1.5f);
                    u = (y - y * y * y * (4.0f / 27.0f)) / (1.0f + 0.8f * d);
                } else {
                    float fd = (sh - 0.5f) * 2.0f;
                    u = fm_sin_turns(v * (0.28f + 0.72f * fd));
                }
            }
            pen_to(&pa, (float)(x0 + x), cy - v * amp * 0.85f, K_FAINT);
            pen_to(&pb, (float)(x0 + x), cy - fm_clampf(u, -1.2f, 1.2f) * amp * 0.85f, sh > 0.005f ? K_NOW : K_DIM);
        }
        e = s_cat(t, "env>");
        e = s_cat(e, tp_info_par(TP_KCROSS, p)->names[p[TP_KCROSS] % NFMD]);
        if (em) {
            e = s_cat(e, em > 0 ? " +" : " ");
            e = num_i(em, e);
        }
        cv_text(x0, y0 + h - 12, &FONT_XS, t, em ? K_TEXT : K_DIM);
        if (p[TP_KANALOG]) {
            num_i((p[TP_KANALOG] * 100 + 63) / 127, s_cat(t, "drift "));
            s_cat(t + s_len(t), "%");
            text_r(x0 + w, y0 + h - 12, &FONT_XS, t, K_DIM);
        }
        return;
    }
    if (page == P_SUB) {
        /* Mix & Tone: 4 horizontal level meters (Gen 1, Gen 2, Sub, Width) + low cut */
        static const char *const LAB[4] = {"gen 1", "gen 2", "sub", "width"};
        int vals[4] = {127, p[TP_O2WAVE] ? p[TP_X2] : 0, p[TP_X3], p[TP_X4]};
        if (LARGE) {
            int32_t hw = (w - 8) / 2, rh = (h - 4) / 2;
            for (int k = 0; k < 4; k++) {
                int32_t rx = x0 + (k & 1) * (hw + 8), ry = y0 + (k >> 1) * rh;
                int32_t bw = (hw - 42) * vals[k] / 127;
                cv_text(rx, ry, &LFONT_XS, LAB[k], vals[k] ? K_DIM : K_FAINT);
                cv_round(rx + 40, ry + 3, hw - 42, 6, 3, K_PANEL2);
                if (bw > 0)
                    cv_round(rx + 40, ry + 3, bw < 4 ? 4 : bw, 6, 3, k == 0 ? K_DIM : K_NOW);
            }
        } else {
            int32_t rh = (h - 14) / 4;
            for (int k = 0; k < 4; k++) {
                int32_t ry = y0 + 2 + k * rh, bw = (w - 46) * vals[k] / 127;
                cv_text(x0, ry, &FONT_XS, LAB[k], vals[k] ? K_DIM : K_FAINT);
                cv_round(x0 + 44, ry + 3, w - 46, 6, 3, K_PANEL2);
                if (bw > 0)
                    cv_round(x0 + 44, ry + 3, bw < 4 ? 4 : bw, 6, 3, k == 0 ? K_DIM : K_NOW);
            }
        }
        if (p[TP_HPF]) {
            char num[16], unit[6], t[28];
            tp_text_par(TP_HPF, p[TP_HPF], p, num, unit);
            s_cat(s_cat(s_cat(t, "low cut "), num), unit);
            text_r(x0 + w, y0 + h - 12, &FONT_XS, t, K_DIM);
        }
        return;
    }
    if (page == P_OSC2) {
        /* Engine 2: Gen 2 waveform / noise / X-Mod preview */
        int g2m = p[TP_O2WAVE] % NFG2;
        float sh = (float)p[TP_O2SHAPE] / 127.0f, lv = (float)p[TP_X2] / 127.0f;
        float ratio = fm_exp2f((float)clampi((int)p[TP_X1] - 64, -24, 24) * (1.0f / 12.0f));
        pen_t pn = {0};
        uint32_t r = 1337u ^ f;
        cv_rect(x0, (int32_t)cy, w, 1, K_LINE);
        if (g2m == FG2_OFF) {
            text_c(x0 + w / 2, (int32_t)cy - 8, &FONT_S, "gen 2 off", K_DIM);
            return;
        }
        for (int32_t x = 0; x <= w; x += 2) {
            float ph = (float)x / (float)w * 2.0f * (g2m == FG2_SUB ? 0.5f : ratio), fr = ph - fm_floorf(ph), y;
            if (g2m == FG2_NOISE) {
                r = r * 1664525u + 1013904223u;
                y = (float)(int32_t)r * (1.0f / 2147483648.0f);
            } else if (g2m == FG2_XMOD) {
                float c = fm_sin_turns((float)x / (float)w * 2.0f), mo = fm_sin_turns(ph);
                if (sh < 0.33f) {
                    y = c * mo;
                } else if (sh < 0.67f) {
                    y = fm_clampf(c * (1.0f + 1.5f * mo), -1.0f, 1.0f);
                } else {
                    float mp = (float)x / (float)w * 2.0f, mfr = mp - fm_floorf(mp);
                    float sp = mfr * (1.0f + lv * 3.5f) * ratio;
                    y = 2.0f * (sp - fm_floorf(sp)) - 1.0f;
                }
            } else if (g2m == FG2_CHIP) {
                if (sh < 0.25f) {
                    float tri = fr < 0.5f ? 4.0f * fr - 1.0f : 3.0f - 4.0f * fr;
                    y = fm_floorf(tri * 7.5f + 0.5f) * (1.0f / 7.5f);
                } else if (sh < 0.50f) {
                    y = fr < (0.125f + (sh - 0.25f) * 0.5f) ? 0.9f : -0.9f;
                } else if (sh < 0.75f) {
                    uint32_t k = (uint32_t)(ph * 8.0f);
                    y = (((k * 2654435761u) >> 28) & 1u) ? 0.85f : -0.85f;
                } else {
                    float s = fm_sin_turns((float)x / (float)w * 2.0f);
                    y = fm_floorf(s * 4.5f + 0.5f) * (1.0f / 4.5f);
                }
            } else {
                y = flora_wave_y(fr, sh);
            }
            pen_to(&pn, (float)(x0 + x), cy - y * amp * (0.25f + 0.75f * lv), lv > 0.0f ? K_NOW : K_DIM);
        }
        return;
    }

    /* Page 1: Engine 1 (active Gen 1 source visual) */
    if (src == FL_SAMPLE) {
        int idx = smp_index(p), mode = p[TP_E4] % NFSM;
        const smp_t *sm = smp_get(idx);
        int32_t wy = y0 + 16, wh = h - 18, scy = wy + wh / 2;
        int32_t xa = (int32_t)((float)p[TP_E3] * (0.95f / 127.0f) * (float)w);
        if (!sm) {
            smp_none(x0 + w / 2, scy, idx);
            return;
        }
        text_fit(x0, y0, &FONT_XS, sm->name, w - 70, K_TEXT);
        text_r(x0 + w, y0, &FONT_XS, tp_info_par(TP_E4, p)->names[mode], K_DIM);
        smp_columns(idx, sm, SLV_W, 0);
        cv_rect(x0, scy, w, 1, K_LINE);
        if (mode == FSM_GRAIN) {
            int32_t gw = 12 + p[TP_X4] * (w / 4) / 127;
            int32_t ga = xa - gw < 0 ? 0 : xa - gw, gb = xa + gw > w ? w : xa + gw;
            cv_rect(x0 + ga, wy, gb - ga, wh, K_TINT);
            if (gb - ga > 6 && wh > 12) {
                for (int g = 0; g < 6; g++) {
                    uint32_t gh = (uint32_t)(g * 2654435761u) ^ (f * 131u);
                    int32_t gx = x0 + ga + 2 + (int32_t)((gh >> 8) % (uint32_t)(gb - ga - 4));
                    int32_t gy = wy + 4 + (int32_t)((gh >> 16) % (uint32_t)(wh - 8));
                    pen_dot((float)gx, (float)gy, 1.5f, (g & 1) ? K_TEXT : K_NOW, 0);
                }
            }
        }
        for (int32_t x = 0; x < w && x < SLV_W; x++)
            smp_col(x0, x, scy, wh, x >= xa ? K_NOW : K_FAINT);
        pen_dot((float)(x0 + xa - 3 < x0 ? x0 : x0 + xa - 3) + 2.5f, (float)wy + 2.5f, 3.0f, K_TEXT, 0);
        return;
    }
    if (src == FL_CHORD) {
        /* Specialized Chord Synth interface: stereo voicing bars + live 2-octave mini keyboard */
        float semis[4], pan[4];
        uint32_t lit = 0u;
        int32_t kh = LARGE ? 18 : 22, ky = y0 + h - kh, bar_h = ky - y0 - 12;
        flora_chord_voices(p, semis, pan);
        for (int k = 0; k < 4; k++) {
            int st = clampi((int)(semis[k] + 0.5f), 0, 23);
            lit |= 1u << st;
            if (bar_h > 10) {
                float px = fm_clampf(0.5f + (pan[k] - 0.5f) * 0.7f + ((float)k * (1.0f / 3.0f) - 0.5f) * 0.45f, 0.0f, 1.0f);
                int32_t cx = x0 + 18 + (int32_t)(px * (float)(w - 36));
                int32_t bh = 8 + (int32_t)(fm_clampf(semis[k] / 36.0f, 0.0f, 1.0f) * (float)(bar_h - 10));
                cv_round(cx - 8, ky - 4 - bh, 16, bh, 3, k == 0 ? K_NOW : K_DIM);
            }
        }
        /* 2-octave keyboard (14 white keys) */
        {
            static const uint8_t WST[7] = {0, 2, 4, 5, 7, 9, 11};
            static const int8_t BST[7] = {1, 3, -1, 6, 8, 10, -1};
            int32_t kw = w / 14, kx0 = x0 + (w - kw * 14) / 2;
            for (int wi = 0; wi < 14; wi++) {
                int st = (wi / 7) * 12 + WST[wi % 7];
                uint16_t kc = (st == 0 && (lit & 1u)) ? K_TEXT : (lit >> st & 1u) ? K_NOW : K_PANEL;
                cv_round(kx0 + wi * kw + 1, ky, kw - 2, kh, 2, kc);
            }
            for (int wi = 0; wi < 14; wi++) {
                int b = BST[wi % 7];
                if (b < 0 || wi == 13)
                    continue;
                int st = (wi / 7) * 12 + b;
                uint16_t kc = (lit >> st & 1u) ? K_NOW : K_BG;
                cv_round(kx0 + (wi + 1) * kw - kw / 3, ky, (kw * 2) / 3, (kh * 3) / 5, 1, kc);
            }
        }
        text_r(x0 + w, y0, &LFONT_XS, tp_info_par(TP_E2, p)->names[p[TP_E2] % TT_NCHORD], K_DIM);
        return;
    }
    if (src == FL_MODAL) {
        /* Specialized Physical Modal interface: standing wave (string/pipe) or live partial spectrum (bar/glass/bell/drum) */
        int mat = p[TP_E2] % NFL_MAT;
        float br = (float)p[TP_E3] / 127.0f, dp = (float)p[TP_E4] / 127.0f;
        if (mat == FL_MAT_STRING || mat == FL_MAT_PIPE) {
            pen_t pa = {0}, pb = {0};
            cv_rect(x0, (int32_t)cy, w, 1, K_LINE);
            cv_round(x0, (int32_t)cy - 6, 4, 12, 2, K_DIM);
            cv_round(x0 + w - 4, (int32_t)cy - 6, 4, 12, 2, K_DIM);
            for (int32_t x = 0; x <= w; x += 2) {
                float u = (float)x / (float)w, env = fm_expf(-u * (0.9f + 3.8f * dp));
                float mode1 = fm_sin_turns(u * (mat == FL_MAT_PIPE ? 1.5f : 1.0f));
                float mode2 = br * 0.55f * fm_sin_turns(u * (mat == FL_MAT_PIPE ? 4.5f : 3.0f));
                pen_to(&pa, (float)(x0 + x), cy - mode1 * env * amp * 0.85f, K_FAINT);
                pen_to(&pb, (float)(x0 + x), cy - fm_clampf((mode1 + mode2) * env, -1.2f, 1.2f) * amp * 0.85f, K_NOW);
            }
        } else {
            static const float PR[4][6] = {
                {1.0f, 3.93f, 9.54f, 16.5f, 24.0f, 32.0f},   /* marimba */
                {1.0f, 2.32f, 4.25f, 6.63f, 9.38f, 12.5f},   /* glass */
                {1.0f, 2.00f, 2.76f, 4.07f, 5.40f, 6.80f},   /* bell */
                {1.0f, 1.59f, 2.14f, 2.30f, 2.92f, 3.60f},   /* drum */
            };
            const float *pr = PR[clampi(mat - 1, 0, 3)];
            int32_t by = y0 + h - 6;
            pen_t pe = {0};
            cv_rect(x0, by, w, 1, K_LINE);
            for (int k = 0; k < 6; k++) {
                float lx = fm_clampf(fm_log2f(pr[k]) * 0.19f, 0.0f, 0.94f);
                int32_t px = x0 + 8 + (int32_t)(lx * (float)(w - 20));
                float lv = k == 0 ? 1.0f : (0.18f + 0.72f * br) / (1.0f + 0.35f * (float)k);
                int32_t bh = 6 + (int32_t)(lv * (float)(h - 22));
                cv_round(px - 4, by - bh, 8, bh, 2, k == 0 ? K_TEXT : K_NOW);
            }
            for (int32_t x = 0; x <= w; x += 4) {
                float u = (float)x / (float)w, env = fm_expf(-u * (1.0f + 4.5f * dp));
                pen_to(&pe, (float)(x0 + x), (float)by - env * (float)(h - 22), K_DIM);
            }
        }
        text_r(x0 + w, y0, &LFONT_XS, tp_info_par(TP_E2, p)->names[mat], K_DIM);
        return;
    }
    if (src == FL_WT) {
        /* Specialized 3D Wavetable Mountain interface: 5 isometric slices + active scan & warp cursor */
        int tb = p[TP_E2];
        float scan = (float)p[TP_E3] / 127.0f, wp = (float)p[TP_E4] / 127.0f;
        float bend = 0.5f + fm_minf(wp * 2.0f, 1.0f) * 0.42f, ka = 0.5f / bend, kb = 0.5f / (1.0f - bend);
        char num[16], unit[6];
        if (tb < WT_NTABLE && !wt_res_ok()) {            /* (the installer writes the tables after an update) */
            text_c(x0 + w / 2, y0 + h / 2 - 8, &FONT_XS, "reinstall SoundPlant", K_DIM);
            return;
        }
        cv_rect(x0, (int32_t)cy, w, 1, K_LINE);
        for (int g = 0; g < 5; g++) {
            pen_t pg = {0};
            float d = (float)g * 0.25f;
            float dy = (d - 0.5f) * (LARGE ? 14.0f : 20.0f);
            for (int32_t x = 0; x <= w; x += 4)
                pen_to(&pg, (float)(x0 + x), cy - dy - wt_value(tb, d, (float)x / (float)w) * amp * 0.58f, K_FAINT);
        }
        {
            pen_t pn = {0};
            float dy = (scan - 0.5f) * (LARGE ? 14.0f : 20.0f);
            for (int32_t x = 0; x <= w; x += 2) {
                float ph = (float)x / (float)w, q = ph < bend ? ph * ka : 0.5f + (ph - bend) * kb;
                pen_to(&pn, (float)(x0 + x), cy - dy - wt_value(tb, scan, q) * amp * 0.92f, K_NOW);
            }
        }
        if (wp > 0.02f)
            cv_rect(x0 + (int32_t)(bend * (float)w), y0 + 12, 1, h - 16, K_DIM);
        tp_text_par(TP_E2, tb, p, num, unit);
        text_r(x0 + w, y0, &LFONT_XS, num, K_DIM);
    } else if (src == FL_FM) {
        /* Specialized 2-OP FM interface: [M]->[C] operator diagram on left + live FM scope on right */
        int rk = p[TP_E2] % RO_NRATIO;
        float ratio = RO_RATIO[rk], dep = (float)p[TP_E3] / 127.0f, idx = dep * dep * 1.15f;
        int32_t sw = w - 62, sx0 = x0 + 62;
        int32_t bh = LARGE ? 18 : 22, my = y0 + (LARGE ? 2 : 4), cy2 = y0 + h - bh - (LARGE ? 2 : 4);
        char rtxt[16], unit[6];
        tp_text_par(TP_E2, rk, p, rtxt, unit);
        /* Modulator block [M] + ratio */
        cv_round(x0, my, 52, bh, 4, p[TP_E3] > 0 ? K_TINT : K_PANEL);
        text_c(x0 + 26, cap_y(my, bh, &LFONT_XS), &LFONT_XS, rtxt, p[TP_E3] > 0 ? K_NOW : K_TEXT);
        /* Arrow M -> C with live modulation depth bar centered in the bridge */
        cv_rect(x0 + 25, my + bh, 2, cy2 - (my + bh), dep > 0.01f ? K_NOW : K_LINE);
        if (p[TP_E3] > 0) {
            int32_t mw = 6 + (40 * p[TP_E3]) / 127;
            cv_round(x0 + 26 - mw / 2, (my + bh + cy2) / 2 - 2, mw, 4, 2, K_NOW);
        }
        /* Carrier block [C] + feedback/tine indicator */
        cv_round(x0, cy2, 52, bh, 4, K_PANEL2);
        text_c(x0 + 26, cap_y(cy2, bh, &LFONT_XS), &LFONT_XS, p[TP_E4] > 4 ? "C + fb" : "carrier", K_TEXT);
        /* Live FM waveform scope */
        cv_rect(sx0, (int32_t)cy, sw, 1, K_LINE);
        {
            pen_t pn = {0};
            for (int32_t x = 0; x <= sw; x += 2) {
                float ph = (float)x / (float)sw * 2.0f;
                float y = fm_sin_turns(ph + idx * fm_sin_turns(ph * ratio));
                pen_to(&pn, (float)(sx0 + x), cy - y * amp, K_NOW);
            }
        }
    } else {
        /* Specialized Analog / Acid 303 interface: unison wave stack + 303 diode curve + voice architecture strip */
        static const float OFF[7] = {0.0f, 0.3f, -0.3f, 0.6f, -0.6f, 1.0f, -1.0f};
        int n = clampi(p[TP_E4], 1, 7), acid = p[TP_FTYPE] == FT_ACID;
        float wv = (float)p[TP_E2] / 127.0f, det = (float)p[TP_E3] / 127.0f;
        float fan = (float)p[TP_X4] / 127.0f * ((float)h * 0.16f);
        cv_rect(x0, (int32_t)cy, w, 1, K_LINE);
        for (int j = n - 1; j >= 0; j--) {
            pen_t pn = {0};
            float o = n > 1 ? OFF[j] : 0.0f, dr = n > 1 ? o * det * (float)f / 24.0f : 0.0f;
            float al = amp * (0.68f + 0.28f * pic_lvl);
            for (int32_t x = 0; x <= w; x += 2) {
                float ph = (float)x / (float)w * 2.5f + dr, fr = ph - fm_floorf(ph);
                pen_to(&pn, (float)(x0 + x), cy - o * fan - flora_wave_y(fr, wv) * al, j == 0 ? K_NOW : K_DIM);
            }
        }
        if (acid) {
            /* Live 303 diode-ladder resonance peak overlay */
            float cx = (float)p[TP_CUT] / 127.0f * (float)w;
            float rq = 0.25f + (float)p[TP_RES] / 127.0f * 0.75f;
            pen_t pa = {0};
            for (int32_t x = 0; x <= w; x += 4) {
                float d = ((float)x - cx) * 0.045f;
                float pk = rq / (1.0f + d * d * 4.0f);
                pen_to(&pa, (float)(x0 + x), (float)(y0 + h - 10) - pk * (float)(h - 20), K_TEXT);
            }
        }
        if (!LARGE && h >= 66) {
            char st[48], *e = st;
            *e = 0;
            if (p[TP_VMODE] == VM_MONO || p[TP_VMODE] == VM_LEGATO)
                e = s_cat(e, p[TP_VMODE] == VM_LEGATO ? "legato" : "mono");
            else
                e = s_cat(num_s((uint32_t)n, e), "v");
            if (p[TP_O2WAVE] && p[TP_X2])
                e = s_cat(e, " +G2");
            if (p[TP_X3])
                e = s_cat(e, " +sub");
            if (p[TP_KSYNC])
                e = s_cat(e, " +fold");
            if (p[TP_FL_PENV])
                e = s_cat(e, " +penv");
            if (p[TP_FTYPE] == FT_FORMANT)
                e = s_cat(e, " fmt");
            cv_text(x0, y0 + h - 12, &FONT_XS, st, K_DIM);
        }
    }
}

/* the drumline: eleven pads, each key's model, the shown one ringed, hits flashing */
static uint8_t pad_lvl[NDRUM];                       /* each pad's flash as draw_engine last eased it */
static uint32_t pad_a(int k) { return pad_lvl[k] >= 200u ? 16u : pad_lvl[k] * 16u / 200u; }   /* its ink, of 16 */
#define PIC_VEILED 0xFFFFFFFFu                      /* pic_drumline's f: a silent kit's faint pads */
static void pic_drumline(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p, uint32_t f)
{
    int32_t pw = w / 6, ph = h / 2;
    (void)f;
    for (int k = 0; k < DL_NSOUND; k++) {
        int32_t x = x0 + (k % 6) * pw + 2, y = y0 + (k / 6) * ph + 2;
        if (f == PIC_VEILED) {                       /* a silent kit: the pads faint and bare, under kit_silent_veil */
            cv_rect(x, y, pw - 4, ph - 4, col_mix(K_PANEL, K_BG, 10));
            continue;
        }
        uint32_t a = pad_a(k);                       /* the flash fades (a retrigger brightens it: no dark frame
                                                      * between two hits); the text dark on a pad lit past half */
        uint16_t base = k == ui.dsound ? K_PANEL2 : K_PANEL;
        static const char PAD[] =
            "kick\0snare\0hat\0clap\0shakr\0tamb\0strng\0cong\0tom\0fm\0"
            "smpl\0xkick\0xsnr\0xhat\0xclap\0xtom\0xrim\0xfm\0"
            "xnois\0clang\0sophi\0" "9kick\0" "9snr\0" "9tom\0" "9rim\0" "9clap\0"
            "9hat\0" "9open\0" "9ride\0" "9crsh";
        static const char PAD4[] =
            "kick\0snr\0hat\0clap\0shk\0tmb\0strg\0cga\0tom\0fm\0"
            "smp\0xkck\0xsnr\0xhat\0xclp\0xtom\0xrim\0xfm\0"
            "xnoi\0clng\0soph\0" "9kck\0" "9snr\0" "9tom\0" "9rim\0" "9clp\0"
            "9hat\0" "9opn\0" "9rid\0" "9crs";   /* (large type: four letters at most) */
        const char *nm = str_nth(LARGE ? PAD4 : PAD, p[TP_DRUM(k, DP_MODEL)] % NDM);
        char t[4];
        cv_round(x, y, pw - 4, ph - 4, 4, col_mix(base, K_NOW, a));
        if (k == ui.dsound)
            cv_frame(x, y, pw - 4, ph - 4, 4, K_SEL, col_mix(K_PANEL2, K_NOW, a));
        if (LARGE) {                                 /* large type: the name alone, the pads in the black keys' order */
            const felucca_font_t *pf = &FONT_XS;     /* (its letters 1 px closer, else 15 px, 2 px left each side) */
            soundplant_track = text_w(pf, nm) > pw - 10;
            if (text_w(pf, nm) > pw - 10)
                pf = &LFONT_S, soundplant_track = 0;
            text_c(x + (pw - 4) / 2, cap_y(y, ph - 4, pf), pf, nm, a >= 8u ? K_BG : K_TEXT);
            soundplant_track = 0;
            continue;
        }
        {
            int32_t tw = text_w(&FONT_XS, nm);
            text_fit(tw <= pw - 9 ? x + (pw - 4 - tw) / 2 : x + 3, y + (ph - 4) / 2 - 6, &FONT_XS, nm, pw - 9,
                     a >= 8u ? K_BG : K_TEXT);
        }
        num_s((uint32_t)k + 1u, t);
        cv_text(x + 3, y, &FONT_XS, t, a >= 8u ? K_BG : K_FAINT);
    }
}
static void pic_clock(int trk)                       /* (the clock eases out: its speed follows the sound up at once and
                                                      * down over ~half a second, so a picture slows to rest, not stops) */
{
    static uint32_t last;
    static float ft, spd;
    static int shown = -1;
    float q = (float)ui_peak[trk] * (1.0f / 16383.5f);   /* (meters_take's) */
    uint32_t lv;
    if (trk != shown) {                              /* another track: its own level and speed, not the last one's fade */
        shown = trk;
        met_restart(&met, MET_PIC);
        spd = q > 0.005f ? 1.0f : 0.0f;
    }
    lv = met_step(&met, MET_PIC, met_db(fm_minf(lin_db(q * 2.0f), 0.0f)), 80u);   /* (80 dB a second: the 0.86 a frame it was at 60) */
    pic_lvl = lv < met_db(-40.0f) ? 0.0f : fm_exp2f(((float)lv * (1.0f / (float)MET_ONE) + (float)MET_FLOOR_DB) * (1.0f / 6.0206f));
    spd += ((pic_lvl > 0.0f ? 1.0f : 0.0f) - spd) * (pic_lvl > 0.0f ? 0.5f : 0.06f);
    if (spd < 0.02f && pic_lvl <= 0.0f)
        spd = 0.0f;
    if (!an.still && an.now - last <= MV_GAP_MS)     /* (a frame is 16 ms: the picture's units; held in Motion still) */
        ft += spd * (float)(an.now - last) * (1.0f / 16.0f);
    if (ft >= 16777216.0f)                           /* (a float counts whole frames exactly to 2^24) */
        ft -= 16777216.0f;
    pic_f = (uint32_t)ft;
    last = an.now;
}
/* a track's parameters as they sound now: its own, a lock's or a motion's value over each (engine_live): what the
 * pages' pictures draw, so a recorded motion moves them as it plays back (one buffer: one track at a time) */
static const uint8_t *par_now(int trk)
{
    static uint8_t now[NTP];
    const uint8_t *par = proj.trk[trk].par;
    for (int i = 0; i < NTP; i++) {
        int lv = engine_live(trk, i);
        now[i] = lv >= 0 ? (uint8_t)lv : par[i];
    }
    for (int k = 0; mv.of == trk && k < 2; k++)  /* MOD VIEW: a mod envelope's knob where it sounds (the scan's frame) */
        if (mv.mp[k] >= 0 && mv.mp[k] < NTP) {
            const tp_info_t *in = tp_info_par(mv.mp[k], par);
            now[mv.mp[k]] = (uint8_t)clampi(now[mv.mp[k]] + f_floor(mv.moff[k] + 0.5f), in->lo, in->hi);
        }
    return now;
}
/* the MIDI engine: a MIDI port in the middle, lit as a note goes out; its eight knobs' values as thin bars either
 * side, four and four, each with its CC under it, the page's four bright */
static void pic_midi(int32_t x0, int32_t y0, const uint8_t *p, int second, int hit)
{
    static const int8_t PIN[5][2] = {{-13, 0}, {-9, -9}, {0, -13}, {9, -9}, {13, 0}};   /* DIN-5, 180 degrees */
    int32_t cx = 120, cy = y0 + 30;
    char t[8];
    for (int k = 0; k < 8; k++) {
        int v = p[k < 4 ? TP_E1 + k : TP_X1 + k - 4], hb = 1 + v * 55 / 127, on = (k >= 4) == (second != 0);
        int32_t x = k < 4 ? x0 + k * 20 : 2 * cx - 4 - x0 - (7 - k) * 20;   /* (the right four: the left's mirror) */
        cv_round(x, y0, 4, 56, 2, K_LINE);
        cv_round(x, y0 + 56 - hb, 4, hb, 2, on ? K_NOW : K_FAINT);
        num_s(p[midi_cc_par(k)] % NMIDI_CC, t);
        text_c(x + 2, y0 + 62, &FONT_XS, t, on ? K_TEXT : K_DIM);
    }
    cv_round(cx - 25, cy - 25, 50, 50, 25, hit > 40 ? K_NOW : K_LINE);
    cv_round(cx - 21, cy - 21, 42, 42, 21, hit > 40 ? K_NOW : K_BG);
    cv_round(cx - 3, cy + 18, 6, 5, 1, hit > 40 ? K_BG : K_LINE);   /* the key */
    for (int i = 0; i < 5; i++)
        cv_round(cx + PIN[i][0] - 2, cy + PIN[i][1] - 2, 5, 5, 2, hit > 40 ? K_BG : K_TEXT);
}
/* a silent kit (three kits sound at once): over its faint pads (pic_drumline PIC_VEILED), a box saying why */
static void kit_silent_veil(int32_t x0, int32_t y0, int32_t w, int32_t h)
{
    int32_t bw = w - 40, bh = LARGE ? 64 : 46, bx = x0 + (w - bw) / 2, by = y0 + (h - bh) / 2;
    cv_frame(bx, by, bw, bh, 6, K_REC, K_PANEL2);
    text_c(bx + bw / 2, by + (LARGE ? 8 : 6), &FONT_B, "SILENT", K_REC);
    text_c(bx + bw / 2, by + (LARGE ? 36 : 26), &FONT_S, "only 3 kits play", K_TEXT);
}
DRAW_FN void draw_engine(void)
{
    static int8_t pill_trk = -1, pill_ft = -1;
    static uint32_t pill_t0;
    int trk = sel_trk(), eg = proj.trk[trk].par[TP_ENGINE] % NENGINE;
    const uint8_t *p = par_now(trk);
    uint32_t h, pill_fl = 0u;
    slv_t slv;
    const int slice_pic = eg == EG_FLORA && eg_is_slice(p) && (ui.page == P_ENGINE || sl_page());
    pic_clock(trk);
    if (eg == EG_FLORA) {
        int ft = flora_type_id(p);
        if (pill_trk == trk && pill_ft >= 0 && pill_ft != ft && !an.still)
            pill_t0 = an.now;
        pill_trk = (int8_t)trk;
        pill_ft = (int8_t)ft;
        if (pill_t0 && !an.still) {
            uint32_t age = an.now - pill_t0;
            if (age < 160u)
                pill_fl = (160u - age) * 12u / 160u;
            else
                pill_t0 = 0;
        }
    } else
        pill_trk = -1, pill_ft = -1, pill_t0 = 0;
    h = hash_u(hash_u(2166136261u, 0xE0u), (uint32_t)trk | (uint32_t)eg << 4 | (uint32_t)ui.dsound << 8 |
                                          (uint32_t)ui.page << 12 | ((pic_f / 2) << 18));
    h = hash_u(h, (uint32_t)(pic_lvl * 32.0f) | pill_fl << 8);
    for (int i = 0; i < 4; i++)
        h = hash_u(h, p[TP_E1 + i]);
    if (eg == EG_FLORA) {
        h = hash_u(h, (uint32_t)p[TP_X1] | (uint32_t)p[TP_X2] << 8 | (uint32_t)p[TP_X3] << 16 | (uint32_t)p[TP_X4] << 24);
        h = hash_u(h, (uint32_t)p[TP_O2WAVE] | (uint32_t)p[TP_O2SHAPE] << 8 | (uint32_t)p[TP_KSYNC] << 16 | (uint32_t)p[TP_KSWEEP] << 24);
        h = hash_u(h, (uint32_t)p[TP_KCROSS] | (uint32_t)p[TP_KANALOG] << 8 | (uint32_t)p[TP_HPF] << 16 | (uint32_t)p[TP_FTYPE] << 24);
        h = hash_u(h, (uint32_t)p[TP_CUT] | (uint32_t)p[TP_RES] << 8 | (uint32_t)p[TP_VMODE] << 16);
        if (p[TP_E1] == FL_SAMPLE)
            h = hash_u(h, (uint32_t)smp_user_count() << 16 ^ smp_user_bytes());
        if (slice_pic)
            h = hash_u(h, slv_make(&slv, p, trk));
    } else if (eg == EG_MIDI) {
        eng_midi_hit[trk] = (uint8_t)(eng_midi_hit[trk] > 20 ? eng_midi_hit[trk] - 20 : 0);
        h = hash_u(h, (uint32_t)(eng_midi_hit[trk] > 40) | (uint32_t)p[TP_CHAN] << 8);
        for (int k = 0; k < 8; k++)
            h = hash_u(h, (uint32_t)p[k < 4 ? TP_E1 + k : TP_X1 + k - 4] | (uint32_t)p[midi_cc_par(k)] << 8);
    } else if (eg == EG_DRUMLINE) {
        static uint32_t fade_ms, fade_acc;
        uint32_t now = plat_ms(), el = now - fade_ms, d;
        fade_ms = now;
        fade_acc += (el > 1000u ? 1000u : el) * 3u;
        d = fade_acc / 5u;
        fade_acc %= 5u;
        for (int k = 0; k < DL_NSOUND; k++) {
            uint32_t v = eng_drum_hit[k];
            eng_drum_hit[k] = (uint8_t)(v > d ? v - d : 0u);
            pad_lvl[k] = eng_drum_hit[k];
            h = hash_u(h, p[TP_DRUM(k, DP_MODEL)] | pad_a(k) << 8);
        }
        h = hash_u(h, eng_kit_silent >> trk & 1u);
    }
    h = hash_s(h, proj.trk[trk].name);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        if (eg == EG_FLORA) {
            const char *tag = ui.page == P_OSC2 ? FG2_N[p[TP_O2WAVE] % NFG2]
                            : ui.page == P_KMOD ? "mod & shape"
                            : ui.page == P_SLICES ? "slices"
                            : ui.page == P_SUB ? "mix & tone"
                            : flora_type_tag(p);
            const felucca_font_t *tf = LARGE ? &LFONT_B : &FONT_B;
            int32_t pw = text_w(tf, tag) + 12;
            uint16_t pbg = ui.page == P_ENGINE ? col_mix(K_NOW, K_TEXT, pill_fl) : K_PANEL2;
            cv_round(8, 2, pw, 18, 4, pbg);
            cv_text(14, cap_y(2, 18, tf), tf, tag, ui.page == P_ENGINE ? K_BG : K_TEXT);
        } else {
            cv_text(10, 2, &FONT_B, EG_NAME[eg], K_TEXT);
            if (eg == EG_MIDI) {
                char ch[16];
                num_s((uint32_t)tp_midi_ch(p, trk) + 1u, s_cat(ch, "channel "));
                cv_text(60, 6, &FONT_S, ch, K_DIM);
            }
        }
        {
            char nm[NAME_LEN + 1];
            for (int i = 0; i < NAME_LEN; i++)
                nm[i] = proj.trk[trk].name[i];
            nm[NAME_LEN] = 0;
            if (nm[0])
                text_r(230, 3, &FONT_S, nm, K_DIM);
        }
        if (eg == EG_FLORA) {
            if (slice_pic)
                pic_slice(20, 24, PIC_H, &slv);
            else
                pic_flora(20, 24, 200, PIC_H, p, pic_f, ui.page);
        } else if (eg == EG_MIDI) {
            pic_midi(24, 30, p, ui.page == P_SUB, eng_midi_hit[trk]);
        } else {
            int silent = eng_kit_silent >> trk & 1u;
            if (LARGE)
                pic_drumline(2, 26, 236, MAIN_H - 26, p, silent ? PIC_VEILED : pic_f);
            else
                pic_drumline(10, 26, 220, 90, p, silent ? PIC_VEILED : pic_f);
            if (silent)
                kit_silent_veil(LARGE ? 2 : 10, 26, LARGE ? 236 : 220, LARGE ? MAIN_H - 26 : 90);
        }
    }
}

/* the aux tracks' pages */
/* the conductor's chips at cy, their numbers at ty: how each track follows (22 px, 27 apart) */
static void brain_chips(int src, int32_t cy, int32_t ty)
{
    for (int i = 0; i < NTRK; i++) {
        int32_t x = 12 + i * 27;
        int m = proj.trk[i].par[TP_BRAIN] % NBM;
        char t[12];
        num_s((uint32_t)i + 1u, t);
        if (src == i + 1) {                          /* the FOLLOW track: the chords come from it */
            cv_round(x, cy, 22, 22, 5, trk_ink(i));
            text_c(x + 11, ty, &FONT_B, t, K_BG);
            continue;
        }
        if (m == BM_DIATONIC || m == BM_HARMONY)
            cv_round(x, cy, 22, 22, 5, K_TEXT);
        else
            cv_frame(x, cy, 22, 22, 5, m == BM_TRANSPOSE || m == BM_DEGREE ? K_TEXT : K_LINE, K_BG);
        if (m >= BM_HARMONY)                         /* the harmony modes: a bar under the number */
            cv_rect(x + 6, cy + 18, 10, 2, m == BM_HARMONY ? K_BG : K_TEXT);
        text_c(x + 11, ty, &FONT_B, t, m == BM_DIATONIC || m == BM_HARMONY ? K_BG : m ? K_TEXT : K_FAINT);
    }
}
static void brain_tones(int32_t xr, int32_t y, uint32_t chord)   /* the active chord: the tones harmony plays */
{
    char cb[24], *q = cb;
    *q = 0;
    for (int i = 0; i < SN; i++) {
        int v = (int)(chord >> (8 * i) & 0xFFu);
        if (!v)
            continue;
        if (q != cb)
            q = s_cat(q, " ");
        q = s_cat(q, NOTE_NAME[v % 12]);
    }
    text_r(xr, y, &FONT_XS, cb, K_FAINT);
}
/* the conductor in large type (82 px): the key at 20 px (its own knobs show it at 31 on Engine), with the degree on
 * Engine; then what the page says (12 px, as the hints), and the tracks that follow as today's 22 px chips */
static void brain_large(const uint8_t *p, int key, int sc, int deg, int src)
{
    char t[48], *e;
    int32_t cy;                                      /* the chips' row */
    e = s_cat(s_cat(t, NOTE_NAME[key]), " ");
    s_cat(e, BS_NAME[sc]);
    cv_text(12, cap_y(0, 26, &FONT_B), &FONT_B, t, K_TEXT);
    if (ui.page == P_PLAY) {
        cv_text(12, 28, F_CAP, "press black keys 1 to 8 to route tracks", K_DIM);
        cv_text(12, 42, F_CAP, "tracks that follow", K_DIM);
        cy = 58;
    } else if (ui.page == P_SUB) {                   /* (the follow track's name: on its knob, and in the line) */
        /* (what the chips are: Engine says it over the same chips; here the follow track's two lines) */
        if (!src)
            cv_text(12, 29, F_CAP, "With follow off, the conductor's", K_DIM), cv_text(12, 41, F_CAP, "own keys and steps set the chords.", K_DIM);
        else if (is_drum(src - 1)) {
            s_cat(s_cat(t, TRACK_NAME[src - 1]), " is a kit, so it has no notes");
            cv_text(12, 29, F_CAP, t, K_REC);
        } else {
            s_cat(s_cat(t, TRACK_NAME[src - 1]), "'s notes set the chord.");
            cv_text(12, 29, F_CAP, t, K_DIM);
            cv_text(12, 41, F_CAP, "chords or bass; it follows nothing", K_DIM);
        }
        cy = 58;
    } else {
        e = s_cat(t, "degree ");
        if (deg > 0)
            e = s_cat(e, "+");
        num_i(deg, e);
        text_r(230, cap_y(0, 26, &FONT_B), &FONT_B, t, deg ? K_NOW : K_DIM);
        {   /* under the degree: a link, and the active chord's tones (what harmony plays) left of it */
            int32_t r = 230;
            if (p[TP_E4]) {
                text_r(r, 30, &FONT_XS, LINK_NAME[p[TP_E4] % 9], K_DIM);
                r -= text_w(&FONT_XS, LINK_NAME[p[TP_E4] % 9]) + 4;
                text_r(r, 30, &FONT_XS, "keys to", K_FAINT);
                r -= text_w(&FONT_XS, "keys to") + 8;
            }
            if (seq.brain_chord) {
                brain_tones(r, 30, seq.brain_chord);
            }
        }
        cv_text(12, 36, F_CAP, src ? "tracks that follow; the source in color" : "tracks that follow", K_DIM);
        cy = 52;
    }
    brain_chips(src, cy, cap_y(cy, 22, &FONT_B));
}
/* a page's title (FONT_B) and the line that says what it does: today under it; large type, right-aligned on the title's
 * line when it fits there (else under it). Returns the y under them */
static int32_t title_sub(const char *title, const char *sub, uint16_t sc)
{
    int32_t tw = cv_text(12, LY(4, cap_y(0, 26, &FONT_B)), &FONT_B, title, K_TEXT);
    if (!LARGE) {
        cv_text(12, 24, F_CAP, sub, sc);
        return 40;
    }
    if (tw + 10 + text_w(F_CAP, sub) <= 230) {
        text_r(230, cap_y(0, 26, F_CAP), F_CAP, sub, sc);
        return 28;
    }
    cv_text(12, 25, F_CAP, sub, sc);
    return 40;
}
static void draw_brain(void)
{
    const uint8_t *p = proj.trk[AUX_BRAIN].par;
    int key = seq.brain_key % 12, sc = seq.brain_scale % NBS, deg = (int8_t)seq.brain_deg, src = p[TP_E1] % 9u;
    uint32_t chord = seq.brain_chord;
    uint32_t h = hash_u(hash_u(hash_u(2166136261u, 0xB0u), (uint32_t)key | (uint32_t)sc << 4 |
                                          (uint32_t)(deg + 64) << 8 | (uint32_t)src << 16 | (uint32_t)ui.page << 20 |
                                          (uint32_t)p[TP_E4] << 26), chord);
    char t[48], *e;
    for (int i = 0; i < NTRK; i++)
        h = hash_u(h, proj.trk[i].par[TP_BRAIN] | (uint32_t)is_drum(i) << 4);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        if (LARGE) {
            brain_large(p, key, sc, deg, src);
            continue;
        }
        e = s_cat(s_cat(t, NOTE_NAME[key]), " ");
        s_cat(e, BS_NAME[sc]);
        cv_text(12, 4, &FONT_L, t, K_TEXT);
        if (src) {
            s_cat(s_cat(t, "chords from "), TRACK_NAME[src - 1]);
            text_r(230, 6, F_CAP, t, K_DIM);
        }
        if (ui.page == P_PLAY) {
            cv_text(12, 44, F_CAP, "press black keys 1 to 8 to route tracks", K_DIM);
        } else if (ui.page == P_SUB) {
            if (!src)
                cv_text(12, 34, F_CAP, "With follow off, the conductor's", K_DIM), cv_text(12, 48, F_CAP, "own keys and steps set the chords.", K_DIM);
            else if (is_drum(src - 1)) {
                s_cat(s_cat(t, TRACK_NAME[src - 1]), " is a kit, so it has no notes");
                cv_text(12, 40, F_CAP, t, K_REC);
            } else {
                s_cat(s_cat(t, TRACK_NAME[src - 1]), "'s notes set the chord.");
                cv_text(12, 34, &FONT_XS, t, K_DIM);
                cv_text(12, 48, &FONT_XS, "chords or bass; it follows nothing", K_DIM);
            }
        } else {
            e = s_cat(t, "degree ");
            if (deg > 0)
                e = s_cat(e, "+");
            num_i(deg, e);
            cv_text(12, 44, &FONT_B, t, deg ? K_NOW : K_DIM);
            if (chord) {                         /* the active chord: the tones harmony plays */
                brain_tones(230, 44, chord);
            }
            if (p[TP_E4]) {                      /* top right, under "chords from" when that shows */
                int32_t ky = src ? 20 : 6;
                text_r(230, ky, &FONT_XS, LINK_NAME[p[TP_E4] % 9], K_DIM), text_r(230 - text_w(&FONT_XS, LINK_NAME[p[TP_E4] % 9]) - 4, ky, &FONT_XS, "keys to", K_FAINT);
            }
        }
        cv_text(12, 70, F_CAP, src ? "tracks that follow; the source in color" : "tracks that follow", K_DIM);
        brain_chips(src, 86, 90);
    }
}
static void draw_punch(void)
{
    if (pats.glitch.mode == GLM_LAB) {
        uint32_t gm = seq_glitch_active(&seq);
        uint32_t h = hash_u(hash_u(2166136261u, 0xD7u), gm ^ (ui.keys << 3) ^ ((uint32_t)pats.glitch.target << 24) ^
                            ((uint32_t)pats.glitch.latch << 28));
        char t[64], *e;
        if (!begin_main(h))
            return;
        MAIN_BANDS {
            int n = 0;
            e = t;
            *t = 0;
            for (int i = 0; i < NGL_TIME; i++)
                if (gm >> i & 1u) {
                    if (n++) e = s_cat(e, " + ");
                    if (s_len(t) < 42) e = s_cat(e, GL_TIME_N[i]);
                }
            for (int i = 0; i < NGL_MOD; i++)
                if (gm >> (12 + i) & 1u) {
                    if (n++) e = s_cat(e, " + ");
                    if (s_len(t) < 44) e = s_cat(e, GL_MOD_N[i]);
                }
            if (!n)
                s_cat(t, "hold low glitch + high mods");
            {
                const felucca_font_t *f = !n ? &FONT_S : text_w(&FONT_B, t) <= 220 ? &FONT_B : text_w(&FONT_S, t) <= 220 ? &FONT_S : &FONT_XS;
                text_fit(10, f == &FONT_XS ? 6 : 4, f, t, 220, n ? K_NOW : K_DIM);
            }
            cv_text(10, 21, &FONT_XS, "time glitch", K_DIM);
            {
                char tg[20];
                s_cat(s_cat(tg, "tgt: "), GLT_N[pats.glitch.target % NGLT]);
                text_c(120, 21, &FONT_XS, tg, K_TEXT);
            }
            text_r(230, 21, &FONT_XS, "stack mods", K_DIM);
            for (int k = 0; k < 16; k++) {
                int32_t x = 8 + k * 14;
                int gb = glitch_bit_of_key(WHITE_K[k]);
                int on = gb >= 0 && (gm >> gb & 1u);
                cv_round(x, 39, 13, 43, 2, on ? K_NOW : gb < 0 ? K_PANEL : K_PANEL2);
                if (gb >= 0 && k < 7) {
                    static const char *const LI[7] = {"8", "6", "3", "B", "A", "R", "X"};
                    text_c(x + 6, 84, &FONT_XS, LI[k], on ? K_TEXT : K_DIM);
                } else if (gb >= 0 && k >= 7 && k < 14) {
                    static const char *const RI[7] = {"+", "-", "T", "E", "S", "B", "J"};
                    text_c(x + 6, 84, &FONT_XS, RI[k - 7], on ? K_TEXT : K_DIM);
                }
            }
            for (int k = 0; k < 11; k++) {
                int key = BLACK_K[k], gb = glitch_bit_of_key(key);
                int on = gb >= 0 && (gm >> gb & 1u);
                int32_t wi = 0;
                while (WHITE_K[wi] < key) wi++;
                cv_frame(8 + wi * 14 - 5, 39, 10, 25, 2, gb < 0 ? K_LINE : K_DIM, on ? K_NOW : K_BG);
            }
            cv_rect(8 + 7 * 14 - 1, 39, 2, 43, K_NOW);
            {
                char rb[24];
                int rc = seq.gl.rev_cnt[sel_trk() < NTRK ? sel_trk() : 0];
                num_s((uint32_t)rc, s_cat(rb, "REV "));
                s_cat(rb, "/16");
                cv_text(10, 99, &FONT_XS, rb, rc ? K_NOW : K_DIM);
                text_r(230, 99, &FONT_XS, pats.glitch.latch ? "latch on" : "combo hold", K_DIM);
            }
        }
        return;
    }
    uint32_t dm = eng_punch_drum, mm = eng_punch_mel;
    uint32_t h = hash_u(hash_u(2166136261u, 0xD0u), dm ^ (mm << 12) ^ (ui.keys << 3) ^ (ui.punch_latched << 7));
    char t[64], *e;
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        int n = 0;
        e = t;
        *t = 0;
        for (int fx = 0; fx < NPUNCH_FX; fx++) {
            int on = fx < PX_MEL ? (dm >> fx & 1u) : (mm >> (fx - PX_MEL) & 1u);
            if (!on || !PX_VALID(fx))
                continue;
            if (n++)
                e = s_cat(e, ", ");
            if (s_len(t) < 40)
                e = s_cat(e, PUNCH_NAME[fx & 15]);
        }
        if (!n)
            s_cat(t, "hold a key to throw an effect");
        {   /* (the effects held: smaller as more are held, cut only past the smallest) */
            const felucca_font_t *f = !n ? &FONT_S : text_w(&FONT_B, t) <= 220 ? &FONT_B : text_w(&FONT_S, t) <= 220 ? &FONT_S : &FONT_XS;
            text_fit(10, f == &FONT_XS ? 6 : 4, f, t, 220, n ? K_NOW : K_DIM);
        }
        cv_text(10, 24, &FONT_XS, "drums", K_DIM);
        text_r(230, 24, &FONT_XS, "melodic", K_DIM);
        for (int k = 0; k < 16; k++) {                   /* the keys: two octaves, the ones in effect lit */
            int32_t x = 8 + k * 14;
            int fx = punch_of_key(WHITE_K[k]);
            int on = fx >= 0 && (fx < PX_MEL ? (dm >> fx & 1u) : (mm >> (fx - PX_MEL) & 1u));
            cv_round(x, 40, 13, 60, 2, on ? K_NOW : fx < 0 ? K_PANEL : K_PANEL2);
            if (fx >= 0 && k < 7) {                      /* the drum octave's initials: m s r e b f j */
                char ini[2] = {PUNCH_NAME[fx & 15][0], 0};
                text_c(x + 6, 102, &FONT_XS, ini, K_DIM);
            }
        }
        for (int k = 0; k < 11; k++) {
            int key = BLACK_K[k], fx = punch_of_key(key);
            int on = fx >= 0 && (fx < PX_MEL ? (dm >> fx & 1u) : (mm >> (fx - PX_MEL) & 1u));
            int32_t wi = 0;
            while (WHITE_K[wi] < key)
                wi++;
            cv_frame(8 + wi * 14 - 5, 40, 10, 34, 2, fx < 0 ? K_LINE : K_DIM, on ? K_NOW : K_BG);
        }
        cv_rect(8 + 7 * 14 - 1, 36, 2, 70, K_DIM);
        cv_text(120, 104, &FONT_XS, proj.trk[AUX_PUNCH].par[TP_E1] ? "latch on" : "while held", K_DIM);
    }
}
static void draw_play(void)
{
    int trk = sel_trk();
    const uint8_t *p = par_now(trk);
    uint32_t h = hash_u(hash_u(2166136261u, 0x9Au), (uint32_t)trk | (uint32_t)p[TP_VMODE] << 4 | (uint32_t)eng_voices << 24);
    char t[40];
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        const char *sub = p[TP_VMODE] % 4 == VM_POLY ? (p[TP_E1] == FL_CHORD ? "one chord at a time, with a tail" : "up to 6 notes at once")
                        : p[TP_VMODE] % 4 == VM_MONO ? "one voice, every key restarts it"
                        : p[TP_VMODE] % 4 == VM_RETRIG ? "one voice, each note from silence" : "one voice, held keys glide";
        int32_t ty;
        if (LARGE)                                       /* (large type: the line on the title's, right) */
            ty = title_sub(tp_info_par(TP_VMODE, p)->names[p[TP_VMODE] % 4], sub, K_DIM);
        else {
            cv_text(12, 6, &FONT_B, tp_info_par(TP_VMODE, p)->names[p[TP_VMODE] % 4], K_TEXT);
            cv_text(12, 26, F_CAP, sub, K_DIM);
            ty = 0;
        }
        for (int v = 0; v < NVOICE; v++)                 /* (large type: the dots as big as the line's room allows) */
            cv_round(12 + v * LY(13, 16), LY(50, ty + 8), LY(10, 13), LY(10, 13), 3, v < eng_voices ? K_NOW : K_LINE);
        num_s((uint32_t)eng_voices, s_cat(t, "voices sounding "));
        cv_text(12, LY(66, ty + 28), LY(F_CAP, &FONT_XS), t, K_DIM);
    }
}
/* Play 2: the track's volume alone, a wedge of sixteen bars lit up to it (as the knob turns, or motion moves it) */
static void draw_volume(void)
{
    int trk = sel_trk(), v = par_now(trk)[TP_VOLUME], lit = (v * 16 + 63) / 127;
    uint32_t h = hash_u(hash_u(2166136261u, 0x0Du), (uint32_t)trk | (uint32_t)v << 4);
    int32_t top, base;
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        top = title_sub("volume", "this sound's level, before Mix", K_DIM) + 8;
        base = MAIN_H - 10;
        for (int i = 0; i < 16; i++) {                   /* (each bar taller: louder to the right) */
            int32_t bh = 6 + (base - top - 6) * i / 15;
            cv_round(12 + i * 14, base - bh, 10, bh, 3, i < lit ? K_NOW : K_LINE);
        }
    }
}
/* a MIDI track's Play 2: the sound's octave, five places, the one now lit */
static void draw_play2(void)
{
    static const char *const WHAT[5] = {"two octaves down (sub)", "an octave down (bass)", "as played",
                                        "an octave up", "two octaves up"};
    int trk = sel_trk(), o = proj.trk[trk].par[TP_OCT] % 5;
    uint32_t h = hash_u(hash_u(2166136261u, 0x0Cu), (uint32_t)trk | (uint32_t)o << 4);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        cv_text(12, 6, &FONT_B, "octave", K_TEXT);
        cv_text(12, 26, &FONT_XS, WHAT[o], K_DIM);
        for (int i = 0; i < 5; i++) {
            static const char *const LAB[5] = {"-2", "-1", "0", "+1", "+2"};
            int x = 24 + i * 40;
            cv_round(x, 52, 32, 24, 5, i == o ? K_NOW : K_LINE);
            text_c(x + 16, 57, &FONT_XS, LAB[i], i == o ? K_BG : K_DIM);
        }
    }
}
/* a drum key's own envelope: its lag (flat), the attack's rise, the hold, the decay's fall */
static void draw_key_env(void)
{
    int trk = sel_trk(), key = ui.dsound % DL_NSOUND;
    const uint8_t *p = par_now(trk) + TP_DRUM(key, 0);
    uint32_t h = hash_u(hash_u(2166136261u, 0xE8u), (uint32_t)trk | (uint32_t)key << 4 | (uint32_t)p[DP_ATTACK] << 8 |
                                          (uint32_t)p[DP_HOLD] << 16 | (uint32_t)p[DP_DECAY] << 24);
    float x0 = 16.0f, w = 208.0f, hh = 84.0f, base = 16.0f + hh, px[48], py[48];
    int open = p[DP_DECAY] >= 127;
    char t[48];
    h = hash_u(h, p[DP_LAG] | (uint32_t)p[DP_MODEL] << 8);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        float x = x0;
        int n = 0;
        pen_t pn = {0};
        cv_rect(16, 16 + 84, 208, 1, K_LINE);
        px[n] = x, py[n++] = base;
        x += (float)p[DP_LAG] * 20.0f / 127.0f;          /* the lag */
        px[n] = x, py[n++] = base;
        {
            float a = p[DP_ATTACK] ? 2.0f + (float)p[DP_ATTACK] * 42.0f / 127.0f : 0.0f;
            for (int i = 1; i <= 8; i++)
                px[n] = x + a * (float)i / 8.0f, py[n++] = base - hh * (float)i / 8.0f;
            x += a;
        }
        x += (float)p[DP_HOLD] * 36.0f / 127.0f;         /* the hold */
        px[n] = x, py[n++] = base - hh;
        if (open) {
            px[n] = x0 + w, py[n++] = base - hh;
        } else {
            float d = 6.0f + (float)p[DP_DECAY] * 98.0f / 127.0f;
            for (int i = 1; i <= 24; i++) {
                float u = (float)i / 24.0f;
                px[n] = x + d * u, py[n++] = base - hh * ease_exp(u);
            }
        }
        under_pts(px, py, n, (int32_t)base);             /* under the curve, the track's colour thinned */
        pen_pts(&pn, px, py, n, K_NOW);
        s_cat(s_cat(t, DL_SOUND_NAME[key]), open ? "'s envelope, decay off (full length)" : "'s envelope");
        text_fit(16, LY(16 + 84 + 3, MAIN_H - 15), F_CAP, t, 208, K_DIM);
    }
}
/* a filter's response in dB at x px from its cutoff (an octave every 22 px): a resonant two-pole section,
 * squared for the 24 dB types; hp mirrors it, bp is its band-pass with the peak at unity */
static float filt_db(float dx, float q, int hp, int bp, int steep)
{
    float wn = fm_exp2f(dx / 22.0f), m2;
    if (hp)
        wn = 1.0f / wn;
    m2 = (1.0f - wn * wn) * (1.0f - wn * wn) + wn * wn / (q * q);   /* 1 / |H|^2 */
    if (bp)
        m2 = m2 * q * q / (wn * wn > 1e-6f ? wn * wn : 1e-6f);
    return -3.0103f * fm_log2f(m2 > 1e-6f ? m2 : 1e-6f) * (steep ? 2.0f : 1.0f);
}
/* the y of db on a filter picture: 0 dB sits 22 px under the top, -48 dB at the bottom; a peak eases into the top
 * rather than running into it (a resonant 24 dB filter reaches +30 dB: cut off flat, it would look square) */
static float filt_y(float db, int32_t y0, int32_t hh)
{
    float s = (float)(hh - 22) / 48.0f;
    if (db > 0.0f)
        return (float)y0 + 22.0f - 22.0f * (1.0f - fm_exp2f(-db * s * (1.0f / 22.0f) * 1.4427f));
    return (float)y0 + 22.0f - db * s;
}
static float filt_yc(float db, int32_t y0, int32_t hh)   /* filt_y kept on the picture */
{
    float y = filt_y(db, y0, hh);
    return y < (float)y0 ? (float)y0 : y > (float)(y0 + hh) ? (float)(y0 + hh) : y;
}
/* a drum key's own filter: its response at the cutoff (bright), at where the envelope takes the cutoff
 * (faint), the cutoff's mark; off: a flat line */
static void draw_key_filter(void)
{
    int trk = sel_trk(), key = ui.dsound % DL_NSOUND;
    const uint8_t *p = par_now(trk) + TP_DRUM(key, 0);
    int ft = p[DP_FTYPE] % NDF;
    uint32_t h = hash_u(hash_u(2166136261u, 0xF2u), (uint32_t)trk | (uint32_t)key << 4 | (uint32_t)ft << 8 |
                                          (uint32_t)p[DP_CUT] << 12 | (uint32_t)p[DP_RES] << 20);
    int32_t x0 = 16, y0 = 12, w = 208, hh = 84, fc = x0 + 10 + p[DP_CUT] * (w - 20) / 127;
    char t[48];
    h = hash_u(h, p[DP_FENV] | (uint32_t)p[DP_DRIVE] << 8);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        cv_rect(x0, y0 + hh, w, 1, K_LINE);
        if (ft == DF_OFF) {
            cv_rect(x0, y0 + 22, w, 2, K_DIM);
            s_cat(s_cat(t, DL_SOUND_NAME[key]), ": no filter. Press PRESET to add one");
            text_fit(x0, y0 + hh + 3, LY(&FONT_XS, F_CAP), t, w, K_DIM);
            continue;
        }
        {
            float q = 0.7f + (float)p[DP_RES] * 6.0f / 127.0f, ys[209], ye[209];
            float reach = ((float)p[DP_FENV] - 64.0f) * (6.0f / 64.0f) * 22.0f;   /* the envelope's reach, px */
            int hp = ft == DF_HP, bp = ft == DF_BP;
            pen_t pn = {0}, pe = {0};
            for (int32_t x = 0; x <= w; x++) {
                ys[x] = filt_yc(filt_db((float)(x0 + x - fc), q, hp, bp, 0), y0, hh);
                ye[x] = filt_yc(filt_db((float)(x0 + x - fc) - reach, q, hp, bp, 0), y0, hh);
            }
            under_ys(ys, x0, w, y0 + hh);
            if (p[DP_FENV] != 64)
                pen_ys(&pe, ye, x0, w, K_DIM);
            pen_ys(&pn, ys, x0, w, K_NOW);
        }
        cv_rect(fc, y0, 1, hh, K_FAINT);
        {
            char *e = s_cat(s_cat(s_cat(t, DL_SOUND_NAME[key]), ": "), tp_info_par(TP_DRUM(key, DP_FTYPE), proj.trk[trk].par)->names[ft]);
            if (p[DP_DRIVE])
                e = s_cat(e, ", driven");
            if (p[DP_FENV] != 64)
                s_cat(e, p[DP_FENV] > 64 ? ", the envelope opens it" : ", the envelope closes it");
        }
        text_fit(x0, y0 + hh + 3, &FONT_XS, t, w, K_DIM);
    }
}
DRAW_FN void draw_env(int which)                      /* 0 the amp's, 1 the filter's, 2 + e mod envelope e */
{
    int trk = sel_trk(), filter = which == 1, b = which == 0 ? TP_A : filter ? TP_FA : TP_ME(which - 2, ME_A);
    int drum = is_drum(trk) && filter;
    const uint8_t *p = par_now(trk);
    char cap[40], num[12], unit[6];
    uint32_t h = hash_u(hash_u(2166136261u, 0xE7u), (uint32_t)trk | (uint32_t)which << 4 | (uint32_t)p[b] << 8 |
                                          (uint32_t)p[b + 1] << 16 | (uint32_t)p[b + 2] << 24);
    float x0 = 16.0f, y0 = 16.0f, w = 208.0f, hh = 84.0f, base = y0 + hh, x = x0, a, d, r, s;
    float px[64], py[64], dy;
    int n = 0, st;
    h = hash_u(h, p[b + 3] | (uint32_t)drum << 8);
    if (which >= 2) {                                /* a mod envelope's: "to cutoff, +50 %, loop" */
        const int e = which - 2;
        h = hash_u(h, p[TP_ME(e, ME_TGT)] | (uint32_t)p[TP_ME(e, ME_AMT)] << 8 | (uint32_t)p[TP_ME(e, ME_LOOP)] << 16);
        tp_text_par(TP_ME(e, ME_TGT), p[TP_ME(e, ME_TGT)], p, num, unit);
        if (!p[TP_ME(e, ME_TGT)])
            s_cat(cap, "press SEL to choose a target");
        else {
            char *c = s_cat(s_cat(s_cat(cap, "to "), num), ", ");
            tp_text_par(TP_ME(e, ME_AMT), p[TP_ME(e, ME_AMT)], p, num, unit);
            c = s_cat(s_cat(c, num), unit);
            if (p[TP_ME(e, ME_LOOP)])
                s_cat(c, ", loop");
        }
    } else
        s_cat(cap, drum ? "shapes every sound in the kit" : filter ? "filter envelope" : "amp envelope");
    st = mv.of != trk ? 0 : which >= 2 ? mv.mst[which - 2] : filter ? mv.fst : mv.ast;   /* MOD VIEW: the newest note's
                                                      * stage and level, a dot (a mod envelope's too) */
    dy = base - hh * fm_clampf(which >= 2 ? mv.mlv[which - 2] : filter ? mv.flv : mv.alv, 0.0f, 1.0f);
    /* the shape as points: each stage a curve (attack easing in, decay and release falling exponentially) */
    if (drum) {                                      /* lag (a delay), attack, then the hit's length */
        a = 2.0f + p[TP_A] * 40.0f / 127.0f;
        d = 4.0f + p[TP_D] * 40.0f / 127.0f;
        r = 20.0f + p[TP_R] * 100.0f / 127.0f;
        px[n] = x, py[n++] = base;
        x += a;
        px[n] = x, py[n++] = base;
        for (int i = 1; i <= 12; i++) {
            float t = i / 12.0f;
            px[n] = x + d * t, py[n++] = base - hh * (1.0f - (1.0f - t) * (1.0f - t));
        }
        x += d;
        for (int i = 1; i <= 24; i++) {
            float t = i / 24.0f;
            px[n] = x + r * t, py[n++] = base - hh * ease_exp(t);
        }
    } else {
        a = 4.0f + p[b] * 60.0f / 127.0f;
        d = 4.0f + p[b + 1] * 60.0f / 127.0f;
        r = 4.0f + p[b + 3] * 60.0f / 127.0f;
        s = p[b + 2] / 127.0f;
        px[n] = x, py[n++] = base;
        for (int i = 1; i <= 12; i++) {
            float t = i / 12.0f;
            px[n] = x + a * t, py[n++] = base - hh * (1.0f - (1.0f - t) * (1.0f - t));
        }
        x += a;
        for (int i = 1; i <= 16; i++) {
            float t = i / 16.0f;
            px[n] = x + d * t, py[n++] = base - hh * (s + (1.0f - s) * ease_exp(t));
        }
        x += d;
        x = x0 + w - r;                              /* the sustain, then the release */
        px[n] = x, py[n++] = base - hh * s;
        for (int i = 1; i <= 16; i++) {
            float t = i / 16.0f;
            px[n] = x + r * t, py[n++] = base - hh * s * ease_exp(t);
        }
    }
    mv_dot = -1;
    mv_sus = st == 3 ? (mv_sus ? mv_sus : plat_ms() | 1u) : 0;
    if (st) {                                        /* the dot where its stage's curve is at its level (sustain: the
                                                      * decay's end; a release from above the sustain: its start),
                                                      * between the curve's points, so it glides rather than steps */
        int i = st == 4 ? 30 : st == 1 ? 1 : 13, e = st == 4 ? 45 : st == 1 ? 12 : 28;
        float sg = st == 1 ? -1.0f : 1.0f, g;        /* (the attack rises: its y falls) */
        while (i < e && (py[i] - dy) * sg < 0.0f)
            i++;
        g = py[i] - py[i - 1];
        mv_dot = (int32_t)(px[i] - (px[i] - px[i - 1]) * (g != 0.0f ? fm_maxf((py[i] - dy) / g, 0.0f) : 0.0f) + 0.5f);
        if (st == 3)                                 /* sustain: along its line over 7 s, then it waits at the end */
            mv_dot = (int32_t)(px[28] + (px[29] - px[28]) * fm_minf((float)(int32_t)(plat_ms() - mv_sus) * (1.0f / 7000.0f), 1.0f) + 0.5f);
        dy = (float)(int32_t)(dy + 0.5f);
        h = hash_u(h, (uint32_t)st | (uint32_t)dy << 4 | (uint32_t)mv_dot << 16);
    }
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        pen_t pn = {0};
        cv_rect(16, 16 + 84, 208, 1, K_LINE);
        under_pts(px, py, n, (int32_t)base);             /* under the curve, the track's colour thinned */
        pen_pts(&pn, px, py, n, K_NOW);
        if (st)
            pen_dot((float)mv_dot, dy, 2.5f, K_NOW, 1);   /* (a bead on the line, its colour) */
        cv_text(16, 16 + 84 + 3, &FONT_XS, cap, K_DIM);
    }
}
static void draw_filter(void)
{
    int trk = sel_trk();
    const uint8_t *p = par_now(trk);
    int ft = p[TP_FTYPE] % NFT, cut = p[TP_CUT], res = p[TP_RES], dyn = ft == FT_DYNAMIC;
    uint32_t h = hash_u(hash_u(2166136261u, 0xF1u), (uint32_t)trk | (uint32_t)ft << 4 | (uint32_t)cut << 8 | (uint32_t)res << 16 |
                                          (uint32_t)p[TP_KTRK] << 24);
    int32_t x0 = 16, y0 = 12, w = 208, hh = 84, fc = x0 + 10 + cut * (w - 20) / 127, py = -1, fm = fc;
    if (is_drum(trk) && ui.page == P_FILTER) {       /* a kit's Filter page: the key's own */
        draw_key_filter();
        return;
    }
    if (mv.of == trk)                                /* MOD VIEW: the curve at the cutoff as it sounds (the line: the knob) */
        fm = x0 + 10 + f_floor(fm_clampf((float)cut + mv.cut, 0.0f, 127.0f) * (float)(w - 20) * (1.0f / 127.0f));
    mv_fc = fm;
    if (fm != fc)
        h = hash_u(h, (uint32_t)fm);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        cv_rect(x0, y0 + hh, w, 1, K_LINE);
        if (is_drum(trk) && !dyn) {                      /* the kit's bus filter, switched off */
            cv_rect(x0, y0 + 22, w, 2, K_DIM);
            cv_text(x0, y0 + hh + 3, &FONT_XS, "No kit filter. Press PRESET to add one", K_DIM);
            continue;
        }
        if (dyn) {                                       /* low cut .. hi cut: the band that passes */
            int32_t lo = x0 + p[TP_CUT] * (w - 20) / 127, hi = x0 + 20 + p[TP_KTRK] * (w - 20) / 127;
            cv_round(lo, y0 + 10, hi > lo ? hi - lo : 2, hh - 10, 4, K_NOW_T);
            cv_rect(lo, y0 + 10, 2, hh - 10, K_NOW);
            cv_rect(hi, y0 + 10, 2, hh - 10, K_NOW);
            cv_text(x0, y0 + hh + 3, &FONT_XS, "kit filter: low cut, compression, drive, hi cut", K_DIM);
            continue;
        }
        {
            /* the response: a resonant two-pole section (squared for the 24 dB types) on a log frequency axis, an
             * octave every 22 px, in dB, 0 dB 22 px under the top, -48 at the bottom */
            float q = 0.7f + (float)res * 6.0f / 127.0f, ys[209];
            int steep = ft == FT_LP24 || ft == FT_LADDER, hp = ft == FT_HP12, bp = ft == FT_BP12;
            pen_t pn = {0};
            (void)py;
            if (ft == FT_FORMANT) {
                static const float VF1[5] = {730.0f, 530.0f, 270.0f, 570.0f, 300.0f};
                static const float VF2[5] = {1090.0f, 1840.0f, 2290.0f, 840.0f, 870.0f};
                float u = (float)cut * (4.0f / 127.0f);
                int idx = (int)u;
                float fr = u - (float)idx;
                if (idx >= 4) { idx = 3; fr = 1.0f; }
                float f1x = (float)x0 + fm_log2f((VF1[idx] + (VF1[idx + 1] - VF1[idx]) * fr) * 0.02f) * 22.0f;
                float f2x = (float)x0 + fm_log2f((VF2[idx] + (VF2[idx + 1] - VF2[idx]) * fr) * 0.02f) * 22.0f;
                for (int32_t x = 0; x <= w; x++) {
                    float d1 = filt_db((float)(x0 + x) - f1x, q * 0.85f, 0, 1, 0);
                    float d2 = filt_db((float)(x0 + x) - f2x, q * 0.85f, 0, 1, 0);
                    ys[x] = filt_yc(d1 > d2 ? d1 : d2, y0, hh);
                }
            } else {
                for (int32_t x = 0; x <= w; x++)
                    ys[x] = filt_yc(filt_db((float)(x0 + x - fm), q, hp, bp, steep), y0, hh);
            }
            under_ys(ys, x0, w, y0 + hh);                /* under the curve, the track's colour thinned */
            pen_ys(&pn, ys, x0, w, K_NOW);
        }
        cv_rect(fc, y0, 1, hh, K_FAINT);
        if (ft == FT_FORMANT) {
            static const char *const VN[5] = {"formant A", "formant E", "formant I", "formant O", "formant U"};
            int vi = (cut * 4 + 63) / 127;
            cv_text(x0, y0 + hh + 3, &FONT_XS, VN[vi > 4 ? 4 : vi], K_DIM);
        } else
            cv_text(x0, y0 + hh + 3, &FONT_XS, tp_info_par(TP_FTYPE, p)->names[ft], K_DIM);
        text_r(x0 + w, y0 + hh + 3, &FONT_XS, p[TP_KTRK] ? "key tracking on" : "", K_DIM);
    }
}
static float pic_atan(float x)                       /* atan x, x >= 0 (a picture's: about 0.001 rad) */
{
    int inv = x > 1.0f;
    float y, x2;
    if (inv)
        x = 1.0f / x;
    x2 = x * x;
    y = x * (0.99997726f + x2 * (-0.33262347f + x2 * (0.19354346f + x2 * (-0.11643287f + x2 * (0.05265332f - x2 * 0.01172120f)))));
    return inv ? 1.57079633f - y : y;
}
/* a slot page (Insert 1: a track's slot 1, Insert 2: its slot 2; FX I / II: the effect track's; Master FX the
 * master's): its effect (the reverb with its type), what it does, where it is, and a picture of it, from its knobs as
 * its effect names them: the dirt and the color their curves (synth.c slot_picture: the transfer, a crushed or
 * ring-modulated wave, the tilt's response, the dry dimmed behind); tremolo each side's level over two of its cycles
 * (the left bright, the right faint: apart by pan); the phaser, univibe and autowah their response; chorus and juno
 * their two taps' delays crossing; the delay its repeats; rumble its ducked tail; rat its clip; lofi its steps; the
 * reverb rings spreading. An effect without its memory says so (slot_memo) */
/* "memory full, so it's silent": a slot page's effect without its memory (set by a project, a preset, a lock or MIDI
 * where none was free; "": it has it) */
static void slot_memo(char *t, int pg)
{
    int st, q = slot_page(pg, &st);
    *t = 0;
    if (!(st < 0 ? engine_master_room() : is_fx(st) ? engine_fx_room(st - AUX_FX1) : engine_slot_room(st, q)))
        s_cat(t, "memory full, so it's silent");
}
static void draw_slot(int pg)
{
    static const char ABOUT[] =
        "no effect\0a soft saturation\0a distortion pedal\0"
        "a sine wavefolder\0fewer bits, lower sample rate\0a ring modulator\0"
        "a tilt EQ\0worn tape's warmth and wow\0an old sampler's grain\0"
        "a lofi sampler's grit\0the level rising and falling\0"
        "sweeping notches\0a throbbing vintage phase\0two voices swaying apart\0"
        "the Juno's chorus\0a filter your playing opens\0echoes in time with the tempo\0"
        "a low, dark tail that ducks\0";   /* (the reverb: its type) */
    uint8_t mp[NTP], ms[NTP];
    int trk, q;
    const uint8_t *p = slot_vals(pg, mp, &trk, &q);
    const int mst = trk < 0, drum = !mst && is_drum(trk), send = !mst && is_fx(trk);
    if (!mst)                                        /* (MOD VIEW: at the values the MOD lanes play) */
        p = mod_shown(trk, p, ms, NTP);
    const int pe = TP_SLOT[q][SL_EF], ef = p[pe] < NEF ? p[pe] : EF_OFF;
    const float k0 = (float)p[TP_SLOT[q][SL_K1]] / 127.0f, k1 = (float)p[TP_SLOT[q][SL_K2]] / 127.0f;
    const float k2 = (float)p[TP_SLOT[q][SL_K3]] / 127.0f, mix = (float)p[TP_SLOT[q][SL_MIX]] / 127.0f;
    uint32_t h = hash_u(hash_u(2166136261u, 0xC4u + (uint32_t)q),
                        (uint32_t)(trk + 1) | (uint32_t)ef << 5 | (uint32_t)drum << 10);
    int32_t x0 = 128, y0 = LY(8, 4), w = 100, hh = LY(96, 56), cy = y0 + hh / 2;   /* (large type: above the line that
                                                      * says what it does) */
    char t[64];
    for (int j = SL_K1; j <= SL_X1; j++)
        h = hash_u(h, p[TP_SLOT[q][j]]);
    h = hash_u(h, (uint32_t)mst | (uint32_t)send << 1 | (uint32_t)(send || mst ? 0 : ui.last_inst) << 4);
    slot_memo(t, pg);
    h = hash_s(h, t);
    if (!begin_main(h))
        return;
    const int nomem = t[0] != 0;
    MAIN_BANDS {
        char ln[64];
        if (nomem && !LARGE)                             /* (no memory: not playing) */
            wrap(12, 74, 80, &FONT_XS, t, K_TEXT);
        s_cat(ln, EFX[ef].name);
        ln[0] = (char)(ln[0] - 32);                      /* (its name a title: "Reverb") */
        cv_text(12, 4, &FONT_L, ln, K_TEXT);
        if (nomem && LARGE)                              /* (large type: the line at the foot, across the band, is what it
        * does or this note; where it is, small above it) */
        cv_text(12, 62, &FONT_XS, "memory full, so it's silent", K_TEXT);
        else if (ef != EF_REVERB)
            cv_text(12, LY(40, 62), &FONT_XS, str_nth(ABOUT, ef), K_DIM);
        else {                                           /* "Reverb · hall": its type under its name */
            cv_round(12, 36 + FONT_B.h / 2, 4, 4, 2, K_DIM);
            cv_text(20, 36, &FONT_B, RV_NAME[p[TP_SLOT[q][SL_X1]] % NRV], K_TEXT);
        }
        if (mst)
            s_cat(ln, "on the whole mix");
        else if (send)
            s_cat(s_cat(ln, trk == AUX_FX1 ? "send I, keys play " : "send II, keys play "), TRACK_NAME[inst_trk()]);
        else
            s_cat(s_cat(s_cat(ln, drum && !q ? "on all of " : "after "), TRACK_NAME[trk]),
                  q ? "'s insert 1" : drum ? "'s keys" : "'s filter");
        cv_text(12, LY(56, ef == EF_REVERB && !nomem ? 64 : 42), F_CAP, ln, K_DIM);
        if (efx_is_char(ef) || ef == EF_OFF) {           /* the curve, the dry one faint behind */
            const int pt = ef == EF_TILT || ef == EF_CRUSH || ef == EF_RING || ef == EF_SAMPLER;
            float ys[101], ds[101];
            pen_t pd = {0}, pn = {0};
            int32_t i;
            cv_rect(x0, cy, w, 1, K_LINE);
            if (!pt)
                cv_rect(x0 + w / 2, y0, 1, hh, K_LINE);
            for (i = 0; i <= w; i++) {
                float u = pt ? (float)i / (float)w : (float)i * 2.0f / (float)w - 1.0f;
                float y = fm_clampf(slot_picture(p, q, -1, u), -1.2f, 1.2f), d = fm_clampf(slot_picture(p, q, 0, u), -1.2f, 1.2f);
                ys[i] = (float)cy - y * (float)(hh / 2 - 6) / 1.2f;
                ds[i] = (float)cy - d * (float)(hh / 2 - 6) / 1.2f;
            }
            if (ef != EF_OFF)
                for (i = 0; i <= w; i++)
                    pen_to(&pd, (float)(x0 + i), ds[i], K_FAINT);
            for (i = 0; i < w; i++) {                /* between the curve and the axis, the track's colour thinned */
                int32_t yt = f_floor(ys[i] + 0.5f);
                if (yt < cy)
                    under_col(x0 + i, yt, cy - yt, 0);
                else if (yt > cy)
                    under_col(x0 + i, cy + 1, yt - cy, 1);
            }
            for (i = 0; i <= w; i++)
                pen_to(&pn, (float)(x0 + i), ys[i], ef == EF_OFF ? K_DIM : K_NOW);
        } else if (ef == EF_TREMOLO) {
            float d = k1 * 0.5f, pn = k2 * 0.5f;
            pen_t pl = {0}, pr = {0};
            cv_rect(x0, y0 + hh - 4, w, 1, K_LINE);
            for (int32_t i = 0; i <= w; i++) {
                float ph = 2.0f * (float)i / (float)w;
                float gl = 1.0f - d - d * fm_sin_turns(ph), gr = 1.0f - d - d * fm_sin_turns(ph + pn);
                pen_to(&pr, (float)(x0 + i), (float)(y0 + hh - 4) - gr * (float)(hh - 12), K_FAINT);
                pen_to(&pl, (float)(x0 + i), (float)(y0 + hh - 4) - gl * (float)(hh - 12), K_NOW);
            }
        } else if (ef == EF_PHASER || ef == EF_UNIVIBE || ef == EF_AUTOWAH) {   /* the response, 20 Hz .. 20 kHz: the
                                                          * sweep's middle bright, its ends faint */
            static const float UV[4] = {1.0f, 0.068f, 0.032f, 3.19f};
            const float fq = ef == EF_PHASER ? 100.0f * fm_exp2f(k0 * 5.64f) : 0.0f;   /* (the send's: dsp/efx.c) */
            cv_rect(x0, y0 + hh - 4, w, 1, K_LINE);
            for (int c = 0; c < 3; c++) {
                pen_t pn = {0};
                float u = c == 0 ? 0.5f : c == 1 ? 0.0f : 1.0f;   /* (where in the sweep) */
                float fc = ef == EF_PHASER ? fq * fm_exp2f(k1 * 3.0f * (2.0f * u - 1.0f))
                         : ef == EF_UNIVIBE ? 220.0f * fm_exp2f(k1 * 3.2f * u * u) : 180.0f * fm_exp2f(4.3f * u);
                for (int32_t i = 0; i <= w; i++) {
                    float f = 20.0f * fm_exp2f((float)i / (float)w * 9.97f), m;
                    if (ef == EF_AUTOWAH) {
                        float r = f / fc, kq = 2.0f - 1.9f * k1, a = 1.0f - r * r;
                        m = fm_minf(fm_rsqrtf(a * a + kq * kq * r * r) * 0.35f, 1.0f);
                    } else {
                        float ph = 0.0f, wet = ef == EF_PHASER ? 0.5f : 0.5f + 0.5f * k2;
                        for (int st = 0; st < 4; st++)
                            ph -= 2.0f * pic_atan(f / (fc * (ef == EF_PHASER ? 1.0f : UV[st])));
                        {
                            float re = 1.0f - wet + wet * fm_cosf(ph), im = wet * fm_sinf(ph);
                            m = fm_sqrtf(re * re + im * im);
                        }
                    }
                    pen_to(&pn, (float)(x0 + i), (float)(y0 + hh - 4) - m * (float)(hh - 12), c ? K_FAINT : K_NOW);
                }
            }
        } else if (ef == EF_CHORUS || ef == EF_JUNO) {   /* its two taps' delays over two cycles, crossing */
            float dm = ef == EF_JUNO ? (p[TP_SLOT[q][SL_K1]] % 3 == 2 ? 0.15f : 0.9f) : 0.1f + 0.9f * k1;
            pen_t pl = {0}, pr = {0};
            cv_rect(x0, cy, w, 1, K_LINE);
            for (int32_t i = 0; i <= w; i++) {
                float ph = 2.0f * (float)i / (float)w, tri = 4.0f * fm_fabsf(ph - fm_floorf(ph + 0.5f)) - 1.0f;
                pen_to(&pr, (float)(x0 + i), (float)cy + tri * dm * (float)(hh / 2 - 8), K_FAINT);
                pen_to(&pl, (float)(x0 + i), (float)cy - tri * dm * (float)(hh / 2 - 8), K_NOW);
            }
        } else if (ef == EF_DELAY) {                     /* the note, then its repeats at its time, each lower by repeats */
            const int dv = fx_delay_div(p[TP_SLOT[q][SL_K1]]);
            float fb = fx_delay_fb(p[TP_SLOT[q][SL_K2]]), lv = 1.0f;
            int32_t gap = (int32_t)(160.0f / (float)FX_DL_NOTE[dv] * (FX_DL_MARK[dv] == 'T' ? 0.667f : FX_DL_MARK[dv] ? 1.5f : 1.0f)) + 3;
            cv_rect(x0, y0 + hh - 4, w, 1, K_LINE);
            for (int32_t x = 0; x <= w && lv > 0.02f; x += gap) {
                int32_t bh = (int32_t)(lv * (float)(hh - 12));
                cv_rect(x0 + x, y0 + hh - 4 - bh, 3, bh, x ? K_NOW : K_DIM);
                lv = (x ? lv : mix) * (x ? fm_minf(fb, 0.97f) : 1.0f);
            }
        } else if (ef == EF_RUMBLE) {                    /* the hit, then the low tail rising as the duck lets go and fading
                                                          * by its decay (2 s across), its waves slower lower */
            float rt = 0.4f * fm_exp2f(k0 * 4.3f), cyc = 3.0f + 9.0f * k1;
            pen_t pt = {0}, pb = {0};
            cv_rect(x0, cy, w, 1, K_LINE);
            cv_rect(x0, y0 + 4, 3, hh - 8, K_DIM);
            for (int32_t i = 4; i <= w; i++) {
                float tt = 2.0f * (float)(i - 4) / (float)(w - 4), du = fm_minf(tt * 8.0f, 1.0f);
                float a = mix * du * du * fm_exp2f(-9.966f * tt / rt) * (float)(hh / 2 - 6), wv = fm_sin_turns(tt * cyc);
                pen_to(&pt, (float)(x0 + i), (float)cy - a * wv, K_NOW);
                pen_to(&pb, (float)(x0 + i), (float)cy + a * wv * 0.6f, K_FAINT);
            }
        } else if (ef == EF_LOFI) {                      /* a sine held in steps, the rate's */
            const int32_t st = 4 + (int32_t)((1.0f - k0) * 12.0f);
            for (int32_t x = 0; x < w; x += st)
                cv_rect(x0 + x, cy - (int32_t)(fm_sin_turns((float)x / (float)w) * (float)(hh / 2 - 8)), st, 3, K_NOW);
        } else if (ef == EF_REVERB) {                    /* rings spreading out, fainter as they go, wider by its size */
            for (int k = 0; k < 6; k++) {
                float rr = 8.0f + (float)k * (4.0f + 4.0f * k0);
                pen_t pn = {0};
                for (int i = 0; i <= 48; i++) {
                    float u = (float)i / 48.0f;
                    pen_to(&pn, (float)(x0 + w / 2) + rr * fm_sin_turns(u + 0.25f), (float)cy + rr * 0.5f * fm_sin_turns(u),
                           k & 1 ? K_DIM : K_NOW);
                }
            }
        } else if (ef == EF_RAT) {                       /* the clip's curve at its gain, the dry line faint */
            float g = 1.0f + 60.0f * k0, top;
            pen_t pd = {0}, pn = {0};
            {
                float a2 = g * g, sq = fm_rsqrtf(1.0f + a2 * a2);
                top = g * sq * fm_rsqrtf(sq);
            }
            cv_rect(x0, cy, w, 1, K_LINE);
            cv_rect(x0 + w / 2, y0, 1, hh, K_LINE);
            for (int32_t i = 0; i <= w; i++) {
                float x = (float)i * 2.0f / (float)w - 1.0f, u = g * x, a2 = u * u, sq = fm_rsqrtf(1.0f + a2 * a2);
                pen_to(&pd, (float)(x0 + i), (float)cy - x * (float)(hh / 2 - 6), K_FAINT);
                pen_to(&pn, (float)(x0 + i), (float)cy - u * sq * fm_rsqrtf(sq) / top * (float)(hh / 2 - 6), K_NOW);
            }
        }
    }
}
static void draw_sends(void)                         /* the instrument's two sends (a kit's: the key's), named with
                                                      * the effects on them */
{
    int trk = inst_trk(), key = ui.dsound % DL_NSOUND, drum = is_drum(trk);
    const uint8_t *p = par_now(trk), *sv = drum ? p + TP_DRUM(key, DP_SEND1) : p + TP_SEND1;
    uint32_t h = hash_u(hash_u(2166136261u, 0x5Eu), (uint32_t)trk | (uint32_t)sv[0] << 4 | (uint32_t)sv[1] << 12 |
                                          (uint32_t)p[TP_LEVEL] << 28);
    char t[32];
    h = hash_u(h, (uint32_t)fx_ef(AUX_FX1) | (uint32_t)fx_ef(AUX_FX2) << 5 | (uint32_t)fx_mode(AUX_FX1) << 10 |
                      (uint32_t)fx_mode(AUX_FX2) << 14 | (uint32_t)(drum ? key + 1 : 0) << 18);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        s_cat(s_cat(t, drum ? DL_SOUND_NAME[key] : TRACK_NAME[trk]), " sends to");
        cv_text(12, 4, &FONT_B, t, K_TEXT);
        for (int i = 0; i < 2; i++) {
            int32_t y = 40 + i * 32, v = sv[i] * 132 / 127;
            if (LARGE) {                                 /* large type: the name and the effect on a line, the send under */
                y = 28 + i * 27;
                v = sv[i] * 216 / 127;
                cv_text(12, y - 2, &FONT_S, i == 0 ? "FX I" : "FX II", K_TEXT);
                text_r(228, y, &FONT_XS, fx_label(AUX_FX1 + i), K_DIM);
                cv_round(12, y + 19, 216, 6, 3, K_LINE);
                if (v > 0)
                    cv_round(12, y + 19, v < 6 ? 6 : v, 6, 3, K_NOW);
                continue;
            }
            cv_text(12, y - 2, &FONT_S, i == 0 ? "FX I" : "FX II", K_TEXT);
            cv_text(12, y + 11, &FONT_XS, fx_label(AUX_FX1 + i), K_DIM);
            cv_round(92, y + 3, 132, 8, 4, K_LINE);
            if (v > 0)
                cv_round(92, y + 3, v < 8 ? 8 : v, 8, 4, K_NOW);
            }
            if (!LARGE && MAIN_H - 17 >= 96)                 /* (the effects are shared: a tester looked for them here,
                                                              * 2026-12-04; where there is room under FX II) */
                cv_text(12, MAIN_H - 17, &FONT_XS, "Set up FX I and FX II on GLO", K_DIM);
    }
}
/* an LFO shape at phase ph (0..1), -1..1: 0 sine, 1 saw (falling), 2 exponential, 3 square, 4 blip, 5 ramp (rising) */
static float lfo_shape_v(int shape, float ph)
{
    switch (shape) {
    case 1: return 1.0f - 2.0f * ph;
    case 2: return 2.0f * fm_exp2f(-8.0f * ph) - 1.0f;
    case 3: return ph < 0.5f ? 1.0f : -1.0f;
    case 4: return ph < 0.08f ? 1.0f : -1.0f;
    case 5: return 2.0f * ph - 1.0f;
    default: return fm_sin_turns(ph);
    }
}
static void draw_lfo(void)
{
    int trk = sel_trk();
    const uint8_t *p = par_now(trk);
    int lt = p[TP_LTYPE] % NLT, sh = p[TP_LX2];
    uint32_t h = hash_u(hash_u(2166136261u, 0x1Fu), (uint32_t)trk | (uint32_t)lt << 4 | (uint32_t)p[TP_LAMT] << 8 |
                                          (uint32_t)sh << 16 | (lt ? an.deco / 32u : 0u) << 24);
    int32_t x0 = 16, y0 = 12, w = 208, hh = 84, cy = y0 + hh / 2, amp = 6 + p[TP_LAMT] * (hh / 2 - 8) / 127;
    uint32_t r = 12345u;
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        cv_rect(x0, cy, w, 1, K_LINE);
        if (lt == LT_OFF)
            text_c(120, 40, &FONT_S, "LFO off", K_DIM);
        {
            pen_t pn = {0};
            float scroll = (float)(an.deco / 32u) * 2.0f;     /* the curve slides left as the sound runs */
            (void)r;
            for (int32_t x = 0; lt && x <= w; x++) {
                float u = (float)x + scroll, v;              /* v: -1..1 */
                if (lt == LT_WAVE && sh == 4) {              /* random: a held value a cycle (128 px), stepped */
                    uint32_t k = (uint32_t)(u / 128.0f), h0 = (k * 2654435761u) >> 8;
                    v = (float)(h0 & 1023u) / 511.5f - 1.0f;
                } else if (lt == LT_WAVE || lt == LT_WOBBLE) /* their shapes (synth.c lfo_wave_value, lfo_wave_trem) */
                    v = lfo_shape_v(lt == LT_WAVE ? (sh & 3) == 1 ? 0 : (sh & 3) == 0 ? 3 : (sh & 3) == 2 ? 5 : 1 : sh,
                                    u / 128.0f - fm_floorf(u / 128.0f));
                else if (lt == LT_DRIFT) {                   /* a held random value every 24 px, slewed between */
                    uint32_t k = (uint32_t)(u / 24.0f), h0 = (k * 2654435761u) >> 8, h1 = ((k + 1u) * 2654435761u) >> 8;
                    float t = (u - (float)k * 24.0f) / 24.0f, s0 = (float)(h0 & 1023u) / 511.5f - 1.0f,
                          s1 = (float)(h1 & 1023u) / 511.5f - 1.0f;
                    t = t * t * (3.0f - 2.0f * t);
                    v = s0 + (s1 - s0) * t;
                } else {                                     /* pump: down at once, back up exponentially */
                    float t = (u - fm_floorf(u / 48.0f) * 48.0f) / 48.0f;
                    v = 1.0f - 2.0f * ease_exp(t);
                }
                pen_to(&pn, (float)(x0 + x), (float)cy - v * (float)amp, K_NOW);
            }
        }
        if (lt == LT_WAVE || lt == LT_DRIFT) {
            char t[40], num[16], unit[6], *e = s_cat(t, "to ");
            tp_text_par(TP_LDEST, p[TP_LDEST], p, num, unit);
            e = s_cat(s_cat(e, num), " ");
            tp_text_par(TP_LX, p[TP_LX], p, num, unit);
            s_cat(e, num);
            cv_text(x0, y0 + hh + 3, &FONT_XS, t, K_DIM);
        } else if (lt)
            cv_text(x0, y0 + hh + 3, &FONT_XS, tp_info_par(TP_LTYPE, p)->names[lt], K_DIM);
        if (!LARGE && is_flora(trk))
            text_r(x0 + w, y0 + hh + 3, &FONT_XS, flora_type_tag(p), K_FAINT);
    }
}
#define BLACK_KEY(n) ((0x54Au >> ((n) % 12)) & 1)          /* C# D# F# G# A#: a black key's semitones */
/* the 27 keys under the hands, MIDI notes base up (the white first, the black on top), a bit a key: `lit` bright, `inked`
 * in the track's ink; a black key not bright is framed (one inked too: `frame_ink`); `dots` a mark under a key: a bar in
 * K_NOW at the foot of the white keys (`bar`), else a dot in the ink */
static void kb_keys(int base, int32_t y0, int32_t wh, int32_t bh, uint32_t lit, uint32_t inked, uint32_t dots, int bar,
                    int frame_ink, uint16_t ink)
{
    int32_t wx[27];
    int wi = 0;
    for (int k = 0; k < 27; k++)
        wx[k] = BLACK_KEY(base + k) ? 6 + wi * 13 + 2 - 4 : 6 + (wi++) * 13 + 2;
    for (int pass = 0; pass < 2; pass++)
        for (int k = 0; k < 27; k++) {
            const int blk = BLACK_KEY(base + k), bright = lit >> k & 1u, on = inked >> k & 1u;
            uint16_t c;
            if (blk != pass)
                continue;
            c = bright ? K_TEXT : on ? ink : blk ? K_BG : K_PANEL2;
            if (blk) {
                cv_round(wx[k], y0, 9, bh, 2, c);
                if (!bright && (frame_ink || !on))
                    cv_frame(wx[k], y0, 9, bh, 2, K_LINE, c);
            } else
                cv_round(wx[k], y0, 12, wh, 2, c);
            if (dots >> k & 1u) {
                if (bar)
                    cv_rect(wx[k] + (blk ? 2 : 3), y0 + wh + 3, 5, 3, K_NOW);
                else
                    cv_round(wx[k] + (blk ? 2 : 3), (blk ? y0 + bh : y0 + wh) + 3, 5, 4, 2, ink);
            }
        }
}
static uint32_t kb_chord_down(int base)              /* the keys held in chord mode (the step's chord, the pool's) */
{
    uint32_t m = 0;
    for (int k = 0; k < 27; k++)
        for (int i = 0; i < NKEYS; i++)
            m |= (uint32_t)(ui.kmode[i] == KM_STEPCHORD && ui.knote[i] == base + k) << k;
    return m;
}
static void draw_players(void)
{
    int trk = sel_trk(), pl = pl_type(trk);
    const player_t *pr = &seq.player[trk < NTRK ? trk : 0];
    uint32_t h = hash_u(hash_u(2166136261u, 0x9Cu), (uint32_t)trk | (uint32_t)pl << 4 | (uint32_t)pr->nheld << 8 |
                                          (uint32_t)pr->nchord << 12 | (uint32_t)pr->arp_note << 16 | (uint32_t)pr->chord[0] << 24);
    char t[64], *e;
    for (int i = 0; i < 16; i++)
        h = hash_u(h, pr->held[i] | (uint32_t)(i < pr->nsounding ? pr->sounding[i] : 0) << 8);
    for (int i = 0; i < SN * 2; i++)
        h = hash_u(h, pr->chord[i]);
    for (int i = 0; i < 4; i++)
        h = hash_u(h, pr->phys[i]);
    h = hash_u(h, (uint32_t)ui.oct + 8u);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        if (is_drum(trk)) {
            cv_text(12, 4, &FONT_B, "no player", K_DIM);
            cv_text(12, 24, F_CAP, "kit keys play sounds, so no arp or strum", K_DIM);
            cv_text(12, LY(48, 40), LY(&FONT_S, F_CAP), "press SELECT to reach WEAVE", K_DIM);
            continue;
        }
        int32_t ty = title_sub(tp_info_par(TP_PLAYER, proj.trk[trk].par)->names[pl],
                               pl == PL_OFF ? "keys play normally" : pl == PL_ARP ? arp_chords(trk) ? "each key adds its chord's notes" : "held notes play one after another"
                               : pl == PL_STRUM ? "press one key to strum, several to set the chord"
                               : pl == PL_RAND ? "plays notes from the pool at random" : "each note holds until the next", K_DIM);
        e = s_cat(t, pl == PL_STRUM ? "chord: " : "held: ");
        if (pl == PL_STRUM) {
            e = chord_name(pr->chord, pr->nchord < SN * 2 ? pr->nchord : SN * 2, e);
            for (int i = 0; i < pr->nchord && i < SN * 2; i++) {
                if (i)
                    e = s_cat(e, " ");
                e = note_name(pr->chord[i], e);
            }
        } else {
            for (int i = 0; i < pr->nheld && i < 8; i++) {
                if (i)
                    e = s_cat(e, " ");
                e = note_name(pr->held[i], e);
            }
            if (!pr->nheld)
                e = s_cat(e, "-");
        }
        text_fit(12, LY(48, ty), LY(&FONT_S, &FONT_XS), t, 216, K_TEXT);
        {   /* the keys as they are under the hands (F3 .. G5 at this octave): down (held, or latched by hold) in the track's
             * ink, the notes the player sounds now bright, the strum's chord marked under its keys (large type: shorter) */
            int base = KEY_BASE + ui.oct * 12;
            int32_t y0 = LY(64, ty + 21);
            uint32_t down = 0, snd = 0, ch = 0;
            uint16_t ink = trk_ink(trk);
            for (int k = 0; k < 27; k++) {
                int n = base + k, d = 0, sn = 0, c = 0;
                for (int i = 0; i < pr->nheld && i < 16; i++)
                    d |= pr->held[i] == n;
                d |= n < 128 && (pr->phys[n >> 5] >> (n & 31) & 1u);
                for (int i = 0; i < pr->nsounding && i < 16; i++)
                    sn |= pr->sounding[i] == n;
                sn |= pr->arp_note == n;
                for (int i = 0; i < pr->nchord && i < SN * 2; i++)
                    c |= pr->chord[i] == n;
                down |= (uint32_t)d << k, snd |= (uint32_t)sn << k, ch |= (uint32_t)c << k;
            }
            kb_keys(base, y0, LY(44, MAIN_H - ty - 29), LY(27, (MAIN_H - ty - 29) * 3 / 5), snd, down,
                    pl == PL_STRUM ? ch : 0, 0, 0, ink);
            for (int i = 0; i < pr->nheld && i < 16; i++)    /* a held note off these keys (another octave): an arrow */
                if (pr->held[i] < base || pr->held[i] >= base + 27)
                    cv_text(pr->held[i] < base ? 0 : 232, y0 + 16, &FONT_XS, pr->held[i] < base ? "<" : ">", ink);
        }
    }
}
/* the pitch classes a random track may use at present (the pool picker's dots): its follow mode's notes */
static int rand_in_scale(int t, int pc)
{
    int mode = proj.trk[t].par[TP_BRAIN] % NBM;
    if (!((seq.brain_route >> t) & 1u) || mode == BM_NO)
        return 0;
    if (mode >= BM_HARMONY && seq.brain_chord) {
        for (int i = 0; i < SN; i++) {
            int n = (int)(seq.brain_chord >> (8 * i)) & 0xFF;
            if (n && n % 12 == pc)
                return 1;
        }
        return 0;
    }
    return (BRAIN_SCALE[seq.brain_scale % NBS] >> (((pc - seq.brain_key) % 12 + 12) % 12)) & 1u;
}
/* the random pool picker (chord mode on a PL_RAND track): the keys toggle pitch classes of the current
 * pattern's pool; a dot under a key marks the notes the track's follow mode allows */
static void draw_step_pool(void)
{
    int trk = sel_trk(), pat = ui.chord_pat % NPATT;
    uint16_t pool = lane_pool_get(pats.lane, trk, pat);
    uint32_t h = hash_u(hash_u(hash_u(2166136261u, 0xC4u),
                               (uint32_t)trk | (uint32_t)pat << 4 | (uint32_t)ui.oct << 12), pool);
    char t[48], *e;
    for (int i = 0; i < NKEYS; i++)
        h = hash_u(h, ui.kmode[i] == KM_STEPCHORD ? (uint32_t)ui.knote[i] + 1u : 0u);
    h = hash_u(hash_u(h, seq.brain_chord), (uint32_t)seq.brain_key | (uint32_t)seq.brain_scale << 8 |
                                                  (uint32_t)seq.brain_route << 16);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        num_s((uint32_t)pat + 1u, s_cat(t, "POOL P"));
        cv_text(12, 4, &FONT_B, t, K_REC);
        cv_text(12 + text_w(&FONT_B, t) + 8, 4, &FONT_XS, "SEQ to exit", K_DIM);
        e = s_cat(t, "notes: ");
        if (!pool)
            e = s_cat(e, "all");
        else {
            int any = 0;
            for (int i = 0; i < 12; i++)
                if (pool >> i & 1u) {
                    if (any)
                        e = s_cat(e, " ");
                    e = note_name(60 + i, e);
                    any = 1;
                }
        }
        text_fit(12, 24, &FONT_S, t, 216, K_TEXT);
        {
            int base = KEY_BASE + ui.oct * 12;
            uint32_t on = 0, sc = 0;
            for (int k = 0; k < 27; k++) {
                on |= (uint32_t)(pool >> ((base + k) % 12) & 1u) << k;
                sc |= (uint32_t)rand_in_scale(trk, (base + k) % 12) << k;
            }
            kb_keys(base, 48, 44, 27, kb_chord_down(base), on, sc, 1, 1, trk_ink(trk));   /* (a bar under a key the follow mode's
                                                      * notes include) */
        }
    }
}
/* chord mode (a step held, SEQ tapped), on Steps: the keys are a keyboard (Players') writing the held step's chord
 * instead of playing it. Shown in red (K_REC), as every lock is: the step's own notes lit in the track's ink, a key
 * still down bright, so the chord being built is always legible, not "in limbo" */
static void draw_step_chord(void)
{
    int trk = sel_trk(), first = 0;
    const step_t *st;
    uint32_t h;
    int s;
    for (int i = 0; i < 16; i++)
        if (ui.chord_held >> i & 1u) {
            first = i;
            break;
        }
    s = ui.chord_bar * 16 + first;
    st = chord_step(trk, first);
    h = hash_u(hash_u(2166136261u, 0xC2u), (uint32_t)trk | (uint32_t)s << 5 | (uint32_t)ui.oct << 13);
    char t[48], *e;
    uint8_t nt[SN];
    for (int i = 0; i < SN; i++)
        h = hash_u(h, st->note[i]);
    for (int i = 0; i < NKEYS; i++)
        h = hash_u(h, ui.kmode[i] == KM_STEPCHORD ? (uint32_t)ui.knote[i] + 1u : 0u);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        int any = 0;
        num_s((uint32_t)s + 1u, s_cat(t, "STEP "));
        cv_text(12, 4, &FONT_B, t, K_REC);
        cv_text(12 + text_w(&FONT_B, t) + 8, 4, &FONT_XS, "SEQ to exit", K_DIM);
        for (int i = 0; i < SN; i++)
            if (st->note[i])
                nt[any++] = st->note[i];
        e = chord_name(nt, any, s_cat(t, "chord: "));
        any = 0;
        for (int i = 0; i < SN; i++)
            if (st->note[i]) {
                if (any)
                    e = s_cat(e, " ");
                e = note_name(st->note[i], e);
                any = 1;
            }
        if (!any)
            e = s_cat(e, "-");
        text_fit(12, 24, &FONT_S, t, 216, K_TEXT);
        {
            int base = KEY_BASE + ui.oct * 12;
            uint32_t on = 0;
            for (int k = 0; k < 27; k++)
                for (int i = 0; i < SN; i++)
                    on |= (uint32_t)(st->note[i] == base + k) << k;
            kb_keys(base, 48, 44, 27, kb_chord_down(base), on, 0, 0, 0, trk_ink(trk));
        }
    }
}
/* the Mix page: a strip a track, its meter (after the fader, eng_peak) and its fader on one scale in dB, +6 at the
 * top, -48 at the foot, a line at 0 dB. The meter falls 24 dB a second; its peak holds a second, then falls too.
 * The conductor and the throws make no sound: their name alone */
#define MIX_TOP 6
#define MIX_H 80
#define MIX_DB_HI 6.0f
#define MIX_DB_LO (-48.0f)
static int32_t mix_y(float db)                   /* a level in dB: its height in the well, 0 .. MIX_H */
{
    db = db > MIX_DB_HI ? MIX_DB_HI : db < MIX_DB_LO ? MIX_DB_LO : db;
    return (int32_t)((db - MIX_DB_LO) * (float)MIX_H / (MIX_DB_HI - MIX_DB_LO) + 0.5f);
}
static float lin_db(float g) { return g > 1e-6f ? fm_log2f(g) * 6.0206f : -120.0f; }
static int lev_now(int t)                             /* a track's level now (a lock's, a motion's; an FX track's return) */
{
    const int p = is_fx(t) ? TP_CMIX : TP_LEVEL, lv = engine_live(t, p);
    return lv >= 0 ? lv : proj.trk[t].par[p];
}
static void draw_mix(void)
{
    static const char SHORT_NM[] = "1\0" "2\0" "3\0" "4\0" "5\0" "6\0" "7\0" "8\0CO\0TH\0F1\0F2\0WV";
    static const int8_t COL[NALLTRK] = {0, 1, 2, 3, 4, 5, 6, 7, -1, -1, 8, 9, -1};   /* the strips' places (the conductor and the
                                                                              * throws make no sound: none) */
    int32_t lv16[NALLTRK], pk16[NALLTRK];        /* each strip's meter and its peak mark, 1/16 px above the foot */
    int sel = sel_trk();
    const int32_t ring = sel < NALLTRK && COL[sel] >= 0 ? cur16(0, 0x3C, 2 + COL[sel] * 18 + (COL[sel] >= 8 ? 14 : 0)) : -1;   /* (the selected strip's ring: its left) */
    uint32_t h = hash_u(hash_u(hash_u(2166136261u, 0x3Cu), (uint32_t)sel | (uint32_t)seq.mute << 4), ui.solo | (uint32_t)ui.solo_lat << 16);
    for (int t = 0; t < NTRK; t++)               /* (the mixer's mutes) */
        h = hash_u(h, proj.mixm[t]);
    h = hash_u(h, (uint32_t)ring);
    for (int t = 0; t < NALLTRK; t++) {          /* the engine's loudest since the last look, then the fall */
        uint16_t in;
        if (COL[t] < 0)
            continue;
        in = met_peak(t);                        /* (meters_take's) */
        if (t < NTRK && ui_ghost[t] && lev_now(t)) {   /* a muted track's steps: a meter in grey all the same (at its
                                                        * fader, less for a softer step), an empty track's none */
            const uint16_t g = met_db(lin_db(tp_level_gain(lev_now(t)) * (float)ui_ghost[t] * (1.0f / 127.0f)) - 6.0f);
            in = in > g ? in : g;
        }
        met_run(t, in, MET_RATE);
        lv16[t] = met_px16(met.lv[t], (int)MIX_DB_LO, (int)MIX_DB_HI, MIX_H);
        pk16[t] = met_px16(met.pk[t], (int)MIX_DB_LO, (int)MIX_DB_HI, MIX_H);
        h = hash_u(h, (uint32_t)lv16[t] | (uint32_t)pk16[t] << 16);
        h = hash_u(h, (uint32_t)lev_now(t));
    }
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        int32_t y0 = MIX_TOP + MIX_H;                /* the wells' foot */
        static const int8_t MARK[3] = {0, -12, -24};
        static const char *const MARK_NM[3] = {"0", "-12", "-24"};
        for (int i = 0; i < 3; i++)                  /* the scale, at the right */
            text_r(236, y0 - mix_y((float)MARK[i]) - 4, &FONT_XS, MARK_NM[i], K_FAINT);
        for (int t = 0; t < NALLTRK; t++) {
            if (COL[t] < 0)
                continue;
            int32_t x = 4 + COL[t] * 18 + (COL[t] >= 8 ? 14 : 0);
            int muted = t < NSEQT && (seq.mute >> t & 1u), sound = t < NTRK || is_fx(t);
            uint16_t ink = muted ? K_FAINT : trk_ink(t);      /* (muted: its steps, grey) */
            /* the mixer's (audio) state in the number's place, centred on the column: a crossed speaker muted (grey out
             * of a solo), "W" wet only (in its ink); else the number */
            const int out = t < NTRK && ui.solo && !(ui.solo >> t & 1u), in = t < NTRK && (ui.solo >> t & 1u);
            const int amute = out || (t < NTRK && proj.mixm[t] == MIX_MUTE && !in);
            if (amute) {
                const uint16_t c = out ? K_FAINT : t == sel ? K_TEXT : K_DIM;
                const int32_t gx = x + 7 - 5, gy = 98;      /* (10 wide: the cone 4, a gap, the cross 5; 7 tall, on the
                                                             * digits' middle: their caps 97 .. 105) */
                cv_rect(gx, gy + 2, 2, 3, c);
                cv_rect(gx + 2, gy + 1, 1, 5, c);
                cv_rect(gx + 3, gy, 1, 7, c);
                for (int i = 0; i < 5; i++) {
                    cv_rect(gx + 5 + i, gy + 1 + i, 1, 1, c);
                    cv_rect(gx + 9 - i, gy + 1 + i, 1, 1, c);
                }
            } else if (t < NTRK && proj.mixm[t] == MIX_WET)
                text_c(x + 7, 94, &FONT_XS, "W", trk_ink(t));
            else
                text_c(x + 7, 94, &FONT_XS, str_nth(SHORT_NM, t), t == sel ? K_TEXT : muted || !sound ? K_FAINT : K_DIM);
            if (muted)                               /* the scene's (note) mute: a dim row and a bar */
                cv_rect(x + 2, 104, 10, 2, K_FAINT);
            if (!sound)
                continue;
            const int32_t lv = lv16[t], pk = pk16[t];
            int v = lev_now(t);
            int32_t fy = v ? mix_y(lin_db(tp_level_gain(v))) : 0;
            cv_round(x, MIX_TOP, 14, MIX_H, 3, K_PANEL);
            for (int i = 0; i < 3; i++)              /* 0, -12, -24 dB */
                cv_rect(x + (i ? 4 : 0), y0 - mix_y((float)MARK[i]), i ? 6 : 14, 1, K_PANEL2);
            if (lv > 0) {                            /* the level: a round-capped bar, its head lit where the theme glows */
                cv_pillf((x + 4) * 16, y0 * 16 - lv, 6 * 16, lv, 48, ink);
                met_glow((x + 7) * 16, y0 * 16 - lv + 40, 72, ink);
            }
            if (pk > lv + 16)                        /* the peak: a tick that lingers */
                vec_stroke((x + 4) * 16 + 8, y0 * 16 - pk + 8, (x + 10) * 16 - 8, y0 * 16 - pk + 8, ink, 32, 0);
            cv_round(x - 1, y0 - fy - 2, 16, 4, 1, amute ? K_FAINT : t == sel ? K_SEL : K_DIM);   /* the fader (dim: muted) */
            cv_rect(x + 1, y0 - fy, 12, 1, K_BG);
        }
        if (ring >= 0)
            sel_ring(ring, (MIX_TOP - 2) * 16, 18 * 16, (MIX_H + 4) * 16, 4 * 16, K_SEL);
        if (ui.solo)
            text_r(236, 104, &FONT_XS, ui.solo_lat ? "SOLO" : "solo", ui.solo_lat ? K_SEL : K_TEXT);
    }
}
static void duck_bar(int32_t x, int32_t y, int32_t d16, int32_t room, uint16_t c)   /* a duck or a reduction, hung from y: 22 wide, d16 (1/16 px) down */
{
    const int32_t n = (d16 < room * 16 ? d16 : room * 16) >> 4;     /* (whole pixels: the picture is dear, and it is drawn when a pixel changes) */
    cv_round(x, y, 22, n, 3, c);
}
static void draw_master(void)
{
    int pg = ui.page == P_MASTER ? 0 : 2;
    uint8_t ms[NMS];
    const uint8_t *m = mod_shown(MODT_MST, proj.master, ms, NMS);   /* (MOD VIEW: as the MOD lanes play them) */
    uint32_t h = hash_u(hash_u(2166136261u, 0x3Au), (uint32_t)pg | ((uint32_t)pats.glitch.bus_flavor << 4) | ((uint32_t)pats.glitch.bus_ab << 8));
    int32_t x0 = 16, y0 = LARGE ? 20 : 17, w = 208, hh = LARGE ? 74 : 78, cy = y0 + hh / 2;
    int32_t pv, grv = 0, en[NTRK], enp[NTRK];        /* 1/16 px: the pump's duck now, or how deep CLIP clips (its ceiling: all);
                                                      * the compressor's gain reduction; the tracks' energy and its peak marks */
    int8_t sc[SC_N];
    unsigned pk = pg == 0 ? scope_grab(sc) : 0u;     /* the EQ page: the master's wave behind its curve */
    for (int i = 0; i < NMS; i++)
        h = hash_u(h, m[i]);
    if (pg == 2) {
        pv = met_depth16(met_run(8, met_depth(eng_pump_db, 24.0f), MET_DUCK), 24, (hh - 10));
        if (!an.still)
            grv = met_depth16(met_run(12, met_depth(eng_gr_db, 18.0f), MET_DUCK), 18, (hh - 10));
    } else
        pv = met_depth16(met_run(9, met_depth(eng_clip * 24.0f, 24.0f), MET_DUCK), 24, (hh - 10));
    h = hash_u(h, (uint32_t)(pv >> 4) | (uint32_t)(grv >> 4) << 16);   /* (a pixel's change redraws: the picture is dear) */
    if (pg == 0 && !an.still)
        for (int t = 0; t < NTRK; t++) {
            en[t] = met_px16(met_run(t, met_peak(t), MET_RATE), -36, 0, 9);
            enp[t] = met_px16(met.pk[t], -36, 0, 9);
            h = hash_u(h, (uint32_t)(en[t] >> 4) | (uint32_t)(enp[t] >> 4) << 16);
        }
    if (pk)
        h = scope_hash(h, sc);
    if (!begin_main(h))
        return;
    if (pg == 0)
        w = 150;                                     /* (CLIP, KNOB 4, its column on the right) */
    MAIN_BANDS {
        {
            char bt[28];
            int bf = pats.glitch.bus_flavor % NMBUS;
            int ba = pats.glitch.bus_ab != 0;
            s_cat(s_cat(bt, "bus: "), MBUS_NAME[bf]);
            cv_text(x0, 1, &FONT_XS, bt, (bf && ba) ? K_NOW : K_DIM);
            if (bf)
                text_r(224, 1, &FONT_XS, ba ? "B: active" : "A: bypass", ba ? K_TEXT : K_DIM);
        }
        cv_rect(x0, cy, w, 1, K_LINE);
        if (pg == 0 && !an.still) {
            /* the tracks' energy along the foot of the EQ frame: a faint bar a track, its peak a tick */
            for (int t = 0; t < NTRK; t++) {
                const uint16_t tint = col_mix(K_BG, theme->ink[t], 8);
                const int32_t bx = (x0 + 7 + t * 18) * 16, fy = (y0 + hh) * 16;
                if (en[t] > 0)
                    cv_pillf(bx, fy - en[t], 4 * 16, en[t], 32, tint);
                if (enp[t] > en[t] + 16)
                    vec_stroke(bx + 8, fy - enp[t] + 8, bx + 4 * 16 - 8, fy - enp[t] + 8, col_mix(K_BG, theme->ink[t], 11), 32, 0);
            }
        }
        if (pk) {
            pen_t sp = {0};
            for (uint32_t i = 0; i < SC_N; i++)
                pen_to(&sp, (float)x0 + (float)(i * (uint32_t)w) / (float)(SC_N - 1u),
                       (float)cy - (float)sc[i] * (float)(hh / 2 - 6) / 127.0f, col_mix(K_LINE, K_DIM, 6));
        }
        if (pg == 0) {
            pen_t pn = {0};
            const int32_t cx = 186, v = m[MS_CLIP] * (hh - 10) / 127;
            cv_round(cx, y0, 30, hh, 4, K_PANEL);        /* CLIP: its drive up from the bottom, as Master out's knobs; */
            cv_round(cx, y0 + hh - v, 30, v, 4, K_NOW);
            if (pv > 0)                                  /* how deep it clips now, hanging from the top, as the pump's
                                                         * duck */
                duck_bar(cx + 4, y0 + 2, pv, hh - 4, K_NOW_M);
            text_c(cx + 15, y0 + hh + 3, &FONT_XS, m[MS_CLIP] ? "drive" : "drive off", K_DIM);
            for (int32_t x = 0; x <= w; x++) {           /* the three bands, eased into each other */
                float u = (float)x / (float)w * 3.0f - 0.5f, g0, g1, t, b;
                int i = u < 0.0f ? 0 : u >= 2.0f ? 2 : (int)u;
                static const uint8_t BAND[3] = {MS_EQ_LO, MS_EQ_MID, MS_EQ_HI};
                t = u - (float)i;
                t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
                t = t * t * (3.0f - 2.0f * t);
                g0 = (float)m[BAND[i]];
                g1 = (float)m[BAND[i < 2 ? i + 1 : 2]];
                b = g0 + (g1 - g0) * t;
                pen_to(&pn, (float)(x0 + x), (float)cy - (b - 64.0f) * (float)(hh / 2 - 6) / 64.0f, K_NOW);
            }
            cv_text(x0, y0 + hh + 3, &FONT_XS, "64 keeps a band flat", K_DIM);
        } else {
            static const char *const NM[4] = {"drums", "melodic", "comp", "pump"};   /* (the knobs' names, MS_NAME) */
            for (int i = 0; i < 4; i++) {
                int32_t x = x0 + i * 52, v = m[MS_PERC + i] * (hh - 10) / 127;
                cv_round(x + 8, y0, 30, hh, 4, K_PANEL);
                cv_round(x + 8, y0 + hh - v, 30, v, 4, i == 2 ? K_NOW_M : K_NOW);
                if (i == 2 && grv > 0)                   /* compressor gain reduction hanging from top */
                    duck_bar(x + 12, y0 + 2, grv, hh - 4, K_REC);
                if (i == 3 && pv > 0)                    /* the pump: its duck now, hanging from the top */
                    duck_bar(x + 12, y0 + 2, pv, hh - 4, K_NOW_M);
                text_c(x + 23, y0 + hh + 3, &FONT_XS, NM[i], K_DIM);
            }
        }
    }
}
/* Master filter: each filter's response (fx.c master_filter_db), 20 Hz .. 20 kHz across, +12 .. -24 dB down; the
 * drums', the melodic group's and the mix's, one above the other, their knobs' values beside */
static void draw_mfilt(void)
{
    static const char *const NM[3] = {"drums", "melodic", "mix"};
    uint8_t ms[NMS];
    const uint8_t *m = mod_shown(MODT_MST, proj.master, ms, NMS);   /* (MOD VIEW: as the MOD lanes play them) */
    uint32_t h = hash_u(hash_u(2166136261u, 0x3Bu), (uint32_t)m[MS_DFILT] | (uint32_t)m[MS_MELF] << 8 |
                                                     (uint32_t)m[MS_MFILT] << 16 | (uint32_t)m[MS_FRES] << 24);
    const int32_t x0 = 16, w = 208, y0 = LARGE ? 2 : 10, gap = 4;
    const int32_t ph = (MAIN_H - y0 - 2 * gap - 6) / 3 < 30 ? (MAIN_H - y0 - 2 * gap - 6) / 3 : 30;
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        for (int j = 0; j < 3; j++) {
            const int v = m[j == 0 ? MS_DFILT : j == 1 ? MS_MELF : MS_MFILT], r = m[MS_FRES];
            const int32_t top = y0 + j * (ph + gap), zero = top + ph / 3;   /* (0 dB a third down: +12 above, -24 below) */
            const int on = master_filter_hz(v) != 0.0f;
            pen_t pn = {0};
            char t[16];
            cv_round(x0, top, w, ph, 4, K_PANEL);
            cv_rect(x0 + 4, zero, w - 8, 1, K_LINE);
            for (int32_t x = 0; x <= w - 8; x += 2) {
                float hz = 20.0f * fm_exp2f((float)x * (9.9657843f / (float)(w - 8))), db = master_filter_db(v, r, hz);
                db = db > 12.0f ? 12.0f : db < -24.0f ? -24.0f : db;
                pen_to(&pn, (float)(x0 + 4 + x), (float)zero - db * ((float)ph / 36.0f), on ? K_NOW : K_DIM);
            }
            mfilt_text(v, t);
            {   /* (the names over the curve, on the panel's ground) */
                const int32_t ty = top + ph - 2 - FONT_XS.h, tw = text_w(&FONT_XS, t);
                cv_rect(x0 + 6, ty, text_w(&FONT_XS, NM[j]) + 4, FONT_XS.h, K_PANEL);
                cv_rect(x0 + w - 10 - tw, ty, tw + 4, FONT_XS.h, K_PANEL);
                cv_text(x0 + 8, ty, &FONT_XS, NM[j], K_DIM);
                text_r(x0 + w - 8, ty, &FONT_XS, t, on ? K_TEXT : K_DIM);
            }
        }
    }
}
static const felucca_font_t *setup_f;                /* setup_row's face (0: FONT_S) */
static void setup_row(int32_t y, const char *name, const char *val)
{
    const felucca_font_t *f = setup_f ? setup_f : &FONT_S;
    cv_text(12, y, f, name, K_DIM);
    text_r(228, y, f, val, K_TEXT);
}
/* the shared LFO: its shape across a cycle, a dot where it is now; the tracks it moves, lit */
static void draw_glfo(void)
{
    const uint8_t *g = proj.trk[AUX_BRAIN].par;
    int sh = g[TP_LTYPE] % (NGS + 1), now = (int)(engine_glfo_now() * (float)LY(24, 18)), route = (int)glfo_route();
    uint32_t h = hash_u(hash_u(2166136261u, 0x6F0u), (uint32_t)sh | (uint32_t)route << 4 | (uint32_t)g[TP_LDEST] << 12 |
                                           (uint32_t)(now + 32) << 16 | (uint32_t)g[TP_LAMT] << 24);
    h = hash_u(h, g[TP_P1]);
    const int32_t x0 = 16, w = 208, up = LY(0, 27), cy = 40 - up * 2 / 3;   /* (large type: the rows up) */
    char t[24];
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        pen_t pn = {0};
        if (!sh) {
            text_c(120, 24 - up / 2, &FONT_B, "the shared LFO is off", K_TEXT);
            text_c(120, 50 - up / 2, LY(&FONT_S, F_CAP), "turn KNOB 1 to choose a shape", K_DIM);
        } else {
            cv_rect(x0, cy, w, 1, K_LINE);
            for (int i = 0; i <= 52; i++) {           /* (the random shape: a few steps, as it holds a value a cycle) */
                float ph = (float)i / 52.0f, v;
                switch (sh - 1) {
                case GS_TRI: v = ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph; break;
                case GS_UP: v = 2.0f * ph - 1.0f; break;
                case GS_DOWN: v = 1.0f - 2.0f * ph; break;
                case GS_SQUARE: v = ph < 0.5f ? 1.0f : -1.0f; break;
                case GS_RANDOM: v = (float)((i / 13 * 5 + 3) % 7 - 3) / 3.0f; break;
                default: v = fm_sin_turns(ph); break;
                }
                pen_to(&pn, (float)x0 + ph * (float)w, (float)cy - v * (float)(24 - up / 4), K_NOW);
            }
            pen_dot((float)(x0 + w + 4) + 2.5f, (float)(cy - now) - 0.5f, 3.0f, K_TEXT, 1);   /* (where it is now, at the right) */
            s_cat(s_cat(t, "moves "), GLFO_DEST[g[TP_LDEST] % NGD]);
            cv_text(16, 72 - up, F_CAP, t, K_DIM);
            {                                         /* (on a kit: the sound it moves) */
                int ks = g[TP_P1];
                char kt[24];
                s_cat(s_cat(kt, "kits: "), ks >= 1 && ks <= NDRUM ? DL_SOUND_NAME[ks - 1] : "all sounds");
                text_r(224, 72 - up, F_CAP, kt, K_DIM);
            }
        }
        for (int i = 0; i < NTRK; i++) {             /* the tracks it moves: black keys 1-8 */
            int32_t x = 16 + i * 26, on = route >> i & 1;
            cv_round(x, 90 - up, 22, 16, 4, on ? trk_ink(i) : K_PANEL);
            text_c(x + 11, 92 - up, F_CAP, TRACK_NAME[i], on ? K_BG : K_DIM);
        }
    }
}
static void draw_setup(void)
{
    char ta[24], td[24];
    uint32_t h = hash_u(2166136261u + proj.clock, 0x5E700u | (uint32_t)proj_slot | (uint32_t)proj.usb_full << 4 | (uint32_t)seq.ext << 8 |
                                          (uint32_t)proj.rsv[0] << 12 | (uint32_t)proj.send_notes << 17 |
                                          (uint32_t)proj.rsv[1] << 20 | (uint32_t)(proj.rsv[2] & AUTOSAVE_OFF) << 26);
    bt_audio_text(ta);
    bt_dev_text(td, "on", "off");
    h = hash_s(hash_s(h, ta), td);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        if (LARGE) {                                     /* large type: the rows the knobs under them do not show (clock,
                                                          * notes, theme: their values right there), at 15 px */
            setup_f = &LFONT_S;
            setup_row(1, "tempo from", seq.ext ? "MIDI clock in" : "SoundPlant");
            setup_row(17, "USB audio", USBA_NAME[proj.usb_full < 3u ? proj.usb_full : 0u]);
            setup_row(33, "autosave", proj.rsv[2] & AUTOSAVE_OFF ? "off, press SAVE" : "on");
            setup_row(49, "BT audio", ta);
            setup_row(65, "BT MIDI", td);
            setup_f = 0;
            continue;
        }
        setup_row(2, "tempo from", seq.ext ? "MIDI clock in" : "SoundPlant");
        setup_row(16, "clock", CLOCK_ROW[proj.clock % SEQ_NCLK]);
        setup_row(30, "notes out", proj.send_notes ? "yes" : "no");
        setup_row(44, "USB audio", USBA_NAME[proj.usb_full < 3u ? proj.usb_full : 0u]);
        setup_row(58, "autosave", proj.rsv[2] & AUTOSAVE_OFF ? "off, press SAVE" : "on");
        setup_row(72, "BT audio", ta);
        setup_row(86, "BT MIDI", td);
        setup_row(100, "version", APP_VERSION);   /* (the THEME knob under the page says the theme) */
    }
}
static uint32_t status_peak;                          /* the highest peak shown since the screen reader said it (ui.c) */
static void draw_status(void)
{
    char t[24], *e;
    uint32_t cpu = plat_cpu_pct(), peak = plat_cpu_peak_pct(), xr = plat_xruns();
    if (peak > status_peak)
        status_peak = peak;
    uint32_t h = hash_u(2166136261u, 0x57A00u | cpu | peak << 8 | (uint32_t)eng_voices << 16 | (uint32_t)eng_voices_max << 24);
    h = hash_u(h, xr ^ eng_guard_count << 8 ^ (uint32_t)engine_core2_state() << 28 ^
                      (uint32_t)(d909_res_ok() && wt_res_ok()) << 31);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        if (LARGE)                                       /* (large type: the debug build's seven rows at 12 px) */
            setup_f = &LFONT_XS;
        e = num_s(cpu, t);
        e = s_cat(e, "%, peak ");
        e = num_s(peak, e);
        s_cat(e, "%");
        setup_row(LY(2, 1), "audio load", t);
        e = num_s((uint32_t)eng_voices, t);
        e = s_cat(e, " of ");
        e = num_s((uint32_t)eng_voices_max, e);
        setup_row(LY(18, 14), "voices", t);
        setup_row(LY(34, 27), "second core", CORE2_NAME[engine_core2_state() & 3]);
        if (LARGE) {                                     /* (large type: the guard and the dropouts one row) */
            s_cat(num_s(xr, s_cat(num_s(eng_guard_count, t), " / ")), "");
            setup_row(40, "guard trips / dropouts", t);
        } else {
            num_s(eng_guard_count, t);
            setup_row(50, "guard trips", t);
            num_s(xr, t);
            setup_row(66, "dropouts", t);
        }
        setup_row(LY(82, 53), "version", APP_VERSION);
        setup_row(LY(98, 66), "resources", d909_res_ok() && wt_res_ok() ? "installed" : "reinstall SoundPlant");
        setup_f = 0;   /* (the resource region: the
                                                                                         * installer writes them) */
    }
}

/* step record on a play page: the cursor's bar as a strip of 16 cells along the main band's foot, so the
 * keys' writes are not blind */
#define RS_H 16
static void draw_rec_strip(void)
{
    int trk = sel_trk(), b = ui.cursor / 16;
    const tpat_t *tp;
    uint32_t h;
    if (!ui.rec_armed || playing() || !is_seqt(trk) || ui.card || lst.open || ui.page < P_ENGINE || ui.page > P_PLAYERS3)
        return;
    tp = tpat(trk);
    h = hash_u(hash_u(2166136261u, 0x55u), (uint32_t)ui.cursor | (uint32_t)trk << 8);
    for (int i = 0; i < 16; i++)
        h = hash_u(h, !step_empty(pat_st(&pats, tp, b * 16 + i)));
    if (h == ui.sig[5])
        return;
    ui.sig[5] = h;
    cv_begin(240, RS_H, K_BG);
    for (int i = 0; i < 16; i++) {
        int st = b * 16 + i;
        int32_t x = 8 + i * 14;
        uint16_t c = st >= tp_len(tp) ? K_BG : !step_empty(pat_st(&pats, tp, st)) ? K_TINT : K_PANEL;   /* (as Steps draws them) */
        cv_round(x, 3, 12, 11, 2, c);
        if (st == ui.cursor)
            cv_frame(x - 1, 2, 14, 13, 3, K_REC, c);
    }
    cv_blit(0, MAIN_Y + MAIN_H - RS_H);
}
/* Another track: its ink (the three colours k_now, k_tint, k_mid) crossfades in over INK_MS, every band drawn again with
 * each step of it. Another theme or type: the whole screen at once. */
#define INK_MS 150u
static struct { uint16_t from[3], to[3]; uint32_t t0; } ixf;
static void ink_follow(void)
{
    int trk = sel_trk();
    const bands_t *b = &BANDS[!soundplant_type(large_type()) ? 0     /* (gfx_soundplant.c) */
                              : steps_page(ui.page) && is_seqt(trk) && trk != AUX_WEAVE ? 2 : 1];
    uint16_t to[3], cur[3] = {k_now, k_tint, k_mid};
    uint32_t d, s = 16u;
    int again = 0;
    theme = THEME_OF_PROJ();
    to[0] = trk_ink(trk);
    to[1] = trk_tint(trk);
    to[2] = ink_mix(to[0], theme->mid);
    if (k_th != theme || band != b) {                /* (the gaps between the bands too) */
        lcd_fill(0, 0, 240, 240, K_BG);
        band = b;
        large_on = band != &BANDS[0];
        k_th = theme;
        memcpy(ixf.from, to, sizeof to);
        memcpy(ixf.to, to, sizeof to);
        again = 1;
    } else if (memcmp(ixf.to, to, sizeof to)) {
        memcpy(ixf.from, cur, sizeof cur);
        memcpy(ixf.to, to, sizeof to);
        ixf.t0 = an.now;
        if (an.still)
            memcpy(ixf.from, to, sizeof to);
    }
    d = an.now - ixf.t0;
    if (d < INK_MS) {
        float p = 1.0f - (float)d / (float)INK_MS;
        s = (uint32_t)((1.0f - p * p * p) * 16.0f + 0.5f);
    }
    to[0] = col_mix(ixf.from[0], ixf.to[0], s);
    to[1] = col_mix(ixf.from[1], ixf.to[1], s);
    to[2] = col_mix(ixf.from[2], ixf.to[2], s);
    if (!again && !memcmp(cur, to, sizeof to))
        return;
    k_now = to[0], k_tint = to[1], k_mid = to[2];
    for (uint32_t i = 0; i < sizeof ui.sig / sizeof ui.sig[0]; i++)
        ui.sig[i] = 0u;
}
/* ARP's Weave page: what is woven into the track and how, in words with their names, and its first bar three
 * ways: its own steps, the other pattern's, and what plays woven (each step in the ink of the pattern it came from) */
static void weave_row(int32_t y, const char *label, uint16_t lc, const tpat_t *p, const tpat_t *a,
                      const tpat_t *b, int ka, int kb, int rule, uint16_t ca, uint16_t cb, int bar)
{
    cv_text(8, y - LARGE, LY(&FONT_XS, F_CAP), label, lc);   /* (large type: the label small, as the cells) */
    for (int j = 0; j < 16; j++) {               /* the bar shown (OCT): steps bar * 16 .., a shorter pattern round again */
        int32_t x = 54 + j * 11;
        int i = bar * 16 + j;
        step_t w;
        const step_t *st = &w, *own = pat_st(&pats, a, i % (tp_len(a) ? tp_len(a) : 1));
        uint16_t c;
        if (p)
            st = pat_st(&pats, p, i % (tp_len(p) ? tp_len(p) : 1));
        else
            weave_step(&pats, a, ka, b, kb, rule, (uint32_t)i, &w);
        c = step_empty(st) ? K_PANEL : p ? (p == a ? ca : cb) : memcmp(&w, own, sizeof w) ? cb : ca;
        cv_round(x, y + 1, 9, 10, 2, c);
        if (j % 4 == 0 && step_empty(st))
            cv_rect(x + 4, y + 9, 1, 2, K_LINE);     /* (the beats, where nothing is) */
    }
}
static void draw_weave(void)
{
    int trk = sel_trk(), f = wv_from(trk), r = wv_rule(trk);
    uint32_t h = hash_u(hash_u(2166136261u, 0x57u), (uint32_t)trk | (uint32_t)f << 4 | (uint32_t)wv_pat(trk) << 8 |
                                          (uint32_t)r << 12 | (uint32_t)cur_pat(trk) << 16 |
                                          (uint32_t)((seq.wv_live | seq.wv_rec) >> trk & 1u) << 24 |
                                          (uint32_t)wv_cued(trk) << 25 | (uint32_t)ui.bar << 26);
    char t[56], an[12], bn[12], *e;
    if (f)
        h = hash_pat(hash_pat(h, tpat(trk)), &pats.pat[f - 1][wv_pat(trk)]);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        if (!f) {
            s_cat(s_cat(s_cat(t, "Nothing woven into "), TRACK_NAME[trk]), " yet");
            text_c(120, LY(40, 26), text_w(&FONT_B, t) <= 228 ? &FONT_B : &LFONT_B, t, K_TEXT);   /* ("COND ...": a size down;
                                                           * the keys' hints below, at the foot) */
            continue;
        }
        trk_pat(an, trk, cur_pat(trk));   /* "T2 P1", "T1 P3" */
        trk_pat(bn, f - 1, wv_pat(trk));
        s_cat(s_cat(s_cat(t, bn), " woven into "), an);   /* "T1 P3 woven into T2 P1": T2 changes, T1 plays as it was */
        if (!LARGE)                                      /* (large type: the header and the knobs say it) */
            cv_text(8, 2, &FONT_B, t, K_TEXT);
        e = s_cat(s_cat(t, "by "), WEAVE_NAME[r]);
        e = s_cat(e, ": ");
        if (r == WV_BARS || r == WV_STEPS) {             /* in words, with their names */
            e = s_cat(s_cat(e, r == WV_BARS ? "a bar of " : "a step of "), an);
            s_cat(s_cat(e, ", then "), bn);
        } else
            s_cat(s_cat(s_cat(s_cat(e, r == WV_RHYTHM ? an : bn), "'s rhythm, "), r == WV_RHYTHM ? bn : an), "'s pitch");
        text_fit(8, LY(26, 2), LY(&FONT_XS, F_CAP), t, 228, K_NOW);   /* (large type: an explanation's size) */
        {
            const tpat_t *a = tpat(trk), *b = &pats.pat[f - 1][wv_pat(trk)];
            uint16_t ca = trk_ink(trk), cb = f - 1 == trk || trk_ink(f - 1) == ca ? K_TEXT : trk_ink(f - 1);
            int ka = wv_kind(trk), kb = wv_kind(f - 1), la = tp_len(a) > tp_len(b) ? tp_len(a) : tp_len(b);
            int nb = (la + 15) / 16, bar = ui.bar < nb ? ui.bar : nb - 1;
            /* (large type: the rows 12 apart in the shorter band, the status line under them) */
            weave_row(LY(44, 20), an, K_DIM, a, a, b, ka, kb, r, ca, cb, bar);
            weave_row(LY(58, 33), bn, K_DIM, b, a, b, ka, kb, r, ca, cb, bar);
            cv_rect(54, LY(73, 46), 175, 1, K_LINE);
            weave_row(LY(77, 49), "plays", K_TEXT, 0, a, b, ka, kb, r, ca, cb, bar);
            if (nb > 1) {                                /* more than a bar: which one, OCT for the others */
                char bt[16];
                num_s((uint32_t)nb, s_cat(num_s((uint32_t)bar + 1u, s_cat(bt, "bar ")), " of "));
                cv_text(232 - text_w(F_CAP, bt), LY(98, 64), F_CAP, bt, K_DIM);
            }
        }
        if (!wv_cued(trk))
            s_cat(s_cat(s_cat(t, "on: "), TRACK_NAME[trk]), " plays woven");
        else if ((seq.wv_live | seq.wv_rec) >> trk & 1u)
            s_cat(t, "weaving now");
        else
            num_s((uint32_t)trk + 1u, s_cat(t, "press WEAVE's white key "));   /* (short: "bar 2 of 4" beside it) */
        text_fit(8, LY(98, 64), F_CAP, t, LY(228, 160), !wv_cued(trk) || (seq.wv_live | seq.wv_rec) >> trk & 1u ? K_NOW : K_DIM);
    }
}
/* the WEAVE track's page: the ten tracks it weaves (white keys 1-10), each with its weave, lit while it weaves */
static void draw_weave_play(void)
{
    uint32_t on = (uint32_t)(seq.wv_live | seq.wv_rec | seq.wv_always);
    uint32_t h = hash_u(hash_u(2166136261u, 0x5Au), on | (uint32_t)proj.trk[AUX_WEAVE].par[TP_E1] << 16);
    for (int t = 0; t < NSEQT; t++)
        h = hash_u(h, (uint32_t)wv_from(t) | (uint32_t)wv_pat(t) << 8 | (uint32_t)wv_rule(t) << 12);
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        int any = 0;
        for (int t = 0; t < NSEQT; t++) {
            /* (large type: the cells 32 high, the name at 15 px and what it weaves with under it; the rule on ARP's Weave) */
            int32_t x = 6 + (t % 5) * 46, y = LY(2 + (t / 5) * 48, (t / 5) * 34);
            int f = wv_from(t), lit = on >> t & 1u;
            char wt[16];
            cv_round(x, y, 42, LY(46, 32), 5, lit ? K_NOW : f ? K_PANEL2 : K_PANEL);
            text_c(x + 21, LY(y + 3, y + 1), LARGE ? (t < NTRK ? &LFONT_S : &LFONT_XS) : t < NTRK ? &FONT_S : &FONT_XS,
                   TRACK_NAME[t], lit ? K_BG : f ? K_TEXT : K_FAINT);
            if (f) {                                 /* "+T1 P3" (its own: "+P3"), the rule */
                if (t == f - 1)
                    num_s((uint32_t)wv_pat(t) + 1u, s_cat(wt, "+P"));
                else
                    trk_pat(s_cat(wt, "+"), f - 1, wv_pat(t));
                text_c(x + 21, LY(y + 18, y + 17), F_CAP, wt, lit ? K_BG : K_DIM);
                if (!LARGE)
                    text_c(x + 21, y + 29, &FONT_XS, WEAVE_NAME[wv_rule(t)], lit ? K_BG : K_DIM);
                any = 1;
            } else
                text_c(x + 21, LY(y + 22, y + 16), F_CAP, "-", K_FAINT);
        }
        cv_text(8, LY(99, 66), F_CAP, !any ? "no weaves yet. Add one from a track's ARP"
                                 : proj.trk[AUX_WEAVE].par[TP_E1] ? "tap a key to weave, again to stop" : "hold a key to weave its track",
                K_DIM);
    }
}
/* the MOD page: the lane picked as it plays over the pattern's steps (a glide's line, a step's stairs; its values dots,
 * the held step outlined, the keys' 16 steps shaded, the playhead), its name and kind above, the pattern below */
static void mod_curve(const lane_t *L, const uint8_t *val, int len, int v0, int16_t *out)   /* each step's value as it plays (-1 none) */
{
    int last = -1, lv = v0;
    for (int s = 0, q; s < len; s++) {
        if (val[s] != LOCK_NONE) {
            out[s] = (int16_t)(lv = val[s]);
            last = s;
            continue;
        }
        for (q = s + 1; q < len && val[q] == LOCK_NONE; q++)
            ;
        if (!lane_glide(L) || q >= len)              /* a step lane, or past the last value: held (none before) */
            out[s] = (int16_t)(last >= 0 ? lv : -1);
        else if (last < 0)                           /* moving to the first value, from where the target is */
            out[s] = (int16_t)(v0 + (int)((float)(val[q] - v0) * lane_curve(lane_shape(L), (float)s / (float)q)));
        else
            out[s] = (int16_t)(lv + (int)((float)(val[q] - lv) * lane_curve(lane_shape(L), (float)(s - last) /
                                                                                   (float)(q - last))));
    }
}
/* a moving lane's value at p (steps, a step's centre at its index: between them, in its shape; mod_curve's) */
static float mod_curve_at(const lane_t *L, const uint8_t *val, int len, int v0, float p)
{
    int a, q, la;
    float va;
    if (p < 0.0f)
        p = 0.0f;
    a = (int)p;
    for (la = a; la >= 0 && val[la] == LOCK_NONE; la--)
        ;
    for (q = a + 1; q < len && val[q] == LOCK_NONE; q++)
        ;
    va = la >= 0 ? (float)val[la] : (float)v0;
    if (q >= len)                                    /* (past the last value: held) */
        return va;
    if (la < 0)
        la = 0;
    return va + ((float)val[q] - va) * lane_curve(lane_shape(L), (p - (float)la) / (float)(q - la));
}
/* the pattern's length in bars ("32 bars", "1 bar"), else beats ("3 beats"), else sixteenths */
static void mod_len_text(int six, char *t)
{
    const char *u = six % 16 ? six % 4 ? " sixteenth" : " beat" : " bar";
    const int n = six % 16 ? six % 4 ? six : six / 4 : six / 16;
    s_cat(s_cat(num_s((uint32_t)n, t), u), n == 1 ? "" : "s");
}
/* the grid under a lane: lines at the bars (a bar a step or longer: every 4 bars), ticks at the beats (at the bars),
 * each at the step nearest; ticks only where they are 2 steps apart or more (a bar a step: every step) */
static void mod_grid(int len, int six, int32_t gx, int32_t gw, int32_t gy, int32_t gh)
{
    const int big = six >= 8;                        /* (a step half a bar or more: ticks the bars, lines every 4) */
    const int lu = big ? 64 : 16, tu = big ? 16 : 4;  /* sixteenths a line, a tick */
    for (int u = 1; u * tu < len * six; u++) {
        const int st = (u * tu + six / 2) / six, line = !(u * tu % lu);
        const int32_t x = gx + gw * st / len;
        if (st <= 0 || st >= len)
            continue;
        if (line)
            cv_rect(x, gy - 3, 1, gh + 6, K_FAINT);
        else if (big || tu >= 2 * six)               /* (a beat's tick 2 steps apart at least; a bar's each) */
            cv_rect(x, gy + gh + 1, 1, 3, K_DIM);
    }
}
DRAW_FN void draw_mod(void)
{
    uint8_t ix[NMODL];
    const int pt = mod_pat_now(), n = mod_lanes_now(ix), l = mod_lane_now();
    const modpat_t *mp = &pats.mod[pt];
    const int len = md_len(mp) < 1 ? 1 : md_len(mp) > MOD_STEPS ? MOD_STEPS : md_len(mp), pos = playing() && seq.mod_pat == pt ? seq.mod_pos : -1;
    const int six = mod_scale_six(mp->scale);
    const lane_t *L = l >= 0 ? &pats.lane[l] : 0;
    const int tg = L ? lane_mod_tgt(L) : 0, v0 = L ? mod_val(tg, L->param) : 0;
    const int32_t gx = 8, gw = 224, gy = LY(20, 18), fy = MAIN_H - F_CAP->h - 1, gh = fy - gy - 7;
    uint32_t h = hash_u(hash_u(2166136261u, 0x4Du), (uint32_t)pt | (uint32_t)(l + 1) << 4 | (uint32_t)len << 12 |
                                          (uint32_t)(pos + 1) << 20 | (uint32_t)ui.bar << 28);
    int16_t cv[MOD_STEPS];
    uint8_t mv[MOD_STEPS];                           /* (the lane's values, its pages' lanes together) */
    char t[40];
    for (int i = 0; i < MOD_STEPS; i++)
        mv[i] = L ? (uint8_t)mod_val_at(pats.lane, l, i) : LOCK_NONE;
    h = hash_u(h, (uint32_t)ui.held | (uint32_t)n << 16 | (uint32_t)v0 << 20 | (uint32_t)mp->scale << 28);
    h = hash_u(h, (uint32_t)ui.mod_tap | (uint32_t)ui.mod_tap_l << 8);
    h = hash_u(h, (uint32_t)pats.scene_mod[cur_scene()] | (uint32_t)(L ? L->pat : 0) << 8 | (uint32_t)ui.mod_learn << 16 |
                      (uint32_t)ui.mod_lane << 24);
    for (int i = 0; L && i < MOD_STEPS; i += 4)
        h = hash_u(h, (uint32_t)mv[i] | (uint32_t)mv[i + 1] << 8 | (uint32_t)mv[i + 2] << 16 | (uint32_t)mv[i + 3] << 24);
    if (!begin_main(h))
        return;
    if (mod_none()) {                                /* the scene plays none: what to do */
        MAIN_BANDS {
            text_c(120, LY(34, 16), LY(&FONT_B, &LFONT_S), LARGE ? "No MOD pattern here" : "No MOD pattern in this scene", K_TEXT);
            text_c(120, LY(58, 44), LY(&FONT_S, F_CAP), "Turn KNOB 1 to choose one", K_DIM);
            text_c(120, LY(74, 60), LY(&FONT_S, F_CAP), "for this scene", K_DIM);
        }
        return;
    }
    if (!L) {
        MAIN_BANDS {
            num_s((uint32_t)pt + 1u, s_cat(t, "No lanes on P"));
            text_c(120, LY(34, 16), &FONT_B, t, K_TEXT);
            text_c(120, LY(58, 44), LY(&FONT_S, F_CAP), ui.mod_learn ? "Turn the knob you want to move" : "Press SEL to add one", K_DIM);
            if (!ui.mod_learn)
                text_c(120, LY(74, 60), LY(&FONT_S, F_CAP), "or learn one from a knob", K_DIM);
        }
        return;
    }
    const uint16_t ink = tg < NTRK ? trk_ink(tg) : K_TEXT;   /* (a track's colour; the master, FX I and II white) */
    mod_curve(L, mv, len, v0, cv);
    MAIN_BANDS {
        {                                                /* its name, which lane of how many; glide or step, the length */
            char *e;
            mod_tgt_name(tg, L->param, t);
            cv_text(gx, 0, LY(&FONT_S, &LFONT_S), t, ink);
            e = num_s((uint32_t)ui.mod_lane % NMODL + 1u, t);
            e = s_cat(s_cat(s_cat(num_s((uint32_t)n, s_cat(e, "/")), " "), LANE_SHAPE_NAME[lane_shape(L)]), ", ");
            mod_len_text(len * six, e);
            text_r(gx + gw, LY(2, 0), F_CAP, t, K_DIM);
        }
        mod_grid(len, six, gx, gw, gy, gh);
        if (len > 16) {                                  /* the keys' 16 steps: a bar under the curve */
            int b0 = ui.bar * 16 < len ? ui.bar * 16 : 0, b1 = b0 + 16 < len ? b0 + 16 : len;
            cv_rect(gx + gw * b0 / len, gy + gh + 5, gw * b1 / len - gw * b0 / len, 2, K_DIM);
        }
        {
            const int lo = mod_lo(tg, L->param), hi = mod_hi(tg, L->param), span = hi > lo ? hi - lo : 1;
            float px = -1.0f, py = 0.0f;
            pen_t pn = {0};
            pn.bare = 1;
            for (int s = 0; s < len; s++) {
                const float x = (float)gx + ((float)s + 0.5f) * (float)gw / (float)len;
                const float y = (float)(gy + gh) - (float)(clampi(cv[s], lo, hi) - lo) * (float)gh / (float)span;
                if (cv[s] < 0) {
                    px = -1.0f;
                    pen_up(&pn);
                    continue;
                }
                if (px >= 0.0f) {
                    if (lane_glide(L)) {                 /* its shape: a point every 2 pixels */
                        float qx = px;
                        for (float sx = px + 2.0f; qx < x; sx += 2.0f) {
                            const float ex = sx < x ? sx : x, p = (ex - (float)gx) * (float)len / (float)gw - 0.5f;
                            const float ey = ex < x ? (float)(gy + gh) - (fm_clampf(mod_curve_at(L, mv, len, v0, p), (float)lo,
                                                                                    (float)hi) - (float)lo) * (float)gh /
                                                                           (float)span
                                                    : y;
                            pen_to(&pn, ex, ey, ink);
                            qx = ex;
                        }
                    } else {                             /* stairs: along, then up or down at the step */
                        const float xm = x - (float)gw / (float)len * 0.5f;
                        pen_to(&pn, xm, py, ink);
                        pen_to(&pn, xm, y, ink);
                        pen_to(&pn, x, y, ink);
                    }
                } else
                    pen_to(&pn, x, y, ink);
                px = x;
                py = y;
                if (s == len - 1)
                    pen_to(&pn, (float)(gx + gw), y, ink);
            }
            for (int s = 0; s < len; s++) {              /* the values: dots; the held step outlined */
                const int32_t x0 = gx + gw * s / len, x1 = gx + gw * (s + 1) / len;
                if (s / 16 == ui.bar && (ui.held ? ui.held >> (s % 16) & 1u : s == mod_tap_step(l)))
                    cv_frame(x0, gy - 3, x1 - x0 > 3 ? x1 - x0 : 3, gh + 6, 1, K_SEL, K_BG);
                if (mv[s] != LOCK_NONE)
                    pen_dot((float)gx + ((float)s + 0.5f) * (float)gw / (float)len,
                            (float)(gy + gh) - (float)(clampi(mv[s], lo, hi) - lo) * (float)gh / (float)span,
                            len > 32 ? 1.6f : 2.4f, K_TEXT, 0);
            }
        }
        if (pos >= 0 && pos < len)                       /* the playhead */
            cv_rect(gx + gw * pos / len + gw / len / 2, gy - 3, 2, gh + 6, K_TEXT);
        {                                                /* the pattern: its steps, a step's sixteenths; its bars */
            char *e = num_s((uint32_t)len, t);
            e = s_cat(e, len == 1 ? " step, " : " steps, ");
            if (mp->scale == TS_1 || mp->scale == TS_2 || mp->scale == TS_4 || mp->scale == TS_16)   /* "a beat each" */
                s_cat(e, mp->scale == TS_1 ? "a sixteenth each" : mp->scale == TS_2 ? "an eighth each"
                         : mp->scale == TS_4 ? "a beat each" : "a bar each");
            else
                s_cat(s_cat(e, TS_NAME[mp->scale % NTS]), " sixteenths each");
            cv_text(gx, fy, F_CAP, t, K_DIM);
            for (int b = 0; b < (len + 15) / 16; b++)
                cv_round(gx + gw - 4 * 12 + b * 12, fy + 3, 9, 7, 2,
                         b == ui.bar ? K_TEXT : pos >= 0 && pos / 16 == b ? K_NOW : K_LINE);
        }
    }
}
static void draw_gen(void)
{
    static mover_t gm[16];
    int trk = sel_trk();
    if (is_aux(trk)) {
        draw_players();
        return;
    }
    const gen_trk_t *g = &pats.gen.trk[trk];
    int step = playing() ? (int)(seq.gen[trk].step_i ? (seq.gen[trk].step_i - 1u) : 0u) : -1;
    int bar_now = playing() ? (int)((seq.step_tick >> 4) & 3u) : 0;
    int is_timbre_pg = ui.page == P_GEN2;
    seq_gen_prev_t pv;
    uint16_t hg = seq.gen[trk].hist_gate;
    char ch[16], info[44], *e;
    int32_t bar_h[16];
    uint32_t mkey = (uint32_t)trk | (uint32_t)g->mode << 4 | (uint32_t)is_timbre_pg << 8;
    seq_gen_preview(&seq, trk, bar_now, &pv);
    uint32_t h = hash_u(2166136261u, (uint32_t)ui.page | (uint32_t)trk << 8 | (uint32_t)g->mode << 16 |
                                     (uint32_t)g->p1 << 20 | (uint32_t)g->p2 << 24);
    h = hash_u(h, (uint32_t)g->p3 | (uint32_t)g->p4 << 8 | (uint32_t)g->seed << 16 | (uint32_t)g->timbre << 24);
    h = hash_u(h, (uint32_t)g->tamt | (uint32_t)g->trate << 8 | (uint32_t)seq.gen[trk].snap_valid << 12 |
                  (uint32_t)pv.gate << 16);
    h = hash_u(h, (uint32_t)(step + 1) | (uint32_t)seq.gen[trk].last_tval << 8 | (uint32_t)seq.brain_chord |
                  (uint32_t)pats.gen.energy << 24);
    if (g->mode == GEN_TURING)
        h = hash_u(h, seq.gen[trk].sr_gate);
    /* Smooth spring heights for the 16-step skyline / timbre automation bars */
    int32_t y0 = 24, hgt = MAIN_H - 32;
    for (int i = 0; i < 16; i++) {
        float target;
        if (is_timbre_pg) {
            target = (float)pv.timbre[i] * (float)(hgt - 8) * (1.0f / 127.0f);
        } else if (g->mode == GEN_TURING) {
            int on = (int)((pv.gate >> i) & 1u);
            target = on ? 6.0f + (float)pv.pitch[i] * (float)(hgt - 8) * (1.0f / 127.0f) : 3.0f;
        } else {
            int live_on = playing() && ((hg >> i) & 1u);
            int on = live_on ? 1 : (int)((pv.gate >> i) & 1u);
            int val = live_on && seq.gen[trk].hist_pitch[i] ? seq.gen[trk].hist_pitch[i] : pv.pitch[i];
            if (!val && on) val = 64;
            target = on ? 6.0f + (float)val * (float)(hgt - 8) * (1.0f / 127.0f) : 3.0f;
        }
        bar_h[i] = (int32_t)(mv_to(&gm[i], mkey, target, W_SNAP) + 0.5f);
        h = hash_u(h, (uint32_t)bar_h[i]);
    }
    if (!begin_main(h))
        return;
    seq_gen_chord_name(&seq, ch);
    /* Header info strip */
    if (is_timbre_pg && g->mode != GEN_OFF) {
        e = s_cat(info, g->timbre == GT_OFF ? "timbre off" : GEN_TIMBRE_N[g->timbre % NGEN_TIMBRE]);
        if (g->timbre != GT_OFF) {
            e = s_cat(e, " / ");
            e = s_cat(e, GEN_MOTION_N[g->trate % NGEN_MOTION]);
        }
    } else {
        e = s_cat(info, g->mode == GEN_OFF ? "off" : GEN_MODE_N[g->mode % NGEN_MODE]);
        if (g->mode != GEN_OFF) {
            e = num_s(g->seed, s_cat(e, " #"));
            if (g->mode == GEN_TURING)
                e = s_cat(e, g->p2 == 64 ? " lock" : " mut");
            else if (g->mode == GEN_CONTOUR)
                e = s_cat(s_cat(e, " "), GEN_CONTOUR_N[g->p1 % NGEN_CONTOUR]);
            if (seq.gen[trk].snap_valid)
                e = s_cat(e, " *");
        }
    }
    MAIN_BANDS {
        cv_text(10, 4, &FONT_XS, info, g->mode ? K_NOW : K_DIM);
        if (ch[0])
            cv_text(230 - text_w(&FONT_XS, ch), 4, &FONT_XS, ch, K_DIM);

        if (g->mode == GEN_OFF) {
            text_c(120, MAIN_H / 2 - 8, &FONT_S, "turn MODE to generate", K_DIM);
        } else if (is_timbre_pg) {
            /* Dedicated 16-step Timbre Gen automation lane visual */
            int cur = step >= 0 ? step & 15 : -1;
            int32_t x0 = 10, bw = 13, cy = y0 + hgt / 2;
            uint16_t ink = g->timbre == GT_OFF ? K_DIM : K_NOW;
            cv_rect(x0, cy, 16 * bw, 1, K_LINE);
            pen_t pn = {0};
            for (int i = 0; i < 16; i++) {
                int32_t x = x0 + i * bw, yv = y0 + hgt - 4 - bar_h[i];
                int32_t top = yv < cy ? yv : cy, bot = yv > cy ? yv : cy;
                int active = i == cur;
                if (bot - top > 1)
                    cv_round(x + 2, top, bw - 5, bot - top, 2, active ? K_TEXT : (g->timbre == GT_OFF ? K_PANEL2 : K_TINT));
                pen_to(&pn, (float)(x + bw / 2), (float)yv, ink);
                if (active || ((pv.gate >> i) & 1u))
                    pen_dot((float)(x + bw / 2), (float)yv, 2.5f, active ? K_TEXT : ink, active && g->timbre != GT_OFF);
            }
        } else if (g->mode == GEN_EUCLID) {
            /* Circular Euclidean polygon visualizer with active-step orbit & glow */
            int steps = g->p2 < 1 ? 1 : g->p2 > 32 ? 32 : g->p2;
            int hits = g->p1 > steps ? steps : g->p1;
            uint8_t ep[32];
            int cx = 70, cy = MAIN_H / 2 + 10, r = MAIN_H > 84 ? 32 : 20;
            euclid(ep, hits, steps);
            int cur = step >= 0 ? step % steps : -1;
            int prev_x = -1, first_x = -1, first_y = -1;
            pen_t pn = {0};
            pn.bare = 1;
            for (int i = 0; i < steps; i++) {
                float ang = (float)i * (6.2831853f / (float)steps) - 1.5707963f;
                int idx = (i + steps - (g->p3 % steps)) % steps;
                int x = cx + (int)(fm_cosf(ang) * (float)r);
                int y = cy + (int)(fm_sinf(ang) * (float)r);
                if (ep[idx]) {
                    if (prev_x < 0)
                        first_x = x, first_y = y;
                    pen_to(&pn, (float)x, (float)y, K_NOW);
                    prev_x = x;
                }
            }
            if (prev_x >= 0 && first_x >= 0 && hits > 2)
                pen_to(&pn, (float)first_x, (float)first_y, K_NOW);
            for (int i = 0; i < steps; i++) {
                float ang = (float)i * (6.2831853f / (float)steps) - 1.5707963f;
                int idx = (i + steps - (g->p3 % steps)) % steps;
                int x = cx + (int)(fm_cosf(ang) * (float)r);
                int y = cy + (int)(fm_sinf(ang) * (float)r);
                int is_cur = (i == cur);
                int sz = is_cur ? 4 : ep[idx] ? 3 : 2;
                uint16_t col = is_cur ? K_TEXT : ep[idx] ? K_NOW : K_LINE;
                pen_dot((float)x - 0.5f, (float)y - 0.5f, (float)sz, col, is_cur);
            }
            /* Right-hand info summary */
            {
                char lb[20];
                num_s((uint32_t)steps, s_cat(num_s((uint32_t)hits, lb), " / "));
                cv_text(134, cy - 18, &FONT_M, lb, K_TEXT);
                if (g->timbre != GT_OFF) {
                    char tm[24];
                    s_cat(s_cat(tm, "mod: "), GEN_TIMBRE_N[g->timbre % NGEN_TIMBRE]);
                    cv_text(134, cy + 12, &FONT_XS, tm, K_DIM);
                }
            }
        } else if (g->mode == GEN_CONTOUR) {
            /* Live melodic contour curve + gravity-snapped glowing note nodes */
            int shape = g->p1 < NGEN_CONTOUR ? g->p1 : GC_ARCH;
            int cur = step >= 0 ? step & 15 : -1;
            int32_t x0 = 12, bw = 14;
            pen_t pc = {0};
            cv_rect(x0, y0 + hgt - 2, 15 * bw + 6, 1, K_LINE);
            for (int i = 0; i < 16; i++) {
                int hd;
                switch (shape) {
                case GC_RISE: hd = (i * 10) / 15; break;
                case GC_FALL: hd = ((15 - i) * 10) / 15; break;
                case GC_ARCH: hd = ((i < 8 ? i : 15 - i) * 10) / 7; break;
                case GC_PEND: hd = (i & 1) ? (2 + (i >> 1)) : (10 - (i >> 1)); break;
                case GC_STAB: hd = (i == 0 || i == 10) ? 7 : 4; break;
                default:      hd = (bar_now & 1) ? ((15 - i) * 8) / 15 : (i * 8) / 15; break;
                }
                int32_t gx = x0 + i * bw + 3;
                int32_t gy = y0 + hgt - 6 - (hd * (hgt - 14)) / 10;
                pen_to(&pc, (float)gx, (float)gy, K_DIM);
                int on = (int)((pv.gate >> i) & 1u);
                if (on) {
                    int32_t ny = y0 + hgt - 4 - bar_h[i];
                    int32_t r = (i == cur) ? 4 : (pv.vel[i] >= 100 ? 3 : 2);
                    cv_rect(gx, ny < gy ? ny : gy, 1, (ny > gy ? ny - gy : gy - ny) + 1, K_TINT);
                    pen_dot((float)gx, (float)ny, (float)r + 0.5f, i == cur ? K_TEXT : K_NOW, i == cur);
                } else if (i == cur) {
                    pen_dot((float)gx, (float)gy, 2.5f, K_TEXT, 0);
                }
            }
        } else {
            /* 16-step live & deterministic spring-animated skyline (Seed, Turing) */
            int nbar = g->mode == GEN_TURING ? (g->p1 < 2 ? 2 : g->p1 > 16 ? 16 : g->p1) : 16;
            int cur = step >= 0 ? step % nbar : -1;
            int32_t x0 = 10, w = 220;
            int32_t bw = w / nbar;
            if (bw < 6) bw = 6;
            for (int i = 0; i < nbar; i++) {
                int32_t x = x0 + i * bw;
                int on = (int)((pv.gate >> i) & 1u) || (playing() && ((hg >> i) & 1u));
                int32_t bh = bar_h[i];
                if (bh < 3) bh = 3;
                if (bh > hgt - 2) bh = hgt - 2;
                uint16_t c = (i == cur) ? K_TEXT : on ? (pv.vel[i] >= 104 ? col_mix(K_NOW, K_TEXT, 4) : K_NOW) : K_PANEL2;
                if (i == cur && on && theme->glow)
                    cv_glow((float)(x + bw / 2), (float)(y0 + hgt - bh), 8.0f, K_NOW, 110u);
                cv_round(x + 1, y0 + hgt - bh, bw - 3, bh, 2, c);
            }
            if (g->timbre != GT_OFF) {
                int tw = (seq.gen[trk].last_tval * 220) >> 7;
                cv_round(10, MAIN_H - 6, 220, 3, 1, K_PANEL);
                if (tw > 2)
                    cv_round(10, MAIN_H - 6, tw, 3, 1, K_NOW);
            }
        }
    }
}
static void draw_chord(void)
{
    const chord_cfg_t *c = &pats.chord;
    char cname[16];
    seq_chord_live_name(&seq, cname);
    uint32_t h = hash_u(hash_u(2166136261u, 0xC5u),
                        (((uint32_t)c->on) | ((uint32_t)c->bank << 3) | ((uint32_t)c->complex << 8) |
                         ((uint32_t)c->perform << 12) | ((uint32_t)c->l_nbr << 16) | ((uint32_t)c->vlead << 18) |
                         ((uint32_t)seq.cs.lh_mods << 20)) ^ ((uint32_t)seq.cs.rh_mods << 25) ^
                        (seq.cs.keys_down << 2) ^ ((uint32_t)seq.cs.lh_deg << 9) ^ ((uint32_t)seq.cs.lh_slash_deg << 13));
    if (!begin_main(h))
        return;
    MAIN_BANDS {
        /* Top bar: Chord Bank + BIG live chord readout + split tracks */
        char hdr[32];
        s_cat(s_cat(hdr, CBANK_N[c->bank % NCBANK]), c->on == CS_OFF ? " (off)" : "");
        cv_text(10, LARGE ? 2 : 4, &FONT_XS, hdr, K_DIM);
        {
            char rt[24], *e = rt;
            e = s_cat(e, "L:");
            e = s_cat(e, TRACK_NAME[c->ch_trk % NTRK]);
            e = s_cat(e, " R:");
            s_cat(e, TRACK_NAME[c->mel_trk % NTRK]);
            text_r(230, LARGE ? 2 : 4, &FONT_XS, rt, K_DIM);
        }
        /* Live Chord Badge */
        if (cname[0]) {
            cv_text(10, 18, LARGE ? &FONT_B : &FONT_M, cname, K_NOW);
        } else {
            cv_text(10, LARGE ? 20 : 22, LARGE ? &FONT_XS : &FONT_S,
                    c->on == CS_OFF ? "turn SPLIT on to play" : "hold left key for chord", K_DIM);
        }
        /* Active Hold-to-Embellish Modifier Badges */
        {
            char mb[40], *e = mb;
            *mb = 0;
            if (seq.cs.lh_mods & CM_COLOR)  e = s_cat(e, "+9 ");
            if (seq.cs.lh_mods & CM_SUS)    e = s_cat(e, "SUS ");
            if (seq.cs.lh_mods & CM_INVERT) e = s_cat(e, "INV ");
            if (seq.cs.lh_mods & CM_BORROW) e = s_cat(e, "BOR ");
            if (seq.cs.lh_mods & CM_STRUM)  e = s_cat(e, "STR ");
            if (seq.cs.rh_mods & RM_TRILL)  e = s_cat(e, "TRL ");
            if (seq.cs.rh_mods & RM_HARM)   e = s_cat(e, "HRM ");
            if (seq.cs.rh_mods & RM_OCT)    e = s_cat(e, "8VA ");
            if (seq.cs.rh_mods & RM_SURGE)  e = s_cat(e, "2X ");
            if (seq.cs.rh_mods & RM_FLIP)   e = s_cat(e, "FLP ");
            if (seq.cs.rh_mods & RM_SCOOP)  e = s_cat(e, "SCP ");
            if (mb[0])
                text_r(230, 24, &FONT_XS, mb, K_TEXT);
        }
        /* 27-Key Split Keyboard Visualizer (Left = Chords + Modifiers, Right = Melody/Arp + Embellishers) */
        for (int k = 0; k < 16; k++) {
            int32_t x = 8 + k * 14;
            int key = WHITE_K[k];
            int on = (int)((seq.cs.keys_down >> key) & 1u);
            int is_lh = (c->on == CS_FULL) || (k < 7);
            uint16_t col = on ? K_NOW : is_lh ? K_PANEL2 : K_PANEL;
            cv_round(x, 41, 13, 40, 2, col);
            if (k < 7) {
                static const char *const RN[7] = {"1", "2", "3", "4", "5", "6", "7"};
                text_c(x + 6, 83, &FONT_XS, RN[k], on ? K_TEXT : K_DIM);
            }
        }
        for (int k = 0; k < 11; k++) {
            int key = BLACK_K[k];
            int on = (int)((seq.cs.keys_down >> key) & 1u);
            int32_t wi = 0;
            while (WHITE_K[wi] < key) wi++;
            cv_frame(8 + wi * 14 - 5, 41, 10, 25, 2, K_DIM, on ? K_TEXT : K_BG);
        }
        if (c->on != CS_FULL)
            cv_rect(8 + 7 * 14 - 1, 39, 2, 48, K_NOW);
        /* Footer status pills */
        cv_text(10, 99, &FONT_XS, c->l_nbr == CN_SLASH ? "nbr: slash bass" : "nbr: rhythm chop", K_DIM);
        text_r(230, 99, &FONT_XS, c->on == CS_ARP ? "R: chord arp" : c->on == CS_FULL ? "full 14-chord" : "R: gravity mel", K_DIM);
    }
}
DRAW_FN void draw_page(void)
{
    int trk = sel_trk();
    if (ui.card) {
        draw_card();
        return;
    }
    if (lst.open) {
        draw_list();
        return;
    }
    switch (ui.page) {
    case P_ARRANGE: draw_arrange(); break;
    case P_SONG: draw_song(); break;
    case P_STEPS: case P_BAR:                        /* (P_BAR: SEQ's second page of knobs, the same steps; 2026-12-04) */
        if (ui.chordmode && is_seqt(trk) && !is_drum(trk))
            if (ui.chord_pool)
                draw_step_pool();
            else
                draw_step_chord();
        else
            draw_steps();
        break;
    case P_CHARACTER: case P_INSERT: case P_FX1: case P_FX2: draw_slot(ui.page); break;
    case P_SENDS: draw_sends(); break;
    case P_ENGINE: case P_PLAY: case P_PLAY2: case P_SUB: case P_OSC2: case P_KMOD: case P_SLICES: case P_ENV: case P_ENV2:
    case P_KITF: case P_MENV1: case P_MENV2:
    case P_FILTER: case P_LFO: case P_LFO2: case P_PLAYERS: case P_PLAYERS2: case P_PLAYERS3:
        if (trk == AUX_BRAIN)
            draw_brain();
        else if (trk == AUX_PUNCH)
            draw_punch();
        else if (trk == AUX_WEAVE)
            draw_weave_play();
        else if (is_aux(trk))
            draw_slot(trk == AUX_FX1 ? P_FX1 : P_FX2);
        else if (ui.page == P_ENGINE || ui.page == P_OSC2 || ui.page == P_KMOD || ui.page == P_SUB || ui.page == P_SLICES ||
                 (is_drum(trk) && ui.page == P_PLAY))
            draw_engine();
        else if (ui.page == P_PLAY)
            draw_play();
        else if (ui.page == P_PLAY2 && is_drum(trk))
            draw_sends();
        else if (ui.page == P_PLAY2 && is_midi(trk))
            draw_play2();
        else if (ui.page == P_PLAY2)
            draw_volume();
        else if (ui.page == P_ENV && is_drum(trk))
            draw_key_env();
        else if (ui.page == P_ENV || ui.page == P_ENV2 || ui.page == P_MENV1 || ui.page == P_MENV2)
            draw_env(ui.page == P_ENV ? 0 : ui.page == P_ENV2 ? 1 : 2 + ui.page - P_MENV1);
        else if (ui.page == P_FILTER || ui.page == P_KITF)
            draw_filter();
        else if (ui.page == P_LFO || ui.page == P_LFO2)
            draw_lfo();
        else
            draw_players();
        break;
    case P_MIX: draw_mix(); break;
    case P_THROWS: draw_punch(); break;
    case P_WEAVE: draw_weave(); break;
    case P_GEN: case P_GEN2: draw_gen(); break;
    case P_CHORD: case P_CHORD2: draw_chord(); break;
    case P_MOD: draw_mod(); break;
    case P_MASTER: case P_MASTER3: draw_master(); break;
    case P_MFILT: draw_mfilt(); break;
    case P_MASTER2: draw_slot(P_MASTER2); break;
    case P_GLFO: draw_glfo(); break;
    case P_SETUP: draw_setup(); break;
    case P_GARDEN: draw_garden(); break;
    default: draw_status(); break;
    }
}
