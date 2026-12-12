/* SPDX-License-Identifier: MPL-2.0 */
/* SoundPlant synth: a pool of 16 voices playing three engines:
 *   EG_FLORA    ("flora"): unified dual-generator modular synthesizer with 6 swappable Gen 1 cores
 *                          (analog/unison, wavetable, TZFM, chord stack, physical modal, sample/slice/grain),
 *                          5 swappable Gen 2 modes (off, analog, sub, noise/exciter, ring/AM/sync X-Mod),
 *                          dedicated sub, pre-filter wavefolder/drive shaper, bipolar Env>Mod matrix,
 *                          organic analog drift, 7 filter models incl. 18 dB diode Acid and 5-vowel formant, LFO &
 *                          2 insert FX.
 *   EG_DRUMLINE ("kit"):   11-pad drum synthesizer/sampler (dsp/drumline.c).
 *   EG_MIDI     ("midi"):  external MIDI out track with 8 assignable CCs.
 *
 * A track's sound is a flat byte array par[NTP]. Continuous values are 0..127, switches small integers
 * (ranges in tp_info() / tp_info_par()). The same index space addresses parameter locks (seq/pattern.h
 * lane_t.param), LFO destinations and MIDI CCs.
 *
 * Threads: synth_render() runs in the audio interrupt; the main loop only writes par[] bytes and
 * calls synth_note_* through the engine's command queue (app/engine.c). Float, no libm: fastmath.h. */
#pragma once
#include <stdint.h>
#include "efx.h"
#include "sample.h"

#define SY_SR 44100.0f
#define NTRK 8                        /* instrument tracks (seq/pattern.h agrees) */
#define SY_CHUNK 64                   /* control rate: envelopes, LFO, glides, locks */
#define NVOICE 16                     /* synth voices, all tracks */
#define NVOICE_TRK 6                  /* the most one track takes */
#define SY_VOICE_UNITS 7              /* synth_voice_cost units of a typical rich voice (the demo songs' mean: 7.0 to 8.6) */
#define SY_NO_LIMIT 0xFFFF            /* synth_limit's units: no budget */
#define TT_VOICES 2                   /* chord source voices a track (each note 4 oscillators) */

/* the three engines (PROJ_FORMAT 37 migrated legacy 14-engine slots -> EG_FLORA / EG_DRUMLINE / EG_MIDI) */
enum { EG_FLORA, EG_DRUMLINE, EG_MIDI, NENGINE };

/* EG_FLORA Gen 1 sources (TP_E1) */
enum { FL_ANALOG, FL_WT, FL_FM, FL_CHORD, FL_MODAL, FL_SAMPLE, NFL_SRC };
/* EG_FLORA Gen 2 modes (TP_O2WAVE) */
enum { FG2_OFF, FG2_ANALOG, FG2_SUB, FG2_NOISE, FG2_XMOD, FG2_CHIP, NFG2 };
/* EG_FLORA Env>Mod destinations (TP_KCROSS) */
enum { FMD_TIMBRE, FMD_PITCH, FMD_SHAPE, FMD_GEN2, NFMD };
/* EG_FLORA Sample playback modes (TP_E4 when TP_E1 == FL_SAMPLE) */
enum { FSM_ONESHOT, FSM_LOOP, FSM_REV, FSM_SLICE8, FSM_SLICE16, FSM_GRAIN, FSM_SLICEC, NFSM };
/* EG_FLORA Modal materials (TP_E2 when TP_E1 == FL_MODAL) */
enum { FL_MAT_STRING, FL_MAT_MARIMBA, FL_MAT_GLASS, FL_MAT_BELL, FL_MAT_PIPE, FL_MAT_DRUM, NFL_MAT };

#define TT_NCHORD 18                  /* 16 chord shapes + "in key" + "conductor" */
#define TT_INKEY 16
#define TT_COND 17
#define FL_MOD_SLOTS 6                /* waveguide delay line slots for FL_MODAL string/pipe */
#define FL_MOD_LEN 768                /* reaches down to ~57 Hz (Bb1) without octave fold */

/* the conductor, for FL_CHORD's "in key" and "conductor" modes */
void synth_conductor(int key, uint16_t scale_mask, uint32_t chord);
void flora_chord_voices(const uint8_t *par, float *semis, float *pan);

