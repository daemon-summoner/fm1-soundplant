/* SPDX-License-Identifier: MPL-2.0 */
/* SoundPlant data model: tracks, patterns, steps, lanes (parameter locks), scenes and the song.
 *
 * Plain data, no pointers, so a pattern copies with an assignment and the project stores the bytes
 * (X0X's rule). The UI edits these in place from the main loop while the sequencer reads them in the
 * audio interrupt: every field the sequencer reads is a single byte or an aligned 32-bit word, so a
 * read never sees half a write. */
#pragma once
#include <stdint.h>

/* The code keeps its first names; the screen and the manual say: AUX_BRAIN the conductor (COND), AUX_PUNCH the
 * throws (THROW), components (SC_*) tricks, the drumline engine the kit, the maestro player strum. */
#define NTRK 8                        /* instrument tracks 1-8 */
enum { AUX_BRAIN = NTRK, AUX_PUNCH, AUX_FX1, AUX_FX2, AUX_WEAVE, NALLTRK };   /* (WEAVE: its own steps, wvpat_t) */
#define NSEQT (AUX_PUNCH + 1)         /* sequenced tracks: 1-8, brain, punch */
#define NPATT 8                       /* patterns per track */
#define NSTEP 64                      /* 4 bars of 16 */
#define NBAR 4
#define SN 4                          /* notes a step may hold */
#define NKITM 4                       /* kit tracks a scene keeps sound mutes for (the first four kits) */
#define NSCENE 32                     /* two pages of the 16 white keys (OCT on Arrange and Song) */
#define NSONG 64                      /* scene slots in the song */
#define SONG_BARS 64                  /* the most bars a song slot plays */
#define NLANE 96                      /* parameter lock lanes (the whole project) */
#define NDRUM 11                      /* drumline keys: the black keys (a model instance each) */
#define PPS 24                        /* ticks a step (a sixteenth at scale 1): nudge and lengths count in these */

/* step components: the OP-XY's 14, in the cheat sheet's order, then SoundPlant's flam (append only: saved with the
 * project); 0 = none. Values 0..8 = the black keys 1-9, 9 = black key 10 (random, where the OP-XY prints rnd). A step
 * carries up to two (comp / comp2). Defaults when a component is added (the notebook p. 139): SC_DEFAULT[]. */
enum { SC_NONE, SC_PULSE, SC_HOLD, SC_MULTIPLY, SC_VELOCITY, SC_RAMP_UP, SC_RAMP_DOWN, SC_RANDOM,
       SC_PORTAMENTO, SC_BEND, SC_TONALITY, SC_JUMP, SC_SKIP_LOCK, SC_SKIP_COMP, SC_SKIP, SC_FLAM, NSC };
static inline int sc_is_skip(int c) { return c >= SC_SKIP_LOCK && c <= SC_SKIP; }   /* (the flam is after them) */
#define SC_RANDOM_VAL 9
#define JUMP_LAST 21                       /* SC_JUMP's values run 0..21 (see below) */
extern const uint8_t SC_DEFAULT[NSC];      /* pulse 3 (= 4), hold 3, multiply 1, velocity 4, ramps 3, random 3,
                                            * portamento 3, bend 0, tonality 3, jump 3, skips 1, flam 3 (0-based
                                            * values) */
/* SC_FLAM: a grace hit on the step (a little over half its velocity, short), then the step's own hit 1..9 32nds of
 * a step later (values 0..8), random */
/* SC_PULSE / SC_HOLD: 1..9 repeats (the total count includes the original trigger), random
 * SC_MULTIPLY: 1..9 ratchets within the step, random
 * SC_VELOCITY: 4 8 16 32 64 100 112 127 0, random
 * SC_RAMP_* / SC_RANDOM: 2..6 pitch iterations across one octave (0..4), across three octaves (5..8), random:
 *   the notes are spread evenly over the span in the brain's scale and the ramp resets after each cycle
 * SC_PORTAMENTO: 10..80 % (0..7), off (8), random
 * SC_BEND: down-up, up-down, bump-down, bump-up, spring-out, spring-in, fade-down, fade-up, random 1, random 2
 * SC_TONALITY: ignore progression, transpose only, octave up, fifth up, third up (by the scale), chromatic up,
 *   chromatic down, quantize 33 %, 66 %, 100 %
 * SC_JUMP: to 1, 5, 9, 13 (0..3), forward (skips the next step), back, forward-or-back, stay, align, random (4..9),
 *   then to 17, 21 .. 61 (10..21: a longer pattern's beats; the knob turns through the beats the pattern has first)
 * SC_SKIP_LOCK / SC_SKIP_COMP / SC_SKIP: a cycle of 1..9 passes (random); which passes play is the cycle's
 *   mode in the value's upper bits: SK_MODE(v) 0 = play on the last pass of the cycle, 1 = skip the last pass,
 *   2 = play only on the first; SK_N(v) = the cycle length value 0..9 */
