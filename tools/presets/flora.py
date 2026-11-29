# SPDX-License-Identifier: MPL-2.0
"""Ground-up boutique factory presets for SoundPlant's unified EG_FLORA synth engine.

Voiced for modern 2026 electronic, hip-hop, DnB, hyperpop, metal/emo, and cinematic production
on the Boutique v2 Master Bus:
- Zero thin/raw 80s buzz: sculpted filter envelopes, Gen 2 harmonic layers, expressive pitch bends,
  cab-darkened distortion, formant/autowah vocal leads, tape/univibe/juno/sampler polish.
- Aggressive, in-your-face drums/808s/growls/leads balanced against dark, low-cut, wide
  background pads so every layer occupies its own depth plane.
"""
from lib import P, smp

# ==============================================================================
# 1. HEAVY BASS & 808s (mono/legato, chest weight, expressive bend/glide)
# ==============================================================================
P("sub", "bass", "analog", 8, 10, 1, mode="mono", glide=0, bend=2, volume=126, amp=(0, 76, 120, 34), fenv=(0, 52, 16, 28),
  filter=("lp24", 62, 16, 78, 36), sub=108, sub_wave="sine", shaper=0, drift=0,
  genres=("trap", "dnb", "house", "techno"))
P("trap 808", "bass", "analog", 4, 0, 1, mode="legato", glide=24, bend=8, volume=127, amp=(0, 108, 56, 52), fenv=(0, 14, 0, 14),
  filter=("lp24", 58, 14, 86, 24), sub=96, sub_wave="sine", env_mod=116, env_dst="pitch", shaper=54,
  fx1=("drive", 54, 64, 76), genres=("trap", "hiphop", "rage"))
P("rage 808", "bass", "analog", 14, 0, 1, mode="legato", glide=20, bend=8, volume=126, amp=(0, 104, 62, 44), fenv=(0, 18, 0, 16),
  filter=("ladder", 60, 22, 92, 26), sub=104, sub_wave="sine", env_mod=116, env_dst="pitch", shaper=86,
  fx1=("rat", 82, 40, 94, 96), genres=("trap", "rage", "hyperpop", "metal"))
P("reese", "bass", "analog", 64, 70, 5, mode="legato", glide=28, bend=7, volume=122, amp=(0, 74, 122, 40), fenv=(6, 70, 44, 38),
  filter=("lp24", 60, 38, 94, 52), g2=("sub", 64, 68, 86), sub=84, sub_wave="sine", width=88, shaper=52, drift=26,
  lfo=("drift", 28, 72, "filter free", 0, 64), fx1=("drive", 48, 66, 68), fx2=("chorus", 34, 58, 54),
  genres=("dnb", "trap", "dubstep"))
P("neuro growl", "bass", "wavetable", 2, 54, 80, mode="legato", glide=22, bend=7, volume=122, amp=(0, 72, 120, 32),
  fenv=(0, 54, 22, 28), filter=("lp24", 64, 48, 106, 52), g2=("x-mod", 64, 72, 74), sub=94, sub_wave="sine",
  width=84, env_mod=118, env_dst="timbre", shaper=62, lfo=("drift", 38, 74, "synth free", 0, 64),
  fx1=("drive", 54, 72, 74), fx2=("autowah", 92, 84, 50, 94), genres=("dnb", "dubstep", "glitch"))
P("acid 303", "bass", "analog", 64, 0, 1, mode="legato", glide=22, bend=5, volume=120, amp=(0, 60, 72, 24), fenv=(0, 42, 0, 22),
  filter=("acid", 44, 88, 122, 44), shaper=40, env_mod=86, env_dst="shape", fx1=("drive", 52, 70, 72),
  genres=("acid", "techno", "house"))
P("acid rat", "bass", "analog", 92, 0, 1, mode="legato", glide=24, bend=5, volume=120, amp=(0, 58, 66, 22), fenv=(0, 38, 0, 20),
  filter=("acid", 42, 92, 122, 46), shaper=52, fx1=("rat", 72, 42, 90, 86), fx2=("autowah", 76, 68, 44, 62),
  genres=("acid", "techno", "electro"))
