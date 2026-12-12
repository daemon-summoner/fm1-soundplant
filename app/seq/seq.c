/* SPDX-License-Identifier: MPL-2.0 */
/* SoundPlant sequencer; see seq.h for the model.
 *
 * Time. Every timer is a count of samples left in Q8 (a 24.8 fixed point: the fraction keeps the
 * tempo exact across steps, X0X's trick), counted down by seq_advance and due when under SEQ_DUE. NEVER
 * means no event. The sixteenth timer is the master: it drives the metronome, the count-in, the bar
 * (scene cues, the song) and the punch fills; the tracks run their own step timers from the same
 * tempo, so they stay in phase with it. A track's step fires on its grid plus an offset (the groove
 * and the step's nudge); the offset is folded into the time to the next step, as X0X folds swing,
 * so no event needs a look-ahead.
 *
 * Keys. The main loop's keys (seq_key and friends, the punch keys too) go into a small ring and are
 * played inside the interrupt at the next seq_advance, so the players, the brain, the punch state
 * and the recording all run in one context and the sink is only ever called from the interrupt.
 *
 * Components. A step's two components both run; the three skips gate the trigger, the step's locks or
 * the step's other component by the pass count. The step's condition (a chance, A:B) and its skip trigger
 * decide whether the step happens at all, its jump included; a jump back or stay starts a new pass. The components in force on a step are resolved once
 * when the step is reached (tr->act) and reused by its pulse repeats and ratchets.
 *
 * Locks. A lane's value at a step is sent before the step's notes; it lasts until the next step that plays
 * without a lock of its own on the lane, which gets the knob back (LOCK_NONE): a lock is its step's (and the
 * empty steps' after it). With shape > 0 the lane is a line instead: the value holds until the lane's next
 * locked step and moves toward it across the gap, flat for (100 - shape) % of the gap, then a straight line
 * (a pattern start does not restore the knob then). The knob gets its lane back too when the track leaves the
 * pattern, and when the transport stops.
 *
 * Grooves. The project's type (seq.groove_type) picks a timing table (ticks a sixteenth) and a
 * velocity table over the bar's sixteenths; a pattern's signed amount scales them (a negative amount
 * mirrors the timing: early instead of late, narrow instead of wide). The random types roll each hit
 * within their table's range.
 *
 * Throws (punch-in FX) that change the sequence run here (mute, stutter, repeat, echo, the fills, octave,
 * chop and ring); the engine gets the union of held and sequenced FX through the sink (and seq_punch_mask per
 * track) and does the rest (wobble, pan). */
#include "seq.h"

#define NEVER 0xFFFFFFFFu
/* due: an event fires when its timer is under SEQ_DUE, so the events of the next few samples fire together at the
 * first one's sample, up to SEQ_NEAR samples early (a timer's successor still counts from its exact time: the carry is
 * the whole remainder). One stretch for them all, not one each (the steps, the sixteenth and a note's off often fall a
 * sample or two apart: each stretch costs the render ~6 % of a block on the FM-1) */
#ifndef SEQ_NEAR
#define SEQ_NEAR 8u
#endif
#define SEQ_DUE (SEQ_NEAR << 8)
#define TAG_KEY 0x100u                /* live keys: TAG_KEY | note */
#define TAG_ARP 0x200u
#define TAG_PLAYER 0x300u             /* maestro / hold: TAG_PLAYER | note */
#define TAG_FILL 0x400u               /* punch fills: TAG_FILL | note */
#define TAG_STEP (1u << 16)            /* steps: TAG_STEP | step * 16 + note index + ratchet * 1024 */
#define FILL_VEL 100
static void gl_capture_note(seq_t *s, int t, int note, int vel);
static void gl_capture_drum(seq_t *s, int t, int sound, int vel);
static int gl_overrides_trk(const seq_t *s, int t);
static int gl_hits_trk(const seq_t *s, int t);
static void gl_update(seq_t *s, uint32_t k, const seq_sink_t *o);
#define RAMP_MAX 8                    /* lock lanes ramping at once, per track */
#define ECHO_DECAY 179                /* the echo loop's velocity each pass, Q8 (x 0.7) */

/* a track scale in half sixteenths: TS_HALF .. TS_16 */
static const uint8_t TS_HALVES[NTS] = {1, 2, 4, 6, 8, 10, 12, 16, 32};
static const uint8_t SC_VEL[9] = {4, 8, 16, 32, 64, 100, 112, 127, 0};
/* grooves: for each type a timing offset in ticks (PPS = 24 a sixteenth, late when positive) and a velocity
 * offset for each sixteenth of the bar (0-based: 0 = beat 1, 2 = its "and", 4 = beat 2 ...), at the full amount
 * (99). For the types in GROOVE_RND_T / GROOVE_RND_V the table entry is a range: the hit rolls a value in -x..x.
 * Swing at +50 puts the upbeats a quarter sixteenth late (the old swing 75 %); at +99 half a sixteenth. */
static const int8_t GROOVE_T[NGROOVE][16] = {
    {0, 12, 0, 12, 0, 12, 0, 12, 0, 12, 0, 12, 0, 12, 0, 12},     /* swing: every upbeat */
    {0, 6, 0, 4, 0, 6, 0, 4, 0, 6, 0, 4, 0, 6, 0, 4},             /* lilt: lighter */
    {0, 0, 8, 0, 0, 0, -4, 0, 0, 0, 8, 0, 0, 0, -4, 0},           /* weave: the "and" of 1 and 3 late, of 2 and 4 early */
    {0, 0, 0, 0, -2, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0},            /* stretch: 2 a touch early, 4 later: an uneven lean */
    {4, 6, 4, 6, 4, 6, 4, 6, 4, 6, 4, 6, 4, 6, 4, 6},             /* drunk: random, every beat */
    {2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3},             /* jitter: a subtle random wobble */
    {0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1},             /* accent: subtle off grid */
    {0, 1, 0, 1, 2, 1, 0, 1, 0, 1, 0, 1, 2, 1, 0, 1},             /* lazy: 2 and 4 laid back */
    {0, -2, 5, -2, 0, -2, 5, -2, 0, -2, 5, -2, 0, -2, 5, -2},     /* push pull: the "e" pushed, the "and" pulled */
    {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5},             /* sway: random push and pull */
    {0, 4, 0, 4, 0, 4, 0, 4, 0, 4, 0, 4, 0, 4, 0, 4},             /* swell: a subtle swing */
};
static const int8_t GROOVE_V[NGROOVE][16] = {
    {0},                                                          /* swing: velocity unchanged */
    {4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4},             /* lilt: variable */
    {0, 0, 6, 0, 0, 0, -6, 0, 0, 0, 6, 0, 0, 0, -6, 0},           /* weave: the late ones over, the early ones under */
    {0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0},           /* stretch: 2 and 4 louder */
    {20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20},   /* drunk: aggressive random */
    {24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24},   /* jitter: a wide random range */
    {20, -6, -6, -6, 10, -6, -6, -6, 20, -6, -6, -6, 10, -6, -6, -6},   /* accent: the key beats */
    {-10, -16, -10, -16, -10, -16, -10, -16, -10, -16, -10, -16, -10, -16, -10, -16},   /* lazy: low */
    {16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16},   /* push pull: high random variation */
    {8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8},             /* sway: some random variation */
    {-20, -7, 7, 20, -20, -7, 7, 20, -20, -7, 7, 20, -20, -7, 7, 20},   /* swell: ramps across the beat */
};
#define GROOVE_RND_T ((1u << GR_DRUNK) | (1u << GR_JITTER) | (1u << GR_SWAY))
#define GROOVE_RND_V ((1u << GR_LILT) | (1u << GR_DRUNK) | (1u << GR_JITTER) | (1u << GR_PUSHPULL) | (1u << GR_SWAY))
static const int8_t SIN32[32] = {0, 25, 49, 71, 90, 106, 117, 125, 127, 125, 117, 106, 90, 71, 49, 25,
                                 0, -25, -49, -71, -90, -106, -117, -125, -127, -125, -117, -106, -90, -71, -49, -25};
/* the arp's speeds: the period in sixteenths as NUM / DEN */
static const uint8_t ARP_NUM[NARPSPD] = {6, 4, 3, 8, 2, 3, 4, 1, 2, 1, 1, 1},
                     ARP_DEN[NARPSPD] = {1, 1, 1, 3, 1, 2, 3, 1, 3, 2, 3, 4};

const char *const PUNCH_NAME[NPUNCH] = {"mute", "stutter", "repeat", "echo", "build", "fm hold", "jumble",
                                        "warble", "pan", "octave", "chop", "ring"};
/* an octave's keys in chromatic order (F F# G G# A A# B C C# D D# E) to their effect */
static const uint8_t KEY2PX[12] = {PX_MUTE, PX_WARBLE, PX_STUTTER, PX_PAN, PX_REPEAT, PX_OCTAVE, PX_ECHO,
                                   PX_BUILD, PX_CHOP, PX_FLOOR, PX_RING, PX_JUMBLE};
const char *const BS_NAME[NBS] = {"major", "minor", "dorian", "mixolyd", "lydian", "phrygian", "harm min",
                                  "penta", "penta min", "chrom"};
const uint16_t BRAIN_SCALE[NBS] = {
    0x0AB5, /* major      C D E F G A B  */
    0x05AD, /* minor      C D Eb F G Ab Bb */
    0x06AD, /* dorian     C D Eb F G A Bb */
    0x06B5, /* mixolydian C D E F G A Bb */
    0x0AD5, /* lydian     C D E F# G A B */
    0x05AB, /* phrygian   C Db Eb F G Ab Bb */
    0x09AD, /* harm minor C D Eb F G Ab B */
    0x0295, /* penta      C D E G A */
    0x04A9, /* penta min  C Eb F G Bb */
    0x0FFF, /* chromatic */
};

int punch_of_key(int key)
{
    if (key < 0 || key >= 24)
        return -1;
    return KEY2PX[key % 12] + (key >= 12 ? PX_MEL : 0);
}

int punch_key_of(int fx)
{
    int k;
    if (!PX_VALID(fx))
        return -1;
    for (k = 0; k < 12; k++)
        if (KEY2PX[k] == (fx & 15))
            return k + (fx >= PX_MEL ? 12 : 0);
    return -1;
}

/* ------------------------------------------------------------- scales --- */
static int mask_len(uint16_t m)
{
    int n = 0;
    while (m) {
        n += m & 1u;
        m >>= 1;
    }
    return n;
}

static int floor_div(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
/* a division by 12 out of line (the scales', every few notes): a compiler that makes it a 64-bit multiply (the open
 * pi32v2 LLVM does; JieLi's divides) must not inline that among 16-bit loads (the scale masks): felucca-bsp
 * docs/CPU.md, a register now and then a bit off */
static __attribute__((noinline)) int mod12(int x) { return (x % 12 + 12) % 12; }
static __attribute__((noinline)) int fdiv12(int x) { return floor_div(x, 12); }

/* the note's degree (octave * scale length + index) from the key's tonic, snapping a note outside the
 * scale to the nearest scale note (ties go down) */
static int note_to_deg(int note, int key, uint16_t mask)
{
    int pc = mod12(note - key), d, idx = 0, i, oct;
    if (!(mask >> pc & 1u)) {
        for (d = 1; d < 12; d++) {
            if (mask >> mod12(pc - d) & 1u) {
                note -= d;
                break;
            }
            if (mask >> mod12(pc + d) & 1u) {
                note += d;
                break;
            }
        }
        pc = mod12(note - key);
    }
    for (i = 0; i < pc; i++)
        idx += mask >> i & 1u;
    oct = fdiv12(note - key);
    return oct * mask_len(mask) + idx;
}

static int deg_to_note(int deg, int key, uint16_t mask)
{
    int len = mask_len(mask), oct = floor_div(deg, len), idx = deg - oct * len, pc = 0, i;
    for (i = 0; i < 12; i++)
        if (mask >> i & 1u) {
            if (idx == 0) {
                pc = i;
                break;
            }
            idx--;
        }
    return key + oct * 12 + pc;
}

static int clamp_note(int n) { return n < 0 ? 0 : n > 127 ? 127 : n; }
static uint16_t scale_mask(int scale) { return BRAIN_SCALE[scale >= 0 && scale < NBS ? scale : BS_CHROMATIC]; }
static int in_scale(int note, int key, uint16_t mask) { return mask >> mod12(note - key) & 1u; }

int scale_step(int note, int key, int scale, int steps)
{
    uint16_t mask = scale_mask(scale);
    key = mod12(key);
    return clamp_note(deg_to_note(note_to_deg(note, key, mask) + steps, key, mask));
}

int scale_snap(int note, int key, int scale) { return scale_step(note, key, scale, 0); }

int brain_shift(int note, int key, int scale, int degree, int mode, int snap)
{
    uint16_t mask;
    int d0;
    if (mode == 0)
        return note;
    if (mode == 1) {                          /* diatonic: by the scale's steps. A note off the scale keeps its
                                               * distance from its scale note (C# in C major, +1: D#), so what is
                                               * played is what sounds at degree 0; the conductor's SNAP puts it in the
                                               * scale instead (C# -> C, +1: D; issue #49) */
        int in = scale_snap(note, key, scale);
        return snap ? scale_step(in, key, scale, degree) : clamp_note(scale_step(in, key, scale, degree) + note - in);
    }
    if (degree == 0)
        return note;
    mask = scale_mask(scale);
    key = mod12(key);
    d0 = note_to_deg(60 + key, key, mask);    /* transpose only: the degree's distance from the tonic, in semitones */
    return clamp_note(note + deg_to_note(d0 + degree, key, mask) - deg_to_note(d0, key, mask));
}

/* ------------------------------------------------------------ helpers --- */
static uint32_t rng_next(uint32_t *r)
{
    uint32_t x = *r ? *r : 1;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *r = x;
}

static void midi(const seq_sink_t *o, uint8_t st, uint8_t d1, uint8_t d2)
{
    if (o->midi)
        o->midi(o->ctx, st, d1, d2);
}

static tpat_t *tpat(const seq_t *s, int t) { return &s->P->pat[t][s->ppat[t] < NPATT ? s->ppat[t] : 0]; }
static int pat_len(const tpat_t *p) { return tp_len(p) < 1 ? 1 : tp_len(p) > NSTEP ? NSTEP : tp_len(p); }
/* the pattern's loop (a crop of it: pat_loop): its steps, and the one after p (wrapping at the loop's end) */
static int loop_len(const tpat_t *p)
{
    int f, e;
    pat_loop(p, &f, &e);
    return e - f;
}
static int loop_after(const tpat_t *p, int pos, int *wrapped)
{
    int f, e, n = pos + 1;
    pat_loop(p, &f, &e);
    if (n >= e || n < f) {
        n = f;
        if (wrapped)
            *wrapped = 1;
    }
    return n;
}
static int loop_before(const tpat_t *p, int pos)   /* the step before pos in the loop (wrapping at its start) */
{
    int f, e;
    pat_loop(p, &f, &e);
    return pos <= f || pos >= e ? e - 1 : pos - 1;
}
static int loop_from(const tpat_t *p)
{
    int f, e;
    pat_loop(p, &f, &e);
    return f;
}
static int step_kind(const seq_t *s, int t) { return t == AUX_PUNCH ? WK_FX : t < NTRK && s->par[t][TP_ENGINE] == EG_DRUMLINE ? WK_KIT : WK_MEL; }
/* the step the track plays at p: its own, or (weaving) its pattern crossed with the one it weaves with */
static const step_t *weave_at(seq_t *s, int t, const tpat_t *tp, int p)
{
    seq_trk_t *tr = &s->t[t];
    int f = s->wv_from[t] - 1, wp = s->wv_pat[t] % NPATT;
    tr->wv_on = 0;
    if (!((s->wv_live | s->wv_rec | s->wv_always) >> t & 1u) || f < 0 || f >= NSEQT || (f == t && wp == s->ppat[t]))
        return pat_st(s->P, tp, p);
    tr->wv_on = 1;
    weave_step(s->P, tp, step_kind(s, t), &s->P->pat[f][wp], step_kind(s, f), s->wv_rule[t] % NWV,
               (uint32_t)tr->pass * (uint32_t)loop_len(tp) + (uint32_t)(p > loop_from(tp) ? p - loop_from(tp) : 0), &tr->wv_st);
    return &tr->wv_st;
}
static int is_drum(const seq_t *s, int t) { return t < NTRK && s->par[t][TP_ENGINE] == EG_DRUMLINE; }
static int is_slice(const seq_t *s, int t) { return t < NTRK && eg_is_slice(s->par[t]); }
static int is_smp(const seq_t *s, int t) { return t < NTRK && s->par[t][TP_ENGINE] == EG_FLORA && s->par[t][TP_E1] == FL_SAMPLE; }
/* a percussive track for the throws: the kit, or a synth track in the drums group (Play 2's GROUP; a slice track's
 * default: a break's parts). It plays notes (a slice track's pick slices) but takes the drums' throws: their octave
 * (the engine raises its pitch: a note moved would pick another slice), the drum fills (a slice track's on its own
 * slices: fill_slices) */
static int is_perc(const seq_t *s, int t)
{
    return is_drum(s, t) || (t < NTRK && (s->t[t].perc == 1 || (s->t[t].perc != 2 && is_slice(s, t))));
}
int seq_is_perc(const seq_t *s, int trk) { return is_perc(s, trk); }
static int ts_halves(const tpat_t *p) { return TS_HALVES[p->scale < NTS ? p->scale : TS_1]; }

float seq_tempo(const seq_t *s) { return s->ext ? s->ext_bpm : s->bpm; }

/* samples per sixteenth, Q8 */
static uint32_t six_q8(const seq_t *s)
{
    float bpm = seq_tempo(s), q;
    if (bpm < 20.0f)
        bpm = 20.0f;
    if (bpm > 300.0f)
        bpm = 300.0f;
    q = (float)SEQ_FS * 60.0f / bpm / 4.0f;
    return (uint32_t)(q * 256.0f);
}

uint32_t seq_step_q8(const seq_t *s, int trk)
{
    int sc = trk >= 0 && trk < NSEQT ? tpat(s, trk)->scale : TS_1;
    if (sc >= NTS)
        sc = TS_1;
    return six_q8(s) / 2u * TS_HALVES[sc];
}

int seq_bar_step(const seq_t *s) { return s->bar16 & 15; }

/* ----------------------------------------------------------- punch-in --- */
int punch_group_of(const seq_t *s, int trk) { return is_perc(s, trk) ? 0 : 1; }
static int grp_oct(const seq_t *s, int t) { return is_perc(s, t) ? 0 : PX_MEL; }

/* a punch-in effect in force on track t: sequenced ones reach the whole group, held ones the group or
 * the track they are aimed at */
static int fx_on(const seq_t *s, int t, int px)
{
    int bit;
    uint32_t b;
    if (t >= NTRK)
        return 0;
    bit = px + grp_oct(s, t);
    b = 1u << bit;
    if (s->punch_seq & b)
        return 1;
    if (!(s->punch_keys & b))
        return 0;
    return s->punch_tgt[bit] == 0xFF || s->punch_tgt[bit] == t;
}

uint32_t seq_punch_mask(const seq_t *s, int trk)
{
    uint32_t m = 0;
    int px;
    if (trk < 0 || trk >= NTRK)
        return 0;
    for (px = 0; px < NPUNCH; px++)
        if (fx_on(s, trk, px))
            m |= 1u << px;
    return m;
}

static int punch_muted(const seq_t *s, int t) { return fx_on(s, t, PX_MUTE); }

/* the sixteenth of the bar a step of track t falls on (its scale), or -1 between sixteenths */
static int step_six(const tpat_t *p, int step)
{
    int h = ts_halves(p) * step;
    return (h & 1) ? -1 : (h >> 1) & 15;
}

/* ------------------------------------------------------------- grooves --- */
static int groove_amount(const tpat_t *tp)
{
    int a = tp->groove;
    return a < -99 ? -99 : a > 99 ? 99 : a;
}

static int groove_roll(seq_t *s, int t, int range)   /* -range .. range */
{
    if (range <= 0)
        return 0;
    return (int)(rng_next(&s->t[t].rng) % (uint32_t)(2 * range + 1)) - range;
}

/* the step's timing offset, Q8: the groove's ticks on its sixteenth scaled by the pattern's amount, plus its nudge */
static int32_t step_off(seq_t *s, int t, int p, uint32_t L)
{
    const tpat_t *tp = tpat(s, t);
    const step_t *st = pat_st(s->P, tp, p);
    int32_t off = (int32_t)(L / PPS) * st->nudge;
    int six, amt, g = s->groove_type < NGROOVE ? s->groove_type : 0, tk;
    if (ts_halves(tp) == 1)
        off /= 2;                     /* a half-sixteenth step: a full nudge would swallow it */
    six = step_six(tp, p);
    amt = groove_amount(tp);
    if (six < 0 || !amt)
        return off;
    tk = GROOVE_T[g][six];
    if (GROOVE_RND_T >> g & 1u)
        tk = groove_roll(s, t, tk);
    off += (int32_t)(six_q8(s) / PPS) * tk * amt / 99;
    return off;
}

static int groove_vel(seq_t *s, int t, int p, int vel)
{
    const tpat_t *tp = tpat(s, t);
    int six = step_six(tp, p), amt = groove_amount(tp), g = s->groove_type < NGROOVE ? s->groove_type : 0, v;
    if (six >= 0 && amt) {
        v = GROOVE_V[g][six];
        if (GROOVE_RND_V >> g & 1u)
            v = groove_roll(s, t, v);
        vel += v * (amt < 0 ? -amt : amt) / 99;
    }
    return vel < 1 ? 1 : vel > 127 ? 127 : vel;
}

/* ------------------------------------------------------------ MIDI notes --- */
/* a note on out on the track's channel, with MIDI OUT on (NOTES and the track's; a MIDI track's always: its notes
 * sound nowhere else), unless a key from MIDI in (or its player) is playing it: s->quiet */
static void midi_off(seq_t *s, int t, int note, const seq_sink_t *o);
static void midi_on(seq_t *s, int t, int note, int vel, const seq_sink_t *o)
{
    uint32_t *w, b = 1u << (note & 31);
    int ch;
    if (t >= NTRK || s->quiet ||
        (s->par[t][TP_ENGINE] != EG_MIDI && (!s->send_notes || !(s->par[t][TP_CHAN] & 1u))))
        return;
    ch = tp_midi_ch(s->par[t], t);
    if (ch != s->player[t].sent_ch) {            /* another channel now: what is still on ends on the old one */
        for (int i = 0; i < 128; i++)
            midi_off(s, t, i, o);
        s->player[t].sent_ch = (uint8_t)ch;
    }
    for (int i = 0; i < SEQ_PENDING; i++) {      /* the same note's off pending: it no longer ends the new one */
        seq_off_t *e = &s->t[t].off[i];
        if (e->used && e->kind == OFF_NOTE && e->note == note)
            e->note = 0;                         /* (its off still ends the voice; no MIDI off from it) */
    }
    w = &s->player[t].sent[note >> 5 & 3];
    if (*w & b)                                  /* still on out there (a key, a step, a ratchet): off first, so a
                                                  * receiver hears two notes and each on has its off */
        midi(o, (uint8_t)(0x80 | ch), (uint8_t)note, 0);
    *w |= b;
    midi(o, (uint8_t)(0x90 | ch), (uint8_t)note, (uint8_t)vel);
}

/* its off: if its on went out (whatever MIDI OUT says now: a receiver never keeps a note hanging) */
static void midi_off(seq_t *s, int t, int note, const seq_sink_t *o)
{
    uint32_t *w, b = 1u << (note & 31);
    if (t >= NTRK)
        return;
    w = &s->player[t].sent[note >> 5 & 3];
    if (*w & b) {
        *w &= ~b;
        midi(o, (uint8_t)(0x80 | s->player[t].sent_ch), (uint8_t)note, 0);
    }
}

/* --------------------------------------------------------- note offs --- */
static void fire_off(seq_t *s, int t, seq_off_t *e, const seq_sink_t *o)
{
    e->used = 0;
    s->t[t].off_mask &= (uint16_t)~(1u << (e - s->t[t].off));
    switch (e->kind) {
    case OFF_PUNCH:
        s->punch_seq &= ~(1u << e->tag);
        break;
    case OFF_GLITCH:
        s->gl.seq_mask &= ~(1u << e->tag);
        break;
    case OFF_DRUM:
        if (o->drum_off)
            o->drum_off(o->ctx, t, (int)e->note - 1);
        if (e->note >= 1 && e->note <= NDRUM)   /* its MIDI note ends with it (midi_off: if it went out) */
            midi_off(s, t, KIT_NOTE0 + e->note - 1, o);
        break;
    default:
        if (o->note_off)
            o->note_off(o->ctx, t, e->tag);
        if (e->note)
            midi_off(s, t, e->note, o);
        break;
    }
}

static void add_off(seq_t *s, int t, uint32_t tag, int kind, int note, uint32_t at_q8, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    seq_off_t *e = 0, *soon = 0;
    uint32_t m;
    for (m = tr->off_mask; m; m &= m - 1u) {   /* the pending ones (off_mask: their used flags) */
        seq_off_t *c = &tr->off[__builtin_ctz(m)];
        if (c->tag == tag && c->kind == kind) {   /* the same note again: its off moves */
            e = c;
            break;
        }
        if (!soon || c->off_at < soon->off_at)
            soon = c;
    }
    if (!e && (~(uint32_t)tr->off_mask & ((1u << SEQ_PENDING) - 1u)))   /* else the first free one */
        e = &tr->off[__builtin_ctz(~(uint32_t)tr->off_mask)];
    if (!e) {                         /* full: the soonest goes now */
        fire_off(s, t, soon, o);
        e = soon;
    }
    e->off_at = at_q8 < SEQ_DUE ? SEQ_DUE : at_q8;
    e->tag = tag;
    e->kind = (uint8_t)kind;
    e->note = (uint8_t)note;
    e->used = 1;
    tr->off_mask |= (uint16_t)(1u << (e - tr->off));
}

static void cancel_offs(seq_t *s, int t, const seq_sink_t *o)   /* everything pending goes off now */
{
    uint32_t m;
    while ((m = s->t[t].off_mask) != 0u)      /* (lowest first, as they were scanned) */
        fire_off(s, t, &s->t[t].off[__builtin_ctz(m)], o);
}

/* ----------------------------------------------------------- the brain --- */
static int brain_deg(const seq_t *s) { return (int8_t)s->brain_deg; }

static int low_note(const uint8_t *nt, int n)   /* the lowest of n notes (0s skipped), 0 none */
{
    int lo = 0;
    for (int i = 0; i < n; i++)
        if (nt[i] && (!lo || nt[i] < lo))
            lo = nt[i];
    return lo;
}
/* the track the conductor takes its chords from (FOLLOW), -1 none */
static int brain_src(const seq_t *s) { return s->brain_src >= 1 && s->brain_src <= NTRK ? s->brain_src - 1 : -1; }
/* a track follows: routed, and not the track the chords come from (it would move itself) */
static int brain_follows(const seq_t *s, int t) { return t < NTRK && s->par[t][TP_BRAIN] && t != brain_src(s); }

/* ------------------------------------------------------- the chord --- */
/* the active chord is up to SN notes packed in one word, ascending, 0 = none (seq.h brain_chord) */
static int chord_n(uint32_t w)
{
    int n = 0;
    for (int i = 0; i < SN; i++)
        n += (w >> (8 * i) & 0xFFu) != 0u;
    return n;
}
static uint32_t chord_word(const uint8_t *nt, int n)   /* ascending, no duplicates, packed (a write's whole value) */
{
    uint8_t t[SN];
    int m = 0, k = 0;
    uint32_t w = 0;
    for (int i = 0; i < n && m < SN; i++)
        if (nt[i])
            t[m++] = nt[i];
    for (int i = 1; i < m; i++) {
        uint8_t v = t[i];
        int j = i;
        while (j > 0 && t[j - 1] > v)
            t[j] = t[j - 1], j--;
        t[j] = v;
    }
    for (int i = 0; i < m; i++)
        if (!k || t[i] != t[k - 1])
            t[k++] = t[i];
    for (int i = 0; i < k; i++)
        w |= (uint32_t)t[i] << (8 * i);
    return w;
}
/* the chord a single root sets: the root and its third and fifth in the conductor's scale (a diatonic triad) */
static void brain_chord_of_root(seq_t *s, int root)
{
    uint8_t t[3];
    if (root < 1 || root > 127) {
        s->brain_chord = 0;
        return;
    }
    t[0] = (uint8_t)root;
    t[1] = (uint8_t)scale_step(root, s->brain_key, s->brain_scale, 2);
    t[2] = (uint8_t)scale_step(root, s->brain_key, s->brain_scale, 4);
    s->brain_chord = chord_word(t, 3);
}
/* the chord the conductor's own state implies (a scene stores no chord): the triad on its degree */
static void brain_chord_from_deg(seq_t *s)
{
    uint16_t mask = scale_mask(s->brain_scale < NBS ? s->brain_scale : BS_MAJOR);
    int key = s->brain_key % 12, base = note_to_deg(60 + key, key, mask);
    brain_chord_of_root(s, deg_to_note(base + brain_deg(s), key, mask));
}
/* the chord an event sets: 2..SN notes are the chord as played; one note is its diatonic triad */
static void brain_set_chord(seq_t *s, const uint8_t *nt, int n)
{
    int m = 0, root = 0;
    for (int i = 0; i < n && i < SN; i++)
        if (nt[i]) {
            if (!m)
                root = nt[i];
            m++;
        }
    if (!m)
        return;                          /* (a rest keeps the chord it heard: as the degree does) */
    if (m == 1)
        brain_chord_of_root(s, root);
    else
        s->brain_chord = chord_word(nt, n);
}

/* harmony: a note onto the active chord */
static int chord_snap(int note, uint32_t w)          /* the nearest tone, register kept, ties down */
{
    int best = note, bd = 128;
    for (int i = 0; i < SN; i++) {
        int t = (int)(w >> (8 * i) & 0xFFu), c;
        if (!t)
            continue;
        c = note - mod12(note - t);      /* the tone at or under the note */
        for (int k = 0; k < 2; k++, c += 12) {
            int d = c > note ? c - note : note - c;
            if (d < bd || (d == bd && c < best))
                best = c, bd = d;
        }
    }
    return clamp_note(best);
}
static int chord_deg(int note, uint32_t w, int key, int scale)   /* the scale's degree picks a chord tone */
{
    uint16_t mask = scale_mask(scale);
    int n = chord_n(w), len = mask_len(mask), idx, tone;
    if (n < 1)
        return note;
    if (len < 1)
        len = 1;
    idx = note_to_deg(note, key % 12, mask) % len;
    if (idx < 0)
        idx += len;
    tone = (int)(w >> (8 * (idx % n)) & 0xFFu);
    return clamp_note(tone + 12 * fdiv12(note - tone + 6));   /* the octave nearest the note */
}

/* a routed track's note through the brain (steps and live keys alike) */
static int brain_note(const seq_t *s, int t, int note)
{
    int mode = brain_follows(s, t) ? s->par[t][TP_BRAIN] : 0;
    if (!mode)
        return note;
    if (mode >= BM_HARMONY) {
        uint32_t w = s->brain_chord;                  /* (one read: a chord never changes halfway through) */
        if (w)
            return mode == BM_HARMONY ? chord_snap(note, w)
                                      : chord_deg(note, w, s->brain_key, s->brain_scale);
        mode = BM_DIATONIC;                           /* no chord yet: as before harmony */
    }
    return brain_shift(note, s->brain_key, s->brain_scale, brain_deg(s), mode, s->par[AUX_BRAIN][TP_BSNAP] & 1);
}

/* the degree a chord root sets: its distance in scale degrees from the tonic in middle C's octave */
static void brain_set_root(seq_t *s, int root)
{
    uint16_t mask = scale_mask(s->brain_scale < NBS ? s->brain_scale : BS_MAJOR);
    int d = note_to_deg(root, s->brain_key, mask) - note_to_deg(60 + s->brain_key, s->brain_key, mask);
    d = d < -64 ? -64 : d > 63 ? 63 : d;
    s->brain_deg = (uint8_t)(int8_t)d;
}

/* the root note the degree stands for (what pressing it on the conductor's keys sets): brain_set_root undone */
int seq_brain_root(const seq_t *s)
{
    uint16_t mask = scale_mask(s->brain_scale < NBS ? s->brain_scale : BS_MAJOR);
    int key = s->brain_key % 12;
    return deg_to_note(note_to_deg(60 + key, key, mask) + brain_deg(s), key, mask);
}

/* the degree a FOLLOW track's note sets: its place in the scale whatever its octave, the nearer way (in C major a
 * G is 4 down, an F 3 up), so a bass line moves the others as little as a chord would */
static void brain_set_near(seq_t *s, int root)
{
    uint16_t mask = scale_mask(s->brain_scale < NBS ? s->brain_scale : BS_MAJOR);
    int n = mask_len(mask), d = note_to_deg(root, s->brain_key, mask) - note_to_deg(60 + s->brain_key, s->brain_key, mask);
    if (n < 1)
        n = 7;
    d = ((d % n) + n) % n;
    if (d > n / 2)
        d -= n;
    s->brain_deg = (uint8_t)(int8_t)d;
}

/* the lowest SN keys of a held set (bit note), ascending: what a held chord plays */
static int held_notes(const uint32_t *phys, uint8_t *out)
{
    int n = 0;
    for (int w = 0; w < 4 && n < SN; w++)
        for (int i = 0; i < 32 && n < SN; i++)
            if (phys[w] >> i & 1u)
                out[n++] = (uint8_t)(w * 32 + i);
    return n;
}

/* an event that sets the chord from a root or from the notes played: the degree stays the lowest note's */
static void brain_set_root_notes(seq_t *s, const uint8_t *nt, int n)
{
    int lo = low_note(nt, n);
    if (!lo)
        return;
    brain_set_root(s, lo);
    brain_set_chord(s, nt, n);
}
static void brain_set_near_notes(seq_t *s, const uint8_t *nt, int n)
{
    int lo = low_note(nt, n);
    if (!lo)
        return;
    brain_set_near(s, lo);
    brain_set_chord(s, nt, n);
}

/* the BRAIN track's knobs: key / scale taken when they change (a scene may have set the sequencer's own); E1 the
 * FOLLOW track (0 off, 1..8: its notes set the chords), E4 the link track (0 off, 1..8) */
static void brain_follow_par(seq_t *s)
{
    const uint8_t *e = &s->par[AUX_BRAIN][TP_E1];
    uint16_t route = 0;
    int t;
    s->brain_src = e[0] <= NTRK ? e[0] : 0;
    s->brain_link = e[3] <= NTRK ? e[3] : 0;
    if (e[1] != s->brain_seen[1])
        s->brain_key = (uint8_t)(e[1] % 12);
    if (e[2] != s->brain_seen[2])
        s->brain_scale = e[2] < NBS ? e[2] : BS_MAJOR;
    if (e[1] != s->brain_seen[1] || e[2] != s->brain_seen[2] || !s->brain_chord)
        brain_chord_from_deg(s);              /* a key or scale change moves the harmony with it */
    for (t = 0; t < 4; t++)
        s->brain_seen[t] = e[t];
    for (t = 0; t < NTRK; t++)
        if (brain_follows(s, t) && !is_drum(s, t))
            route |= (uint16_t)(1u << t);
    s->brain_route = route;
}

/* the tonality component on a note (tv = the option 0..9; 0 and 1 are the brain's business, see fire_notes) */
static int tonal(seq_t *s, int t, int note, int tv)
{
    int key = s->brain_key, sc = s->brain_scale < NBS ? s->brain_scale : BS_MAJOR, n;
    uint16_t mask = scale_mask(sc);
    switch (tv) {
    case 2: return note + 12;                                           /* octave up */
    case 3: return in_scale(note + 7, key, mask) ? note + 7 : scale_snap(note + 7, key, sc);   /* fifth up */
    case 4:                                                             /* third up: 4 or 3 by the scale */
        if (in_scale(note + 4, key, mask))
            return note + 4;
        if (in_scale(note + 3, key, mask))
            return note + 3;
        return scale_snap(note + 4, key, sc);
    case 5: return note + 1;
    case 6: return note - 1;
    case 7: case 8: case 9:                                             /* quantize 33 / 66 / 100 % */
        n = tv == 9 ? 100 : tv == 8 ? 66 : 33;
        if ((int)(rng_next(&s->t[t].rng) % 100u) < n)
            return scale_snap(note, key, sc);
        return note;
    default: return note;
    }
}

/* ------------------------------------------------------------- emitting --- */
/* ALL NOTES OFF: every note still on out there ends (a key let go on a track that turned into a kit, an off the key
 * ring dropped: nothing else would end them) */
static void midi_flush(seq_t *s, const seq_sink_t *o)
{
    for (int t = 0; t < NTRK; t++)
        for (int w = 0; w < 4; w++)
            for (int i = 0; s->player[t].sent[w] && i < 32; i++)
                if (s->player[t].sent[w] >> i & 1u)
                    midi_off(s, t, w * 32 + i, o);
}

/* a note of a synth track with a scheduled off */
static void emit_note(seq_t *s, int t, int note, int vel, int glide_ms, uint32_t tag, uint32_t len_q8,
                      const seq_sink_t *o)
{
    gl_capture_note(s, t, note, vel);
    if (o->note_on)
        o->note_on(o->ctx, t, note, vel, glide_ms, tag);
    midi_on(s, t, note, vel, o);
    add_off(s, t, tag, OFF_NOTE, note, len_q8, o);
}

/* ---------------------------------------------------------------- random --- */
/* a track whose player is PL_RAND (its steps generate notes; seq.c rand_notes) */
static int rand_track(const seq_t *s, int t) { return t >= 0 && t < NTRK && !is_drum(s, t) && s->par[t][TP_PLAYER] % NPL == PL_RAND; }
/* streams of a step's draws: independent numbers from the same seed and step */
enum { ST_NOTE, ST_PITCH, ST_OCT, ST_TIME, ST_TIME2, ST_VEL, ST_VEL2, ST_GATE, ST_GATE2 };
static uint32_t st_hash(uint32_t x)              /* a 32-bit avalanche (splitmix's) */
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}
/* the phrase is a function of the seed and the generator step only: a frozen seed repeats exactly */
static uint32_t st_rand(uint32_t seed, uint8_t step, int stream)
{
    return st_hash(seed ^ st_hash((uint32_t)step * 0x9E3779B9u + (uint32_t)stream * 0x85EBCA6Bu));
}
/* a 0..100 chance (the knobs are 0..127: the same reading as PK_PCT's display) */
static int st_pct(int v) { return (v * 100 + 63) / 127; }
/* the pool a random track's pattern picks its pitches from (pattern.h LANE_POOL), cached by lane_epoch */
static uint16_t rand_pool(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    int pat = s->ppat[t] < NPATT ? s->ppat[t] : 0;
    if (tr->st_pool_lane != 0xFF && tr->st_pool_epoch == lane_epoch) {
        const lane_t *l = &s->P->lane[tr->st_pool_lane];
        if (l->used && l->param == LANE_POOL && l->trk == t && l->pat == pat)
            return (uint16_t)(l->val[0] | (uint16_t)(l->val[1] & 0x0Fu) << 8);
    }
    {
        int k = lane_find(s->P->lane, t, pat, LANE_POOL, 0);
        tr->st_pool_lane = (uint8_t)(k < 0 ? 0xFF : k);
        tr->st_pool_epoch = lane_epoch;
        return k < 0 ? 0u : lane_pool_get(s->P->lane, t, pat);
    }
}
/* a generator cycle ends: the phrase seeds move on, each at its knob's chance; 0 % keeps them, so it repeats */
static void rand_wrap(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    tr->st_cyc = 0;
    tr->st_cycle++;
    if (st_hash(tr->st_seed_pit + tr->st_cycle * 0x9E3779B9u) % 100u < (uint32_t)st_pct(s->par[t][TP_P2]))
        tr->st_seed_pit = st_hash(tr->st_seed_pit ^ 0xA5A5A5A5u ^ tr->st_cycle);
    if (st_hash(tr->st_seed_rh + tr->st_cycle * 0x85EBCA6Bu) % 100u < (uint32_t)st_pct(s->par[t][TP_P3]))
        tr->st_seed_rh = st_hash(tr->st_seed_rh ^ 0x5A5A5A5Au ^ tr->st_cycle);
}
/* the generator's step: begin is before the step fires, end after it (rests and mutes move it too) */
static void rand_begin(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    int len = s->par[t][TP_AP2];
    if (len < 1) len = 1;
    if (len > NSTEP) len = NSTEP;
    if (tr->st_cyc >= len)                    /* (the length may have been turned down while it played) */
        rand_wrap(s, t);
    tr->st_step = tr->st_cyc;
}
static void rand_end(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    int len = s->par[t][TP_AP2];
    if (len < 1) len = 1;
    if (len > NSTEP) len = NSTEP;
    if (++tr->st_cyc >= len)
        rand_wrap(s, t);
}
/* a random step's note: one pitch class from the pool, an octave in the range, the knobs' velocity and gate */
/* a step's note as it plays: its ramp, the step's tonality option tv (0 ignores the progression, 1 transposes only,
 * 2.. the brain then a move by the scale), the octave throw; a written note and a random step's the same way */