#define SK_N(v) ((v) & 15u)
#define SK_MODE(v) (((v) >> 4) & 3u)
#define SK_VAL(n, mode) ((uint8_t)(((mode) << 4) | (n)))

/* a step's condition: 0 always; 1..99 that chance in %; COND_AB + k = the A:B cycle k (X0X's order
 * 1:2 2:2 1:3 2:3 3:3 1:4 ... 8:8: on the A-th of every B passes of the pattern);
 * COND_FILL = only when live FILL is active or during auto-fill bar; COND_NOFILL = suppressed during fill */
#define COND_AB 100
#define COND_NAB 35
#define COND_FILL (COND_AB + COND_NAB)
#define COND_NOFILL (COND_AB + COND_NAB + 1)
#define COND_MAX COND_NOFILL

typedef struct {
    uint8_t note[SN];                 /* MIDI notes, 0 = none (a kit track: its sounds as bits, seq.h kit_*) */
    uint8_t vel;                      /* 1..127 */
    uint8_t len;                      /* 0 = the pattern's note length; 1..64 quarter steps; 65..112 = 17..64 whole
                                       * steps (a note as long as the pattern: step_len_q) */
    int8_t nudge;                     /* ticks, -12..12 */
    uint8_t comp;                     /* SC_* */
    uint8_t cval;                     /* the component's value 0..9 (skips: SK_VAL) */
    uint8_t cond;                     /* see COND_* */
    uint8_t comp2, cval2;             /* a second component on the same step (SC_NONE = none) */
} step_t;                             /* 12 bytes */
/* a kit track's step: any of its NDRUM sounds (1..11), a bit each (bit k: sound k + 1) in note[0] (sounds 1-8) and
 * note[1] (9-11); note[2] and note[3] stay 0, so step_empty holds */
#define KIT_ALL ((1u << NDRUM) - 1u)
#define LEN_MAX (NSTEP + 48)          /* a step's longest len: 64 steps */
static inline int step_len_q(int len) { return len <= 64 ? len : (len > LEN_MAX ? NSTEP : len - 48) * 4; }   /* quarter steps */
static inline int step_len_code(int q)   /* quarter steps (1..NSTEP * 4) to a len: past 16 steps, whole steps up */
{
    return q <= 64 ? (q < 1 ? 1 : q) : (q + 3) / 4 + 48 > LEN_MAX ? LEN_MAX : (q + 3) / 4 + 48;
}
static inline uint32_t kit_mask(const step_t *st) { return ((uint32_t)st->note[0] | (uint32_t)st->note[1] << 8) & KIT_ALL; }
static inline int kit_has(const step_t *st, int sound) { return sound >= 1 && sound <= NDRUM && (kit_mask(st) >> (sound - 1) & 1u); }
void kit_set(step_t *st, uint32_t mask);
void kit_toggle(step_t *st, int sound);           /* on or off; a fresh step's velocity 100 */
int kit_add(step_t *st, int sound);               /* 1: added (0: there already, or not a sound) */
int kit_first(const step_t *st);                  /* the lowest sound on the step, 0 none */
void euclid(uint8_t *out, int k, int n);          /* out[0..n-1]: 1 on k steps spread evenly (Bjorklund's: a hit first) */

enum { TS_HALF, TS_1, TS_2, TS_3, TS_4, TS_5, TS_6, TS_8, TS_16, NTS };   /* track scale: sixteenths a step */
/* groove types (the project's): swing, lilt, weave, stretch, drunk, jitter, accent, lazy, push pull, sway, swell
 * (the index is saved with the project: append, never reorder); a track's amount -99..99 scales its timing and
 * velocity tables (negative = early / narrow), the random ones roll per hit */