P("fm donk", "bass", "fm", 3, 76, 28, mode="mono", bend=5, volume=124, amp=(0, 50, 24, 22), fenv=(0, 36, 0, 18),
  filter=("lp24", 86, 22, 98, 52), sub=82, sub_wave="sine", env_mod=116, env_dst="timbre", shaper=32,
  fx1=("drive", 36, 74, 54), genres=("garage", "house", "dnb"))
P("fold bass", "bass", "analog", 22, 16, 1, mode="mono", glide=12, bend=7, volume=122, amp=(0, 62, 96, 28), fenv=(0, 46, 12, 26),
  filter=("ladder", 56, 44, 106, 48), shaper=104, env_mod=114, env_dst="shape", sub=88, sub_wave="sine",
  fx1=("drive", 44, 72, 62), genres=("electro", "techno", "glitch"))
P("moog punch", "bass", "analog", 64, 16, 2, mode="mono", glide=12, bend=4, volume=124, amp=(0, 58, 84, 24), fenv=(0, 40, 8, 22),
  filter=("ladder", 52, 40, 114, 48), g2=("sub", 52, 64, 68), sub=86, sub_wave="sine", shaper=36, drift=14,
  fx1=("tape", 38, 68, 70), genres=("house", "techno", "synthwave", "electro"))
P("dx7 slap", "bass", "fm", 3, 86, 40, mode="mono", bend=5, volume=120, amp=(0, 54, 32, 22), fenv=(0, 34, 0, 18),
  filter=("lp24", 96, 18, 96, 56), sub=68, sub_wave="sine", env_mod=118, env_dst="timbre", shaper=28,
  fx1=("chorus", 36, 52, 46), genres=("electro", "house", "garage"))
P("nes sub", "bass", "analog", 32, 0, 1, mode="mono", bend=5, volume=124, amp=(0, 64, 114, 18), fenv=(0, 44, 10, 16),
  filter=("lp24", 90, 16, 78, 48), g2=("chip", 64, 14, 110), sub=72, sub_wave="sine", shaper=28,
  fx1=("drive", 32, 70, 48), genres=("chiptune", "electro", "hyperpop"))

# ==============================================================================
# 2. POLISHED MODERN LEADS & SYNTHS (layered, sculpted, expressive bends, zero 80s buzz)
# ==============================================================================
P("rage saw", "lead", "analog", 64, 58, 5, bend=5, volume=110, amp=(2, 68, 116, 32), fenv=(0, 56, 68, 30),
  filter=("ladder", 80, 24, 98, 64), g2=("analog", 76, 64, 56), width=110, sub=48, shaper=44, drift=24, lowcut=30,
  fx1=("rat", 54, 44, 88, 64), sends=(18, 22), genres=("trap", "rage", "hyperpop"))
P("supersaw", "lead", "analog", 64, 58, 5, bend=7, volume=108, amp=(2, 70, 116, 38), fenv=(0, 60, 76, 36),
  filter=("lp24", 90, 18, 92, 64), g2=("analog", 76, 64, 48), width=116, sub=40, shaper=26, drift=20, lowcut=28,
  fx1=("juno", 2, 82, 64), fx2=("tilt", 64, 58, 48), sends=(20, 26), genres=("hyperpop", "trance", "house"))
P("hard sync", "lead", "analog", 64, 14, 1, mode="legato", glide=18, bend=7, volume=108, amp=(4, 72, 114, 34),
  fenv=(0, 54, 24, 30), filter=("lp24", 82, 26, 94, 64), g2=("x-mod", 71, 96, 68), env_mod=110, env_dst="gen 2",
  shaper=34, width=72, drift=18, lowcut=36, lfo=("wobble", 46, 70, 64, 80, 0),
  fx1=("tape", 48, 70, 82), fx2=("univibe", 42, 62, 48, 46), sends=(26, 26),
  genres=("electro", "ambient", "dnb", "synthwave"))
P("fold razor", "lead", "analog", 12, 14, 2, mode="legato", glide=16, bend=7, volume=106, amp=(0, 60, 88, 26),
  fenv=(0, 46, 14, 24), filter=("lp24", 78, 26, 94, 64), g2=("sub", 76, 64, 38), shaper=92, env_mod=106, env_dst="shape",
  width=78, lowcut=38, fx1=("tape", 42, 68, 74), fx2=("juno", 1, 80, 52), sends=(26, 24),
  genres=("trap", "glitch", "techno"))