static int step_note(seq_t *s, int t, int note, int tv)
{
    const seq_trk_t *tr = &s->t[t];
    if (tr->ramp_deg)
        note = scale_step(note, s->brain_key, s->brain_scale, tr->ramp_deg);
    if (tv == 1)                      /* transpose only: chromatic by the brain's degree (a routed track) */
        note = brain_follows(s, t) ? brain_shift(note, s->brain_key, s->brain_scale, brain_deg(s), 2, 0) : note;
    else if (tv != 0)                 /* 0 = ignore the progression: this step sits out the brain */
        note = brain_note(s, t, note);
    if (tv >= 2)
        note = tonal(s, t, note, tv);
    if (fx_on(s, t, PX_OCTAVE) && !is_slice(s, t) && !is_perc(s, t))   /* (a slice track, a drums group track: the
                                                      * engine's pitch: up in the drums, a slice track down in the melodic) */
        note -= 12;
    return clamp_note(note);
}
static void rand_notes(seq_t *s, int t, const step_t *st, int p, int ratchet, int vel, uint32_t len_q8, int glide,
                       int tv, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    const uint8_t *par = s->par[t];
    int src = st->note[0] ? st->note[0] : 60, pc = -1, lo, oct, note;
    uint32_t tag;
    if (tr->st_cover) {                       /* a pulse's covered step: the note that fired stays */
        if (!tr->st_last_note)
            return;
        note = tr->st_last_note;
        vel = tr->st_last_vel;
        len_q8 = tr->st_last_len;
    } else {
        uint16_t pool = rand_pool(s, t);
        if (st_hash(tr->st_seed_rh + (uint32_t)tr->st_step * 0x9E3779B9u) % 100u >= (uint32_t)st_pct(par[TP_P1])) {
            tr->st_last_note = 0;             /* a rest: a pulse over it stays silent */
            return;
        }
        if (!pool)
            pool = 0x0FFFu;                   /* no pool picked: every pitch class */
        {
            int n = __builtin_popcount(pool & 0x0FFFu);
            uint32_t idx = st_rand(tr->st_seed_pit, tr->st_step, ST_PITCH) % (uint32_t)(n ? n : 1);
            for (int b = 0; b < 12; b++)
                if (pool >> b & 1u) {
                    if (!idx--) {
                        pc = b;
                        break;
                    }
                }
        }
        if (pc < 0)
            pc = src % 12;
        lo = rand_oct_lo(par[TP_P4]);
        oct = (int)(st_rand(tr->st_seed_pit, tr->st_step, ST_OCT) % (uint32_t)(lo + rand_oct_hi(par[TP_RUP]) + 1)) - lo;
        note = clamp_note((src / 12 + oct) * 12 + pc);   /* the slot's note sets the register (C4 for an implicit one) */
        note = step_note(s, t, note, tv);     /* the step's options, as a written note's */
        if (vel < 1)
            vel = 100;
        if (!len_q8)
            len_q8 = tr->step_q8 / 2u;
        if (st_rand(tr->st_seed_rh, tr->st_step, ST_VEL) % 100u < (uint32_t)st_pct(par[TP_AP3])) {
            vel = vel * (int)(50u + st_rand(tr->st_seed_rh, tr->st_step, ST_VEL2) % 101u) / 100;
            vel = vel < 1 ? 1 : vel > 127 ? 127 : vel;
        }
        if (st_rand(tr->st_seed_rh, tr->st_step, ST_GATE) % 100u < (uint32_t)st_pct(par[TP_AP4])) {
            len_q8 = len_q8 / 100u * (10u + st_rand(tr->st_seed_rh, tr->st_step, ST_GATE2) % 191u);
            if (!len_q8)
                len_q8 = 1;
        }
        if (!len_q8)
            len_q8 = 1;
        tr->st_last_note = (uint8_t)note;     /* a pulse's covered steps repeat these */
        tr->st_last_vel = (uint8_t)vel;
        tr->st_last_len = len_q8;
    }
    tag = TAG_STEP | (uint32_t)(p * 16 + ratchet * 1024);
    emit_note(s, t, note, vel, glide, tag, len_q8, o);
    tr->last_note[0] = (uint8_t)note;
    tr->last_step = (uint8_t)p;
    tr->last_vel = (uint8_t)vel;
    tr->last_glide = (uint8_t)(glide > 255 ? 255 : glide);
    if (!ratchet && t == brain_src(s))
        brain_set_near_notes(s, tr->last_note, 1);   /* a random FOLLOW source still sets the chords */
}

/* ----------------------------------------------------- generative suite --- */
/* Per-track multi-mode generative engine (Seed, Turing, Euclid, Contour), Timbre Gen overlay,
 * Kick-pocket interlocking, Auto-Progression Conductor, and 1-press Freeze/Bake. Pure integer math
 * at step rate: zero per-sample DSP overhead, zero double promotion. */

typedef struct {
    uint8_t note[SN];
    uint8_t nnote;
    uint16_t kit_m;
    uint8_t vel;
    uint8_t gate_q;    /* quarter steps (1..32) */
    uint8_t glide;     /* ms */
    uint8_t timbre_v;  /* 0..127 normalized curve value */
    uint8_t is_kick;
} gen_out_t;

/* Auto-Progression Conductor: 8 curated 4-chord progressions (scale degree 0..6, chord quality:
 * 0=diatonic triad, 1=diatonic 7th, 2=sus2/add9, 3=bVII/bVI chromatic modal borrowing) */
typedef struct { int8_t deg; uint8_t qual; } prog_step_t;
static const prog_step_t GEN_PROGS[NPROG][4] = {
    /* HP_MANUAL  */ {{0, 0}, {0, 0}, {0, 0}, {0, 0}},
    /* HP_POP     */ {{0, 0}, {4, 0}, {5, 0}, {3, 0}},       /* I - V - vi - IV */
    /* HP_MINOR   */ {{0, 0}, {5, 0}, {2, 0}, {6, 0}},       /* i - VI - III - VII */
    /* HP_DORIAN  */ {{0, 1}, {3, 0}, {4, 1}, {6, 0}},       /* i7 - IV - v7 - VII */
    /* HP_NEOSOUL */ {{1, 1}, {4, 1}, {0, 1}, {5, 1}},       /* ii7 - V7 - Imaj7 - vi7 */
    /* HP_LYDIAN  */ {{0, 1}, {1, 0}, {5, 1}, {4, 2}},       /* Imaj7 - II - vi7 - Vadd9 */
    /* HP_ACID    */ {{0, 0}, {0, 0}, {6, 0}, {5, 0}},       /* i - i - VII - VI */
    /* HP_AMBIENT */ {{0, 1}, {3, 1}, {5, 1}, {4, 2}},       /* Imaj7 - IVmaj7 - vi7 - Vadd9 */
    /* HP_JAZZ    */ {{1, 1}, {4, 1}, {0, 1}, {5, 1}},       /* ii7 - V7 - Imaj7 - vi7 */
};

static int gen_clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
/* Out-of-line integer div/mod avoids AC791x 64-bit multiply-beside-load errata inside gen_eval_step. */
static __attribute__((noinline)) uint32_t gen_mod(uint32_t x, uint32_t m) { return m ? x % m : 0u; }
static __attribute__((noinline)) int gen_div(int a, int b) { return b ? a / b : 0; }

static void gen_prog_apply(seq_t *s)
{
    int prog = s->P->gen.prog;
    if (prog <= HP_MANUAL || prog >= NPROG)
        return;
    const prog_step_t *ps = &GEN_PROGS[prog][s->prog_idx & 3];
    int sc = s->brain_scale < NBS ? s->brain_scale : BS_MAJOR;
    int key = s->brain_key % 12;
    uint16_t mask = scale_mask(sc);
    int base = note_to_deg(60 + key, key, mask) + ps->deg;
    int root = clamp_note(deg_to_note(base, key, mask));
    uint8_t ch[SN];
    int n = 3;
    s->brain_deg = (uint8_t)ps->deg;
    ch[0] = (uint8_t)root;
    if (ps->qual == 2) {
        ch[1] = (uint8_t)scale_step(root, key, sc, 1); /* 2nd / 9th */
        ch[2] = (uint8_t)scale_step(root, key, sc, 4); /* 5th */
        ch[3] = (uint8_t)scale_step(root, key, sc, 2); /* 3rd */
        n = 4;
    } else {
        ch[1] = (uint8_t)scale_step(root, key, sc, 2);
        ch[2] = (uint8_t)scale_step(root, key, sc, 4);
        if (ps->qual == 1) {
            ch[3] = (uint8_t)scale_step(root, key, sc, 6); /* 7th */
            n = 4;
        }
    }
    s->brain_chord = chord_word(ch, n);
}

static void gen_prog_bar(seq_t *s, int start)
{
    int prog = s->P->gen.prog;
    s->prog_seen = (uint8_t)prog;
    if (prog <= HP_MANUAL || prog >= NPROG)
        return;
    int bars = 1 << (s->P->gen.prog_rate & 3);
    if (start) {
        s->prog_bar = 0;
        s->prog_idx = 0;
        gen_prog_apply(s);
        return;
    }
    if (++s->prog_bar >= bars) {
        s->prog_bar = 0;
        s->prog_idx = (uint8_t)((s->prog_idx + 1u) & 3u);
        gen_prog_apply(s);
    }
}

/* Current active chord tones (3..4 MIDI notes, fallback to scale triad on tonic) */
static int gen_chord_tones(const seq_t *s, uint8_t *out)
{
    uint32_t w = s->brain_chord;
    int n = 0;
    for (int i = 0; i < SN; i++) {
        uint8_t v = (uint8_t)(w >> (8 * i) & 0xFFu);
        if (v)
            out[n++] = v;
    }
    if (!n) {
        int key = s->brain_key % 12, sc = s->brain_scale < NBS ? s->brain_scale : BS_MAJOR;
        int root = 60 + key;
        out[0] = (uint8_t)root;
        out[1] = (uint8_t)scale_step(root, key, sc, 2);
        out[2] = (uint8_t)scale_step(root, key, sc, 4);
        n = 3;
    }
    return n;
}

/* Place pitch class of `tone` nearest to `target` MIDI note */
static int gen_nearest_oct(int tone, int target)
{
    int pc = tone % 12;
    int c = (target / 12) * 12 + pc;
    if (c - target > 6)
        c -= 12;
    else if (target - c > 6)
        c += 12;
    return clamp_note(c);
}

/* Seed a Turing shift register deterministically from seed + track */
static void gen_turing_seed(seq_t *s, int t, uint8_t seed)
{
    uint32_t h = st_hash(((uint32_t)seed + 1u) * 0x9E3779B9u ^ ((uint32_t)t * 0x85EBCA6Bu) ^ 0x51A7F3C1u);
    uint32_t mask = 0;
    for (int i = 0; i < 32; i++) {
        uint32_t r = st_hash(h ^ (uint32_t)i * 0x27D4EB2Du);
        /* Musical initial gate density (~55%, anchored on step 0) */
        int on = (i == 0) || ((i & 3) == 0 && (r % 100u) < 75u) || ((r % 100u) < 48u);
        if (on)
            mask |= 1u << i;
        s->gen[t].sr_pitch[i] = (uint8_t)((r >> 16) & 127u);
    }
    s->gen[t].sr_gate = mask;
    s->gen[t].inited = 1;
    s->gen[t].inited_seed = seed;
}

/* Timbre Gen target parameter list for track t */
static int gen_timbre_params(const seq_t *s, int t, uint16_t *out)
{
    int tm = s->P->gen.trk[t].timbre;
    if (tm <= GT_OFF || tm >= NGEN_TIMBRE || is_drum(s, t))
        return 0;
    switch (tm) {
    case GT_CUT:    out[0] = TP_CUT; return 1;
    case GT_DECAY:  out[0] = TP_D; out[1] = TP_FD; return 2;
    case GT_TIMBRE: out[0] = TP_E3; return 1;
    case GT_SHAPER: out[0] = TP_KSYNC; return 1;
    case GT_PAN:    out[0] = TP_PAN; return 1;
    case GT_ALL:    out[0] = TP_CUT; out[1] = TP_E3; out[2] = TP_PAN; return 3;
    default: return 0;
    }
}

static void gen_release_timbre(seq_t *s, int t, const seq_sink_t *o)
{
    static const uint16_t ALL_P[6] = {TP_CUT, TP_D, TP_FD, TP_E3, TP_KSYNC, TP_PAN};
    uint8_t act = s->gen[t].t_active;
    if (!act)
        return;
    for (int i = 0; i < 6; i++)
        if ((act >> i) & 1u)
            if (o->lock)
                o->lock(o->ctx, t, ALL_P[i], LOCK_NONE);
    s->gen[t].t_active = 0;
}

static uint8_t gen_param_bit(uint16_t p)
{
    return p == TP_CUT ? 1u : p == TP_D ? 2u : p == TP_FD ? 4u : p == TP_E3 ? 8u : p == TP_KSYNC ? 16u : p == TP_PAN ? 32u : 0u;
}

static int gen_timbre_calc(const seq_t *s, int t, uint16_t param, int curve_v, int amt)
{
    int base = s->par[t][param];
    int span = (amt * 48) / 127;
    int delta = ((curve_v - 64) * span) / 64;
    if (param == TP_KSYNC) {
        /* Unipolar drive/wavefolder push */
        delta = (curve_v * amt) / 127;
        return gen_clampi(base + delta / 2, 0, 127);
    }
    return gen_clampi(base + delta, 0, 127);
}

/* Process main-loop generative commands atomically inside ISR */
static void gen_poll_cmds(seq_t *s, int t)
{
    uint8_t cmd = s->gen_cmd[t];
    if (!cmd)
        return;
    s->gen_cmd[t] = GCMD_NONE;
    gen_trk_t *g = &s->P->gen.trk[t];
    if (cmd == GCMD_RESEED) {
        g->seed = (uint8_t)((g->seed + 1u + (st_hash(s->rng ^ s->step_tick ^ (uint32_t)t) % 19u)) & 127u);
        gen_turing_seed(s, t, g->seed);
    } else if (cmd == GCMD_ANCHOR) {
        if (!s->gen[t].inited)
            gen_turing_seed(s, t, g->seed);
        s->gen[t].snap_gate = s->gen[t].sr_gate;
        for (int i = 0; i < 32; i++)
            s->gen[t].snap_pitch[i] = s->gen[t].sr_pitch[i];
        s->gen[t].snap_seed = g->seed;
        s->gen[t].snap_valid = 1;
    } else if (cmd == GCMD_SNAPBACK && s->gen[t].snap_valid) {
        s->gen[t].sr_gate = s->gen[t].snap_gate;
        for (int i = 0; i < 32; i++)
            s->gen[t].sr_pitch[i] = s->gen[t].snap_pitch[i];
        g->seed = s->gen[t].snap_seed;
        s->gen[t].inited = 1;
        s->gen[t].inited_seed = g->seed;
    } else if (cmd == GCMD_REINIT) {
        gen_turing_seed(s, t, g->seed);
    }
}

/* Core pure/stateful step generator for track t at step index `step_i` (0..255) and bar `bar_i`.
 * `mutate_ok` = 1 during live playback, 0 during deterministic Bake preview so Freeze matches live state! */