enum { GR_SWING, GR_LILT, GR_WEAVE, GR_STRETCH, GR_DRUNK, GR_JITTER, GR_ACCENT, GR_LAZY, GR_PUSHPULL,
       GR_SWAY, GR_SWELL, NGROOVE };
extern const char *const GR_NAME[NGROOVE];   /* "swing", "lilt", .. */

typedef struct {
    step_t st[NSTEP];
    uint8_t len;                      /* steps 1..64 */
    uint8_t scale;                    /* TS_* */
    int8_t groove;                    /* this track's groove amount -99..99 (the type is the project's) */
    uint8_t quant;                    /* live record quantise 0..100 */
    uint8_t nlen;                     /* note length 0..100 % of a step (50 = half a step, the default) */
    uint8_t shape;                    /* lock smoothing 0..100 */
    uint8_t lstart;                   /* the loop: the first step it plays, 0-based (0 = the first) */
    uint8_t lend;                     /* and where it ends: the last step + 1 (0 = the pattern's end) */
} tpat_t;                             /* 776 bytes */
/* the loop the pattern plays, cropped to its length: steps from .. to - 1 (a pattern never plays outside it) */
static inline void pat_loop(const tpat_t *p, int *from, int *to)
{
    int len = p->len < 1 ? 1 : p->len > NSTEP ? NSTEP : p->len, f = p->lstart < len ? p->lstart : len - 1, e = p->lend;
    *from = f;
    *to = e > f && e < len ? e : len;
}

/* a parameter lock lane: a value for each step of one track pattern, LOCK_NONE = the knob's own */
#define LOCK_NONE 0xFFu
/* a lane that is no parameter: a drum step's note, the semitones its hits play away from the key's pitch (TUNE_0 =
 * none; held step + KNOB 4). It is not a lock: no knob gets it, no red dot shows it, SAVE's clear leaves it */
#define LANE_TUNE 0xFFFEu                     /* (past every parameter: synth.h NTP) */
#define LANE_VEL0 0xFF00u                     /* a kit step's own velocity for sound k: lane LANE_VEL0 + k (k 0..10; none:
                                               * the step's velocity), only where a sound of a step has its own */
/* a kit step's sound with its own chance and tricks: lane LANE_HIT0 + k (sound k + 1, k 0..10) holds an index into the
 * project's hit settings (patterns_t hit[]) for each step; none (LOCK_NONE): the step's own cond and tricks. A sound
 * with its own plays by them alone; the step's sounds without their own play by the step's, together, as before */
#define LANE_HIT0 0xFF10u
/* a kit step's own pitch for sound k: lane LANE_TUNE0 + k (as LANE_TUNE; none: the step's LANE_TUNE), only where a
 * sound of a step has its own: the snare pitched down beside a clap that is not */
#define LANE_TUNE0 0xFF20u
#define LANE_POOL 0xFFFDu                     /* a random track's pattern: its pitch-class pool, val[0] | val[1] << 8
                                               * (12 bits), one lane for the whole pattern (seq.c rand_pool) */
static inline int lane_is_step_note(unsigned param)   /* a lane of a step's notes (a kit's tunes, its sounds' velocities,
                                                       * hit settings and tunes) */
{
    return param == LANE_TUNE || (param >= LANE_VEL0 && param < LANE_TUNE0 + NDRUM);
}
static inline int lane_is_hit(unsigned param) { return param >= LANE_HIT0 && param < LANE_HIT0 + NDRUM; }
static inline int lane_is_pool(unsigned param) { return param == LANE_POOL; }
static inline int lane_is_note(unsigned param)   /* a lane of notes, not locks (project keeps these) */
{
    return lane_is_step_note(param) || lane_is_pool(param);
}
#define TUNE_0 64
#define TUNE_MAX 24
typedef struct {
    uint8_t used, gen;                /* gen: bumped when the slot is reused (the interrupt resets its runtime) */
    uint8_t trk, pat;                 /* the track and pattern */
    uint16_t param;                   /* the parameter (synth.h TP_*: past a byte, the kit's keys), or LANE_TUNE */
    uint8_t val[NSTEP];
} lane_t;                             /* 70 bytes */