P("wt shred", "lead", "wavetable", 4, 52, 64, mode="legato", glide=16, bend=8, volume=108, amp=(0, 66, 108, 32),
  fenv=(0, 52, 24, 28), filter=("lp24", 84, 28, 100, 64), g2=("x-mod", 76, 48, 42), width=82, lowcut=36,
  env_mod=114, env_dst="timbre", shaper=36, lfo=("drift", 42, 74, "synth free", 0, 64),
  fx1=("juno", 1, 86, 56), sends=(24, 24), genres=("dnb", "hyperpop", "glitch"))
P("fm blade", "lead", "fm", 4, 64, 54, mode="legato", glide=14, bend=7, volume=108, amp=(0, 62, 96, 28),
  fenv=(0, 48, 18, 26), filter=("lp24", 88, 24, 96, 64), env_mod=108, env_dst="timbre", shaper=36,
  width=76, lowcut=40, fx1=("univibe", 56, 68, 44, 52), fx2=("drive", 36, 70, 52), sends=(24, 22),
  genres=("dnb", "glitch", "electro"))
P("acid scream", "lead", "analog", 76, 14, 2, mode="legato", glide=22, bend=7, volume=106, amp=(0, 60, 88, 28),
  fenv=(0, 44, 10, 24), filter=("acid", 56, 74, 112, 64), g2=("sub", 52, 64, 52), shaper=44, lowcut=36,
  fx1=("drive", 52, 64, 72), fx2=("autowah", 72, 64, 48, 54), sends=(28, 20), genres=("acid", "techno", "dnb"))
P("glitch bit", "lead", "wavetable", 7, 46, 76, mode="legato", glide=12, bend=8, volume=108, amp=(0, 56, 82, 22),
  fenv=(0, 44, 14, 20), filter=("lp24", 92, 24, 98, 64), g2=("chip", 76, 36, 54), width=84, lowcut=40,
  env_mod=116, env_dst="timbre", fx1=("sampler", 42, 82, 64), fx2=("juno", 1, 88, 52), sends=(28, 20),
  genres=("hyperpop", "glitch", "chiptune"))
P("nes pulse", "lead", "analog", 104, 10, 1, mode="legato", glide=8, bend=7, volume=106, amp=(0, 56, 96, 18), fenv=(0, 42, 8, 16),
  filter=("lp24", 98, 16, 84, 64), g2=("chip", 64, 34, 82), sub=44, env_mod=82, env_dst="shape", lowcut=34,
  fx1=("tape", 34, 76, 62), fx2=("chorus", 34, 48, 42), sends=(18, 14), genres=("chiptune", "hyperpop", "electro"))
P("sid scream", "lead", "analog", 96, 20, 2, mode="legato", glide=12, bend=7, volume=106, amp=(0, 60, 98, 20),
  fenv=(0, 46, 16, 18), filter=("lp24", 92, 28, 92, 64), g2=("chip", 76, 48, 72), shaper=38, width=74, lowcut=36,
  fx1=("drive", 34, 76, 48), fx2=("juno", 1, 84, 48), sends=(22, 16), genres=("chiptune", "hyperpop", "glitch"))
P("brass wall", "brass", "analog", 66, 46, 5, bend=4, volume=110, amp=(10, 72, 108, 36), fenv=(12, 62, 46, 34),
  filter=("ladder", 68, 24, 106, 64), width=102, sub=54, drift=26, shaper=42, lowcut=24,
  fx1=("tape", 48, 66, 78), sends=(16, 26), genres=("trap", "rage", "ambient", "synthwave"))

# ==============================================================================
# 3. METALCORE / TRAP-METAL / EMO WEAPONS (808 djent chugs + talking vocal death lead!)
# ==============================================================================
P("power wall", "chord", "chord", 1, 64, 70, bend=4, volume=112, amp=(0, 64, 110, 22), fenv=(0, 44, 60, 20),
  filter=("lp24", 62, 20, 86, 54), sub=82, shaper=62, width=106, drift=18, lowcut=36,
  fx1=("rat", 78, 36, 92, 92), fx2=("tilt", 64, 52, 64), sends=(6, 14), genres=("metal", "punk", "alt"))
P("metal chug", "bass", "analog", 12, 0, 1, mode="mono", glide=6, bend=8, volume=126, amp=(0, 44, 54, 14), fenv=(0, 20, 0, 14),
  filter=("ladder", 58, 28, 94, 44), sub=114, sub_wave="sine", env_mod=116, env_dst="pitch", shaper=92,
  fx1=("rat", 92, 38, 96, 112), sends=(2, 8), genres=("metal", "punk", "trap"))