static void gen_eval_step(seq_t *s, int t, int step_i, int bar_i, int mutate_ok, gen_out_t *out)
{
    const gen_trk_t *g = &s->P->gen.trk[t];
    const int energy = s->P->gen.energy;
    const int evolve = s->P->gen.evolve;
    const int drum = is_drum(s, t);
    const int key = (int)gen_mod(s->brain_key, 12u);
    const int sc = s->brain_scale < NBS ? s->brain_scale : BS_MAJOR;
    const int oct_off = ((int)(g->oct <= 4 ? g->oct : 2) - 2) * 12;
    uint8_t ch[SN];
    int nch = gen_chord_tones(s, ch);
    int b16 = step_i & 15;

    for (int i = 0; i < SN; i++)
        out->note[i] = 0;
    out->nnote = 0;
    out->kit_m = 0;
    out->vel = 100;
    out->gate_q = 2; /* half step default */
    out->glide = 0;
    out->timbre_v = 64;
    out->is_kick = 0;

    if (g->mode == GEN_SEED) {
        /* Mode 1: 9-Genre Pocket-Aware Algorithmic Beat & Motif Engine
         * Unified 11-slot kit bits: 0=kick 1=snare 2=chat 3=ohat 4=clap 5=ltom 6=htom 7=rim 8=shaker 9=ride 10=bell/zap */
        typedef struct {
            uint16_t kick[4];    /* 4 core 16-step kick skeletons */
            uint16_t snare;      /* backbeat snare mask */
            uint16_t clap;       /* clap / layer mask */
            uint16_t ohat;       /* open-hat groove mask */
            uint16_t ghost;      /* ghost snare / perc pocket mask */
            uint16_t bass_m;     /* idiomatic bass rhythm mask */
            uint16_t chord_m;    /* idiomatic chord rhythm mask */
            uint8_t  hat_mode;   /* 0=8th+off 1=driving16 2=lofi-lazy 3=trap-roll 4=idm 5=atmo-sparse */
            uint8_t  fill_mode;  /* 0=house-clap 1=dnb-amen 2=lofi-ghost 3=trap-roll 4=80s-tom 5=idm-zap 6=atmo 7=hpop 8=chip */
        } gstyle_t;
        /* Index 0..8 corresponds to GST_HOUSE(1)..GST_CHIPTUNE(9) */
        static const gstyle_t GS[9] = {
            /* 0: HOUSE — 4-on-floor, offbeat open hat, 3-3-2 chords & pumping bass */
            {{0x1111u, 0x5111u, 0x9111u, 0x1151u}, 0x1010u, 0x1010u, 0x4444u, 0x8240u, 0x4449u, 0x4849u, 0, 0},
            /* 1: DNB — 2-step / Amen / Roller breakbeats, fast hats & gliding Reese bass */
            {{0x0401u, 0x0405u, 0x0441u, 0x0C01u}, 0x1010u, 0x0000u, 0x0040u, 0x8280u, 0x0401u, 0x0401u, 1, 1},
            /* 2: LOFI — dusty J Dilla / boom-bap pocket, lazy hats & lush anticipated chords */
            {{0x0481u, 0x4141u, 0x0409u, 0x4281u}, 0x1010u, 0x0000u, 0x4000u, 0x8200u, 0x0481u, 0x0441u, 2, 2},
            /* 3: TRAP — half-time beat-3 snare+clap, 16th hat roll bursts & kick-locked 808 */
            {{0x0441u, 0x4409u, 0x4841u, 0x0481u}, 0x0100u, 0x0100u, 0x0404u, 0x8020u, 0x4441u, 0x0101u, 3, 3},
            /* 4: SYNTHWAVE — driving 80s rock/disco kick, big snare, 8th chug bass & 80s tom fills */
            {{0x1111u, 0x4511u, 0x1141u, 0x5111u}, 0x1010u, 0x1000u, 0x4000u, 0x0000u, 0x5555u, 0x0101u, 1, 4},
            /* 5: IDM — asymmetrical glitch kicks, displaced snares & crystalline perc */
            {{0x0821u, 0x2209u, 0x4121u, 0x1241u}, 0x4810u, 0x0040u, 0x2080u, 0xA444u, 0x2849u, 0x0821u, 4, 5},
            /* 6: ATMO — sparse organic pulse, brushed rim & wide breathing space */
            {{0x0401u, 0x0001u, 0x0101u, 0x0041u}, 0x0000u, 0x0000u, 0x0000u, 0x1040u, 0x0001u, 0x0001u, 5, 6},
            /* 7: HYPERPOP — frantic metallic kicks, layered clap+bell, octave 808 jumps */
            {{0x0449u, 0x4451u, 0x0441u, 0x5449u}, 0x1010u, 0x1110u, 0x4404u, 0xA240u, 0x4449u, 0x4441u, 3, 7},
            /* 8: CHIPTUNE — upbeat arcade pulse kick, crisp noise snare, bouncy octave bass & 16th arps */
            {{0x1111u, 0x0509u, 0x4141u, 0x1149u}, 0x1010u, 0x0000u, 0x4040u, 0x8020u, 0x5555u, 0x1111u, 1, 8},
        };
        int st = s->P->gen.style;
        if (st <= GST_ANY || st >= NGEN_STYLE)
            st = 1 + (int)gen_mod(g->seed, (uint32_t)(NGEN_STYLE - 1));
        const gstyle_t *gs = &GS[st - 1];
        int pocket = gen_pocket_val(GEN_POCKET(s->P->gen)); /* 1..127 (64 = balanced) */
        int brk = (GEN_FLAGS(s->P->gen) & GEN_FL_BREAK) != 0;
        /* Live FILL NOW handshake: 1 = active through step 15 -> 2 on step 15 -> 0 at next bar beat 1 */
        if (mutate_ok && b16 == 0 && GEN_FILL(s->P->gen) == 2u)
            GEN_FILL(s->P->gen) = 0u;
        int fill_live = GEN_FILL(s->P->gen) != 0u;
        if (mutate_ok && b16 == 15 && GEN_FILL(s->P->gen) == 1u)
            GEN_FILL(s->P->gen) = 2u;

        int role = g->p1 < NGEN_ROLE ? g->p1 : GR_BASS;
        int dens = gen_clampi((int)g->p2 + (((energy - 64) * 55) >> 6), 5, 100);
        int phrase = g->p3 < NGEN_PHRASE ? g->p3 : GP_AAAB;
        int bar4 = bar_i & 3;
        int sub_bar = phrase == GP_AAAB ? (bar4 == 3 ? 3 : 0)
                    : phrase == GP_ABAC ? (bar4 == 0 || bar4 == 2 ? 0 : bar4)
                    : phrase == GP_CALL ? (bar4 & 1)
                    : bar4;
        int turnaround = fill_live || ((phrase == GP_AAAB || phrase == GP_ABAC) && bar4 == 3);
        uint32_t seed_h = ((uint32_t)g->seed + 1u) * 0x9E3779B9u ^ ((uint32_t)role * 0x85EBCA6Bu) ^
                          ((uint32_t)sub_bar * 0x27D4EB2Du) ^ ((uint32_t)st * 0x517CC1B7u);
        uint32_t r0 = st_hash(seed_h ^ (uint32_t)b16 * 0x165667B1u);
        uint32_t r1 = st_hash(r0 ^ 0xA5A55A5Au);
        if (phrase == GP_CALL && (bar4 & 1))
            dens = gen_div(dens * 72, 100);
        if (turnaround && b16 >= 12)
            dens = gen_clampi(dens + 22, 10, 100);

        out->timbre_v = (uint8_t)((r1 >> 8) & 127u);

        if (role == GR_KICK) {
            uint16_t kpat = gs->kick[(g->seed + (uint32_t)(sub_bar == 3 ? 1 : 0)) & 3u];
            int kbit = (kpat >> b16) & 1u;
            /* Live BREAK drops kick & heavy backbeat, leaving floating hats/shaker/rims for drop tension */
            int in_fill = fill_live ? (b16 >= 8) : (turnaround && b16 >= 12);
            int drop_kick = brk || (in_fill && gs->fill_mode != 0 && b16 >= 12);
            /* Extra syncopated kick when pocket > 76 and step isn't on backbeat */
            if (!kbit && !drop_kick && pocket > 76 && !((gs->snare >> b16) & 1u) && (b16 == 6 || b16 == 14 || b16 == 15))
                kbit = (int)gen_mod(r0, 100u) < ((pocket - 64) * 3) / 4;
            if (kbit && !drop_kick && (b16 == 0 || (int)gen_mod(r0, 100u) < gen_clampi(dens + 35, 35, 100))) {
                out->is_kick = 1;
                out->vel = (uint8_t)gen_clampi(((b16 & 3) == 0 ? 118 : 96) - gen_div((int)(r1 & 15u) * g->accent, 127), 44, 127);
                if (drum)
                    out->kit_m |= 1u << 0;
                else {
                    out->note[0] = (uint8_t)clamp_note(36 + oct_off);
                    out->nnote = 1;
                }
            }
            if (drum) {
                /* 1. Backbeat Snare & Clap (skipped during BREAK, except build on bar 4) */
                if (!brk) {
                    if (((gs->snare >> b16) & 1u) && dens >= 16)
                        out->kit_m |= 1u << 1;
                    if (((gs->clap >> b16) & 1u) && dens >= 28 && (st != GST_HOUSE || (bar4 & 1) || pocket >= 48))
                        out->kit_m |= 1u << 4;
                }
                /* 2. Pocket Ghost Snares / Rim / Shaker / Metallic Accents */
                if (((gs->ghost >> b16) & 1u) && pocket >= 36 && (int)gen_mod(r0 >> 8, 100u) < gen_clampi(pocket + 12, 20, 96)) {
                    if (st == GST_ATMO)
                        out->kit_m |= (uint16_t)(1u << ((b16 & 4) ? 7 : 10)); /* organic rim / chime */
                    else if (st == GST_HYPERPOP)
                        out->kit_m |= (uint16_t)(1u << ((r1 & 1u) ? 10 : 7)); /* metallic clang / rim */
                    else if (st == GST_IDM)
                        out->kit_m |= (uint16_t)(1u << (7 + (int)gen_mod(r1 >> 6, 4u))); /* rim/noise/cym/zap */
                    else if (st == GST_DNB || st == GST_LOFI)
                        out->kit_m |= (uint16_t)(1u << ((r1 & 3u) == 0u ? 7 : 1)); /* ghost snare / rim */
                    else
                        out->kit_m |= (uint16_t)(1u << ((r1 & 1u) ? 8 : 7)); /* shaker / rim */
                }
                /* 3. Genre-Idiomatic Hi-Hat & Top Percussion Engine */
                if (gs->hat_mode == 0) { /* HOUSE: offbeat open hat + crisp 16th closed hat + shaker */
                    if (((gs->ohat >> b16) & 1u) && dens >= 24)
                        out->kit_m |= 1u << 3;
                    else if ((b16 & 1) == 0 && dens >= 32)
                        out->kit_m |= 1u << 2;
                    else if ((b16 & 1) && pocket >= 52 && (int)gen_mod(r0 >> 12, 100u) < pocket + 15)
                        out->kit_m |= (uint16_t)(1u << ((r1 & 3u) == 0u ? 8 : 2));
                    if (dens >= 78 && (b16 & 3) == 2 && (bar4 & 1))
                        out->kit_m |= 1u << 9; /* house ride lift */
                } else if (gs->hat_mode == 1) { /* DNB / SYNTHWAVE / CHIPTUNE: driving 8th/16th hats */
                    if (((gs->ohat >> b16) & 1u) && dens >= 40)
                        out->kit_m |= 1u << 3;
                    else if ((b16 & 1) == 0 && dens >= 20)
                        out->kit_m |= 1u << 2;
                    else if ((b16 & 1) && pocket >= 44 && (int)gen_mod(r0 >> 12, 100u) < gen_clampi(dens + (pocket >> 1) - 16, 15, 95))
                        out->kit_m |= (uint16_t)(1u << (st == GST_DNB && (r1 & 3u) == 0u ? 8 : 2));
                    if (st == GST_DNB && dens >= 76 && (b16 & 1) == 0 && (bar4 >= 2))
                        out->kit_m |= 1u << 9; /* DnB liquid ride */
                } else if (gs->hat_mode == 2) { /* LOFI: warm laid-back 8th hats + occasional dusty shaker */
                    if (((gs->ohat >> b16) & 1u) && pocket >= 56 && (bar4 & 1))
                        out->kit_m |= 1u << 3;
                    else if ((b16 & 1) == 0 && dens >= 22 && (int)gen_mod(r0 >> 10, 100u) < 88)
                        out->kit_m |= 1u << 2;
                    else if ((b16 == 3 || b16 == 11) && pocket >= 72)
                        out->kit_m |= 1u << 8;
                } else if (gs->hat_mode == 3) { /* TRAP / HYPERPOP: steady 8ths + iconic 16th hat roll bursts! */
                    int roll_win = (b16 >= 5 && b16 <= 7) || (b16 >= 13 && b16 <= 15);
                    int do_roll = roll_win && pocket >= 42 && (int)gen_mod(r0 >> 6, 100u) < gen_clampi(pocket + 18, 25, 98);
                    if (((gs->ohat >> b16) & 1u) && !do_roll && dens >= 30)
                        out->kit_m |= 1u << 3;
                    else if ((b16 & 1) == 0 && dens >= 20)
                        out->kit_m |= 1u << 2;
                    else if (do_roll)
                        out->kit_m |= 1u << 2; /* crisp 16th trap hat roll */
                } else if (gs->hat_mode == 4) { /* IDM: polymetric stutter hats & clicks */
                    if ((int)gen_mod(r0 >> 8, 100u) < gen_clampi(dens + (pocket >> 2), 20, 88))
                        out->kit_m |= (uint16_t)(1u << ((b16 & 3) == 3 && (r1 & 1u) ? 3 : 2));
                } else { /* ATMO: sparse airy shaker & shimmering cymbal */
                    if ((b16 == 0 && (bar4 & 1) == 0) && dens >= 35)
                        out->kit_m |= 1u << 9;
                    if ((b16 == 4 || b16 == 12) && pocket >= 40)
                        out->kit_m |= 1u << 8;
                    if (b16 == 10 && (bar4 == 1 || bar4 == 3))
                        out->kit_m |= 1u << 10;
                }
                /* 4. Genre-Specific Bar-4 / Live FILL NOW Turnaround Fills! */
                if (in_fill) {
                    switch (gs->fill_mode) {
                    case 0: /* HOUSE: crisp 909 clap/snare build + open hat lift */
                        if (b16 == 14 || b16 == 15) out->kit_m |= (1u << 4) | (1u << 1);
                        if (b16 == 13) out->kit_m |= 1u << 3;
                        break;
                    case 1: /* DNB: classic Amen snare chop roll */
                        if (b16 == 12 || b16 == 14 || b16 == 15) out->kit_m |= 1u << 1;
                        if (b16 == 13) out->kit_m |= 1u << 7;
                        break;
                    case 2: /* LOFI: subtle dusty snare+rim double-tap */
                        if (b16 == 14) out->kit_m |= 1u << 7;
                        if (b16 == 15) out->kit_m |= 1u << 1;
                        break;
                    case 3: /* TRAP: rapid 16th snare+clap+hat burst */
                        if (b16 >= 12) out->kit_m |= 1u << 2;
                        if (b16 == 12 || b16 == 14 || b16 == 15) out->kit_m |= (1u << 1) | (1u << 4);
                        break;
                    case 4: /* SYNTHWAVE: iconic 80s descending high-tom -> low-tom -> snare+crash */
                        if (b16 == 10 || b16 == 11) out->kit_m |= 1u << 6;
                        if (b16 == 12 || b16 == 13) out->kit_m |= 1u << 5;
                        if (b16 == 14 || b16 == 15) out->kit_m |= (1u << 1) | (b16 == 15 ? (1u << 9) : 0u);
                        break;
                    case 5: /* IDM: glitch scatter across zap/tom/snare */
                        if (b16 >= 12) out->kit_m |= (uint16_t)(1u << (5 + (int)gen_mod(r1 >> 4, 6u)));
                        break;
                    case 6: /* ATMO: crystalline chime swell */
                        if (b16 == 12 || b16 == 14) out->kit_m |= (1u << 10) | (1u << 8);
                        break;
                    case 7: /* HYPERPOP: chaotic metallic bell + double snare + zap */
                        if (b16 >= 12) out->kit_m |= (1u << 10) | ((b16 & 1) ? (1u << 4) : (1u << 1));
                        break;
                    default: /* CHIPTUNE: retro arcade tom + laser zap turnaround */
                        if (b16 == 12 || b16 == 13) out->kit_m |= 1u << 6;
                        if (b16 == 14) out->kit_m |= 1u << 5;
                        if (b16 == 15) out->kit_m |= (1u << 10) | (1u << 1);
                        break;
                    }
                }
                /* Dynamic velocity shaping: punchy backbeats, soft ghosts, humanized hats */
                if (out->kit_m && !out->is_kick) {
                    int is_bb = ((gs->snare | gs->clap) >> b16) & 1u;
                    int is_ghost = !is_bb && ((gs->ghost >> b16) & 1u) && (out->kit_m & ((1u << 1) | (1u << 7)));
                    int base_v = in_fill ? 106 : is_bb ? (st == GST_LOFI ? 96 : 114) : is_ghost ? 58 : (st == GST_LOFI ? 68 : 82);
                    out->vel = (uint8_t)gen_clampi(base_v + gen_div(((int)(r1 & 31u) - 16) * (int)g->accent, 127), 28, 127);
                }
            }
        } else if (role == GR_PERC) {
            int on_kick = (s->kick_pocket >> b16) & 1u;
            int w = on_kick ? 18 : ((b16 & 1) ? 74 : 56);
            int thr = gen_div(w * gen_clampi(dens + ((pocket - 64) >> 1), 10, 100), 62);
            if ((int)gen_mod(r0, 100u) < thr) {
                int acc = (b16 == 4 || b16 == 12 || b16 == 10) ? 104 : 72;
                out->vel = (uint8_t)gen_clampi(acc + gen_div(((int)(r1 & 31u) - 16) * (int)g->accent, 127), 24, 127);
                if (drum) {
                    static const uint8_t PERC_K[6] = {2, 3, 5, 7, 8, 10};
                    int s0 = PERC_K[gen_mod(r0 >> 12, 6u)];
                    out->kit_m |= (uint16_t)(1u << s0);
                    if (dens > 70 && gen_mod(r1, 100u) < 35u)
                        out->kit_m |= (uint16_t)(1u << PERC_K[gen_mod(r1 >> 8, 6u)]);
                } else {
                    int base = 60 + oct_off;
                    int deg = (int)gen_mod(r0 >> 10, 5u) * 2;
                    out->note[0] = (uint8_t)clamp_note(scale_step(gen_nearest_oct(ch[0], base), key, sc, deg));
                    out->nnote = 1;
                    out->gate_q = 1;
                }
            }
        } else if (role == GR_BASS) {
            if (!brk) {
                int on_kick = (s->kick_pocket >> b16) & 1u;
                int bbit = (gs->bass_m >> b16) & 1u;
                int chug16 = (st == GST_SYNTHWAVE || st == GST_CHIPTUNE) && pocket >= 76;
                int hit = 0;
                if (st == GST_TRAP || st == GST_HYPERPOP) {
                    /* Kick-locked 808 + occasional high-pocket turnaround slide */
                    hit = on_kick || (bbit && (int)gen_mod(r0, 100u) < gen_clampi(dens - 10, 20, 88)) ||
                          (b16 == 14 && pocket >= 70 && (bar4 == 1 || bar4 == 3));
                } else if (st == GST_SYNTHWAVE || st == GST_CHIPTUNE) {
                    /* Driving 8th-note (or rolling 16th at high pocket) bassline */
                    hit = (chug16 || bbit) && (b16 == 0 || (int)gen_mod(r0, 100u) < gen_clampi(dens + 28, 45, 98));
                } else if (st == GST_ATMO) {
                    hit = (b16 == 0) || (b16 == 8 && dens >= 65 && (bar4 & 1));
                } else {
                    int w = (bbit ? 88 : 16) + (on_kick ? 18 : 0) + ((pocket - 64) >> 2);
                    hit = (b16 == 0) || ((int)gen_mod(r0, 100u) < gen_div(gen_clampi(w, 8, 100) * dens, 64));
                }
                if (hit) {
                    int base = 36 + oct_off;
                    int root = gen_nearest_oct(ch[0], base);
                    int pick = (int)gen_mod(r0 >> 8, 100u);
                    int note = root;
                    if (st == GST_SYNTHWAVE || st == GST_CHIPTUNE) {
                        /* Iconic octave-bouncing 80s / NES bass */
                        if ((b16 & 2) && (pocket >= 56 || st == GST_CHIPTUNE) && pick < 68)
                            note = root + 12;
                        else if (b16 >= 12 && pick < 45)
                            note = gen_nearest_oct(ch[nch > 2 ? 2 : 0], root + 4);
                    } else if (st == GST_TRAP || st == GST_HYPERPOP) {
                        /* Booming root 808 with signature +12 octave slide on turnarounds */
                        if ((b16 == 10 || b16 == 14) && pick < (st == GST_HYPERPOP ? 60 : 42)) {
                            note = root + 12;
                            out->glide = 52;
                        } else if (b16 != 0 && pick < 22) {
                            note = scale_step(root, key, sc, -1);
                        }
                    } else if (st == GST_DNB) {
                        /* Gliding Reese / liquid sub */
                        if (b16 != 0 && pick < 55) {
                            note = pick < 30 ? gen_nearest_oct(ch[nch > 2 ? 2 : 0], root + 4) : scale_step(root, key, sc, -1);
                            out->glide = 56;
                        }
                    } else {
                        /* House / Lo-Fi / IDM groove bass */
                        note = (b16 == 0 || pick < 52) ? root
                             : pick < 72 ? gen_nearest_oct(ch[nch > 2 ? 2 : 0], root + 4)
                             : pick < 88 ? root + 12
                             : scale_step(root, key, sc, (pick & 1) ? -1 : 2);
                    }
                    note = clamp_note(note);
                    if (drum)
                        out->kit_m = 1u << 0;
                    else {
                        out->note[0] = (uint8_t)note;
                        out->nnote = 1;
                    }
                    int accent = (b16 == 0 || b16 == 6 || b16 == 10 || gen_mod(r1, 100u) < 24u);
                    out->vel = (uint8_t)gen_clampi((accent ? 116 : 86) + gen_div(((int)(r1 & 15u) - 8) * (int)g->accent, 127), 38, 127);
                    out->gate_q = (uint8_t)(st == GST_ATMO ? 22 : st == GST_DNB ? 10 : (st == GST_TRAP || st == GST_HYPERPOP) ? 7
                                            : (st == GST_SYNTHWAVE || st == GST_CHIPTUNE) ? 2 : (st == GST_LOFI ? 5 : 3));
                    if (!out->glide && (r1 >> 20 & 7u) == 0 && b16 != 0 && st != GST_CHIPTUNE)
                        out->glide = 44;
                    out->timbre_v = (uint8_t)(accent ? 112 : 48 + ((r1 >> 8) & 31u));
                }
            }
        } else if (role == GR_CHORD) {
            int cbit = (gs->chord_m >> b16) & 1u;
            int w = cbit ? 92 : (pocket > 70 ? 22 : 8);
            int thr = gen_div(w * dens, 60);
            if ((b16 == 0 && dens >= 25) || (int)gen_mod(r0, 100u) < thr) {
                int base = (st == GST_LOFI || st == GST_ATMO) ? (52 + oct_off) : (55 + oct_off);
                int inv = (int)gen_mod(g->seed + (uint32_t)sub_bar, (uint32_t)nch);
                int cnt = nch > SN ? SN : nch;
                if (st == GST_CHIPTUNE && cnt > 3)
                    cnt = 3;
                if (drum) {
                    out->kit_m = (1u << 1) | (1u << 4);
                } else {
                    for (int i = 0; i < cnt; i++) {
                        int tone = ch[gen_mod((uint32_t)(i + inv), (uint32_t)nch)];
                        int n = gen_nearest_oct(tone, base + i * 3);
                        out->note[out->nnote++] = (uint8_t)n;
                    }
                }
                int base_v = (st == GST_LOFI || st == GST_ATMO) ? 84 : (b16 == 0 ? 106 : 90);
                out->vel = (uint8_t)gen_clampi(base_v + gen_div(((int)(r1 & 15u) - 8) * (int)g->accent, 127), 38, 127);
                out->gate_q = (uint8_t)(st == GST_ATMO ? 26 : (st == GST_DNB || st == GST_LOFI || st == GST_SYNTHWAVE) ? 12
                                        : st == GST_HOUSE ? 4 : (dens < 45 ? 10 : 6));
            }
        } else if (role == GR_ARP) {
            /* Chiptune: signature nonstop 16th-note 3-note rapid chord arp; Synthwave: driving 16th up/down */
            int always16 = (st == GST_CHIPTUNE) || (st == GST_SYNTHWAVE && dens >= 60);
            int thr = always16 ? 100 : (((b16 & 1 ? 66 : 90) * dens) >> 6);
            if ((int)gen_mod(r0, 100u) < thr) {
                int base = (st == GST_CHIPTUNE || st == GST_HYPERPOP) ? (60 + oct_off) : (54 + oct_off);
                int pat = (int)((g->seed >> 2) & 3u);
                int idx = (st == GST_CHIPTUNE) ? (step_i % (nch > 3 ? 3 : nch))
                        : pat == 0 ? step_i : pat == 1 ? (15 - b16)
                        : pat == 2 ? (b16 < 8 ? b16 : 15 - b16) : (int)((r0 >> 8) & 7u);
                int ci = (int)gen_mod((uint32_t)idx, (uint32_t)nch);
                int oct_up = (st == GST_CHIPTUNE) ? 0 : ((gen_div(idx, nch) & 1) * 12);
                int note = clamp_note(gen_nearest_oct(ch[ci], base) + oct_up);
                if (drum)
                    out->kit_m = (uint16_t)(1u << (2 + gen_mod((uint32_t)idx, 6u)));
                else {
                    out->note[0] = (uint8_t)note;
                    out->nnote = 1;
                }
                out->vel = (uint8_t)gen_clampi(((b16 & 3) == 0 ? 110 : 82) + gen_div(((int)(r1 & 15u) - 8) * (int)g->accent, 127), 32, 127);
                out->gate_q = (uint8_t)(st == GST_CHIPTUNE ? 2 : st == GST_ATMO ? 6 : 2);
                out->timbre_v = (uint8_t)gen_clampi(32 + (idx & 7) * 12, 0, 127);
            }
        } else if (role == GR_LEAD) {
            /* Motif-based Lead Composer: deterministic 2-phrase hook (A + breathing rest + A'/B resolution) */
            static const uint16_t MOTIF_R[6] = {
                0x2925u, /* steps 0,2,5, 8,11,13 — catchy syncopated hook with rests on 6-7 & 14-15 */
                0x1515u, /* steps 0,2,4, 8,10,12 — crisp anthem / chiptune motif with breath */
                0x2491u, /* steps 0,4,7, 10,13   — emotional neo-soul / lofi call-response */
                0x4929u, /* steps 0,3,5, 8,11,14 — modern house / hyperpop bounce */
                0x0945u, /* steps 0,2,6, 8,11    — spacious trap / atmo haunting lead */
                0x5495u, /* steps 0,2,4,7, 10,12,14 — energetic synthwave / dnb hero riff */
            };
            static const int8_t CONTOUR[8][4] = {
                {0, 2, 4, 2}, {0, 1, 2, 4}, {4, 2, 1, 0}, {0, 2, 1, 3},
                {2, 4, 5, 4}, {0, 3, 2, 0}, {4, 5, 4, 2}, {0, -1, 0, 2},
            };
            int m_idx = (int)gen_mod((uint32_t)g->seed + (uint32_t)st * 3u, 6u);
            int c_idx = (int)gen_mod((uint32_t)(g->seed >> 2) + (uint32_t)st, 8u);
            uint16_t rmask = MOTIF_R[m_idx];
            int on_motif = (rmask >> b16) & 1u;
            /* Keep intentional rests sacred; only add extra pickup on turnaround or very high density */
            int hit = on_motif ? ((int)gen_mod(r0, 100u) < gen_clampi(dens + 32, 35, 98))
                               : (turnaround && b16 == 14 && dens >= 55);
            if (hit) {
                int base = (st == GST_HYPERPOP || st == GST_CHIPTUNE) ? (67 + oct_off) : (64 + oct_off);
                int anchor = gen_nearest_oct(ch[0], base);
                int slot = (b16 >> 2) & 3;
                int deg = CONTOUR[c_idx][slot];
                if (sub_bar == 1 && slot >= 2)
                    deg += 1; /* A' upward lift on bar 2 */
                else if (sub_bar == 3)
                    deg = (slot == 3) ? 0 : (deg + 2); /* bar-4 resolution home to root */
                if ((b16 & 3) == 2 || (b16 & 3) == 3)
                    deg += ((g->seed & 1u) ? 1 : -1); /* melodic passing neighbor inside beat */
                int note = scale_step(anchor, key, sc, deg);
                /* Snap strong phrase-downbeat notes to nearest chord tone for instant harmonic lock */
                if (b16 == 0 || b16 == 8)
                    note = chord_snap(note, s->brain_chord ? s->brain_chord : chord_word(ch, nch));
                while (note > base + 14) note -= 12;
                while (note < base - 10) note += 12;
                note = clamp_note(note);
                if (drum)
                    out->kit_m = (uint16_t)(1u << (4 + gen_mod((uint32_t)note, 6u)));
                else {
                    out->note[0] = (uint8_t)note;
                    out->nnote = 1;
                }
                out->vel = (uint8_t)gen_clampi((b16 == 0 || b16 == 8 || turnaround ? 112 : 90) + gen_div(((int)(r1 & 23u) - 12) * (int)g->accent, 127), 38, 127);
                out->gate_q = (uint8_t)((b16 == 5 || b16 == 13 || b16 == 12) ? 6 : (st == GST_CHIPTUNE ? 2 : 3));
                if ((r1 >> 22 & 7u) == 0 && st != GST_CHIPTUNE)
                    out->glide = 32;
                out->timbre_v = (uint8_t)gen_clampi((note - (base - 12)) * 5, 0, 127);
            }
        } else { /* GR_PAD */
            int hit = (b16 == 0) || (dens >= 58 && b16 == 8 && st != GST_ATMO && gen_mod(r0, 100u) < (uint32_t)dens);
            if (hit) {
                int base = 56 + oct_off;
                int cnt = nch > 3 ? 3 : nch;
                if (drum)
                    out->kit_m = 1u << 3;
                else
                    for (int i = 0; i < cnt; i++)
                        out->note[out->nnote++] = (uint8_t)gen_nearest_oct(ch[i], base + i * 4);
                out->vel = (uint8_t)gen_clampi(76 + ((energy - 64) >> 2), 36, 112);
                out->gate_q = 28; /* lush sustained pad */
                out->timbre_v = (uint8_t)(48 + ((bar_i * 19 + g->seed * 7) & 63));
            }
        }
    } else if (g->mode == GEN_TURING) {
        /* Mode 2: Hardware Turing Machine Shift Register (polymetric 2..32) */
        if (!s->gen[t].inited || s->gen[t].inited_seed != g->seed)
            gen_turing_seed(s, t, g->seed);
        int len = gen_clampi(g->p1, 2, 32);
        int mut_knob = g->p2; /* 64 = locked, >64 = forward mutate, <64 = mirror/invert */
        int range = gen_clampi(g->p3, 1, 3);
        int grav = gen_clampi(g->p4, 0, 100);
        int mirror = mut_knob < 32;
        int idx = mirror ? (len - 1 - (int)gen_mod((uint32_t)step_i, (uint32_t)len)) : (int)gen_mod((uint32_t)step_i, (uint32_t)len);
        uint32_t gate_bit = (s->gen[t].sr_gate >> idx) & 1u;
        uint8_t pval = s->gen[t].sr_pitch[idx];
        if (mirror)
            pval = (uint8_t)(127u - pval);

        /* Garden ENERGY biases density cleanly without corrupting the shift register */
        uint32_t er = st_hash(((uint32_t)g->seed << 8) ^ (uint32_t)idx * 0x9E3779B9u);
        if (!gate_bit && energy > 72 && (int)gen_mod(er, 100u) < (energy - 72) * 2)
            gate_bit = 1;
        else if (gate_bit && energy < 56 && (int)gen_mod(er, 100u) < (56 - energy) * 2)
            gate_bit = 0;

        /* Mutate register in place when live and evolve > 0 */
        if (mutate_ok && evolve > 0 && mut_knob != 64) {
            int raw_m = mut_knob > 64 ? (mut_knob - 64) : (64 - mut_knob) / 2;
            int eff_m = (gen_div(raw_m * 100, 63) * evolve) >> 6;
            if (eff_m > 100)
                eff_m = 100;
            uint32_t mr = rng_next(&s->t[t].rng);
            if ((int)gen_mod(mr, 100u) < eff_m) {
                s->gen[t].sr_gate ^= (1u << idx);
                int dp = (int)gen_mod(mr >> 8, 33u) - 16;
                s->gen[t].sr_pitch[idx] = (uint8_t)gen_clampi((int)s->gen[t].sr_pitch[idx] + dp, 0, 127);
            }
        }

        out->timbre_v = pval;
        if (gate_bit) {
            if (drum) {
                if ((idx & 3) == 0 && pval < 64) {
                    out->kit_m |= 1u << 0;
                    out->is_kick = 1;
                }
                if ((idx & 7) == 4)
                    out->kit_m |= 1u << 1;
                out->kit_m |= (uint16_t)(1u << (2 + gen_mod(pval, 6u)));
            } else {
                int base = 48 + oct_off;
                int span_deg = range * 7;
                int deg = ((int)pval * span_deg) >> 7;
                int note = scale_step(base + key, key, sc, deg);
                if ((int)gen_mod(er >> 8, 100u) < grav)
                    note = chord_snap(note, s->brain_chord ? s->brain_chord : chord_word(ch, nch));
                out->note[0] = (uint8_t)clamp_note(note);
                out->nnote = 1;
            }
            out->vel = (uint8_t)gen_clampi(72 + gen_div((int)pval * (int)g->accent, 254) + ((idx & 3) == 0 ? 16 : 0), 32, 127);
            out->gate_q = (uint8_t)(pval > 96 ? 4 : 2);
        }
    } else if (g->mode == GEN_EUCLID) {
        /* Mode 3: Live Polyrhythmic Euclidean Generator + Auto-Drift */
        uint8_t epat[32];
        int steps = gen_clampi(g->p2, 1, 32);
        int hits = gen_clampi((int)g->p1 + gen_div(energy - 64, 10), 0, steps);
        int drift_bars = g->p4 ? (1 << (g->p4 & 3)) : 0;
        int drift_rot = (drift_bars && evolve > 0) ? (int)gen_mod((uint32_t)gen_div(bar_i, drift_bars), (uint32_t)steps) : 0;
        int rot = (int)gen_mod((uint32_t)(g->p3 + drift_rot), (uint32_t)steps);
        int idx = (int)gen_mod((uint32_t)(step_i + steps - rot), (uint32_t)steps);
        euclid(epat, hits, steps);
        int hit = epat[idx];
        out->timbre_v = (uint8_t)gen_div(idx * 127, steps > 1 ? steps - 1 : 1);
        if (hit) {
            int downbeat = (idx == 0);
            if (drum) {
                uint32_t m3 = gen_mod(g->seed, 3u);
                int main_s = (m3 == 0) ? 0 : (m3 == 1) ? 2 : 4;
                out->kit_m |= (uint16_t)(1u << main_s);
                if (main_s == 0)
                    out->is_kick = 1;
                if (downbeat && main_s != 1 && energy >= 48)
                    out->kit_m |= 1u << 2;
            } else {
                int base = 54 + oct_off;
                int ci = (int)gen_mod((uint32_t)(step_i + g->seed), (uint32_t)nch);
                int oct_up = ((gen_div(step_i, nch) + (downbeat ? 0 : 1)) & 1) * 12;
                out->note[0] = (uint8_t)clamp_note(gen_nearest_oct(ch[ci], base) + oct_up);
                out->nnote = 1;
            }
            out->vel = (uint8_t)gen_clampi((downbeat ? 116 : 84) + ((idx & 1) ? -gen_div((int)g->accent, 6) : ((int)g->accent >> 3)), 32, 127);
            out->gate_q = (uint8_t)(downbeat ? 3 : 2);
        }
        /* Kit secondary complementary Euclidean layer for instant polyrhythm */
        if (drum && energy >= 52) {
            uint8_t epat2[32];
            int h2 = gen_clampi((hits >> 1) + 1, 1, steps);
            euclid(epat2, h2, steps);
            if (epat2[gen_mod((uint32_t)(step_i + (steps >> 1)), (uint32_t)steps)]) {
                out->kit_m |= (uint16_t)(1u << (1 + gen_mod(g->seed + 2u, 5u)));
                if (!hit)
                    out->vel = (uint8_t)gen_clampi(76 + gen_div((int)g->accent, 6), 32, 118);
            }
        }
    } else if (g->mode == GEN_CONTOUR) {
        /* Mode 4: Voice-Led Melodic Contour Path */
        int shape = g->p1 < NGEN_CONTOUR ? g->p1 : GC_ARCH;
        int dens = gen_clampi((int)g->p2 + (((energy - 64) * 55) >> 6), 8, 100);
        int grav = gen_clampi(g->p3, 0, 100);
        int syncop = gen_clampi(g->p4, 0, 100);
        uint32_t r0 = st_hash(((uint32_t)g->seed + 1u) * 0x85EBCA6Bu ^ (uint32_t)b16 * 0x9E3779B9u ^ (uint32_t)(bar_i & 3) * 0x1B873593u);
        int on_beat = (b16 & 3) == 0;
        int off_beat = (b16 & 3) == 2 || (b16 & 3) == 3;
        int w = on_beat ? (92 - (syncop >> 1)) : off_beat ? (34 + gen_div(syncop * 60, 100)) : (26 + gen_div(syncop, 3));
        int hit = (shape == GC_STAB) ? (b16 == 0 || b16 == 3 || b16 == 6 || b16 == 10 || (b16 == 14 && dens > 65))
                : ((int)gen_mod(r0, 100u) < gen_div(w * dens, 62));
        /* Target melodic height 0..12 scale degrees along the contour */
        int h_deg = 0;
        switch (shape) {
        case GC_RISE: h_deg = gen_div(b16 * 10, 15); break;
        case GC_FALL: h_deg = gen_div((15 - b16) * 10, 15); break;
        case GC_ARCH: h_deg = gen_div((b16 < 8 ? b16 : 15 - b16) * 10, 7); break;
        case GC_PEND: h_deg = (b16 & 1) ? (2 + (b16 >> 1)) : (10 - (b16 >> 1)); break;
        case GC_STAB: h_deg = (b16 == 0 || b16 == 10) ? 7 : 4; break;
        default:      h_deg = (bar_i & 1) ? gen_div((15 - b16) * 8, 15) : gen_div(b16 * 8, 15); break; /* GC_CALL */
        }
        out->timbre_v = (uint8_t)gen_clampi(h_deg * 10, 0, 127);
        if (hit) {
            int base = 54 + oct_off;
            int raw = scale_step(base + key, key, sc, h_deg);
            int note = raw;
            if ((int)gen_mod(r0 >> 8, 100u) < grav) {
                /* Voice-leading gravity: snap to chord tone nearest contour & previous note */
                int ref = s->gen[t].last_note ? gen_div(raw * 2 + s->gen[t].last_note, 3) : raw;
                note = chord_snap(ref, s->brain_chord ? s->brain_chord : chord_word(ch, nch));
            }
            note = clamp_note(note);
            if (drum)
                out->kit_m = (uint16_t)(1u << gen_mod((uint32_t)h_deg, NDRUM));
            else {
                out->note[0] = (uint8_t)note;
                out->nnote = 1;
                if (shape == GC_STAB && nch >= 2) {
                    out->note[1] = (uint8_t)gen_nearest_oct(ch[1], note + 4);
                    out->nnote = 2;
                }
            }
            out->vel = (uint8_t)gen_clampi(76 + h_deg * 3 + gen_div(((int)(r0 >> 16 & 15u) - 8) * (int)g->accent, 127), 36, 127);
            out->gate_q = (uint8_t)(shape == GC_STAB ? 2 : (b16 & 3) == 0 ? 4 : 2);
        }
    }
}

static inline int muted_now(const seq_t *s, int t);
static int echo_vel(const seq_t *s, int t, int vel);
static void emit_drum(seq_t *s, int t, int sound, int vel, int semi, uint32_t tag, uint32_t len_q8, const seq_sink_t *o);
static void step_arp(seq_t *s, int t, const uint8_t *nt, int n, int vel, uint32_t len_q8);
static void step_strum(seq_t *s, int t, const uint8_t *nt, int n, int vel, uint32_t len_q8, uint32_t tag,
                       const seq_sink_t *o);

static void gen_fire_step(seq_t *s, int t, int p, uint32_t L, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    const gen_trk_t *g = &s->P->gen.trk[t];
    gen_out_t out;
    int bar_i = s->gen[t].bar_i;
    int step_i = s->gen[t].step_i;

    gen_poll_cmds(s, t);
    if (o->step)
        o->step(o->ctx, t, p);

    gen_eval_step(s, t, step_i, bar_i, 1, &out);

    /* Update live 16-step UI visualization ring */
    {
        int vis = step_i & 15;
        int has = out.nnote > 0 || out.kit_m != 0;
        if (has)
            s->gen[t].hist_gate |= (uint16_t)(1u << vis);
        else
            s->gen[t].hist_gate &= (uint16_t)~(1u << vis);
        s->gen[t].hist_pitch[vis] = has ? (out.nnote ? out.note[0] : (uint8_t)(48 + __builtin_ctz(out.kit_m) * 6)) : 0;
    }

    if (out.is_kick)
        s->kick_pocket |= (uint16_t)(1u << (p & 15));

    /* Timbre & FX Gen overlay */
    {
        uint16_t tp[4];
        int nt = gen_timbre_params(s, t, tp);
        if (!nt || !g->tamt) {
            gen_release_timbre(s, t, o);
        } else {
            int do_upd = (g->trate == GM_SMOOTH) ||
                         (g->trate == GM_BAR && (step_i & 15) == 0) ||
                         (g->trate == GM_ACCENT && out.vel >= 100 && (out.nnote || out.kit_m)) ||
                         (g->trate == GM_STEP && (out.nnote || out.kit_m));
            int tv = out.timbre_v;
            if (g->trate == GM_SMOOTH)
                tv = (s->gen[t].last_tval * 3 + tv) >> 2;
            if (do_upd) {
                uint8_t new_act = 0;
                for (int i = 0; i < nt; i++) {
                    int v = gen_timbre_calc(s, t, tp[i], tv, g->tamt);
                    if (o->lock)
                        o->lock(o->ctx, t, tp[i], v);
                    new_act |= gen_param_bit(tp[i]);
                }
                /* Release any previously active param no longer in the target set */
                uint8_t stale = s->gen[t].t_active & (uint8_t)~new_act;
                if (stale) {
                    static const uint16_t ALL_P[6] = {TP_CUT, TP_D, TP_FD, TP_E3, TP_KSYNC, TP_PAN};
                    for (int i = 0; i < 6; i++)
                        if ((stale >> i) & 1u && o->lock)
                            o->lock(o->ctx, t, ALL_P[i], LOCK_NONE);
                }
                s->gen[t].t_active = new_act;
                s->gen[t].last_tval = (uint8_t)tv;
            }
        }
    }

    if (!muted_now(s, t) && !tr->fill_on) {
        int vel = echo_vel(s, t, groove_vel(s, t, p, out.vel));
        uint32_t len_q8 = (L / 4u) * (uint32_t)(out.gate_q ? out.gate_q : 2);
        if (fx_on(s, t, PX_CHOP))
            len_q8 = L / 4u;
        else if (fx_on(s, t, PX_RING))
            len_q8 = L * 2u;
        if (is_drum(s, t)) {
            for (uint32_t m = out.kit_m; m; m &= m - 1u) {
                int snd = __builtin_ctz(m);
                emit_drum(s, t, snd, vel, 0, TAG_STEP, len_q8, o);
            }
            if (out.kit_m)
                s->gen[t].last_vel = (uint8_t)vel;
        } else if (out.nnote) {
            int pl = s->par[t][TP_PLAYER];
            for (int i = 0; i < out.nnote; i++) {
                int note = out.note[i];
                if (fx_on(s, t, PX_OCTAVE) && !is_slice(s, t))
                    note = clamp_note(note - 12);
                tr->last_note[i] = (uint8_t)note;
                if (pl != PL_ARP && pl != PL_STRUM)
                    emit_note(s, t, note, vel, out.glide, TAG_STEP | (uint32_t)(p * 16 + i), len_q8, o);
            }
            if (pl == PL_ARP)
                step_arp(s, t, tr->last_note, out.nnote, vel, len_q8);
            else if (pl == PL_STRUM)
                step_strum(s, t, tr->last_note, out.nnote, vel, len_q8, TAG_STEP | (uint32_t)(p * 16), o);
            tr->nlast = out.nnote;
            tr->last_step = (uint8_t)p;
            tr->last_vel = (uint8_t)vel;
            s->gen[t].last_note = tr->last_note[0];
            s->gen[t].last_vel = (uint8_t)vel;
            if (t == brain_src(s))
                brain_set_near_notes(s, tr->last_note, out.nnote);
        }
    } else if (o->ghost && !tr->fill_on && muted_now(s, t)) {
        if (is_drum(s, t)) {
            for (uint32_t m = out.kit_m; m; m &= m - 1u)
                o->ghost(o->ctx, t, __builtin_ctz(m), out.vel);
        } else if (out.nnote) {
            o->ghost(o->ctx, t, -1, out.vel);
        }
    }

    s->gen[t].step_i++;
    if ((s->gen[t].step_i & 15) == 0)
        s->gen[t].bar_i++;
}

/* a drum hit semi semitones from its key's pitch (a step's note), through the drum punch-in FX (pitch, short, long); len_q8 > 0 schedules its drum_off (the gated and
 * loop play modes end with it; a hit of the same sound under the same tag moves the off), 0 = the key holds it */
/* a kit track's place among the kits (its scene mutes: kmute[kit_slot]), -1 past NKITM */
static int kit_slot(const seq_t *s, int t)
{
    int k = 0;
    for (int i = 0; i < t; i++)
        k += is_drum(s, i);
    return k < NKITM ? k : -1;
}
static int kit_muted(const seq_t *s, int t, int sound)
{
    int k = kit_slot(s, t);
    return k >= 0 && (s->kmute[k] >> sound & 1u);
}
static void emit_drum(seq_t *s, int t, int sound, int vel, int semi, uint32_t tag, uint32_t len_q8, const seq_sink_t *o)
{
    if (sound < 0 || sound >= NDRUM)
        return;
    if (tag != TAG_KEY && kit_muted(s, t, sound)) {   /* a kit sound the scene mutes: the pump hears it, nothing sounds */
        if (o->ghost)
            o->ghost(o->ctx, t, sound, vel);
        return;
    }
    if (o->drum)
        o->drum(o->ctx, t, sound, vel, semi + (fx_on(s, t, PX_OCTAVE) ? 12 : 0), fx_on(s, t, PX_CHOP), fx_on(s, t, PX_RING));
    gl_capture_drum(s, t, sound, vel);
    midi_on(s, t, KIT_NOTE0 + sound, vel, o);   /* the MIDI note: off with the hit's (fire_off), or with its key */
    if (!len_q8 && tag != TAG_KEY)
        midi_off(s, t, KIT_NOTE0 + sound, o);
    if (len_q8)
        add_off(s, t, tag | (uint32_t)sound, OFF_DRUM, sound + 1, len_q8, o);
}

/* the echo loop's velocity */
static int echo_vel(const seq_t *s, int t, int vel)
{
    const seq_trk_t *tr = &s->t[t];
    if (tr->loop_on && fx_on(s, t, PX_ECHO)) {
        vel = vel * tr->echo_gain >> 8;
        if (vel < 1)
            vel = 1;
    }
    return vel;
}

/* live recording put a note on a step that has not played yet (a key just before it): the key sounded it, so that
 * step skips it once */
static void skip_clear(seq_trk_t *tr)
{
    for (int i = 0; i < SN; i++)
        tr->skip_note[i] = 0;
    tr->skip_kit = 0;
    tr->skip_pos = 0xFFFF;
}
static int skip_has(const seq_trk_t *tr, int p, int note)
{
    if (tr->skip_pos != p)
        return 0;
    for (int i = 0; i < SN; i++)
        if (tr->skip_note[i] == note)
            return 1;
    return 0;
}
static void skip_add(seq_trk_t *tr, int pos, int note, int kit)
{
    if (tr->skip_pos != pos)
        skip_clear(tr);
    tr->skip_pos = (uint16_t)pos;
    if (kit) {
        tr->skip_kit |= (uint16_t)(1u << (note - 1));
        return;
    }
    for (int i = 0; i < SN; i++)
        if (!tr->skip_note[i] || tr->skip_note[i] == note) {
            tr->skip_note[i] = (uint8_t)note;
            return;
        }
}

/* ------------------------------------------------------------ the step --- */
static uint32_t len_of(uint32_t L, int len)   /* a step's len in samples Q8 (stopping short of overflowing) */
{
    uint32_t q = (uint32_t)step_len_q(len), l4 = L / 4u;
    return l4 && q > 0xF0000000u / l4 ? 0xF0000000u : l4 * q;
}
static void step_arp(seq_t *s, int t, const uint8_t *nt, int n, int vel, uint32_t len_q8);
static void step_strum(seq_t *s, int t, const uint8_t *nt, int n, int vel, uint32_t len_q8, uint32_t tag,
                       const seq_sink_t *o);
/* the step's notes (synth) or hits (drums), with the components in tr->act; ratchet = the hit's index */
/* each track's lanes (bit k: lane k used, on that track), made once a seq_advance call (lane_masks_make) instead of
 * every firing track scanning all NLANE (8 tracks firing at once were ~800 lanes looked at, the sequencer's dearest
 * part at a busy step); the lanes change only between calls (the main loop's edits) */
#define LANE_W ((NLANE + 31) / 32)
static uint32_t lane_mask[NSEQT][LANE_W];
static uint8_t lane_masks_ok, lane_in_call;
static void lane_masks_make(const seq_t *s)
{
    lane_masks_ok = lane_in_call;             /* (kept to the call's end; outside a call made at every use) */
    int k, t;
    for (t = 0; t < NSEQT; t++)
        for (k = 0; k < LANE_W; k++)
            lane_mask[t][k] = 0;
    for (k = 0; k < NLANE; k++) {
        const lane_t *l = &s->P->lane[k];
        if (l->used && l->trk < NSEQT)
            lane_mask[l->trk][k >> 5] |= 1u << (k & 31);
    }
}
/* the next lane of track t from k on (-1 none) */
static inline int lane_next(int t, int k)
{
    while (k < NLANE) {
        uint32_t m = lane_mask[t][k >> 5] >> (k & 31);
        if (m) {
            k += __builtin_ctz(m);
            return k < NLANE ? k : -1;
        }
        k = (k | 31) + 1;
    }
    return -1;
}
static void fire_notes(seq_t *s, int t, const step_t *st, int p, uint32_t L, int ratchet, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    const tpat_t *tp = tpat(s, t);
    const uint8_t *act = tr->act;
    int vel = groove_vel(s, t, p, st->vel ? st->vel : 100), i, glide = 0, n = 0, tv = (int)act[SC_TONALITY] - 1, pl;
    uint32_t len_q8;
    if (act[SC_VELOCITY]) {
        int k = act[SC_VELOCITY] - 1;
        if (k == SC_RANDOM_VAL)
            k = (int)(rng_next(&tr->rng) % 9u);
        vel = SC_VEL[k < 9 ? k : 8];
        if (!vel)
            return;                   /* velocity 0: a silent step */
    }
    vel = echo_vel(s, t, vel);
    if (tr->flam_gap && !ratchet)                 /* a flam's grace: a little over half, short */
        vel = vel * 11 / 20 > 0 ? vel * 11 / 20 : 1;
    if (st->len)
        len_q8 = len_of(L, st->len);
    else
        len_q8 = L / 100u * (tp->nlen > 100 ? 100u : tp->nlen);
    if (tr->flam_gap && !ratchet && len_q8 > L / 32u * tr->flam_gap)
        len_q8 = L / 32u * tr->flam_gap;
    if (fx_on(s, t, PX_CHOP))
        len_q8 = L / 4u;
    else if (fx_on(s, t, PX_RING))
        len_q8 = L * 2u;
    if (act[SC_HOLD])
        len_q8 = len_q8 > L * (tr->stall + 1u) ? len_q8 : L * (tr->stall + 1u);
    if (act[SC_MULTIPLY] && tr->ratchets > 1) {
        uint32_t sp = L / tr->ratchets;
        if (len_q8 > sp)
            len_q8 = sp;
    }
    if (act[SC_PORTAMENTO]) {
        int pv = act[SC_PORTAMENTO] - 1;
        if (pv == SC_RANDOM_VAL)
            pv = (int)(rng_next(&tr->rng) % 8u);
        if (pv < 8)                   /* 8 = off */
            glide = (int)((L >> 8) * (uint32_t)(pv * 10 + 10) / 4410u);   /* ms: samples * pct / 100 / 44.1 */
    }
    if (rand_track(s, t)) {          /* the random player generates the step's note */
        if (!skip_has(tr, p, st->note[0] ? st->note[0] : 60))   /* (a slot just recorded live: played already) */
            rand_notes(s, t, st, p, ratchet, vel, len_q8, glide, tv, o);
        return;
    }
    for (i = 0; i < SN; i++) {
        int note = st->note[i];
        uint32_t tag;
        if (!note || skip_has(tr, p, note))
            continue;
        note = step_note(s, t, note, tv);
        tag = TAG_STEP | (uint32_t)(p * 16 + i + ratchet * 1024);
        pl = s->par[t][TP_PLAYER];
        if (pl != PL_ARP && pl != PL_STRUM)   /* (the arp and the strum play the step's notes: below) */
            emit_note(s, t, note, vel, glide, tag, len_q8, o);
        tr->last_note[n++] = (uint8_t)note;
    }
    if (n && !ratchet && t == brain_src(s))   /* the FOLLOW track: its notes set the chord */
        brain_set_near_notes(s, tr->last_note, n);
    pl = s->par[t][TP_PLAYER];
    if (n && pl == PL_ARP)
        step_arp(s, t, tr->last_note, n, vel, len_q8);
    else if (n && pl == PL_STRUM)
        step_strum(s, t, tr->last_note, n, vel, len_q8, TAG_STEP | (uint32_t)(p * 16 + ratchet * 1024), o);
    tr->nlast = (uint8_t)n;
    tr->last_step = (uint8_t)p;
    tr->last_vel = (uint8_t)vel;
    tr->last_glide = (uint8_t)(glide > 255 ? 255 : glide);
}

/* a muted track's step: what it would have hit, to the sink's ghost (the master's pump), nothing sounding */
static void ghost_notes(seq_t *s, int t, const step_t *st, const seq_sink_t *o)
{
    int vel = st->vel ? st->vel : 100, i;   /* (the step's own: a groove's random velocity would draw from the
                                             * track's generator and change what it plays when unmuted) */
    if (!is_drum(s, t)) {
        o->ghost(o->ctx, t, -1, vel);
        return;
    }
    for (i = 1; i <= NDRUM; i++)
        if (kit_has(st, i))
            o->ghost(o->ctx, t, i - 1, vel);
}

/* the aux tracks' steps: brain chords, punch-in bits */
static void fire_aux(seq_t *s, int t, const step_t *st, int p, uint32_t L, const seq_sink_t *o)
{
    const tpat_t *tp = tpat(s, t);
    uint32_t len_q8 = st->len ? len_of(L, st->len) : L / 100u * (tp->nlen > 100 ? 100u : tp->nlen);
    int i;
    (void)p;
    if (t == AUX_BRAIN) {             /* the step's notes are the chord; the lowest is its root */
        if (brain_src(s) < 0)
            brain_set_root_notes(s, st->note, SN);
        return;
    }
    for (i = 0; i < SN; i++) {
        int raw = (int)st->note[i];
        int v = raw - 1;
        if (v < 0)
            continue;
        if (t == AUX_PUNCH && raw >= (int)GLITCH_NOTE_BASE && raw < (int)GLITCH_NOTE_BASE + 24) {
            uint32_t gb = (uint32_t)(raw - (int)GLITCH_NOTE_BASE);
            s->gl.seq_mask |= 1u << gb;
            add_off(s, t, gb, OFF_GLITCH, 0, len_q8, o);
            gl_update(s, 0, o);
        } else if (t == AUX_PUNCH && PX_VALID(v)) {
            s->punch_seq |= 1u << v;
            add_off(s, t, (uint32_t)v, OFF_PUNCH, 0, len_q8, o);
        }
    }
}

int seq_fill_active(const seq_t *s)
{
    if (s->fill_live)
        return 1;
    unsigned fa = s->P ? (s->P->glitch.rsv[0] & 3u) : 0u;
    if (!fa)
        return 0;
    uint32_t period = 2u << fa; /* 1->4 bars, 2->8 bars, 3->16 bars */
    return ((s->step_tick >> 4) % period) == period - 1u;
}

