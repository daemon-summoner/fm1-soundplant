# SPDX-License-Identifier: MPL-2.0
"""Curated 72-preset studio soundset for SoundPlant's unified EG_FLORA synth engine.

Voiced for instant musicality, clean mix separation, and high polyphony across 9 core genres:
House, DnB, Lo-Fi Hip Hop, Trap, Synthwave, IDM/Ambient, Atmospheric, Hyperpop, and Chiptunes.

CPU & mix design principles:
- At most 1 intentional per-track FX per patch (leaving shared FX I/II sends & Boutique Master Bus
  to glue 8 simultaneous tracks without bogging down Core 1/Core 2).
- Clean lowcut on all non-bass patches so leads, chords, keys, and pads sit cleanly above kicks/808s.
- Controlled unison counts (1-3 voices typical; 4-5 reserved for wide anthem pads/supersaws).
"""
from lib import P, smp

# ==============================================================================
# 1. BASS & 808s (14 presets: mono/legato, focused low end, zero mud)
# ==============================================================================
P("sub", "bass", "analog", 8, 10, 1, mode="mono", glide=0, bend=2, volume=126, amp=(0, 76, 120, 34),
  fenv=(0, 52, 16, 28), filter=("lp24", 62, 16, 78, 36), sub=108, sub_wave="sine", shaper=0, drift=0,
  genres=("house", "dnb", "trap", "lofi", "atmospheric"))
P("trap 808", "bass", "analog", 4, 0, 1, mode="legato", glide=24, bend=8, volume=127, amp=(0, 108, 56, 52),
  fenv=(0, 14, 0, 14), filter=("lp24", 58, 14, 86, 24), sub=96, sub_wave="sine", env_mod=116, env_dst="pitch",
  shaper=48, fx1=("drive", 46, 62, 68), genres=("trap", "hyperpop"))
P("rage 808", "bass", "analog", 14, 0, 1, mode="legato", glide=20, bend=8, volume=126, amp=(0, 104, 62, 44),
  fenv=(0, 18, 0, 16), filter=("ladder", 60, 22, 92, 26), sub=104, sub_wave="sine", env_mod=116, env_dst="pitch",
  shaper=80, fx1=("rat", 76, 40, 92, 86), genres=("trap", "hyperpop"))
P("moog punch", "bass", "analog", 64, 14, 2, mode="mono", glide=10, bend=4, volume=124, amp=(0, 58, 84, 24),
  fenv=(0, 40, 8, 22), filter=("ladder", 52, 38, 114, 48), g2=("sub", 52, 64, 64), sub=86, sub_wave="sine",
  shaper=30, drift=12, fx1=("tape", 34, 68, 62), genres=("house", "synthwave"))
P("outrun bass", "bass", "analog", 64, 18, 2, mode="mono", glide=0, bend=4, volume=122, amp=(0, 52, 62, 20),
  fenv=(0, 36, 12, 18), filter=("lp24", 56, 30, 110, 52), g2=("analog", 52, 64, 58), sub=76, sub_wave="square",
  shaper=24, drift=14, fx1=("chorus", 26, 44, 34), genres=("synthwave", "house"))
P("m1 organ", "bass", "fm", 2, 52, 18, mode="mono", bend=2, volume=124, amp=(0, 46, 28, 20),
  fenv=(0, 30, 0, 16), filter=("lp24", 88, 16, 94, 48), sub=86, sub_wave="sine", env_mod=96, env_dst="timbre",
  shaper=22, genres=("house",))
P("fm donk", "bass", "fm", 3, 76, 28, mode="mono", bend=5, volume=124, amp=(0, 50, 38, 22),
  fenv=(0, 36, 0, 18), filter=("lp24", 86, 22, 98, 52), sub=82, sub_wave="sine", env_mod=116, env_dst="timbre",
  shaper=32, fx1=("drive", 34, 74, 50), genres=("house", "dnb", "hyperpop"))
P("reese", "bass", "analog", 64, 64, 3, mode="legato", glide=26, bend=7, volume=122, amp=(0, 76, 122, 40),
  fenv=(6, 70, 44, 38), filter=("lp24", 58, 36, 94, 52), g2=("sub", 64, 68, 80), sub=88, sub_wave="sine",
  width=86, shaper=46, drift=20, lfo=("drift", 28, 72, "filter free", 0, 64), fx1=("drive", 42, 66, 60),
  genres=("dnb", "trap", "atmospheric"))
P("neuro bass", "bass", "wavetable", 2, 54, 78, mode="legato", glide=20, bend=7, volume=122, amp=(0, 72, 118, 32),
  fenv=(0, 54, 22, 28), filter=("lp24", 62, 46, 104, 52), g2=("x-mod", 64, 70, 68), sub=94, sub_wave="sine",
  width=78, env_mod=116, env_dst="timbre", shaper=56, lfo=("drift", 38, 74, "synth free", 0, 64),
  fx1=("drive", 50, 72, 68), genres=("dnb", "idm"))
P("acid 303", "bass", "analog", 64, 0, 1, mode="legato", glide=22, bend=5, volume=120, amp=(0, 60, 72, 24),
  fenv=(0, 42, 0, 22), filter=("acid", 44, 88, 122, 44), shaper=40, env_mod=86, env_dst="shape",
  fx1=("drive", 48, 70, 66), genres=("house", "idm", "dnb"))
P("lofi bass", "bass", "analog", 24, 8, 1, mode="mono", glide=8, bend=2, volume=124, amp=(4, 70, 96, 36),
  fenv=(2, 54, 20, 30), filter=("lp12", 52, 12, 80, 40), sub=74, sub_wave="sine", drift=22,
  fx1=("tape", 44, 58, 74), genres=("lofi", "atmospheric"))
P("hyper bass", "bass", "analog", 22, 16, 1, mode="legato", glide=16, bend=7, volume=122, amp=(0, 62, 92, 26),
  fenv=(0, 44, 12, 24), filter=("ladder", 58, 42, 108, 48), shaper=96, env_mod=112, env_dst="shape",
  sub=90, sub_wave="sine", fx1=("drive", 44, 72, 62), genres=("hyperpop", "dnb", "trap"))
P("nes tri", "bass", "analog", 32, 0, 1, mode="mono", bend=4, volume=124, amp=(0, 68, 118, 16),
  fenv=(0, 48, 18, 14), filter=("lp24", 94, 12, 76, 48), g2=("chip", 64, 14, 114), sub=68, sub_wave="sine",
  genres=("chiptune",))
P("chip sqr", "bass", "analog", 96, 0, 1, mode="mono", bend=4, volume=120, amp=(0, 56, 94, 16),
  fenv=(0, 38, 10, 14), filter=("lp24", 88, 18, 86, 52), g2=("chip", 64, 44, 96), shaper=24,
  genres=("chiptune", "hyperpop"))

# ==============================================================================
# 2. LEADS & HOOKS (13 presets: expressive, sculpted, zero harsh buzz)
# ==============================================================================
P("rage saw", "lead", "analog", 64, 58, 5, bend=5, volume=110, amp=(2, 68, 116, 32), fenv=(0, 56, 68, 30),
  filter=("ladder", 80, 24, 98, 64), g2=("analog", 76, 64, 56), width=110, sub=48, shaper=44, drift=24, lowcut=30,
  fx1=("rat", 54, 44, 88, 64), sends=(18, 22), genres=("trap", "hyperpop"))
P("supersaw", "lead", "analog", 64, 54, 4, bend=5, volume=108, amp=(2, 70, 116, 36), fenv=(0, 58, 74, 34),
  filter=("lp24", 90, 18, 92, 64), g2=("analog", 76, 64, 44), width=114, sub=34, shaper=22, drift=18, lowcut=30,
  fx1=("juno", 2, 82, 62), sends=(20, 26), genres=("hyperpop", "house", "synthwave"))
P("prophet ld", "lead", "analog", 64, 14, 2, mode="legato", glide=18, bend=5, volume=108, amp=(4, 72, 114, 34),
  fenv=(0, 54, 26, 30), filter=("lp24", 80, 26, 96, 64), g2=("x-mod", 71, 92, 58), env_mod=104, env_dst="gen 2",
  shaper=28, width=72, drift=20, lowcut=36, lfo=("wobble", 44, 68, 64, 80, 0),
  fx1=("tape", 44, 70, 76), sends=(26, 26), genres=("synthwave", "dnb"))
P("fm blade", "lead", "fm", 4, 64, 54, mode="legato", glide=14, bend=7, volume=108, amp=(0, 62, 96, 28),
  fenv=(0, 48, 18, 26), filter=("lp24", 88, 24, 96, 64), env_mod=108, env_dst="timbre", shaper=34,
  width=76, lowcut=40, fx1=("drive", 34, 72, 52), sends=(24, 24), genres=("dnb", "hyperpop", "idm"))
P("hyper pop", "lead", "wavetable", 4, 52, 62, mode="legato", glide=16, bend=8, volume=108, amp=(0, 64, 104, 30),
  fenv=(0, 50, 24, 26), filter=("lp24", 92, 24, 98, 64), g2=("chip", 76, 36, 46), width=84, lowcut=38,
  env_mod=112, env_dst="timbre", fx1=("juno", 1, 86, 54), sends=(22, 24), genres=("hyperpop", "chiptune"))
P("wt vocal", "lead", "wavetable", 3, 62, 34, mode="legato", glide=18, bend=4, volume=108, amp=(10, 74, 106, 44),
  fenv=(8, 64, 40, 38), filter=("lp24", 82, 26, 88, 64), width=88, drift=20, lowcut=40,
  lfo=("drift", 34, 72, "synth free", 0, 64), fx1=("univibe", 38, 62, 44, 52), sends=(24, 46),
  genres=("atmospheric", "idm", "dnb"))
P("acid lead", "lead", "analog", 76, 12, 1, mode="legato", glide=20, bend=7, volume=106, amp=(0, 60, 88, 26),
  fenv=(0, 44, 10, 22), filter=("acid", 56, 74, 112, 64), g2=("sub", 52, 64, 48), shaper=42, lowcut=36,
  fx1=("drive", 48, 66, 68), sends=(28, 22), genres=("house", "idm", "dnb"))
P("lofi flute", "lead", "sample", smp("flute"), 0, 0, mode="legato", glide=12, bend=3, volume=110,
  amp=(12, 80, 104, 44), fenv=(8, 70, 96, 40), filter=("lp12", 86, 10, 74, 64), width=62, drift=26, lowcut=40,
  lfo=("wobble", 40, 68, 64, 64, 0), fx1=("tape", 42, 64, 72), sends=(20, 44),
  genres=("lofi", "atmospheric", "trap"))
