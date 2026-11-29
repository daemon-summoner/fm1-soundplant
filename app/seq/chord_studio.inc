/* SPDX-License-Identifier: MPL-2.0 */
/* SoundPlant Chord Studio, Split Keyboard & Hold-to-Embellish Engine (included by seq.c).
 *
 * Distills Scaler 2 (voice-leading lock, live Perform articulations, modal interchange),
 * Captain Chords (voicing complexity triad..drop-2, live Conductor lock), and Orb Producer
 * (right-hand chord-tone gravity) onto the FM-1's 27-key layout (F3..G5):
 *   - Left half (keys 0..11): 7 white keys = I..VII chord degrees; 5 black keys while holding
 *     = live modifiers (+Color, Sus, Invert, Borrow/Spice, Re-Strum); neighbor white keys while
 *     holding = Slash Bass Walk OR Rhythmic Chord Chop.
 *   - Right half (keys 12..26): 9 white keys = chord-tone-gravity melody/arp degrees; 6 black
 *     keys while holding = live embellishers (Trill, Harmony 3rd/5th, +Oct, 2x/Trip Surge,
 *     Pattern Flip, Pitch Scoop).
 * Every generated chord, slash bass, articulation hit, melody note, and arp note fires through
 * player_note_on/off (full USB/BLE MIDI out) and records to ch_trk/mel_trk when REC is armed. */

#define TAG_CHORD 0x500u              /* left-hand Chord Studio voices: TAG_CHORD | note */
#define TAG_CHMEL 0x600u              /* right-hand Split Melody/Arp voices: TAG_CHMEL | note */

enum {
    CQ_MAJ, CQ_MIN, CQ_DOM7, CQ_MAJ7, CQ_MIN7, CQ_DIM7, CQ_HDIM, CQ_SUS2,
    CQ_SUS4, CQ_PWR5, CQ_ADD9, CQ_MIN9, CQ_MAJ9, CQ_DOM9, CQ_MIN11, CQ_DOM7ALT
};

typedef struct {
    int8_t root;                      /* semitones from project tonic 0..11 */
    uint8_t qual;                     /* CQ_* base chord quality */
} cslot_t;

/* 16 curated mood & genre chord packs (7 degrees each, mapped to left white keys F3..E4) */
static const cslot_t CBANK_DEF[NCBANK][7] = {
    /* 0: dark trap */     {{0, CQ_MIN}, {8, CQ_MAJ7}, {10, CQ_MAJ}, {5, CQ_MIN7}, {7, CQ_DOM7}, {3, CQ_MAJ7}, {0, CQ_MIN9}},
    /* 1: midwest emo */   {{0, CQ_ADD9}, {7, CQ_ADD9}, {9, CQ_MIN7}, {5, CQ_MAJ9}, {4, CQ_MIN7}, {2, CQ_MIN9}, {7, CQ_SUS4}},
    /* 2: neo-soul */      {{0, CQ_MIN9}, {5, CQ_MIN9}, {10, CQ_DOM9}, {3, CQ_MAJ9}, {8, CQ_MAJ9}, {2, CQ_HDIM}, {7, CQ_DOM7ALT}},
    /* 3: liquid dnb */    {{9, CQ_MIN9}, {5, CQ_MAJ9}, {0, CQ_MAJ9}, {7, CQ_ADD9}, {2, CQ_MIN9}, {7, CQ_DOM9}, {4, CQ_MIN7}},
    /* 4: hyperpop */      {{0, CQ_MIN7}, {8, CQ_MAJ9}, {3, CQ_MAJ7}, {10, CQ_ADD9}, {5, CQ_MIN9}, {1, CQ_MAJ7}, {7, CQ_SUS4}},
    /* 5: metal phryg */   {{0, CQ_PWR5}, {1, CQ_PWR5}, {10, CQ_PWR5}, {5, CQ_PWR5}, {8, CQ_PWR5}, {3, CQ_PWR5}, {6, CQ_PWR5}},
    /* 6: gospel lift */   {{0, CQ_MAJ9}, {0, CQ_DOM9}, {5, CQ_MAJ9}, {6, CQ_DIM7}, {7, CQ_SUS4}, {9, CQ_MIN9}, {7, CQ_DOM9}},
    /* 7: anime jpop */    {{5, CQ_MAJ7}, {7, CQ_DOM7}, {4, CQ_MIN7}, {9, CQ_MIN7}, {2, CQ_MIN9}, {4, CQ_DOM7}, {0, CQ_MAJ9}},
    /* 8: lofi jazz */     {{2, CQ_MIN9}, {7, CQ_DOM9}, {0, CQ_MAJ9}, {9, CQ_DOM7ALT}, {4, CQ_MIN9}, {3, CQ_DOM9}, {2, CQ_MIN7}},
    /* 9: synthwave */     {{0, CQ_MIN}, {8, CQ_MAJ}, {3, CQ_MAJ}, {10, CQ_MAJ}, {5, CQ_MIN}, {8, CQ_MAJ7}, {7, CQ_MAJ}},
    /* 10: deep house */   {{0, CQ_MIN9}, {8, CQ_MAJ7}, {5, CQ_MIN9}, {7, CQ_MIN7}, {3, CQ_MAJ7}, {2, CQ_MIN9}, {10, CQ_DOM9}},
    /* 11: cinematic */    {{0, CQ_MIN}, {8, CQ_MAJ}, {3, CQ_MAJ}, {10, CQ_SUS2}, {1, CQ_MAJ7}, {5, CQ_MIN}, {7, CQ_SUS4}},
    /* 12: dream pop */    {{0, CQ_MAJ9}, {2, CQ_MIN9}, {5, CQ_MAJ7}, {7, CQ_ADD9}, {9, CQ_MIN11}, {4, CQ_MIN7}, {10, CQ_MAJ7}},
    /* 13: rnb velvet */   {{5, CQ_MIN9}, {10, CQ_DOM9}, {3, CQ_MAJ9}, {8, CQ_MAJ7}, {2, CQ_HDIM}, {7, CQ_DOM7ALT}, {0, CQ_MIN11}},
    /* 14: acid modal */   {{0, CQ_MIN}, {1, CQ_MAJ}, {10, CQ_MAJ}, {5, CQ_MIN}, {3, CQ_MAJ}, {7, CQ_MIN}, {8, CQ_MAJ}},
    /* 15: pop punk */     {{0, CQ_PWR5}, {7, CQ_PWR5}, {9, CQ_PWR5}, {5, CQ_PWR5}, {2, CQ_PWR5}, {4, CQ_PWR5}, {10, CQ_PWR5}},
};

/* FM-1 27-key layout (F3 = key 0 .. G5 = key 26): white-key index (0..15) or -1, black-key index (0..10) or -1 */
static const int8_t CS_WHITE_OF[27] = {
    0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6,
    7, -1, 8, -1, 9, 10, -1, 11, -1, 12, -1, 13,
    14, -1, 15
};
static const int8_t CS_BLACK_OF[27] = {
    -1, 0, -1, 1, -1, -1, 2, -1, 3, -1, 4, -1,
    -1, 5, -1, 6, -1, -1, 7, -1, 8, -1, 9, -1,
    -1, 10, -1
};

static void cs_sort_u8(uint8_t *a, int n)
{
    for (int i = 1; i < n; i++) {
        uint8_t v = a[i];
        int j = i - 1;
        while (j >= 0 && a[j] > v) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = v;
    }
}

