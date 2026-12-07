/* SPDX-License-Identifier: MPL-2.0 */
/* SoundPlant MIDI Glitch & Stutter-Edit Engine (included by seq.c).
 *
 * Combo-stackable real-time MIDI stutter-edit processor driving BOTH internal Flora/Kit voices
 * and external USB/BLE MIDI out:
 *   - 12 Time Glitches (bits 0..11, left octave): Stut 1/8, Stut 1/16, Ratchet 1/32, Buzz 1/64,
 *     Accel Roll, Reverse MIDI Buffer, Dead-Stop, Triplet 1/16T, Decel Roll, Trance Gate,
 *     Scatter IDM, Repeat 1 Bar.
 *   - 12 Stackable Modifiers (bits 12..23, right octave): Pitch Up Staircase, Pitch Down,
 *     Tape Stop Dive, Echo Fade, Swell Crescendo, Build Fill, Jumble Fill, Octave Flip,
 *     Chop 25%, Ring 200%, Warble, Auto-Pan.
 *   - 16-event circular MIDI history ring per track powers true Reverse MIDI playback without
 *     audio RAM.
 *   - Recordable onto THROW steps (notes 33..56, up to 4 stacked per step!) AND bakeable
 *     directly into permanent pattern steps + Step Components via seq_glitch_bake(). */

#define TAG_GLITCH 0x700u
#define GL_TIME_MASK 0xFFFu
#define GL_MOD_BIT(m) (1u << (12 + (m)))

/* 8 built-in syncopated / Euclidean 16-step trance-gate masks */
static const uint16_t GL_GATES[8] = {
    0xB5ADu, /* classic 16th trance gate */
    0xAAAAu, /* crisp 8th chopper */
    0x9249u, /* 3-3-2 dotted pulse */
    0xD6B5u, /* dense hyperpop stutter gate */
    0x8888u, /* quarter-note pump gate */
    0x5555u, /* offbeat up-gate */
    0xE739u, /* broken UKG gate */
    0xFF0Fu, /* bar-end dropout gate */
};

/* Map FM-1 27 keys (F3=0..G5=26) to Glitch Lab bits 0..23 (0..11 left, 12..23 right), -1 idle */
int glitch_bit_of_key(int key)
{
    static const int8_t KMAP[27] = {
        0, 7, 1, 8, 2, 3, 9, 4, 10, 5, 11, 6,           /* left octave: 7 white = 0..6, 5 black = 7..11 */
        12, 19, 13, 20, 14, 15, 21, 16, 22, 17, 23, 18, /* right octave: 7 white = 12..18, 5 black = 19..23 */
        -1, -1, -1
    };
    return (key >= 0 && key < 27) ? KMAP[key] : -1;
}

uint32_t seq_glitch_active(const seq_t *s)
{
    return (s->gl.live_mask | s->gl.seq_mask) & 0xFFFFFFu;
}

static int gl_hits_trk(const seq_t *s, int t)
{
    if (t < 0 || t >= NTRK)
        return 0;
    int tgt = s->gl.target_ovr != 0xFF ? s->gl.target_ovr : s->P->glitch.target;
    if (tgt == GLT_ALL)
        return 1;
    if (tgt == GLT_DRUMS)
        return is_perc(s, t);
    if (tgt == GLT_MEL)
        return !is_perc(s, t);
    return tgt == GLT_T1 + t;
}

static void gl_init(seq_t *s)
{
    s->gl.target_ovr = 0xFF;
    for (int t = 0; t < NTRK; t++)
        s->gl.to_next[t] = NEVER;
}