/* a step's (or a kit hit's) condition c: does it play on this pass? FILL: the change is within 16 sixteenths, or the
 * live FILL is held, or the auto-fill bar is on (seq_fill_active); LAST: it comes before the track's pass ends (the
 * steps left in its loop, on its scale; the live FILL does not count) */
static int cond_plays(seq_t *s, int t, int c)
{
    seq_trk_t *tr = &s->t[t];
    uint32_t left = s->to_change;
    if (c > 0 && c < COND_AB) {
        if (rng_next(&tr->rng) % 100u >= (uint32_t)c)
            return 0;
    } else if (c >= COND_AB && c < COND_AB + COND_NAB) {
        int a, b;
        cond_ab(c - COND_AB, &a, &b);
        if ((int)(tr->pass % (uint32_t)b) != a - 1)
            return 0;
    } else if (c == COND_NFILL) {
        return !seq_fill_active(s) && (!left || left > 16u);
    } else if (c >= COND_FILL && c < COND_NFILL) {
        uint32_t span = 16u;
        if (c >= COND_LAST) {
            int f, e;
            pat_loop(tpat(s, t), &f, &e);
            span = ((uint32_t)(tr->pos < e ? e - tr->pos : 1) * tr->grid_h + 1u) / 2u;
        }
        if (!(c < COND_LAST && seq_fill_active(s)) && (!left || left > span))
            return 0;
        if ((c - COND_FILL) & 3)
            return rng_next(&tr->rng) % 100u < 100u - 25u * (uint32_t)((c - COND_FILL) & 3);
    }
    return 1;
}

/* a skip component's verdict for this pass: a cycle of n passes (SK_N 9 = a random length each pass); mode 0
 * plays on the cycle's last pass, 1 skips the last pass and plays the others, 2 plays only the first */
static int skip_plays(seq_t *s, int t, int v)
{
    seq_trk_t *tr = &s->t[t];
    int n = SK_N(v), k;
    n = n >= 9 ? 1 + (int)(rng_next(&tr->rng) % 9u) : n + 1;
    k = (int)(tr->pass % (uint32_t)n);
    switch (SK_MODE(v)) {
    case 1: return k != n - 1;
    case 2: return k == 0;
    default: return k == n - 1;
    }
}

/* the components in force on a fresh step (or a kit hit: c0 / v0, c1 / v1): act[SC_x] = value + 1; the skips are
 * applied here (SC_SKIP_COMP gates the other component), their own verdicts come back as flags */
static void resolve_set(seq_t *s, int t, int c0, int v0, int c1, int v1, uint8_t *act, int *trig_ok, int *lock_ok)
{
    int k, c[2] = {c0, c1}, v[2] = {v0, v1}, other_ok[2] = {1, 1};
    *trig_ok = *lock_ok = 1;
    for (k = 0; k < NSC; k++)
        act[k] = 0;
    for (k = 0; k < 2; k++) {
        if (c[k] == SC_SKIP)
            *trig_ok &= skip_plays(s, t, v[k]);
        else if (c[k] == SC_SKIP_LOCK)
            *lock_ok &= skip_plays(s, t, v[k]);
        else if (c[k] == SC_SKIP_COMP)
            other_ok[1 - k] &= skip_plays(s, t, v[k]);
    }
    for (k = 0; k < 2; k++)
        if (c[k] > SC_NONE && !sc_is_skip(c[k]) && c[k] < NSC && other_ok[k])
            act[c[k]] = (uint8_t)(v[k] + 1);
}
static void resolve_comps(seq_t *s, int t, const step_t *st, int *trig_ok, int *lock_ok)
{
    resolve_set(s, t, st->comp, st->cval, st->comp2, st->cval2, s->t[t].act, trig_ok, lock_ok);
}

/* ramps and random: the degree offset for this pass. N = 2..6 iterations spread evenly over an octave (values
 * 0..4) or three octaves (5..8) of the brain's scale; the ramp resets after N passes, random picks one of the
 * N positions */
static int ramp_degree(seq_t *s, int t, int cv, int kind)
{
    seq_trk_t *tr = &s->t[t];
    int n, span, i;
    if (cv == SC_RANDOM_VAL)
        cv = (int)(rng_next(&tr->rng) % 9u);
    if (cv > 8)
        cv = 8;
    n = cv % 5 + 2;
    span = mask_len(scale_mask(s->brain_scale < NBS ? s->brain_scale : BS_MAJOR)) * (cv < 5 ? 1 : 3);
    if (kind == SC_RANDOM)
        i = (int)(rng_next(&tr->rng) % (uint32_t)n);
    else
        i = (int)(tr->pass % (uint32_t)n);
    i = i * span / n;
    return kind == SC_RAMP_DOWN ? -i : i;
}

/* ------------------------------------------------------------ the locks --- */
/* the MOD lane holding target (trk, param) now, -1 none (a pattern's lock on it waits) */
static int mod_owner(const seq_t *s, int trk, int param)
{
    uint16_t key = (uint16_t)(trk << 9 | param);
    for (int i = 0; i < s->mod_n; i++)
        if ((s->mod_own >> i & 1u) && s->mod_tgt[i] == key)
            return i;
    return -1;
}
#define RT_MOD 0x80u                  /* lane_rt_t trk: a MOD lane's runtime (the rest its target's track) */
static void lock_put(seq_t *s, int t, const lane_t *l, lane_rt_t *r, int v, const seq_sink_t *o)
{
    if (v == SL_CUSTOM && l->param == TP_E4 && is_smp(s, l->trk & (LANE_MOD - 1u)) &&
        (l->trk >= LANE_MOD || (r->ramp && r->from != v && r->to != v)))
        v = FSM_GRAIN;                /* (a sample's mode: custom only from a step's own lock. A lane left from another
                                       * source's knob, a MOD lane or a ramp passing custom's value: grain, the mode
                                       * below it, as tp_auto_hi) */
    if (r->applied == v)
        return;
    r->applied = (uint8_t)v;
    if (l->trk >= LANE_MOD)           /* a MOD lane: its target's */
        t = l->trk - (int)LANE_MOD;
    else if (s->mod_own && mod_owner(s, t, l->param) >= 0)
        return;                       /* (a MOD lane holds it: the value waits in applied till it lets go) */
    if (o->lock)
        o->lock(o->ctx, t, l->param, v);
}

/* a lane that is gone (cleared, or its slot reused) still had a value on the engine: send it back to the knob */
static void lane_forget(seq_t *s, lane_rt_t *r, const seq_sink_t *o)
{
    int t = r->trk & ~RT_MOD;
    r->ramp = 0;
    if (r->applied != LOCK_NONE) {
        r->applied = LOCK_NONE;
        if (o->lock && ((r->trk & RT_MOD) || !s->mod_own || mod_owner(s, t, r->param) < 0))
            o->lock(o->ctx, t, r->param, LOCK_NONE);
    }
}

/* r's lane is gone: cleared, its slot reused, or a track's slice points (with the old lane's generation when another
 * project was loaded) */
static int lane_gone(const lane_t *l, const lane_rt_t *r) { return !l->used || r->gen != l->gen || lane_is_cuts(l); }

/* l's lane for step q's page (the same track, pattern and parameter; l itself on its own page): its index, -1 none */
static int lane_sib(const seq_t *s, int t, const lane_t *l, int q)
{
    for (int k = lane_next(t, 0); k >= 0; k = lane_next(t, k + 1)) {
        const lane_t *o = &s->P->lane[k];
        if (lane_on(o, q) && o->trk == l->trk && o->pat == l->pat && o->param == l->param)
            return k;
    }
    return -1;
}
static void apply_locks(seq_t *s, int t, int p, uint32_t L, const seq_sink_t *o)
{
    const tpat_t *tp = tpat(s, t);
    int k, len = pat_len(tp), nramp = 0;
    if (!lane_masks_ok)
        lane_masks_make(s);
    for (k = lane_next(t, 0); k >= 0; k = lane_next(t, k + 1)) {   /* a new page: what another page's lane holds (a lock,
                                                      * a ramp) goes to this page's lane of the same parameter, first */
        const lane_t *l = &s->P->lane[k];
        lane_rt_t *r = &s->lrt[k], *n;
        int j;
        if (!l->used || l->trk != t || l->pat != s->ppat[t] || lane_on(l, p) || r->gen != l->gen ||
            (r->applied == LOCK_NONE && !r->ramp) || lane_is_note(l->param) || (j = lane_sib(s, t, l, p)) < 0)
            continue;
        n = &s->lrt[j];
        if (n->gen != s->P->lane[j].gen) {   /* (as the loop below would: a fresh runtime) */
            lane_forget(s, n, o);
            n->gen = s->P->lane[j].gen;
            n->trk = l->trk;
            n->param = l->param;
        }
        n->applied = r->applied, n->ramp = r->ramp, n->from = r->from, n->to = r->to;
        n->len = r->len, n->hold = r->hold, n->age = r->age;
        r->applied = LOCK_NONE, r->ramp = 0;
    }
    for (k = lane_next(t, 0); k >= 0; k = lane_next(t, k + 1)) {   /* (the track's lanes: lane_mask) */
        const lane_t *l = &s->P->lane[k];
        lane_rt_t *r = &s->lrt[k];
        if (!l->used || l->trk != t)
            continue;
        if (r->gen != l->gen) {
            lane_forget(s, r, o);     /* the slot was reused: the old lane's value goes back to the knob */
            r->gen = l->gen;
            r->trk = l->trk;
            r->param = l->param;
        }
        if (!lane_is_note(l->param) && l->pat != s->ppat[t]) {   /* another pattern's lane: the knob has it */
            lock_put(s, t, l, r, LOCK_NONE, o);
            r->ramp = 0;
        }
    }
    /* (the releases are done first: one that ran after this pattern's lane on the same parameter put its lock would undo it) */
    for (k = lane_next(t, 0); k >= 0; k = lane_next(t, k + 1)) {
        const lane_t *l = &s->P->lane[k];
        lane_rt_t *r = &s->lrt[k];
        int v, q, d;
        if (!l->used || l->trk != t || lane_is_note(l->param) || l->pat != s->ppat[t])
            continue;                 /* (a drum step's note and its sounds' velocities: fire_notes reads them) */
        v = lane_on(l, p) ? l->val[LV(p)] : LOCK_NONE;   /* (another page's lane: none here, as an unlocked step) */
        if (v == LOCK_NONE) {
            if (!tp->shape && !step_empty(pat_st(s->P, tp, p)))
                lock_put(s, t, l, r, LOCK_NONE, o);   /* a step that plays, unlocked: the knob's value */
            continue;                 /* (shape: holds, or keeps ramping toward the next lock) */
        }
        r->ramp = 0;
        lock_put(s, t, l, r, v, o);
        if (!tp->shape || nramp >= RAMP_MAX)
            continue;
        {
            int sib[NQUART], w = LOCK_NONE;          /* (the lanes of the pattern's pages, found once) */
            for (int g = 0; g < NQUART; g++)
                sib[g] = g == lane_page(l) ? k : g * PAGE_STEPS < len ? lane_sib(s, t, l, g * PAGE_STEPS) : -1;
            for (d = 1; d < len; d++) {   /* the next locked step */
                q = (p + d) % len;
                if (sib[q / PAGE_STEPS] >= 0 && (w = s->P->lane[sib[q / PAGE_STEPS]].val[LV(q)]) != LOCK_NONE)
                    break;
            }
            if (d >= len || w == v)
                continue;
            q = w;                    /* (its value) */
        }
        r->from = (uint8_t)v;
        r->to = (uint8_t)q;
        r->len = (L >> 8) * (uint32_t)d;
        r->hold = r->len / 100u * (100u - (tp->shape > 100 ? 100u : tp->shape));
        r->age = 0;
        r->ramp = 1;
        nramp++;
    }
}

/* the lock ramps, a pattern's (shape) and a MOD lane's glide (RT_MOD): once a block, at its start (k 0: engine.c's
 * first call), never cutting the block. Their targets glide between: a synth's cutoff, resonance, engine knobs and
 * gains (~10 ms), the effects' knobs, the master's values and filters. (A pattern's ramps cut the stretches at
 * SY_CHUNK until 2026-11-26, four a block: rendered both ways, a ramp on a knit's cutoff, resonance, volume, level,
 * pan, a send, its wave, a kit's dynamic filter (low cut, compressor, drive, high cut), level and pan: the worst 2 ms
 * of the 8 kHz high-passed sound within 0.6 dB of the chunks', the two within -40 dB on a synth) */
static void locks_tick(seq_t *s, uint32_t k, const seq_sink_t *o)
{
    int i;
    for (i = 0; i < NLANE; i++) {
        lane_rt_t *r = &s->lrt[i];
        const lane_t *l;
        if (!r->ramp && r->applied == LOCK_NONE)
            continue;                 /* (at rest: forgetting it, or a ramp, would do nothing) */
        l = &s->P->lane[i];
        if (lane_gone(l, r)) {
            lane_forget(s, r, o);
            continue;
        }
        if (!r->ramp)
            continue;
        r->age += k;
        if (k)
            continue;
        if (r->age >= r->len) {
            lock_put(s, l->trk, l, r, r->to, o);
            r->ramp = 0;
        } else if (r->age > r->hold && r->len > r->hold) {
            int num = (int)((r->age - r->hold) >> 4), den = (int)((r->len - r->hold) >> 4);   /* samples >> 4: the product stays in an int */
            const int sh = lane_is_mod(l) ? lane_shape(l) : LS_LINEAR;
            int v;
            if (den < 1)
                den = 1;
            if (sh <= LS_LINEAR)
                v = (int)r->from + ((int)r->to - (int)r->from) * num / den;
            else                          /* a MOD lane's curve over the time left (lane_curve) */
                v = (int)r->from + (int)((float)((int)r->to - (int)r->from) * lane_curve(sh, (float)num / (float)den));
            lock_put(s, l->trk, l, r, v, o);
        }
    }
}

static void locks_release(seq_t *s, const seq_sink_t *o)
{
    int i;
    for (i = 0; i < NLANE; i++) {
        lane_rt_t *r = &s->lrt[i];
        const lane_t *l = &s->P->lane[i];
        if (!lane_gone(l, r)) {
            r->ramp = 0;
            lock_put(s, l->trk, l, r, LOCK_NONE, o);
        } else
            lane_forget(s, r, o);
    }
}

/* ------------------------------------------------------- the MOD track --- */
static uint32_t adv_k;                /* seq_advance's stretch (samples): a glide starting at its end counts from there */
/* (seq.h seq_mod_hand, pattern.h AUX_MOD) its lanes are pool lanes on the MOD pattern the scene picks; mod_tick steps
 * them on the sixteenths, mod_step applies a step, locks_tick runs their glides with the locks' ramps */
static int mod_active(const seq_t *s, int k)       /* lane k's place among the lanes playing, -1 none */
{
    for (int i = 0; i < s->mod_n; i++)
        if (s->mod_lane[i] == k)
            return i;
    return -1;
}
/* what the pattern's own lanes hold on target (trk, param) now (a lock in force, waiting while a MOD lane holds it),
 * LOCK_NONE: the knob's */
static int mod_under(const seq_t *s, int trk, int param)
{
    if (trk >= NSEQT)
        return LOCK_NONE;
    for (int k = 0; k < NLANE; k++) {
        const lane_t *l = &s->P->lane[k];
        if (l->used && l->trk == trk && l->param == param && s->lrt[k].gen == l->gen && s->lrt[k].applied != LOCK_NONE)
            return s->lrt[k].applied;
    }
    return LOCK_NONE;
}
/* lane i lets go of its target (a hand on its knob, a mute, "-", a pattern without it, the lane gone): the pattern's
 * lock in force, or the knob's value, back (the target glides there: its own slew) */
static void mod_let_go(seq_t *s, int i, const seq_sink_t *o)
{
    lane_rt_t *r = &s->lrt[s->mod_lane[i]];
    int trk = s->mod_tgt[i] >> 9, param = s->mod_tgt[i] & 511, u;
    s->mod_own &= (uint8_t)~(1u << i);
    r->ramp = 0;
    u = mod_under(s, trk, param);
    if (r->applied != LOCK_NONE || u != LOCK_NONE) {
        r->applied = LOCK_NONE;
        if (o->lock)
            o->lock(o->ctx, trk, param, u);
    }
}
/* the value lane i's target has now: the lane's own, the pattern's lock in force, the knob's */
static int mod_now(const seq_t *s, int i)
{
    const lane_rt_t *r = &s->lrt[s->mod_lane[i]];
    int trk = s->mod_tgt[i] >> 9, param = s->mod_tgt[i] & 511, u;
    if (r->applied != LOCK_NONE)
        return r->applied;
    if ((u = mod_under(s, trk, param)) != LOCK_NONE)
        return u;
    if (trk == MODT_MST)
        return s->mst && param < 32 ? s->mst[param] : 64;
    return trk < NALLTRK && param < NTP ? s->par[trk][param] : 0;
}
int seq_mod_value(const seq_t *s, int trk, int param)
{
    int i = mod_owner(s, trk, param);
    return i < 0 || s->lrt[s->mod_lane[i]].applied == LOCK_NONE ? -1 : s->lrt[s->mod_lane[i]].applied;
}
/* the lanes of MOD pattern np (-1 none) read: the ones staying keep their state; the others let go, unless a lane of
 * the new pattern has the same target: that one carries on from the value (it holds it till its own values) */
static void mod_read(seq_t *s, int np, const seq_sink_t *o)
{
    uint8_t ix[NMODL], own = 0, held = 0;
    uint16_t tg[NMODL];
    int n = np >= 0 && np < NPATT ? mod_lanes(s->P->lane, np, ix) : 0, i, j, k;
    for (j = 0; j < n; j++)
        tg[j] = (uint16_t)(lane_mod_tgt(&s->P->lane[ix[j]]) << 9 | s->P->lane[ix[j]].param);
    for (i = 0; i < s->mod_n; i++) {
        for (j = 0; j < n && ix[j] != s->mod_lane[i]; j++)
            ;
        if (j < n) {
            own |= (uint8_t)((s->mod_own >> i & 1u) << j);
            held |= (uint8_t)((s->mod_held >> i & 1u) << j);
            continue;
        }
        for (j = 0; j < n && tg[j] != s->mod_tgt[i]; j++)
            ;
        if (j == n && (s->mod_own >> i & 1u))
            mod_let_go(s, i, o);
    }
    for (j = 0; j < n; j++) {
        const lane_t *l = &s->P->lane[ix[j]];
        lane_rt_t *r = &s->lrt[ix[j]];
        if (r->gen != l->gen || r->trk != (RT_MOD | (uint8_t)lane_mod_tgt(l)) || r->param != l->param) {
            lane_forget(s, r, o);     /* (the slot's last use let go) */
            r->gen = l->gen;
            r->trk = (uint8_t)(RT_MOD | lane_mod_tgt(l));
            r->param = l->param;
        }
        for (k = 0; k < NLANE; k++) {  /* another MOD lane's value on the target: this one's now (it carries on) */
            lane_rt_t *q = &s->lrt[k];
            if (k != ix[j] && (q->trk & RT_MOD) && q->applied != LOCK_NONE &&
                ((q->trk & ~RT_MOD) << 9 | q->param) == tg[j]) {
                if (r->applied == LOCK_NONE)
                    r->applied = q->applied;
                q->applied = LOCK_NONE;
                q->ramp = 0;
                own |= (uint8_t)(1u << j);
            }
        }
    }
    for (j = 0; j < n; j++) {
        s->mod_lane[j] = ix[j];
        s->mod_tgt[j] = tg[j];
    }
    s->mod_n = (uint8_t)n;
    s->mod_own = own;
    s->mod_held = held;
    s->mod_pat = (uint8_t)(np >= 0 && np < NPATT ? np : 0xFF);
    s->mod_epoch = lane_epoch;
}
/* lane i from where the pattern is (its step mod_pos, el samples into it): its last value at or before the step (pv)
 * and its next (q). A glide with a next value ramps from the value now (at a value's own step, from it) to the next
 * over the time left; a step lane, or a glide past its last value, sets the last; before the first a glide ramps from
 * where the target is, a step lane lets go (none: the knob's). Its ramp's value is sent once a block (locks_tick) */
static void mod_plan(seq_t *s, int i, uint32_t el, const seq_sink_t *o)
{
    const modpat_t *mp = &s->P->mod[s->mod_pat % NPATT];
    const int p = s->mod_pos, len = md_len(mp) < 1 ? 1 : md_len(mp) > MOD_STEPS ? MOD_STEPS : md_len(mp), k = s->mod_lane[i];
    const lane_t *l = &s->P->lane[k];
    lane_rt_t *r = &s->lrt[k];
    uint32_t L = (six_q8(s) >> 8) * (uint32_t)mod_scale_six(mp->scale), left;   /* a step, samples */
    int pv, q, gl, v, sib[NQUART];
    if (!l->used || r->gen != l->gen || p >= len)
        return;
    for (int g = 0; g < NQUART; g++)                /* (its pages' lanes: the first is l) */
        sib[g] = g * PAGE_STEPS < len ? mod_lane_pg(s->P->lane, k, g * PAGE_STEPS) : -1;
#define MV(x) (sib[(x) / PAGE_STEPS] < 0 ? (int)LOCK_NONE : (int)s->P->lane[sib[(x) / PAGE_STEPS]].val[LV(x)])
    for (pv = p; pv >= 0 && MV(pv) == LOCK_NONE; pv--)
        ;
    for (q = p + 1; q < len && MV(q) == LOCK_NONE; q++)   /* its next value in this pass */
        ;
    gl = lane_glide(l) && q < len;
    if (pv < 0 && !gl) {              /* (a step lane before its first value) */
        if (s->mod_own >> i & 1u)
            mod_let_go(s, i, o);
        return;
    }
    v = gl && (pv < p || el) ? mod_now(s, i) : MV(pv);
    if (!(s->mod_own >> i & 1u)) {
        s->mod_own |= (uint8_t)(1u << i);   /* (it holds it from here: sent, whatever was there) */
        r->applied = LOCK_NONE;
    }
    r->ramp = 0;
    lock_put(s, l->trk, l, r, v, o);
    left = L * (uint32_t)(q - p);
    left = left > el + 1u ? left - el : 1u;
    if (!gl || MV(q) == v)
        return;
    r->from = (uint8_t)v;
    r->to = (uint8_t)MV(q);
#undef MV
    r->len = left;
    r->hold = 0;
    r->age = 0u - adv_k;              /* (locks_tick adds this call's stretch, which ended here: from 0) */
    r->ramp = 1;
}
/* the step mod_pos begins: each lane with a value there (it takes its target back from a hand), and at step 1 a glide
 * to its first value from where the target is */
static void mod_step(seq_t *s, const seq_sink_t *o)
{
    for (int i = 0; i < s->mod_n; i++) {
        const lane_t *l = &s->P->lane[s->mod_lane[i]];
        if (mod_val_at(s->P->lane, s->mod_lane[i], s->mod_pos) != LOCK_NONE)
            s->mod_held &= (uint8_t)~(1u << i);
        else if (s->mod_pos || !lane_glide(l) || (s->mod_held >> i & 1u))
            continue;
        mod_plan(s, i, 0, o);
    }
}
static int mod_want(const seq_t *s, int sc)          /* scene sc's MOD pattern, -1 none */
{
    int w = (int)s->P->scene_mod[sc % NSCENE] - 1;
    return w >= NPATT ? -1 : w;
}
static int mod_cur(const seq_t *s) { return s->mod_pat < NPATT ? s->mod_pat : -1; }
/* a sixteenth (six_tick; line: a bar line): a restart (a start, a scene with another MOD pattern) or the scene's MOD
 * pattern picked anew at the bar line from step 1, else the next step when the step's sixteenths are done */
static void mod_tick(seq_t *s, int line, const seq_sink_t *o)
{
    int want = mod_want(s, s->scene), len;
    if (s->mod_new || (line && want != mod_cur(s))) {
        s->mod_new = 0;
        mod_read(s, want, o);
        s->mod_pos = 0;
        s->mod_six = 0;
    } else {
        if (s->mod_pat >= NPATT)
            return;
        if (++s->mod_six < mod_scale_six(s->P->mod[s->mod_pat].scale))
            return;
        s->mod_six = 0;
        s->mod_pos++;
    }
    if (s->mod_pat >= NPATT)
        return;
    len = md_len(&s->P->mod[s->mod_pat]);
    if (s->mod_pos >= (len < 1 ? 1 : len > MOD_STEPS ? MOD_STEPS : len))
        s->mod_pos = 0;
    if (!(s->mute >> MOD_BIT & 1u))
        mod_step(s, o);
}
/* each call (seq_advance, after the steps): lanes added or removed read again; the mute lets go (reverting), its end
 * and an edit (seq.h mod_edit) plan the lanes again from where the pattern is */
static void mod_update(seq_t *s, const seq_sink_t *o)
{
    int m = s->mute >> MOD_BIT & 1u, i;
    if (s->mod_pat < NPATT && s->mod_epoch != lane_epoch) {   /* (lanes added or removed) */
        mod_read(s, s->mod_pat, o);
        s->mod_edit = 1;
    }
    if (m) {
        for (i = 0; i < s->mod_n; i++)
            if (s->mod_own >> i & 1u)
                mod_let_go(s, i, o);
    } else if (s->mod_muted)
        s->mod_edit = 1;
    s->mod_muted = (uint8_t)m;
    if (s->mod_edit && !m && s->playing && !s->mod_new && s->mod_pat < NPATT) {
        uint32_t six = six_q8(s) >> 8, to = s->six_to_next >> 8,
                 el = (uint32_t)s->mod_six * six + (to < six ? six - to : 0);
        for (i = 0; i < s->mod_n; i++)
            if (!(s->mod_held >> i & 1u))
                mod_plan(s, i, el, o);
    }
    s->mod_edit = 0;
}
/* the knobs turned by hand (seq_mod_hand): a lane playing lets go until its next value; a lane not playing lets go */
static void mod_hands(seq_t *s, const seq_sink_t *o)
{
    for (int h = 0; h < s->mod_hn; h++)
        for (int k = 0; k < NLANE; k++) {
            lane_rt_t *r = &s->lrt[k];
            int i, trk = r->trk & ~RT_MOD;
            if (!(r->trk & RT_MOD) || (trk << 9 | r->param) != s->mod_hq[h])
                continue;
            if ((i = mod_active(s, k)) >= 0) {
                s->mod_held |= (uint8_t)(1u << i);
                mod_let_go(s, i, o);
            } else if (r->applied != LOCK_NONE) {
                r->applied = LOCK_NONE;
                r->ramp = 0;
                if (o->lock)
                    o->lock(o->ctx, trk, r->param, mod_under(s, trk, r->param));
            }
        }
    s->mod_hn = 0;
}
void seq_mod_hand(seq_t *s, int trk, int param)
{
    uint16_t key = (uint16_t)(trk << 9 | param);
    for (int i = 0; i < s->mod_hn; i++)
        if (s->mod_hq[i] == key)
            return;
    if (s->mod_hn < 4)
        s->mod_hq[s->mod_hn++] = key;
}

/* ------------------------------------------------------------- the bend --- */
static void bend_start(seq_t *s, int t, int sh, uint32_t L)
{
    seq_trk_t *tr = &s->t[t];
    tr->bend_amp = 200;
    if (sh == 8)
        sh = (int)(rng_next(&tr->rng) % 8u);
    else if (sh >= 9) {
        sh = 0;
        tr->bend_amp = (int16_t)((int)(rng_next(&tr->rng) % 401u) - 200);
    }
    tr->bend_shape = (uint8_t)sh;
    tr->bend_t = 0;
    tr->bend_len = L >> 8;
    tr->bend_on = 1;
}

static int bend_cents(const seq_trk_t *tr)
{
    uint32_t x = tr->bend_len ? tr->bend_t * 256u / tr->bend_len : 255u;
    int tri, amp = tr->bend_amp, c = 0;
    if (x > 255u)
        x = 255u;
    tri = x < 128u ? (int)x * 2 : (int)(255u - x) * 2;
    switch (tr->bend_shape) {
    case 0: c = -amp * tri / 256; break;                      /* down-up */
    case 1: c = amp * tri / 256; break;                       /* up-down */
    case 2: c = -amp * (tri * tri / 256) / 256; break;        /* bump down */
    case 3: c = amp * (tri * tri / 256) / 256; break;         /* bump up */
    case 4: c = amp * SIN32[(x * 3u >> 3) & 31u] * (int)x / (127 * 256); break;            /* spring out */
    case 5: c = amp * SIN32[(x * 3u >> 3) & 31u] * (int)(255u - x) / (127 * 256); break;   /* spring in */
    case 6: c = -amp * (int)x / 256; break;                   /* fade down */
    default: c = amp * (int)x / 256; break;                   /* fade up */
    }
    return c;
}

static void bend_tick(seq_t *s, int t, uint32_t k, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    int c;
    if (!tr->bend_on)
        return;
    tr->bend_t += k;
    if (tr->bend_t >= tr->bend_len) {
        tr->bend_on = 0;
        c = 0;
    } else
        c = bend_cents(tr);
    if (c != tr->bend_last || !tr->bend_last_set) {
        tr->bend_last = (int16_t)c;
        tr->bend_last_set = 1;
        if (o->bend)
            o->bend(o->ctx, t, c);
    }
}

/* ------------------------------------------------------------ the bar --- */
static void scene_read(seq_t *s, int k, uint8_t *next)
{
    const scene_t *sc = &s->P->scene[k];
    int t;
    for (t = 0; t < NSEQT; t++)
        next[t] = sc->pat[t] < NPATT ? sc->pat[t] : 0;
    s->mute = sc->mute;
    for (t = 0; t < NKITM; t++)
        s->kmute[t] = sc->kmute[t];
    s->brain_key = (uint8_t)(sc->brain_key % 12);
    s->brain_scale = sc->brain_scale < NBS ? sc->brain_scale : BS_MAJOR;
    s->brain_deg = sc->brain_deg;
    brain_chord_from_deg(s);              /* a scene stores the degree, not the chord: the triad on it */
    s->wv_ppat = (uint8_t)(sc->weave % NPATT);
    s->scene = (uint8_t)k;
    s->morph = 0;
}

/* the scene morph: a track the target scene mutes keeps playing, thinned by the percent; one it unmutes stays silent,
 * its steps let through by the percent. A step's roll is a function of the track, pass and position only (the same
 * steps every run), and a step let through at one percent is let through at every higher one. */
#define MORPH_SEED 0x6D0F27BDu
static int morph_muted(const seq_t *s, int t, uint32_t mo)
{
    const seq_trk_t *tr = &s->t[t];
    uint32_t m = s->mute >> t & 1u;
    if ((m ^ s->P->scene[(mo >> 8) % NSCENE].mute >> t) & 1u) {
        uint32_t roll = st_hash(MORPH_SEED ^ (uint32_t)t << 24 ^ (uint32_t)tr->pass << 8 ^ tr->pos) % 100u;
        m ^= roll < (mo & 0xFFu);
    }
    return m || punch_muted(s, t);
}
static inline int muted_now(const seq_t *s, int t)
{
    uint32_t mo = s->morph;
    if (mo)
        return morph_muted(s, t, mo);
    return (s->mute >> t & 1u) || punch_muted(s, t);
}

static int song_plays(const seq_t *s) { return s->song_on && s->P->song.len > 0; }

/* sixteenths to the next scene change, the one starting now counted (0: none known). The song's: the end of the
 * slots playing this scene (a slot with the same scene after it carries on; the song's end, unlooped, is one); a
 * scene cued: its bar line, or track 1's span's end */
static uint32_t to_change(const seq_t *s)
{
    uint32_t in_bar = 16u - (s->step_tick & 15u);
    if (song_plays(s)) {
        const song_t *sg = &s->P->song;
        int k = s->song_pos < sg->len ? s->song_pos : 0, n, sc = sg->slot[k].scene;
        uint32_t left = (s->song_rep > 1 ? s->song_rep - 1u : 0u) * 16u + in_bar;
        for (n = 0; n < sg->len; n++) {
            if (++k >= sg->len) {
                if (!sg->loop)
                    return left;
                k = 0;
            }
            if (sg->slot[k].scene != sc)
                return left;
            left += (sg->slot[k].rep ? sg->slot[k].rep : 1u) * 16u;
        }
        return 0;
    }
    if (s->cue < NSCENE && s->cue != s->scene)
        return !s->cue_end ? in_bar : s->bar_len > s->bar_six ? s->bar_len - s->bar_six : 1u;
    return 0;
}

/* the riser, once a sixteenth: rising into the nearest slot ahead with a RISE whose bars reach here, else the tail of
 * the slot playing (from its start, if it has a riser) */
static void riser_plan(seq_t *s)
{
    static const uint8_t RISE_SIX[NRISE] = {0, 16, 32, 64}, TAIL_SIX[NTAIL] = {0, 4, 16, 32};
    const song_t *sg = &s->P->song;
    int k, j, n;
    uint32_t left, rep, gone;
    s->rise_kind = 0;
    if (!song_plays(s))
        return;
    k = s->song_pos < sg->len ? s->song_pos : 0;
    rep = sg->slot[k].rep ? sg->slot[k].rep : 1u;
    left = (s->song_rep > 1 ? s->song_rep - 1u : 0u) * 16u + 16u - (s->step_tick & 15u);   /* (to slot k's end, this one
                                                                                             * counted) */
    gone = rep * 16u > left ? rep * 16u - left : 0u;                  /* (since its start, before this one) */
    for (j = k, n = 0; n < sg->len; n++) {
        uint32_t len, r;
        if (++j >= sg->len) {
            if (!sg->loop)
                break;
            j = 0;
        }
        len = RISE_SIX[sg->slot[j].rise];
        if (len && left <= len) {
            s->rise_at = (uint16_t)(len - left);
            s->rise_len = (uint16_t)len;
            s->rise_kind = 1;
            return;
        }
        r = sg->slot[j].rep ? sg->slot[j].rep : 1u;
        if (left + r * 16u > 64u)
            break;
        left += r * 16u;
    }
    if (sg->slot[k].rise && gone < TAIL_SIX[slot_tail(&sg->slot[k])]) {
        s->rise_at = (uint16_t)gone;
        s->rise_len = TAIL_SIX[slot_tail(&sg->slot[k])];
        s->rise_kind = 2;
    }
}

/* looping a change: the slot the loop starts in and the bars already gone in it (*from, *bars_in); its length in bars
 * (0: nothing to loop). The lead-in counts back across slots (past the first: from the song's end, if it loops);
 * the bars after the change end with the song, if it ends first */
static int cl_plan(const seq_t *s, int *from, int *bars_in)
{
    const song_t *sg = &s->P->song;
    int k = s->cl_slot, need = s->cl_lead, i = k, n, after = 0;
    if (k >= sg->len)
        return 0;
    *from = k;
    *bars_in = 0;
    for (n = 0; need > 0 && n < sg->len; n++) {
        int r;
        if (--i < 0) {
            if (!sg->loop)
                break;
            i = sg->len - 1;
        }
        if (i == k)
            break;
        r = sg->slot[i].rep ? sg->slot[i].rep : 1;
        *from = i;
        if (r >= need) {
            *bars_in = r - need;
            need = 0;
        } else
            need -= r;
    }
    n = s->cl_lead - need;            /* (the lead-in there is) */
    for (i = k, need = CL_AFTER; need > 0 && i < sg->len; i++) {
        int r = sg->slot[i].rep ? sg->slot[i].rep : 1;
        after += r < need ? r : need;
        need -= r;
    }
    if (need > 0 && sg->loop)
        after += need;
    return n + after;
}

/* the start, or the bar's end: the song, a cued scene or cued patterns decide each track's next
 * pattern. Returns the tracks whose pattern changed (bit t); *end = the song (its loop off) is over */
static uint32_t bar_end(seq_t *s, int start, const seq_sink_t *o, int *end)
{
    uint8_t next[NSEQT];
    uint32_t changed = 0;
    int t, scene_now = -1;
    for (t = 0; t < NSEQT; t++)
        next[t] = s->ppat[t];
    if (song_plays(s)) {
        const song_t *sg = &s->P->song;
        int k = s->song_pos < sg->len ? s->song_pos : 0;   /* (a start: the slot song_pos names, the UI's pick) */
        if (start) {
            s->song_rep = sg->slot[k].rep ? sg->slot[k].rep : 1;
        } else if (s->song_rep > 1) {
            s->song_rep--;
        } else {
            k = s->song_pos + 1;
            if (k >= sg->len) {
                if (!sg->loop) {
                    *end = 1;
                    k = s->song_pos;
                } else
                    k = 0;
            }
            s->song_rep = sg->slot[k].rep ? sg->slot[k].rep : 1;
        }
        s->song_pos = (uint8_t)k;
        scene_now = sg->slot[k].scene;               /* (5 bits: always a scene) */
        s->cue = 0xFF;
    } else if (s->cue < NSCENE) {
        scene_now = s->cue;
        s->cue = 0xFF;
    }
    if (scene_now >= 0 && mod_want(s, scene_now) != mod_cur(s))   /* (the same MOD pattern: it carries on) */
        s->mod_new = 1;
    if (scene_now >= 0 && (start || scene_now != s->scene || song_plays(s))) {
        scene_read(s, scene_now, next);
        if (o->scene)
            o->scene(o->ctx, scene_now);
    }
    for (t = 0; t < NSEQT; t++)
        if (s->pcue[t] < NPATT) {
            next[t] = s->pcue[t];
            s->pcue[t] = 0xFF;
        }
    for (t = 0; t < NSEQT; t++)
        if (next[t] != s->ppat[t]) {
            s->ppat[t] = next[t];
            changed |= 1u << t;
        }
    return changed;
}

static void bar_len_update(seq_t *s)
{
    const tpat_t *p = tpat(s, 0);
    uint32_t span = (uint32_t)loop_len(p) * (uint32_t)ts_halves(p) / 2u;
    s->bar_len = span < 16u ? 16u : span;
}