static void cs_fmt_name(int root_pc, int qual, uint8_t mods, int slash_pc, char out[16])
{
    static const char *const NN[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    static const char *const QN[16] = {
        "", "m", "7", "maj7", "m7", "dim7", "m7b5", "sus2",
        "sus4", "5", "add9", "m9", "maj9", "9", "m11", "7#9"
    };
    const char *p = NN[(root_pc % 12 + 12) % 12];
    char *q = out, *end = out + 15;
    while (*p && q < end)
        *q++ = *p++;
    if (mods & CM_SUS)
        p = (qual == CQ_SUS4) ? "sus2" : "sus4";
    else
        p = QN[qual & 15];
    while (*p && q < end)
        *q++ = *p++;
    if ((mods & CM_COLOR) && qual != CQ_MIN9 && qual != CQ_MAJ9 && qual != CQ_DOM9 && qual != CQ_MIN11 && qual != CQ_ADD9) {
        const char *ext = (mods & CM_SUS) ? "9" : "+9";
        while (*ext && q < end)
            *q++ = *ext++;
    }
    if (slash_pc >= 0 && q + 2 < end) {
        *q++ = '/';
        p = NN[(slash_pc % 12 + 12) % 12];
        while (*p && q < end)
            *q++ = *p++;
    }
    *q = 0;
}

/* Pure voicing builder: takes bank, degree 0..6, modifiers, slash degree, complexity, voice-leading,
 * and outputs 2..6 sorted MIDI notes + human-readable chord name. */
static void cs_build_voicing(const seq_t *s, int deg, uint8_t mods, int slash_deg,
                             const uint8_t *prev, int nprev, uint8_t out[6], int *nout, char name[16])
{
    const chord_cfg_t *cfg = &s->P->chord;
    int bank = cfg->bank < NCBANK ? cfg->bank : 0;
    int d7 = deg % 7;
    int oct_bump = deg >= 7 ? 12 : 0;
    cslot_t sl = CBANK_DEF[bank][d7];
    int key = s->brain_key % 12;
    int base_oct = 36 + (cfg->oct <= 4 ? cfg->oct : 2) * 12 + oct_bump; /* default oct=2 -> 60 (C4), drop down 12 below */
    int root = base_oct - 12 + ((key + sl.root + 12) % 12);             /* default C3..B3 (48..59) */
    int qual = sl.qual;
    int iv[6], n = 0;

    /* Modal Interchange / Borrowed Chord (Scaler 2 Spice!) */
    if (mods & CM_BORROW) {
        if (qual == CQ_MAJ || qual == CQ_MAJ7 || qual == CQ_MAJ9 || qual == CQ_ADD9)
            qual = CQ_MIN7;           /* parallel minor borrow (IV -> iv7, I -> i7) */
        else if (qual == CQ_MIN || qual == CQ_MIN7 || qual == CQ_MIN9 || qual == CQ_MIN11)
            qual = CQ_DOM7;           /* secondary dominant lift (ii -> V7/V, vi -> V7/ii) */
        else if (qual == CQ_PWR5) {
            root += 1;                /* Phrygian b2 crunch */
            qual = CQ_PWR5;
        } else
            qual = CQ_DIM7;           /* passing diminished 7th */
    }

    /* Base intervals for quality */
    iv[n++] = 0;
    switch (qual) {
    case CQ_MAJ:     iv[n++] = 4; iv[n++] = 7; break;
    case CQ_MIN:     iv[n++] = 3; iv[n++] = 7; break;
    case CQ_DOM7:    iv[n++] = 4; iv[n++] = 7; iv[n++] = 10; break;
    case CQ_MAJ7:    iv[n++] = 4; iv[n++] = 7; iv[n++] = 11; break;
    case CQ_MIN7:    iv[n++] = 3; iv[n++] = 7; iv[n++] = 10; break;
    case CQ_DIM7:    iv[n++] = 3; iv[n++] = 6; iv[n++] = 9; break;
    case CQ_HDIM:    iv[n++] = 3; iv[n++] = 6; iv[n++] = 10; break;
    case CQ_SUS2:    iv[n++] = 2; iv[n++] = 7; break;
    case CQ_SUS4:    iv[n++] = 5; iv[n++] = 7; break;
    case CQ_PWR5:    iv[n++] = 7; iv[n++] = 12; break;
    case CQ_ADD9:    iv[n++] = 4; iv[n++] = 7; iv[n++] = 14; break;
    case CQ_MIN9:    iv[n++] = 3; iv[n++] = 7; iv[n++] = 10; iv[n++] = 14; break;
    case CQ_MAJ9:    iv[n++] = 4; iv[n++] = 7; iv[n++] = 11; iv[n++] = 14; break;
    case CQ_DOM9:    iv[n++] = 4; iv[n++] = 7; iv[n++] = 10; iv[n++] = 14; break;
    case CQ_MIN11:   iv[n++] = 3; iv[n++] = 7; iv[n++] = 10; iv[n++] = 14; iv[n++] = 17; break;
    case CQ_DOM7ALT: iv[n++] = 4; iv[n++] = 7; iv[n++] = 10; iv[n++] = 15; break;
    default:         iv[n++] = 4; iv[n++] = 7; break;
    }

    /* Captain Chords Complexity knob (Triad / 7th / 9th / Open / Drop-2) */
    if (cfg->complex == CC_TRIAD && n > 3)
        n = 3;
    else if (cfg->complex == CC_7TH && qual != CQ_PWR5) {
        if (n == 3) {
            int is_min = (iv[1] == 3);
            iv[n++] = is_min ? 10 : (d7 == 4 ? 10 : 11);
        } else if (n > 4)
            n = 4;
    } else if ((cfg->complex == CC_9TH || cfg->complex == CC_OPEN || cfg->complex == CC_DROP2) && qual != CQ_PWR5) {
        if (n == 3) {
            int is_min = (iv[1] == 3);
            iv[n++] = is_min ? 10 : (d7 == 4 ? 10 : 11);
        }
        if (n == 4)
            iv[n++] = 14;
    }

    /* Live Hold-to-Embellish: Sus2/Sus4 & Color (+9/+11) */
    if (mods & CM_SUS) {
        int tgt = (qual == CQ_SUS4) ? 2 : 5;
        if (n >= 2)
            iv[1] = tgt;
    }
    if (mods & CM_COLOR) {
        if (n == 3)
            iv[n++] = (iv[1] == 3) ? 10 : 11;
        if (n == 4)
            iv[n++] = 14;
        else if (n == 5 && iv[4] != 17)
            iv[n++] = 17;
    }

    /* Assemble raw MIDI notes */
    uint8_t tmp[6];
    int cnt = n > 6 ? 6 : n;
    for (int i = 0; i < cnt; i++)
        tmp[i] = (uint8_t)clamp_note(root + iv[i]);

    /* Voicing spread: Open (lift 2nd voice +12) or Drop-2 (drop 2nd-highest -12) */
    if (cfg->complex == CC_OPEN && cnt >= 3)
        tmp[1] = (uint8_t)clamp_note(tmp[1] + 12);
    else if (cfg->complex == CC_DROP2 && cnt >= 4)
        tmp[cnt - 2] = (uint8_t)clamp_note(tmp[cnt - 2] - 12);
    cs_sort_u8(tmp, cnt);
    /* Remove any duplicate MIDI notes created by open/drop-2/sus spreads */
    {
        int u = 0;
        for (int i = 0; i < cnt; i++)
            if (u == 0 || tmp[i] != tmp[u - 1])
                tmp[u++] = tmp[i];
        cnt = u;
    }

    /* Explicit Invert Up modifier */
    if ((mods & CM_INVERT) && cnt >= 2) {
        tmp[0] = (uint8_t)clamp_note(tmp[0] + 12);
        cs_sort_u8(tmp, cnt);
    }

    /* Scaler 2 Smart Voice-Leading Lock: find inversion with minimum semitone distance to prev[] */
    if (cfg->vlead && nprev >= 2 && cnt >= 3 && !(mods & CM_INVERT)) {
        int prev_sum = 0;
        for (int i = 0; i < nprev; i++)
            prev_sum += prev[i];
        int prev_mean = prev_sum / nprev;
        uint8_t best[6];
        int best_cost = 0x7FFFFFFF;
        for (int inv = -1; inv <= 2; inv++) {
            uint8_t cand[6];
            for (int i = 0; i < cnt; i++)
                cand[i] = tmp[i];
            if (inv < 0) {
                cand[cnt - 1] = (uint8_t)clamp_note(cand[cnt - 1] - 12);
            } else {
                for (int r = 0; r < inv; r++) {
                    cs_sort_u8(cand, cnt);
                    cand[0] = (uint8_t)clamp_note(cand[0] + 12);
                }
            }
            cs_sort_u8(cand, cnt);
            int csum = 0;
            for (int i = 0; i < cnt; i++)
                csum += cand[i];
            int cost = (csum / cnt) - prev_mean;
            if (cost < 0)
                cost = -cost;
            /* Penalize straying outside comfortable mid-register 45..76 */
            if (cand[0] < 43) cost += (43 - cand[0]) * 3;
            if (cand[cnt - 1] > 79) cost += (cand[cnt - 1] - 79) * 3;
            if (cost < best_cost) {
                best_cost = cost;
                for (int i = 0; i < cnt; i++)
                    best[i] = cand[i];
            }
        }
        for (int i = 0; i < cnt; i++)
            tmp[i] = best[i];
    }

    /* Slash Bass Walk from Left-Hand neighbor white key */
    int slash_pc = -1;
    if (slash_deg >= 0 && slash_deg < 7) {
        cslot_t s2 = CBANK_DEF[bank][slash_deg];
        slash_pc = (key + s2.root + 12) % 12;
        int bass = 36 + slash_pc;
        while (bass >= tmp[0])
            bass -= 12;
        while (bass + 12 < tmp[0] && bass < 36)
            bass += 12;
        bass = clamp_note(bass);
        if (cnt < 6) {
            for (int i = cnt; i > 0; i--)
                tmp[i] = tmp[i - 1];
            tmp[0] = (uint8_t)bass;
            cnt++;
        } else {
            tmp[0] = (uint8_t)bass;
        }
        cs_sort_u8(tmp, cnt);
    }
    /* Final deduplication pass after voice-leading & slash bass */
    {
        int u = 0;
        for (int i = 0; i < cnt; i++)
            if (u == 0 || tmp[i] != tmp[u - 1])
                tmp[u++] = tmp[i];
        cnt = u;
    }

    for (int i = 0; i < cnt; i++)
        out[i] = tmp[i];
    *nout = cnt;
    if (name)
        cs_fmt_name(root, qual, mods, slash_pc, name);
}

void seq_chord_preview(const seq_t *s, int deg, uint8_t mods, int slash_deg,
                       uint8_t out[6], int *nout, char name[16])
{
    cs_build_voicing(s, deg < 0 ? 0 : deg, mods, slash_deg, s->cs.prev_notes, s->cs.nprev, out, nout, name);
}

void seq_chord_live_name(const seq_t *s, char out[16])
{
    int i;
    for (i = 0; i < 15 && s->cs.live_name[i]; i++)
        out[i] = s->cs.live_name[i];
    out[i] = 0;
}

/* Orb Chord-Tone Gravity: map Right-hand white key index (0..8) onto active chord tones + scale tensions */
int seq_chord_rh_note(const seq_t *s, int white_idx)
{
    const chord_cfg_t *cfg = &s->P->chord;
    int key = s->brain_key % 12, sc = s->brain_scale % NBS;
    int base = 60 + ((cfg->oct <= 4 ? cfg->oct : 2) - 2) * 12; /* default C4 = 60 */
    if (white_idx < 0)
        white_idx = 0;
    if (cfg->gravity >= 50 && s->cs.nchord >= 2) {
        /* Extract unique chord pitch classes ascending from lowest chord note */
        uint8_t pcs[6];
        int np = 0;
        for (int i = 0; i < s->cs.nchord && np < 6; i++) {
            uint8_t pc = (uint8_t)(s->cs.chord_notes[i] % 12);
            int dup = 0;
            for (int j = 0; j < np; j++)
                if (pcs[j] == pc)
                    dup = 1;
            if (!dup)
                pcs[np++] = pc;
        }
        if (np >= 2) {
            /* Build ascending melody ladder: 100% chord tones if gravity >= 80, else chord tones + scale color */
            uint8_t ladder[16];
            int nl = 0;
            uint16_t cmask = 0;
            for (int i = 0; i < np; i++)
                cmask |= (uint16_t)(1u << pcs[i]);
            uint16_t smask = BRAIN_SCALE[sc];
            for (int semi = 0; semi < 30 && nl < 16; semi++) {
                int note = base + semi;
                int pc = note % 12;
                int in_ch = (cmask >> pc) & 1u;
                int in_sc = (smask >> ((pc - key + 12) % 12)) & 1u;
                if (in_ch || (cfg->gravity < 85 && in_sc && (nl & 1)))
                    ladder[nl++] = (uint8_t)clamp_note(note);
            }
            if (nl > 0)
                return ladder[white_idx < nl ? white_idx : nl - 1];
        }
    }
    return clamp_note(scale_step(base + key, key, sc, white_idx));
}

static void cs_lh_off(seq_t *s, const seq_sink_t *o)
{
    int t = s->P->chord.ch_trk % NTRK;
    for (int i = 0; i < s->cs.nsounding; i++) {
        player_note_off(s, t, s->cs.sounding[i], TAG_CHORD | (uint32_t)s->cs.sounding[i], o);
        rec_key_off(s, t, s->cs.sounding[i]);
    }
    s->cs.nsounding = 0;
    s->cs.perf_to_next = NEVER;
    s->cs.perf_to_off = NEVER;
}

static void cs_lh_note(seq_t *s, int note, int vel, const seq_sink_t *o)
{
    int t = s->P->chord.ch_trk % NTRK;
    if (is_drum(s, t))
        return;
    player_note_on(s, t, note, vel, 0, TAG_CHORD | (uint32_t)note, o);
    if (s->cs.nsounding < 8) {
        int dup = 0;
        for (int i = 0; i < s->cs.nsounding; i++)
            if (s->cs.sounding[i] == note)
                dup = 1;
        if (!dup)
            s->cs.sounding[s->cs.nsounding++] = (uint8_t)note;
    }
    if (s->rec && s->playing && !s->count_in) {
        if (s->rec_wait)
            rec_go(s, t, note, vel, o);
        else
            rec_key_on(s, t, note, vel);
    }
}

/* Trigger or refresh the currently held Left-hand chord using active Perform Articulation */
static void cs_lh_trigger(seq_t *s, int vel, int force_strum, const seq_sink_t *o)
{
    const chord_cfg_t *cfg = &s->P->chord;
    int perf = force_strum ? CP_STRUM : (cfg->perform < NCPERFORM ? cfg->perform : CP_BLOCK);
    cs_lh_off(s, o);
    if (!s->cs.nchord)
        return;
    /* Conductor lock: update AUX_BRAIN root + chord word in real time so all routed tracks follow! */
    if (cfg->brain_lock) {
        int n4 = s->cs.nchord > SN ? SN : s->cs.nchord;
        brain_set_root(s, s->cs.chord_notes[0]);
        brain_set_chord(s, s->cs.chord_notes, n4);
    }
    s->cs.perf_step = 0;
    if (perf == CP_BLOCK) {
        for (int i = 0; i < s->cs.nchord; i++)
            cs_lh_note(s, s->cs.chord_notes[i], vel, o);
        s->cs.perf_to_next = NEVER;
        s->cs.perf_to_off = NEVER;
    } else if (perf == CP_STRUM) {
        cs_lh_note(s, s->cs.chord_notes[0], vel, o);
        s->cs.perf_step = 1;
        s->cs.perf_to_next = s->cs.nchord > 1 ? live_less(s, (uint32_t)(SEQ_FS / 55u) << 8) : NEVER; /* ~18 ms strum */
        s->cs.perf_to_off = NEVER;
    } else {
        /* Clocked rhythmic Perform Articulations (Harp Up/Dn, Piano Comp, House Stab, Emo Pluck, Trap Roll) */
        s->cs.perf_to_next = 0;
        s->cs.perf_to_off = NEVER;
    }
}

static void cs_perf_fire(seq_t *s, const seq_sink_t *o)
{
    const chord_cfg_t *cfg = &s->P->chord;
    int perf = cfg->perform < NCPERFORM ? cfg->perform : CP_BLOCK;
    uint32_t six = six_q8(s);
    uint32_t carry = s->cs.perf_to_next < SEQ_DUE ? s->cs.perf_to_next : 0;
    int vel = s->cs.vel_lh ? s->cs.vel_lh : 104;
    if (!s->cs.nchord || s->cs.lh_deg == 0xFF) {
        s->cs.perf_to_next = NEVER;
        return;
    }
    if (perf == CP_STRUM || (s->cs.lh_mods & CM_STRUM)) {
        if (s->cs.perf_step < s->cs.nchord) {
            int nv = vel - (s->cs.nchord - 1 - s->cs.perf_step) * 4;
            cs_lh_note(s, s->cs.chord_notes[s->cs.perf_step], nv < 40 ? 40 : nv, o);
            s->cs.perf_step++;
            s->cs.perf_to_next = s->cs.perf_step < s->cs.nchord ? carry + ((uint32_t)(SEQ_FS / 55u) << 8) : NEVER;
        } else {
            s->cs.perf_to_next = NEVER;
        }
        return;
    }
    int st = s->cs.perf_step & 15;
    int n = s->cs.nchord;
    switch (perf) {
    case CP_HARP_UP:
    case CP_HARP_DN: {
        int span = n + 1;
        int idx = (perf == CP_HARP_UP) ? (st % span) : (span - 1 - (st % span));
        int note = idx < n ? s->cs.chord_notes[idx] : clamp_note(s->cs.chord_notes[0] + 12);
        cs_lh_off(s, o);
        cs_lh_note(s, note, (st & 3) == 0 ? vel : (vel * 4) / 5, o);
        s->cs.perf_to_off = carry + (six * 3u) / 4u;
        s->cs.perf_to_next = carry + six;
        break;
    }
    case CP_PIANO: {
        /* Neo-soul / pop comping: beat 1 full, & of 2 syncopated upper, beat 4 pickup */
        static const uint8_t P_HIT[16] = {2, 0, 0, 1, 0, 0, 2, 0, 0, 0, 1, 0, 0, 0, 1, 0};
        if (P_HIT[st]) {
            cs_lh_off(s, o);
            int i0 = P_HIT[st] == 2 ? 0 : (n > 2 ? 1 : 0);
            int v = P_HIT[st] == 2 ? vel : (vel * 4) / 5;
            for (int i = i0; i < n; i++)
                cs_lh_note(s, s->cs.chord_notes[i], v, o);
            s->cs.perf_to_off = carry + six * 2u;
        }
        s->cs.perf_to_next = carry + six;
        break;
    }
    case CP_HOUSE: {
        /* Classic syncopated 3-3-2 house chord stabs */
        static const uint8_t H_HIT[16] = {1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0};
        if (H_HIT[st]) {
            cs_lh_off(s, o);
            for (int i = 0; i < n; i++)
                cs_lh_note(s, s->cs.chord_notes[i], (st == 0 || st == 6) ? vel : (vel * 5) / 6, o);
            s->cs.perf_to_off = carry + (six * 3u) / 4u;
        }
        s->cs.perf_to_next = carry + six;
        break;
    }
    case CP_EMO: {
        /* Midwest Emo 3+3+2 twinkly tapping across open chord tones */
        static const uint8_t E_ORD[8] = {0, 2, 3, 1, 2, 3, 0, 3};
        if ((st & 1) == 0) {
            int idx = E_ORD[(st >> 1) & 7] % n;
            int note = s->cs.chord_notes[idx];
            if ((st & 6) == 4)
                note = clamp_note(note + 12);
            cs_lh_note(s, note, (st % 6 == 0) ? vel : (vel * 5) / 6, o);
            s->cs.perf_to_off = carry + six + (six >> 1);
        }
        s->cs.perf_to_next = carry + six;
        break;
    }
    case CP_TRAP: {
        /* Dark Trap pulse + bar-end 1/32 roll */
        if (st == 0 || st == 10) {
            cs_lh_off(s, o);
            for (int i = 0; i < n; i++)
                cs_lh_note(s, s->cs.chord_notes[i], vel, o);
            s->cs.perf_to_off = carry + six * 5u;
            s->cs.perf_to_next = carry + six;
        } else if (st >= 14) {
            cs_lh_off(s, o);
            cs_lh_note(s, s->cs.chord_notes[n - 1], (vel * 4) / 5, o);
            s->cs.perf_to_off = carry + (six >> 2);
            s->cs.perf_to_next = carry + (six >> 1);
        } else {
            s->cs.perf_to_next = carry + six;
        }
        break;
    }
    default:
        s->cs.perf_to_next = NEVER;
        break;
    }
    s->cs.perf_step = (uint8_t)((s->cs.perf_step + 1) & 15);
}

/* ---- Right-Hand Melody & Expressive Arp with Hold-to-Embellish ---- */
static void cs_rh_off(seq_t *s, const seq_sink_t *o)
{
    int t = s->P->chord.mel_trk % NTRK;
    for (int i = 0; i < s->cs.nrh_sounding; i++) {
        player_note_off(s, t, s->cs.rh_sounding[i], TAG_CHMEL | (uint32_t)s->cs.rh_sounding[i], o);
        rec_key_off(s, t, s->cs.rh_sounding[i]);
    }
    s->cs.nrh_sounding = 0;
    s->cs.rh_arp_note = 0;
    s->cs.rh_to_next = NEVER;
    s->cs.rh_to_off = NEVER;
    if (s->cs.rh_scoop_on && (s->cs.rh_root_key == 0xFF || !(s->cs.rh_mods & RM_SCOOP))) {
        s->cs.rh_scoop_on = 0;
        if (o->bend)
            o->bend(o->ctx, t, 0);
        midi(o, (uint8_t)(0xE0 | (t & 15)), 0, 64);
    }
}

static void cs_rh_note(seq_t *s, int note, int vel, const seq_sink_t *o)
{
    int t = s->P->chord.mel_trk % NTRK;
    if (is_drum(s, t))
        return;
    player_note_on(s, t, note, vel, 0, TAG_CHMEL | (uint32_t)note, o);
    if (s->cs.nrh_sounding < 6) {
        int dup = 0;
        for (int i = 0; i < s->cs.nrh_sounding; i++)
            if (s->cs.rh_sounding[i] == note)
                dup = 1;
        if (!dup)
            s->cs.rh_sounding[s->cs.nrh_sounding++] = (uint8_t)note;
    }
    if (s->rec && s->playing && !s->count_in) {
        if (s->rec_wait)
            rec_go(s, t, note, vel, o);
        else
            rec_key_on(s, t, note, vel);
    }
}

static uint32_t cs_rh_arp_period(const seq_t *s)
{
    uint32_t six = six_q8(s);
    int spd = s->P->chord.r_arp_spd & 3;
    uint32_t p = spd == 0 ? six * 2u : spd == 1 ? six : spd == 2 ? (six * 2u) / 3u : six / 2u;
    if (s->cs.rh_mods & RM_SURGE)
        p = p > SEQ_DUE * 2u ? p / 2u : p; /* 2x speed surge! */
    return p < SEQ_DUE ? SEQ_DUE : p;
}

static void cs_rh_emit_cluster(seq_t *s, int base_note, int vel, const seq_sink_t *o)
{
    int key = s->brain_key % 12, sc = s->brain_scale % NBS;
    int n0 = (s->cs.rh_mods & RM_OCT) ? clamp_note(base_note + 12) : base_note;
    cs_rh_note(s, n0, vel, o);
    if (s->cs.rh_mods & RM_HARM) {
        /* Chord-locked 3rd/5th harmony above */
        int h = scale_step(n0, key, sc, 2);
        if (s->cs.nchord >= 2) {
            int best = h, bd = 99;
            for (int i = 0; i < s->cs.nchord; i++) {
                int pc = s->cs.chord_notes[i] % 12;
                int cand = n0 + ((pc - (n0 % 12) + 12) % 12);
                if (cand <= n0 + 2) cand += 12;
                if (cand - n0 >= 3 && cand - n0 <= 7 && (cand - n0) < bd) {
                    bd = cand - n0;
                    best = cand;
                }
            }
            h = clamp_note(best);
        }
        cs_rh_note(s, h, (vel * 4) / 5, o);
    }
    if (s->cs.rh_mods & RM_FLIP && s->P->chord.on == CS_MEL) {
        /* Melodic counter-5th sparkle */
        cs_rh_note(s, clamp_note(scale_step(n0, key, sc, 4)), (vel * 3) / 4, o);
    }
}

static void cs_rh_fire(seq_t *s, const seq_sink_t *o)
{
    const chord_cfg_t *cfg = &s->P->chord;
    int t = cfg->mel_trk % NTRK;
    uint32_t carry = s->cs.rh_to_next < SEQ_DUE ? s->cs.rh_to_next : 0;
    uint32_t six = six_q8(s);
    int vel = s->cs.vel_rh ? s->cs.vel_rh : 104;
    int key = s->brain_key % 12, sc = s->brain_scale % NBS;
    if (s->cs.rh_root_key == 0xFF) {
        s->cs.rh_to_next = NEVER;
        return;
    }
    /* Trill embellisher (clocked 1/32 alternation with scale +1) */
    if (s->cs.rh_mods & RM_TRILL) {
        s->cs.rh_trill_hi ^= 1;
        int note = s->cs.rh_trill_hi ? clamp_note(scale_step(s->cs.rh_root_note, key, sc, 1)) : s->cs.rh_root_note;
        cs_rh_off(s, o);
        cs_rh_emit_cluster(s, note, vel, o);
        uint32_t per = (s->cs.rh_mods & RM_SURGE) ? (six / 3u) : (six / 2u);
        s->cs.rh_to_off = carry + (per * 3u) / 4u;
        s->cs.rh_to_next = carry + per;
        return;
    }
    /* Expressive Chord-Aware Arp (CS_ARP) OR Melodic Speed-Surge Burst */
    if (cfg->on == CS_ARP || (s->cs.rh_mods & RM_SURGE)) {
        uint8_t pool[8];
        int np = 0;
        pool[np++] = s->cs.rh_root_note;
        for (int i = 0; i < s->cs.nrh_extra && np < 6; i++)
            pool[np++] = s->cs.rh_extra[i];
        /* Single-finger chord-aware arp expansion: add chord tones above root automatically! */
        if (np == 1) {
            if (s->cs.nchord >= 2) {
                for (int i = 0; i < s->cs.nchord && np < 5; i++) {
                    int pc = s->cs.chord_notes[i] % 12;
                    int cand = s->cs.rh_root_note + ((pc - (s->cs.rh_root_note % 12) + 12) % 12);
                    if (cand == s->cs.rh_root_note)
                        cand += 12;
                    cand = clamp_note(cand);
                    int dup = 0;
                    for (int j = 0; j < np; j++)
                        if (pool[j] == cand) dup = 1;
                    if (!dup)
                        pool[np++] = (uint8_t)cand;
                }
            } else {
                pool[np++] = (uint8_t)clamp_note(scale_step(s->cs.rh_root_note, key, sc, 2));
                pool[np++] = (uint8_t)clamp_note(scale_step(s->cs.rh_root_note, key, sc, 4));
                pool[np++] = (uint8_t)clamp_note(s->cs.rh_root_note + 12);
            }
        }
        cs_sort_u8(pool, np);
        int pat = cfg->r_arp_pat % 6;
        if (s->cs.rh_mods & RM_FLIP)
            pat = (pat == 0) ? 1 : (pat == 1) ? 0 : (pat == 2) ? 4 : 0; /* Flip Up <-> Down / Random */
        int idx = 0;
        uint32_t i = s->cs.rh_arp_i++;
        switch (pat) {
        case 0: idx = (int)(i % (uint32_t)np); break;                             /* Up */
        case 1: idx = np - 1 - (int)(i % (uint32_t)np); break;                    /* Down */
        case 2: {                                                                 /* UpDn */
            int cyc = np > 1 ? (np * 2 - 2) : 1;
            int p = (int)(i % (uint32_t)cyc);
            idx = p < np ? p : cyc - p;
            break;
        }
        case 3: idx = (i & 1u) ? (np - 1 - (int)((i >> 1) % (uint32_t)np)) : (int)((i >> 1) % (uint32_t)np); break; /* Converge */
        case 4: idx = (int)(rng_next(&s->rng) % (uint32_t)np); break;             /* Random */
        default: {                                                                /* Syncopated 3+3+2 */
            static const uint8_t SO[8] = {0, 2, 1, 3, 2, 1, 3, 0};
            idx = SO[i & 7u] % np;
            break;
        }
        }
        uint32_t per = cs_rh_arp_period(s);
        cs_rh_off(s, o);
        cs_rh_emit_cluster(s, pool[idx], (i & 3u) == 0 ? vel : (vel * 5) / 6, o);
        s->cs.rh_arp_note = pool[idx];
        s->cs.rh_to_off = carry + (per * 3u) / 4u;
        s->cs.rh_to_next = carry + per;
        (void)t;
        return;
    }
    s->cs.rh_to_next = NEVER;
}

static void cs_rh_refresh(seq_t *s, const seq_sink_t *o)
{
    int t = s->P->chord.mel_trk % NTRK;
    if (s->cs.rh_root_key == 0xFF)
        return;
    /* Pitch Scoop / Dive modifier */
    if (s->cs.rh_mods & RM_SCOOP) {
        s->cs.rh_scoop_on = 1;
        if (o->bend)
            o->bend(o->ctx, t, -200); /* expressive blue-note scoop down 200 cents */
        midi(o, (uint8_t)(0xE0 | (t & 15)), 0, 48);
    } else if (s->cs.rh_scoop_on) {
        s->cs.rh_scoop_on = 0;
        if (o->bend)
            o->bend(o->ctx, t, 0);
        midi(o, (uint8_t)(0xE0 | (t & 15)), 0, 64);
    }
    if (s->P->chord.on == CS_ARP || (s->cs.rh_mods & (RM_TRILL | RM_SURGE))) {
        if (s->cs.rh_to_next == NEVER)
            s->cs.rh_to_next = 0;
    } else {
        cs_rh_off(s, o);
        cs_rh_emit_cluster(s, s->cs.rh_root_note, s->cs.vel_rh ? s->cs.vel_rh : 104, o);
    }
}

/* Main ISR entry for a physical key 0..26 when Chord Studio is enabled */
static void chord_key_in(seq_t *s, int key, int on, int vel, const seq_sink_t *o)
{
    const chord_cfg_t *cfg = &s->P->chord;
    if (key < 0 || key >= 27 || cfg->on == CS_OFF)
        return;
    if (on)
        s->cs.keys_down |= 1u << key;
    else
        s->cs.keys_down &= ~(1u << key);
    int w = CS_WHITE_OF[key], b = CS_BLACK_OF[key];
    int is_left = (cfg->on == CS_FULL) ? 1 : (key < 12);

    if (is_left) {
        /* ---- LEFT HALF (or FULL CHORD): 7/14 Chord Degrees + 5 Black Modifiers + Neighbor Slash/Chop ---- */
        if (b >= 0) {
            uint8_t mbit = (uint8_t)(1u << (b % 5));
            if (on)
                s->cs.lh_mods |= mbit;
            else
                s->cs.lh_mods &= (uint8_t)~mbit;
            if (s->cs.lh_deg != 0xFF) {
                int nc = 0;
                cs_build_voicing(s, s->cs.lh_deg, s->cs.lh_mods,
                                 s->cs.lh_slash_deg == 0xFF ? -1 : s->cs.lh_slash_deg,
                                 s->cs.prev_notes, s->cs.nprev,
                                 s->cs.chord_notes, &nc, s->cs.live_name);
                s->cs.nchord = (uint8_t)nc;
                if (on)
                    cs_lh_trigger(s, s->cs.vel_lh ? s->cs.vel_lh : vel, (mbit == CM_STRUM), o);
                else if (mbit != CM_STRUM)
                    cs_lh_trigger(s, s->cs.vel_lh ? s->cs.vel_lh : vel, 0, o);
            }
            return;
        }
        if (w >= 0) {
            int deg = (cfg->on == CS_FULL) ? (w % 14) : (w % 7);
            if (on) {
                /* Hold-to-Embellish: another white key tapped while anchoring a chord! */
                if (s->cs.lh_root_key != 0xFF && s->cs.lh_root_key != key && (s->cs.keys_down >> s->cs.lh_root_key & 1u)) {
                    if (cfg->l_nbr == CN_SLASH) {
                        /* Bass Walk / Slash Chord: keep upper voicing, swap bass to neighbor degree! */
                        int nc = 0;
                        s->cs.lh_slash_deg = (uint8_t)(deg % 7);
                        cs_build_voicing(s, s->cs.lh_deg, s->cs.lh_mods, s->cs.lh_slash_deg,
                                         s->cs.prev_notes, s->cs.nprev,
                                         s->cs.chord_notes, &nc, s->cs.live_name);
                        s->cs.nchord = (uint8_t)nc;
                        cs_lh_trigger(s, vel, 0, o);
                    } else {
                        /* Rhythm Chop / Re-Hit: syncopated re-trigger of currently held chord! */
                        int dist = key > s->cs.lh_root_key ? key - s->cs.lh_root_key : s->cs.lh_root_key - key;
                        int cvel = dist <= 2 ? (vel + 12 > 127 ? 127 : vel + 12) : (vel * 3) / 4;
                        cs_lh_trigger(s, cvel, 0, o);
                    }
                    return;
                }
                /* Fresh root chord press: save previous chord for voice-leading */
                if (s->cs.nchord) {
                    for (int i = 0; i < s->cs.nchord; i++)
                        s->cs.prev_notes[i] = s->cs.chord_notes[i];
                    s->cs.nprev = s->cs.nchord;
                }
                s->cs.lh_root_key = (uint8_t)key;
                s->cs.lh_deg = (uint8_t)deg;
                s->cs.lh_slash_deg = 0xFF;
                s->cs.lh_latched = cfg->latch ? 1 : 0;
                s->cs.vel_lh = (uint8_t)(vel ? vel : 104);
                {
                    int nc = 0;
                    cs_build_voicing(s, deg, s->cs.lh_mods, -1, s->cs.prev_notes, s->cs.nprev,
                                     s->cs.chord_notes, &nc, s->cs.live_name);
                    s->cs.nchord = (uint8_t)nc;
                }
                cs_lh_trigger(s, s->cs.vel_lh, 0, o);
            } else {
                /* Key release */
                if (key == s->cs.lh_root_key) {
                    if (!cfg->latch) {
                        s->cs.lh_root_key = 0xFF;
                        s->cs.lh_deg = 0xFF;
                        s->cs.lh_slash_deg = 0xFF;
                        s->cs.live_name[0] = 0;
                        cs_lh_off(s, o);
                    }
                } else if (s->cs.lh_slash_deg != 0xFF && cfg->l_nbr == CN_SLASH && s->cs.lh_deg != 0xFF) {
                    /* Neighbor slash key released while chord still held: return smoothly to root bass */
                    int nc = 0;
                    s->cs.lh_slash_deg = 0xFF;
                    cs_build_voicing(s, s->cs.lh_deg, s->cs.lh_mods, -1, s->cs.prev_notes, s->cs.nprev,
                                     s->cs.chord_notes, &nc, s->cs.live_name);
                    s->cs.nchord = (uint8_t)nc;
                    cs_lh_trigger(s, s->cs.vel_lh ? s->cs.vel_lh : 100, 0, o);
                }
            }
        }
        return;
    }

    /* ---- RIGHT HALF (keys 12..26): Chord-Gravity Melody / Expressive Arp + 6 Black Embellishers ---- */
    if (b >= 5) {
        uint8_t rbit = (uint8_t)(1u << (b - 5)); /* 0..5 -> RM_TRILL .. RM_SCOOP */
        if (on)
            s->cs.rh_mods |= rbit;
        else
            s->cs.rh_mods &= (uint8_t)~rbit;
        if (s->cs.rh_root_key != 0xFF) {
            if (rbit == RM_SCOOP) {
                /* Smooth pitch scoop without retriggering the sounding note */
                int mt = cfg->mel_trk % NTRK;
                if (on) {
                    s->cs.rh_scoop_on = 1;
                    if (o->bend) o->bend(o->ctx, mt, -200);
                    midi(o, (uint8_t)(0xE0 | (mt & 15)), 0, 48);
                } else if (s->cs.rh_scoop_on) {
                    s->cs.rh_scoop_on = 0;
                    if (o->bend) o->bend(o->ctx, mt, 0);
                    midi(o, (uint8_t)(0xE0 | (mt & 15)), 0, 64);
                }
            } else {
                cs_rh_refresh(s, o);
            }
        }
        return;
    }
    if (w >= 7) {
        int ridx = w - 7; /* 0..8 */
        int note = seq_chord_rh_note(s, ridx);
        if (on) {
            s->cs.vel_rh = (uint8_t)(vel ? vel : 104);
            if (s->cs.rh_root_key == 0xFF) {
                s->cs.rh_root_key = (uint8_t)key;
                s->cs.rh_root_note = (uint8_t)note;
                s->cs.nrh_extra = 0;
                s->cs.rh_arp_i = 0;
                s->cs.rh_trill_hi = 0;
                cs_rh_refresh(s, o);
            } else if (key != s->cs.rh_root_key) {
                /* Neighbor right white key while holding: add to arp cluster OR legato hammer-on! */
                if (cfg->on == CS_ARP) {
                    if (s->cs.nrh_extra < 4)
                        s->cs.rh_extra[s->cs.nrh_extra++] = (uint8_t)note;
                } else {
                    cs_rh_off(s, o);
                    cs_rh_emit_cluster(s, note, s->cs.vel_rh, o);
                }
            }
        } else {
            if (key == s->cs.rh_root_key) {
                s->cs.rh_root_key = 0xFF;
                s->cs.nrh_extra = 0;
                cs_rh_off(s, o);
            } else {
                /* Remove from extra arp cluster or pull-off back to held anchor note! */
                for (int i = 0; i < s->cs.nrh_extra; i++)
                    if (s->cs.rh_extra[i] == note) {
                        for (int j = i; j + 1 < s->cs.nrh_extra; j++)
                            s->cs.rh_extra[j] = s->cs.rh_extra[j + 1];
                        s->cs.nrh_extra--;
                        break;
                    }
                if (cfg->on == CS_MEL && s->cs.rh_root_key != 0xFF) {
                    cs_rh_off(s, o);
                    cs_rh_emit_cluster(s, s->cs.rh_root_note, (s->cs.vel_rh * 4) / 5, o);
                }
            }
        }
    }
}

static void chord_all_off_in(seq_t *s, const seq_sink_t *o)
{
    s->cs.lh_root_key = 0xFF;
    s->cs.lh_deg = 0xFF;
    s->cs.lh_slash_deg = 0xFF;
    s->cs.lh_mods = 0;
    s->cs.lh_latched = 0;
    s->cs.rh_root_key = 0xFF;
    s->cs.nrh_extra = 0;
    s->cs.rh_mods = 0;
    s->cs.keys_down = 0;
    s->cs.live_name[0] = 0;
    cs_lh_off(s, o);
    cs_rh_off(s, o);
}

static void cs_init(seq_t *s)
{
    s->cs.lh_deg = 0xFF;
    s->cs.lh_root_key = 0xFF;
    s->cs.lh_slash_deg = 0xFF;
    s->cs.rh_root_key = 0xFF;
    s->cs.perf_to_next = NEVER;
    s->cs.perf_to_off = NEVER;
    s->cs.rh_to_next = NEVER;
    s->cs.rh_to_off = NEVER;
    s->cs.vel_lh = 104;
    s->cs.vel_rh = 104;
}

static void cs_dec(seq_t *s, uint32_t dq)
{
    dec(&s->cs.perf_to_next, dq);
    dec(&s->cs.perf_to_off, dq);
    dec(&s->cs.rh_to_next, dq);
    dec(&s->cs.rh_to_off, dq);
}

static void cs_until(const seq_t *s, uint32_t *m, uint32_t *mo)
{
    uint32_t e;
    if (s->cs.perf_to_next != NEVER && (e = s->cs.perf_to_next >> 8) < *m) *m = e;
    if (s->cs.perf_to_off != NEVER && (e = s->cs.perf_to_off >> 8) < *mo) *mo = e;
    if (s->cs.rh_to_next != NEVER && (e = s->cs.rh_to_next >> 8) < *m) *m = e;
    if (s->cs.rh_to_off != NEVER && (e = s->cs.rh_to_off >> 8) < *mo) *mo = e;
}

static int cs_fire_due(seq_t *s, const seq_sink_t *o)
{
    int fired = 0;
    if (s->cs.perf_to_off < SEQ_DUE) {
        int t = s->P->chord.ch_trk % NTRK;
        for (int i = 0; i < s->cs.nsounding; i++)
            player_note_off(s, t, s->cs.sounding[i], TAG_CHORD | (uint32_t)s->cs.sounding[i], o);
        s->cs.nsounding = 0;
        s->cs.perf_to_off = NEVER;
        fired = 1;
    }
    if (s->cs.perf_to_next < SEQ_DUE) {
        cs_perf_fire(s, o);
        fired = 1;
    }
    if (s->cs.rh_to_off < SEQ_DUE) {
        int t = s->P->chord.mel_trk % NTRK;
        for (int i = 0; i < s->cs.nrh_sounding; i++)
            player_note_off(s, t, s->cs.rh_sounding[i], TAG_CHMEL | (uint32_t)s->cs.rh_sounding[i], o);
        s->cs.nrh_sounding = 0;
        s->cs.rh_to_off = NEVER;
        fired = 1;
    }
    if (s->cs.rh_to_next < SEQ_DUE) {
        cs_rh_fire(s, o);
        fired = 1;
    }
    return fired;
}

/* ---- Chord Progression Generator (cadences, chord types, spice & 8 timing engines) ---- */
static uint32_t cs_hash(uint32_t seed, uint32_t salt)
{
    uint32_t x = seed * 0x9E3779B9u ^ salt * 0x85EBCA6Bu ^ 0xC2B2AE35u;
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    return x ^ (x >> 16);
}

static void cs_write_step(tpat_t *tp, int step, const uint8_t *notes, int nnotes, int len_q, int vel, int8_t nudge)
{
    if (step < 0 || step >= NSTEP || nnotes <= 0)
        return;
    step_t *st = &tp->st[step];
    for (int i = 0; i < SN; i++)
        st->note[i] = (i < nnotes) ? notes[i] : 0;
    st->len = (uint8_t)(len_q < 1 ? 1 : len_q > 255 ? 255 : len_q);
    st->vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
    st->nudge = nudge;
    st->comp = SC_NONE;
    st->comp2 = SC_NONE;
    st->cond = 0;
}

int seq_chord_gen_prog(seq_t *s, int trk, int pat, int mode)
{
    chord_cfg_t *cfg = &s->P->chord;
    if (trk < 0 || trk >= NTRK)
        trk = cfg->ch_trk % NTRK;
    if (is_drum(s, trk))
        return 0;
    if (pat < 0 || pat >= NPATT)
        pat = s->P->scene[s->scene % NSCENE].pat[trk] % NPATT;

    int ctype = cfg->prog_type % NCTYPE;
    int rhythm = cfg->prog_rhythm % NCRHYTHM;
    int bars = cfg->prog_bars == 0 ? 2 : cfg->prog_bars == 2 ? 8 : 4;
    int spice = cfg->prog_spice > 127 ? 127 : cfg->prog_spice;
    uint32_t seed = cfg->prog_seed;

    /* Style -> curated 4-slot cadence templates (degrees 0..6 in the style's bank) */
    static const uint8_t CAD[NCTYPE][3][4] = {
        /* CT_BANK    */ {{0, 1, 2, 3}, {0, 3, 4, 1}, {0, 2, 5, 4}},
        /* CT_DARK    */ {{0, 1, 2, 4}, {0, 3, 1, 4}, {0, 1, 5, 6}},
        /* CT_ANTHEM  */ {{0, 1, 2, 3}, {2, 3, 0, 1}, {0, 3, 2, 1}},
        /* CT_NEOSOUL */ {{0, 1, 2, 3}, {5, 6, 0, 4}, {1, 2, 3, 6}},
        /* CT_EMO     */ {{0, 1, 2, 3}, {3, 6, 2, 0}, {0, 4, 3, 5}},
        /* CT_PHRYG   */ {{0, 1, 2, 1}, {0, 1, 4, 6}, {0, 3, 1, 0}},
        /* CT_RAVE    */ {{0, 2, 1, 2}, {0, 3, 4, 2}, {0, 6, 2, 5}},
        /* CT_CINE    */ {{0, 1, 2, 3}, {0, 5, 1, 6}, {0, 4, 1, 3}},
    };
    static const uint8_t STYLE_BANK[NCTYPE] = {
        CB_TRAP, CB_TRAP, CB_POPPUNK, CB_NEOSOUL, CB_EMO, CB_METAL, CB_ACID, CB_CINEMATIC
    };

    uint8_t saved_bank = cfg->bank;
    if (ctype != CT_BANK)
        cfg->bank = STYLE_BANK[ctype];

    /* Build 8 chord slots (2 per bar for 4 bars, or 1 per bar for 8 bars) */
    uint8_t ch_notes[8][6];
    int ch_cnt[8];
    uint8_t prev[6];
    int nprev = 0;

    int tpl = (int)(cs_hash(seed, 1u) % 3u);
    int mut_salt = (mode == 2) ? (int)(cs_hash(seed + 19u, 99u) & 63u) + 1 : 0;

    for (int slot = 0; slot < 8; slot++) {
        uint32_t h = cs_hash(seed + (slot >= 4 ? (uint32_t)mut_salt : 0u), (uint32_t)(10 + slot * 7));
        int base_i = slot < 4 ? slot : (slot - 4);
        int deg = CAD[ctype][tpl][base_i];
        /* Second half / turnaround variation */
        if (slot >= 4 && ((h & 3u) == 0 || (slot == 7 && spice >= 40)))
            deg = (int)((deg + 1 + (h >> 4) % 5u) % 7u);

        uint8_t mods = 0;
        int slash = -1;
        if (spice >= 32 && ((int)((h >> 8) & 127u) < spice))
            mods |= CM_COLOR;
        if (spice >= 56 && slot == 3 && ((h >> 15) & 1u))
            mods |= CM_SUS;
        if (spice >= 64 && (slot == 3 || slot == 7) && ((int)((h >> 16) & 127u) < spice))
            mods |= CM_BORROW;
        if (spice >= 48 && (slot & 1) == 1 && ((int)((h >> 23) & 127u) < spice))
            slash = (deg + 4) % 7; /* stepwise / fifth slash bass walk */

        int nc = 0;
        cs_build_voicing(s, deg, mods, slash, prev, nprev, ch_notes[slot], &nc, 0);
        ch_cnt[slot] = nc;
        for (int i = 0; i < nc && i < 6; i++)
            prev[i] = ch_notes[slot][i];
        nprev = nc;
    }
    cfg->bank = saved_bank;

    /* Prepare target track pattern */
    tpat_t *tp = &s->P->pat[trk][pat];
    int pat_steps = (bars == 2) ? 32 : 64;
    int spb = (bars == 8) ? 8 : 16; /* steps per bar (8 for 8-bar TS_2 mode, 16 for 2/4-bar TS_1 mode) */
    tp->len = (uint8_t)pat_steps;
    tp->scale = (uint8_t)(bars == 8 ? TS_2 : TS_1);
    for (int i = 0; i < NSTEP; i++) {
        for (int k = 0; k < SN; k++)
            tp->st[i].note[k] = 0;
        tp->st[i].len = 0;
        tp->st[i].vel = 0;
        tp->st[i].nudge = 0;
        tp->st[i].comp = SC_NONE;
        tp->st[i].comp2 = SC_NONE;
        tp->st[i].cond = 0;
    }

    int written = 0;
    for (int b = 0; b < bars; b++) {
        int b0 = b * spb;
        int sA = (bars == 8) ? b : (b & 3);
        int sB = (bars == 8) ? ((b + 1) & 7) : ((b + 4) & 7);
        int nA = ch_cnt[sA] > SN ? SN : ch_cnt[sA];
        int nB = ch_cnt[sB] > SN ? SN : ch_cnt[sB];

        switch (rhythm) {
        case CR_1BAR:
            cs_write_step(tp, b0, ch_notes[sA], nA, spb * 4 - 2, (b == 0) ? 108 : 96, 0);
            written++;
            break;
        case CR_2BAR:
            cs_write_step(tp, b0, ch_notes[sA], nA, (spb / 2) * 4 - 2, 104, 0);
            cs_write_step(tp, b0 + spb / 2, ch_notes[sB], nB, (spb / 2) * 4 - 2, 92, 0);
            written += 2;
            break;
        case CR_PUSH16: {
            /* Anticipated 16th-note push before beat 3 (and before next bar on bars 2/4) */
            int mid = spb / 2;
            int push = mid > 1 ? mid - 1 : mid;
            int start = (b > 0 && spb >= 16) ? b0 - 1 : b0;
            cs_write_step(tp, start, ch_notes[sA], nA, (b0 + push - start) * 4 - 1, 106, 2);
            cs_write_step(tp, b0 + push, ch_notes[sB], nB, (spb - push) * 4 - 2, 96, -2);
            written += 2;
            break;
        }
        case CR_332:
            if (spb >= 16) {
                cs_write_step(tp, b0 + 0, ch_notes[sA], nA, 22, 110, 0);
                cs_write_step(tp, b0 + 6, ch_notes[sA], nA, 20, 94, 3);
                cs_write_step(tp, b0 + 12, ch_notes[sB], nB, 14, 100, -2);
                written += 3;
            } else {
                cs_write_step(tp, b0 + 0, ch_notes[sA], nA, 11, 108, 0);
                cs_write_step(tp, b0 + 3, ch_notes[sA], nA, 10, 94, 2);
                cs_write_step(tp, b0 + 6, ch_notes[sB], nB, 7, 100, 0);
                written += 3;
            }
            break;
        case CR_TURN:
            if (b == bars - 1 && spb >= 16) {
                /* 2+1+1 turnaround bar: 3 quick chords resolving back to I! */
                cs_write_step(tp, b0 + 0, ch_notes[sA], nA, 30, 106, 0);
                cs_write_step(tp, b0 + 8, ch_notes[sB], nB, 14, 98, 0);
                cs_write_step(tp, b0 + 12, ch_notes[7], ch_cnt[7] > SN ? SN : ch_cnt[7], 14, 104, 0);
                written += 3;
            } else {
                cs_write_step(tp, b0, ch_notes[sA], nA, spb * 4 - 2, 100, 0);
                written++;
            }
            break;
        case CR_STAB:
            if (spb >= 16) {
                static const uint8_t SO[5] = {0, 3, 6, 10, 14};
                static const uint8_t SV[5] = {112, 84, 104, 90, 96};
                for (int j = 0; j < 5; j++) {
                    const uint8_t *ns = j < 3 ? ch_notes[sA] : ch_notes[sB];
                    int nn = j < 3 ? nA : nB;
                    cs_write_step(tp, b0 + SO[j], ns, nn, j == 0 ? 10 : 7, SV[j], (j & 1) ? 4 : 0);
                    written++;
                }
            } else {
                cs_write_step(tp, b0 + 0, ch_notes[sA], nA, 6, 110, 0);
                cs_write_step(tp, b0 + 3, ch_notes[sA], nA, 5, 92, 3);
                cs_write_step(tp, b0 + 6, ch_notes[sB], nB, 6, 100, 0);
                written += 3;
            }
            break;
        case CR_EMO: {
            /* Twinkly Midwest Emo broken chord plucks across voicing */
            static const uint8_t EO[8] = {0, 2, 3, 1, 2, 3, 0, 3};
            int stride = spb >= 16 ? 2 : 1;
            for (int j = 0; j < 8; j++) {
                const uint8_t *ns = j < 4 ? ch_notes[sA] : ch_notes[sB];
                int nn = j < 4 ? nA : nB;
                uint8_t n1 = ns[EO[j] % nn];
                if (j == 5 || j == 7)
                    n1 = (uint8_t)clamp_note(n1 + 12);
                cs_write_step(tp, b0 + j * stride, &n1, 1, stride * 6, (j % 3 == 0) ? 106 : 86, (j & 1) ? 2 : 0);
                written++;
            }
            break;
        }
        case CR_SWELL:
        default:
            if ((b & 1) == 0) {
                int span = (b + 1 < bars) ? spb * 2 : spb;
                cs_write_step(tp, b0, ch_notes[sA], nA, span * 4 - 4, 96, 0);
                written++;
            } else if (b == bars - 1 && spb >= 16) {
                /* Passing swell turnaround on final half-bar */
                cs_write_step(tp, b0 + 8, ch_notes[7], ch_cnt[7] > SN ? SN : ch_cnt[7], 30, 92, 0);
                written++;
            }
            break;
        }
    }

    /* Conductor coupling: mirror generated chord progression onto AUX_BRAIN so bass/arp/gen follow! */
    if (cfg->brain_lock) {
        int bpat = s->P->scene[s->scene % NSCENE].pat[AUX_BRAIN] % NPATT;
        tpat_t *bp = &s->P->pat[AUX_BRAIN][bpat];
        bp->scale = TS_4; /* quarter-note steps: 4 per bar */
        bp->len = (uint8_t)(bars * 4 > NSTEP ? NSTEP : bars * 4);
        for (int i = 0; i < NSTEP; i++) {
            for (int k = 0; k < SN; k++)
                bp->st[i].note[k] = 0;
            bp->st[i].len = 0;
            bp->st[i].vel = 0;
        }
        for (int b = 0; b < bars && b * 4 + 2 < NSTEP; b++) {
            int sA = (bars == 8) ? b : (b & 3);
            int sB = (bars == 8) ? ((b + 1) & 7) : ((b + 4) & 7);
            int nA = ch_cnt[sA] > SN ? SN : ch_cnt[sA];
            int nB = ch_cnt[sB] > SN ? SN : ch_cnt[sB];
            cs_write_step(bp, b * 4, ch_notes[sA], nA, 8, 100, 0);
            if (rhythm == CR_2BAR || rhythm == CR_PUSH16 || rhythm == CR_332 || rhythm == CR_STAB || rhythm == CR_EMO)
                cs_write_step(bp, b * 4 + 2, ch_notes[sB], nB, 8, 100, 0);
        }
    }
    return written;
}