P("gb pulse", "lead", "analog", 104, 8, 1, mode="legato", glide=6, bend=5, volume=106, amp=(0, 56, 98, 16),
  fenv=(0, 40, 10, 14), filter=("lp24", 102, 14, 84, 64), g2=("chip", 64, 34, 86), sub=36, lowcut=34,
  fx1=("chorus", 30, 44, 34), sends=(18, 14), genres=("chiptune", "hyperpop"))
P("gb square", "lead", "analog", 96, 12, 1, mode="legato", glide=8, bend=5, volume=106, amp=(0, 58, 102, 18),
  fenv=(0, 44, 12, 16), filter=("lp24", 98, 18, 86, 64), g2=("chip", 64, 48, 78), lowcut=36,
  lfo=("wobble", 58, 68, 64, 48, 0), sends=(16, 14), genres=("chiptune",))
P("sid lead", "lead", "analog", 96, 18, 2, mode="legato", glide=12, bend=7, volume=106, amp=(0, 60, 98, 20),
  fenv=(0, 46, 16, 18), filter=("lp24", 92, 32, 94, 64), g2=("chip", 76, 52, 74), shaper=34, width=70, lowcut=36,
  fx1=("drive", 32, 76, 46), sends=(22, 18), genres=("chiptune", "hyperpop", "idm"))
P("tape mono", "lead", "analog", 56, 18, 2, mode="legato", glide=16, bend=4, volume=106, amp=(6, 76, 102, 42),
  fenv=(4, 64, 32, 36), filter=("ladder", 68, 22, 90, 64), width=64, drift=48, lowcut=34,
  lfo=("wobble", 32, 70, 64, 48, 0), fx1=("tape", 48, 62, 80), sends=(24, 40),
  genres=("lofi", "idm", "synthwave", "atmospheric"))
P("brass lead", "brass", "analog", 66, 38, 3, bend=4, volume=110, amp=(10, 72, 108, 36), fenv=(12, 62, 48, 34),
  filter=("ladder", 68, 24, 106, 64), width=96, sub=44, drift=22, shaper=36, lowcut=28,
  fx1=("tape", 44, 66, 72), sends=(16, 28), genres=("synthwave", "trap", "atmospheric"))

# ==============================================================================
# 3. CHORDS & STABS (10 presets: instant genre harmony, zero midrange mud)
# ==============================================================================
P("house chord", "chord", "chord", 3, 64, 62, bend=4, volume=108, amp=(2, 66, 54, 42), fenv=(0, 50, 14, 36),
  filter=("lp24", 66, 34, 102, 64), width=96, drift=20, lowcut=38,
  fx1=("juno", 1, 84, 56), sends=(24, 30), genres=("house",))
P("dub stab", "stab", "chord", 17, 64, 74, bend=4, volume=110, amp=(0, 48, 18, 28), fenv=(0, 42, 0, 26),
  filter=("lp24", 58, 44, 110, 64), width=88, shaper=30, lowcut=42,
  fx1=("drive", 28, 72, 42), fx2=("delay", 106, 62, 54, 48), sends=(44, 28), genres=("house", "dnb"))
P("rave stab", "stab", "chord", 2, 64, 70, bend=4, volume=110, amp=(0, 46, 16, 26), fenv=(0, 40, 0, 24),
  filter=("lp24", 66, 50, 114, 64), g2=("noise", 76, 108, 20), width=92, shaper=40, lowcut=38,
  fx1=("drive", 38, 74, 52), sends=(24, 22), genres=("dnb", "house", "hyperpop"))
P("juno brass", "chord", "chord", 4, 64, 66, bend=4, volume=108, amp=(8, 74, 88, 46), fenv=(8, 62, 42, 40),
  filter=("lp24", 72, 22, 98, 64), width=102, drift=24, lowcut=36,
  fx1=("juno", 2, 82, 68), sends=(20, 34), genres=("synthwave", "house"))
P("lofi 9th", "chord", "chord", 4, 68, 34, bend=2, volume=106, amp=(6, 78, 64, 52), fenv=(6, 68, 20, 46),
  filter=("lp12", 76, 14, 84, 64), width=94, drift=38, lowcut=38,
  fx1=("tape", 44, 62, 76), sends=(18, 36), genres=("lofi", "atmospheric"))
P("hyper chord", "chord", "chord", 3, 64, 74, bend=5, volume=110, amp=(0, 56, 76, 30), fenv=(0, 46, 30, 26),
  filter=("lp24", 88, 24, 100, 64), width=108, shaper=34, lowcut=40,
  fx1=("juno", 2, 88, 62), sends=(22, 28), genres=("hyperpop", "trap"))
P("liquid chd", "chord", "chord", 4, 68, 42, bend=4, volume=106, amp=(8, 82, 74, 56), fenv=(6, 70, 28, 50),
  filter=("lp12", 80, 16, 86, 64), width=100, drift=22, lowcut=38,
  fx1=("juno", 1, 84, 58), sends=(24, 44), genres=("dnb", "house"))
P("trap chord", "chord", "chord", 2, 64, 48, bend=4, volume=106, amp=(12, 80, 72, 54), fenv=(8, 68, 24, 48),
  filter=("lp24", 62, 22, 90, 64), width=98, drift=28, lowcut=40,
  fx1=("tape", 40, 64, 70), sends=(24, 42), genres=("trap", "atmospheric"))
P("chip chord", "chord", "chord", 2, 64, 86, bend=4, volume=106, amp=(0, 50, 64, 16), fenv=(0, 40, 22, 14),
  filter=("lp24", 98, 14, 82, 64), g2=("chip", 64, 40, 62), width=76, lowcut=42,
  sends=(16, 14), genres=("chiptune", "hyperpop"))
P("in key pad", "chord", "chord", 16, 72, 50, volume=88, amp=(48, 90, 108, 80), fenv=(44, 86, 56, 74),
  filter=("lp12", 66, 20, 82, 64), width=112, drift=28, lowcut=48,
  fx1=("juno", 2, 78, 84), sends=(22, 62), genres=("idm", "atmospheric", "house"))

# ==============================================================================
# 4. STUDIO KEYS (9 presets: warm, glassy, dusty, liquid)
# ==============================================================================
P("noir ep", "keys", "fm", 1, 46, 98, bend=4, volume=108, amp=(0, 88, 38, 50), fenv=(0, 62, 14, 44),
  filter=("lp24", 90, 10, 84, 64), width=74, env_mod=98, env_dst="timbre", drift=16, lowcut=34,
  fx1=("univibe", 38, 60, 42, 48), sends=(18, 38), genres=("house", "dnb", "lofi"))
P("lofi rhodes", "keys", "fm", 1, 34, 88, bend=2, volume=108, amp=(2, 90, 46, 54), fenv=(0, 66, 18, 46),
  filter=("lp12", 78, 8, 80, 64), width=72, env_mod=86, env_dst="timbre", drift=38, lowcut=34,
  lfo=("wobble", 28, 68, 64, 44, 0), fx1=("tape", 48, 60, 82), sends=(18, 36), genres=("lofi", "atmospheric"))
P("wurli dust", "keys", "fm", 2, 44, 72, bend=3, volume=108, amp=(0, 82, 34, 42), fenv=(0, 56, 12, 36),
  filter=("lp24", 84, 14, 88, 64), width=68, env_mod=94, env_dst="timbre", shaper=26, drift=26, lowcut=34,
  fx1=("tape", 38, 66, 68), sends=(16, 30), genres=("lofi", "house"))
P("velvet keys", "keys", "analog", 46, 26, 2, bend=4, volume=106, amp=(4, 82, 68, 48), fenv=(2, 70, 26, 44),
  filter=("ladder", 72, 18, 86, 64), width=76, drift=36, lowcut=34,
  fx1=("tape", 42, 68, 76), sends=(18, 34), genres=("synthwave", "lofi", "trap"))
P("dark piano", "keys", "sample", smp("piano"), 0, 0, bend=4, volume=112, amp=(0, 86, 74, 50),
  fenv=(0, 64, 127, 44), filter=("lp12", 96, 6, 68, 64), width=46, lowcut=28,
  fx1=("tape", 32, 74, 56), sends=(18, 36), genres=("trap", "lofi", "house", "atmospheric"))
P("glass keys", "keys", "wavetable", 7, 38, 28, bend=5, volume=108, amp=(0, 80, 54, 50), fenv=(0, 64, 18, 44),
  filter=("lp24", 94, 20, 88, 72), width=82, env_mod=98, env_dst="timbre", lowcut=42,
  fx1=("univibe", 34, 54, 38, 42), sends=(22, 42), genres=("hyperpop", "idm", "atmospheric"))
P("house piano", "keys", "sample", smp("piano"), 0, 0, bend=2, volume=114, amp=(0, 66, 36, 32),
  fenv=(0, 52, 86, 28), filter=("lp12", 114, 10, 74, 64), width=56, lowcut=36,
  fx1=("drive", 24, 82, 36), sends=(18, 28), genres=("house", "dnb"))
P("organ warm", "keys", "analog", 16, 24, 2, bend=2, volume=106, amp=(8, 84, 108, 44), fenv=(6, 74, 60, 40),
  filter=("lp12", 72, 12, 78, 64), g2=("sub", 76, 16, 46), width=82, drift=28, lowcut=36,
  fx1=("univibe", 32, 54, 40, 48), sends=(16, 40), genres=("lofi", "atmospheric", "house"))
P("bell keys", "keys", "fm", 6, 38, 86, bend=4, volume=108, amp=(0, 84, 22, 56), fenv=(0, 64, 10, 48),
  filter=("lp24", 98, 12, 82, 64), width=84, env_mod=90, env_dst="timbre", lowcut=44,
  fx1=("juno", 1, 86, 48), sends=(26, 48), genres=("atmospheric", "trap", "idm"))

# ==============================================================================
# 5. PLUCKS, BELLS & ARPS (11 presets: crisp transients, zero clutter)
# ==============================================================================
P("arp laser", "pluck", "analog", 64, 20, 2, bend=5, volume=108, amp=(0, 50, 0, 30), fenv=(0, 40, 0, 26),
  filter=("ladder", 58, 38, 110, 64), shaper=32, width=78, drift=14, lowcut=40,
  fx1=("tape", 30, 76, 54), sends=(32, 24), genres=("house", "synthwave"))
P("outrun arp", "pluck", "analog", 76, 18, 2, bend=4, volume=108, amp=(0, 46, 0, 24), fenv=(0, 36, 0, 22),
  filter=("lp24", 66, 28, 106, 64), width=82, drift=16, lowcut=40,
  fx1=("juno", 1, 86, 48), sends=(34, 24), genres=("synthwave", "house"))
P("trap bell", "bell", "modal", 2, 82, 26, bend=5, volume=112, amp=(0, 68, 0, 46), fenv=(0, 48, 0, 36),
  filter=("lp24", 86, 22, 98, 64), width=86, drift=18, lowcut=44,
  fx1=("tape", 40, 72, 68), sends=(34, 38), genres=("trap", "atmospheric"))