typedef struct {
    uint8_t pat[NSEQT];               /* each sequenced track's pattern */
    uint8_t used;                     /* 1 = the scene exists */
    uint16_t mute;                    /* bit t = track t muted (NSEQT bits) */
    uint8_t brain_key, brain_scale, brain_deg;   /* the brain's state in this scene */
    uint8_t weave;                    /* the WEAVE track's pattern */
    uint16_t kmute[NKITM];            /* each kit track's sounds muted (bit k: sound k + 1): the first kit track (by
                                       * track number) in kmute[0], the next in [1] ... (kit_slot) */
} scene_t;                            /* 26 bytes */
/* format 11's scene (one mute mask for every kit), read by project.c's migration */
typedef struct {
    uint8_t pat[NSEQT];
    uint8_t used;
    uint16_t mute;
    uint8_t brain_key, brain_scale, brain_deg;
    uint8_t weave;
    uint16_t kmute;
} scene11_t;                          /* 20 bytes */
/* format 10's scene (0.5-beta's: 16 of them, no kit mutes), read by project.c's migration */
typedef struct {
    uint8_t pat[NSEQT];
    uint8_t used;
    uint16_t mute;
    uint8_t brain_key, brain_scale, brain_deg;
    uint8_t weave;
} scene10_t;                          /* 18 bytes */
#define NSCENE10 16
/* the WEAVE track's step: the tracks it weaves (a bit each: T1-T8, COND, THROW) and for how long, in sixteenths
 * (0 = one); its pattern: steps on the sequencer's sixteenths, len of them (16, 32, 48 or 64) */
typedef struct {
    uint8_t m0, m1, len;
} wv_step_t;
static inline uint32_t wv_mask(const wv_step_t *w) { return (uint32_t)w->m0 | (uint32_t)w->m1 << 8; }
typedef struct {
    uint8_t len, rsv[3];
    wv_step_t st[NSTEP];
} wvpat_t;                            /* 18 bytes */

typedef struct {
    uint8_t scene;                    /* 0..15 */
    uint8_t rep;                      /* 1..SONG_BARS bars (16 sixteenths each, whatever the patterns' lengths; a project
                                       * saved before counted track 1's spans: its value now reads as bars) */
} song_slot_t;

typedef struct {
    uint8_t len;                      /* slots used, 0 = empty */
    uint8_t loop;                     /* 1 = loop, 0 = stop at the end */
    uint8_t rsv[2];
    song_slot_t slot[NSONG];
} song_t;

/* a kit hit's own condition and tricks (as a step's: cond, comp / cval, comp2 / cval2); the project keeps the distinct
 * ones (patterns_t hit[]), the LANE_HIT0 lanes point at them. All zero: a free entry (a hit as plain is no entry) */
typedef struct {
    uint8_t cond, comp, cval, comp2, cval2;
} hit_t;                              /* 5 bytes */
#define NHIT 48
static inline int hit_plain(const hit_t *h) { return !h->cond && !h->comp && !h->comp2; }

/* the MOD track (format 32): an aux track of automation lanes beside COND and THROW, after WEAVE on the screen. It
 * is none of NALLTRK (no sound, no par[]): AUX_MOD is its number in proj.trk_sel only, MOD_BIT its mute's bit (the
 * scene's mute, the sequencer's). Its 8 patterns are a length and a scale each (a step a sixteenth .. a bar: TS_1 ..
 * TS_16); a scene picks one or none (patterns_t scene_mod: 0 none, "-"; 1..8). Its lanes are the pool's (lane_t): trk
 * LANE_MOD + the target's track (0..NALLTRK-1, or MODT_MST: the master's values, fx.h MS_*), pat the MOD pattern |
 * its shape (LANE_GLIDE: it moves to the next value, LANE_SHAPE how; else a step lane), param the target's TP_* (or MS_*), val[] a value a step
 * (LOCK_NONE none). Up to NMODL lanes a pattern, in the pool's order. seq.c plays them (mod_*) */
#define AUX_MOD NALLTRK
#define MOD_BIT NSEQT
#define LANE_MOD 0x40u
#define MODT_MST NALLTRK
#define LANE_GLIDE 0x80u
#define LANE_SHAPE 0x30u              /* a moving lane's shape (LANE_GLIDE set): LS_LINEAR + its two bits (a lane saved
                                       * before shapes: linear, its glide) */