/* Capture real note/chord/drum hits into the per-track 16-event Reverse MIDI ring */
static void gl_capture_note(seq_t *s, int t, int note, int vel)
{
    if (s->gl.emitting || t < 0 || t >= NTRK || note < 1 || note > 127)
        return;
    /* Coalesce simultaneous chord notes fired on the same step_tick into one ring slot */
    int prev = (s->gl.rev_w[t] + 15) & 15;
    if (s->gl.rev_cnt[t] && s->gl.rev_tick[t] == s->step_tick && s->gl.rev[t][prev].nnote < SN && s->gl.rev[t][prev].kit_m == 0) {
        for (int i = 0; i < s->gl.rev[t][prev].nnote; i++)
            if (s->gl.rev[t][prev].note[i] == note)
                return;
        s->gl.rev[t][prev].note[s->gl.rev[t][prev].nnote++] = (uint8_t)note;
        return;
    }
    int w = s->gl.rev_w[t] & 15;
    s->gl.rev[t][w].note[0] = (uint8_t)note;
    for (int i = 1; i < SN; i++)
        s->gl.rev[t][w].note[i] = 0;
    s->gl.rev[t][w].nnote = 1;
    s->gl.rev[t][w].vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
    s->gl.rev[t][w].kit_m = 0;
    s->gl.rev_tick[t] = s->step_tick;
    s->gl.rev_w[t] = (uint8_t)((w + 1) & 15);
    if (s->gl.rev_cnt[t] < 16)
        s->gl.rev_cnt[t]++;
}

static void gl_capture_drum(seq_t *s, int t, int sound, int vel)
{
    if (s->gl.emitting || t < 0 || t >= NTRK || sound < 0 || sound >= NDRUM)
        return;
    int prev = (s->gl.rev_w[t] + 15) & 15;
    if (s->gl.rev_cnt[t] && s->gl.rev_tick[t] == s->step_tick && s->gl.rev[t][prev].kit_m != 0) {
        s->gl.rev[t][prev].kit_m |= (uint16_t)(1u << sound);
        return;
    }
    int w = s->gl.rev_w[t] & 15;
    s->gl.rev[t][w].nnote = 0;
    s->gl.rev[t][w].vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
    s->gl.rev[t][w].kit_m = (uint16_t)(1u << sound);
    s->gl.rev_tick[t] = s->step_tick;
    s->gl.rev_w[t] = (uint8_t)((w + 1) & 15);
    if (s->gl.rev_cnt[t] < 16)
        s->gl.rev_cnt[t]++;
}

/* Compute sub-grid interval Q8 for the active Time Glitch + repeat index */
static uint32_t gl_period_q8(const seq_t *s, uint32_t mask, int rep)
{
    uint32_t six = six_q8(s);
    if (mask & (1u << GL_BUZZ64))
        return six / 4u;
    if (mask & (1u << GL_RATCH32))
        return six / 2u;
    if (mask & (1u << GL_TRIP16))
        return (six * 2u) / 3u;
    if (mask & (1u << GL_ACCEL)) {
        /* Smooth progressive acceleration: 1/8 -> 1/16 -> 1/16T -> 1/32 -> 1/64 */
        if (rep < 2) return six * 2u;
        if (rep < 4) return six;
        if (rep < 7) return (six * 2u) / 3u;
        if (rep < 11) return six / 2u;
        return six / 4u;
    }
    if (mask & (1u << GL_DECEL)) {
        /* Smooth progressive deceleration: 1/32 -> 1/16T -> 1/16 -> 1/8 */
        if (rep < 3) return six / 2u;
        if (rep < 6) return (six * 2u) / 3u;
        if (rep < 9) return six;
        return six * 2u;
    }
    if (mask & (1u << GL_STUT8))
        return six * 2u;
    return six; /* GL_STUT16, GL_REV, GL_GATE, GL_SCATTER, GL_LOOP4 */
}

/* Does track t have a Glitch Lab Time Glitch overriding normal step playback? */
static int gl_overrides_trk(const seq_t *s, int t)
{
    uint32_t u = seq_glitch_active(s);
    if (!(u & GL_TIME_MASK) || !gl_hits_trk(s, t))
        return 0;
    /* GL_GATE and GL_SCATTER can also act on live tracks; Dead-Stop mutes directly */
    return 1;
}