P("cyber bell", "bell", "modal", 3, 74, 30, bend=4, volume=108, amp=(0, 82, 0, 58), fenv=(0, 60, 0, 48),
  filter=("lp24", 102, 18, 82, 64), width=94, drift=18, lowcut=46,
  fx1=("tape", 32, 74, 58), sends=(34, 48), genres=("atmospheric", "dnb", "idm", "trap"))
P("bubble plk", "pluck", "fm", 5, 72, 46, bend=7, volume=110, amp=(0, 44, 0, 24), fenv=(0, 32, 0, 20),
  filter=("lp24", 94, 24, 104, 64), env_mod=116, env_dst="timbre", width=84, lowcut=44,
  fx1=("juno", 1, 88, 52), sends=(28, 26), genres=("hyperpop", "idm"))
P("kalimba", "pluck", "modal", 1, 78, 20, bend=3, volume=114, amp=(0, 66, 0, 40), fenv=(0, 50, 0, 34),
  filter=("lp12", 96, 12, 84, 64), width=76, drift=16, lowcut=40,
  fx1=("tape", 34, 72, 60), sends=(28, 38), genres=("idm", "lofi", "atmospheric"))
P("marimba", "pluck", "modal", 0, 72, 18, bend=2, volume=114, amp=(0, 58, 0, 34), fenv=(0, 44, 0, 28),
  filter=("lp12", 92, 10, 80, 64), width=74, lowcut=36,
  sends=(24, 32), genres=("house", "idm", "lofi"))
P("harp pluck", "pluck", "modal", 0, 92, 24, bend=3, volume=114, amp=(0, 88, 22, 58), fenv=(0, 72, 18, 50),
  filter=("lp12", 106, 10, 80, 64), width=88, drift=14, lowcut=40,
  fx1=("juno", 1, 90, 52), sends=(26, 48), genres=("atmospheric", "trap", "lofi"))
P("lofi guitar", "pluck", "modal", 0, 84, 34, bend=3, volume=112, amp=(0, 74, 18, 42), fenv=(0, 58, 12, 36),
  filter=("lp12", 82, 12, 80, 64), width=70, drift=28, lowcut=36,
  fx1=("tape", 44, 62, 76), sends=(22, 34), genres=("lofi", "atmospheric"))
P("sid arp", "pluck", "analog", 106, 12, 1, bend=5, volume=106, amp=(0, 40, 10, 14), fenv=(0, 32, 0, 12),
  filter=("lp24", 98, 18, 88, 64), g2=("chip", 76, 42, 72), width=72, lowcut=42,
  sends=(20, 14), genres=("chiptune", "hyperpop"))
P("8bit bell", "bell", "fm", 6, 54, 80, bend=4, volume=108, amp=(0, 66, 0, 38), fenv=(0, 48, 0, 32),
  filter=("lp24", 104, 12, 78, 64), g2=("chip", 58, 96, 48), width=78, lowcut=48,
  sends=(26, 30), genres=("chiptune", "hyperpop", "trap"))

# ==============================================================================
# 6. PADS & ATMOSPHERE (9 presets: tucked, wide, low-cut, lush depth planes)
# ==============================================================================
P("velvet pad", "pad", "analog", 94, 42, 3, volume=88, amp=(46, 90, 112, 78), fenv=(42, 88, 60, 74),
  filter=("lp24", 58, 18, 82, 64), width=116, drift=28, lowcut=46,
  lfo=("wave", 36, 80, "synth free", 3, 1), fx1=("juno", 2, 80, 88), sends=(22, 64),
  genres=("house", "synthwave", "dnb", "atmospheric"))
P("dark bed", "pad", "analog", 70, 48, 3, volume=86, amp=(58, 92, 112, 84), fenv=(52, 90, 56, 80),
  filter=("ladder", 48, 22, 78, 64), width=116, drift=32, lowcut=50,
  lfo=("wave", 30, 74, "filter free", 0, 1), fx1=("juno", 2, 74, 88), sends=(24, 68),
  genres=("trap", "dnb", "atmospheric"))
P("ghost choir", "voice", "wavetable", 3, 70, 24, volume=88, amp=(54, 92, 110, 82), fenv=(48, 88, 62, 78),
  filter=("lp24", 66, 22, 80, 64), width=114, drift=24, lowcut=52,
  lfo=("drift", 26, 70, "synth free", 0, 64), fx1=("univibe", 32, 62, 42, 60), sends=(24, 70),
  genres=("atmospheric", "trap", "idm"))
P("void drone", "pad", "wavetable", 4, 46, 52, volume=88, amp=(64, 94, 114, 86), fenv=(58, 92, 56, 82),
  filter=("lp24", 56, 28, 84, 64), width=120, drift=30, lowcut=48,
  lfo=("drift", 24, 70, "synth free", 0, 64), fx1=("phaser", 34, 72, 36, 62), sends=(28, 72),
  genres=("atmospheric", "idm", "dnb"))
P("shimmer bed", "pad", "sample", smp("bowl"), 42, 5, volume=88, amp=(50, 92, 110, 84), fenv=(44, 88, 64, 78),
  filter=("lp12", 78, 16, 76, 64), width=116, lowcut=54, fx1=("univibe", 30, 56, 36, 48), sends=(32, 74),
  genres=("atmospheric", "idm", "hyperpop"))
P("juno pad", "strings", "analog", 64, 38, 3, volume=90, amp=(34, 88, 110, 72), fenv=(30, 84, 58, 66),
  filter=("lp24", 66, 16, 84, 64), width=112, drift=26, lowcut=44,
  fx1=("juno", 2, 82, 86), sends=(20, 56), genres=("synthwave", "house"))
P("cloud wash", "pad", "wavetable", 1, 56, 36, volume=86, amp=(52, 92, 110, 82), fenv=(48, 88, 54, 76),
  filter=("lp12", 64, 16, 78, 64), width=116, drift=32, lowcut=50,
  lfo=("drift", 28, 72, "synth free", 0, 64), fx1=("tape", 38, 64, 72), sends=(28, 70),
  genres=("idm", "atmospheric", "lofi"))
P("liquid pad", "pad", "analog", 84, 36, 3, volume=88, amp=(38, 88, 108, 74), fenv=(34, 84, 56, 68),
  filter=("lp12", 70, 16, 82, 64), width=114, drift=22, lowcut=48,
  fx1=("juno", 1, 84, 78), sends=(26, 62), genres=("dnb", "house"))
P("bowed glass", "strings", "sample", smp("strings"), 0, 0, volume=92, amp=(48, 92, 110, 80),
  fenv=(44, 88, 96, 74), filter=("lp12", 78, 14, 76, 64), width=106, drift=18, lowcut=46,
  fx1=("univibe", 28, 52, 34, 46), sends=(26, 70), genres=("atmospheric", "lofi", "trap"))

# ==============================================================================
# 7. FX, PERC & LOOPS (6 presets: breaks, glitch, arcade, impacts)
# ==============================================================================
P("break 16", "loop", "sample", smp("classic"), 64, 4, mode="mono", bend=7, volume=118, amp=(0, 127, 127, 16),
  fenv=(0, 64, 127, 16), filter=("lp12", 127, 0, 64, 64), fx1=("drive", 34, 82, 48),
  genres=("dnb", "house", "idm"))
P("glitch perc", "fx", "wavetable", 8, 64, 92, bend=8, volume=112, amp=(0, 48, 10, 26), fenv=(0, 34, 0, 24),
  filter=("hp12", 46, 54, 104, 64), g2=("x-mod", 82, 64, 76), env_mod=116, env_dst="timbre", width=94,
  fx1=("sampler", 52, 78, 70), sends=(36, 34), genres=("idm", "hyperpop", "dnb"))
P("ring cyber", "fx", "fm", 19, 86, 66, bend=8, volume=106, amp=(4, 76, 40, 52), fenv=(2, 66, 16, 46),
  filter=("bp12", 78, 58, 100, 64), g2=("x-mod", 71, 24, 88), width=96, lowcut=44,
  lfo=("drift", 56, 78, "filter free", 0, 64), fx1=("ring", 68, 82, 70), sends=(38, 44),
  genres=("idm", "dnb", "hyperpop"))
P("laser zap", "fx", "analog", 32, 0, 1, mode="mono", bend=8, volume=112, amp=(0, 46, 0, 22), fenv=(0, 34, 0, 20),
  filter=("acid", 66, 86, 118, 48), env_mod=126, env_dst="pitch", shaper=52,
  fx1=("phaser", 56, 84, 58, 68), sends=(32, 22), genres=("synthwave", "chiptune", "idm"))
P("chip noise", "fx", "analog", 112, 0, 1, mode="mono", bend=8, volume=110, amp=(0, 40, 0, 20), fenv=(0, 30, 0, 16),
  filter=("hp12", 44, 34, 98, 64), g2=("chip", 76, 80, 118), env_mod=114, env_dst="pitch",
  fx1=("sampler", 46, 82, 58), sends=(24, 18), genres=("chiptune", "hyperpop", "idm"))
P("sub drop", "fx", "analog", 0, 0, 1, mode="mono", bend=8, volume=126, amp=(0, 112, 0, 72), fenv=(0, 96, 0, 64),
  filter=("lp12", 52, 10, 74, 24), sub=108, sub_wave="sine", env_mod=124, env_dst="pitch", shaper=44,
  fx1=("drive", 40, 64, 60), genres=("trap", "dnb", "atmospheric"))

# ==============================================================================
# 8. SOUNDPLANT 2.0 EXPANSION — BASS & 808s (+22 -> 36 total bass presets)
# ==============================================================================
P("ukg organ", "bass", "fm", 2, 62, 24, mode="mono", bend=3, volume=124, amp=(0, 44, 28, 18),
  fenv=(0, 28, 0, 16), filter=("lp24", 90, 18, 96, 48), sub=92, sub_wave="sine", env_mod=106, env_dst="timbre",
  shaper=24, genres=("house", "dnb"))
P("drill 808", "bass", "analog", 10, 0, 1, mode="legato", glide=30, bend=12, volume=127, amp=(0, 112, 66, 48),
  fenv=(0, 16, 0, 16), filter=("ladder", 56, 20, 90, 24), sub=104, sub_wave="sine", env_mod=118, env_dst="pitch",
  shaper=64, fx1=("drive", 54, 62, 74), genres=("trap",))
P("deep 808", "bass", "analog", 0, 0, 1, mode="legato", glide=18, bend=7, volume=127, amp=(0, 116, 48, 56),
  fenv=(0, 12, 0, 12), filter=("lp24", 54, 10, 78, 20), sub=114, sub_wave="sine", env_mod=110, env_dst="pitch",
  shaper=20, genres=("trap", "lofi", "atmospheric"))