enum { LS_STEP, LS_LINEAR, LS_EASE_IN, LS_EASE_OUT, LS_SMOOTH, NLS };   /* a MOD lane's shape between its values */
#define NMODL 8
typedef struct {
    uint8_t len;                      /* steps 1..64 */
    uint8_t scale;                    /* TS_1 .. TS_16 */
} modpat_t;
static inline int lane_is_mod(const lane_t *l) { return l->trk >= LANE_MOD && l->trk <= LANE_MOD + MODT_MST; }
static inline int lane_mod_tgt(const lane_t *l) { return l->trk - (int)LANE_MOD; }   /* its target's track (MODT_MST) */
static inline int lane_mod_pat(const lane_t *l) { return l->pat & 7; }
static inline int lane_glide(const lane_t *l) { return (l->pat & LANE_GLIDE) != 0; }   /* (any shape but step) */
static inline int lane_shape(const lane_t *l) { return lane_glide(l) ? LS_LINEAR + ((l->pat & LANE_SHAPE) >> 4) : LS_STEP; }
/* a shape over x 0..1 (its share of the way from one value to the next): ease in x^2, ease out 1 - (1 - x)^2, smooth
 * x^2 (3 - 2x), linear x */
static inline float lane_curve(int sh, float x)
{
    return sh == LS_EASE_IN ? x * x : sh == LS_EASE_OUT ? x * (2.0f - x) : sh == LS_SMOOTH ? x * x * (3.0f - 2.0f * x) : x;
}
static inline uint8_t lane_shape_bits(int sh)  /* a shape's bits in pat */
{
    return sh <= LS_STEP || sh >= NLS ? 0u : (uint8_t)(LANE_GLIDE | (unsigned)(sh - LS_LINEAR) << 4);
}

/* Per-track multi-mode generative music engine + global Garden Perform Desk (format 37; appended to patterns_t so
 * older stores load cleanly by prefix and default to GEN_OFF). */
enum { GEN_OFF, GEN_SEED, GEN_TURING, GEN_EUCLID, GEN_CONTOUR, NGEN_MODE };
enum { GR_KICK, GR_PERC, GR_BASS, GR_CHORD, GR_ARP, GR_LEAD, GR_PAD, NGEN_ROLE };
enum { GP_AAAB, GP_ABAC, GP_CALL, GP_LINEAR, NGEN_PHRASE };
enum { GC_RISE, GC_FALL, GC_ARCH, GC_PEND, GC_STAB, GC_CALL, NGEN_CONTOUR };
enum { GT_OFF, GT_CUT, GT_DECAY, GT_TIMBRE, GT_SHAPER, GT_PAN, GT_ALL, NGEN_TIMBRE };
enum { GM_STEP, GM_SMOOTH, GM_BAR, GM_ACCENT, NGEN_MOTION };
enum { HP_MANUAL, HP_POP, HP_MINOR, HP_DORIAN, HP_NEOSOUL, HP_LYDIAN, HP_ACID, HP_AMBIENT, HP_JAZZ, NPROG };
enum { GST_ANY, GST_HOUSE, GST_TECHNO, GST_ACID, GST_AMBIENT, GST_DNB, GST_SYNTHWAVE, GST_LOFI, GST_IDM, NGEN_STYLE };
enum { GCMD_NONE, GCMD_RESEED, GCMD_ANCHOR, GCMD_SNAPBACK, GCMD_REINIT };

extern const char *const GEN_MODE_N[NGEN_MODE];
extern const char *const GEN_ROLE_N[NGEN_ROLE];
extern const char *const GEN_PHRASE_N[NGEN_PHRASE];
extern const char *const GEN_CONTOUR_N[NGEN_CONTOUR];
extern const char *const GEN_TIMBRE_N[NGEN_TIMBRE];
extern const char *const GEN_MOTION_N[NGEN_MOTION];
extern const char *const GEN_PROG_N[NPROG];
extern const char *const GEN_PRATE_N[4];
extern const char *const GEN_STYLE_N[NGEN_STYLE];