P("shred solo", "lead", "wavetable", 3, 56, 72, mode="legato", glide=14, bend=7, volume=112, amp=(0, 74, 112, 26),
  fenv=(0, 48, 32, 24), filter=("lp24", 78, 38, 96, 60), g2=("x-mod", 64, 88, 64), env_mod=118, env_dst="timbre",
  shaper=48, width=78, lowcut=36, lfo=("drift", 44, 72, "synth free", 0, 64),
  fx1=("rat", 86, 44, 94, 102), fx2=("autowah", 96, 86, 46, 98), sends=(22, 24), genres=("metal", "punk", "alt"))
P("emo sparkle", "pluck", "modal", 0, 92, 22, bend=4, volume=122, amp=(0, 90, 34, 58), fenv=(0, 74, 24, 52),
  filter=("lp12", 112, 12, 78, 64), width=86, drift=14, lowcut=36,
  fx1=("juno", 1, 92, 56), fx2=("tape", 28, 78, 52), sends=(24, 38), genres=("emo", "punk", "alt"))

# ==============================================================================
# 4. PUNCHY CHORDS, STABS & MODERN PLUCKS (clean midrange depth, zero mud)
# ==============================================================================
P("house chord", "chord", "chord", 3, 64, 62, bend=4, volume=108, amp=(2, 66, 54, 42), fenv=(0, 50, 14, 36),
  filter=("lp24", 66, 36, 102, 64), width=98, drift=22, lowcut=38,
  fx1=("juno", 1, 84, 58), fx2=("delay", 70, 48, 52, 52), sends=(22, 30), genres=("house", "garage", "techno"))
P("rave stab", "stab", "chord", 2, 64, 70, bend=4, volume=110, amp=(0, 46, 16, 26), fenv=(0, 40, 0, 24),
  filter=("lp24", 66, 52, 114, 64), g2=("noise", 76, 108, 22), width=94, shaper=44, lowcut=38,
  fx1=("drive", 40, 74, 56), sends=(24, 22), genres=("techno", "acid", "dnb", "house"))
P("dub stab", "stab", "chord", 17, 64, 76, bend=4, volume=110, amp=(0, 48, 18, 28), fenv=(0, 42, 0, 26),
  filter=("lp24", 58, 44, 110, 64), width=88, shaper=32, lowcut=42,
  fx1=("drive", 30, 72, 44), fx2=("delay", 104, 52, 46, 54), sends=(40, 26), genres=("house", "techno", "garage"))
P("trap pluck", "pluck", "modal", 2, 82, 26, bend=5, volume=114, amp=(0, 64, 0, 42), fenv=(0, 44, 0, 32),
  filter=("lp24", 82, 24, 100, 64), g2=("x-mod", 76, 28, 30), width=86, drift=18, lowcut=42,
  fx1=("tape", 44, 72, 74), fx2=("juno", 1, 84, 48), sends=(32, 32), genres=("trap", "rage", "glitch"))
P("cyber bell", "bell", "modal", 3, 74, 30, bend=4, volume=108, amp=(0, 82, 0, 58), fenv=(0, 60, 0, 48),
  filter=("lp24", 102, 18, 82, 64), g2=("x-mod", 71, 22, 30), width=94, drift=20, lowcut=46,
  fx1=("tape", 34, 72, 62), sends=(34, 48), genres=("trap", "dnb", "techno", "ambient"))
P("sid arp", "pluck", "analog", 106, 14, 1, bend=5, volume=106, amp=(0, 42, 12, 16), fenv=(0, 34, 0, 14),
  filter=("lp24", 96, 20, 88, 64), g2=("chip", 76, 42, 70), width=72, lowcut=42,
  fx1=("juno", 1, 86, 44), sends=(20, 14), genres=("chiptune", "hyperpop", "glitch"))
P("arp laser", "pluck", "analog", 64, 22, 3, bend=5, volume=108, amp=(0, 50, 0, 30), fenv=(0, 40, 0, 26),
  filter=("ladder", 58, 38, 110, 64), shaper=34, width=80, drift=14, lowcut=40,
  fx1=("tape", 32, 76, 58), sends=(32, 24), genres=("house", "techno", "electro"))