P("juno sub", "bass", "analog", 72, 12, 2, mode="mono", glide=6, bend=3, volume=124, amp=(0, 64, 98, 28),
  fenv=(0, 48, 18, 24), filter=("lp24", 56, 24, 96, 44), sub=98, sub_wave="square", drift=14,
  fx1=("juno", 1, 78, 38), genres=("synthwave", "house"))
P("funk slap", "bass", "fm", 4, 82, 42, mode="mono", bend=4, volume=122, amp=(0, 46, 28, 20),
  fenv=(0, 34, 6, 18), filter=("lp24", 92, 26, 106, 52), env_mod=118, env_dst="timbre", shaper=26,
  genres=("house", "lofi"))
P("moog oct", "bass", "analog", 64, 16, 2, mode="mono", glide=12, bend=4, volume=124, amp=(0, 56, 86, 22),
  fenv=(0, 42, 10, 20), filter=("ladder", 50, 42, 118, 48), g2=("analog", 76, 64, 62), sub=88, sub_wave="sine",
  shaper=34, drift=14, genres=("synthwave", "house"))
P("acid sqch", "bass", "analog", 96, 0, 1, mode="legato", glide=26, bend=5, volume=120, amp=(0, 54, 58, 20),
  fenv=(0, 38, 0, 18), filter=("acid", 40, 104, 124, 42), shaper=56, env_mod=94, env_dst="shape",
  fx1=("rat", 46, 48, 80, 58), genres=("house", "idm"))
P("liquid sub", "bass", "analog", 12, 14, 2, mode="legato", glide=22, bend=5, volume=126, amp=(2, 84, 118, 42),
  fenv=(4, 64, 30, 36), filter=("lp12", 52, 14, 78, 36), sub=106, sub_wave="sine", width=44, drift=16,
  genres=("dnb", "atmospheric"))
P("reese wide", "bass", "analog", 64, 74, 3, mode="legato", glide=30, bend=7, volume=120, amp=(4, 80, 122, 44),
  fenv=(4, 72, 48, 40), filter=("ladder", 54, 42, 98, 52), g2=("sub", 64, 64, 92), sub=96, sub_wave="sine",
  width=102, shaper=54, lfo=("drift", 34, 76, "filter free", 0, 64), genres=("dnb", "trap"))
P("wobble sub", "bass", "wavetable", 5, 42, 68, mode="legato", glide=18, bend=7, volume=122, amp=(0, 74, 116, 30),
  fenv=(0, 52, 24, 26), filter=("lp24", 46, 52, 92, 48), sub=100, sub_wave="sine", shaper=58,
  lfo=("wave", 56, 98, "filter", 1, 1), fx1=("drive", 46, 68, 62), genres=("dnb", "hyperpop"))
P("neuro grwl", "bass", "wavetable", 6, 62, 84, mode="legato", glide=24, bend=8, volume=120, amp=(0, 72, 118, 30),
  fenv=(0, 56, 26, 26), filter=("bp12", 58, 54, 108, 52), g2=("x-mod", 64, 76, 72), sub=98, sub_wave="sine",
  env_mod=120, env_dst="timbre", shaper=66, fx1=("fold", 52, 62, 64), genres=("dnb", "idm"))
P("detroit bs", "bass", "analog", 56, 18, 2, mode="mono", glide=8, bend=4, volume=124, amp=(0, 48, 70, 22),
  fenv=(0, 36, 8, 20), filter=("lp24", 54, 38, 112, 48), sub=84, sub_wave="square", shaper=32,
  fx1=("tape", 38, 66, 64), genres=("house", "synthwave"))
P("pluck bass", "bass", "analog", 64, 10, 2, mode="mono", bend=3, volume=124, amp=(0, 44, 0, 22),
  fenv=(0, 34, 0, 18), filter=("lp24", 48, 24, 114, 48), sub=86, sub_wave="sine", shaper=18,
  genres=("house", "synthwave", "lofi"))
P("upright bs", "bass", "sample", smp("upright"), 0, 0, mode="mono", glide=6, bend=2, volume=126,
  amp=(0, 82, 44, 36), fenv=(0, 64, 110, 34), filter=("lp12", 90, 8, 72, 44), drift=18,
  fx1=("tape", 36, 62, 64), genres=("lofi", "house"))
P("trance sub", "bass", "analog", 64, 14, 2, mode="mono", bend=4, volume=124, amp=(0, 42, 48, 18),
  fenv=(0, 30, 0, 16), filter=("lp24", 54, 28, 116, 48), g2=("sub", 52, 64, 72), sub=84, sub_wave="sine",
  shaper=26, genres=("house", "synthwave", "hyperpop"))
P("indus bass", "bass", "fm", 7, 88, 64, mode="mono", glide=12, bend=7, volume=122, amp=(0, 58, 74, 24),
  fenv=(0, 44, 14, 22), filter=("ladder", 64, 44, 108, 48), sub=90, sub_wave="square", shaper=76,
  fx1=("rat", 62, 46, 86, 72), genres=("idm", "dnb", "hyperpop"))
P("warm sine", "bass", "analog", 0, 0, 1, mode="mono", glide=10, bend=3, volume=126, amp=(4, 76, 114, 40),
  fenv=(2, 58, 24, 34), filter=("lp12", 58, 8, 72, 32), sub=96, sub_wave="sine", drift=14,
  fx1=("tape", 32, 64, 58), genres=("lofi", "atmospheric", "house"))
P("fm rubber", "bass", "fm", 1, 68, 46, mode="legato", glide=16, bend=5, volume=124, amp=(0, 52, 38, 22),
  fenv=(0, 38, 8, 18), filter=("lp24", 84, 22, 100, 48), env_mod=114, env_dst="timbre", sub=76, sub_wave="sine",
  genres=("idm", "house", "dnb"))
P("sid bass", "bass", "analog", 104, 0, 1, mode="mono", glide=8, bend=5, volume=120, amp=(0, 50, 88, 16),
  fenv=(0, 36, 12, 14), filter=("lp24", 82, 36, 98, 48), g2=("chip", 64, 62, 102), shaper=32,
  genres=("chiptune", "hyperpop"))
P("gb bass", "bass", "analog", 86, 0, 1, mode="mono", bend=4, volume=122, amp=(0, 48, 92, 14),
  fenv=(0, 34, 8, 12), filter=("lp24", 90, 14, 84, 48), g2=("chip", 52, 24, 108),
  genres=("chiptune",))
P("bow bass", "bass", "modal", 4, 64, 36, mode="mono", glide=14, bend=3, volume=122, amp=(8, 78, 96, 36),
  fenv=(4, 60, 26, 30), filter=("lp24", 68, 18, 86, 44), sub=82, sub_wave="sine", drift=18,
  genres=("atmospheric", "idm", "lofi"))
P("garage sub", "bass", "analog", 18, 6, 1, mode="legato", glide=20, bend=5, volume=126, amp=(0, 62, 102, 26),
  fenv=(0, 42, 12, 20), filter=("lp24", 58, 22, 92, 40), sub=108, sub_wave="sine", shaper=26,
  genres=("house", "dnb"))

# ==============================================================================
# 9. SOUNDPLANT 2.0 EXPANSION — LEADS & HOOKS (+23 -> 36 total lead presets)
# ==============================================================================
P("solo saw", "lead", "analog", 64, 12, 2, mode="legato", glide=16, bend=5, volume=108, amp=(2, 70, 110, 32),
  fenv=(0, 54, 32, 28), filter=("ladder", 78, 26, 98, 64), width=68, drift=18, lowcut=34,
  lfo=("wobble", 42, 68, 64, 64, 0), sends=(24, 28), genres=("synthwave", "house"))
P("sync scream", "lead", "analog", 64, 10, 1, mode="legato", glide=20, bend=7, volume=106, amp=(0, 66, 108, 28),
  fenv=(0, 50, 22, 26), filter=("lp24", 84, 30, 102, 64), g2=("x-mod", 78, 104, 72), env_mod=116, env_dst="gen 2",
  shaper=36, lowcut=38, fx1=("drive", 36, 72, 54), sends=(26, 26), genres=("synthwave", "dnb", "hyperpop"))
P("trance saw", "lead", "analog", 64, 62, 5, bend=5, volume=108, amp=(0, 68, 114, 34), fenv=(0, 54, 64, 30),
  filter=("lp24", 86, 20, 96, 64), width=116, sub=32, drift=20, lowcut=34,
  fx1=("juno", 2, 84, 64), sends=(24, 32), genres=("house", "hyperpop", "synthwave"))
P("lofi whistl", "lead", "analog", 12, 6, 1, mode="legato", glide=24, bend=3, volume=108, amp=(10, 74, 104, 38),
  fenv=(6, 62, 48, 34), filter=("lp12", 82, 16, 78, 64), drift=32, lowcut=42,
  lfo=("wobble", 36, 70, 64, 52, 0), fx1=("tape", 46, 64, 76), sends=(22, 44), genres=("lofi", "atmospheric"))
P("fm flute", "lead", "fm", 1, 36, 34, mode="legato", glide=14, bend=4, volume=108, amp=(10, 76, 102, 40),
  fenv=(6, 60, 28, 34), filter=("lp12", 88, 10, 82, 64), env_mod=86, env_dst="timbre", width=64, lowcut=40,
  sends=(22, 42), genres=("lofi", "atmospheric", "dnb"))
P("fm horn", "brass", "fm", 2, 58, 62, bend=4, volume=110, amp=(8, 72, 104, 34), fenv=(6, 56, 36, 30),
  filter=("lp24", 82, 16, 98, 64), env_mod=106, env_dst="timbre", width=84, lowcut=30,
  fx1=("tape", 36, 70, 60), sends=(18, 32), genres=("synthwave", "trap", "house"))
P("acid scream", "lead", "analog", 96, 8, 1, mode="legato", glide=24, bend=7, volume=104, amp=(0, 56, 84, 24),
  fenv=(0, 42, 12, 20), filter=("acid", 54, 96, 118, 64), shaper=52, lowcut=38,
  fx1=("rat", 48, 46, 82, 56), sends=(30, 24), genres=("house", "idm", "dnb"))
P("hyper gltch", "lead", "wavetable", 8, 58, 76, mode="legato", glide=14, bend=8, volume=106, amp=(0, 58, 92, 24),
  fenv=(0, 44, 18, 22), filter=("lp24", 92, 28, 102, 64), g2=("chip", 76, 54, 58), env_mod=116, env_dst="timbre",
  width=90, lowcut=40, fx1=("sampler", 40, 82, 56), sends=(24, 22), genres=("hyperpop", "idm"))
