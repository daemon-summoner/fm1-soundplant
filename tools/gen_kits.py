#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""SoundPlant's 12 genre-matched factory drum kits (app/ui.c kit_factory).
  tools/gen_kits.py OUT.h           (run by the build: app/fm1.toml gen; the host tests run it too)
  tools/gen_kits.py --xy NAME       a kit as the host simulator's knob lines (track 1), for renders and checks
  tools/gen_kits.py --names         the kits' names, in order

The 11 keys follow SoundPlant's unified drum layout:
  1 kick, 2 snare, 3 closed hat, 4 open hat (choke 1), 5 clap, 6 low tom, 7 high tom,
  8 perc/rim/conga, 9 shaker/noise, 10 cymbal/ride/pluck, 11 bell/FM/zap.
Curated across all 9 core genres: House, DnB, Lo-Fi Hip Hop, Trap, Synthwave, IDM/Ambient,
Atmospheric, Hyperpop, and Chiptunes (plus studio Nylon, Club 909, and Electro 808)."""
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


# 12 genre-matched factory kits (Nylon kept as kit #1 for backup/preset compatibility)
KITS = [
    ("Nylon", [                                   # 0: Studio all-rounder: tight punch kick + cracking snare
        x("xkick", 36, 42, 54, 84, 14, 14, drive=62, db=1),
        x("xsnare", 54, 30, 88, 90, 72, 16, drive=44, db=5),
        hat(x("xhat", 84, 5, 80, 22, 94, 12, drive=22), db=6, pan=56),
        hat(x("xhat", 78, 28, 52, 22, 94, 12, drive=18), db=1, pan=72),
        x("xclap", tone=82, decay=28, drive=44, db=6),
        x("xtom", 43, 34, 76, 34, 10, 12, drive=38, db=2, pan=50),
        x("xtom", 55, 28, 76, 34, 10, 12, drive=38, db=3, pan=78),
        x("xrim", 66, 14, 82, 24, 10, drive=38, db=4, pan=80),
        x("xnoise", tone=96, decay=8, drive=30, db=3, pan=44),
        x("xfm", 62, 24, 58, 22, 0, 48, drive=36, db=0, pan=40),
        x("xfm", 78, 16, 76, 22, 10, 34, drive=34, db=1, pan=84),
    ]),
    ("House 909", [                               # 1: Deep/melodic house 909 circuits, crisp open hat, shaker & ride
        n9("kick909", 46, 72, 46, 58, 14, 42, 10, db=2),
        n9("snare909", 64, 34, 76, 68, 44, 5, db=4),
        hat(n9("ch909", 64, 72, 16, 0), db=3, pan=56),
        hat(n9("oh909", 64, 84, 16, 0), db=4, pan=72),
        n9("clap909", 68, 56, 46, 5, db=5),
        n9("tom909", 64, 86, 30, 0, 44, 6, db=0, pan=50),
        n9("tom909", 54, 80, 30, 2, 44, 6, db=0, pan=78),
        n9("rim909", 66, 42, 6, db=4, pan=80),
        x("xnoise", tone=92, decay=7, drive=22, db=1, pan=44),
        n9("ride909", 64, 82, 14, 0, db=1, pan=40),
        x("xfm", 76, 14, 78, 22, 10, 34, drive=32, db=1, pan=86),
    ]),
    ("DnB Break", [                               # 2: 172 BPM DnB: snappy high-tuned kick, cracking snare & ghost shard
        x("xkick", 40, 26, 68, 92, 18, 16, drive=68, db=2),
        x("xsnare", 60, 24, 92, 92, 82, 24, drive=56, db=6),
        hat(x("xhat", 86, 4, 86, 22, 94, 16, drive=24), db=6, pan=56),
        hat(x("xhat", 80, 24, 68, 22, 94, 18, drive=22), db=1, pan=72),
        sophie("shard", 42, 0.16, 68, 84, 24, 24, 24, db=1),
        x("xtom", 46, 26, 78, 42, 10, 18, drive=42, db=2, pan=50),
        x("xtom", 56, 22, 78, 42, 10, 18, drive=42, db=3, pan=78),
        x("xrim", 76, 9, 92, 24, 14, drive=46, db=5, pan=82),
        x("xnoise", tone=92, decay=5, drive=30, db=1, pan=44),
        n9("ride909", 68, 74, 16, 0, db=1, pan=40),
        x("xfm", 66, 18, 72, 28, 12, 62, drive=44, db=1, pan=86),
    ]),
    ("Lofi Dust", [                               # 3: Warm boom-bap thump + muffled dusty snare + brushed hats
        x("xkick", 34, 52, 34, 58, 12, 8, drive=44, db=0),
        x("xsnare", 49, 32, 58, 42, 50, 18, drive=38, db=5),
        hat(x("xhat", 78, 6, 46, 22, 88, 12, drive=18), db=5, pan=58),
        hat(x("xhat", 74, 26, 34, 22, 88, 12, drive=16), db=0, pan=70),
        x("xclap", tone=62, decay=24, drive=32, db=6),
        x("xtom", 43, 38, 54, 34, 6, 12, drive=32, db=1, pan=48),
        x("xtom", 52, 36, 54, 34, 6, 12, drive=32, db=1, pan=80),
        x("xrim", 66, 13, 76, 22, 10, drive=34, db=4, pan=82),
        x("xnoise", tone=72, decay=11, drive=26, db=2, pan=44),
        sophie("pipe", 52, 0.40, 34, 32, 12, 0, 12, db=-6, pan=40),
        sophie("boom", 46, 0.16, 34, 28, 8, 22, 14, db=-7, pan=84),
    ]),
    ("Trap 808", [                                # 4: Modern dark trap: chest-punch kick, razor snare, rolling hats
        x("xkick", 35, 36, 62, 96, 16, 12, drive=74, db=2),
        x("xsnare", 58, 28, 90, 90, 80, 14, drive=54, db=6),
        hat(x("xhat", 88, 3, 88, 24, 94, 12, drive=24), db=6, pan=58),
        hat(x("xhat", 82, 24, 66, 24, 94, 12, drive=20), db=1, pan=72),
        x("xclap", tone=86, decay=32, drive=48, db=6),
        x("xtom", 38, 48, 56, 64, 8, 22, drive=48, db=1, pan=50),
        x("xtom", 50, 38, 66, 52, 8, 22, drive=44, db=2, pan=78),
        x("xrim", 74, 10, 90, 26, 12, drive=46, db=5, pan=82),
        x("xnoise", tone=100, decay=6, drive=36, db=3, pan=44),
        x("xhat", 92, 58, 82, 22, 96, 16, drive=28, db=0, pan=38),
        clang("fuse", 52, 0.22, 54, 72, -36, 36, 76, db=-1, pan=86),
    ]),
    ("Synthwave", [                               # 5: 80s Linn/gated stadium kick, huge snare, punchy gated toms
        x("xkick", 37, 46, 64, 86, 20, 14, drive=58, db=2),
        x("xsnare", 52, 44, 82, 64, 86, 18, drive=48, db=6),
        hat(n9("ch909", 68, 68, 14, 0), db=3, pan=56),
        hat(n9("oh909", 68, 82, 14, 0), db=4, pan=72),
        x("xclap", tone=78, decay=38, drive=46, db=6),
        x("xtom", 40, 50, 74, 52, 16, 16, drive=44, db=3, pan=48),
        x("xtom", 50, 44, 78, 50, 16, 16, drive=44, db=3, pan=80),
        n9("rim909", 62, 50, 10, db=4, pan=82),
        x("xnoise", tone=88, decay=10, drive=32, db=3, pan=44),
        n9("crash909", 64, 88, 12, 0, db=1, pan=38),
        x("xfm", 80, 16, 82, 22, 10, 42, drive=38, db=2, pan=86),
    ]),
    ("Glitch IDM", [                              # 6: Razor folded/crushed Sophie & clang micro-percussion IDM kit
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
    ("Atmo Perc", [                               # 7: Deep organic pulse kick, soft wood/rim, delicate brushed perc
        x("xkick", 32, 62, 28, 44, 8, 6, drive=30, db=0),
        x("xrim", 60, 18, 68, 20, 12, drive=28, db=6, pan=58),
        hat(x("xhat", 76, 8, 42, 18, 84, 10, drive=14), db=3, pan=54),
        hat(x("xhat", 72, 34, 32, 18, 84, 10, drive=14), db=-1, pan=74),
        sophie("pipe", 48, 0.26, 40, 36, 14, 8, 8, db=-3, pan=68),
        sophie("boom", 41, 0.42, 30, 26, 10, 30, 8, db=-3, pan=46),
        sophie("boom", 50, 0.34, 34, 30, 10, 26, 8, db=-3, pan=82),
        x("xrim", 70, 12, 74, 18, 8, drive=26, db=4, pan=80),
        x("xnoise", tone=66, decay=18, drive=20, db=2, pan=42),
        sophie("pipe", 60, 0.54, 48, 56, 24, 0, 6, db=-4, pan=38),
        x("xfm", 72, 32, 64, 16, 6, 26, drive=20, db=0, pan=86),
    ]),
    ("Hyperpop", [                                # 8: Overdriven hyperpop synthetic kick, razor snare, metallic clangs
        sophie("kick", 32, 0.38, 34, 18, 18, 94, 34, db=1),
        sophie("stack", 44, 0.22, 62, 68, 52, 44, 62, db=2),
        hat(sophie("shard", 46, 0.04, 88, 70, 42, 0, 60), db=-2, pan=56),
        hat(sophie("shard", 48, 0.28, 88, 78, 58, -4, 48), db=-6, pan=72),
        clang("pipe", 41, 0.20, 114, 118, -5, 58, 72, db=7),
        sophie("boom", 43, 0.34, 28, 26, 18, 88, 18, db=-2, pan=50),
        sophie("boom", 52, 0.28, 28, 26, 18, 88, 18, db=-2, pan=78),
        clang("boom", 56, 0.16, 48, 60, 26, 18, 56, db=4, pan=80),
        clang("shard", 47, 0.07, 127, 127, 0, 92, 72, db=-2, pan=44),
        clang("fuse", 54, 0.18, 72, 86, -34, 32, 82, db=2, pan=40),
        clang("fuse", 62, 0.14, 78, 92, 28, 26, 76, db=3, pan=84),
    ]),
    ("8-Bit Chip", [                              # 9: Authentic NES/Game Boy crushed pulse kick, LFSR noise snare/hats
        sophie("kick", 38, 0.16, 28, 10, 10, 96, 86, db=1),
        sophie("split", 46, 0.14, 72, 48, 36, 24, 96, db=2),
        hat(sophie("shard", 52, 0.03, 96, 62, 34, 0, 108), db=0, pan=56),
        hat(sophie("shard", 50, 0.18, 94, 62, 38, -2, 104), db=-4, pan=72),
        x("xnoise", tone=86, decay=18, drive=68, db=8),
        sophie("boom", 44, 0.18, 30, 14, 12, 72, 88, db=0, pan=48),
        sophie("boom", 54, 0.16, 30, 14, 12, 72, 88, db=0, pan=80),
        x("xfm", 72, 8, 88, 18, 8, 28, drive=56, db=4, pan=82),
        x("xnoise", tone=100, decay=4, drive=62, db=5, pan=44),
        x("xfm", 84, 12, 92, 14, 0, 18, drive=44, db=2, pan=38),
        clang("fuse", 60, 0.12, 68, 76, 48, 18, 90, db=2, pan=86),
    ]),
    ("Club 909", [                                # 10: Peak-time warehouse 909 circuits + cymbals
        n9("kick909", 44, 76, 42, 54, 14, 48, 12, db=1),
        n9("snare909", 66, 36, 78, 74, 48, 6, db=4),
        hat(n9("ch909", 64, 74, 18, 0), db=3, pan=56),
        hat(n9("oh909", 64, 86, 18, 0), db=4, pan=72),
        n9("clap909", 68, 58, 48, 6, db=5),
        n9("tom909", 66, 96, 32, 0, 52, 6, db=0, pan=50),
        n9("tom909", 54, 90, 32, 2, 52, 6, db=0, pan=78),
        n9("tom909", 72, 86, 32, 1, 52, 6, db=2, pan=82),
        x("xnoise", tone=90, decay=7, drive=26, db=1, pan=44),
        n9("ride909", 64, 86, 14, 0, db=1, pan=40),
        n9("rim909", 66, 44, 8, db=3, pan=86),
    ]),
    ("Electro 808", [                             # 11: Booming Detroit 808 kick, snappy 808 snare, cowbell, laser zap
        x("xkick", 32, 68, 38, 52, 12, 12, drive=52, db=0),
        x("xsnare", 52, 28, 70, 44, 62, 68, drive=46, db=5),
        hat(x("xhat", 84, 4, 86, 22, 92, 14, drive=22), db=6, pan=56),
        hat(x("xhat", 82, 22, 82, 22, 92, 14, drive=20), db=3, pan=72),
        x("xclap", tone=82, decay=28, drive=44, db=6),
        x("xtom", 43, 38, 78, 62, 6, 62, drive=42, db=1, pan=48),
        x("xtom", 50, 34, 78, 62, 6, 62, drive=42, db=2, pan=80),
        x("xrim", 72, 12, 80, 58, 12, drive=44, db=5, pan=82),
        x("xnoise", tone=94, decay=4, drive=44, db=2, pan=44),
        clang("fuse", 50, 0.28, 46, 76, -42, 42, 100, db=-1, pan=40),
        x("xfm", 79, 16, 80, 24, 10, 38, drive=42, db=1, pan=86),
    ]),
    ("Deep House", [                              # 12: Warm round sub-kick, dusty rim, muted silky hats & shaker
        n9("kick909", 40, 78, 36, 50, 10, 34, 8, db=2),
        n9("snare909", 58, 30, 66, 60, 40, 4, db=3),
        hat(n9("ch909", 60, 64, 14, 0), db=2, pan=56),
        hat(n9("oh909", 60, 78, 14, 0), db=3, pan=72),
        n9("clap909", 64, 52, 42, 4, db=4),
        x("xtom", 40, 40, 56, 30, 8, 10, drive=28, db=1, pan=50),
        x("xtom", 52, 34, 60, 30, 8, 10, drive=28, db=1, pan=78),
        n9("rim909", 64, 48, 6, db=4, pan=82),
        x("xnoise", tone=84, decay=8, drive=20, db=1, pan=44),
        n9("ride909", 60, 76, 12, 0, db=0, pan=40),
        x("xfm", 70, 20, 64, 18, 8, 30, drive=26, db=0, pan=86),
    ]),
    ("UK Garage", [                               # 13: Tight 2-step skippy kick, crisp wood rim, swung hats
        x("xkick", 39, 28, 64, 86, 14, 14, drive=56, db=2),
        x("xsnare", 58, 22, 86, 88, 72, 22, drive=48, db=5),
        hat(x("xhat", 86, 4, 84, 22, 92, 14, drive=22), db=5, pan=58),
        hat(x("xhat", 82, 22, 66, 22, 92, 14, drive=20), db=1, pan=70),
        x("xclap", tone=84, decay=22, drive=44, db=5),
        x("xtom", 44, 28, 72, 36, 8, 14, drive=34, db=1, pan=50),
        x("xtom", 56, 24, 74, 36, 8, 14, drive=34, db=2, pan=78),
        x("xrim", 74, 10, 88, 24, 10, drive=40, db=5, pan=82),
        x("xnoise", tone=92, decay=6, drive=24, db=1, pan=44),
        x("xfm", 68, 18, 74, 22, 6, 44, drive=34, db=1, pan=40),
        x("xfm", 80, 12, 82, 18, 8, 36, drive=32, db=1, pan=86),
    ]),
    ("Drill 808", [                               # 14: Punchy dry UK drill kick, razor counter-snare & metallic hats
        x("xkick", 37, 26, 68, 96, 16, 12, drive=72, db=2),
        x("xsnare", 62, 20, 94, 96, 84, 18, drive=58, db=6),
        hat(x("xhat", 90, 3, 92, 26, 94, 16, drive=26), db=6, pan=58),
        hat(x("xhat", 84, 20, 72, 26, 94, 16, drive=22), db=1, pan=72),
        x("xclap", tone=88, decay=24, drive=52, db=6),
        x("xtom", 38, 38, 60, 58, 8, 20, drive=44, db=1, pan=50),
        x("xtom", 50, 30, 68, 50, 8, 20, drive=40, db=2, pan=78),
        x("xrim", 78, 8, 94, 28, 12, drive=48, db=5, pan=82),
        x("xnoise", tone=98, decay=5, drive=32, db=1, pan=44),
        clang("shard", 50, 0.10, 110, 118, 0, 72, 36, db=-2, pan=38),
        clang("fuse", 54, 0.16, 62, 80, -30, 36, 70, db=-1, pan=86),
    ]),
    ("Boom Bap", [                                # 15: Gritty 90s MPC punch kick, dusty crack snare, warm ride
        x("xkick", 35, 44, 44, 72, 16, 10, drive=56, db=1),
        x("xsnare", 51, 34, 72, 62, 68, 16, drive=52, db=6),
        hat(x("xhat", 80, 5, 58, 20, 88, 12, drive=22), db=5, pan=58),
        hat(x("xhat", 76, 26, 44, 20, 88, 12, drive=20), db=0, pan=70),
        x("xclap", tone=70, decay=26, drive=42, db=5),
        x("xtom", 42, 36, 58, 32, 8, 12, drive=34, db=1, pan=48),
        x("xtom", 52, 32, 60, 32, 8, 12, drive=34, db=2, pan=80),
        x("xrim", 68, 12, 78, 22, 10, drive=38, db=4, pan=82),
        x("xnoise", tone=78, decay=9, drive=24, db=1, pan=44),
        n9("ride909", 58, 72, 12, 0, db=0, pan=40),
        x("xfm", 62, 22, 58, 18, 6, 36, drive=32, db=0, pan=84),
    ]),
    ("Acid 909", [                                # 16: Overdriven warehouse 909 kick+snare + resonant acid zap
        n9("kick909", 48, 82, 54, 68, 18, 64, 18, db=2),
        n9("snare909", 68, 38, 84, 78, 54, 10, db=4),
        hat(n9("ch909", 66, 74, 20, 0), db=3, pan=56),
        hat(n9("oh909", 66, 88, 20, 0), db=4, pan=72),
        n9("clap909", 70, 62, 52, 10, db=5),
        n9("tom909", 62, 92, 36, 0, 56, 10, db=1, pan=50),
        n9("tom909", 52, 86, 36, 2, 56, 10, db=1, pan=78),
        n9("rim909", 68, 48, 12, db=4, pan=82),
        x("xnoise", tone=94, decay=8, drive=34, db=1, pan=44),
        n9("ride909", 66, 84, 16, 0, db=1, pan=40),
        clang("fuse", 56, 0.18, 66, 86, -42, 48, 88, db=1, pan=86),
    ]),
    ("Industrial", [                              # 17: Crushed anvil metallic perc, brutal distorted kick & shard
        sophie("kick", 30, 0.42, 42, 24, 24, 92, 44, db=2),
        clang("shard", 40, 0.20, 118, 126, 26, 58, 78, db=6),
        hat(clang("shard", 46, 0.03, 124, 126, 0, 92, 44), db=4, pan=56),
        hat(clang("shard", 44, 0.24, 120, 126, -6, 88, 52), db=-2, pan=72),
        clang("pipe", 38, 0.24, 116, 122, -8, 64, 82, db=6),
        sophie("boom", 38, 0.36, 36, 34, 22, 82, 38, db=0, pan=48),
        sophie("boom", 48, 0.30, 38, 36, 22, 82, 38, db=0, pan=80),
        clang("boom", 54, 0.18, 54, 68, 30, 26, 72, db=4, pan=82),
        clang("shard", 45, 0.09, 126, 126, 0, 114, 86, db=-3, pan=44),
        clang("pipe", 56, 0.34, 92, 98, -10, 44, 70, db=1, pan=40),
        clang("fuse", 52, 0.20, 78, 98, -28, 54, 92, db=2, pan=86),
    ]),
    ("Liquid DnB", [                              # 18: Clean fast acoustic-feel DnB break, crisp ghost rim & ride
        x("xkick", 42, 24, 62, 84, 14, 14, drive=52, db=2),
        x("xsnare", 62, 22, 86, 84, 78, 22, drive=48, db=5),
        hat(n9("ch909", 68, 66, 14, 0), db=3, pan=56),
        hat(n9("oh909", 68, 76, 14, 0), db=3, pan=72),
        x("xclap", tone=80, decay=20, drive=40, db=4),
        x("xtom", 46, 24, 74, 38, 8, 16, drive=34, db=1, pan=50),
        x("xtom", 58, 20, 74, 38, 8, 16, drive=34, db=2, pan=78),
        x("xrim", 76, 8, 88, 22, 12, drive=38, db=5, pan=82),
        x("xnoise", tone=90, decay=5, drive=24, db=1, pan=44),
        n9("ride909", 70, 78, 14, 0, db=1, pan=40),
        x("xfm", 72, 16, 76, 22, 8, 42, drive=30, db=0, pan=86),
    ]),
    ("Ambient Dub", [                             # 19: Deep heartbeat sub-kick, dub rim, resonant chimes & brush
        x("xkick", 30, 70, 26, 40, 6, 4, drive=28, db=1),
        x("xrim", 58, 16, 66, 18, 10, drive=26, db=4, pan=60),
        hat(x("xhat", 74, 8, 40, 16, 82, 10, drive=14), db=2, pan=54),
        hat(x("xhat", 70, 36, 30, 16, 82, 10, drive=14), db=-2, pan=74),
        n9("clap909", 60, 48, 36, 4, db=3),
        sophie("boom", 38, 0.46, 26, 22, 8, 26, 6, db=-2, pan=46),
        sophie("boom", 48, 0.38, 30, 26, 8, 22, 6, db=-2, pan=82),
        n9("rim909", 62, 46, 6, db=4, pan=80),
        x("xnoise", tone=62, decay=20, drive=18, db=0, pan=42),
        sophie("pipe", 58, 0.62, 46, 52, 20, 0, 4, db=-3, pan=38),
        x("xfm", 74, 38, 66, 14, 4, 24, drive=18, db=0, pan=86),
    ]),
    ("GameBoy DMG", [                             # 20: Raw crushed DMG-01 pulse kick, LFSR noise snare & blips
        sophie("kick", 40, 0.14, 26, 8, 8, 98, 98, db=1),
        sophie("split", 48, 0.12, 74, 44, 32, 20, 108, db=2),
        hat(sophie("shard", 54, 0.025, 98, 58, 30, 0, 116), db=-1, pan=56),
        hat(sophie("shard", 52, 0.16, 96, 58, 34, -2, 112), db=-5, pan=72),
        x("xnoise", tone=88, decay=14, drive=74, db=4),
        sophie("boom", 46, 0.15, 28, 12, 10, 76, 98, db=0, pan=48),
        sophie("boom", 56, 0.13, 28, 12, 10, 76, 98, db=0, pan=80),
        x("xfm", 76, 6, 92, 16, 6, 24, drive=62, db=3, pan=82),
        x("xnoise", tone=100, decay=3, drive=68, db=2, pan=44),
        x("xfm", 88, 10, 96, 12, 0, 16, drive=48, db=1, pan=38),
        clang("fuse", 64, 0.10, 70, 74, 52, 16, 98, db=1, pan=86),
    ]),
    ("Italo Disco", [                             # 21: 80s Simmons pitch-sweep toms, bright clap, cowbell & 707
        x("xkick", 38, 40, 62, 82, 16, 12, drive=52, db=2),
        x("xsnare", 54, 40, 84, 62, 84, 18, drive=48, db=5),
        hat(n9("ch909", 70, 66, 14, 0), db=3, pan=56),
        hat(n9("oh909", 70, 82, 14, 0), db=4, pan=72),
        x("xclap", tone=82, decay=34, drive=48, db=6),
        x("xtom", 42, 46, 82, 84, 14, 16, drive=42, db=3, pan=46),
        x("xtom", 54, 40, 84, 82, 14, 16, drive=42, db=3, pan=82),
        n9("rim909", 64, 48, 8, db=4, pan=80),
        x("xnoise", tone=90, decay=8, drive=28, db=1, pan=44),
        n9("crash909", 66, 86, 12, 0, db=1, pan=38),
        x("xfm", 78, 18, 84, 18, 8, 56, drive=38, db=2, pan=86),
    ]),
    ("Minimal", [                                 # 22: Micro-house clicky woodblock, tight sub kick & crisp clicks
        x("xkick", 36, 30, 52, 74, 8, 10, drive=46, db=2),
        x("xrim", 66, 10, 84, 24, 14, drive=36, db=5, pan=64),
        hat(x("xhat", 88, 3, 86, 18, 90, 12, drive=18), db=4, pan=56),
        hat(x("xhat", 84, 16, 68, 18, 90, 12, drive=16), db=0, pan=72),
        x("xclap", tone=86, decay=16, drive=36, db=4),
        x("xtom", 46, 22, 68, 30, 4, 12, drive=28, db=1, pan=50),
        x("xtom", 58, 18, 72, 30, 4, 12, drive=28, db=1, pan=78),
        x("xrim", 78, 7, 92, 20, 8, drive=34, db=4, pan=84),
        x("xnoise", tone=96, decay=4, drive=22, db=0, pan=44),
        x("xfm", 74, 10, 78, 16, 4, 32, drive=26, db=0, pan=40),
        x("xfm", 86, 8, 84, 14, 4, 24, drive=24, db=0, pan=86),
    ]),
    ("Jazz Brush", [                              # 23: Warm organic jazz kick, soft brush snare & shimmering ride
        x("xkick", 34, 48, 38, 52, 10, 6, drive=30, db=0),
        x("xnoise", tone=74, decay=26, drive=22, db=4, pan=60),
        hat(x("xhat", 76, 6, 48, 16, 86, 10, drive=14), db=3, pan=56),
        hat(x("xhat", 72, 26, 38, 16, 86, 10, drive=14), db=-1, pan=72),
        x("xrim", 64, 12, 72, 18, 10, drive=26, db=3, pan=66),
        x("xtom", 44, 36, 56, 28, 6, 10, drive=24, db=1, pan=48),
        x("xtom", 54, 32, 60, 28, 6, 10, drive=24, db=1, pan=80),
        x("xrim", 72, 9, 78, 18, 8, drive=24, db=3, pan=82),
        x("xnoise", tone=70, decay=14, drive=18, db=0, pan=44),
        n9("ride909", 62, 84, 12, 0, db=1, pan=40),
        x("xfm", 68, 26, 62, 14, 4, 22, drive=20, db=-1, pan=86),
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