static inline int eg_synth(int e) { return e == EG_FLORA; }
static inline int fl_is_slice(int mode) { return mode == FSM_SLICE8 || mode == FSM_SLICE16 || mode == FSM_SLICEC; }
static inline int fl_slice_count(int mode) { return mode == FSM_SLICE16 ? 16 : 8; }
/* custom slices: the sample cut at its own points (TP_E4 == FSM_SLICEC; none: SL_NONE even slices). Only the knob or a
 * step's own lock selects it (tp_auto_hi) */
#define SL_CUSTOM FSM_SLICEC
#define SL_NONE 8
static inline int sl_slices(smp_pts_t pt, int mode)   /* how many slices at this sample mode, pt its points at custom */
{
    return mode != SL_CUSTOM ? fl_slice_count(mode) : pt.n ? (int)pt.n : SL_NONE;
}

extern const char *const EG_NAME[NENGINE];         /* "flora", "kit", "midi" */
extern const char *const EG_KNOB[NENGINE][4];      /* each engine's default four knob names */
extern const char *const FL_SRC_N[NFL_SRC];        /* "analog", "wavetable", "fm", "chord", "modal", "sample" */
extern const char *const FG2_N[NFG2];              /* "off", "analog", "sub", "noise", "x-mod", "chip" */

/* a drumline key's parameters */
enum { DP_MODEL, DP_K1, DP_K2, DP_K3, DP_K4, DP_RANDOM, DP_PAN, DP_VOLUME, DP_MODE,
       DP_ATTACK, DP_HOLD, DP_DECAY, DP_LAG, DP_CUT, DP_RES, DP_FENV, DP_DRIVE, DP_FTYPE,
       DP_SEND1, DP_SEND2, DP_N };
enum { DF_OFF, DF_LP, DF_HP, DF_BP, NDF };

enum {
    TP_ENGINE, TP_E1, TP_E2, TP_E3, TP_E4,         /* Engine 1: engine + source / morph / timbre / shape */
    TP_VMODE, TP_PORTA, TP_BEND, TP_VOLUME,        /* Play: poly / mono / legato / retrig, glide, bend, volume */
    TP_A, TP_D, TP_S, TP_R,                         /* amp ADSR */
    TP_FA, TP_FD, TP_FS, TP_FR,                     /* filter / mod ADSR */
    TP_CUT, TP_RES, TP_FENV, TP_KTRK, TP_FTYPE,     /* Filter: cutoff, reso, env, keytrack, type (FT_*) */
    TP_SEND1, TP_SEND2,                             /* sends: fx I, fx II */
    TP_LTYPE, TP_LSPEED, TP_LAMT, TP_LDEST, TP_LX,  /* LFO */
    TP_LX2,                                         /* LFO shape / envelope */
    TP_CTYPE, TP_CAMT, TP_CTONE, TP_CMIX,           /* Insert slot 1 */
    TP_X1, TP_X2, TP_X3, TP_X4,                     /* Engine 2 / Mix: tune, gen2 level, sub level, stereo width */
    TP_OCT,                                         /* Octave (-2..+2, 2 = 0) */
    TP_PLAYER, TP_P1, TP_P2, TP_P3, TP_P4,          /* Players */
    TP_AP1, TP_AP2, TP_AP3, TP_AP4,                 /* Player page 2 */
    TP_LEVEL, TP_PAN,                               /* Mix */
    TP_BRAIN,                                       /* Conductor follow mode (BM_*) */
    TP_CHAN,                                        /* MIDI: bit 0 MIDI OUT on; bits 1..5 the channel + 1, 0 the
                                                     * track's own (T1 on 1 ... T8 on 8): tp_midi_ch */
    TP_DRUM0,                                       /* Drum kit: 11 keys * DP_N */
    TP_DRUMX0 = TP_DRUM0 + 11 * DP_N,               /* Drum keys knobs 5..8 */
    TP_O2FINE = TP_DRUMX0 + 11 * 4,                 /* Gen 2 fine tune (-50..+50 ct, 14..114) */
    TP_RUP,                                         /* Random player octaves up (0..3) */
    TP_O2WAVE,                                      /* Gen 2 mode (FG2_*) */
    TP_O2SHAPE,                                     /* Gen 2 shape / character */
    TP_KSYNC, TP_KSWEEP, TP_KCROSS, TP_KSUB,        /* Mod & Shape: shaper (0..127), env>mod (0..127 bip),
                                                     * env dest (FMD_*), dedicated sub wave (KS_*) */
    TP_ROPS, TP_RRATIO, TP_RDEPTH, TP_RFB,          /* Reserved / future synth extensions */
    TP_KANALOG,                                     /* Organic analog drift & warmth (0..127) */
    TP_ITYPE, TP_I1, TP_I2, TP_I3,                  /* Insert slot 2 */
    TP_HPF,                                         /* Pre-filter low cut (0 off, 1..127 = 20 Hz..2 kHz) */
    TP_S1K3, TP_S1X1, TP_S1X2, TP_S1X3, TP_S1X4,    /* Slot 1 knob 3 & extras */
    TP_S2MIX, TP_S2X1, TP_S2X2, TP_S2X3, TP_S2X4,   /* Slot 2 mix & extras */
    TP_ME0,                                         /* the two mod envelopes: TP_ME(e, ME_*), below */
    NTP = TP_ME0 + 14
};