P("detroit ld", "lead", "analog", 76, 20, 2, mode="legato", glide=14, bend=5, volume=108, amp=(0, 62, 94, 28),
  fenv=(0, 48, 18, 24), filter=("lp24", 74, 34, 104, 64), width=78, drift=20, lowcut=36,
  fx1=("chorus", 32, 52, 44), sends=(28, 30), genres=("house", "synthwave"))
P("nes hero", "lead", "analog", 102, 0, 1, mode="legato", glide=4, bend=5, volume=106, amp=(0, 54, 98, 14),
  fenv=(0, 38, 10, 12), filter=("lp24", 104, 10, 82, 64), g2=("chip", 64, 28, 88), lowcut=36,
  sends=(14, 12), genres=("chiptune",))
P("gb vibrato", "lead", "analog", 96, 6, 1, mode="legato", glide=6, bend=5, volume=106, amp=(0, 56, 100, 16),
  fenv=(0, 42, 12, 14), filter=("lp24", 100, 14, 84, 64), g2=("chip", 64, 44, 84), lowcut=36,
  lfo=("wave", 62, 70, "voice", 0, 1), sends=(16, 16), genres=("chiptune",))
P("chip boss", "lead", "analog", 108, 16, 2, mode="legato", glide=10, bend=7, volume=106, amp=(0, 58, 96, 18),
  fenv=(0, 44, 14, 16), filter=("lp24", 94, 30, 96, 64), g2=("chip", 76, 66, 82), shaper=42, lowcut=36,
  fx1=("drive", 36, 76, 52), sends=(18, 18), genres=("chiptune", "hyperpop"))
P("sid oct", "lead", "analog", 92, 14, 2, mode="legato", glide=12, bend=5, volume=106, amp=(0, 56, 94, 18),
  fenv=(0, 42, 14, 16), filter=("lp24", 90, 28, 94, 64), g2=("chip", 76, 40, 76), width=68, lowcut=36,
  sends=(20, 16), genres=("chiptune", "synthwave"))
P("vocal chop", "voice", "wavetable", 3, 54, 42, bend=5, volume=108, amp=(0, 58, 44, 26), fenv=(0, 44, 18, 24),
  filter=("lp24", 86, 24, 96, 64), env_mod=106, env_dst="timbre", width=88, lowcut=42,
  fx1=("juno", 1, 86, 54), sends=(28, 38), genres=("house", "hyperpop", "trap"))
P("talk synth", "lead", "wavetable", 3, 46, 56, mode="legato", glide=18, bend=7, volume=108, amp=(2, 66, 98, 32),
  fenv=(0, 52, 26, 28), filter=("bp12", 74, 48, 102, 64), env_mod=114, env_dst="timbre", width=80, lowcut=40,
  fx1=("autowah", 48, 64, 62), sends=(24, 30), genres=("idm", "dnb", "hyperpop"))
P("bowed lead", "lead", "modal", 4, 86, 30, mode="legato", glide=16, bend=4, volume=110, amp=(16, 78, 104, 44),
  fenv=(12, 66, 42, 38), filter=("lp12", 86, 16, 84, 64), width=76, drift=18, lowcut=38,
  fx1=("univibe", 34, 58, 40, 46), sends=(24, 48), genres=("atmospheric", "lofi", "idm"))
P("brass stab", "brass", "sample", smp("brass"), 0, 0, bend=3, volume=114, amp=(2, 62, 54, 28),
  fenv=(0, 48, 86, 24), filter=("lp24", 94, 14, 88, 64), width=72, lowcut=30,
  fx1=("drive", 28, 78, 42), sends=(20, 32), genres=("trap", "house", "synthwave"))
P("synth hero", "lead", "analog", 64, 28, 3, mode="legato", glide=16, bend=5, volume=108, amp=(4, 70, 112, 36),
  fenv=(2, 56, 36, 32), filter=("ladder", 76, 22, 100, 64), width=92, drift=22, lowcut=34,
  fx1=("juno", 2, 84, 58), sends=(24, 34), genres=("synthwave",))
P("dream lead", "lead", "analog", 44, 24, 2, mode="legato", glide=20, bend=4, volume=106, amp=(10, 74, 104, 44),
  fenv=(8, 64, 38, 40), filter=("lp12", 74, 16, 86, 64), width=88, drift=34, lowcut=38,
  lfo=("wobble", 30, 68, 64, 52, 0), fx1=("chorus", 38, 64, 52), sends=(28, 52), genres=("lofi", "atmospheric", "synthwave"))
P("liquid flt", "lead", "sample", smp("flute"), 0, 0, mode="legato", glide=16, bend=4, volume=110,
  amp=(8, 76, 100, 40), fenv=(6, 64, 96, 36), filter=("lp12", 96, 10, 76, 64), width=74, lowcut=42,
  fx1=("juno", 1, 86, 48), sends=(24, 48), genres=("dnb", "atmospheric"))
P("hyper saw", "lead", "analog", 64, 48, 4, mode="legato", glide=12, bend=8, volume=108, amp=(0, 62, 112, 26),
  fenv=(0, 48, 56, 24), filter=("lp24", 94, 22, 96, 64), g2=("chip", 76, 36, 42), width=108, shaper=32, lowcut=36,
  sends=(22, 24), genres=("hyperpop",))
P("jazz trmp", "brass", "sample", smp("brass"), 0, 0, mode="legato", glide=10, bend=3, volume=112,
  amp=(8, 72, 92, 34), fenv=(6, 58, 86, 30), filter=("lp12", 80, 12, 80, 64), drift=24, lowcut=34,
  fx1=("tape", 40, 66, 68), sends=(18, 40), genres=("lofi", "house"))
P("orch stab", "stab", "sample", smp("orch hit"), 0, 0, bend=4, volume=116, amp=(0, 66, 32, 34),
  fenv=(0, 56, 104, 30), filter=("lp12", 108, 8, 72, 64), width=74, lowcut=30,
  fx1=("drive", 26, 80, 38), sends=(24, 36), genres=("house", "dnb", "trap"))

# ==============================================================================
# 10. SOUNDPLANT 2.0 EXPANSION — CHORDS & STABS (+18 -> 28 total chord presets)
# ==============================================================================
P("deep min9", "chord", "chord", 4, 64, 48, bend=4, volume=106, amp=(4, 72, 64, 48), fenv=(2, 56, 18, 42),
  filter=("lp24", 60, 26, 98, 64), width=102, drift=22, lowcut=38,
  fx1=("juno", 1, 82, 60), sends=(26, 40), genres=("house", "dnb"))
P("ukg chord", "chord", "chord", 3, 64, 68, bend=4, volume=108, amp=(0, 50, 26, 28), fenv=(0, 38, 6, 24),
  filter=("lp24", 72, 34, 106, 64), width=92, shaper=24, lowcut=40,
  fx1=("chorus", 30, 48, 42), sends=(26, 28), genres=("house", "dnb"))
P("tech stab", "stab", "chord", 2, 64, 78, bend=4, volume=110, amp=(0, 44, 10, 26), fenv=(0, 36, 0, 22),
  filter=("ladder", 54, 52, 114, 64), width=88, shaper=44, lowcut=42,
  fx1=("drive", 36, 70, 50), sends=(40, 32), genres=("house", "idm", "dnb"))
P("detroit chd", "chord", "chord", 3, 64, 56, bend=4, volume=108, amp=(2, 62, 42, 38), fenv=(0, 46, 12, 32),
  filter=("lp24", 62, 36, 104, 64), width=96, drift=24, lowcut=40,
  fx1=("tape", 38, 68, 64), sends=(36, 36), genres=("house",))
P("acid chord", "chord", "chord", 2, 64, 66, bend=5, volume=106, amp=(0, 52, 34, 28), fenv=(0, 40, 8, 24),
  filter=("acid", 50, 78, 114, 64), width=92, shaper=40, lowcut=40,
  sends=(32, 28), genres=("house", "idm"))
P("outrun 5th", "chord", "chord", 1, 64, 62, bend=4, volume=108, amp=(4, 68, 86, 40), fenv=(4, 56, 38, 36),
  filter=("lp24", 76, 22, 98, 64), width=104, drift=20, lowcut=34,
  fx1=("juno", 2, 84, 64), sends=(22, 36), genres=("synthwave",))
P("neosoul chd", "chord", "chord", 5, 68, 32, bend=2, volume=106, amp=(6, 80, 68, 54), fenv=(4, 68, 22, 48),
  filter=("lp12", 72, 12, 84, 64), width=96, drift=34, lowcut=36,
  fx1=("univibe", 34, 56, 38, 46), sends=(18, 38), genres=("lofi", "house"))
P("tape chord", "chord", "chord", 4, 64, 42, bend=2, volume=106, amp=(8, 76, 72, 50), fenv=(6, 64, 24, 44),
  filter=("ladder", 64, 16, 86, 64), width=92, drift=44, lowcut=38,
  lfo=("wobble", 28, 68, 64, 46, 0), fx1=("tape", 48, 60, 80), sends=(20, 40), genres=("lofi", "atmospheric"))
P("trance chd", "chord", "chord", 3, 64, 72, bend=4, volume=108, amp=(0, 58, 72, 34), fenv=(0, 46, 26, 30),
  filter=("lp24", 82, 22, 102, 64), width=110, drift=18, lowcut=38,
  fx1=("juno", 2, 86, 62), sends=(26, 36), genres=("house", "hyperpop", "synthwave"))
P("hyper rave", "stab", "chord", 2, 64, 82, bend=5, volume=110, amp=(0, 44, 18, 24), fenv=(0, 36, 4, 20),
  filter=("lp24", 88, 34, 110, 64), width=106, shaper=48, lowcut=40,
  fx1=("drive", 40, 74, 54), sends=(26, 24), genres=("hyperpop", "dnb"))
P("atmo 9th", "chord", "chord", 5, 72, 36, bend=3, volume=96, amp=(28, 86, 94, 70), fenv=(24, 78, 44, 64),
  filter=("lp12", 68, 16, 82, 64), width=112, drift=26, lowcut=44,
  fx1=("juno", 2, 80, 76), sends=(26, 58), genres=("atmospheric", "lofi", "dnb"))
P("dub minor", "stab", "chord", 3, 64, 54, bend=4, volume=108, amp=(0, 46, 12, 26), fenv=(0, 38, 0, 22),
  filter=("bp12", 64, 46, 106, 64), width=90, shaper=26, lowcut=44,
  sends=(52, 34), genres=("house", "dnb", "idm"))
P("chip triad", "chord", "chord", 0, 64, 90, bend=4, volume=104, amp=(0, 46, 58, 14), fenv=(0, 36, 18, 12),
  filter=("lp24", 100, 12, 82, 64), g2=("chip", 64, 34, 68), width=70, lowcut=42,
  sends=(14, 12), genres=("chiptune",))