static int ext_tps(const seq_t *s, int t)   /* external clock ticks a step of track t */
{
    return 3 * ts_halves(tpat(s, t));
}

static void ext_arm(seq_t *s, int t) { s->t[t].ext_ticks = (uint8_t)(ext_tps(s, t) - 1); }   /* the next tick fires */

/* now, in half-sixteenths since the start, Q8: the clock every track's phase is counted on */
static uint32_t now_h8(const seq_t *s)
{
    uint32_t six = six_q8(s) >> 9, frac = 0;            /* (six: samples a 1/512 of a sixteenth, Q8) */
    if (s->six_to_next != NEVER && six)
        frac = s->six_to_next / six;
    if (frac > 512u)
        frac = 512u;
    return (s->step_tick << 9) - frac;
}
/* half-sixteenths (Q8) to samples (Q8), without overflowing */
static uint32_t h8_to_q8(const seq_t *s, uint32_t h8)
{
    uint32_t six = six_q8(s), hi = six >> 9, lo = six & 511u;
    return h8 * hi + (h8 * lo >> 9);
}
static void origins_zero(seq_t *s)                       /* the transport (re)starts: every track's step 1 is now */
{
    for (int t = 0; t < NSEQT; t++)
        s->t[t].origin_h8 = 0;
}

static void kit_rt_clear(seq_t *s, int t)    /* no pulse, hold or ratchet running (a stop, a reset) */
{
    if (t >= NTRK)
        return;
    for (int i = 0; i < NDRUM; i++) {
        s->krt[t][i].stall = 0;
        s->krt[t][i].n = 0;
        s->krt[t][i].flam = 0;
    }
    s->ksub[t] = 0;
}
/* the scale or the length changed under a running track: put it where it would be had it always run so since
 * its step 1. On that grid now: that step plays now; between two of its steps: the next one, on time. */
static void resync(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    const tpat_t *tp = tpat(s, t);
    uint32_t h = (uint32_t)ts_halves(tp), len = (uint32_t)loop_len(tp), d = h << 8, e, g, rem, k;
    if (!tr->started || !tr->grid_h || (tr->grid_h == h && tr->grid_len == len - 1u))
        return;
    tr->grid_h = (uint8_t)h;
    tr->grid_len = (uint8_t)(len - 1u);
    if (s->ext || tr->to_next == NEVER)
        return;
    e = now_h8(s) - tr->origin_h8;
    g = e / d;
    rem = e - g * d;
    k = rem < 16u ? g : g + 1u;              /* (just past one of its steps, by a block or so: that step, now) */
    tr->stall = 0;
    kit_rt_clear(s, t);
    tr->loop_on = 0;
    tr->off_q8 = 0;
    tr->jump_to = (uint16_t)(loop_from(tp) + k % len);
    {   /* timed from the next sixteenth, whose time is exact (a track's step 1 is always on a sixteenth) */
        uint32_t target = tr->origin_h8 + k * d, b6 = s->step_tick << 9, half = six_q8(s) >> 1;
        if (target >= b6)
            tr->to_next = s->six_to_next + h8_to_q8(s, target - b6);
        else
            tr->to_next = s->six_to_next > half ? s->six_to_next - half : 0u;   /* the half before it */
        if (rem < 16u)
            tr->to_next = 0;
    }
}

static void track_reset(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    int k;
    tr->started = 0;
    tr->start_at = 0;
    tr->pos = 0;
    tr->grid_h = tr->grid_len = 0;
    tr->origin_h8 = now_h8(s);
    tr->pass = 0;
    tr->st_seed_pit = st_hash(0x1234567u ^ (uint32_t)(t + 1) * 0x9E3779B9u);
    tr->st_seed_rh = st_hash(0x89ABCDEFu ^ (uint32_t)(t + 1) * 0x85EBCA6Bu);
    tr->st_cycle = 0;
    tr->st_cyc = 0;
    tr->st_step = 0;
    tr->st_pool_epoch = 0;
    tr->st_pool_lane = 0xFF;
    tr->st_cover = 0;
    tr->st_last_note = 0;
    tr->stall = 0;
    tr->ratchet = tr->ratchets = 0;
    kit_rt_clear(s, t);
    tr->jump_to = 0xFFFF;
    tr->bq_go = 0xFF;
    tr->loop_on = 0;
    tr->ramp_deg = 0;
    skip_clear(tr);
    tr->sub_to_next = NEVER;
    ext_arm(s, t);                    /* the first clock is the downbeat */
    tr->off_q8 = 0;
    tr->age = 0;
    for (k = 0; k < NSC; k++)
        tr->act[k] = 0;
}

static void restart(seq_t *s, uint32_t tracks)   /* tracks whose pattern switched: from step 1 */
{
    int t;
    for (t = 0; t < NSEQT; t++) {
        if (!(tracks >> t & 1u))
            continue;
        track_reset(s, t);
        s->t[t].to_next = s->ext ? NEVER : 0;
    }
    if (tracks & 1u) {
        bar_len_update(s);
        s->bar_six = 0;
        s->bar_fresh = 1;
    }
}

/* ------------------------------------------------------------- a step --- */
/* the next step: a jump, the punch loop's span, or the next one; wrapped = a new pass begins (the
 * pattern's end, the loop going back to its start, or a jump back or stay: a jump loop counts its passes, so
 * the conditions, skips and ramps keep moving inside it) */
static int next_pos(seq_t *s, int t, int *wrapped, int commit)
{
    seq_trk_t *tr = &s->t[t];
    int len = pat_len(tpat(s, t)), p = tr->pos, n;
    *wrapped = 0;
    if (tr->bq_go != 0xFF) {                          /* a bar jump or loop waits for the bar line (every 16 steps, the loop's or the pattern's end) */
        int f, e;
        pat_loop(tpat(s, t), &f, &e);
        if ((p + 1) % 16 == 0 || p + 1 >= e) {
            tpat_t *tp = tpat(s, t);
            n = tr->bq_go % len;
            *wrapped = n <= p;
            if (!commit)
                return n;
            if (tp->lstart != tr->bq_f || tp->lend != tr->bq_e)
                s->crop_dirty = 1;
            tp->lstart = tr->bq_f;
            tp->lend = tr->bq_e;
            tr->grid_len = (uint8_t)(loop_len(tp) - 1);
            tr->bq_go = 0xFF;
            tr->jump_to = 0xFFFF;
            return n;
        }
    }
    if (tr->jump_to != 0xFFFF) {
        n = tr->jump_to % len;
        tr->jump_to = 0xFFFF;
        *wrapped = n <= p;
        return n;
    }
    if ((s->rec_extend || s->ext_ok) && s->ext_noted && s->rec && s->playing && !s->count_in && !s->rec_wait &&
        t == s->rec_target &&
        !(t < NTRK && tr->loop_on)) {                 /* extend: at the pattern's end (not a crop of it) a bar more */
        tpat_t *tp = tpat(s, t);
        int f, e;
        pat_loop(tp, &f, &e);
        if (f == 0 && e == len && p + 1 == len && len < NSTEP) {
            if (commit) {
                if (!s->ext_len0) {
                    s->ext_len0 = (uint8_t)len;
                    s->ext_trk = (uint8_t)t;
                    s->ext_pat = s->ppat[t];
                }
                tp_len_set(tp, (len / 16 * 16 + 16 > NSTEP ? NSTEP : len / 16 * 16 + 16));
            }
            return p + 1;
        }
    }
    if (t < NTRK && tr->loop_on) {
        int from = tr->loop_from % len, end = from + (tr->loop_span ? tr->loop_span : 1);
        n = p + 1;
        if (n >= len || n >= end || n <= from) {
            n = from;
            *wrapped = 1;
        }
        return n;
    }
    return loop_after(tpat(s, t), p, wrapped);
}

static void jump_set(seq_t *s, int t, int cv, int p)
{
    seq_trk_t *tr = &s->t[t];
    int len = loop_len(tpat(s, t)), from = loop_from(tpat(s, t)), n, beats = (len + 3) / 4;
    if (cv == SC_RANDOM_VAL) {                                /* any beat of the pattern, or one of the five moves */
        int r = (int)(rng_next(&tr->rng) % (uint32_t)(beats + 5));
        cv = r < beats ? (r < 4 ? r : r + 6) : r - beats + 4;
    }
    switch (cv) {
    case 0: case 1: case 2: case 3: n = from + cv * 4; break;
    case 4: n = p + 2; break;                                 /* one forward: skip the next */
    case 5: n = p - 1; break;                                 /* one back */
    case 6: n = (rng_next(&tr->rng) & 1u) ? p + 2 : p - 1; break;
    case 7: n = p; break;                                     /* stay */
    case 8: {                                                 /* align: where the bar says the track would be */
        int h = ts_halves(tpat(s, t));
        n = from + (int)(((s->bar_six + 1u) * 2u) / (uint32_t)h);
        break;
    }
    default: n = from + (cv - 6) * 4; break;                         /* 10..21: to 17, 21 .. 61 */
    }
    tr->jump_to = (uint16_t)(from + (((n - from) % len) + len) % len);
}

/* a sound recorded onto a kit step it was not on: none of the settings it had there before it was taken off (its own
 * hit settings, velocity and pitch: it plays as played, by the step's). A byte a lane, written whole */
static void kit_rec_fresh(seq_t *s, int t, int p, int sound)
{
    for (int k = 0; k < NLANE; k++) {
        lane_t *l = &s->P->lane[k];
        if (lane_on(l, p) && l->trk == t && l->pat == s->ppat[t] &&
            (l->param == LANE_HIT0 + (unsigned)(sound - 1) || l->param == LANE_VEL0 + (unsigned)(sound - 1) ||
             l->param == LANE_TUNE0 + (unsigned)(sound - 1)))
            l->val[LV(p)] = LOCK_NONE;
    }
}

/* ------------------------------------------------------------ a kit's hits --- */
/* Each sound of a kit plays by its own condition and tricks when it has hit settings of its own (a LANE_HIT0 lane);
 * the step's sounds without them play by the step's, rolled once for them all (as one hit: together). A sound's
 * ratchets, flam, pulse or hold and velocity trick run in s->krt; a jump moves the track, a bend bends the kit (the
 * first of the step's to play has them); ramps, random, glide and tonality do nothing on a kit */
typedef struct { uint8_t ok, pulse, hold, mul, vel, bend, jump, flam; } kit_g_t;   /* a hit's tricks: value + 1 */
static void kit_g_of(const uint8_t *act, int ok, kit_g_t *g)
{
    g->ok = (uint8_t)ok;
    g->pulse = act[SC_PULSE];
    g->hold = act[SC_HOLD];
    g->mul = act[SC_MULTIPLY];
    g->vel = act[SC_VELOCITY];
    g->bend = act[SC_BEND];
    g->jump = act[SC_JUMP];
    g->flam = act[SC_FLAM];
}
/* the track's kit lanes on its pattern: each sound's own velocity and pitch lanes (vl, tl: -1 none) and hit settings
 * at step p (hs, 0 none), found in one pass (lane_mask) */
static void kit_lanes(seq_t *s, int t, int p, int8_t *vl, int8_t *tl, const hit_t **hs)
{
    int i;
    for (i = 0; i < NDRUM; i++) {
        vl[i] = -1;
        if (tl)
            tl[i] = -1;
        if (hs)
            hs[i] = 0;
    }
    if (!lane_masks_ok)
        lane_masks_make(s);
    for (i = lane_next(t, 0); i >= 0; i = lane_next(t, i + 1)) {
        const lane_t *l = &s->P->lane[i];
        if (!lane_on(l, p) || l->trk != t || l->pat != s->ppat[t])
            continue;
        if (l->param >= LANE_VEL0 && l->param < LANE_VEL0 + NDRUM)
            vl[l->param - LANE_VEL0] = (int8_t)i;
        else if (tl && l->param >= LANE_TUNE0 && l->param < LANE_TUNE0 + NDRUM)
            tl[l->param - LANE_TUNE0] = (int8_t)i;
        else if (hs && lane_is_hit(l->param) && l->val[LV(p)] < NHIT && !hit_plain(&s->P->hit[l->val[LV(p)]]))
            hs[l->param - LANE_HIT0] = &s->P->hit[l->val[LV(p)]];
    }
}
static int kit_tune(seq_t *s, int t, int p, int sound)   /* a sound's pitch on step p: its own, else the step's */
{
    int own = step_tune_own(s->P->lane, t, s->ppat[t], p, sound);
    return own != LOCK_NONE ? own - TUNE_0 : step_tune(s->P->lane, t, s->ppat[t], p);
}
/* the hits of the sounds in m on step p, each with its tricks in krt (its ratchet krt.i: 0 the step's own) */
static void kit_emit(seq_t *s, int t, const step_t *st, int p, uint32_t L, uint32_t m, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    const tpat_t *tp = tpat(s, t);
    kit_rt_t *R = s->krt[t];
    int base = st->vel ? st->vel : 100, g = groove_vel(s, t, p, base), semi = step_tune(s->P->lane, t, s->ppat[t], p);
    int rv = -1, i;
    int8_t vl[NDRUM], tl[NDRUM];
    uint32_t len0 = st->len ? len_of(L, st->len) : L / 100u * (tp->nlen > 100 ? 100u : tp->nlen);
    kit_lanes(s, t, p, vl, tl, 0);
    for (; m; m &= m - 1u) {
        kit_rt_t *r;
        int v = g, own;
        uint32_t len_q8 = len0;
        i = __builtin_ctz(m);
        r = &R[i];
        if (tr->skip_pos == p && (tr->skip_kit >> i & 1u))
            continue;                 /* (live recording just sounded it) */
        if (r->velk) {
            int k = r->velk - 1;
            if (k == SC_RANDOM_VAL) {
                if (rv < 0)
                    rv = (int)(rng_next(&tr->rng) % 9u);
                k = rv;
            }
            v = SC_VEL[k < 9 ? k : 8];
            if (!v) {                 /* velocity 0: a silent hit */
                if (!r->i)
                    r->svel = 0;
                continue;
            }
        }
        v = echo_vel(s, t, v);
        if (r->flam && !r->i) {       /* a flam's grace: a little over half, short */
            v = v * 11 / 20 > 0 ? v * 11 / 20 : 1;
            if (len_q8 > L / 32u * r->flam)
                len_q8 = L / 32u * r->flam;
        }
        if (r->kind == SC_HOLD && r->stall && r->sp == p)   /* (a gated sound rings over the steps it covers) */
            len_q8 = len_q8 > L * (r->stall + 1u) ? len_q8 : L * (r->stall + 1u);
        if (r->n > 1 && !r->flam && len_q8 > L / r->n)
            len_q8 = L / r->n;
        own = vl[i] >= 0 ? s->P->lane[vl[i]].val[LV(p)] : LOCK_NONE;
        if (own != LOCK_NONE)         /* its own velocity: the step's groove, tricks and echo scale it alike */
            v = v * own / base;
        v = v < 1 ? 1 : v > 127 ? 127 : v;
        if (!r->i)
            r->svel = (uint8_t)v;
        own = tl[i] >= 0 ? s->P->lane[tl[i]].val[LV(p)] : LOCK_NONE;   /* its own pitch, else the step's */
        emit_drum(s, t, i, v, own != LOCK_NONE ? own - TUNE_0 : semi, TAG_STEP | (uint32_t)(r->i * 1024), len_q8, o);
    }
    tr->last_vel = (uint8_t)g;
}
static void kit_sub_next(seq_t *s, int t)   /* the track's next ratchet: the soonest of its sounds' */
{
    uint32_t m = s->ksub[t], e = NEVER;
    for (; m; m &= m - 1u)
        if (s->krt[t][__builtin_ctz(m)].sub < e)
            e = s->krt[t][__builtin_ctz(m)].sub;
    s->t[t].sub_to_next = e;
}
/* one hit's sounds m (the step's sounds without settings of their own, or one with its own) by its tricks g, when it
 * happens; the jump and the bend once a step (*jumped, *bent) */
static void kit_group(seq_t *s, int t, const step_t *st, int p, uint32_t L, uint32_t carry, uint32_t m,
                      const kit_g_t *g, int happens, int *jumped, int *bent, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    kit_rt_t *R = s->krt[t];
    uint32_t b;
    int n;
    if (!happens)
        return;
    if (g->jump && !*jumped) {        /* (a jump works on an empty or muted step, which happens without playing) */
        jump_set(s, t, g->jump - 1, p);
        *jumped = 1;
    }
    if (!m || tr->fill_on)
        return;
    if (muted_now(s, t)) {
        if (o->ghost)
            for (b = m; b; b &= b - 1u)
                o->ghost(o->ctx, t, __builtin_ctz(b), st->vel ? st->vel : 100);
        return;
    }
    if (g->pulse || g->hold) {        /* the trick's step: it covers the next n steps (these sounds of them) */
        int kind = g->pulse ? SC_PULSE : SC_HOLD, cv = (g->pulse ? g->pulse : g->hold) - 1;
        n = cv == SC_RANDOM_VAL ? 1 + (int)(rng_next(&tr->rng) % 9u) : cv + 1;
        for (b = m; b; b &= b - 1u) {
            kit_rt_t *r = &R[__builtin_ctz(b)];
            r->stall = (uint8_t)n;
            r->kind = (uint8_t)kind;
            r->sp = (uint8_t)p;
        }
    }
    n = 1;
    if (g->mul) {
        int cv = g->mul - 1;
        n = cv == SC_RANDOM_VAL ? 1 + (int)(rng_next(&tr->rng) % 9u) : cv + 1;
    }
    for (b = m; b; b &= b - 1u) {
        kit_rt_t *r = &R[__builtin_ctz(b)];
        r->i = 0;
        r->n = (uint8_t)n;
        r->flam = 0;
        r->velk = g->vel;
        if (n > 1)
            r->sub = carry + L / (uint32_t)n;
    }
    if (n > 1)
        s->ksub[t] |= (uint16_t)m;
    else if (g->flam) {               /* the grace now, the sound's own hit a little later */
        int cv = g->flam - 1, gap = cv >= SC_RANDOM_VAL ? 1 + (int)(rng_next(&tr->rng) % 9u) : cv + 1;
        for (b = m; b; b &= b - 1u) {
            kit_rt_t *r = &R[__builtin_ctz(b)];
            r->flam = (uint8_t)gap;
            r->n = 2;
            r->sub = carry + L / 32u * (uint32_t)gap;
        }
        s->ksub[t] |= (uint16_t)m;
    }
    if (g->bend && !*bent) {
        bend_start(s, t, g->bend - 1, L);
        *bent = 1;
    }
    kit_emit(s, t, st, p, L, m, o);
}
/* a kit track's step: the sounds a pulse or hold of their own covers give way (a pulse plays them again), the others
 * play by their hits */
static void kit_step(seq_t *s, int t, const step_t *st, int p, uint32_t L, uint32_t carry, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    kit_rt_t *R = s->krt[t];
    const hit_t *hs[NDRUM];
    int8_t vl[NDRUM];
    kit_g_t gs, gi[NDRUM];
    uint8_t act[NSC];
    uint32_t mask = kit_mask(st), cov = 0, mine = 0, b;
    int i, trig_ok, lock_ok, ok2, lk2, jumped = 0, bent = 0, quiet;
    for (i = 0; i < NDRUM; i++)
        if (R[i].stall) {
            R[i].stall--;
            cov |= 1u << i;
        }
    mask &= ~cov;
    s->ksub[t] = 0;
    kit_lanes(s, t, p, vl, 0, hs);
    for (b = mask; b; b &= b - 1u)
        if (hs[__builtin_ctz(b)])
            mine |= 1u << __builtin_ctz(b);
    resolve_comps(s, t, st, &trig_ok, &lock_ok);   /* the step's own (an empty step's too: its jump) */
    kit_g_of(tr->act, trig_ok, &gs);
    for (b = mine; b; b &= b - 1u) {
        const hit_t *h = hs[i = __builtin_ctz(b)];
        resolve_set(s, t, h->comp, h->cval, h->comp2, h->cval2, act, &ok2, &lk2);
        kit_g_of(act, ok2, &gi[i]);
        lock_ok &= lk2;               /* (the locks are the step's: a hit's skip lock skips them) */
    }
    if (lock_ok)
        apply_locks(s, t, p, L, o);
    if (o->step)
        o->step(o->ctx, t, p);
    kit_group(s, t, st, p, L, carry, mask & ~mine, &gs, trig_ok && cond_plays(s, t, st->cond), &jumped, &bent, o);
    for (b = mine; b; b &= b - 1u) {
        i = __builtin_ctz(b);
        kit_group(s, t, st, p, L, carry, 1u << i, &gi[i], gi[i].ok && cond_plays(s, t, hs[i]->cond), &jumped, &bent, o);
    }
    tr->ramp_deg = 0;
    quiet = muted_now(s, t) || tr->fill_on;
    if (!quiet)                       /* the pulses: their sounds again, on this step */
        for (b = cov; b; b &= b - 1u) {
            kit_rt_t *r = &R[i = __builtin_ctz(b)];
            if (r->kind == SC_PULSE && r->svel)
                emit_drum(s, t, i, r->svel, kit_tune(s, t, r->sp, i), TAG_STEP,
                          L / 100u * (tpat(s, t)->nlen > 100 ? 100u : tpat(s, t)->nlen), o);
        }
    kit_sub_next(s, t);
}

uint32_t (*seq_clock)(void);
volatile uint32_t *seq_prof;                 /* the profiler (engine.c: eng_prof PR_SIX..): [0] six_tick, [1] fire_step, [2] fire_sub */
#define SQ_T(v) uint32_t v = seq_prof ? seq_clock() : 0
#define SQ_ADD(k, v) do { if (seq_prof) seq_prof[k] += seq_clock() - (v); } while (0)
static void fire_step(seq_t *s, int t, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    const tpat_t *tp;
    const step_t *st;
    uint32_t L, carry = tr->to_next < SEQ_DUE ? tr->to_next : 0, nL;
    int p, wrapped = 0, retrig = 1, happens = 0, plays, np, dummy, trig_ok = 1, lock_ok = 1, kind, cover = 0, rep = 0,
        lp, drum = t < NTRK && is_drum(s, t), rnd = rand_track(s, t);
    int32_t off, noff;
    if (!tr->started) {
        tr->started = 1;
        p = tr->start_at ? tr->start_at - 1 : loop_from(tpat(s, t));
        tr->start_at = 0;
        tr->stall = 0;
    } else {
        p = next_pos(s, t, &wrapped, 1);
        if (wrapped) {
            tr->pass++;
            if (tr->loop_on && fx_on(s, t, PX_ECHO))
                tr->echo_gain = (uint16_t)(tr->echo_gain * ECHO_DECAY >> 8);
        }
    }
    if (tr->stall) {                  /* pulse / hold covers this step: the playhead goes on, in time */
        tr->stall--;
        cover = 1;
    }
    tp = tpat(s, t);
    if (s->rec && s->playing && !s->count_in && s->rec_replace && t == s->rec_target &&
        !(s->rec_written[t][p >> 5 & 1] >> (p & 31) & 1u) && pat_has(&s->P->pat[t][s->ppat[t] % NPATT], p)) {
        step_t *cl = pat_stw(s->P, &s->P->pat[t][s->ppat[t] % NPATT], p);   /* replace: what the playhead passes goes, but
                                                      * not what was just played (no page: nothing there to clear) */
        for (int j = 0; j < SN; j++)
            cl->note[j] = 0;
    }
    s->rec_written[t][p >> 5 & 1] &= ~(1u << (p & 31));
    if (cover && !drum) {             /* the step's own notes give way: a pulse plays the trick's step again, a hold
                                       * lets its note ring on */
        rep = tr->stall_kind == SC_PULSE;
        retrig = rep;
        lp = tr->stall_p;
        st = weave_at(s, t, tp, lp);
    } else {                          /* (a kit's pulses and holds are its sounds': kit_step) */
        lp = p;
        st = weave_at(s, t, tp, p);
    }
    if (tr->skip_pos != p)
        skip_clear(tr);
    tr->pos = (uint8_t)p;
    tr->grid_h = (uint8_t)ts_halves(tp);
    tr->grid_len = (uint8_t)(loop_len(tp) - 1);
    tr->age = 0;
    L = seq_step_q8(s, t);
    tr->step_q8 = L;
    tr->ratchet = 0;
    tr->ratchets = 1;
    tr->flam_gap = 0;
    tr->sub_to_next = NEVER;
    if (t < NTRK && gl_overrides_trk(s, t))
        goto next;
    if (t < NTRK && s->P->gen.trk[t].mode != GEN_OFF) {
        SQ_T(qc);
        gen_fire_step(s, t, p, L, o);
        SQ_ADD(5, qc);
        goto next;
    } else if (t < NTRK && s->gen[t].t_active) {
        gen_release_timbre(s, t, o);
    }
    if (drum) {
        if (kit_has(st, 1))
            s->kick_pocket |= (uint16_t)(1u << (p & 15));
        SQ_T(qc);
        kit_step(s, t, st, p, L, carry, o);
        SQ_ADD(5, qc);
        goto next;
    }
    {
        SQ_T(qa);
        if (retrig)
            resolve_comps(s, t, st, &trig_ok, &lock_ok);
        SQ_ADD(3, qa);
    }
    {
        SQ_T(qb);
        if (retrig && lock_ok)
            apply_locks(s, t, lp, L, o);
        SQ_ADD(4, qb);
    }
    if (o->step)
        o->step(o->ctx, t, p);
    /* the step happens when its chance (or A:B) and its skip trigger say so: then its tricks run, the jump too
     * (a jump works on an empty or muted step, which happens without playing) */
    if (retrig && trig_ok)
        happens = cond_plays(s, t, st->cond);
    plays = happens && !muted_now(s, t) && !tr->fill_on &&
            (rnd ? step_slot_on(s->P, tp, cover ? lp : p) : !step_empty(st));
    if (happens && !plays && !drum && t == brain_src(s))
        brain_set_near_notes(s, st->note, SN);   /* (a FOLLOW track muted still sets the chords) */
    if (happens && !rep && tr->act[SC_JUMP])
        jump_set(s, t, tr->act[SC_JUMP] - 1, p);
    kind = tr->act[SC_PULSE] ? SC_PULSE : tr->act[SC_HOLD] ? SC_HOLD : 0;
    if (rnd) {
        tr->st_cover = (uint8_t)cover;   /* a pulse's covered steps repeat the note that fired */
        rand_begin(s, t);               /* the generator's step: the same for its ratchets */
    }
    if (plays) {
        if (kind && !rep) {           /* the trick's step: it covers the next n steps (a kit: its own sounds) */
            int cv = tr->act[kind] - 1, n = cv == SC_RANDOM_VAL ? 1 + (int)(rng_next(&tr->rng) % 9u) : cv + 1;
            tr->stall = (uint8_t)n;
            tr->stall_kind = (uint8_t)kind;
            tr->stall_p = (uint8_t)p;
        }
        if (tr->act[SC_MULTIPLY]) {
            int cv = tr->act[SC_MULTIPLY] - 1;
            tr->ratchets = (uint8_t)(cv == SC_RANDOM_VAL ? 1 + (int)(rng_next(&tr->rng) % 9u) : cv + 1);
            if (tr->ratchets > 1)
                tr->sub_to_next = carry + L / tr->ratchets;
        } else if (tr->act[SC_FLAM]) {        /* the grace now, the step's own hit a little later */
            int cv = tr->act[SC_FLAM] - 1;
            tr->flam_gap = (uint8_t)(cv >= SC_RANDOM_VAL ? 1 + (int)(rng_next(&tr->rng) % 9u) : cv + 1);
            tr->ratchets = 2;
            tr->sub_to_next = carry + L / 32u * tr->flam_gap;
        }
        if (tr->act[SC_RAMP_UP])
            tr->ramp_deg = (int16_t)ramp_degree(s, t, tr->act[SC_RAMP_UP] - 1, SC_RAMP_UP);
        else if (tr->act[SC_RAMP_DOWN])
            tr->ramp_deg = (int16_t)ramp_degree(s, t, tr->act[SC_RAMP_DOWN] - 1, SC_RAMP_DOWN);
        else if (tr->act[SC_RANDOM])
            tr->ramp_deg = (int16_t)ramp_degree(s, t, tr->act[SC_RANDOM] - 1, SC_RANDOM);
        else
            tr->ramp_deg = 0;
        if (tr->act[SC_BEND])
            bend_start(s, t, tr->act[SC_BEND] - 1, L);
        SQ_T(qc);
        if (t < NTRK)
            fire_notes(s, t, st, p, L, 0, o);
        else
            fire_aux(s, t, st, p, L, o);
        SQ_ADD(5, qc);
    } else {
        tr->ramp_deg = 0;
        if (happens && t < NTRK && o->ghost && !tr->fill_on && !step_empty(st) &&
            muted_now(s, t))
            ghost_notes(s, t, st, o);
    }
next:
    if (rnd)
        rand_end(s, t);              /* the generator moves on even through a rest or a mute */
    skip_clear(tr);
    if (!tr->stall)
        tr->stall_kind = 0;
    /* the next step: its grid plus its offset, less this step's */
    off = tr->off_q8;
    {
        uint16_t save_j = tr->jump_to;
        np = next_pos(s, t, &dummy, 0);  /* a peek: undo what it may have changed */
        tr->jump_to = save_j;
    }
    noff = step_off(s, t, np, L);
    if (rnd && st_rand(tr->st_seed_rh, tr->st_step, ST_TIME) % 100u < (uint32_t)st_pct(s->par[t][TP_AP1]))
        noff += (int32_t)(L / 100u) * (int32_t)(st_rand(tr->st_seed_rh, tr->st_step, ST_TIME2) % 51u);
    tr->off_q8 = noff;
    if (s->ext) {
        tr->to_next = NEVER;          /* the clock arms the next one */
        return;
    }
    nL = L;
    if ((int32_t)nL + noff - off < (int32_t)SEQ_DUE)
        nL = SEQ_DUE;
    else
        nL = (uint32_t)((int32_t)nL + noff - off);
    tr->to_next = carry + nL;
}

/* a ratchet hit */
static void fire_sub(seq_t *s, int t, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    const step_t *st = tr->wv_on ? &tr->wv_st : pat_st(s->P, tpat(s, t), tr->pos);
    uint32_t carry = tr->sub_to_next < SEQ_DUE ? tr->sub_to_next : 0;
    if (t < NTRK && is_drum(s, t)) {  /* a kit: the sounds whose ratchet is due, each by its own count */
        uint32_t due = 0, m;
        for (m = s->ksub[t]; m; m &= m - 1u)
            if (s->krt[t][__builtin_ctz(m)].sub < SEQ_DUE) {
                due |= 1u << __builtin_ctz(m);
                s->krt[t][__builtin_ctz(m)].i++;
            }
        kit_emit(s, t, st, tr->pos, tr->step_q8, due, o);
        for (m = due; m; m &= m - 1u) {
            kit_rt_t *r = &s->krt[t][__builtin_ctz(m)];
            uint32_t c = r->sub < SEQ_DUE ? r->sub : 0;
            if (!r->flam && r->i + 1 < r->n)
                r->sub = c + tr->step_q8 / r->n;
            else
                s->ksub[t] &= (uint16_t)~(1u << __builtin_ctz(m));
        }
        kit_sub_next(s, t);
        return;
    }
    tr->ratchet++;
    if (t < NTRK && (tr->act[SC_MULTIPLY] || tr->flam_gap))
        fire_notes(s, t, st, tr->pos, tr->step_q8, tr->ratchet, o);
    tr->sub_to_next = !tr->flam_gap && tr->ratchet + 1 < tr->ratchets ? carry + tr->step_q8 / tr->ratchets : NEVER;
}

/* ----------------------------------------------------------- the fills --- */
/* a synth track's fill notes: every distinct note of its pattern, sorted (up to 16) */
static void fill_collect(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    const tpat_t *tp = tpat(s, t);
    int len = pat_len(tp), p, i, j, k;
    tr->nfill = 0;
    for (p = 0; p < len; p++)
        for (i = 0; i < SN; i++) {
            int n = pat_st(s->P, tp, p)->note[i];
            if (!n)
                continue;
            for (j = 0; j < tr->nfill && tr->fill_notes[j] < n; j++)
                ;
            if (j < tr->nfill && tr->fill_notes[j] == n)
                continue;
            if (tr->nfill >= 16)
                continue;
            for (k = tr->nfill; k > j; k--)
                tr->fill_notes[k] = tr->fill_notes[k - 1];
            tr->fill_notes[j] = (uint8_t)n;
            tr->nfill++;
        }
}

/* a slice track's fill sounds: its pattern's own slices in the kit's places, fill_notes[0] the kick (the note on
 * a downbeat: sixteenth 0 or 8 of the bar), [1] the snare (a backbeat: 4 or 12), [2] the hat (an off-beat eighth:
 * 2, 6, 10, 14); a place the pattern leaves empty takes its lowest, middle or highest note. nfill 0: an empty
 * pattern (its fills are silent) */
static void fill_slices(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    const tpat_t *tp = tpat(s, t);
    uint8_t got[3] = {0, 0, 0};
    int len = pat_len(tp), p, i, n;
    fill_collect(s, t);
    if (!tr->nfill)
        return;
    for (p = 0; p < len; p++) {
        int six = step_six(tp, p), k, lo = 0;
        if (six < 0 || (six & 1))
            continue;
        k = (six & 7) == 0 ? 0 : (six & 7) == 4 ? 1 : 2;
        if (got[k])
            continue;
        for (i = 0; i < SN; i++)
            if ((n = pat_st(s->P, tp, p)->note[i]) && (!lo || n < lo))
                lo = n;
        got[k] = (uint8_t)lo;
    }
    n = tr->nfill;
    tr->fill_notes[0] = got[0] ? got[0] : tr->fill_notes[0];
    tr->fill_notes[1] = got[1] ? got[1] : tr->fill_notes[n / 2];
    tr->fill_notes[2] = got[2] ? got[2] : tr->fill_notes[n - 1];
    tr->nfill = 3;
}

/* a drum fill's hit: the kit's sound (0 kick, 1 snare, 2 hat), or a slice track's slice in its place */
static void fill_hit(seq_t *s, int t, int sound, int vel, const seq_sink_t *o)
{
    uint32_t half = six_q8(s) / 2u;
    if (is_drum(s, t))
        emit_drum(s, t, sound, vel, 0, TAG_FILL, half, o);
    else if (s->t[t].nfill == 3) {
        int note = s->t[t].fill_notes[sound];
        emit_note(s, t, note, vel, 0, TAG_FILL | (uint32_t)note, half, o);
    }
}

/* the punch fills on this sixteenth of the bar, for every track in a fill */
static void fire_fills(seq_t *s, const seq_sink_t *o)
{
    int t, b = s->bar16 & 15;
    for (t = 0; t < NTRK; t++) {
        seq_trk_t *tr = &s->t[t];
        uint32_t r;
        int note, vel;
        if (!tr->fill_on || (s->mute >> t & 1u) || punch_muted(s, t))
            continue;
        if (is_perc(s, t)) {
            if (fx_on(s, t, PX_BUILD)) {              /* snares: eighths, then sixteenths */
                if (b >= 8 || !(b & 1))
                    fill_hit(s, t, 1, echo_vel(s, t, b >= 8 ? 110 : 100), o);
            } else if (fx_on(s, t, PX_FLOOR)) {       /* a kick on the beats, hats in sixteenths (a slice track:
                                                       * the kick alone on the beats, one slice at a time) */
                if (!(b & 3))
                    fill_hit(s, t, 0, echo_vel(s, t, 110), o);
                if ((b & 3) || is_drum(s, t))
                    fill_hit(s, t, 2, echo_vel(s, t, 90), o);
            } else {
                r = rng_next(&tr->rng);
                if (r % 4u)
                    fill_hit(s, t, (int)(r >> 2 & 0xFFu) % 3, echo_vel(s, t, 70 + (int)(r >> 10) % 41), o);
            }
            continue;
        }
        if (!tr->nfill)
            continue;
        vel = FILL_VEL;
        if (fx_on(s, t, PX_BUILD)) {                  /* climbing */
            note = tr->fill_notes[tr->fill_i++ % tr->nfill];
        } else if (fx_on(s, t, PX_FLOOR)) {           /* low, high, next low, next high ... */
            int i = tr->fill_i++ % tr->nfill;
            note = (i & 1) ? tr->fill_notes[tr->nfill - 1 - i / 2] : tr->fill_notes[i / 2];
        } else {
            r = rng_next(&tr->rng);
            if (!(r % 4u))
                continue;
            note = tr->fill_notes[(r >> 2) % tr->nfill];
            vel = 70 + (int)(r >> 10) % 41;
        }
        note = brain_note(s, t, note);
        if (!brain_follows(s, t) || s->par[t][TP_BRAIN] < BM_HARMONY || !s->brain_chord)
            note = scale_snap(note, s->brain_key, s->brain_scale);   /* (a chord tone is no scale note) */
        if (fx_on(s, t, PX_OCTAVE))
            note -= 12;
        note = clamp_note(note);
        emit_note(s, t, note, echo_vel(s, t, vel), 0, TAG_FILL | (uint32_t)note, six_q8(s) / 2u, o);
    }
}

/* ---------------------------------------------------------- the players --- */
static void player_note_on(seq_t *s, int t, int note, int vel, int glide_ms, uint32_t tag, const seq_sink_t *o)
{
    if (o->note_on)
        o->note_on(o->ctx, t, note, vel, glide_ms, tag);
    midi_on(s, t, note, vel, o);
}

static void player_note_off(seq_t *s, int t, int note, uint32_t tag, const seq_sink_t *o)
{
    if (o->note_off)
        o->note_off(o->ctx, t, tag);
    midi_off(s, t, note, o);
}

static void sounding_add(player_t *pl, int note)
{
    if (pl->nsounding < 16)
        pl->sounding[pl->nsounding++] = (uint8_t)note;
}