/* Semantic aliases for EG_FLORA's unified parameter slots */
enum {
    TP_FL_SRC = TP_E1,
    TP_FL_G2MODE = TP_O2WAVE,
    TP_FL_G2TUNE = TP_X1,
    TP_FL_G2SHAPE = TP_O2SHAPE,
    TP_FL_G2LVL = TP_X2,
    TP_FL_SHAPER = TP_KSYNC,
    TP_FL_ENVMOD = TP_KSWEEP,
    TP_FL_ENVDST = TP_KCROSS,
    TP_FL_SUBWAVE = TP_KSUB,
    TP_FL_SUBLVL = TP_X3,
    TP_FL_WIDTH = TP_X4,
    TP_FL_DRIFT = TP_KANALOG,
    TP_FL_PENV = TP_ROPS,             /* Transient attack pitch envelope (0..127 -> 0..+36 st) */
    TP_FL_VEL = TP_RRATIO,            /* Velocity -> filter cutoff + timbre/FM sensitivity (0..127) */
    TP_DUCK = TP_RDEPTH,              /* Per-track kick sidechain duck depth (0..127) */
    TP_TILT = TP_RFB                  /* Per-track Baxandall tilt EQ (0/64 flat, 1..63 warm, 65..127 bright) */
};
/* the mod envelopes (ENV's Mod env 1 and 2): on each voice from its note, each moving one target (ME_TGT: 0 off, else
 * 1 + an index of ME_TARGET[], synth.c) by AMOUNT (64 = 0, +-100 % of its range; pitch +-12 semitones); LOOP: attack and
 * decay again while the key is held */
enum { ME_TGT, ME_A, ME_D, ME_S, ME_R, ME_AMT, ME_LOOP, ME_N };
#define TP_ME(e, f) (TP_ME0 + (e) * ME_N + (f))
_Static_assert(TP_ME(1, ME_N) == NTP, "two mod envelopes of ME_N");
int menv_targets(void);                          /* ME_TARGET[]'s length (TGT's values 1..this) */
int menv_target_ok(int engine, int i);           /* the engine has target i (0-based), a continuous one */
int menv_target_par(int i);                      /* its TP_* (-2: pitch) */
void menv_defaults(uint8_t *par);                /* par's mod envelopes off, at their defaults */
int menv_def(int f);                             /* the default of a mod envelope's value f (0..13) */

enum { TP_S1TYPE = TP_CTYPE, TP_S1K1 = TP_CAMT, TP_S1K2 = TP_CTONE, TP_S1MIX = TP_CMIX,
       TP_S2TYPE = TP_ITYPE, TP_S2K1 = TP_I1, TP_S2K2 = TP_I2, TP_S2K3 = TP_I3 };

enum { SL_EF, SL_K1, SL_K2, SL_K3, SL_MIX, SL_X1, SL_X2, SL_X3, SL_X4, SL_N };
extern const uint16_t TP_SLOT[2][SL_N];
int tp_slot_of(int p, int *j);
_Static_assert(NTP <= 511, "a parameter's index: nine bits in the engine's queue (engine.c cq_put)");