P("cyber chord", "chord", "chord", 17, 64, 68, bend=5, volume=106, amp=(2, 62, 54, 36), fenv=(0, 50, 20, 32),
  filter=("lp24", 82, 30, 100, 64), width=104, shaper=32, lowcut=42,
  fx1=("phaser", 36, 72, 42, 56), sends=(28, 38), genres=("idm", "synthwave", "hyperpop"))
P("dream maj7", "chord", "chord", 4, 68, 38, bend=3, volume=102, amp=(12, 82, 82, 58), fenv=(8, 70, 32, 52),
  filter=("lp12", 74, 14, 84, 64), width=106, drift=28, lowcut=40,
  fx1=("chorus", 36, 62, 54), sends=(24, 48), genres=("lofi", "atmospheric", "synthwave"))
P("piano chd", "chord", "chord", 3, 64, 52, bend=2, volume=110, amp=(0, 64, 34, 32), fenv=(0, 50, 10, 28),
  filter=("lp24", 88, 16, 98, 64), width=84, lowcut=36,
  fx1=("drive", 22, 80, 34), sends=(20, 30), genres=("house", "dnb"))
P("break rave", "stab", "chord", 2, 64, 76, bend=4, volume=110, amp=(0, 42, 14, 22), fenv=(0, 34, 0, 20),
  filter=("lp24", 74, 44, 112, 64), width=94, shaper=42, lowcut=38,
  sends=(30, 26), genres=("dnb", "house"))
P("dark min7", "chord", "chord", 3, 64, 44, bend=4, volume=106, amp=(10, 78, 70, 52), fenv=(6, 66, 22, 46),
  filter=("ladder", 58, 22, 90, 64), width=98, drift=26, lowcut=40,
  fx1=("tape", 40, 64, 68), sends=(26, 44), genres=("trap", "dnb", "atmospheric"))

# ==============================================================================
# 11. SOUNDPLANT 2.0 EXPANSION — STUDIO KEYS & ORGANS (+19 -> 28 total keys)
# ==============================================================================
P("dx tine", "keys", "fm", 1, 42, 92, bend=3, volume=108, amp=(0, 88, 26, 52), fenv=(0, 64, 10, 46),
  filter=("lp24", 98, 10, 82, 64), width=78, env_mod=92, env_dst="timbre", lowcut=36,
  fx1=("juno", 1, 86, 44), sends=(22, 38), genres=("synthwave", "house", "lofi"))
P("rhodes mk1", "keys", "fm", 1, 30, 82, bend=2, volume=108, amp=(0, 88, 42, 50), fenv=(0, 64, 16, 44),
  filter=("lp12", 82, 8, 80, 64), width=72, env_mod=84, env_dst="timbre", drift=20, lowcut=34,
  fx1=("tremolo", 46, 52, 56), sends=(18, 34), genres=("lofi", "house", "dnb"))
P("wurli bark", "keys", "fm", 2, 50, 74, bend=2, volume=110, amp=(0, 78, 32, 40), fenv=(0, 54, 12, 34),
  filter=("lp24", 86, 16, 90, 64), width=66, env_mod=98, env_dst="timbre", shaper=34, lowcut=34,
  fx1=("drive", 28, 76, 42), sends=(16, 26), genres=("house", "lofi"))
P("clav funk", "keys", "analog", 94, 10, 1, bend=2, volume=110, amp=(0, 48, 16, 22), fenv=(0, 38, 6, 18),
  filter=("bp12", 78, 36, 104, 64), shaper=26, lowcut=38,
  fx1=("autowah", 42, 58, 56), sends=(16, 20), genres=("house", "lofi"))
P("toy piano", "keys", "modal", 3, 72, 18, bend=2, volume=112, amp=(0, 62, 0, 36), fenv=(0, 46, 0, 30),
  filter=("lp12", 104, 10, 80, 64), width=66, drift=22, lowcut=48,
  fx1=("tape", 34, 72, 58), sends=(24, 42), genres=("lofi", "trap", "idm"))
P("music box", "keys", "modal", 2, 88, 16, bend=2, volume=112, amp=(0, 76, 0, 52), fenv=(0, 58, 0, 44),
  filter=("lp12", 108, 10, 78, 64), width=78, drift=16, lowcut=50,
  sends=(28, 52), genres=("trap", "atmospheric", "lofi"))
P("felt piano", "keys", "sample", smp("piano"), 0, 0, bend=2, volume=112, amp=(4, 88, 68, 54),
  fenv=(4, 66, 98, 48), filter=("lp12", 72, 6, 70, 64), width=54, drift=18, lowcut=30,
  fx1=("tape", 40, 62, 70), sends=(20, 44), genres=("lofi", "atmospheric", "trap"))
P("lofi piano", "keys", "sample", smp("piano"), 0, 0, bend=2, volume=112, amp=(2, 84, 58, 46),
  fenv=(0, 62, 92, 40), filter=("lp12", 82, 8, 72, 64), width=48, drift=36, lowcut=32,
  lfo=("wobble", 26, 68, 64, 48, 0), fx1=("tape", 48, 60, 80), sends=(18, 36), genres=("lofi",))
P("gospel b3", "keys", "fm", 2, 48, 42, bend=2, volume=108, amp=(4, 84, 114, 34), fenv=(4, 72, 72, 30),
  filter=("lp12", 82, 12, 80, 64), sub=44, sub_wave="sine", width=86, lowcut=32,
  fx1=("univibe", 48, 66, 46, 56), sends=(16, 36), genres=("house", "lofi"))
P("jazz organ", "keys", "analog", 22, 18, 2, bend=2, volume=108, amp=(4, 82, 112, 32), fenv=(2, 70, 66, 28),
  filter=("lp12", 76, 12, 78, 64), g2=("sub", 76, 20, 52), width=80, lowcut=34,
  fx1=("univibe", 42, 60, 42, 50), sends=(16, 34), genres=("lofi", "house"))
P("rock organ", "keys", "fm", 3, 62, 54, bend=3, volume=108, amp=(2, 80, 112, 30), fenv=(2, 66, 70, 26),
  filter=("lp24", 88, 16, 86, 64), shaper=40, width=82, lowcut=34,
  fx1=("drive", 36, 74, 50), sends=(18, 28), genres=("synthwave", "house"))
P("celesta", "keys", "fm", 6, 32, 78, bend=2, volume=108, amp=(0, 80, 16, 54), fenv=(0, 60, 8, 46),
  filter=("lp12", 104, 8, 78, 64), width=82, env_mod=84, env_dst="timbre", lowcut=48,
  sends=(26, 50), genres=("atmospheric", "trap", "lofi"))
P("harpsichrd", "keys", "analog", 86, 14, 2, bend=2, volume=108, amp=(0, 62, 12, 28), fenv=(0, 48, 0, 24),
  filter=("lp24", 98, 18, 92, 64), width=74, lowcut=40,
  sends=(18, 32), genres=("trap", "synthwave", "chiptune"))
P("tape ep", "keys", "fm", 1, 38, 86, bend=2, volume=108, amp=(2, 86, 40, 48), fenv=(0, 64, 16, 42),
  filter=("lp12", 74, 10, 80, 64), width=76, drift=42, lowcut=34,
  fx1=("tape", 48, 60, 82), sends=(20, 38), genres=("lofi", "atmospheric"))
P("liquid keys", "keys", "wavetable", 7, 32, 34, bend=4, volume=108, amp=(2, 82, 52, 48), fenv=(0, 64, 18, 42),
  filter=("lp12", 90, 14, 84, 64), width=88, env_mod=94, env_dst="timbre", lowcut=40,
  fx1=("juno", 1, 86, 52), sends=(24, 46), genres=("dnb", "house"))
P("hyper ep", "keys", "fm", 5, 48, 84, bend=5, volume=108, amp=(0, 74, 28, 40), fenv=(0, 56, 12, 34),
  filter=("lp24", 98, 20, 92, 64), g2=("chip", 76, 36, 42), width=88, lowcut=42,
  fx1=("juno", 2, 88, 56), sends=(24, 34), genres=("hyperpop", "idm"))
P("chip organ", "keys", "analog", 96, 10, 2, bend=3, volume=106, amp=(0, 64, 102, 16), fenv=(0, 48, 46, 14),
  filter=("lp24", 94, 14, 82, 64), g2=("chip", 64, 36, 76), lowcut=36,
  sends=(14, 16), genres=("chiptune",))
P("cathedral", "keys", "analog", 32, 34, 3, bend=2, volume=100, amp=(18, 88, 114, 62), fenv=(16, 78, 68, 56),
  filter=("lp12", 76, 14, 80, 64), sub=58, sub_wave="sine", width=106, drift=20, lowcut=36,
  fx1=("juno", 2, 80, 76), sends=(20, 62), genres=("atmospheric", "trap"))
P("warm keys", "keys", "analog", 42, 22, 2, bend=3, volume=108, amp=(4, 78, 64, 44), fenv=(2, 64, 24, 38),
  filter=("lp24", 74, 16, 86, 64), width=78, drift=24, lowcut=34,
  fx1=("chorus", 32, 54, 44), sends=(18, 36), genres=("synthwave", "lofi", "house"))

# ==============================================================================
# 12. SOUNDPLANT 2.0 EXPANSION — PLUCKS, BELLS & ARPS (+23 -> 34 total)
# ==============================================================================
P("trance plk", "pluck", "analog", 64, 34, 3, bend=4, volume=108, amp=(0, 48, 0, 26), fenv=(0, 38, 0, 22),
  filter=("lp24", 60, 28, 112, 64), width=92, drift=14, lowcut=40,
  fx1=("juno", 1, 86, 48), sends=(34, 30), genres=("house", "synthwave", "hyperpop"))
P("prog pluck", "pluck", "analog", 64, 24, 2, bend=4, volume=108, amp=(0, 52, 0, 28), fenv=(0, 42, 0, 24),
  filter=("ladder", 54, 24, 110, 64), width=84, drift=16, lowcut=38,
  fx1=("tape", 32, 74, 54), sends=(36, 30), genres=("house", "synthwave"))
P("house mlt", "pluck", "modal", 0, 68, 22, bend=2, volume=114, amp=(0, 54, 0, 30), fenv=(0, 40, 0, 24),
  filter=("lp12", 90, 12, 82, 64), width=76, lowcut=38,
  sends=(28, 30), genres=("house", "lofi"))
P("acid pluck", "pluck", "analog", 74, 8, 1, bend=5, volume=108, amp=(0, 44, 0, 22), fenv=(0, 34, 0, 18),
  filter=("acid", 50, 82, 116, 64), shaper=36, lowcut=40,
  sends=(34, 24), genres=("house", "idm", "dnb"))