static void sounding_off(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    int i;
    for (i = 0; i < pl->nsounding; i++)
        player_note_off(s, t, pl->sounding[i], TAG_PLAYER | pl->sounding[i], o);
    pl->nsounding = 0;
    pl->roll_to_next = NEVER;
    pl->nroll = 0;
    pl->maestro_root = 0;
}

static void arp_pan(seq_t *s, int t, int pan, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    if (pan == pl->pan_sent)
        return;
    pl->pan_sent = (int8_t)pan;
    if (o->pan)
        o->pan(o->ctx, t, pan);
}

/* a countdown a live key sets (seq_keys_live), from the sound's now: the sequencer's is live_lead later (one due
 * sooner than that: at once, the next time it looks) */
static uint32_t live_less(const seq_t *s, uint32_t v)
{
    if (v == NEVER || !s->live_lead)
        return v;
    return v > s->live_lead ? v - s->live_lead : 0;
}

static void arp_off(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    if (pl->arp_note) {
        player_note_off(s, t, pl->arp_note, TAG_ARP | pl->arp_note, o);
        pl->arp_note = 0;
    }
    pl->arp_to_off = NEVER;
}

static void arp_stop(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    arp_off(s, t, o);
    pl->arp_to_next = NEVER;
    pl->arp_i = 0;
    pl->arp_oct = 0;
    pl->arp_dir = 0;
    pl->arp_side = 0;
    pl->nheld = 0;
    pl->latched = 0;
    pl->nsq = 0;
    pl->sq_to_off = NEVER;
    arp_pan(s, t, 0, o);
}

static void held_add(player_t *pl, int note)
{
    int i;
    for (i = 0; i < pl->nheld; i++)
        if (pl->held[i] == note)
            return;
    if (pl->nheld < 16)
        pl->held[pl->nheld++] = (uint8_t)note;
}

static void held_remove(player_t *pl, int note)
{
    int i, j;
    for (i = 0; i < pl->nheld; i++)
        if (pl->held[i] == note) {
            for (j = i; j < pl->nheld - 1; j++)
                pl->held[j] = pl->held[j + 1];
            pl->nheld--;
            return;
        }
}

/* the arp's period in samples Q8 from P1 */
static uint32_t arp_period(const seq_t *s, int t)
{
    int sp = s->par[t][TP_P1];
    if (sp > NARPSPD - 1)
        sp = NARPSPD - 1;
    return six_q8(s) / ARP_DEN[sp] * ARP_NUM[sp];
}

/* samples to the next grid line of the arp's period while playing (0 when stopped) */
static uint32_t arp_align(const seq_t *s, int t)
{
    uint32_t P = arp_period(s, t), six = six_q8(s), T, into, next;
    if (!s->playing || !P)
        return 0;
    into = six > s->six_to_next ? six - s->six_to_next : 0;
    T = (s->step_tick & 63u) * six + into;
    next = (T / P + 1u) * P;
    if (next - T < P / 8u)
        return 0;
    return next - T;
}

/* the arp's base cycle: position k of the pattern's order over `total` notes (up, down, the two up-downs, as
 * played) */
static int arp_base(int pat, int k, int total)
{
    switch (pat) {
    case 1: return total - 1 - k;                                  /* down */
    case 2: return k < total ? k : 2 * total - 2 - k;              /* up-down 1: the ends once */
    case 3: return k < total ? k : 2 * total - 1 - k;              /* up-down 2: the ends repeated */
    default: return k;                                             /* up, as played */
    }
}

static int arp_cycle(int pat, int total)
{
    if (pat == 2)
        return total <= 1 ? 1 : 2 * total - 2;
    if (pat == 3)
        return 2 * total;
    return total;
}

/* the styles (TP_AP2, "a pattern within a pattern"): where in the base cycle the j-th note comes from.
 *   A: 1 2 1 3 1 4 ..  (the first note between every other)
 *   B: 1 3 2 4 3 5 ..  (pairs a third apart, climbing)
 *   C: 1 1 2 2 3 3 ..  (each note twice)
 *   D: 1 3 5 .. 2 4 6  (every other, then the ones skipped)
 *   E: 2 1 4 3 6 5 ..  (pairs reversed) */
static int arp_style_pos(int style, uint32_t j, int cyc)
{
    int k = (int)(j % (uint32_t)cyc), h;
    if (cyc <= 1)
        return 0;
    switch (style) {
    case 1: return (j & 1u) ? 1 + (int)((j >> 1) % (uint32_t)(cyc - 1)) : 0;
    case 2: return (int)(((j >> 1) + (j & 1u) * 2u) % (uint32_t)cyc);
    case 3: return (int)((j >> 1) % (uint32_t)cyc);
    case 4:
        h = (cyc + 1) / 2;
        return k < h ? 2 * k : 2 * (k - h) + 1;
    case 5: return (k ^ 1) < cyc ? k ^ 1 : k;
    default: return k;
    }
}

static int chord_at(const seq_t *s, const uint8_t *ch, int n, int key, uint8_t *out);
static void arp_fire(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    uint32_t P = arp_period(s, t), carry = pl->arp_to_next < SEQ_DUE ? pl->arp_to_next : 0, gate;
    uint8_t list[32], ch[SN * 2];
    int n = 0, i, j, oct = s->par[t][TP_P3], range, pat = s->par[t][TP_P2], idx, note, total, cyc, style,
        len = s->par[t][TP_AP1], glide = s->par[t][TP_AP3], stereo = s->par[t][TP_AP4];
    arp_off(s, t, o);
    for (i = 0; i < pl->nheld + pl->nsq; i++) {   /* the keys through the brain, then the step's notes (through it
                                                   * already); KEYS chords: the strum's chord on each key, and on a
                                                   * step's one note (as a strum track's step). A note once */
        const int key = i < pl->nheld, own = key ? pl->held[i] : pl->sq[i - pl->nheld];
        int m = 1, k;
        ch[0] = (uint8_t)own;
        if (pl->arp_chords && pl->nchord && (key || pl->nsq == 1))
            m = chord_at(s, pl->chord, pl->nchord, own, ch);
        for (k = 0; k < m; k++) {
            const uint8_t v = key ? (uint8_t)clamp_note(brain_note(s, t, ch[k])) : ch[k];
            for (j = 0; j < n && (list[j] != v || (key && !pl->arp_chords)); j++)
                ;                     /* (plain keys: each its own turn, as ever) */
            if (j == n && n < (int)sizeof list)
                list[n++] = v;
        }
    }
    if (!n) {
        pl->arp_to_next = NEVER;
        return;
    }
    range = oct < 1 ? 1 : oct > 4 ? 4 : oct;
    if (pat != 4)                     /* sorted, unless as played */
        for (i = 1; i < n; i++) {
            uint8_t v = list[i];
            for (j = i; j > 0 && list[j - 1] > v; j--)
                list[j] = list[j - 1];
            list[j] = v;
        }
    total = n * range;
    style = s->par[t][TP_AP2] > 5 ? 0 : s->par[t][TP_AP2];
    if (pat == 5)                     /* random: the style has nothing to reorder */
        idx = (int)(rng_next(&s->rng) % (uint32_t)total);
    else {
        cyc = arp_cycle(pat, total);
        idx = arp_base(pat, arp_style_pos(style, pl->arp_i, cyc), total);
        pl->arp_i++;
    }
    note = clamp_note(list[idx % n] + 12 * (idx / n));
    if (stereo) {                     /* ping-pong: narrow +-20, wide +-60 */
        arp_pan(s, t, (pl->arp_side ? -1 : 1) * (stereo >= 2 ? 60 : 20), o);
        pl->arp_side ^= 1;
    } else
        arp_pan(s, t, 0, o);
    player_note_on(s, t, note, pl->arp_vel ? pl->arp_vel : 100, glide >= 2 ? 120 : glide == 1 ? 30 : 0,
                   TAG_ARP | (uint32_t)note, o);
    pl->arp_note = (uint8_t)note;
    gate = P / 127u * (uint32_t)(len < ARP_GATE_LO ? ARP_GATE_LO : len > 127 ? 127 : len);   /* ~1..100 % of the period */
    pl->arp_to_off = live_less(s, carry + gate);
    pl->arp_to_next = live_less(s, carry + P);
}

/* the maestro: the chord moved so its lowest note is the key, in musical order (or reversed, or alternating,
 * or a random direction per strum), rolled: roll 63 = a note per sequencer step of the track, 0 = at once */
/* the remembered chord on KEY: its lowest note moved to the key and the rest by as many of the conductor's scale steps
 * (the harmonic field: a C triad gives C Dm Em F G Am Bdim on the C major keys; a note of it outside the scale keeps
 * its offset, so a learned C7 gives each degree's chord with a flat seventh); a key outside the scale, or the
 * chromatic scale: the chord as learned, moved in parallel. Returns the notes written to out (n) */
static int chord_at(const seq_t *s, const uint8_t *ch, int n, int key, uint8_t *out)
{
    int sc = s->brain_scale < NBS ? s->brain_scale : BS_MAJOR, k = s->brain_key % 12, lo = 128, i;
    uint16_t mask = scale_mask(sc);
    for (i = 0; i < n; i++)
        if (ch[i] < lo)
            lo = ch[i];
    if (sc != BS_CHROMATIC && in_scale(key, k, mask) && in_scale(lo, k, mask)) {
        int steps = note_to_deg(key, k, mask) - note_to_deg(lo, k, mask);
        for (i = 0; i < n; i++) {
            int d = note_to_deg(ch[i], k, mask);
            out[i] = (uint8_t)clamp_note(deg_to_note(d + steps, k, mask) + ch[i] - deg_to_note(d, k, mask));
        }
    } else
        for (i = 0; i < n; i++)
            out[i] = (uint8_t)clamp_note(ch[i] - lo + key);
    return n;
}
static void maestro_play(seq_t *s, int t, int key, int vel, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    int n = pl->nchord, i, j, pat = s->par[t][TP_P2], roll = s->par[t][TP_P1], down;
    uint8_t list[SN * 2], at[SN * 2];
    sounding_off(s, t, o);
    if (!n)
        return;
    chord_at(s, pl->chord, n, key, at);
    for (i = 0; i < n; i++) {         /* the chord on the key (chord_at), sorted up */
        uint8_t v = at[i];
        for (j = i; j > 0 && list[j - 1] > v; j--)
            list[j] = list[j - 1];
        list[j] = v;
    }
    down = pat == 1 || (pat == 2 && !(pl->arp_dir ^= 1)) || (pat == 3 && (rng_next(&s->rng) & 1u));   /* up-down: up first */
    if (down)
        for (i = 0; i < n / 2; i++) {
            uint8_t v = list[i];
            list[i] = list[n - 1 - i];
            list[n - 1 - i] = v;
        }
    for (i = 0; i < n; i++)
        pl->roll[i] = list[i];
    pl->nroll = (uint8_t)n;
    pl->roll_i = 0;
    pl->roll_vel = (uint8_t)vel;
    pl->maestro_root = (uint8_t)key;
    if (!roll) {
        for (i = 0; i < n; i++) {
            player_note_on(s, t, list[i], vel, 0, TAG_PLAYER | list[i], o);
            sounding_add(pl, list[i]);
        }
        pl->nroll = 0;
        pl->roll_to_next = NEVER;
    } else
        pl->roll_to_next = 0;         /* the first note now, the rest spaced by the roll */
}

/* strum: keys held together become its chord (the lowest eight, from the bottom) and sound as held: the strum
 * the first key started stops, the held keys play */
static void strum_learn(seq_t *s, int t, int raw, int vel, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    int n = 0, note;
    sounding_off(s, t, o);
    for (note = 0; note < 128 && n < SN * 2; note++)
        if (pl->phys[note >> 5] >> (note & 31) & 1u)
            pl->chord[n++] = (uint8_t)note;
    pl->nchord = (uint8_t)n;
    for (int i = 0; i < n; i++) {
        int sh = raw ? pl->chord[i] : clamp_note(brain_note(s, t, pl->chord[i]));
        player_note_on(s, t, sh, vel, 0, TAG_PLAYER | (uint32_t)sh, o);
        sounding_add(pl, sh);
    }
    pl->maestro_root = pl->chord[0];
}

static void roll_fire(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    uint32_t carry = pl->roll_to_next < SEQ_DUE ? pl->roll_to_next : 0;
    int roll = s->par[t][TP_P1], note;
    if (roll > 63)
        roll = 63;
    if (pl->roll_i >= pl->nroll) {
        pl->roll_to_next = NEVER;
        pl->nroll = 0;
        return;
    }
    note = pl->roll[pl->roll_i++];
    player_note_on(s, t, note, pl->roll_vel, 0, TAG_PLAYER | (uint32_t)note, o);
    sounding_add(pl, note);
    if (pl->roll_i >= pl->nroll) {
        pl->roll_to_next = NEVER;
        pl->nroll = 0;
    } else                            /* roll / 63 of the track's step between the notes */
        pl->roll_to_next = live_less(s, carry + seq_step_q8(s, t) / 63u * (uint32_t)roll);
}

/* a step on an arp track: its notes join the keys held, for the step's length (the next step's replace them) */
static void step_arp(seq_t *s, int t, const uint8_t *nt, int n, int vel, uint32_t len_q8)
{
    player_t *pl = &s->player[t];
    int i;
    for (i = 0; i < n && i < SN; i++)
        pl->sq[i] = nt[i];
    pl->nsq = (uint8_t)i;
    pl->sq_to_off = len_q8 < SEQ_DUE ? SEQ_DUE : len_q8;
    if (!pl->nheld)
        pl->arp_vel = (uint8_t)vel;
    if (pl->arp_to_next == NEVER) {   /* the arp starts on the step */
        pl->arp_i = 0;
        pl->arp_to_next = 0;
    }
}

static void step_arp_end(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    pl->nsq = 0;
    pl->sq_to_off = NEVER;
    if (!pl->nheld) {
        arp_off(s, t, o);
        pl->arp_to_next = NEVER;
        pl->arp_i = 0;
    }
}

/* a step on a strum track: its chord strummed (one note: the strum's chord from it, as a key plays it), in the
 * strum's direction, rolled by its roll; every note ends with the step's length */
static void step_strum(seq_t *s, int t, const uint8_t *nt, int n, int vel, uint32_t len_q8, uint32_t tag,
                       const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    int i, j, m = 0, pat = s->par[t][TP_P2], roll = s->par[t][TP_P1], down;
    uint8_t list[SN * 2];
    if (n == 1 && pl->nchord)                     /* a step's one note: the chord on it (chord_at) */
        m = chord_at(s, pl->chord, pl->nchord, nt[0], list);
    else
        for (i = 0; i < n && m < SN * 2; i++)
            list[m++] = nt[i];
    for (i = 1; i < m; i++) {         /* sorted up */
        uint8_t v = list[i];
        for (j = i; j > 0 && list[j - 1] > v; j--)
            list[j] = list[j - 1];
        list[j] = v;
    }
    down = pat == 1 || (pat == 2 && !(pl->arp_dir ^= 1)) || (pat == 3 && (rng_next(&s->rng) & 1u));
    if (down)
        for (i = 0; i < m / 2; i++) {
            uint8_t v = list[i];
            list[i] = list[m - 1 - i];
            list[m - 1 - i] = v;
        }
    if (roll <= 0) {
        for (i = 0; i < m; i++)
            emit_note(s, t, list[i], vel, 0, tag + (uint32_t)i, len_q8, o);
        pl->nsroll = 0;
        pl->sroll_to_next = NEVER;
        return;
    }
    for (i = 0; i < m; i++)
        pl->sroll[i] = list[i];
    pl->nsroll = (uint8_t)m;
    pl->sroll_i = 0;
    pl->sroll_vel = (uint8_t)vel;
    pl->sroll_left = len_q8;
    pl->sroll_tag = tag;
    pl->sroll_to_next = 0;            /* the first note now (the players run right after the steps) */
}

static void step_roll_fire(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    uint32_t carry = pl->sroll_to_next < SEQ_DUE ? pl->sroll_to_next : 0, L = seq_step_q8(s, t), left;
    int roll = s->par[t][TP_P1] > 63 ? 63 : s->par[t][TP_P1];
    if (pl->sroll_i >= pl->nsroll) {
        pl->sroll_to_next = NEVER;
        pl->nsroll = 0;
        return;
    }
    left = pl->sroll_left > L / 4u ? pl->sroll_left : L / 4u;   /* (a note rolled past the chord's end: short) */
    emit_note(s, t, pl->sroll[pl->sroll_i], pl->sroll_vel, 0, pl->sroll_tag + pl->sroll_i, left, o);
    if (++pl->sroll_i >= pl->nsroll) {
        pl->sroll_to_next = NEVER;
        pl->nsroll = 0;
    } else
        pl->sroll_to_next = carry + L / 63u * (uint32_t)roll;
}

/* the keys down of a player that plays them itself (off, random: the others' notes are in sounding[]) let go: each the
 * note its press played, whatever the conductor plays now */
static void keys_direct_off(seq_t *s, int t, int player, const seq_sink_t *o)
{
    if (player == PL_OFF || player == PL_RAND)
        for (int n = 0; n < 128; n++)
            if (s->player[t].phys[n >> 5] >> (n & 31) & 1u)
                player_note_off(s, t, s->heard[n & 31], TAG_KEY | (uint32_t)n, o);
}
static void pedal_set(seq_t *s, int t, int on, int player, const seq_sink_t *o);
/* a track's player changed (or its latch turned off, no key down) while its notes sound: they go */
static void players_follow_par(seq_t *s, const seq_sink_t *o)
{
    int t;
    for (t = 0; t < NTRK; t++) {
        player_t *pl = &s->player[t];
        int ty = s->par[t][TP_PLAYER], la = s->par[t][TP_P4] != 0;
        if (ty != pl->type_seen) {
            if (pl->pedal) {              /* (the old player's pedal notes go; the pedal stays down) */
                pedal_set(s, t, 0, pl->type_seen, o);
                pl->pedal = 1;
            }
            keys_direct_off(s, t, pl->type_seen, o);
            sounding_off(s, t, o);
            arp_stop(s, t, o);
            pl->nsroll = 0;
            pl->sroll_to_next = NEVER;
            s->t[t].st_seed_pit = st_hash(0x1234567u ^ (uint32_t)(t + 1) * 0x9E3779B9u);
            s->t[t].st_seed_rh = st_hash(0x89ABCDEFu ^ (uint32_t)(t + 1) * 0x85EBCA6Bu);
            s->t[t].st_cycle = s->t[t].st_cyc = s->t[t].st_step = 0;
            s->t[t].st_pool_epoch = 0;
            s->t[t].st_pool_lane = 0xFF;
            pl->type_seen = (uint8_t)ty;
            pl->latch_seen = (uint8_t)la;
        } else if (la != pl->latch_seen) {
            pl->latch_seen = (uint8_t)la;
            if (la || pl->nphys)
                continue;
            if (ty == PL_ARP && pl->latched) {
                pl->latched = 0;
                pl->nheld = 0;
                if (!pl->nsq)
                    arp_stop(s, t, o);
            } else if (ty == PL_STRUM)
                sounding_off(s, t, o);
        }
    }
}

static void phys_set(uint32_t *phys, uint8_t *nphys, int note, int on)
{
    uint32_t b = 1u << (note & 31);
    int had = (phys[note >> 5] & b) != 0;
    if (on && !had) {
        phys[note >> 5] |= b;
        if (nphys)
            (*nphys)++;
    } else if (!on && had) {
        phys[note >> 5] &= ~b;
        if (nphys)
            (*nphys)--;
    }
}

/* ----------------------------------------------------------- recording --- */
/* live recording: the key into the track's pattern at the quantised step */
static void rec_key_on(seq_t *s, int t, int note, int vel)
{
    tpat_t *tp = tpat(s, t);
    if (t == s->rec_target)
        s->ext_noted = 1;              /* (the take has a note: from here a pattern may grow, extend and auto) */
    seq_trk_t *tr = &s->t[t];
    uint32_t L = tr->step_q8 ? tr->step_q8 : seq_step_q8(s, t);
    int p = tr->pos, i, q = tp->quant > 100 ? 100 : tp->quant;
    int32_t age = (int32_t)(tr->age > L ? L : tr->age) - (int32_t)s->ahead, ticks;
    int early = 0;
    step_t *st;
    if (!tr->started)
        return;
    if (age < 0) {                    /* (the look-ahead: this step has not sounded yet; the key came in the one
                                       * before, which is what the player heard) */
        p = loop_before(tp, p);
        age += (int32_t)L;
        if (age < 0)
            age = 0;
    }
    if ((uint32_t)age > L / 2u) {     /* nearer the next step */
        p = loop_after(tp, p, 0);
        age -= (int32_t)L;
        early = 1;
    }
    ticks = age * PPS / (int32_t)L;
    ticks = ticks * (100 - q) / 100;
    ticks = ticks < -12 ? -12 : ticks > 12 ? 12 : ticks;
    st = pat_stw(s->P, tp, p);
    if (!(s->rec_written[t][p >> 5 & 1] >> (p & 31) & 1u) && (t == AUX_BRAIN || (s->rec_replace && t == s->rec_target))) {
        for (i = 0; i < SN; i++)      /* a new chord on the conductor (or replace): the step's old notes go */
            st->note[i] = 0;
    }
    s->rec_written[t][p >> 5 & 1] |= 1u << (p & 31);
    if (early && t < NTRK)            /* (the key sounds now: the step, still to come, leaves it out) */
        skip_add(tr, p, note, is_drum(s, t));
    if (is_drum(s, t)) {
        if (step_empty(st)) {
            st->vel = (uint8_t)vel;
            st->len = 0;
            st->nudge = (int8_t)ticks;
        }
        if (kit_add(st, note))
            kit_rec_fresh(s, t, p, note);
    } else if (step_empty(st)) {
        st->note[0] = (uint8_t)note;
        st->vel = (uint8_t)vel;
        st->len = 0;
        st->nudge = (int8_t)ticks;
    } else {
        for (i = 0; i < SN; i++)
            if (st->note[i] == note)
                break;
        if (i == SN)
            for (i = 0; i < SN; i++)
                if (!st->note[i]) {
                    st->note[i] = (uint8_t)note;
                    break;
                }
    }
    for (i = 0; i < 8; i++)
        if (!s->rec_note[i]) {
            s->rec_note[i] = (uint8_t)note;
            s->rec_trk[i] = (uint8_t)t;
            s->rec_step[i] = (uint8_t)p;
            s->rec_age[i] = 0;
            break;
        }
}

static void rec_key_off(seq_t *s, int t, int note)
{
    int i, j;
    for (i = 0; i < 8; i++) {
        if (s->rec_note[i] != note || s->rec_trk[i] != t)
            continue;
        {                                         /* (rec_step: a step 0..255, always one) */
            tpat_t *tp = tpat(s, t);
            step_t *st = pat_stw(s->P, tp, s->rec_step[i]);
            uint32_t L = s->t[t].step_q8 ? s->t[t].step_q8 : seq_step_q8(s, t);
            int len = (int)((s->rec_age[i] + L / 8u) / (L / 4u)), most = pat_len(tp) * 4;   /* quarter steps, rounded */
            len = step_len_code(len > most ? most : len);   /* (as long as the pattern at most) */
            if (is_drum(s, t)) {
                if (kit_has(st, note))
                    st->len = (uint8_t)len;
            } else
                for (j = 0; j < SN; j++)
                    if (st->note[j] == note)
                        st->len = (uint8_t)len;
        }
        s->rec_note[i] = 0;
        return;
    }
}

static void tracks_go(seq_t *s)
{
    int t;
    for (t = 0; t < NSEQT; t++)
        s->t[t].to_next = s->ext ? NEVER : 0;
}

/* the first key after REC + PLAY: the transport starts now, with the key on step 1 of its track (the step
 * fires right after and skips this note: the key itself is its sound) */
static void rec_step1(seq_t *s, int t, int note, int vel, int nudge)   /* the note onto step 1, sounding once */
{
    tpat_t *tp = tpat(s, t);
    if (t == s->rec_target)
        s->ext_noted = 1;              /* (the take has a note: rec_key_on) */
    step_t *st = pat_stw(s->P, tp, 0);
    int i;
    if (is_drum(s, t)) {
        if (step_empty(st)) {
            st->vel = (uint8_t)vel;
            st->len = 0;
            st->nudge = (int8_t)nudge;
        }
        if (kit_add(st, note))
            kit_rec_fresh(s, t, 0, note);
    } else if (step_empty(st)) {
        st->note[0] = (uint8_t)note;
        st->vel = (uint8_t)vel;
        st->len = 0;
        st->nudge = (int8_t)nudge;
    } else {
        for (i = 0; i < SN; i++)
            if (st->note[i] == note)
                break;
        if (i == SN)
            for (i = 0; i < SN; i++)
                if (!st->note[i]) {
                    st->note[i] = (uint8_t)note;
                    break;
                }
    }
    for (i = 0; i < 8; i++)
        if (!s->rec_note[i]) {
            s->rec_note[i] = (uint8_t)note;
            s->rec_trk[i] = (uint8_t)t;
            s->rec_step[i] = 0;
            s->rec_age[i] = 0;
            break;
        }
    skip_add(&s->t[t], 0, note, is_drum(s, t));
}

static void rec_go(seq_t *s, int t, int note, int vel, const seq_sink_t *o)
{
    int i;
    s->rec_wait = 0;
    tracks_go(s);
    for (i = 0; i < NSEQT; i++)
        ext_arm(s, i);
    s->six_to_next = s->ext ? NEVER : 0;
    s->bar_six = 0;
    s->bar16 = 0;
    s->bar_fresh = 1;
    s->step_tick = 0;
    origins_zero(s);
    rec_step1(s, t, note, vel, 0);
    if (!s->ext && s->clock == SEQ_CLK_SEND)
        midi(o, 0xFA, 0, 0);
}

/* a key in the count-in's last bar, within half a step of the downbeat: it belongs to step 1 (nudged early, as
 * the quantise leaves it); the key sounds, the step skips it. Earlier keys are only heard. */
static void rec_count_in(seq_t *s, int t, int note, int vel)
{
    tpat_t *tp = tpat(s, t);
    uint32_t L = seq_step_q8(s, t), six = six_q8(s), left, q = tp->quant > 100 ? 100u : tp->quant;
    int32_t ticks;
    if (s->count_in != 1 || s->countin_six > 16 || s->ext)
        return;
    left = (s->six_to_next < SEQ_DUE ? 0u : s->six_to_next) + (16u - s->countin_six) * six;
    if (left > L / 2u)
        return;
    if (s->rec_replace && t == s->rec_target && !(s->rec_written[t][0] & 1u)) {   /* replace: step 1's old notes go */
        for (int i = 0; i < SN; i++)
            pat_stw(s->P, tp, 0)->note[i] = 0;
    }
    s->rec_written[t][0] |= 1u;
    ticks = -(int32_t)(left * PPS / L);
    ticks = ticks * (int32_t)(100u - q) / 100;
    rec_step1(s, t, note, vel, ticks < -12 ? -12 : ticks);
}

/* a key on an instrument track, inside the interrupt; raw = not through the brain (the link track) */
static void key_in(seq_t *s, int t, int note, int on, int vel, int raw, const seq_sink_t *o)
{
    player_t *pl;
    int player, had_phys, shifted;
    if (t < 0 || t >= NTRK || note < 1 || note > 127)
        return;
    pl = &s->player[t];
    player = s->par[t][TP_PLAYER];
    had_phys = pl->nphys;
    if (!on && pl->pedal && !is_drum(s, t) && (pl->phys[note >> 5] >> (note & 31) & 1u) &&
        (player == PL_ARP || ((player == PL_OFF || player == PL_RAND) && pl->nheld < 16))) {
        if (player != PL_ARP)         /* (the pedal holds it: its note and its recording go on till it is up) */
            held_add(pl, note);
        phys_set(pl->phys, &pl->nphys, note, 0);
        return;
    }
    if (on && s->rec && s->playing && !s->count_in) {
        if (s->rec_wait)
            rec_go(s, t, note, vel, o);
        else
            rec_key_on(s, t, note, vel);
    } else if (on && s->rec && s->playing && s->count_in && !s->rec_wait) {
        rec_count_in(s, t, note, vel);
    } else if (!on)
        rec_key_off(s, t, note);      /* (a no-op unless the key was recorded) */
    if (on ? is_drum(s, t) : !(pl->phys[note >> 5] >> (note & 31) & 1u) &&
                             (is_drum(s, t) || (note <= NDRUM && pl->drums_down >> (note - 1) & 1u))) {
                                      /* a sound is held while its key is down, and let go as it was pressed: a kit's
                                       * key after its engine turned synth here, a synth's after it turned kit below */
        if (note > NDRUM)
            return;
        if (on) {
            pl->drums_down |= (uint16_t)(1u << (note - 1));
            emit_drum(s, t, note - 1, vel, 0, TAG_KEY, 0, o);
        } else if (pl->drums_down >> (note - 1) & 1u) {
            pl->drums_down &= (uint16_t)~(1u << (note - 1));
            if (o->drum_off)
                o->drum_off(o->ctx, t, note - 1);
            midi_off(s, t, KIT_NOTE0 + note - 1, o);
        }
        return;
    }
    phys_set(pl->phys, &pl->nphys, note, on);
    shifted = raw ? note : clamp_note(brain_note(s, t, note));
    if (on && !s->quiet)
        s->heard[note & 31] = (uint8_t)shifted;
    else if (!on && !s->quiet)        /* (its MIDI note's off: the one its press sent) */
        shifted = s->heard[note & 31];
    switch (player) {
    case PL_ARP:
        if (on) {
            if (!had_phys && pl->latched) {   /* a new phrase replaces the latched one */
                pl->nheld = 0;
                pl->latched = 0;
            }
            held_add(pl, note);
            pl->arp_vel = (uint8_t)vel;
            if (pl->arp_to_next == NEVER) {
                pl->arp_i = 0;
                pl->arp_to_next = arp_align(s, t);
            }
        } else {
            if (s->par[t][TP_P4])
                pl->latched = 1;
            else {
                held_remove(pl, note);
                if (!pl->nheld && !pl->nsq)   /* (a step's notes keep it going) */
                    arp_stop(s, t, o);
            }
        }
        break;
    case PL_STRUM:
        if (on && had_phys)           /* a second key held and more: the keys held are the chord, as they are */
            strum_learn(s, t, raw, vel, o);
        else if (on)
            maestro_play(s, t, shifted, vel, o);
        else if (!s->par[t][TP_P4] && !pl->nphys)
            sounding_off(s, t, o);
        break;
    case PL_HOLD:
        if (on) {
            if (!had_phys)
                sounding_off(s, t, o);
            player_note_on(s, t, shifted, vel, 0, TAG_PLAYER | (uint32_t)shifted, o);
            sounding_add(pl, shifted);
        }
        break;
    default:
        if (on)
            player_note_on(s, t, shifted, vel, 0, TAG_KEY | (uint32_t)note, o);
        else
            player_note_off(s, t, shifted, TAG_KEY | (uint32_t)note, o);
        break;
    }
    if (on && t == brain_src(s)) {                    /* the FOLLOW track: its held keys are the chord */
        uint8_t nt[SN];
        int n = held_notes(pl->phys, nt);
        if (n)
            brain_set_near_notes(s, nt, n);
    }
}

/* the sustain pedal on track t (player: the track's player then): up, the notes it held whose keys are up let go
 * (and their recording ends there); also when the track's keys are all let go or its player changes */
static void pedal_set(seq_t *s, int t, int on, int player, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    pl->pedal = (uint8_t)(on != 0);
    if (on)
        return;
    if (player == PL_ARP) {
        for (int i = pl->nheld - 1; i >= 0; i--)
            if (!(pl->phys[pl->held[i] >> 5] >> (pl->held[i] & 31) & 1u) && !s->par[t][TP_P4])
                held_remove(pl, pl->held[i]);
        if (!pl->nheld && !pl->nsq)
            arp_stop(s, t, o);
    } else if (player == PL_OFF || player == PL_RAND) {
        for (int i = 0; i < pl->nheld; i++) {
            const int n = pl->held[i];
            if (pl->phys[n >> 5] >> (n & 31) & 1u)
                continue;             /* (pressed again meanwhile: its own off lets it go) */
            rec_key_off(s, t, n);
            player_note_off(s, t, s->quiet ? clamp_note(brain_note(s, t, n)) : s->heard[n & 31], TAG_KEY | (uint32_t)n, o);
        }
        pl->nheld = 0;
    }
}
static void keys_all_off(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    int i, w;
    pedal_set(s, t, 0, s->par[t][TP_PLAYER], o);   /* (the pedal's notes too) */
    for (i = 0; i < NDRUM; i++)       /* a drum track's held sounds let go, their MIDI notes too */
        if (pl->drums_down >> i & 1u) {
            if (o->drum_off)
                o->drum_off(o->ctx, t, i);
            midi_off(s, t, KIT_NOTE0 + i, o);
        }
    pl->drums_down = 0;
    keys_direct_off(s, t, s->par[t][TP_PLAYER], o);
    for (w = 0; w < 4; w++)
        pl->phys[w] = 0;
    pl->nphys = 0;
    sounding_off(s, t, o);
    arp_stop(s, t, o);
    pl->nsroll = 0;
    pl->sroll_to_next = NEVER;
}
/* the keys held on track t let go as if lifted (a track left, a USB keyboard gone; KQ_LETGO): a held arp plays on,
 * and an arp on the steps; the rest end as a key's release ends them (keys_all_off, the transport's stop, ended every
 * arp: a tester's, at a turn of ALGORITHM, 2026-12-04) */
static void keys_let_go(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    pl->pedal = 0;                    /* (a keyboard gone: its pedal too; the keys below let go as lifted) */
    for (int i = 0; i < NDRUM; i++)
        if (pl->drums_down >> i & 1u) {
            if (o->drum_off)
                o->drum_off(o->ctx, t, i);
            midi_off(s, t, KIT_NOTE0 + i, o);
        }
    pl->drums_down = 0;
    for (int n = 1; n < 128; n++)
        if (pl->phys[n >> 5] >> (n & 31) & 1u)
            key_in(s, t, n, 0, 1, 0, o);
    for (int w = 0; w < 4; w++)
        pl->phys[w] = 0;
    pl->nphys = 0;
}

/* a key on the BRAIN track: the keys held are the chord (the lowest its root); the link track plays the key as
 * pressed */
static void brain_key_in(seq_t *s, int note, int on, const seq_sink_t *o)
{
    if (note < 1 || note > 127)
        return;
    phys_set(s->brain_phys, 0, note, on);
    if (s->rec && s->playing && !s->count_in && !s->rec_wait) {   /* live record: the chords go on its steps */
        if (on)
            rec_key_on(s, AUX_BRAIN, note, 100);
        else
            rec_key_off(s, AUX_BRAIN, note);
    }
    if (on) {
        uint8_t nt[SN];
        int n = held_notes(s->brain_phys, nt);
        brain_set_root(s, n ? nt[0] : note);
        brain_set_chord(s, nt, n);    /* (one key: its diatonic triad) */
    }
    if (s->brain_link >= 1 && s->brain_link <= NTRK)
        key_in(s, s->brain_link - 1, note, on, 100, 1, o);
}

/* a punch key: the bit moved to its target's octave; recorded into the PUNCH track while rec is on */
static void punch_in(seq_t *s, int fx, int on, int tgt)
{
    if (tgt >= 0 && tgt < NTRK)
        fx = (fx & 15) + grp_oct(s, tgt);
    if (!PX_VALID(fx))
        return;
    if (on) {
        s->punch_keys |= 1u << fx;
        s->punch_tgt[fx] = (uint8_t)(tgt >= 0 && tgt < NTRK ? tgt : 0xFF);
        if (s->rec && s->playing && !s->count_in && !s->rec_wait)
            rec_key_on(s, AUX_PUNCH, 1 + fx, 100);
    } else {
        s->punch_keys &= ~(1u << fx);
        rec_key_off(s, AUX_PUNCH, 1 + fx);
    }
}

static void dec(uint32_t *v, uint32_t dq);
#include "chord_studio.inc"
#include "glitch_lab.inc"

/* the main loop's keys, played here */
enum { KQ_KEY, KQ_ALLOFF, KQ_BRAIN, KQ_PUNCH, KQ_MIDI, KQ_FLUSH, KQ_CHORD, KQ_CHORD_OFF, KQ_GLITCH, KQ_LETGO, KQ_PEDAL };
static void key_queue(seq_t *s, int kind, int trk, int note, int on, int vel)
{
    uint8_t w = s->kq_w, n = (uint8_t)((w + 1) & 31);
    if (n == s->kq_r)
        return;                       /* full: the key is lost */
    s->kq[w] = (uint32_t)kind << 28 | (uint32_t)(trk & 15) << 20 | (uint32_t)(note & 127) << 8 |
               (uint32_t)(on ? 0x80 : 0) | (uint32_t)(vel & 127);
    s->kq_w = n;
}

static void keys_play(seq_t *s, const seq_sink_t *o)
{
    while (s->kq_r != s->kq_w) {
        uint32_t e = s->kq[s->kq_r];
        int kind = (int)(e >> 28), trk = (int)(e >> 20 & 15), note = (int)(e >> 8 & 127), on = (e & 0x80) != 0,
            vel = (int)(e & 127);
        s->kq_r = (uint8_t)((s->kq_r + 1) & 31);
        switch (kind) {
        case KQ_KEY: case KQ_MIDI:    /* (a key from MIDI in: quiet, and its player too till the FM-1's own key) */
            if (on && trk < NTRK)
                s->player[trk].quiet = kind == KQ_MIDI;
            s->quiet = kind == KQ_MIDI;
            key_in(s, trk, note, on, vel ? vel : 1, 0, o);
            s->quiet = 0;
            break;
        case KQ_ALLOFF: if (trk < NTRK) keys_all_off(s, trk, o); break;
        case KQ_LETGO: if (trk < NTRK) keys_let_go(s, trk, o); break;
        case KQ_PEDAL:                /* (MIDI's: quiet) */
            if (trk < NTRK) {
                s->quiet = 1;
                pedal_set(s, trk, on, s->par[trk][TP_PLAYER], o);
                s->quiet = 0;
            }
            break;
        case KQ_BRAIN: brain_key_in(s, note, on, o); break;
        case KQ_PUNCH: punch_in(s, note, on, trk == 15 ? -1 : trk); break;
        case KQ_FLUSH: midi_flush(s, o); break;
        case KQ_CHORD: chord_key_in(s, note, on, vel ? vel : 104, o); break;
        case KQ_CHORD_OFF: chord_all_off_in(s, o); break;
        case KQ_GLITCH: glitch_key_in(s, note, on); break;
        default: break;
        }
    }
}