static inline int eg_is_slice(const uint8_t *par)
{
    return par[TP_ENGINE] == EG_FLORA && par[TP_E1] == FL_SAMPLE && fl_is_slice(par[TP_E4]);
}

/* Dedicated sub waveform (TP_KSUB) */
enum { KS_SINE, KS_SQUARE, KS_LOW_SQUARE, KS_LOW_PULSE, NKS };
/* FM ratios (RO_RATIO, shared with FL_FM) */
#define RO_NRATIO 24
extern const float RO_RATIO[RO_NRATIO];

static inline int rand_oct_lo(int v) { return v < 0 ? 0 : v > 3 ? 3 : v; }
static inline int rand_oct_hi(int v) { return v < 0 ? 0 : v > 3 ? 3 : v; }

enum { BM_NO, BM_DIATONIC, BM_TRANSPOSE, BM_HARMONY, BM_DEGREE, NBM };
#define TP_DRUM(s, k) (TP_DRUM0 + (s) * DP_N + (k))
#define DPX_N 4
#define TP_DRUMX(s, j) (TP_DRUMX0 + (s) * DPX_N + (j))
static inline int tp_is_dkey(int p) { return p >= TP_DRUM0 && p < TP_DRUMX0; }
static inline int tp_is_dknob2(int p) { return p >= TP_DRUMX0 && p < TP_O2FINE; }

static inline int midi_knob(int p)
{
    return p >= TP_E1 && p <= TP_E4 ? p - TP_E1 : p >= TP_X1 && p <= TP_X4 ? 4 + p - TP_X1 : -1;
}
static inline int midi_cc_par(int k) { return k < 4 ? TP_A + k : TP_FA + k - 4; }
static inline int midi_cc_of(int p) { return p >= TP_A && p <= TP_R ? p - TP_A : p >= TP_FA && p <= TP_FR ? 4 + p - TP_FA : -1; }
#define NMIDI_CC 120
#define NTP_SOUND TP_PLAYER

enum { VM_POLY, VM_MONO, VM_LEGATO, VM_RETRIG };
/* filter types: lp24, ladder, lp12, hp12, bp12, off (FT_DYNAMIC on kit), acid (18 dB diode ladder), formant (A-E-I-O-U) */
enum { FT_LP24, FT_LADDER, FT_LP12, FT_HP12, FT_BP12, FT_DYNAMIC, FT_ACID, FT_FORMANT, NFT };

enum { LT_OFF, LT_WAVE, LT_WOBBLE, LT_DRIFT, LT_PUMP, NLT };
enum { GS_SINE, GS_TRI, GS_UP, GS_DOWN, GS_SQUARE, GS_RANDOM, NGS };
enum { GD_CUT, GD_RES, GD_PITCH, GD_PAN, GD_VOL, GD_SEND1, GD_SEND2, GD_CHAR, NGD };
#define GL_SYNC_N 9
#define TP_BSNAP TP_X1                           /* the conductor's SNAP (Engine's knob 4): 1 = a diatonic
                                                  * follower's notes go into the scale at degree 0 too; 0 (the
                                                  * default) they play as written until the degree moves */
#define SY_GLFO_TRK NTRK
enum { LD_SYNTH, LD_ENV, LD_FILTER, LD_AMP, LD_FREE = 4, NLD = 8 };
#define LS_SYNC_N 8
enum { PL_OFF, PL_ARP, PL_STRUM, PL_HOLD, PL_RAND, NPL };
#define NARPSPD 12
#define ARP_1_16 7
#define ARP_GATE_LO 1                              /* the arp's shortest gate: 1/127 of its period, ~1 % (TP_AP1 / 127) */

enum { PK_NUM, PK_PCT, PK_BIP, PK_NAMES, PK_SEMI, PK_SWITCH, PK_MS, PK_HZ_SYNC, PK_NN, PK_HZ, PK_FADE, PK_DB,
       PK_SAMPLE, PK_BIPST, PK_DMS, PK_DECAY, PK_LAGMS, PK_FADER, PK_CENT, PK_LOWCUT };
typedef struct {
    const char *name;
    uint8_t lo, hi, def;
    uint8_t kind;
    const char *const *names;
} tp_info_t;