typedef struct {
    uint8_t mode;                     /* GEN_* */
    uint8_t p1;                       /* Seed: role; Turing: len (2..32); Euclid: hits (0..32); Contour: shape */
    uint8_t p2;                       /* Seed: density (0..100); Turing: mutate (0..127, 64=lock); Euclid: steps (1..32); Contour: density */
    uint8_t p3;                       /* Seed: phrase; Turing: range (1..3); Euclid: rotate (0..31); Contour: gravity (0..100) */
    uint8_t p4;                       /* Seed: unused(seed used); Turing: gravity (0..100); Euclid: drift (0..3); Contour: syncop (0..100) */
    uint8_t seed;                     /* 0..127 musical seed */
    uint8_t timbre;                   /* GT_* live timbre lock overlay */
    uint8_t tamt;                     /* 0..127 timbre lock depth */
    uint8_t trate;                    /* GM_* timbre lock motion */
    uint8_t accent;                   /* 0..127 velocity dynamics & humanize */
    uint8_t oct;                      /* 0..4 (-2..+2 oct, default 2) */
    uint8_t rsv[5];
} gen_trk_t;                          /* 16 bytes */

typedef struct {
    gen_trk_t trk[NTRK];              /* 128 bytes */
    uint8_t energy;                   /* Garden Macro 1: 0..127 (64 = neutral) */
    uint8_t evolve;                   /* Garden Macro 2: 0..127 (0 = freeze, 64 = normal) */
    uint8_t prog;                     /* Garden Macro 3: HP_* Auto-Progression Conductor */
    uint8_t bloom;                    /* Garden Macro 4: 0..127 live tension/release macro */
    uint8_t prog_rate;                /* 0=1 bar, 1=2 bars, 2=4 bars, 3=8 bars */
    uint8_t style;                    /* GST_* generative scene/song style */
    uint8_t rsv[10];
} gen_store_t;                        /* 144 bytes */

void gen_store_init(gen_store_t *g);
void gen_trk_defaults(gen_trk_t *g, int trk, int mode);

/* Chord Studio, Split Keyboard & Hold-to-Embellish + MIDI Glitch Lab (format 38; appended after gen). */
enum { CS_OFF, CS_MEL, CS_ARP, CS_FULL, NCS_MODE };
enum { CB_TRAP, CB_EMO, CB_NEOSOUL, CB_LIQUID, CB_HYPERPOP, CB_METAL, CB_GOSPEL, CB_ANIME,
       CB_LOFI, CB_SYNTHWAVE, CB_HOUSE, CB_CINEMATIC, CB_DREAMPOP, CB_RNB, CB_ACID, CB_POPPUNK, NCBANK };
enum { CC_TRIAD, CC_7TH, CC_9TH, CC_OPEN, CC_DROP2, NCCOMPLEX };
enum { CP_BLOCK, CP_STRUM, CP_HARP_UP, CP_HARP_DN, CP_PIANO, CP_HOUSE, CP_EMO, CP_TRAP, NCPERFORM };
enum { CN_SLASH, CN_CHOP, NCNBR };
enum { CR_1BAR, CR_2BAR, CR_PUSH16, CR_332, CR_TURN, CR_STAB, CR_EMO, CR_SWELL, NCRHYTHM };
enum { CT_BANK, CT_DARK, CT_ANTHEM, CT_NEOSOUL, CT_EMO, CT_PHRYG, CT_RAVE, CT_CINE, NCTYPE };
enum { CM_COLOR = 1u << 0, CM_SUS = 1u << 1, CM_INVERT = 1u << 2, CM_BORROW = 1u << 3, CM_STRUM = 1u << 4 };
enum { RM_TRILL = 1u << 0, RM_HARM = 1u << 1, RM_OCT = 1u << 2, RM_SURGE = 1u << 3, RM_FLIP = 1u << 4, RM_SCOOP = 1u << 5 };

enum { GLM_THROW, GLM_LAB, NGLM };
enum { GLT_ALL, GLT_DRUMS, GLT_MEL, GLT_T1, GLT_T2, GLT_T3, GLT_T4, GLT_T5, GLT_T6, GLT_T7, GLT_T8, NGLT };
/* 12 Time Glitches (left octave F3..E4: 7 white + 5 black) & 12 Stackable Modifiers (right octave F4..E5) */
enum { GL_STUT8, GL_STUT16, GL_RATCH32, GL_BUZZ64, GL_ACCEL, GL_REV, GL_STOP,
       GL_TRIP16, GL_DECEL, GL_GATE, GL_SCATTER, GL_LOOP4, NGL_TIME };
enum { GM_PITCH_UP, GM_PITCH_DN, GM_TAPE, GM_ECHO, GM_SWELL, GM_BUILD, GM_JUMBLE,
       GM_OCT, GM_CHOP, GM_RING, GM_WARBLE, GM_PAN, NGL_MOD };