/* ------------------------------------------------------------ transport --- */
/* where track t's grid is, as a step count since its step 1: the step playing now (cur) or the one due next */
static uint32_t grid_index(const seq_t *s, int t, int next)
{
    const seq_trk_t *tr = &s->t[t];
    uint32_t d = (uint32_t)ts_halves(tpat(s, t)) << 8, e = now_h8(s) - tr->origin_h8, six = six_q8(s) >> 9;
    if (!next)
        return (e + d / 2u) / d;
    if (!s->ext && tr->to_next != NEVER && six)      /* (the next step's time, its offset in: the nearest grid step) */
        return (e + tr->to_next / six + d / 2u) / d;
    return e / d + 1u;                               /* (an external clock steps on its ticks: the grid's next) */
}
/* a punch loop let go: the track goes on at the step it would be at had it never looped (its timer ran on), and
 * its passes count on from the grid's (the loop counted its own) */
static void loop_release(seq_t *s, int t)
{
    if (s->loop_free)                 /* (Setup's LOOP THROWS "drift": it goes on from where the loop left it) */
        return;
    seq_trk_t *tr = &s->t[t];
    uint32_t len = (uint32_t)loop_len(tpat(s, t)), kn, pass, at;
    if (!tr->started || tr->to_next == NEVER)
        return;
    kn = grid_index(s, t, 1);
    at = (uint32_t)loop_from(tpat(s, t)) + kn % len;
    pass = (uint32_t)tr->loop_pass + kn / len - tr->loop_grid_pass;
    if (at <= tr->pos && pass)                    /* (the step after wraps: the pass counts on its own) */
        pass--;
    tr->pass = (uint16_t)pass;
    tr->jump_to = (uint16_t)at;
}

/* the punch state: the engine's masks, and the loops and fills starting or ending on each track */
static void punch_update(seq_t *s, const seq_sink_t *o)
{
    uint32_t u = s->punch_keys | s->punch_seq, d = u & 0xFFFu, m = u >> 16 & 0xFFFu;
    uint32_t gu = seq_glitch_active(s);
    int t;
    /* Fold Glitch Lab DSP modifiers (warble, pan, build, jumble) into engine FX masks cleanly */
    if (gu & (GL_MOD_BIT(GM_WARBLE) | GL_MOD_BIT(GM_PAN) | GL_MOD_BIT(GM_BUILD) | GL_MOD_BIT(GM_JUMBLE))) {
        int tgt = s->gl.target_ovr != 0xFF ? s->gl.target_ovr : s->P->glitch.target;
        uint32_t gm = 0;
        if (gu & GL_MOD_BIT(GM_WARBLE)) gm |= 1u << PX_WARBLE;
        if (gu & GL_MOD_BIT(GM_PAN))    gm |= 1u << PX_PAN;
        if (gu & GL_MOD_BIT(GM_BUILD))  gm |= 1u << PX_BUILD;
        if (gu & GL_MOD_BIT(GM_JUMBLE)) gm |= 1u << PX_JUMBLE;
        if (tgt == GLT_ALL || tgt == GLT_DRUMS || (tgt >= GLT_T1 && tgt <= GLT_T8 && is_perc(s, tgt - GLT_T1)))
            d |= gm;
        if (tgt == GLT_ALL || tgt == GLT_MEL || (tgt >= GLT_T1 && tgt <= GLT_T8 && !is_perc(s, tgt - GLT_T1)))
            m |= gm;
    }
    if (d != s->punch_sent_d || m != s->punch_sent_m) {
        s->punch_sent_d = d;
        s->punch_sent_m = m;
        if (o->punch)
            o->punch(o->ctx, d, m);
    }
    if (!s->punch_keys && !s->punch_seq) {   /* no throw at all (fx_on is 0 for every one): what the loop would do */
        for (t = 0; t < NTRK; t++) {
            if (s->t[t].loop_on) {
                s->t[t].loop_on = 0;
                loop_release(s, t);
            }
            s->t[t].fill_on = 0;
        }
        return;
    }
    for (t = 0; t < NTRK; t++) {
        seq_trk_t *tr = &s->t[t];
        int lp = fx_on(s, t, PX_STUTTER) || fx_on(s, t, PX_REPEAT) || fx_on(s, t, PX_ECHO);
        int fl = fx_on(s, t, PX_BUILD) || fx_on(s, t, PX_FLOOR) || fx_on(s, t, PX_JUMBLE);
        if (lp) {
            int six = fx_on(s, t, PX_REPEAT) && !fx_on(s, t, PX_STUTTER) && !fx_on(s, t, PX_ECHO) ? 4 : 2, steps;
            if (!tr->loop_on) {       /* the punch-in point: the step playing */
                tr->loop_on = 1;
                tr->loop_from = tr->started ? tr->pos : 0;
                tr->echo_gain = 256;
                tr->loop_pass = tr->pass;
                tr->loop_grid_pass = (uint16_t)(grid_index(s, t, 0) / (uint32_t)loop_len(tpat(s, t)));
            }
            steps = six * 2 / ts_halves(tpat(s, t));
            tr->loop_span = (uint8_t)(steps < 1 ? 1 : steps);
        } else if (tr->loop_on) {
            tr->loop_on = 0;
            loop_release(s, t);
        }
        if (fl) {
            int kind = fx_on(s, t, PX_BUILD) ? 1 : fx_on(s, t, PX_FLOOR) ? 2 : 3;
            if (!tr->fill_on && is_slice(s, t) && is_perc(s, t))   /* (a slice track in the melodic group: its notes) */
                fill_slices(s, t);
            else if (!tr->fill_on && !is_drum(s, t))
                fill_collect(s, t);
            if (!tr->fill_on || kind != tr->fill_kind)
                tr->fill_i = 0;
            tr->fill_on = 1;
            tr->fill_kind = (uint8_t)kind;
        } else
            tr->fill_on = 0;
    }
}

static void do_start(seq_t *s, int from_top, const seq_sink_t *o)
{
    int t;
    if (from_top) {
        int at = s->req_at, end = 0, bars_in = 0;
        if (s->cl_on) {               /* looping a change: from its start (the slot, the bars gone in it) */
            int f, n = song_plays(s) ? cl_plan(s, &f, &bars_in) : 0;
            if (n > 0) {
                s->song_pos = (uint8_t)f;
                s->cl_left = (uint8_t)n;
                at = 0;
            } else
                s->cl_on = 0, bars_in = 0;
        }
        bar_end(s, 1, o, &end);
        if (bars_in)
            s->song_rep = (uint8_t)(s->song_rep - bars_in);
        for (t = 0; t < NSEQT; t++)
            track_reset(s, t);
        s->req_at = 0;
        if (at > 0 || bars_in > 0) {  /* from a page: each track from the step it would be on, that many steps of the
                                       * track asked for in (its scale: others at other speeds, at the same time); a
                                       * loop, that many bars into its slot */
            int32_t h = bars_in ? (int32_t)bars_in * 32 : (int32_t)at * ts_halves(tpat(s, s->req_at_trk % NSEQT));
            for (t = 0; t < NSEQT; t++) {
                const tpat_t *tp = tpat(s, t);
                int f, e, p = (int)(h / ts_halves(tp)) % pat_len(tp);
                pat_loop(tp, &f, &e);
                if (p < f || p >= e)
                    p = f + (p - f + (e - f) * NSTEP) % (e - f);
                s->t[t].start_at = (uint16_t)(p + 1);
            }
        }
        s->bar_six = 0;
        s->bar16 = 0;
        s->step_tick = 0;
        s->kick_pocket = 0x1111u;
        for (t = 0; t < NTRK; t++) {
            s->gen[t].step_i = 0;
            s->gen[t].bar_i = 0;
            s->gen[t].hist_gate = 0;
        }
        gen_prog_bar(s, 1);
        origins_zero(s);
    }
    bar_len_update(s);
    for (t = 0; t < NSEQT; t++)
        ext_arm(s, t);
    s->mod_new = 1;                   /* (the MOD pattern from its step 1) */
    s->six_to_next = s->ext ? NEVER : 0;
    s->ext_six = 5;
    s->bar_fresh = 1;
    s->clk_to_next = 0;
    s->playing = 1;
    s->countin_six = 0;
    if (!s->rec) {
        s->count_in = 0;
        s->rec_wait = 0;
    }
    if (s->count_in || s->rec_wait) {   /* nothing moves until the count-in is over / the first key comes */
        for (t = 0; t < NSEQT; t++)
            s->t[t].to_next = NEVER;
        if (s->rec_wait)
            s->six_to_next = NEVER;
    } else {
        tracks_go(s);
        if (!s->ext && s->clock == SEQ_CLK_SEND && from_top != 2)   /* (a loop's jump: the clock runs on) */
            midi(o, from_top ? 0xFA : 0xFB, 0, 0);
    }
}

/* a take that extended (rec_extend) ends, with REC or the transport: the pattern cut back to its last bar with notes,
 * never below the length it had before */
static void ext_trim(seq_t *s)
{
    tpat_t *tp;
    int last = -1, keep;
    if (!s->ext_len0)
        return;
    tp = &s->P->pat[s->ext_trk % NSEQT][s->ext_pat % NPATT];
    for (int i = 0; i < pat_len(tp); i++)
        if (!step_empty(pat_st(s->P, tp, i)))
            last = i;
    keep = (last / 16 + 1) * 16;
    if (keep < s->ext_len0)
        keep = s->ext_len0;
    if (keep < tp_len(tp))
        tp_len_set(tp, keep);
    s->ext_len0 = 0;
}

static void do_stop(seq_t *s, const seq_sink_t *o)
{
    int t;
    s->playing = 0;
    ext_trim(s);
    s->cl_on = 0;
    s->rise_kind = 0;
    s->count_in = 0;
    s->rec_wait = 0;
    s->morph = 0;
    for (t = 0; t < NSEQT; t++) {
        seq_trk_t *tr = &s->t[t];
        cancel_offs(s, t, o);
        tr->to_next = NEVER;
        tr->sub_to_next = NEVER;
        tr->stall = 0;
        tr->loop_on = 0;
        tr->fill_on = 0;
        kit_rt_clear(s, t);
        if (tr->bend_on) {
            tr->bend_on = 0;
            if (o->bend)
                o->bend(o->ctx, t, 0);
            tr->bend_last = 0;
        }
    }
    for (t = 0; t < NTRK; t++) {
        keys_all_off(s, t, o);
        gen_release_timbre(s, t, o);
    }
    for (t = 0; t < 8; t++)
        s->rec_note[t] = 0;
    s->punch_seq = 0;
    punch_update(s, o);
    s->mod_own = s->mod_held = s->mod_n = 0;   /* (the MOD lanes let go with the locks: the knobs' values back) */
    s->mod_pat = 0xFF;
    locks_release(s, o);
    s->six_to_next = NEVER;
    if (!s->ext && s->clock == SEQ_CLK_SEND)
        midi(o, 0xFC, 0, 0);
}

/* a stop (STOP, MIDI's, the song's end); stopped already: the players let go (hold, latched arps) */
static void stop_now(seq_t *s, const seq_sink_t *o)
{
    int t;
    s->wv_rec = 0;                    /* (the recorded weaves end with the transport) */
    s->gl.seq_mask = 0;
    for (t = 0; t < NSEQT; t++)
        s->wv_left[t] = 0, s->wv_rec_at[t] = 0xFF;
    chord_all_off_in(s, o);
    if (s->playing)
        do_stop(s, o);
    else
        for (t = 0; t < NTRK; t++)
            keys_all_off(s, t, o);
}

/* the sixteenth: the metronome, the count-in, the bar, the fills */
/* the WEAVE track, a sixteenth: its step's tracks weave for the step's length (wv_rec); recording, what is held or
 * latched (wv_live) is written: a weave starting marks this step, one going on lengthens the step it started on */
static void weave_tick(seq_t *s)
{
    wvpat_t *wp = &s->P->weave[s->wv_ppat % NPATT];
    int len = wp->len < 1 ? 16 : wp->len > WV_NSTEP ? WV_NSTEP : wp->len, pos = (int)(s->step_tick % (uint32_t)len), t;
    wv_step_t *st = &wp->st[pos];
    uint32_t m = wv_mask(st), rec = 0;
    int writing = s->rec && s->playing && !s->count_in && !s->rec_wait;
    for (t = 0; t < NSEQT; t++) {
        if (s->wv_left[t])
            s->wv_left[t]--;
        if (m >> t & 1u) {
            int l = st->len ? st->len : 1;
            if (l > s->wv_left[t])
                s->wv_left[t] = (uint8_t)l;
        }
        if (s->wv_left[t])
            rec |= 1u << t;
        if (writing && (s->wv_live >> t & 1u)) {
            if (s->wv_rec_at[t] >= WV_NSTEP) {
                s->wv_rec_at[t] = (uint8_t)pos;
                m |= 1u << t;
                st->m1 = (uint8_t)(m >> 8);
                st->m0 = (uint8_t)m;
                if (!st->len)
                    st->len = 1;
            } else {
                wv_step_t *s0 = &wp->st[s->wv_rec_at[t]];
                if (s0->len < len)
                    s0->len++;
            }
        } else
            s->wv_rec_at[t] = 0xFF;
    }
    s->wv_rec = (uint16_t)rec;
}

static void six_tick(seq_t *s, const seq_sink_t *o)
{
    int click = s->metronome == 2 || (s->metronome == 1 && (s->rec || s->count_in));
    uint32_t carry = s->six_to_next < SEQ_DUE ? s->six_to_next : 0;
    if (s->count_in) {
        if (s->countin_six >= 16) {
            s->countin_six = 0;
            s->count_in--;
        }
        if (s->count_in) {
            if (click && (s->countin_six & 3) == 0 && o->metro)
                o->metro(o->ctx, s->countin_six == 0);
            s->countin_six++;
            s->bar16 = (uint8_t)(s->countin_six & 15);
            s->six_to_next = s->ext ? NEVER : carry + six_q8(s);
            return;
        }
        tracks_go(s);                 /* the count-in is over: this sixteenth is the downbeat, recording begins */
        s->bar_six = 0;
        s->bar_fresh = 1;
        s->step_tick = 0;
        origins_zero(s);
        if (!s->ext && s->clock == SEQ_CLK_SEND)
            midi(o, 0xFA, 0, 0);
    }
    if (s->cl_on && s->step_tick && !(s->step_tick & 15u) && !s->bar_fresh && (s->cl_left <= 1 || !song_plays(s))) {
        int t;                        /* looping a change: its last bar is over, back to its start (the notes
                                       * held end; the tails ring on) */
        for (t = 0; t < NSEQT; t++) {
            seq_trk_t *tr = &s->t[t];
            cancel_offs(s, t, o);
            tr->loop_on = 0;
            tr->fill_on = 0;
            kit_rt_clear(s, t);
        }
        do_start(s, 2, o);
        if (s->playing) {
            s->six_to_next = carry;
            six_tick(s, o);           /* (this sixteenth, from the loop's start: bar_fresh, no jump again) */
        }
        return;
    }
    if (s->cl_on && s->step_tick && !(s->step_tick & 15u) && !s->bar_fresh)
        s->cl_left--;
    if (s->bar_six >= s->bar_len)
        s->bar_six = 0;
    {
        int top = s->bar_six == 0 && !s->bar_fresh;           /* track 1's span came round */
        int line = s->step_tick && !(s->step_tick & 15u);     /* a bar line (16 sixteenths) */
        uint32_t ch = 0;
        int end = 0;
        if (song_plays(s) ? line && !s->bar_fresh : top)      /* the bar: cues, the song (its slots count bars
                                                               * of 16 sixteenths, whatever track 1's length) */
            ch = bar_end(s, 0, o, &end);
        else if (line && s->cue < NSCENE && !s->cue_end)   /* a bar line inside a longer pattern: a scene cued
                                                            * to the bar starts here */
            ch = bar_end(s, 0, o, &end);
        else if (line)                /* the patterns cued per track switch here, not later */
            for (int t = 0; t < NSEQT; t++)
                if (s->pcue[t] < NPATT) {
                    if (s->pcue[t] != s->ppat[t]) {
                        s->ppat[t] = s->pcue[t];
                        ch |= 1u << t;
                    }
                    s->pcue[t] = 0xFF;
                }
        if (end) {                    /* the song's over: stopped at its bar line, before this sixteenth's steps (the
                                       * sixteenth first in seq_advance) and its clock */
            stop_now(s, o);
            return;
        }
        if (ch)
            restart(s, ch);
        if (s->P->gen.prog != s->prog_seen)
            gen_prog_bar(s, 1);
        else if (line && !s->bar_fresh)
            gen_prog_bar(s, 0);
    }
    {
        uint32_t tc = to_change(s);
        s->to_change = (uint16_t)(tc > 0xFFFFu ? 0xFFFFu : tc);
    }
    riser_plan(s);
    mod_tick(s, s->step_tick && !(s->step_tick & 15u), o);
    s->bar_fresh = 0;
    s->bar16 = (uint8_t)(s->bar_six & 15);
    if (click && (s->bar16 & 3) == 0 && o->metro)
        o->metro(o->ctx, s->bar16 == 0);
    fire_fills(s, o);
    weave_tick(s);
    s->bar_six++;
    s->step_tick++;
    s->six_to_next = s->ext ? NEVER : carry + six_q8(s);
}

/* the clock in's tempo, from one tick more (D samples after the last). A tick is seen at its block's start, so one
 * tick's time is out by up to a block (5.8 ms, a fifth of a tick at 89 BPM): the tempo is the ticks over the time
 * since the clock came (or changed tempo), halved past 8 s so a slow drift is followed, and it moves only when that
 * leaves it by 0.3 %, to a tenth of a BPM. Tick by tick it swung 88-90 BPM, and the delay, timed by it, bent its
 * echoes (up to 4 semitones). A beat 3 % off the tempo is a new tempo, from that beat */
static void ext_tempo(seq_t *s, uint32_t d)
{
    float est, raw;
    if (d >= SEQ_FS / 2u || !s->ext_lock) {  /* a new clock (or one back after a gap): count from this tick */
        s->ext_t = s->ext_beat = 0;
        s->ext_n = 0;
        s->ext_bn = 0;
        s->ext_lock = 1;
        return;
    }
    s->ext_t += d;
    s->ext_beat += d;
    s->ext_n++;
    if (!s->ext_t)
        return;
    est = (float)SEQ_FS * 60.0f * (float)s->ext_n / (24.0f * (float)s->ext_t);
    if (++s->ext_bn < 24) {
        if (s->ext_lock == 1)             /* the first beat: the tempo so far */
            s->ext_bpm = est;
        return;
    }
    raw = (float)SEQ_FS * 60.0f / (float)s->ext_beat;
    if (raw > est * 1.03f || raw < est * 0.97f) {
        s->ext_t = s->ext_beat;
        s->ext_n = 24;
        est = raw;
    }
    if (s->ext_t > 8u * SEQ_FS) {
        s->ext_t >>= 1;
        s->ext_n >>= 1;
    }
    s->ext_beat = 0;
    s->ext_bn = 0;
    if (s->ext_lock == 1 || est > s->ext_bpm * 1.003f || est < s->ext_bpm * 0.997f)
        s->ext_bpm = (float)(int32_t)(est * 10.0f + 0.5f) * 0.1f;
    s->ext_lock = 2;
}

/* external clock ticks: arm the sixteenth and the steps they complete */
static void ext_ticks(seq_t *s)
{
    uint32_t n = s->ext_pending;
    int t;
    s->ext_pending = 0;
    for (; n; n--) {
        ext_tempo(s, s->ext_since);
        s->ext_since = 0;
        if (!s->playing || s->rec_wait)
            continue;
        if (++s->ext_six >= 6) {
            s->ext_six = 0;
            s->six_to_next = 0;
        }
        if (s->count_in)
            continue;
        for (t = 0; t < NSEQT; t++) {
            seq_trk_t *tr = &s->t[t];
            if (++tr->ext_ticks < ext_tps(s, t))
                continue;
            tr->ext_ticks = 0;
            if (tr->to_next == NEVER) {
                int32_t off = tr->off_q8;   /* this step's own offset, never early */
                tr->to_next = off > 0 ? (uint32_t)off : 0;
            }
        }
    }
}

/* ------------------------------------------------------------- the API --- */
void seq_init(seq_t *s, patterns_t *P, uint8_t (*par)[NTP_ALL])
{
    uint32_t i;
    uint8_t *z = (uint8_t *)s;
    int t;
    for (i = 0; i < sizeof *s; i++)
        z[i] = 0;
    s->P = P;
    s->par = par;
    s->bpm = 120.0f;
    s->ext_bpm = 120.0f;
    s->clock = SEQ_CLK_RECEIVE;
    s->cue = 0xFF;
    s->req_scene = 0xFF;
    s->rng = 0x2545F491u;
    for (i = 0; i < NPUNCH_FX; i++)
        s->punch_tgt[i] = 0xFF;
    for (t = 0; t < NSEQT; t++) {
        seq_trk_t *tr = &s->t[t];
        tr->rng = 0x9E3779B9u * (uint32_t)(t + 1);
        tr->to_next = NEVER;
        tr->sub_to_next = NEVER;
        tr->st_pool_lane = 0xFF;
        tr->jump_to = 0xFFFF;
        tr->bq_go = 0xFF;
        s->ppat[t] = P->scene[0].pat[t] < NPATT ? P->scene[0].pat[t] : 0;
        s->pcue[t] = 0xFF;
        s->wv_rec_at[t] = 0xFF;
    }
    for (t = 0; t < NTRK; t++) {
        s->player[t].arp_to_next = NEVER;
        s->player[t].arp_to_off = NEVER;
        s->player[t].sent_ch = (uint8_t)t;
        s->player[t].roll_to_next = NEVER;
        s->player[t].sroll_to_next = NEVER;
        s->player[t].sq_to_off = NEVER;
        s->player[t].chord[0] = 60;   /* strum's chord until keys held together set one: a major triad */
        s->player[t].chord[1] = 64;
        s->player[t].chord[2] = 67;
        s->player[t].nchord = 3;
    }
    for (i = 0; i < NLANE; i++)
        s->lrt[i].applied = LOCK_NONE;
    s->mod_pat = 0xFF;
    s->mute = P->scene[0].mute;
    for (int k = 0; k < NKITM; k++)
        s->kmute[k] = P->scene[0].kmute[k];
    s->brain_scale = BS_MAJOR;
    s->wv_ppat = (uint8_t)(P->scene[0].weave % NPATT);
    s->six_to_next = NEVER;
    s->clk_to_next = 0;
    s->kick_pocket = 0x1111u;
    cs_init(s);
    gl_init(s);
    bar_len_update(s);
}

uint32_t seq_until_event(seq_t *s, uint32_t n)
{
    uint32_t m = n, mo = NEVER, e;    /* the next event; the next off (an off may wait for an event just after it) */
    int t;
    if (s->kq_r != s->kq_w || s->req_start || s->req_cont || s->req_stop || s->req_scene != 0xFF)
        return 1;                     /* keys or requests wait: play them now */
    cs_until(s, &m, &mo);
    for (t = 0; t < NTRK; t++) {      /* the players run with the transport stopped too */
        const player_t *pl = &s->player[t];
        if (pl->arp_to_next != NEVER && (e = pl->arp_to_next >> 8) < m)
            m = e;
        if (pl->arp_to_off != NEVER && (e = pl->arp_to_off >> 8) < mo)
            mo = e;
        if (pl->roll_to_next != NEVER && (e = pl->roll_to_next >> 8) < m)
            m = e;
        if (pl->sroll_to_next != NEVER && (e = pl->sroll_to_next >> 8) < m)
            m = e;
        if (pl->sq_to_off != NEVER && (e = pl->sq_to_off >> 8) < mo)
            mo = e;
        if (s->gl.to_next[t] != NEVER && (e = s->gl.to_next[t] >> 8) < m)
            m = e;
    }
    for (t = 0; t < NSEQT; t++) {
        const seq_trk_t *tr = &s->t[t];
        uint32_t pend;
        for (pend = tr->off_mask; pend; pend &= pend - 1u)   /* (the pending ones: off_mask) */
            if ((e = tr->off[__builtin_ctz(pend)].off_at >> 8) < mo)
                mo = e;
    }
    if (s->playing) {
        for (t = 0; t < NSEQT; t++) {
            const seq_trk_t *tr = &s->t[t];
            if (tr->to_next != NEVER && (e = tr->to_next >> 8) < m)
                m = e;
            if (tr->sub_to_next != NEVER && (e = tr->sub_to_next >> 8) < m)
                m = e;
        }
        if (s->six_to_next != NEVER && (e = s->six_to_next >> 8) < m)
            m = e;
    }
    if (mo != NEVER && mo + SEQ_NEAR < m)   /* an off on its own: on time; else it joins the event after it */
        m = mo;
    return m ? m : 1;
}

static void dec(uint32_t *v, uint32_t dq)
{
    if (*v != NEVER)
        *v = *v > dq ? *v - dq : 0;
}

void seq_advance(seq_t *s, uint32_t k, const seq_sink_t *o)
{
    uint32_t dq = k << 8;
    int t, i, i2, guard;
    uint32_t m;
    adv_k = k;
    lane_in_call = 1;                         /* (each track's lanes made at their first use in this call: lane_mask) */
    s->ext_since += k;
    if (s->ext_pending)
        s->ext = 1;
    else if (s->ext && (s->ext_since > SEQ_FS / 2u || s->clock != SEQ_CLK_RECEIVE)) {   /* the clock gone for 0.5 s
                                                                                          (or not followed): internal */
        s->ext = 0;
        if (s->playing && !s->rec_wait) {
            for (t = 0; t < NSEQT; t++)
                if (s->t[t].to_next == NEVER && !s->count_in)
                    s->t[t].to_next = 0;
            if (s->six_to_next == NEVER)
                s->six_to_next = 0;
        }
    }
    brain_follow_par(s);
    if (s->req_stop) {
        s->req_stop = 0;
        stop_now(s, o);
    }
    if (s->req_start) {
        s->req_start = 0;
        do_start(s, 1, o);
    }
    if (s->req_cont) {
        s->req_cont = 0;
        do_start(s, 0, o);
    }
    if (s->req_scene != 0xFF) {       /* a scene now */
        uint8_t next[NSEQT];
        uint32_t ch = 0;
        int k2 = s->req_scene;
        s->req_scene = 0xFF;
        if (k2 < NSCENE) {
            scene_read(s, k2, next);
            if (mod_want(s, k2) != mod_cur(s))
                s->mod_new = 1;
            if (o->scene)
                o->scene(o->ctx, k2);
            for (t = 0; t < NSEQT; t++)
                if (next[t] != s->ppat[t]) {
                    s->ppat[t] = next[t];
                    ch |= 1u << t;
                }
            if (ch && s->playing)
                restart(s, ch);
            else if (ch)
                bar_len_update(s);
        }
    }
    if (s->ext_pending)
        ext_ticks(s);
    if (s->mod_hn)
        mod_hands(s, o);
    punch_update(s, o);
    players_follow_par(s, o);
    keys_play(s, o);
    punch_update(s, o);               /* the keys just played may have started a loop or a fill */
    if (s->playing)                   /* a scale or length changed: back in phase */
        for (t = 0; t < NSEQT; t++)
            resync(s, t);
    /* move time */
    for (t = 0; t < NSEQT; t++) {
        seq_trk_t *tr = &s->t[t];
        dec(&tr->to_next, dq);
        dec(&tr->sub_to_next, dq);
        if (t < NTRK)
            for (m = s->ksub[t]; m; m &= m - 1u)
                dec(&s->krt[t][__builtin_ctz(m)].sub, dq);
        tr->age += dq;
        for (m = tr->off_mask; m; m &= m - 1u)   /* (the pending ones: off_mask) */
            dec(&tr->off[__builtin_ctz(m)].off_at, dq);
    }
    for (t = 0; t < NTRK; t++) {
        dec(&s->player[t].arp_to_next, dq);
        dec(&s->player[t].arp_to_off, dq);
        dec(&s->player[t].roll_to_next, dq);
        dec(&s->player[t].sroll_to_next, dq);
        dec(&s->player[t].sq_to_off, dq);
        s->player[t].sroll_left = s->player[t].sroll_left > dq ? s->player[t].sroll_left - dq : 0;
        dec(&s->gl.to_next[t], dq);
    }
    cs_dec(s, dq);
    gl_update(s, k, o);
    for (i = 0; i < 8; i++)
        if (s->rec_note[i])
            s->rec_age[i] += dq;
    dec(&s->six_to_next, dq);
    if (!s->ext && s->clock == SEQ_CLK_SEND)     /* the clock waits for a stretch's end (its byte leaves after the render anyway):
                                       * not clamped, so a late tick keeps its lateness and the next is on time */
        s->clk_to_next -= (int32_t)dq;
    /* fire what is due */
    SQ_T(qf);
    for (guard = 0; guard < 8; guard++) {
        int fired = 0;
        if (s->playing && s->six_to_next < SEQ_DUE) {   /* the sixteenth first: its bar may restart tracks */
            SQ_T(q0);
            six_tick(s, o);
            SQ_ADD(0, q0);
            fired = 1;
        }
        for (i2 = 0; i2 < NSEQT; i2++) {       /* the aux tracks first, then the FOLLOW track: their steps set what
                                                * the others hear */
            seq_trk_t *tr;
            int src = brain_src(s), k = i2 - (NSEQT - NTRK);
            t = k < 0 ? NTRK + i2 : src < 0 ? k : k == 0 ? src : k <= src ? k - 1 : k;
            tr = &s->t[t];
            for (m = tr->off_mask; m; ) {      /* note-offs before a new step at the same time (the pending ones,
                                                * lowest first; the mask read again past each: as the scan was) */
                i = __builtin_ctz(m);
                if (tr->off[i].off_at < SEQ_DUE) {
                    fire_off(s, t, &tr->off[i], o);
                    fired = 1;
                }
                m = tr->off_mask & ~((2u << i) - 1u);
            }
            if (!s->playing)
                continue;
            if (tr->to_next < SEQ_DUE) {
                SQ_T(q1);
                fire_step(s, t, o);
                SQ_ADD(1, q1);
                fired = 1;
            }
            if (tr->sub_to_next < SEQ_DUE) {
                SQ_T(q2);
                fire_sub(s, t, o);
                SQ_ADD(2, q2);
                fired = 1;
            }
        }
        for (t = 0; t < NTRK; t++) {
            player_t *pl = &s->player[t];
            if (pl->arp_to_off < SEQ_DUE) {
                arp_off(s, t, o);
                fired = 1;
            }
            if (pl->sq_to_off < SEQ_DUE) {     /* a step's notes end (before the arp's next note) */
                step_arp_end(s, t, o);
                fired = 1;
            }
            if (pl->arp_to_next < SEQ_DUE) {
                s->quiet = pl->quiet && pl->nheld;   /* keys from MIDI in: the arp's notes stay in (a step's go out) */
                arp_fire(s, t, o);
                s->quiet = 0;
                fired = 1;
            }
            if (pl->roll_to_next < SEQ_DUE) {
                s->quiet = pl->quiet;        /* (the maestro's roll: always a key's) */
                roll_fire(s, t, o);
                s->quiet = 0;
                fired = 1;
            }
            if (pl->sroll_to_next < SEQ_DUE) {
                step_roll_fire(s, t, o);
                fired = 1;
            }
            if (s->gl.to_next[t] < SEQ_DUE) {
                gl_fire_trk(s, t, o);
                fired = 1;
            }
        }
        if (cs_fire_due(s, o))
            fired = 1;
        if (!fired)
            break;
    }
    SQ_ADD(6, qf);
    if (s->playing && !s->ext && s->clock == SEQ_CLK_SEND && s->clk_to_next < (int32_t)SEQ_DUE) {
        midi(o, 0xF8, 0, 0);
        s->clk_to_next += (int32_t)(six_q8(s) / 6u);   /* 24 ppqn */
    }
    /* the smooth things: bends (each stretch: the synth glides them across its chunks) and lock ramps (once a block) */
    for (t = 0; t < NSEQT; t++)
        bend_tick(s, t, k, o);
    mod_update(s, o);
    locks_tick(s, k, o);
    lane_masks_ok = lane_in_call = 0;
    punch_update(s, o);
    if (!s->playing && !s->ext)
        s->clk_to_next = 0;
}

/* the players' notes due now (a key's first: an arp aligned to now, a roll's first note): seq_advance's own loop,
 * the players only */
static void players_due(seq_t *s, const seq_sink_t *o)
{
    for (int t = 0; t < NTRK; t++) {
        player_t *pl = &s->player[t];
        if (pl->arp_to_off < SEQ_DUE)
            arp_off(s, t, o);
        if (pl->sq_to_off < SEQ_DUE)
            step_arp_end(s, t, o);
        if (pl->arp_to_next < SEQ_DUE) {
            s->quiet = pl->quiet && pl->nheld;
            arp_fire(s, t, o);
            s->quiet = 0;
        }
        if (pl->roll_to_next < SEQ_DUE) {
            s->quiet = pl->quiet;
            roll_fire(s, t, o);
            s->quiet = 0;
        }
        if (pl->sroll_to_next < SEQ_DUE)
            step_roll_fire(s, t, o);
    }
    cs_fire_due(s, o);
}

void seq_chord_key(seq_t *s, int key, int on, int vel)
{
    if (key >= 0 && key < 27)
        key_queue(s, KQ_CHORD, 0, key, on != 0, vel < 1 ? 104 : vel > 127 ? 127 : vel);
}
void seq_chord_all_off(seq_t *s) { key_queue(s, KQ_CHORD_OFF, 0, 0, 0, 0); }
void seq_glitch_key(seq_t *s, int gbit, int on)
{
    if (gbit >= 0 && gbit < 24)
        key_queue(s, KQ_GLITCH, 0, gbit, on != 0, 100);
}

void seq_keys_live(seq_t *s, uint32_t lead, const seq_sink_t *o)
{
    if (s->kq_r == s->kq_w)
        return;
    s->live_lead = lead;
    punch_update(s, o);
    keys_play(s, o);
    punch_update(s, o);               /* (as seq_advance: the keys may have started a loop or a fill) */
    players_due(s, o);
    s->live_lead = 0;
}

void seq_start_at(seq_t *s, int trk, int step)
{
    s->req_at_trk = (uint8_t)(trk >= 0 && trk < NSEQT ? trk : 0);
    s->req_at = (int16_t)(step > 0 && step < NSTEP ? step : 0);
    s->req_start = 1;
}
void seq_start(seq_t *s, int from_start)
{
    s->req_at = 0;
    if (from_start)
        s->req_start = 1;
    else
        s->req_cont = 1;
}
void seq_loop_change(seq_t *s, int k, int lead)
{
    s->cl_slot = (uint8_t)(k < 0 ? 0 : k);
    s->cl_lead = (uint8_t)(lead < 1 ? 1 : lead);
    s->cl_on = 1;
    s->song_on = 1;
    s->req_at = 0;
    s->req_start = 1;
}
void seq_stop(seq_t *s)
{
    /* Cancel only requests older than this Stop. A subsequent Start/Continue
     * queued before seq_advance must survive the deferred Stop cleanup. */
    s->req_start = s->req_cont = 0;
    s->req_stop = 1;
}
void seq_continue(seq_t *s) { s->req_cont = 1; }
void seq_ext_clock(seq_t *s)
{
    if (s->clock == SEQ_CLK_RECEIVE)
        s->ext_pending++;
}

void seq_cue_scene(seq_t *s, int scene, int at_end)
{
    if (scene < 0 || scene >= NSCENE)
        return;
    if (s->playing) {
        s->cue_end = (uint8_t)(at_end != 0);
        s->cue = scene == s->scene ? 0xFF : (uint8_t)scene;   /* the scene playing: no cue */
    } else
        s->req_scene = (uint8_t)scene;
}

int seq_cue_left(const seq_t *s)
{
    if (!s->playing || s->cue >= NSCENE || s->cue == s->scene || song_plays(s))
        return -1;
    if (!s->cue_end)                                  /* the sixteenths fired before the next bar line's */
        return (int)((16u - (s->step_tick & 15u)) & 15u);
    return s->bar_six >= s->bar_len ? 0 : (int)(s->bar_len - s->bar_six);
}

void seq_set_scene(seq_t *s, int scene)
{
    if (scene >= 0 && scene < NSCENE)
        s->req_scene = (uint8_t)scene;
}

int seq_morph_target(const seq_t *s)
{
    for (int i = 1; i < NSCENE; i++) {
        int k = (s->scene + i) % NSCENE;
        if (s->P->scene[k].used)
            return k;
    }
    return -1;
}

void seq_morph(seq_t *s, int pct)
{
    int k = seq_morph_target(s);
    s->morph = k < 0 || pct <= 0 ? 0 : (uint16_t)(k << 8 | (pct > 100 ? 100 : pct));
}

void seq_cue_pattern(seq_t *s, int trk, int pat)
{
    if (trk < 0 || trk >= NSEQT || pat < 0 || pat >= NPATT)
        return;
    if (s->playing)
        s->pcue[trk] = (uint8_t)pat;
    else {
        s->ppat[trk] = (uint8_t)pat;
        if (trk == 0)
            bar_len_update(s);
    }
}