static void gl_fire_trk(seq_t *s, int t, const seq_sink_t *o)
{
    uint32_t u = seq_glitch_active(s);
    uint32_t carry = s->gl.to_next[t] < SEQ_DUE ? s->gl.to_next[t] : 0;
    if (!(u & GL_TIME_MASK) || !gl_hits_trk(s, t) || (s->mute >> t & 1u)) {
        s->gl.to_next[t] = NEVER;
        return;
    }
    if (u & (1u << GL_STOP)) {
        /* Hard dead-stop mute */
        s->gl.to_next[t] = carry + six_q8(s);
        return;
    }
    int rep = s->gl.rep_i[t]++;
    uint32_t per = gl_period_q8(s, u, rep);
    if (per < SEQ_DUE)
        per = SEQ_DUE;
    s->gl.to_next[t] = carry + per;

    /* Trance Gate mask filter */
    if (u & (1u << GL_GATE)) {
        uint16_t gm = GL_GATES[s->P->glitch.gate_pat & 7];
        int bit = s->gl.gate_i[t]++ & 15;
        if (!((gm >> (15 - bit)) & 1u))
            return;
    }
    /* Scatter IDM: probabilistic drop or random ring index */
    int cnt = s->gl.rev_cnt[t];
    if (!cnt)
        return;
    int idx;
    if (u & (1u << GL_REV)) {
        /* Reverse MIDI Buffer: walk backwards through captured events! */
        int back = (s->gl.rev_cur[t]++) % cnt;
        idx = ((int)s->gl.rev_w[t] - 1 - back + 16 * 8) & 15;
    } else if (u & (1u << GL_SCATTER)) {
        uint32_t r = rng_next(&s->t[t].rng);
        int drop_pct = 20 + (s->P->glitch.intensity >> 2); /* 20..51% */
        if ((int)(r % 100u) < drop_pct)
            return;
        idx = ((int)s->gl.rev_w[t] - 1 - (int)((r >> 8) % (uint32_t)cnt) + 16 * 8) & 15;
    } else if (u & (1u << GL_LOOP4)) {
        int span = cnt < 4 ? cnt : 4;
        int off = span - 1 - (rep % span);
        idx = ((int)s->gl.rev_w[t] - 1 - off + 16 * 8) & 15;
    } else {
        /* Stutter / Ratchet / Buzz / Accel / Decel / Triplet / Gate: re-trigger latest event */
        idx = ((int)s->gl.rev_w[t] - 1 + 16) & 15;
    }

    int vel = s->gl.rev[t][idx].vel ? s->gl.rev[t][idx].vel : 100;
    /* Stacked Velocity Modifiers: Echo Fade / Swell Crescendo */
    if (u & GL_MOD_BIT(GM_ECHO)) {
        int k = rep > 10 ? 10 : rep;
        for (int i = 0; i < k; i++)
            vel = (vel * 200) >> 8; /* ~0.78x decay per repeat */
        if (vel < 12) vel = 12;
    } else if (u & GL_MOD_BIT(GM_SWELL)) {
        int v2 = 38 + rep * 11;
        vel = v2 > 127 ? 127 : v2;
    }

    /* Stacked Gate Modifiers: Chop 25% / Ring 200% */
    uint32_t gate = (per * 3u) / 4u;
    if (u & GL_MOD_BIT(GM_CHOP))
        gate = per / 4u;
    else if (u & GL_MOD_BIT(GM_RING))
        gate = per * 2u;
    if (gate < SEQ_DUE)
        gate = SEQ_DUE;

    /* Stacked Pitch Staircase & Octave Flip */
    int semi_off = 0, deg_off = 0;
    int stair = (s->P->glitch.intensity >= 96) ? 2 : 1;
    if (u & GL_MOD_BIT(GM_PITCH_UP)) {
        if (s->P->glitch.stair_mode == 1) semi_off += (rep % 12) * stair;
        else if (s->P->glitch.stair_mode == 2) semi_off += (rep % 5) * 7;
        else deg_off += (rep % 8) * stair;
    } else if (u & GL_MOD_BIT(GM_PITCH_DN)) {
        if (s->P->glitch.stair_mode == 1) semi_off -= (rep % 12) * stair;
        else if (s->P->glitch.stair_mode == 2) semi_off -= (rep % 5) * 7;
        else deg_off -= (rep % 8) * stair;
    }
    if (u & GL_MOD_BIT(GM_OCT))
        semi_off += (rep & 1) ? 12 : -12;

    s->gl.emitting = 1;
    if (is_drum(s, t)) {
        uint16_t km = s->gl.rev[t][idx].kit_m;
        int dsemi = semi_off + deg_off * 2;
        if (dsemi > 24) dsemi = 24;
        if (dsemi < -24) dsemi = -24;
        for (uint32_t m = km; m; m &= m - 1u) {
            int snd = __builtin_ctz(m);
            emit_drum(s, t, snd, vel, dsemi, TAG_GLITCH, gate, o);
        }
    } else {
        int nn = s->gl.rev[t][idx].nnote;
        int key = s->brain_key % 12, sc = s->brain_scale % NBS;
        for (int i = 0; i < nn; i++) {
            int note = s->gl.rev[t][idx].note[i];
            if (deg_off)
                note = scale_step(note, key, sc, deg_off);
            note = clamp_note(note + semi_off);
            emit_note(s, t, note, vel, 0, TAG_GLITCH | (uint32_t)((t << 4) + i), gate, o);
        }
    }
    s->gl.emitting = 0;
}