P("neo chord", "chord", "chord", 4, 68, 32, bend=4, volume=108, amp=(6, 78, 66, 50), fenv=(6, 68, 22, 46),
  filter=("lp12", 82, 16, 86, 64), width=96, drift=32, lowcut=36,
  fx1=("juno", 1, 86, 56), sends=(18, 34), genres=("garage", "house", "lofi"))
P("acid stab", "stab", "analog", 76, 30, 3, bend=5, volume=110, amp=(0, 44, 14, 24), fenv=(0, 38, 0, 22),
  filter=("acid", 60, 68, 114, 64), shaper=42, width=88, lowcut=40, fx1=("drive", 36, 74, 52),
  sends=(28, 20), genres=("acid", "techno", "electro"))
P("8bit bell", "bell", "fm", 6, 54, 80, bend=4, volume=108, amp=(0, 68, 0, 40), fenv=(0, 50, 0, 34),
  filter=("lp24", 104, 12, 78, 64), g2=("chip", 58, 96, 48), width=78, lowcut=48,
  fx1=("tape", 30, 74, 54), sends=(26, 32), genres=("chiptune", "hyperpop", "trap"))

# ==============================================================================
# 5. DISTINCTLY IN-THE-BACKGROUND PADS & ATMOSPHERE (lowcut, wide, lush, dark)
# ==============================================================================
P("dark bed", "pad", "analog", 70, 52, 5, volume=86, amp=(58, 92, 112, 84), fenv=(52, 90, 56, 80),
  filter=("ladder", 48, 22, 78, 64), g2=("analog", 76, 28, 40), width=118, drift=36, lowcut=50,
  lfo=("wave", 30, 74, "filter free", 0, 1), fx1=("juno", 2, 74, 92), sends=(24, 68),
  genres=("trap", "dnb", "techno", "ambient"))
P("velvet pad", "pad", "analog", 94, 44, 5, volume=88, amp=(46, 90, 112, 78), fenv=(42, 88, 60, 74),
  filter=("lp24", 58, 18, 82, 64), width=116, drift=32, lowcut=46,
  lfo=("wave", 36, 82, "synth free", 3, 1), fx1=("juno", 2, 80, 92), sends=(22, 64),
  genres=("house", "garage", "ambient", "dnb"))
P("ghost choir", "voice", "wavetable", 3, 70, 24, volume=88, amp=(54, 92, 110, 82), fenv=(48, 88, 62, 78),
  filter=("lp24", 66, 22, 80, 64), g2=("analog", 76, 0, 30), width=114, drift=26, lowcut=52,
  lfo=("drift", 26, 70, "synth free", 0, 64), fx1=("univibe", 32, 62, 42, 64), sends=(24, 70),
  genres=("ambient", "trap", "metal", "dnb"))
P("void drone", "pad", "wavetable", 4, 46, 52, volume=88, amp=(64, 94, 114, 86), fenv=(58, 92, 56, 82),
  filter=("lp24", 56, 28, 84, 64), width=120, drift=32, lowcut=48,
  lfo=("drift", 24, 70, "synth free", 0, 64), fx1=("phaser", 36, 74, 38, 68), sends=(28, 72),
  genres=("techno", "dnb", "ambient"))
P("shimmer bed", "pad", "sample", smp("bowl"), 42, 5, volume=88, amp=(50, 92, 110, 84), fenv=(44, 88, 64, 78),
  filter=("lp12", 78, 16, 76, 64), width=116, lowcut=54, fx1=("univibe", 30, 56, 36, 52), sends=(32, 72),
  genres=("ambient", "hyperpop", "dnb"))
P("in key pad", "chord", "chord", 16, 72, 50, volume=88, amp=(48, 90, 108, 80), fenv=(44, 86, 56, 74),
  filter=("lp12", 66, 20, 82, 64), width=114, drift=30, lowcut=48,
  fx1=("juno", 2, 78, 88), sends=(22, 62), genres=("ambient", "house", "generative"))

