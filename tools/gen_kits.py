#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""SoundPlant's ground-up modern hard-hitting factory kits (app/ui.c kit_factory).
  tools/gen_kits.py OUT.h           (run by the build: app/fm1.toml gen; the host tests run it too)
  tools/gen_kits.py --xy NAME       a kit as the host simulator's knob lines (track 1), for renders and checks
  tools/gen_kits.py --names         the kits' names, in order

The 11 keys follow SoundPlant's unified drum layout:
  1 kick, 2 snare, 3 closed hat, 4 open hat (choke 1), 5 clap, 6 low tom, 7 high tom,
  8 perc/rim/conga, 9 shaker/noise, 10 cymbal/ride/pluck, 11 bell/FM/zap.
Voiced for aggressive transient punch, tight pitch sweeps, driven saturation, and instant
readiness across Trap, Neuro DnB, Club 909, Glitch/IDM, Metal/Punk, House, and Electro."""
import math
import sys

# drumline.h's model numbers (saved by number: never renumber)
M = dict(kick=0, snare=1, hat=2, clap=3, shaker=4, tamb=5, string=6, conga=7, tom=8, fm=9, sample=10,
         xkick=11, xsnare=12, xhat=13, xclap=14, xtom=15, xrim=16, xfm=17, xnoise=18, clang=19, sophie=20,
         kick909=21, snare909=22, tom909=23, rim909=24, clap909=25,   # (9W9's circuits: dsp/d909.c)
         ch909=26, oh909=27, ride909=28, crash909=29)                  # (9W9's sampler: the resource region's)
PM_ONESHOT, PM_CHOKE1 = 0, 3
k127 = lambda v: max(0, min(127, round(v * 1.27)))


def length(sec):                                                       # sophie's and clang's LENGTH: 30 ms .. 4 s
    return max(0, min(127, round(127 * math.log(sec / 0.03) / math.log(4 / 0.03))))


def x(model, pitch=None, decay=None, tone=None, sweep=None, noise=None, fm=None, drive=34, **key):
    """MACHINEDRUM x-models with punchy modern default drive."""
    if model in ("xclap", "xnoise"):
        knobs = [k127(tone), k127(decay), k127(drive)]
    elif model == "xrim":
        knobs = [pitch, k127(decay), k127(tone), k127(sweep), k127(noise), k127(drive)]
    else:
        knobs = [pitch, k127(decay), k127(tone), k127(sweep), k127(noise), k127(fm), k127(drive)]
    return dict(model=M[model], knobs=knobs, **key)


SOPHIE_M = ["fuse", "stack", "split", "shard", "pipe", "boom", "kick"]


def sophie(model, note, decay, color, metal, feedback, sweep, crush, **key):
    return dict(model=M["sophie"], knobs=[note, length(decay), k127(color), k127(metal), SOPHIE_M.index(model),
                                          k127(feedback), max(0, min(127, round(64 + sweep * 0.63))), k127(crush)], **key)


CLANG_M = ["fuse", "boom", "pipe", "shard"]


def clang(model, note, decay, color, metal, sweep=0, feedback=0, fold=0, **key):
    return dict(model=M["clang"], knobs=[note, length(decay), color, metal, CLANG_M.index(model), 64 + sweep, feedback,
                                         fold], **key)


def n9(model, *knobs, **key):
    return dict(model=M[model], knobs=list(knobs), **key)


SMP = dict(kick909=0, snare909=1, hat909=2, clap909=3)


def smp(sample, pitch=64, **key):
    return dict(model=M["sample"], knobs=[SMP[sample], pitch, 0, 0], **key)


def hat(k, **key):
    return dict(k, mode=PM_CHOKE1, **key)


# 10 hard-hitting modern factory kits (Nylon kept as kit #1 for backup/preset compatibility)
KITS = [
    ("Nylon", [                                   # Hard-hitting studio all-rounder: tight punch kick + cracking snare
        x("xkick", 36, 42, 54, 84, 14, 14, drive=62, db=1),
        x("xsnare", 54, 30, 92, 92, 74, 16, drive=48, db=9),
        hat(x("xhat", 84, 5, 86, 22, 96, 12, drive=28), db=12, pan=56),
        hat(x("xhat", 78, 32, 56, 22, 96, 12, drive=24), db=6, pan=72),
        x("xclap", tone=82, decay=28, drive=48, db=11),
        x("xtom", 43, 34, 76, 34, 10, 12, drive=38, db=2, pan=50),
        x("xtom", 55, 28, 76, 34, 10, 12, drive=38, db=3, pan=78),
        x("xrim", 66, 14, 82, 24, 10, drive=38, db=4, pan=80),
        x("xnoise", tone=96, decay=8, drive=30, db=3, pan=44),
        x("xfm", 62, 24, 58, 22, 0, 48, drive=36, db=0, pan=40),
        x("xfm", 78, 16, 76, 22, 10, 34, drive=34, db=1, pan=84),
    ]),
    ("Trap 808", [                                # Modern dark trap / rage kit: chest-punch kick, razor snare, rolling hats
        x("xkick", 35, 36, 62, 96, 16, 12, drive=74, db=2),
        x("xsnare", 58, 28, 96, 94, 84, 14, drive=60, db=10),
        hat(x("xhat", 88, 3, 94, 24, 98, 12, drive=32), db=12, pan=58),
        hat(x("xhat", 82, 28, 72, 24, 98, 12, drive=28), db=6, pan=72),
        x("xclap", tone=86, decay=32, drive=56, db=12),
        x("xtom", 38, 48, 56, 64, 8, 22, drive=48, db=1, pan=50),
        x("xtom", 50, 38, 66, 52, 8, 22, drive=44, db=2, pan=78),
        x("xrim", 74, 10, 90, 26, 12, drive=46, db=5, pan=82),
        x("xnoise", tone=100, decay=6, drive=36, db=3, pan=44),
        x("xhat", 92, 58, 82, 22, 96, 16, drive=28, db=0, pan=38),
        clang("fuse", 52, 0.22, 54, 72, -36, 36, 76, db=-1, pan=86),
    ]),
    ("Neuro DnB", [                               # 174 BPM DnB / neurofunk: snappy high-tuned kick & break snare
        x("xkick", 40, 26, 68, 92, 18, 16, drive=68, db=2),
        x("xsnare", 60, 24, 96, 96, 86, 26, drive=64, db=10),
        hat(x("xhat", 86, 4, 92, 22, 96, 16, drive=32), db=12, pan=56),
        hat(x("xhat", 80, 26, 74, 22, 96, 18, drive=30), db=6, pan=72),
        sophie("shard", 42, 0.16, 68, 84, 24, 24, 24, db=1),          # crisp layered ghost/crack snare
        x("xtom", 46, 26, 78, 42, 10, 18, drive=42, db=2, pan=50),
        x("xtom", 56, 22, 78, 42, 10, 18, drive=42, db=3, pan=78),
        x("xrim", 76, 9, 92, 24, 14, drive=46, db=5, pan=82),
        x("xnoise", tone=98, decay=5, drive=38, db=4, pan=44),
        clang("shard", 48, 0.16, 118, 124, -8, 64, 48, db=2, pan=40),
        x("xfm", 66, 18, 72, 28, 12, 62, drive=44, db=1, pan=86),
    ]),
    ("Club 909", [                                # Pounding peak-time warehouse 909 circuits + cymbals
        n9("kick909", 44, 76, 42, 54, 14, 48, 12, db=1),
        n9("snare909", 66, 38, 86, 78, 52, 8, db=8),
        hat(n9("ch909", 64, 78, 18, 0), db=7, pan=56),
        hat(n9("oh909", 64, 92, 18, 0), db=10, pan=72),
        n9("clap909", 68, 60, 48, 8, db=12),
        n9("tom909", 66, 96, 32, 0, 52, 6, db=0, pan=50),
        n9("tom909", 54, 90, 32, 2, 52, 6, db=0, pan=78),
        n9("tom909", 72, 86, 32, 1, 52, 6, db=2, pan=82),
        x("xnoise", tone=96, decay=7, drive=34, db=4, pan=44),
        n9("ride909", 64, 86, 14, 0, db=1, pan=40),
        n9("rim909", 66, 44, 8, db=3, pan=86),
    ]),
    ("Glitch IDM", [                              # Razor folded/crushed Sophie & digisophie hyperpop/IDM micro-kit
        sophie("kick", 33, 0.28, 36, 14, 12, 86, 26, db=0),
        clang("shard", 42, 0.15, 112, 126, 22, 52, 64, db=9),
        hat(clang("shard", 48, 0.025, 127, 127, 0, 96, 24), db=8, pan=56),
        hat(clang("shard", 46, 0.22, 124, 127, -4, 92, 32), db=-1, pan=72),
        sophie("split", 44, 0.16, 64, 52, 46, 34, 48, db=1),
        clang("boom", 44, 0.30, 44, 62, 42, 24, 56, db=3, pan=50),
        clang("boom", 52, 0.22, 48, 66, 42, 24, 56, db=4, pan=78),
        sophie("shard", 39, 0.08, 86, 84, 40, 18, 76, db=-1, pan=80),
        clang("shard", 47, 0.08, 127, 127, 0, 124, 84, db=-4, pan=44),
        clang("pipe", 58, 0.28, 84, 92, -6, 34, 56, db=0, pan=40),
        clang("fuse", 54, 0.14, 72, 96, -24, 48, 88, db=1, pan=84),
    ]),
    ("Metal Punch", [                             # Clicky double-kick attack, explosive snare, crisp cymbals, deep toms
        x("xkick", 39, 24, 78, 96, 28, 18, drive=72, db=2),
        x("xsnare", 55, 32, 92, 86, 88, 22, drive=68, db=10),
        hat(x("xhat", 84, 7, 94, 22, 98, 24, drive=34), db=12, pan=58),
        hat(x("xhat", 78, 36, 76, 22, 98, 26, drive=34), db=7, pan=72),
        sophie("shard", 39, 0.22, 58, 82, 22, 30, 18, db=1),          # layered rimshot/room crack
        x("xtom", 42, 40, 74, 44, 14, 14, drive=48, db=2, pan=48),
        x("xtom", 52, 34, 76, 44, 14, 14, drive=48, db=3, pan=80),
        x("xrim", 74, 10, 88, 24, 12, drive=44, db=5, pan=82),
        x("xnoise", tone=92, decay=9, drive=32, db=3, pan=44),
        x("xhat", 96, 48, 94, 22, 96, 34, drive=30, db=2, pan=38),    # bright metal ride
        x("xhat", 89, 76, 84, 22, 96, 20, drive=36, db=3, pan=86),    # explosive crash
    ]),
    ("Rage Synth", [                              # Overdriven industrial/hyperpop heavy synthetic percussion
        sophie("kick", 32, 0.42, 34, 18, 18, 94, 34, db=0),
        sophie("stack", 44, 0.24, 58, 64, 52, 44, 62, db=1),
        hat(sophie("shard", 46, 0.045, 86, 68, 42, 0, 62), db=-3, pan=56),
        hat(sophie("shard", 48, 0.30, 86, 76, 58, -4, 48), db=-7, pan=72),
        clang("pipe", 41, 0.20, 114, 118, -5, 58, 72, db=6),
        sophie("boom", 43, 0.36, 26, 24, 18, 88, 18, db=-3, pan=50),
        sophie("boom", 50, 0.32, 26, 24, 18, 88, 18, db=-3, pan=78),
        clang("boom", 55, 0.18, 46, 56, 26, 18, 56, db=3, pan=80),
        clang("shard", 47, 0.08, 127, 127, 0, 92, 72, db=-2, pan=44),
        sophie("pipe", 50, 0.28, 56, 62, 18, 0, 26, db=-4, pan=40),
        clang("fuse", 50, 0.14, 64, 80, 24, 22, 68, db=2, pan=84),
    ]),
    ("Acid House", [                              # Sampled 909 punch + driven analog claps & crisp house percussion
        smp("kick909", db=5),
        smp("snare909", db=10),
        hat(smp("hat909", decay=58), db=8, pan=56),
        hat(smp("hat909"), db=10, pan=72),
        smp("clap909", db=13),
        sophie("fuse", 45, 0.36, 40, 52, 22, 54, 12, db=-4, pan=50),
        sophie("fuse", 52, 0.26, 56, 62, 28, 42, 16, db=-3, pan=78),
        x("xrim", 68, 12, 86, 22, 10, drive=42, db=5, pan=82),
        x("xnoise", tone=100, decay=7, drive=34, db=4, pan=46),
        x("xhat", 92, 62, 80, 22, 94, 14, drive=26, db=0, pan=40),
        x("xfm", 78, 14, 78, 22, 10, 36, drive=38, db=2, pan=86),
    ]),
    ("Lofi Dust", [                               # Deep warm boom + crunchy vinyl snare + tight brushed hats
        x("xkick", 34, 52, 34, 58, 12, 8, drive=46, db=0),
        x("xsnare", 49, 32, 62, 42, 52, 18, drive=44, db=8),
        hat(x("xhat", 78, 6, 52, 22, 92, 12, drive=26), db=11, pan=58),
        hat(x("xhat", 74, 30, 38, 22, 92, 12, drive=24), db=5, pan=70),
        smp("clap909", db=12),
        x("xtom", 43, 38, 56, 34, 6, 12, drive=34, db=1, pan=48),
        x("xtom", 52, 36, 56, 34, 6, 12, drive=34, db=1, pan=80),
        x("xrim", 67, 13, 82, 22, 10, drive=36, db=3, pan=82),
        x("xnoise", tone=74, decay=11, drive=28, db=2, pan=44),
        sophie("pipe", 52, 0.42, 36, 34, 12, 0, 12, db=-6, pan=40),
        sophie("boom", 46, 0.16, 36, 30, 8, 22, 14, db=-7, pan=84),
    ]),
    ("Electro 808", [                             # Booming Detroit 808 kick, snappy 808 snare, cowbell, laser zap
        x("xkick", 32, 68, 38, 52, 12, 12, drive=52, db=0),
        x("xsnare", 52, 28, 72, 44, 64, 72, drive=50, db=9),
        hat(x("xhat", 84, 4, 92, 22, 94, 14, drive=30), db=13, pan=56),
        hat(x("xhat", 82, 24, 90, 22, 94, 14, drive=28), db=9, pan=72),
        x("xclap", tone=82, decay=28, drive=50, db=12),
        x("xtom", 43, 38, 78, 62, 6, 62, drive=42, db=1, pan=48),
        x("xtom", 50, 34, 78, 62, 6, 62, drive=42, db=2, pan=80),
        x("xrim", 72, 12, 80, 58, 12, drive=44, db=5, pan=82),
        x("xnoise", tone=100, decay=4, drive=54, db=6, pan=44),
        clang("fuse", 50, 0.28, 46, 76, -42, 42, 100, db=-1, pan=40), # electro laser zap
        x("xfm", 79, 16, 80, 24, 10, 38, drive=42, db=1, pan=86),     # crisp cowbell/bell
    ]),
]
assert all(len(keys) == 11 and len(name) <= 11 for name, keys in KITS)


def vol(db):                                                           # drumline.c volume_lin: 76 = 0 dB
    return max(1, min(127, round(76 + db * (75 / 30) if db < 0 else 76 + db * (51 / 20))))


def key_bytes(k):
    knobs = (k["knobs"] + [0] * 8)[:8]
    return [k["model"], *knobs, vol(k.get("db", 0)), k.get("pan", 64), k.get("mode", PM_ONESHOT), k.get("decay", 127)]


def header():
    out = ["/* SPDX-License-Identifier: MPL-2.0 */",
           "/* generated by tools/gen_kits.py: the factory kits after SoundPlant (app/ui.c kit_factory) */",
           f"#define NGKITS {len(KITS)}",
           "static const char *const GKIT_NAME[NGKITS] = {" + ", ".join(f'"{n}"' for n, _ in KITS) + "};",
           "/* each key: the model, its knobs 1..8, volume, pan, play mode, the key's decay (127: off, the model's own) */",
           "static const uint8_t GKIT[NGKITS][11][13] = {"]
    for name, keys in KITS:
        out.append(f"    {{   /* {name} */")
        out += ["        {" + ", ".join(map(str, key_bytes(k))) + "}," for k in keys]
        out.append("    },")
    out.append("};")
    return "\n".join(out) + "\n"


def xy(name):
    keys = dict(KITS)[name]
    lines = []
    for i, k in enumerate(keys, 1):
        b = key_bytes(k)
        lines.append(f"knob 1 d{i}.model {b[0]}")
        lines += [f"knob 1 d{i}.k{j + 1} {v}" for j, v in enumerate(b[1:9])]
        lines += [f"knob 1 d{i}.volume {b[9]}", f"knob 1 d{i}.pan {b[10]}", f"knob 1 d{i}.mode {b[11]}",
                  f"knob 1 d{i}.decay {b[12]}"]
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    if sys.argv[1:2] == ["--xy"]:
        sys.stdout.write(xy(sys.argv[2]))
    elif sys.argv[1:2] == ["--names"]:
        print("\n".join(n for n, _ in KITS))
    else:
        open(sys.argv[1], "w").write(header())