P("fm bell", "bell", "fm", 6, 48, 86, bend=3, volume=108, amp=(0, 82, 0, 54), fenv=(0, 62, 0, 46),
  filter=("lp24", 102, 12, 80, 64), width=86, env_mod=88, env_dst="timbre", lowcut=46,
  sends=(30, 48), genres=("atmospheric", "synthwave", "trap"))
P("glass chime", "bell", "modal", 3, 86, 22, bend=3, volume=110, amp=(0, 84, 0, 58), fenv=(0, 64, 0, 48),
  filter=("lp12", 106, 12, 78, 64), width=96, lowcut=50,
  fx1=("juno", 1, 88, 52), sends=(32, 54), genres=("atmospheric", "idm", "lofi"))
P("gamelan", "bell", "modal", 2, 78, 38, bend=3, volume=112, amp=(0, 74, 0, 48), fenv=(0, 54, 0, 38),
  filter=("lp24", 94, 18, 86, 64), width=88, drift=22, lowcut=44,
  sends=(28, 44), genres=("idm", "atmospheric", "dnb"))
P("steel drum", "pluck", "modal", 2, 64, 24, bend=3, volume=112, amp=(0, 62, 0, 36), fenv=(0, 46, 0, 28),
  filter=("lp12", 96, 14, 84, 64), width=78, lowcut=40,
  sends=(26, 36), genres=("house", "hyperpop", "lofi"))
P("koto pluck", "pluck", "modal", 0, 90, 44, bend=4, volume=114, amp=(0, 70, 0, 40), fenv=(0, 54, 0, 32),
  filter=("lp24", 96, 16, 88, 64), width=80, lowcut=40,
  sends=(28, 42), genres=("trap", "lofi", "atmospheric"))
P("nylon gtr", "pluck", "modal", 0, 82, 26, bend=3, volume=114, amp=(0, 76, 14, 44), fenv=(0, 60, 10, 36),
  filter=("lp12", 86, 10, 80, 64), width=68, drift=18, lowcut=34,
  fx1=("tape", 34, 68, 60), sends=(22, 38), genres=("lofi", "trap", "atmospheric"))
P("clean gtr", "pluck", "modal", 0, 86, 36, bend=3, volume=112, amp=(0, 78, 18, 46), fenv=(0, 62, 12, 38),
  filter=("lp12", 94, 12, 82, 64), width=82, lowcut=36,
  fx1=("chorus", 34, 58, 48), sends=(24, 40), genres=("lofi", "synthwave", "hyperpop"))
P("pizzicato", "pluck", "modal", 0, 58, 22, bend=2, volume=114, amp=(0, 46, 0, 26), fenv=(0, 36, 0, 20),
  filter=("lp12", 90, 10, 80, 64), width=72, lowcut=36,
  sends=(20, 36), genres=("trap", "house", "atmospheric"))
P("vibraphone", "bell", "modal", 1, 88, 16, bend=2, volume=112, amp=(0, 88, 10, 58), fenv=(0, 68, 6, 48),
  filter=("lp12", 96, 8, 78, 64), width=84, lowcut=38,
  fx1=("tremolo", 44, 48, 52), sends=(24, 46), genres=("lofi", "house", "atmospheric"))
P("glocken", "bell", "modal", 3, 92, 14, bend=2, volume=110, amp=(0, 76, 0, 50), fenv=(0, 56, 0, 42),
  filter=("lp12", 108, 8, 76, 64), width=82, lowcut=52,
  sends=(26, 48), genres=("trap", "atmospheric", "lofi"))
P("tubular", "bell", "modal", 2, 94, 28, bend=3, volume=110, amp=(0, 92, 0, 66), fenv=(0, 72, 0, 54),
  filter=("lp12", 94, 12, 80, 64), width=92, lowcut=42,
  sends=(26, 56), genres=("trap", "atmospheric", "synthwave"))
P("wind chime", "bell", "modal", 5, 86, 20, bend=3, volume=108, amp=(0, 86, 0, 62), fenv=(0, 66, 0, 52),
  filter=("hp12", 54, 16, 76, 64), width=102, lowcut=54,
  sends=(32, 58), genres=("atmospheric", "idm", "lofi"))
P("zap pluck", "pluck", "fm", 8, 76, 52, bend=7, volume=110, amp=(0, 40, 0, 20), fenv=(0, 28, 0, 18),
  filter=("lp24", 94, 26, 106, 64), env_mod=118, env_dst="timbre", width=82, lowcut=44,
  sends=(30, 24), genres=("idm", "dnb", "hyperpop"))
P("hyper chime", "bell", "fm", 6, 64, 82, bend=5, volume=108, amp=(0, 68, 0, 40), fenv=(0, 50, 0, 32),
  filter=("lp24", 102, 20, 88, 64), g2=("chip", 76, 48, 48), width=90, lowcut=48,
  fx1=("juno", 2, 88, 52), sends=(28, 36), genres=("hyperpop", "chiptune"))
P("synth arp", "pluck", "analog", 64, 16, 2, bend=4, volume=108, amp=(0, 44, 0, 22), fenv=(0, 34, 0, 18),
  filter=("lp24", 62, 32, 108, 64), width=84, drift=14, lowcut=40,
  fx1=("chorus", 32, 52, 42), sends=(34, 26), genres=("synthwave", "house"))
P("8bit arp", "pluck", "analog", 96, 0, 1, bend=4, volume=106, amp=(0, 38, 12, 12), fenv=(0, 30, 0, 10),
  filter=("lp24", 102, 12, 84, 64), g2=("chip", 64, 30, 78), lowcut=40,
  sends=(16, 12), genres=("chiptune",))
P("nes pluck", "pluck", "analog", 104, 0, 1, bend=4, volume=106, amp=(0, 42, 0, 14), fenv=(0, 32, 0, 12),
  filter=("lp24", 98, 14, 86, 64), g2=("chip", 76, 22, 74), lowcut=40,
  sends=(18, 14), genres=("chiptune", "hyperpop"))
P("modal bowl", "bell", "sample", smp("bowl"), 0, 0, bend=3, volume=110, amp=(6, 94, 18, 68),
  fenv=(4, 78, 86, 58), filter=("lp12", 92, 10, 76, 64), width=96, lowcut=46,
  sends=(28, 62), genres=("atmospheric", "idm", "lofi"))
P("fm kalimba", "pluck", "fm", 3, 52, 68, bend=3, volume=110, amp=(0, 60, 0, 34), fenv=(0, 44, 0, 28),
  filter=("lp12", 94, 12, 84, 64), env_mod=96, env_dst="timbre", width=78, lowcut=40,
  sends=(26, 36), genres=("lofi", "house", "idm"))

# ==============================================================================
# 13. SOUNDPLANT 2.0 EXPANSION — PADS, STRINGS & CHOIRS (+21 -> 30 total)
# ==============================================================================
P("juno str", "strings", "analog", 64, 44, 3, volume=90, amp=(32, 88, 110, 70), fenv=(28, 84, 58, 64),
  filter=("lp24", 72, 14, 84, 64), width=114, drift=22, lowcut=44,
  fx1=("juno", 2, 84, 84), sends=(20, 56), genres=("synthwave", "house", "dnb"))
P("solina ens", "strings", "analog", 86, 48, 3, volume=88, amp=(26, 86, 112, 66), fenv=(22, 82, 62, 60),
  filter=("lp12", 78, 12, 80, 64), width=116, drift=24, lowcut=46,
  fx1=("phaser", 32, 64, 36, 58), sends=(22, 58), genres=("synthwave", "lofi", "atmospheric"))
P("brass pad", "pad", "analog", 64, 38, 3, volume=88, amp=(40, 90, 110, 74), fenv=(36, 86, 52, 68),
  filter=("ladder", 56, 22, 92, 64), width=114, drift=26, lowcut=42,
  fx1=("tape", 40, 66, 72), sends=(20, 58), genres=("synthwave", "atmospheric"))
P("tape str", "strings", "sample", smp("strings"), 0, 0, volume=92, amp=(38, 90, 108, 74),
  fenv=(34, 86, 94, 68), filter=("lp12", 74, 10, 74, 64), width=102, drift=34, lowcut=44,
  lfo=("wobble", 24, 68, 64, 46, 0), fx1=("tape", 46, 62, 78), sends=(22, 62), genres=("lofi", "atmospheric", "trap"))
P("melancholy", "pad", "analog", 52, 36, 3, volume=86, amp=(50, 92, 110, 82), fenv=(46, 88, 54, 76),
  filter=("lp12", 56, 16, 80, 64), width=112, drift=36, lowcut=48,
  fx1=("tape", 44, 62, 76), sends=(24, 66), genres=("lofi", "atmospheric", "trap"))
P("atmo hall", "pad", "wavetable", 1, 60, 44, volume=86, amp=(58, 94, 112, 86), fenv=(52, 90, 58, 80),
  filter=("lp12", 66, 18, 80, 64), width=118, drift=26, lowcut=50,
  lfo=("drift", 24, 72, "synth free", 0, 64), fx1=("juno", 2, 78, 86), sends=(28, 74), genres=("atmospheric", "idm"))
P("shimmer sky", "pad", "sample", smp("bowl"), 54, 5, volume=88, amp=(44, 92, 108, 84), fenv=(38, 88, 64, 78),
  filter=("lp12", 86, 16, 78, 64), width=118, lowcut=56,
  fx1=("juno", 2, 84, 76), sends=(32, 76), genres=("atmospheric", "hyperpop", "idm"))
P("nebula pad", "pad", "wavetable", 4, 52, 62, volume=86, amp=(62, 94, 112, 88), fenv=(56, 90, 56, 82),
  filter=("lp24", 62, 26, 84, 64), width=120, drift=28, lowcut=48,
  lfo=("drift", 22, 74, "synth free", 0, 64), fx1=("univibe", 30, 60, 40, 54), sends=(30, 74), genres=("atmospheric", "idm", "dnb"))
P("dark tensn", "pad", "analog", 76, 52, 3, volume=86, amp=(54, 92, 110, 82), fenv=(48, 88, 52, 78),
  filter=("ladder", 44, 28, 82, 64), width=114, shaper=34, drift=28, lowcut=46,
  lfo=("wave", 24, 74, "filter free", 0, 1), sends=(24, 66), genres=("trap", "dnb", "atmospheric"))
P("sub drone", "pad", "analog", 28, 30, 2, volume=92, amp=(64, 96, 116, 86), fenv=(56, 92, 60, 80),
  filter=("lp24", 46, 20, 76, 48), sub=86, sub_wave="sine", width=92, drift=22,
  lfo=("drift", 20, 70, "filter free", 0, 64), sends=(20, 62), genres=("atmospheric", "idm", "dnb"))
P("angel choir", "voice", "wavetable", 3, 66, 20, volume=88, amp=(48, 92, 110, 82), fenv=(42, 88, 64, 78),
  filter=("lp12", 74, 16, 80, 64), width=116, drift=20, lowcut=52,
  fx1=("juno", 2, 84, 80), sends=(26, 72), genres=("atmospheric", "trap", "hyperpop"))
