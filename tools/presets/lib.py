# SPDX-License-Identifier: MPL-2.0
"""SoundPlant factory presets library for the unified EG_FLORA synth engine."""

ROLES = ["bass", "lead", "pad", "keys", "pluck", "bell", "stab", "strings", "brass", "voice", "chord", "fx", "drum",
         "loop"]                                      # synth.h RL_*, in order
ENGINES = ["flora", "kit", "midi"]                    # synth.h EG_*, in order
KNOBS = {                                             # synth.c EG_KNOB, in order (TP_E1..TP_E4)
    "flora": ["source", "wave", "detune", "voices"],
    "kit": ["-", "-", "-", "-"],
    "midi": ["cc", "cc", "cc", "cc"],
}
SOURCES = ["analog", "wavetable", "fm", "chord", "modal", "sample"]   # synth.h FL_*
G2MODES = ["off", "analog", "sub", "noise", "x-mod", "chip"]  # synth.h FG2_*
ENVDSTS = ["timbre", "pitch", "shape", "gen 2"]       # synth.h FMD_*
SUBS = ["sine", "square", "low square", "low pulse"]  # synth.h KS_*
MODES = ["poly", "mono", "legato", "retrig"]          # VM_*
FILTERS = ["lp24", "ladder", "lp12", "hp12", "bp12", "dynamic", "acid"]   # FT_*
LFOS = ["off", "wave", "wobble", "drift", "pump"]     # LT_*
DESTS = ["synth", "envelope", "filter", "voice", "synth free", "envelope free", "filter free", "voice free"]
EFFECTS = ["off", "drive", "rat", "fold", "crush", "ring", "tilt", "tape", "sampler", "lofi", "tremolo", "phaser",
           "univibe", "chorus", "juno", "autowah", "delay", "rumble", "reverb"]
XDEF = {"lofi": (40, 0, 0, 0), "phaser": (80, 0, 0, 0), "chorus": (127, 0, 0, 0), "delay": (64, 127, 0, 0),
        "reverb": (12, 48, 0, 0)}
NOLFO = ("off", 3, 64, "filter", 0, 1)
ME_TARGETS = ["pitch", "E1", "E2", "E3", "E4", "X1", "X2", "X3", "X4", "O2FINE", "O2SHAPE", "KSYNC", "KSWEEP", "KCROSS",
              "KSUB", "RDEPTH", "RFB", "CUT", "RES", "FENV", "KTRK", "PAN", "HPF"]   # synth.c ME_TARGET, in order
NOMENV = (0, 0, 64, 0, 64, 64, 0)                    # synth.c ME_P's defaults: off
NOFX1 = ("off", 64, 64, 0, 127, 0, 0, 0, 0)
NOFX2 = ("off", 0, 0, 0, 127, 0, 0, 0, 0)


def fx_slot(name, fx, none):
    if fx is None:
        return none
    assert fx[0] in EFFECTS and len(fx) >= 4, (name, fx)
    v = (fx[1], fx[2], 0, fx[3]) if len(fx) == 4 else tuple(fx[1:5])
    x = tuple(fx[5:]) + XDEF.get(fx[0], (0, 0, 0, 0))[len(fx[5:]):]
    assert len(x) == 4 and all(isinstance(k, int) and 0 <= k <= 127 for k in v + x), (name, fx)
    return (fx[0],) + v + x


PRESETS = []


def P(name, role, source, e2, e3, e4, mode="poly", glide=0, bend=2, volume=100, amp=(0, 64, 127, 40),
      fenv=(0, 64, 0, 40), filter=("lp24", 127, 0, 64, 64), sends=(0, 0), lfo=None, fx1=None, fx2=None,
      g2=("off", 64, 64, 0), fine=64, sub=0, sub_wave="sine", width=0, shaper=0, env_mod=64, env_dst="timbre",
      drift=0, lowcut=0, menv=(), octave=None, genres=()):
    assert role in ROLES, (name, role)
    assert source in SOURCES, (name, source)
    assert len(name) <= 11 and name == name.lower(), name
    assert g2[0] in G2MODES and len(g2) == 4, (name, g2)
    assert env_dst in ENVDSTS and sub_wave in SUBS, (name, env_dst, sub_wave)
    assert mode in MODES and filter[0] in FILTERS, (name, mode, filter)
    lf = lfo or NOLFO
    assert lf[0] in LFOS and len(lf) == 6, (name, lf)
    if lf[0] in ("wave", "drift", "off"):
        assert lf[3] in DESTS, (name, lf)
    ch = fx_slot(name, fx1, NOFX1)
    ins = fx_slot(name, fx2, NOFX2)
    oc = octave if octave is not None else (-2 if role == "bass" else 0)
    assert -2 <= oc <= 2, (name, oc)
    knobs = [SOURCES.index(source), e2, e3, e4]
    # menv: up to two mod envelopes (target, attack, decay, sustain, release, amount, loop); the target "pitch", a knob by
    # name (KNOBS) or a TP_ name (ME_TARGETS); amount 64 = none
    me = []
    assert len(menv) <= 2, (name, menv)
    for e in menv:
        assert len(e) == 7 and e[6] in (True, False), (name, e)
        t = e[0]
        t = "E%d" % (KNOBS["flora"].index(t) + 1) if t in KNOBS["flora"] else t
        assert t in ME_TARGETS, (name, e)
        assert all(isinstance(v, int) and 0 <= v <= 127 for v in e[1:6]), (name, e)
        me += [ME_TARGETS.index(t) + 1, *e[1:6], int(e[6])]
    me += list(NOMENV) * (2 - len(menv))
    xs = (g2[1], g2[3], sub, width)
    vals = [*knobs, glide, bend, volume, *amp, *fenv, filter[1], filter[2], filter[3], filter[4],
            *sends, lf[1], lf[2], lf[4], lf[5], *xs, fine, g2[2], shaper, env_mod, drift, lowcut]
    assert all(isinstance(v, int) and 0 <= v <= 127 for v in vals), (name, vals)
    PRESETS.append(dict(name=name, role=role, engine="flora", knobs=knobs, mode=mode, glide=glide, bend=bend,
                        volume=volume, amp=tuple(amp), fenv=tuple(fenv), filter=tuple(filter), sends=tuple(sends),
                        lfo=tuple(lf), fx1=ch, fx2=ins, x=xs, g2_mode=G2MODES.index(g2[0]), g2_shape=g2[2],
                        fine=fine, shaper=shaper, env_mod=env_mod, env_dst=ENVDSTS.index(env_dst),
                        sub_wave=SUBS.index(sub_wave), drift=drift, lowcut=lowcut, menv=tuple(me), octave=oc,
                        genres=tuple(genres)))


def smp(name):
    import gen_samples
    return gen_samples.names().index(name)