static void gl_update(seq_t *s, uint32_t k, const seq_sink_t *o)
{
    uint32_t u = seq_glitch_active(s);
    int tape_on = (u & GL_MOD_BIT(GM_TAPE)) != 0;
    for (int t = 0; t < NTRK; t++) {
        int hit = gl_hits_trk(s, t);
        int time_on = hit && ((u & GL_TIME_MASK) != 0);
        if (time_on && !s->gl.active_on[t]) {
            s->gl.active_on[t] = 1;
            s->gl.rep_i[t] = 0;
            s->gl.rev_cur[t] = 0;
            s->gl.gate_i[t] = 0;
            s->gl.to_next[t] = 0;
            if (u & (1u << GL_STOP)) {
                /* Immediate hard stop: release sounding notes on track t */
                seq_trk_t *tr = &s->t[t];
                for (uint32_t m = tr->off_mask; m; m &= m - 1u) {
                    int idx = __builtin_ctz(m);
                    if (tr->off[idx].kind == OFF_NOTE)
                        fire_off(s, t, &tr->off[idx], o);
                }
            }
        } else if (!time_on && s->gl.active_on[t]) {
            s->gl.active_on[t] = 0;
            s->gl.to_next[t] = NEVER;
        }
        /* Smooth Tape-Stop Pitch-Bend Crash (drives BOTH Flora synth & MIDI 0xE0 Pitch Bend!) */
        if (hit && tape_on) {
            int step_c = (int)(k * (uint32_t)(1800 + s->P->glitch.intensity * 12) / SEQ_FS);
            if (step_c < 8) step_c = 8;
            int nc = (int)s->gl.tape_cents[t] - step_c;
            if (nc < -1200) nc = -1200;
            if (nc != s->gl.tape_cents[t]) {
                s->gl.tape_cents[t] = (int16_t)nc;
                s->gl.tape_sent[t] = 1;
                if (o->bend)
                    o->bend(o->ctx, t, nc);
                int pb = 8192 + (nc * 8191) / 1200;
                if (pb < 0) pb = 0;
                midi(o, (uint8_t)(0xE0 | (t & 15)), (uint8_t)(pb & 127), (uint8_t)((pb >> 7) & 127));
            }
        } else if (s->gl.tape_sent[t]) {
            s->gl.tape_cents[t] = 0;
            s->gl.tape_sent[t] = 0;
            if (o->bend)
                o->bend(o->ctx, t, 0);
            midi(o, (uint8_t)(0xE0 | (t & 15)), 0, 64);
        }
    }
}

static void glitch_key_in(seq_t *s, int gbit, int on)
{
    if (gbit < 0 || gbit >= 24)
        return;
    if (on) {
        s->gl.live_mask |= 1u << gbit;
        if (s->rec && s->playing && !s->count_in && !s->rec_wait)
            rec_key_on(s, AUX_PUNCH, (int)GLITCH_NOTE_BASE + gbit, 100);
    } else {
        s->gl.live_mask &= ~(1u << gbit);
        rec_key_off(s, AUX_PUNCH, (int)GLITCH_NOTE_BASE + gbit);
    }
}