#define GLITCH_NOTE_BASE 33u          /* THROW step note 33..44 = GL_*, 45..56 = GM_* (up to 4 stacked per step!) */

extern const char *const CS_MODE_N[NCS_MODE];
extern const char *const CBANK_N[NCBANK];
extern const char *const CCOMPLEX_N[NCCOMPLEX];
extern const char *const CPERFORM_N[NCPERFORM];
extern const char *const CNBR_N[NCNBR];
extern const char *const CRHYTHM_N[NCRHYTHM];
extern const char *const CTYPE_N[NCTYPE];
extern const char *const GLM_N[NGLM];
extern const char *const GLT_N[NGLT];
extern const char *const GL_TIME_N[NGL_TIME];
extern const char *const GL_MOD_N[NGL_MOD];

typedef struct {
    uint8_t on;                       /* CS_* split/chord studio mode */
    uint8_t bank;                     /* CB_* 0..15 curated chord progression preset */
    uint8_t complex;                  /* CC_* triad / 7th / 9th / open / drop-2 */
    uint8_t perform;                  /* CP_* live clocked articulation */
    uint8_t vlead;                    /* 0 = root position, 1 = smooth voice-leading lock */
    uint8_t l_nbr;                    /* CN_* left neighbor white key: slash bass or rhythm chop */
    uint8_t ch_trk;                   /* 0..7 chord target track (left hand) */
    uint8_t mel_trk;                  /* 0..7 melody/arp target track (right hand) */
    uint8_t brain_lock;               /* 1 = left hand steers Conductor (AUX_BRAIN) in real time */
    uint8_t gravity;                  /* 0..100 right-hand chord-tone gravity % */
    uint8_t r_arp_spd;                /* 0=1/8, 1=1/16, 2=1/16T, 3=1/32 */
    uint8_t r_arp_pat;                /* 0=up, 1=down, 2=updn, 3=converge, 4=random, 5=synco */
    uint8_t latch;                    /* 1 = left-hand chord latches for one-handed play */
    uint8_t oct;                      /* 0..4 chord base octave (default 2 = C3) */
    uint8_t prog_rhythm;              /* CR_* harmonic rhythm / timing pattern (0..7) */
    uint8_t prog_type;                /* CT_* chord progression / cadence generator style (0..7) */
    uint8_t prog_bars;                /* 0=2 bars, 1=4 bars, 2=8 bars */
    uint8_t prog_spice;               /* 0..127 modal borrowing, slash bass, color extensions */
    uint8_t prog_seed;                /* 0..127 deterministic progression seed */
    uint8_t rsv[5];
} chord_cfg_t;                        /* 24 bytes */

typedef struct {
    uint8_t mode;                     /* GLM_THROW or GLM_LAB */
    uint8_t target;                   /* GLT_* target scope (ALL, DRUMS, MEL, T1..T8) */
    uint8_t intensity;                /* 0..127 pitch staircase / scatter / gate depth */
    uint8_t latch;                    /* 1 = glitch keys latch */
    uint8_t gate_pat;                 /* 0..7 trance-gate rhythmic pattern */
    uint8_t stair_mode;               /* 0 = scale steps, 1 = semitones, 2 = fifths */
    uint8_t bus_flavor;               /* fx.h MB_* Boutique Master Bus flavor (0..3) */
    uint8_t bus_ab;                   /* 1 = B (active), 0 = A (clean bypass) */
    uint8_t rsv[8];
} glitch_cfg_t;                       /* 16 bytes */

void chord_cfg_init(chord_cfg_t *c);
void glitch_cfg_init(glitch_cfg_t *g);