# ==============================================================================
# 6. MODERN STUDIO KEYS (warm, glossy, liquid movement)
# ==============================================================================
P("noir ep", "keys", "fm", 1, 46, 98, bend=4, volume=108, amp=(0, 88, 38, 50), fenv=(0, 62, 14, 44),
  filter=("lp24", 90, 10, 84, 64), width=72, env_mod=98, env_dst="timbre", drift=18, lowcut=34,
  fx1=("univibe", 38, 62, 44, 52), fx2=("tape", 32, 72, 58), sends=(18, 38), genres=("garage", "house", "dnb", "ambient"))
P("velvet keys", "keys", "analog", 46, 28, 3, bend=4, volume=106, amp=(4, 82, 68, 48), fenv=(2, 70, 26, 44),
  filter=("ladder", 72, 18, 86, 64), width=76, drift=40, lowcut=34,
  fx1=("tape", 44, 68, 80), sends=(18, 34), genres=("trap", "lofi", "ambient"))
P("glass keys", "keys", "wavetable", 7, 38, 28, bend=5, volume=108, amp=(0, 80, 54, 50), fenv=(0, 64, 18, 44),
  filter=("lp24", 94, 20, 88, 72), width=82, env_mod=98, env_dst="timbre", lowcut=42,
  fx1=("univibe", 34, 54, 38, 44), sends=(22, 42), genres=("hyperpop", "ambient", "house"))
P("dark piano", "keys", "sample", smp("piano"), 0, 0, bend=4, volume=112, amp=(0, 86, 74, 50), fenv=(0, 64, 127, 44),
  filter=("lp12", 98, 6, 68, 64), width=46, lowcut=28, fx1=("tape", 32, 74, 56), sends=(16, 34),
  genres=("trap", "house", "ambient"))

# ==============================================================================
# 7. GLITCH, BREAKS & WEIRD EAR-CANDY FX (talking formants, breaks, bends)
# ==============================================================================
P("break 16", "loop", "sample", smp("classic"), 64, 4, mode="mono", bend=7, volume=118, amp=(0, 127, 127, 16),
  fenv=(0, 64, 127, 16), filter=("lp12", 127, 0, 64, 64), fx1=("drive", 34, 82, 48),
  genres=("dnb", "garage", "glitch"))
P("glitch perc", "fx", "wavetable", 8, 64, 92, bend=8, volume=112, amp=(0, 48, 10, 26), fenv=(0, 34, 0, 24),
  filter=("hp12", 46, 54, 104, 64), g2=("x-mod", 82, 64, 80), env_mod=118, env_dst="timbre", width=96,
  fx1=("sampler", 54, 78, 74), fx2=("autowah", 84, 76, 38, 72), sends=(36, 34),
  genres=("glitch", "hyperpop", "techno", "dnb"))
P("ring cyber", "fx", "fm", 19, 86, 66, bend=8, volume=106, amp=(4, 76, 40, 52), fenv=(2, 66, 16, 46),
  filter=("bp12", 78, 58, 100, 64), g2=("x-mod", 71, 24, 92), width=98, lowcut=44,
  lfo=("drift", 56, 78, "filter free", 0, 64), fx1=("ring", 72, 82, 74), fx2=("autowah", 86, 76, 42, 78),
  sends=(38, 44), genres=("dnb", "techno", "glitch"))
P("laser zap", "fx", "analog", 32, 0, 1, mode="mono", bend=8, volume=112, amp=(0, 46, 0, 22), fenv=(0, 34, 0, 20),
  filter=("acid", 66, 86, 118, 48), env_mod=126, env_dst="pitch", shaper=56,
  fx1=("phaser", 58, 86, 62, 72), sends=(32, 22), genres=("electro", "techno", "glitch"))
P("chip noise", "fx", "analog", 112, 0, 1, mode="mono", bend=8, volume=110, amp=(0, 40, 0, 20), fenv=(0, 30, 0, 16),
  filter=("hp12", 44, 34, 98, 64), g2=("chip", 76, 80, 118), env_mod=114, env_dst="pitch",
  fx1=("sampler", 48, 82, 62), sends=(24, 18), genres=("chiptune", "hyperpop", "glitch"))
P("sub drop", "fx", "analog", 0, 0, 1, mode="mono", bend=8, volume=126, amp=(0, 112, 0, 72), fenv=(0, 96, 0, 64),
  filter=("lp12", 52, 10, 74, 24), sub=108, sub_wave="sine", env_mod=124, env_dst="pitch", shaper=44,
  fx1=("drive", 42, 64, 64), genres=("metal", "trap", "dnb"))