const tp_info_t *tp_info(int p, int engine);
int tp_auto_hi(int p, const uint8_t *par);          /* the top an LFO's range, a MOD lane's and a leftover lock's value
                                                     * keep: the parameter's hi, but a sample's mode never reaches custom */
void tp_text(int p, int v, int engine, char *num, char *unit);
const tp_info_t *tp_info_par(int p, const uint8_t *par);
void tp_text_par(int p, int v, const uint8_t *par, char *num, char *unit);
void sound_default(uint8_t *par, int engine);
float slot_picture(const uint8_t *par, int q, int mix, float u);
float wt_value(int t, float scan, float ph);
#define WT_FRAMES 8
int wt_missing(int t);                            /* table t is one of the nine, and the resource region lacks them */

static inline float tp_level_gain(int v)
{
    float x = (float)v * 0.01f;
    return x * x * x;
}
static inline int tp_bend_semi(int v) { return v >= 8 ? 12 : v; }

enum { RL_BASS, RL_LEAD, RL_PAD, RL_KEYS, RL_PLUCK, RL_BELL, RL_STAB, RL_STRINGS, RL_BRASS, RL_VOICE, RL_CHORD, RL_FX,
       RL_DRUM, RL_LOOP, NRL };
extern const char *const RL_NAME[NRL];

#define PS_N (NTP_SOUND + 41)
#define PS_MASK ((PS_N + 7) / 8)
_Static_assert(PS_MASK >= 3 && PS_MASK <= 11, "the presets' packed mask (synth.c preset_sound): 3 bytes, then a head of 8 bits");
typedef struct {
    const char *name;
    uint8_t engine;
    uint8_t role;
    uint16_t at;
} preset_t;
#ifdef PLAT_HOST
extern const preset_t PRESETS[];
extern const int NPRESETS;
void preset_sound(uint8_t *par, const preset_t *pr);
#endif
extern const uint8_t *(*presets_res_get)(uint32_t *len);
int preset_count(void);
const char *preset_name_of(int k);
int preset_engine_of(int k);
int preset_role_of(int k);
void preset_sound_at(uint8_t *par, int k);
int preset_first(int engine);
extern const uint16_t PS_X[PS_N - NTP_SOUND];

/* --------------------------------------------------------------- voices --- */
typedef struct {
    int16_t pitch_c;
    int16_t cut;
    int8_t pan;
    uint8_t mute;
    uint8_t send1, send2;
    uint8_t long_tail;
    uint8_t hp;
} perf_t;

typedef struct synth synth_t;
void synth_glfo_restart(synth_t *s);
float synth_glfo_now(const synth_t *s);
#ifdef PLAT_HOST
#define SYNTH_BYTES 16256
#else
#define SYNTH_BYTES 16224
#endif

extern const uint8_t (*synth_kpar)[NTP];         /* the kits' values as the engine plays them, its locks, MOD lanes and
                                                  * LFOs in (engine.c epar): a kit's slots read them (0: par) */
void synth_init(synth_t *s, uint8_t (*par)[NTP]);
void synth_tempo(synth_t *s, float bpm);
void synth_note_on(synth_t *s, int trk, int note, int vel, int glide_ms, uint32_t tag);
void synth_note_off(synth_t *s, int trk, uint32_t tag);
#ifdef PLAT_HOST
int synth_held_trk(const synth_t *s, int trk);
#endif
void synth_all_off(synth_t *s, int trk);
void synth_choke_all(synth_t *s);                   /* every voice let go and gone in ~8 ms (SEL + PLAY, ALL NOTES OFF) */
void synth_cut(synth_t *s);
void synth_bend(synth_t *s, int trk, int cents);
perf_t *synth_perf(synth_t *s, int trk);
#ifndef LOCK_NONE
#define LOCK_NONE 0xFFu
#define ENV_HI 146
#endif
void synth_lock(synth_t *s, int trk, int param, int val);
#define DUCK_METRO 10
#define DUCK_KICK 11                  /* the pump's source 11: any kit's kick (its first key, or a key on the kick model) */
void synth_duck_trigger(synth_t *s, int src);
void synth_duck_kick(synth_t *s, int vel);
void synth_prepare(synth_t *s, uint32_t n);
void synth_render(synth_t *s, int v0, int v1, float *l, float *r, float *s1, float *s2, uint32_t n);
void synth_split(synth_t *s, int on);
/* the synth tracks in the drums group (bit t; the engine's, each block before synth_prepare): never split across the
 * cores, the engine renders their voices into the drums' sum (synth_voice_trk: a voice's track) */