P("glass pad", "pad", "wavetable", 7, 48, 34, volume=88, amp=(42, 90, 108, 78), fenv=(36, 86, 54, 72),
  filter=("lp24", 78, 20, 84, 64), width=114, drift=20, lowcut=50,
  lfo=("drift", 28, 72, "synth free", 0, 64), fx1=("chorus", 34, 60, 56), sends=(26, 68), genres=("idm", "atmospheric", "hyperpop"))
P("blade pad", "pad", "analog", 64, 52, 4, volume=86, amp=(56, 94, 112, 86), fenv=(52, 90, 58, 82),
  filter=("ladder", 54, 24, 90, 64), width=118, drift=32, lowcut=44,
  fx1=("juno", 2, 80, 86), sends=(26, 72), genres=("synthwave", "atmospheric"))
P("vinyl pad", "pad", "sample", smp("vinyl"), 44, 5, volume=88, amp=(40, 90, 106, 76), fenv=(36, 86, 64, 70),
  filter=("lp12", 72, 14, 76, 64), width=108, drift=38, lowcut=46,
  fx1=("tape", 46, 60, 78), sends=(24, 64), genres=("lofi", "atmospheric"))
P("rainy pad", "pad", "analog", 38, 36, 3, volume=86, amp=(48, 92, 108, 80), fenv=(44, 88, 52, 74),
  filter=("lp12", 60, 14, 78, 64), width=110, drift=34, lowcut=48,
  fx1=("univibe", 28, 54, 36, 48), sends=(24, 66), genres=("lofi", "atmospheric"))
P("liquid air", "pad", "wavetable", 2, 54, 32, volume=88, amp=(38, 90, 108, 76), fenv=(34, 86, 56, 70),
  filter=("lp12", 74, 16, 82, 64), width=116, drift=20, lowcut=50,
  fx1=("juno", 1, 84, 76), sends=(28, 66), genres=("dnb", "house", "atmospheric"))
P("acid wash", "pad", "analog", 72, 44, 3, volume=86, amp=(44, 90, 108, 76), fenv=(40, 86, 54, 70),
  filter=("acid", 50, 62, 92, 64), width=114, drift=22, lowcut=46,
  lfo=("drift", 30, 74, "filter free", 0, 64), sends=(30, 64), genres=("house", "idm", "dnb"))
P("hyper cloud", "pad", "wavetable", 4, 58, 46, volume=88, amp=(30, 88, 108, 70), fenv=(26, 84, 58, 64),
  filter=("lp24", 82, 20, 86, 64), g2=("chip", 76, 34, 36), width=116, lowcut=50,
  fx1=("juno", 2, 86, 74), sends=(26, 64), genres=("hyperpop", "atmospheric"))
P("chip pad", "pad", "analog", 96, 26, 2, volume=88, amp=(28, 86, 106, 56), fenv=(24, 82, 52, 50),
  filter=("lp24", 78, 16, 82, 64), g2=("chip", 64, 40, 56), width=98, lowcut=46,
  fx1=("chorus", 34, 56, 48), sends=(22, 44), genres=("chiptune", "hyperpop"))
P("wt morph", "pad", "wavetable", 6, 48, 56, volume=88, amp=(50, 92, 110, 82), fenv=(44, 88, 56, 76),
  filter=("lp24", 68, 24, 84, 64), width=116, drift=22, lowcut=48,
  lfo=("drift", 32, 76, "synth free", 0, 64), fx1=("phaser", 30, 66, 36, 56), sends=(28, 68), genres=("idm", "atmospheric", "dnb"))
P("warm choir", "voice", "wavetable", 3, 58, 28, volume=88, amp=(46, 92, 110, 80), fenv=(40, 88, 60, 74),
  filter=("lp12", 68, 14, 80, 64), width=112, drift=24, lowcut=48,
  fx1=("tape", 38, 64, 68), sends=(24, 66), genres=("lofi", "atmospheric", "house"))

# ==============================================================================
# 14. SOUNDPLANT 2.0 EXPANSION — FX, LOOPS & PERCUSSION (+18 -> 24 total)
# ==============================================================================
P("break 8", "loop", "sample", smp("classic"), 64, 3, mode="mono", bend=7, volume=118, amp=(0, 127, 127, 16),
  fenv=(0, 64, 127, 16), filter=("lp12", 127, 0, 64, 64), fx1=("drive", 30, 82, 44),
  genres=("dnb", "house", "lofi"))
P("heat break", "loop", "sample", smp("heat"), 64, 4, mode="mono", bend=7, volume=118, amp=(0, 127, 127, 16),
  fenv=(0, 64, 127, 16), filter=("lp12", 127, 0, 64, 64), fx1=("drive", 36, 80, 50),
  genres=("dnb", "house", "idm"))
P("choke brk", "loop", "sample", smp("choke"), 64, 4, mode="mono", bend=7, volume=118, amp=(0, 127, 127, 16),
  fenv=(0, 64, 127, 16), filter=("lp12", 127, 0, 64, 64), fx1=("tape", 34, 72, 56),
  genres=("lofi", "dnb", "idm"))
P("ecstasy bk", "loop", "sample", smp("ecstasy"), 64, 4, mode="mono", bend=7, volume=118, amp=(0, 127, 127, 16),
  fenv=(0, 64, 127, 16), filter=("lp12", 127, 0, 64, 64), fx1=("drive", 32, 82, 46),
  genres=("house", "dnb", "hyperpop"))
P("noise rise", "fx", "analog", 64, 0, 1, bend=4, volume=106, amp=(68, 96, 114, 72), fenv=(76, 94, 112, 68),
  filter=("bp12", 42, 62, 122, 64), g2=("noise", 64, 108, 120), width=106, lowcut=44,
  sends=(30, 62), genres=("house", "dnb", "trap", "synthwave"))
P("downlifter", "fx", "analog", 64, 0, 1, bend=8, volume=108, amp=(0, 104, 0, 74), fenv=(0, 96, 0, 68),
  filter=("lp24", 44, 54, 122, 64), g2=("noise", 64, 96, 110), env_mod=16, env_dst="pitch", width=102, lowcut=36,
  sends=(34, 64), genres=("house", "dnb", "trap", "synthwave"))
P("acid laser", "fx", "analog", 64, 0, 1, mode="mono", bend=8, volume=110, amp=(0, 52, 0, 26), fenv=(0, 40, 0, 22),
  filter=("acid", 58, 96, 122, 48), env_mod=124, env_dst="pitch", shaper=56,
  sends=(38, 28), genres=("house", "idm", "dnb"))
P("8bit coin", "fx", "analog", 104, 0, 1, mode="mono", bend=4, volume=108, amp=(0, 44, 0, 18), fenv=(0, 32, 0, 14),
  filter=("lp24", 106, 12, 84, 64), g2=("chip", 76, 42, 92), env_mod=110, env_dst="pitch",
  sends=(20, 18), genres=("chiptune", "hyperpop"))
P("8bit jump", "fx", "analog", 96, 0, 1, mode="mono", bend=8, volume=108, amp=(0, 48, 0, 18), fenv=(0, 36, 0, 14),
  filter=("lp24", 100, 18, 86, 64), g2=("chip", 64, 54, 98), env_mod=126, env_dst="pitch",
  sends=(18, 14), genres=("chiptune", "hyperpop"))
P("glitch zap", "fx", "fm", 14, 84, 72, mode="mono", bend=8, volume=110, amp=(0, 44, 0, 22), fenv=(0, 32, 0, 18),
  filter=("hp12", 48, 44, 108, 64), env_mod=124, env_dst="pitch", width=92,
  fx1=("sampler", 56, 76, 72), sends=(36, 30), genres=("idm", "hyperpop", "dnb"))
P("fm metal", "fx", "fm", 17, 92, 78, bend=8, volume=108, amp=(0, 62, 14, 42), fenv=(0, 48, 8, 34),
  filter=("bp12", 82, 48, 96, 64), width=94, lowcut=48,
  fx1=("ring", 60, 80, 64), sends=(34, 44), genres=("idm", "hyperpop", "dnb"))
P("sub boom", "fx", "analog", 0, 0, 1, mode="mono", bend=8, volume=126, amp=(0, 104, 0, 66), fenv=(0, 84, 0, 56),
  filter=("lp12", 48, 12, 76, 20), sub=116, sub_wave="sine", env_mod=120, env_dst="pitch", shaper=52,
  genres=("trap", "dnb", "atmospheric"))
P("vinyl bed", "fx", "sample", smp("vinyl"), 0, 0, volume=100, amp=(20, 96, 114, 60), fenv=(16, 86, 108, 54),
  filter=("hp12", 52, 8, 70, 64), width=96, lowcut=50,
  fx1=("tape", 44, 60, 74), sends=(12, 34), genres=("lofi", "atmospheric"))
P("sweep fx", "fx", "sample", smp("sweep"), 0, 0, volume=112, amp=(16, 98, 92, 66), fenv=(14, 88, 96, 60),
  filter=("lp12", 104, 12, 76, 64), width=102, lowcut=36,
  sends=(28, 54), genres=("house", "synthwave", "dnb", "trap"))
P("scifi ping", "fx", "modal", 3, 88, 38, bend=8, volume=116, amp=(0, 76, 0, 54), fenv=(0, 58, 0, 44),
  filter=("lp24", 98, 28, 94, 64), width=100, lowcut=32,
  fx1=("phaser", 48, 80, 54, 64), sends=(44, 52), genres=("idm", "atmospheric", "synthwave"))
P("robot talk", "fx", "wavetable", 3, 62, 72, mode="mono", bend=8, volume=108, amp=(0, 60, 42, 28),
  fenv=(0, 46, 16, 24), filter=("bp12", 72, 58, 108, 64), g2=("x-mod", 71, 64, 72), width=88, lowcut=40,
  fx1=("ring", 54, 78, 62), sends=(32, 32), genres=("idm", "hyperpop", "dnb"))
P("noise hit", "fx", "analog", 64, 0, 1, bend=4, volume=110, amp=(0, 46, 0, 24), fenv=(0, 34, 0, 20),
  filter=("hp12", 54, 34, 102, 64), g2=("noise", 64, 114, 120), width=96, lowcut=44,
  sends=(34, 46), genres=("house", "dnb", "trap", "idm"))
P("cyber ping", "fx", "fm", 12, 74, 68, bend=5, volume=108, amp=(0, 58, 0, 38), fenv=(0, 44, 0, 32),
  filter=("lp24", 100, 22, 92, 64), width=94, lowcut=50,
  fx1=("juno", 2, 86, 56), sends=(42, 48), genres=("idm", "atmospheric", "hyperpop"))