/* the whole pattern store: the project's (in the pool) */
typedef struct {
    tpat_t pat[NSEQT][NPATT];
    wvpat_t weave[NPATT];             /* the WEAVE track's patterns */
    lane_t lane[NLANE];
    scene_t scene[NSCENE];
    song_t song;
    hit_t hit[NHIT];                  /* the kits' hit settings (format 18 on; an older store: none) */
    modpat_t mod[NPATT];              /* the MOD track's patterns (format 32 on; an older store: empty, 16 steps) */
    uint8_t scene_mod[NSCENE];        /* each scene's MOD pattern + 1, 0 none ("-": a new scene's) */
    gen_store_t gen;                  /* per-track generative suite + Garden Perform Desk (format 37 on) */
    chord_cfg_t chord;                /* Chord Studio, Split Keyboard & Hold-to-Embellish (format 38 on) */
    glitch_cfg_t glitch;              /* MIDI Glitch & Stutter-Edit Lab (format 38 on) */
} patterns_t;
void modpats_init(patterns_t *P);     /* the MOD track empty: 16 steps a sixteenth, no scene playing one */
/* a MOD pattern's lanes (up to NMODL, in the pool's order): their indexes into out, the count */
int mod_lanes(const lane_t *L, int pat, uint8_t *out);
int mod_lane_find(const lane_t *L, int pat, int tgt, int param);   /* -1 none */
/* a lane for target (tgt, param) on MOD pattern pat, of shape LS_*: -1 the pool full, -2 the pattern has NMODL already */
int mod_lane_add(lane_t *L, int pat, int tgt, int param, int shape);
/* MOD lane k to another target (its pattern, kind, steps and values kept: the caller clamps them), in its place: the
 * interrupt sees the slot go and come back as a new generation (the old target let go, as a lane removed). -1: its
 * pattern already has a lane on that target */
int mod_lane_retarget(lane_t *L, int k, int tgt, int param);

void pattern_init(tpat_t *p);         /* empty, 16 steps, scale 1, no groove, note length half a step */
void patterns_init(patterns_t *P);    /* everything empty, scene 1 used with pattern 1 on every track */
/* lanes */
int lane_find(const lane_t *L, int trk, int pat, int param);     /* lane index, -1 */
int lane_alloc(lane_t *L, int trk, int pat, int param);          /* -1 = full */
void lane_clear(lane_t *L, int k);
int lane_count(const lane_t *L);
int step_has_lock(const lane_t *L, int trk, int pat, int step);
void step_clear_locks(lane_t *L, int trk, int pat, int step);
int step_tune(const lane_t *L, int trk, int pat, int step);       /* a drum step's note: semitones, 0 = none */
int step_tune_own(const lane_t *L, int trk, int pat, int step, int sound);   /* sound's own: TUNE_0-based, LOCK_NONE none */
int step_vel(const lane_t *L, int trk, int pat, int step, int sound);   /* a kit step's sound's own velocity, 0 = none */
/* a kit step's sound (0..10)'s own hit settings, 0 = none (it plays by the step's) */
const hit_t *step_hit(const patterns_t *P, int trk, int pat, int step, int sound);
uint16_t lane_pool_get(const lane_t *L, int trk, int pat);              /* a random pattern's pool mask, 0 none */
int lane_pool_set(lane_t *L, int trk, int pat, uint16_t mask);          /* -1 = no lane free */
void lane_pool_free(lane_t *L, int trk);
extern volatile uint16_t lane_epoch;     /* bumped when a lane is allocated or freed (the ISR's pool cache) */
void pattern_clear_locks(lane_t *L, int trk, int pat);   /* (not the kit tune lane: that is notes) */
void cond_ab(int k, int *a, int *b);  /* COND_AB + k -> A:B */
/* a weave: pattern a (the track's) crossed with b (WITH). weave_step: the step the weave plays at pos, the track's
 * steps since it started (each pattern loops by its own length): WV_BARS the bars in turn (a's, b's, ...), WV_STEPS
 * the steps in turn, WV_RHYTHM a's steps with b's notes in their order, cycled, WV_NOTES b's steps with a's notes.
 * The sequencer plays it live; KEEP AS PATTERN writes it */
enum { WV_BARS, WV_STEPS, WV_RHYTHM, WV_NOTES, NWV };
enum { WK_MEL, WK_KIT, WK_FX };       /* a track's kind of steps: notes (synths, the conductor), a kit's sounds, throws */
/* ak / bk: a's and b's kinds; notes cross between them (pattern.c notes_cross: a kit's sounds as a pentatonic ladder
 * from C3, notes as sounds by note mod 11, throws only with throws) */
void weave_step(const tpat_t *a, int ak, const tpat_t *b, int bk, int rule, uint32_t pos, step_t *out);
/* the weave written whole into out (KEEP AS PATTERN): a's settings, the longer one's length (by bars: two bars at
 * least), each step weave_step's from the start */
void pattern_woven(tpat_t *out, const tpat_t *a, int ak, const tpat_t *b, int bk, int rule);