/* Bake a Glitch Lab combo (gmask) permanently into track trk's pattern bar as editable steps & SC_* components! */
int seq_glitch_bake(seq_t *s, int trk, int pat, int bar_off, uint32_t gmask)
{
    if (trk < 0 || trk >= NTRK || pat < 0 || pat >= NPATT)
        return 0;
    if (!gmask)
        gmask = seq_glitch_active(s);
    if (!gmask)
        return 0;
    tpat_t *tp = &s->P->pat[trk][pat];
    int b0 = (bar_off & 3) * 16;
    int len = pat_len(tp);
    if (b0 >= len)
        b0 = 0;
    int b1 = b0 + 16 <= len ? b0 + 16 : len;
    int touched = 0;

    /* 1. Reverse MIDI bake: literally reverse the steps in this bar! */
    if (gmask & (1u << GL_REV)) {
        if (pat_has(tp, b0)) {
            for (int a = b0, b = b1 - 1; a < b; a++, b--) {
                step_t tmp = *pat_st(s->P, tp, a);
                *pat_stw(s->P, tp, a) = *pat_st(s->P, tp, b);
                *pat_stw(s->P, tp, b) = tmp;
            }
        }
        touched = 1;
    }

    /* 2. Apply rhythmic/component transforms across steps in the bar */
    uint16_t gm = GL_GATES[s->P->glitch.gate_pat & 7];
    for (int i = b0; i < b1; i++) {
        if (!pat_has(tp, i))
            continue;
        step_t *st = pat_stw(s->P, tp, i);
        int rel = i - b0;
        if (gmask & (1u << GL_GATE)) {
            if (!((gm >> (15 - rel)) & 1u) && !step_empty(st)) {
                for (int k = 0; k < SN; k++)
                    st->note[k] = 0;
                touched = 1;
            }
        }
        if (step_empty(st))
            continue;
        if (gmask & (1u << GL_BUZZ64)) {
            st->comp = SC_MULTIPLY; st->cval = 3; /* 4x ratchet buzz */
            touched = 1;
        } else if (gmask & (1u << GL_RATCH32)) {
            st->comp = SC_MULTIPLY; st->cval = 1; /* 2x ratchet */
            touched = 1;
        } else if (gmask & (1u << GL_TRIP16)) {
            st->comp = SC_MULTIPLY; st->cval = 2; /* 3x triplet */
            touched = 1;
        } else if (gmask & (1u << GL_ACCEL)) {
            st->comp = SC_MULTIPLY;
            st->cval = (uint8_t)(rel < 4 ? 0 : rel < 8 ? 1 : rel < 12 ? 3 : 5); /* progressive 1x->2x->4x->6x! */
            touched = 1;
        } else if (gmask & (1u << GL_DECEL)) {
            st->comp = SC_MULTIPLY;
            st->cval = (uint8_t)(rel < 4 ? 5 : rel < 8 ? 3 : rel < 12 ? 1 : 0);
            touched = 1;
        }
        if (gmask & GL_MOD_BIT(GM_PITCH_UP)) {
            st->comp2 = SC_RAMP_UP; st->cval2 = 3;
            touched = 1;
        } else if (gmask & GL_MOD_BIT(GM_PITCH_DN)) {
            st->comp2 = SC_RAMP_DOWN; st->cval2 = 3;
            touched = 1;
        } else if (gmask & GL_MOD_BIT(GM_TAPE)) {
            st->comp2 = SC_BEND; st->cval2 = 6; /* fade-down tape stop! */
            touched = 1;
        }
        if (gmask & GL_MOD_BIT(GM_ECHO)) {
            int nv = (st->vel ? st->vel : 100) * (16 - rel) / 16;
            st->vel = (uint8_t)(nv < 16 ? 16 : nv);
            touched = 1;
        } else if (gmask & GL_MOD_BIT(GM_SWELL)) {
            int nv = 36 + rel * 6;
            st->vel = (uint8_t)(nv > 127 ? 127 : nv);
            touched = 1;
        }
        if (gmask & GL_MOD_BIT(GM_CHOP)) {
            st->len = 1;
            touched = 1;
        } else if (gmask & GL_MOD_BIT(GM_RING)) {
            st->len = 8;
            touched = 1;
        }
    }
    return touched;
}