void seq_key(seq_t *s, int trk, int note, int on, int vel) { key_queue(s, KQ_KEY, trk, note, on, vel); }
void seq_key_midi(seq_t *s, int trk, int note, int on, int vel) { key_queue(s, KQ_MIDI, trk, note, on, vel); }
void seq_key_all_off(seq_t *s, int trk) { key_queue(s, KQ_ALLOFF, trk, 0, 0, 0); }
void seq_pedal(seq_t *s, int trk, int on) { key_queue(s, KQ_PEDAL, trk, 0, on, 0); }
void seq_keys_let_go(seq_t *s, int trk) { key_queue(s, KQ_LETGO, trk, 0, 0, 0); }
void seq_midi_notes_off(seq_t *s) { key_queue(s, KQ_FLUSH, 0, 0, 0, 0); }
void seq_brain_key(seq_t *s, int note, int on) { key_queue(s, KQ_BRAIN, AUX_BRAIN, note, on, 0); }

void seq_punch_key(seq_t *s, int fx, int on, int target_trk)
{
    if (!PX_VALID(fx))
        return;
    key_queue(s, KQ_PUNCH, target_trk >= 0 && target_trk < NTRK ? target_trk : 15, fx, on, 0);
}

void seq_maestro_record(seq_t *s, int trk, const uint8_t *notes, int n)
{
    player_t *pl;
    int i;
    if (trk < 0 || trk >= NTRK)
        return;
    pl = &s->player[trk];
    if (n > SN * 2)
        n = SN * 2;
    pl->nchord = 0;
    for (i = 0; i < n; i++)
        pl->chord[i] = notes[i];
    pl->nchord = (uint8_t)n;
}

void seq_rec(seq_t *s, int on)
{
    s->rec = (uint8_t)(on != 0);
    s->rec_wait = (uint8_t)(on == 2 && !s->playing);
    if (on) {                                         /* auto: a take on an empty pattern finds its length */
        const tpat_t *tp = s->rec_target < NSEQT ? tpat(s, s->rec_target) : 0;
        int empty = tp != 0;
        for (int i = 0; empty && i < NSTEP; i++)
            empty = step_empty(pat_st(s->P, tp, i));
        s->ext_ok = (uint8_t)(s->rec_auto && empty);
    } else
        s->ext_ok = 0;
    s->ext_noted = 0;
    if (!on)
        ext_trim(s);
}

int seq_rec_pos(const seq_t *s, int trk)
{
    const seq_trk_t *tr;
    const tpat_t *tp;
    uint32_t L;
    if (trk < 0 || trk >= NSEQT)
        return 0;
    tr = &s->t[trk];
    tp = tpat(s, trk);
    if (!s->playing || !tr->started)
        return 0;
    L = tr->step_q8 ? tr->step_q8 : seq_step_q8(s, trk);
    if (tr->age < s->ahead) {         /* (the look-ahead: the step has not sounded yet; the one before is heard) */
        uint32_t age = tr->age + L - s->ahead;
        return age > L / 2u ? tr->pos : loop_before(tp, tr->pos);
    }
    return tr->age - s->ahead > L / 2u ? loop_after(tp, tr->pos, 0) : tr->pos;
}

void seq_rec_knob(seq_t *s, int trk, int param, int val)
{
    int k;
    if (trk < 0 || trk >= NSEQT)
        return;
    int p = seq_rec_pos(s, trk);
    k = lane_alloc(s->P->lane, trk, s->ppat[trk], param, p);
    if (k < 0)
        return;
    s->P->lane[k].val[LV(p)] = (uint8_t)(val > 254 ? 254 : val < 0 ? 0 : val);
}

int seq_step_rec(seq_t *s, int trk, int step, int note, int vel)
{
    step_t *st;
    int i;
    if (trk < 0 || trk >= NSEQT || step < 0 || step >= NSTEP || note < 1 || note > 127)
        return 0;
    st = pat_stw(s->P, tpat(s, trk), step);
    if (is_drum(s, trk)) {
        if (step_empty(st)) {
            st->vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
            st->len = 0;
        }
        if (!kit_add(st, note))
            return 0;
        kit_rec_fresh(s, trk, step, note);
        return 1;
    }
    if (step_empty(st)) {
        st->note[0] = (uint8_t)note;
        st->vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
        st->len = 0;
        return 1;
    }
    for (i = 0; i < SN; i++)
        if (st->note[i] == note)
            return 0;
    for (i = 0; i < SN; i++)
        if (!st->note[i]) {
            st->note[i] = (uint8_t)note;
            return 1;
        }
    return 0;
}

int seq_step_add_notes(seq_t *s, int trk, int step, const uint8_t *notes, int n, int vel)
{
    step_t *st;
    int i, k = 0;
    if (trk < 0 || trk >= NSEQT || step < 0 || step >= NSTEP)
        return 0;
    st = pat_stw(s->P, tpat(s, trk), step);
    for (i = 0; i < n; i++)
        if (is_drum(s, trk))
            kit_toggle(st, notes[i]);
        else
            step_toggle_note(st, notes[i]);
    if (vel > 0 && !step_empty(st))
        st->vel = (uint8_t)(vel > 127 ? 127 : vel);
    if (is_drum(s, trk))
        return __builtin_popcount(kit_mask(st));
    for (i = 0; i < SN; i++)
        k += st->note[i] != 0;
    return k;
}

void seq_bar_go(seq_t *s, int trk, int go, int from, int to)
{
    seq_trk_t *tr = &s->t[trk];
    tpat_t *tp = tpat(s, trk);
    if (!tr->started || tr->to_next == NEVER) {       /* stopped: the loop now */
        tr->bq_go = 0xFF;
        tp->lstart = (uint8_t)from;
        tp->lend = (uint8_t)to;
        return;
    }
    tr->bq_f = (uint8_t)from;
    tr->bq_e = (uint8_t)to;
    tr->bq_go = (uint8_t)go;
}

/* ------------------------------------------- generative suite public API --- */
void seq_gen_cmd(seq_t *s, int trk, int cmd)
{
    if (trk < 0 || trk >= NTRK || cmd <= GCMD_NONE || cmd > GCMD_REINIT)
        return;
    if (!s->playing) {
        s->gen_cmd[trk] = (uint8_t)cmd;
        gen_poll_cmds(s, trk);
    } else {
        s->gen_cmd[trk] = (uint8_t)cmd;
    }
}

/* Bake (Freeze) a track's active generative groove + timbre locks into an editable pattern & lock lanes. */
int seq_gen_bake_pat(seq_t *s, int trk, int pat, int bar_off, int turn_off)
{
    if (trk < 0 || trk >= NTRK || pat < 0 || pat >= NPATT)
        return 0;
    gen_trk_t *g = &s->P->gen.trk[trk];
    if (g->mode == GEN_OFF)
        return 0;
    tpat_t *tp = &s->P->pat[trk][pat];
    int len = pat_len(tp);
    if (len < 16)
        len = 16;
    tp_len_set(tp, len);
    if (g->mode == GEN_TURING && (!s->gen[trk].inited || s->gen[trk].inited_seed != g->seed))
        gen_turing_seed(s, trk, g->seed);

    /* Allocate timbre lock lanes if Timbre Gen is active */
    uint16_t tparams[4];
    int nt = g->tamt ? gen_timbre_params(s, trk, tparams) : 0;
    int tlanes[4][NQUART];                            /* (a lane for each page of the pattern's steps) */
    for (int i = 0; i < 4; i++)
        for (int q = 0; q < NQUART; q++)
            tlanes[i][q] = -1;
    for (int i = 0; i < nt; i++)
        for (int q = 0; q * PAGE_STEPS < len; q++) {
            tlanes[i][q] = lane_alloc(s->P->lane, trk, pat, tparams[i], q * PAGE_STEPS);
            if (tlanes[i][q] >= 0)
                for (int k = 0; k < PAGE_STEPS; k++)
                    s->P->lane[tlanes[i][q]].val[k] = LOCK_NONE;
        }

    uint8_t saved_last = s->gen[trk].last_note;
    uint8_t saved_tval = s->gen[trk].last_tval;
    int smooth_v = 64;
    s->gen[trk].last_note = 0;
    for (int step = 0; step < len; step++) {
        gen_out_t out;
        step_t *st = 0;

        gen_eval_step(s, trk, step, (step >> 4) + bar_off, 0, &out);
        if (pat_has(tp, step) || out.nnote || out.kit_m)   /* (an empty step on a quarter with no page stays unwritten) */
            st = pat_stw(s->P, tp, step);
        if (st) {
            for (int j = 0; j < SN; j++)
                st->note[j] = 0;
            st->vel = 100;
            st->len = 0;
            st->nudge = 0;
            st->comp = st->cval = st->cond = st->comp2 = st->cval2 = 0;
        }
        if (is_drum(s, trk)) {
            if (out.kit_m) {
                kit_set(st, out.kit_m);
                st->vel = out.vel;
                st->len = (uint8_t)step_len_code(out.gate_q);
            }
        } else if (out.nnote) {
            step_set_notes(st, out.note, out.nnote, out.vel);
            st->len = (uint8_t)step_len_code(out.gate_q);
            if (out.glide) {
                st->comp = SC_PORTAMENTO;
                st->cval = 3;
            }
            s->gen[trk].last_note = out.note[0];
        }
        /* Bake Timbre Gen values into parameter lock lanes */
        if (nt > 0) {
            int tv = out.timbre_v;
            if (g->trate == GM_SMOOTH) {
                smooth_v = (smooth_v * 3 + tv) >> 2;
                tv = smooth_v;
            }
            int write_lock = (g->trate == GM_SMOOTH) ||
                             (g->trate == GM_BAR && (step & 15) == 0) ||
                             (g->trate == GM_ACCENT && out.vel >= 100 && (out.nnote || out.kit_m)) ||
                             (g->trate == GM_STEP && (out.nnote || out.kit_m));
            if (write_lock) {
                for (int i = 0; i < nt; i++) {
                    const int l = tlanes[i][step / PAGE_STEPS];
                    if (l >= 0)
                        s->P->lane[l].val[LV(step)] = (uint8_t)gen_timbre_calc(s, trk, tparams[i], tv, g->tamt);
                }
            }
        }
    }
    s->gen[trk].last_note = saved_last;
    s->gen[trk].last_tval = saved_tval;
    if (turn_off)
        g->mode = GEN_OFF;
    return 1;
}

int seq_gen_bake(seq_t *s, int trk, int pat)
{
    return seq_gen_bake_pat(s, trk, pat, 0, 1);
}

/* What a planted track costs the FM-1. Per voice by Flora personality, in tenths of a microsecond a 128-sample block
 * takes on the host (tools/bench: the FM-1 spends about 7.5 % of a block on each microsecond; a grown techno roll
 * measured 78 % across both cores here against 81 % modelled). Order: analog, 303, wt, fm, chord, modal, sample,
 * slice, grain. LIGHTER is the personality a track steps down to when a roll is over budget. */
static const uint8_t PLANT_COST[9] = {21, 29, 14, 22, 19, 10, 5, 5, 20};
static const uint8_t PLANT_LIGHTER[9] = {2, 0, 5, 2, 2, 5, 6, 7, 5};

static int plant_voices(const uint8_t ft[NTRK], int style, int t) /* tenths of a voice sounding at once on track t */
{
    if (t == 1)
        return ft[t] == 1 ? 10 : 12;                /* a bass line: one voice and a release tail (303: legato) */
    if (t == 2 && style != GST_IDM && style != GST_TRAP)
        return 30;                                  /* chords and pads: three notes ring together */
    return 13;
}

/* The cost of tracks 2..last+1 sounding together, in hundredths of a microsecond a block. */
int seq_gen_plant_cost(const uint8_t ft[NTRK], int style, int last)
{
    int sum = 0;
    for (int t = 1; t <= last; t++)
        sum += PLANT_COST[ft[t]] * plant_voices(ft, style, t);
    return sum;
}

/* Steps the tracks down to lighter personalities until the groove scenes (tracks 2-4) and the peak scene (2-6)
 * fit the budget, the cheapest-to-lose sound last: biggest saving first, the higher track on a tie. The bass keeps
 * its voice; tracks 3-4 give up one step, 5-6 two. A style whose table already fits is left as it is. */
static void plant_fit(uint8_t ft[NTRK], int style)
{
    uint8_t steps[NTRK] = {0};
    for (int last = 3; last <= 5; last += 2) {
        const int max = last == 3 ? SEQ_PLANT_CORE_MAX : SEQ_PLANT_PEAK_MAX;
        while (seq_gen_plant_cost(ft, style, last) > max) {
            int best = -1, gain = 0;
            for (int t = 2; t <= last; t++) {
                int g = (PLANT_COST[ft[t]] - PLANT_COST[PLANT_LIGHTER[ft[t]]]) * plant_voices(ft, style, t);
                if (steps[t] < (t >= 4 ? 2 : 1) && g > 0 && g >= gain) {
                    best = t;
                    gain = g;
                }
            }
            if (best < 0)
                break;
            ft[best] = PLANT_LIGHTER[ft[best]];
            steps[best]++;
        }
    }
}

/* Configure a single track's generative role inside a concrete genre st (GST_HOUSE..GST_CHIPTUNE). */
static void gen_config_track(seq_t *s, int t, int st, uint32_t rt)
{
    gen_trk_t *g = &s->P->gen.trk[t];
    if (t == 0) { /* Track 1: Genre-Authentic Drum Foundation */
        gen_trk_defaults(g, t, GEN_SEED);
        g->p1 = GR_KICK;
        g->p2 = (uint8_t)(st == GST_ATMO ? 42 : st == GST_LOFI ? 54 : (st == GST_DNB || st == GST_HYPERPOP) ? 80 : 68);
        g->p3 = (uint8_t)((rt >> 4) & 3u);
        g->timbre = st == GST_IDM ? GT_DECAY : GT_OFF;
        g->tamt = (uint8_t)(st == GST_IDM ? 56 : 0);
    } else if (t == 1) { /* Track 2: Genre Bass / 808 / Reese / Sub */
        if (st == GST_IDM) {
            gen_trk_defaults(g, t, GEN_TURING);
            g->p1 = (uint8_t)(8 + ((rt & 1u) ? 4 : 0));
            g->p2 = 70;
            g->p3 = 1;
            g->p4 = 82;
            g->timbre = GT_CUT;
            g->tamt = 78;
            g->trate = GM_ACCENT;
        } else if (st == GST_ATMO) {
            gen_trk_defaults(g, t, GEN_SEED);
            g->p1 = GR_BASS;
            g->p2 = 44;
            g->p3 = GP_ABAC;
            g->timbre = GT_CUT;
            g->tamt = 56;
            g->trate = GM_SMOOTH;
        } else {
            gen_trk_defaults(g, t, GEN_SEED);
            g->p1 = GR_BASS;
            g->p2 = (uint8_t)(st == GST_SYNTHWAVE || st == GST_CHIPTUNE ? 80 : st == GST_LOFI ? 52 : st == GST_TRAP ? 62 : 68);
            g->p3 = GP_AAAB;
            g->timbre = GT_CUT;
            g->tamt = (uint8_t)(st == GST_CHIPTUNE ? 0 : 54);
            g->trate = GM_SMOOTH;
        }
        g->oct = 1;
    } else if (t == 2) { /* Track 3: Harmony / Chords / Pad / Dark Bell */
        if (st == GST_IDM) {
            gen_trk_defaults(g, t, GEN_TURING);
            g->p1 = (uint8_t)(7 + gen_mod(rt, 5u));
            g->p2 = 76;
            g->p3 = 2;
            g->p4 = 72;
            g->timbre = GT_ALL;
            g->tamt = 68;
        } else if (st == GST_TRAP) {
            gen_trk_defaults(g, t, GEN_SEED);
            g->p1 = (rt & 1u) ? GR_LEAD : GR_CHORD;
            g->p2 = 48;
            g->p3 = GP_ABAC;
            g->timbre = GT_CUT;
            g->tamt = 52;
            g->trate = GM_SMOOTH;
        } else {
            gen_trk_defaults(g, t, GEN_SEED);
            g->p1 = (st == GST_ATMO || st == GST_SYNTHWAVE) ? GR_PAD : GR_CHORD;
            g->p2 = (uint8_t)(st == GST_ATMO ? 42 : st == GST_HOUSE ? 64 : 56);
            g->p3 = GP_ABAC;
            g->timbre = st == GST_CHIPTUNE ? GT_OFF : GT_CUT;
            g->tamt = (uint8_t)(st == GST_CHIPTUNE ? 0 : 56);
            g->trate = GM_SMOOTH;
        }
        g->oct = 2;
    } else if (t == 3) { /* Track 4: Hook Lead / Signature Arp */
        if (st == GST_SYNTHWAVE || st == GST_CHIPTUNE) {
            gen_trk_defaults(g, t, GEN_SEED);
            g->p1 = GR_ARP;
            g->p2 = (uint8_t)(st == GST_CHIPTUNE ? 92 : 78);
            g->p3 = GP_AAAB;
            g->timbre = st == GST_CHIPTUNE ? GT_OFF : GT_CUT;
            g->tamt = (uint8_t)(st == GST_CHIPTUNE ? 0 : 62);
        } else if (st == GST_ATMO) {
            gen_trk_defaults(g, t, GEN_EUCLID);
            g->p1 = 3;
            g->p2 = 16;
            g->p3 = (uint8_t)gen_mod(rt >> 8, 16u);
            g->p4 = 1;
            g->timbre = GT_TIMBRE;
            g->tamt = 64;
        } else if (st == GST_IDM) {
            gen_trk_defaults(g, t, GEN_EUCLID);
            g->p1 = (uint8_t)(5 + gen_mod(rt >> 4, 4u));
            g->p2 = (uint8_t)(11 + gen_mod(rt >> 8, 6u));
            g->p3 = (uint8_t)gen_mod(rt >> 12, g->p2);
            g->p4 = 1;
            g->timbre = GT_TIMBRE;
            g->tamt = 70;
        } else {
            gen_trk_defaults(g, t, GEN_SEED);
            g->p1 = ((rt & 3u) == 0u && st != GST_LOFI) ? GR_ARP : GR_LEAD;
            g->p2 = (uint8_t)(st == GST_LOFI ? 54 : st == GST_HYPERPOP ? 74 : 64);
            g->p3 = GP_ABAC;
            g->timbre = GT_CUT;
            g->tamt = 56;
        }
        g->oct = (uint8_t)(st == GST_LOFI ? 2 : 3);
    } else if (t == 4) { /* Track 5: Counter-Melody / Top Sparkle / Acid / Chip Hero Lead */
        if (st == GST_CHIPTUNE || st == GST_HYPERPOP || st == GST_SYNTHWAVE || st == GST_HOUSE) {
            gen_trk_defaults(g, t, GEN_SEED);
            g->p1 = GR_LEAD;
            g->p2 = 60;
            g->p3 = GP_CALL;
            g->timbre = st == GST_CHIPTUNE ? GT_OFF : GT_PAN;
            g->tamt = (uint8_t)(st == GST_CHIPTUNE ? 0 : 54);
        } else {
            gen_trk_defaults(g, t, (rt & 1u) ? GEN_TURING : GEN_CONTOUR);
            if (g->mode == GEN_TURING) {
                g->p1 = (uint8_t)(6 + gen_mod(rt >> 4, 7u));
                g->p2 = 70;
                g->p3 = 2;
                g->p4 = 85;
            } else {
                g->p1 = (uint8_t)gen_mod(rt >> 4, NGEN_CONTOUR);
                g->p2 = 46;
                g->p3 = 90;
            }
            g->timbre = GT_PAN;
            g->tamt = 60;
        }
        g->trate = GM_SMOOTH;
        g->oct = 3;
    } else { /* Track 6..8: Texture / Pad Wash / Perc Sparkle */
        gen_trk_defaults(g, t, (rt & 1u) ? GEN_CONTOUR : GEN_SEED);
        if (g->mode == GEN_SEED) {
            g->p1 = (t == 5) ? GR_PAD : GR_PERC;
            g->p2 = 46;
            g->p3 = GP_CALL;
        } else {
            g->p1 = (uint8_t)gen_mod(rt >> 4, NGEN_CONTOUR);
            g->p2 = 42;
            g->p3 = 88;
        }
        g->timbre = GT_PAN;
        g->tamt = 60;
        g->trate = GM_SMOOTH;
        g->oct = 3;
    }
    g->seed = (uint8_t)(1u + gen_mod(rt >> 16, 126u));
    g->accent = (uint8_t)(48 + gen_mod(rt >> 24, 52u));
    seq_gen_cmd(s, t, GCMD_REINIT);
    seq_gen_cmd(s, t, GCMD_ANCHOR);
}

/* Re-roll a single track cleanly inside the active genre, leaving all other tracks untouched. */
void seq_gen_reroll_track(seq_t *s, int trk, uint32_t seed)
{
    if (!s || !s->P || trk < 0 || trk >= NTRK)
        return;
    uint32_t r = st_hash(seed ^ (uint32_t)(trk + 1) * 0x9E3779B9u);
    int st = s->P->gen.style;
    if (st <= GST_ANY || st >= NGEN_STYLE)
        st = 1 + (int)gen_mod(r, (uint32_t)(NGEN_STYLE - 1));
    gen_config_track(s, trk, st, r);
}

/* Style-aware whole-scene generative composer across all 9 flagship genres. Configures Flora personalities,
 * generative engines, Timbre Gen, chord progression, and active vs resting tracks while respecting GEN_LOCK. */
int seq_gen_style_seed(seq_t *s, int style, uint32_t seed, uint8_t flora_types[NTRK], uint16_t *mute_out)
{
    /* Flora personality IDs matching FL_TYPE_N in pages.c:
     * 0=analog, 1=acid 303, 2=wtable, 3=fm 2-op, 4=chord, 5=modal, 6=sample, 7=slice 8, 8=grain */
    static const uint8_t PROGS[NGEN_STYLE][2] = {
        {HP_POP, HP_DORIAN},     /* any */
        {HP_DORIAN, HP_POP},     /* house */
        {HP_MINOR, HP_NEOSOUL},  /* dnb */
        {HP_NEOSOUL, HP_JAZZ},   /* lofi */
        {HP_MINOR, HP_ACID},     /* trap */
        {HP_MINOR, HP_POP},      /* synthwave */
        {HP_LYDIAN, HP_MINOR},   /* idm */
        {HP_AMBIENT, HP_LYDIAN}, /* atmo */
        {HP_POP, HP_LYDIAN},     /* hyperpop */
        {HP_POP, HP_MINOR},      /* chiptune */
    };
    static const uint8_t FTYPES[NGEN_STYLE][NTRK] = {
        {0xFF, 0, 4, 2, 3, 5, 8, 1}, /* any (overridden below) */
        {0xFF, 0, 4, 3, 2, 5, 0, 4}, /* house: analog bass, chord stabs, fm organ, wt lead, modal perc */
        {0xFF, 0, 2, 4, 5, 3, 8, 1}, /* dnb: analog sub, wt reese/pad, liquid chord, modal bell, fm stab */
        {0xFF, 0, 3, 5, 8, 4, 2, 0}, /* lofi: warm sub, fm rhodes, modal kalimba, grain texture, chord */
        {0xFF, 0, 5, 3, 2, 4, 8, 1}, /* trap: 808 sub, dark bell, fm pluck, wt lead, chord */
        {0xFF, 0, 4, 0, 3, 2, 5, 4}, /* synthwave: analog bass, chord pad, analog arp, fm lead, wt shimmer */
        {0xFF, 3, 5, 2, 8, 1, 4, 3}, /* idm: fm spiky bass, modal cascade, wt morph, grain stutter, 303 */
        {0xFF, 5, 4, 2, 8, 3, 5, 0}, /* atmo: modal sub/arp, wide chord pad, wt wash, grain cloud, fm chime */
        {0xFF, 1, 3, 2, 0, 5, 4, 1}, /* hyperpop: acid/dist bass, fm chords (steps down via plant_fit), wt supersaw, analog arp */
        {0xFF, 2, 4, 2, 3, 5, 2, 0}, /* chiptune: wt tri/pulse bass, chip triad, wt 16th square arp, fm lead, modal blip */
    };
    if (!s || !s->P)
        return 0;
    uint32_t r = st_hash(seed ^ 0x5EED1234u);
    int st = (style > GST_ANY && style < NGEN_STYLE) ? style : (1 + (int)gen_mod(r, (uint32_t)(NGEN_STYLE - 1)));
    uint8_t lock = GEN_LOCK(s->P->gen);
    uint16_t active_mask = 0u;
    int nactive = 0;
    uint8_t fit[NTRK];

    for (int t = 0; t < NTRK; t++)
        fit[t] = FTYPES[st][t];
    plant_fit(fit, st);
    s->P->gen.style = (uint8_t)(style < NGEN_STYLE ? style : GST_ANY);
    if (!lock) {
        s->P->gen.prog = PROGS[st][(r >> 4) & 1u];
        s->P->gen.prog_rate = (uint8_t)(st == GST_ATMO ? 2 : 1);
    } else if (s->P->gen.prog == HP_MANUAL) {
        s->P->gen.prog = PROGS[st][(r >> 4) & 1u];
    }
    s->P->gen.energy = (uint8_t)(st == GST_ATMO ? 46 : st == GST_LOFI ? 54 : (st == GST_DNB || st == GST_HYPERPOP) ? 78 : 68);
    s->P->gen.evolve = (uint8_t)(st == GST_IDM ? 86 : st == GST_ATMO ? 72 : 64);
    s->P->gen.bloom = (uint8_t)(st == GST_ATMO ? 42 : 0);
    if (!GEN_POCKET(s->P->gen))
        GEN_POCKET(s->P->gen) = 64;
    GEN_FLAGS(s->P->gen) &= (uint8_t)~GEN_FL_BREAK;
    GEN_FILL(s->P->gen) = 0u;

    for (int t = 0; t < NTRK; t++) {
        gen_trk_t *g = &s->P->gen.trk[t];
        uint32_t rt = st_hash(r ^ (uint32_t)(t + 1) * 0x9E3779B9u);
        uint8_t ftype = fit[t];
        if (flora_types)
            flora_types[t] = is_drum(s, t) ? 0xFF : ftype;
        if ((lock >> t) & 1u) {
            /* Locked track: preserve its exact pattern/generator & current mute status */
            if (!(s->mute & (1u << t))) {
                active_mask |= (uint16_t)(1u << t);
                nactive++;
            }
            continue;
        }
        if (t >= 6) {
            g->mode = GEN_OFF;
            continue;
        }
        /* Active subset: T1 drums (except atmo occasionally rests), T2-T4 core, T5-T6 selectively active */
        int on = (t == 0 && st != GST_ATMO) || (t >= 1 && t <= 3) ||
                 (t == 4 && (st == GST_CHIPTUNE || (rt & 3u) != 0u)) ||
                 (t == 5 && ((rt & 3u) == 0u));
        if (st == GST_ATMO && t == 0)
            on = (rt & 3u) == 0u;
        if (!on) {
            gen_trk_defaults(g, t, (rt & 1u) ? GEN_CONTOUR : GEN_EUCLID);
            g->seed = (uint8_t)(1u + gen_mod(rt >> 8, 126u));
            g->timbre = GT_CUT;
            g->tamt = 48;
            continue;
        }
        active_mask |= (uint16_t)(1u << t);
        nactive++;
        gen_config_track(s, t, st, rt);
    }

    if (mute_out) {
        /* Unmute only the selected active subset on tracks 0..7; preserve aux tracks */
        uint16_t m = s->mute & ~0xFFu;
        for (int t = 0; t < NTRK; t++)
            if (!((active_mask >> t) & 1u))
                m |= (uint16_t)(1u << t);
        *mute_out = m;
    }
    return nactive;
}

/* Generate a complete 4-scene evolving arrangement (S1 Intro -> S2 Groove -> S3 Break -> S4 Peak)
 * baked cleanly into patterns P1..P3 and wired into Song Mode! */
int seq_gen_grow_song(seq_t *s, int style, uint32_t seed, uint8_t flora_types[NTRK])
{
    uint16_t core_mute = 0u;
    int n = seq_gen_style_seed(s, style, seed, flora_types, &core_mute);
    if (!n)
        return 0;

    /* Bake 3 progressive pattern variations (P1 sparse/intro, P2 core groove, P3 energetic peak) */
    uint8_t base_energy = s->P->gen.energy;
    for (int p = 0; p < 3; p++) {
        s->P->gen.energy = (uint8_t)gen_clampi((int)base_energy + (p == 0 ? -16 : p == 2 ? 18 : 0), 18, 120);
        for (int t = 0; t < NTRK; t++) {
            if (s->P->gen.trk[t].mode != GEN_OFF)
                seq_gen_bake_pat(s, t, p, p, 0);
        }
    }
    s->P->gen.energy = base_energy;
    for (int t = 0; t < NTRK; t++)
        s->P->gen.trk[t].mode = GEN_OFF;

    /* Build 4 contrasting scenes: S1 Intro, S2 Groove, S3 Break, S4 Peak */
    uint16_t intro_m = (uint16_t)(core_mute | 0xF8u); /* keep first 2-3 foundation tracks */
    if ((core_mute & 1u) == 0u)
        intro_m = (uint16_t)(core_mute | 0xFCu);      /* drums + bass intro */
    else
        intro_m = (uint16_t)(core_mute | 0xF1u);      /* ambient: pad/modal intro */
    uint16_t break_m = (uint16_t)(core_mute | 0x03u); /* mute drums & bass for breakdown */
    if ((break_m & 0xFFu) == 0xFFu)
        break_m &= ~(1u << 2);
    uint16_t peak_m = (uint16_t)(core_mute & ~((uint16_t)0x1Fu)); /* unlock tracks 1..5 on peak */

    static const uint8_t SC_PAT[4] = {0, 1, 0, 2};    /* P1, P2, P1, P3 */
    static const uint8_t SC_REP[4] = {2, 4, 2, 4};    /* bars per section */
    uint16_t sc_mutes[4] = {intro_m, core_mute, break_m, peak_m};
    for (int sc = 0; sc < 4; sc++) {
        scene_t *sn = &s->P->scene[sc];
        sn->used = 1;
        sn->mute = sc_mutes[sc];
        for (int t = 0; t < NSEQT; t++)
            sn->pat[t] = t < NTRK ? SC_PAT[sc] : 0;
        for (int k = 0; k < NKITM; k++)
            sn->kmute[k] = 0;
    }
    /* Wire Song Mode: S1(2) -> S2(4) -> S3(2) -> S4(4) */
    s->P->song.len = 4;
    s->P->song.loop = 1;
    for (int i = 0; i < 4; i++) {
        s->P->song.slot[i].scene = (uint8_t)i;
        s->P->song.slot[i].rep = SC_REP[i];
    }
    return 4;
}

/* ------------------------------------------- 8-slot rolling Gen History --- */
void seq_gen_hist_init(gen_hist_t *h)
{
    if (!h)
        return;
    for (uint32_t i = 0; i < sizeof *h; i++)
        ((uint8_t *)h)[i] = 0;
}

void seq_gen_hist_push(gen_hist_t *h, const seq_t *s, const uint8_t flora_types[NTRK], uint16_t mute)
{
    if (!h || !s || !s->P)
        return;
    /* Skip identical consecutive snapshot */
    if (h->count > 0) {
        uint8_t prev_ix = (uint8_t)((h->head + NGEN_HIST - 1u) % NGEN_HIST);
        const gen_hist_slot_t *pr = &h->slot[prev_ix];
        int same = pr->valid && pr->mute == mute;
        for (uint32_t i = 0; same && i < sizeof(gen_store_t); i++)
            if (((const uint8_t *)&pr->gen)[i] != ((const uint8_t *)&s->P->gen)[i])
                same = 0;
        for (int t = 0; same && t < NTRK; t++) {
            if (pr->sr_gate[t] != s->gen[t].sr_gate)
                same = 0;
            for (int k = 0; same && k < 16; k++)
                if (pr->sr_pitch[t][k] != s->gen[t].sr_pitch[k])
                    same = 0;
        }
        if (same)
            return;
    }
    gen_hist_slot_t *sl = &h->slot[h->head];
    sl->gen = s->P->gen;
    sl->mute = mute;
    for (int t = 0; t < NTRK; t++) {
        sl->sr_gate[t] = s->gen[t].sr_gate;
        for (int k = 0; k < 16; k++)
            sl->sr_pitch[t][k] = s->gen[t].sr_pitch[k];
        sl->flora_type[t] = flora_types ? flora_types[t] : 0xFF;
    }
    sl->valid = 1;
    h->head = (uint8_t)((h->head + 1u) % NGEN_HIST);
    if (h->count < NGEN_HIST)
        h->count++;
    h->cursor = (uint8_t)(h->count - 1u);
}

int seq_gen_hist_restore(gen_hist_t *h, seq_t *s, int pos, uint8_t flora_out[NTRK], uint16_t *mute_out)
{
    if (!h || !s || !s->P || h->count == 0)
        return 0;
    if (pos < 0)
        pos = 0;
    if (pos >= (int)h->count)
        pos = (int)h->count - 1;
    uint8_t oldest = h->count < NGEN_HIST ? 0u : h->head;
    uint8_t ix = (uint8_t)((oldest + (uint8_t)pos) % NGEN_HIST);
    const gen_hist_slot_t *sl = &h->slot[ix];
    if (!sl->valid)
        return 0;
    s->P->gen = sl->gen;
    for (int t = 0; t < NTRK; t++) {
        s->gen[t].sr_gate = sl->sr_gate[t];
        for (int k = 0; k < 16; k++)
            s->gen[t].sr_pitch[k] = sl->sr_pitch[t][k];
        s->gen[t].inited = 1;
        s->gen[t].inited_seed = sl->gen.trk[t].seed;
        if (flora_out)
            flora_out[t] = sl->flora_type[t];
    }
    if (mute_out)
        *mute_out = sl->mute;
    h->cursor = (uint8_t)pos;
    return 1;
}

int seq_gen_hist_step(gen_hist_t *h, seq_t *s, int delta, uint8_t flora_out[NTRK], uint16_t *mute_out)
{
    if (!h || h->count == 0)
        return 0;
    int next = (int)h->cursor + delta;
    if (next < 0)
        next = 0;
    if (next >= (int)h->count)
        next = (int)h->count - 1;
    if (next == (int)h->cursor && delta != 0)
        return 0;
    return seq_gen_hist_restore(h, s, next, flora_out, mute_out);
}

void seq_gen_preview(seq_t *s, int trk, int bar_i, seq_gen_prev_t *out)
{
    int i, smooth_v = 64;
    if (!out)
        return;
    out->gate = 0;
    for (i = 0; i < 16; i++)
        out->pitch[i] = 0, out->vel[i] = 0, out->timbre[i] = 64;
    if (!s || !s->P || trk < 0 || trk >= NTRK)
        return;
    const gen_trk_t *g = &s->P->gen.trk[trk];
    if (g->mode == GEN_OFF)
        return;
    if (g->mode == GEN_TURING) {
        int len = gen_clampi(g->p1, 2, 16);
        uint16_t sg = s->gen[trk].inited && s->gen[trk].inited_seed == g->seed ? s->gen[trk].sr_gate : 0u;
        for (i = 0; i < len; i++) {
            int on, pv;
            if (s->gen[trk].inited && s->gen[trk].inited_seed == g->seed) {
                on = (int)((sg >> i) & 1u);
                pv = s->gen[trk].sr_pitch[i];
            } else {
                uint32_t h = st_hash(((uint32_t)g->seed + 1u) * 0x9E3779B9u ^ (uint32_t)i * 0x85EBCA6Bu);
                on = (h & 15u) < 10u;
                pv = (int)((h >> 8) & 127u);
            }
            if (on)
                out->gate |= (uint16_t)(1u << i);
            out->pitch[i] = (uint8_t)pv;
            out->vel[i] = (uint8_t)(on ? 72 + ((pv * (int)g->accent) >> 8) : 0);
            out->timbre[i] = (uint8_t)pv;
        }
        return;
    }
    for (i = 0; i < 16; i++) {
        gen_out_t go;
        int tv;
        gen_eval_step(s, trk, i, bar_i, 0, &go);
        if (go.nnote || go.kit_m) {
            out->gate |= (uint16_t)(1u << i);
            if (go.nnote)
                out->pitch[i] = (uint8_t)gen_clampi(((int)go.note[0] - 36) * 2, 12, 127);
            else {
                int lo = 0;
                while (lo < 15 && !((go.kit_m >> lo) & 1u))
                    lo++;
                out->pitch[i] = (uint8_t)gen_clampi(28 + lo * 12, 24, 120);
            }
            out->vel[i] = go.vel;
        }
        tv = go.timbre_v;
        if (g->trate == GM_SMOOTH) {
            smooth_v = (smooth_v * 3 + tv) >> 2;
            tv = smooth_v;
        }
        out->timbre[i] = (uint8_t)gen_clampi(64 + (((tv - 64) * (int)(g->tamt ? g->tamt : 64)) >> 7), 0, 127);
    }
}

void seq_gen_chord_name(const seq_t *s, char *out)
{
    static const char *const NOTE_N[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    uint8_t ch[SN];
    int n = gen_chord_tones(s, ch);
    int root = ch[0] % 12;
    const char *rn = NOTE_N[root];
    char *q = out;
    while (*rn)
        *q++ = *rn++;
    if (n >= 3) {
        int i3 = (ch[1] - ch[0] + 120) % 12;
        int i5 = (ch[2] - ch[0] + 120) % 12;
        int i7 = n >= 4 ? (ch[3] - ch[0] + 120) % 12 : 0;
        const char *suf = "";
        if (i3 == 3 && i5 == 6) suf = "dim";
        else if (i3 == 2) suf = "sus2";
        else if (i3 == 5) suf = "sus4";
        else if (i3 == 3) suf = (i7 == 10) ? "m7" : (i7 == 11) ? "mM7" : "m";
        else if (i3 == 4) suf = (i7 == 11) ? "maj7" : (i7 == 10) ? "7" : "";
        while (*suf)
            *q++ = *suf++;
    }
    *q = 0;
}