void synth_drum_tracks(synth_t *s, uint32_t mask);
int synth_voice_trk(const synth_t *s, int vi);
void synth_sound_new(int trk);
void synth_split_ready(synth_t *s, uint32_t n);
float *synth_kit_scratch(int k);
void synth_kit_slots(synth_t *s, int trk, float *l, float *r, const float *kick, uint32_t n);
int synth_slots_ring(synth_t *s, int trk, int sounding, uint32_t n);
int synth_slot_nb(const synth_t *s, int trk, int q);
int synth_slot_wait(const synth_t *s, int i);
void synth_slots_mark(const synth_t *s, efx_mask_t *m, int skip);
void synth_bus_join(synth_t *s, float *l, float *r, float *s1, float *s2, uint32_t n);
void synth_bus_reset(synth_t *s, int core);
void synth_render_on(synth_t *s, int core, int v0, int v1, float *l, float *r, float *s1, float *s2, uint32_t n);

typedef struct { int16_t *p, *p2; uint32_t run, stride; float k; } synth_tap_t;
extern synth_tap_t synth_tap[2];
int synth_order(const synth_t *s, int8_t *ord);
void synth_idle(synth_t *s, const int8_t *ord, int nord, uint32_t n);
int synth_sounding(const synth_t *s, int v0, int v1);
int synth_voices_used(const synth_t *s);
int synth_slice_now(const synth_t *s, int trk, int *slice, int32_t *pos);
/* the same, with its sample and where what it plays starts and ends (a, b): an edit since may have given the slice
 * another number, or cut it elsewhere */
typedef struct { int smp; int32_t pos, a, b; } synth_slice_t;
#ifdef PLAT_HOST
int synth_held(const synth_t *s);                 /* the voices whose key is down (the simulator's) */
#endif
int synth_slice_at(const synth_t *s, int trk, synth_slice_t *q);
extern const uint8_t *synth_cuts[NTRK + 1];           /* each track's own slice points (sample.h cuts_t: a lane's values), 0
                                                    * none (the last always: no track's). Changed, and what they point at, only
                                                    * while no render runs on either core (cuts.c); a voice reads them as it
                                                    * starts a slice */
void synth_limit(synth_t *s, int units);              /* new notes keep the sounding voices' cost (synth_voice_cost) within units
                                                    * (SY_NO_LIMIT: none; a lone voice always plays); held notes that no longer
                                                    * fit (the budget came down) are released at once, the newest first */
int synth_lock_value(const synth_t *s, int trk, int param);

typedef struct {
    float cut, loff, goff, alv, flv, moff[2], mlv[2];
    int16_t lp, gp, mp[2];
    uint8_t trk, of, ast, fst, mst[2];
} synth_mod_t;
extern volatile synth_mod_t synth_mod;
void synth_load_hint(synth_t *s, uint32_t pct);
extern uint32_t synth_load_steals;

#define WT_NTABLE 9
#define WT_NFRAME 8
#define WT_N 128
extern const uint8_t *(*wt_res_get)(uint32_t *len);
int wt_res_ok(void);

int synth_voice_cost(const synth_t *s, int vi);
extern volatile uint16_t synth_peak[NTRK];
extern uint32_t (*synth_clock)(void);
extern volatile uint32_t synth_prof[2][NENGINE + 1];
extern volatile uint32_t synth_vworst[3];
extern volatile uint32_t synth_vblk[NVOICE];
extern volatile uint8_t synth_vinfo[NVOICE];
/* a track's MIDI channel (0..15) from its TP_CHAN: notes and CCs go out on it, and come in on it */
#define TP_CHAN_MAX 33                                   /* (channel 16, on) */
static inline int tp_midi_ch(const uint8_t *par, int t)
{
    int c = par[TP_CHAN] >> 1;
    return (c ? c - 1 : t) & 15;
}

#ifdef PLAT_HOST
extern uint16_t synth_host_solo;
#endif
