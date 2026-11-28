# SPDX-License-Identifier: MPL-2.0
"""Curated factory presets for SoundPlant's unified EG_FLORA modular synth engine.
Covers all 6 Gen 1 sources (analog, wavetable, fm, chord, modal, sample), Gen 2 layering/X-Mod,
pre-filter wavefolder, 18 dB diode Acid filter, bipolar Env>Mod, and insert FX."""
from lib import P, smp

# ---- BASS (analog, acid, fm, wavetable) --------------------------------------------------
P("sub", "bass", "analog", 8, 12, 1, mode="mono", volume=122, amp=(0, 72, 118, 34), fenv=(0, 58, 20, 32),
  filter=("lp24", 66, 18, 76, 40), sub=96, sub_wave="sine", drift=0, genres=("house", "techno", "dnb"))
P("acid 303", "bass", "analog", 64, 0, 1, mode="legato", glide=24, amp=(0, 62, 70, 28), fenv=(0, 48, 0, 26),
  filter=("acid", 48, 86, 116, 40), shaper=32, env_mod=80, env_dst="shape", fx1=("drive", 46, 84, 70),
  genres=("acid", "techno"))
P("acid sqr", "bass", "analog", 96, 0, 1, mode="legato", glide=28, amp=(0, 58, 60, 26), fenv=(0, 44, 0, 24),
  filter=("acid", 42, 96, 120, 48), shaper=44, fx1=("rat", 38, 76, 56), genres=("acid", "techno"))
P("reese", "bass", "analog", 64, 68, 5, mode="legato", glide=34, amp=(0, 70, 120, 46), fenv=(12, 76, 48, 46),
  filter=("lp24", 62, 34, 84, 52), g2=("sub", 64, 72, 68), width=78, shaper=36, drift=26,
  fx1=("chorus", 36, 54, 64), genres=("dnb", "dubstep"))
P("fm donk", "bass", "fm", 3, 72, 24, mode="mono", amp=(0, 52, 24, 24), fenv=(0, 38, 0, 20),
  filter=("lp12", 86, 16, 92, 50), sub=64, env_mod=110, env_dst="timbre", genres=("house", "garage"))
P("fold bass", "bass", "analog", 20, 18, 1, mode="mono", amp=(0, 64, 92, 30), fenv=(0, 50, 12, 28),
  filter=("ladder", 58, 46, 100, 48), shaper=96, env_mod=104, env_dst="shape", sub=80, genres=("electro", "techno"))
P("wt growl", "bass", "wavetable", 2, 42, 66, mode="mono", glide=18, amp=(0, 66, 108, 34), fenv=(0, 56, 20, 30),
  filter=("lp24", 64, 42, 98, 50), g2=("sub", 64, 24, 72), env_mod=108, env_dst="timbre", shaper=40,
  genres=("dnb", "electro"))
P("808 boom", "bass", "analog", 0, 0, 1, mode="mono", glide=26, amp=(0, 96, 0, 66), fenv=(0, 18, 0, 18),
  filter=("lp12", 46, 10, 80, 20), env_mod=96, env_dst="pitch", shaper=28, genres=("hiphop", "trap"))

# ---- KEYS & EPIANO (fm, wavetable, analog, modal) ----------------------------------------
P("epiano", "keys", "fm", 1, 52, 96, amp=(0, 86, 42, 48), fenv=(0, 68, 16, 44),
  filter=("lp12", 92, 8, 86, 64), width=42, env_mod=96, env_dst="timbre", drift=20,
  fx1=("juno", 0, 0, 48), sends=(12, 28), genres=("lofi", "house", "neosoul"))
P("wurli", "keys", "fm", 5, 44, 52, amp=(0, 82, 54, 42), fenv=(0, 64, 22, 38),
  filter=("lp12", 84, 14, 82, 64), shaper=26, drift=24, lfo=("wobble", 88, 64, 88, 64, 0),
  fx1=("drive", 24, 72, 44), sends=(10, 24), genres=("lofi", "soul"))
P("glass wt", "keys", "wavetable", 7, 36, 24, amp=(0, 82, 60, 56), fenv=(0, 66, 20, 48),
  filter=("lp24", 96, 20, 88, 72), width=68, env_mod=94, env_dst="timbre", sends=(18, 36),
  genres=("ambient", "synthpop"))
P("tape keys", "keys", "analog", 44, 28, 3, amp=(6, 80, 74, 52), fenv=(4, 72, 30, 48),
  filter=("ladder", 76, 18, 86, 64), width=56, drift=48, fx1=("tape", 44, 68, 84), sends=(16, 30),
  genres=("lofi", "ambient"))
P("clav", "keys", "analog", 112, 10, 1, amp=(0, 56, 16, 22), fenv=(0, 48, 0, 22),
  filter=("lp12", 82, 38, 102, 72), g2=("noise", 78, 118, 22), shaper=24, genres=("funk", "house"))
P("organ", "keys", "chord", 0, 64, 18, amp=(0, 64, 120, 24), fenv=(0, 64, 127, 24),
  filter=("lp12", 96, 10, 64, 64), width=48, fx1=("univibe", 48, 56, 68), sends=(8, 24),
  genres=("house", "gospel"))

# ---- CHORDS & STABS (chord, analog, wavetable) -------------------------------------------
P("deep stab", "chord", "chord", 3, 64, 60, amp=(4, 72, 64, 52), fenv=(0, 56, 18, 44),
  filter=("lp24", 66, 36, 98, 64), width=84, drift=24, fx1=("juno", 1, 0, 64), fx2=("delay", 70, 54, 58, 64),
  sends=(24, 34), genres=("house", "techno", "dub"))
P("in key pad", "chord", "chord", 16, 72, 48, amp=(48, 88, 104, 82), fenv=(42, 86, 56, 76),
  filter=("lp12", 78, 22, 88, 64), width=96, drift=32, fx1=("chorus", 42, 60, 72), sends=(22, 48),
  genres=("ambient", "house", "generative"))
P("cond stab", "stab", "chord", 17, 64, 74, amp=(0, 52, 20, 32), fenv=(0, 44, 0, 28),
  filter=("lp24", 58, 44, 110, 64), width=76, shaper=26, sends=(32, 24), genres=("dub", "house"))
P("rave stab", "stab", "chord", 2, 64, 68, amp=(0, 48, 18, 30), fenv=(0, 42, 0, 26),
  filter=("acid", 64, 58, 112, 64), g2=("noise", 76, 116, 26), width=82, shaper=38, sends=(24, 24),
  genres=("rave", "house", "techno"))
P("brass stab", "brass", "analog", 64, 42, 5, amp=(18, 72, 92, 40), fenv=(24, 68, 44, 38),
  filter=("ladder", 68, 28, 100, 64), width=68, drift=32, shaper=20, genres=("synthpop", "funk"))
P("neo chord", "chord", "chord", 4, 68, 28, amp=(10, 82, 72, 58), fenv=(8, 74, 24, 52),
  filter=("lp12", 82, 16, 86, 64), width=88, drift=38, fx1=("tape", 34, 64, 76), sends=(18, 36),
  genres=("lofi", "neosoul"))

# ---- LEADS (analog, wavetable, fm, x-mod) ------------------------------------------------
P("supersaw", "lead", "analog", 64, 58, 7, amp=(4, 72, 116, 48), fenv=(0, 64, 80, 44),
  filter=("lp24", 104, 18, 84, 64), width=92, sub=44, drift=18, sends=(22, 34), genres=("trance", "synthpop"))
P("sync lead", "lead", "analog", 64, 12, 1, mode="legato", glide=22, amp=(0, 68, 112, 36), fenv=(0, 56, 24, 34),
  filter=("lp24", 96, 36, 92, 64), g2=("x-mod", 76, 108, 74), env_mod=108, env_dst="gen 2", shaper=26,
  sends=(24, 20), genres=("electro", "synthpop"))
P("west lead", "lead", "analog", 0, 8, 1, mode="legato", glide=18, amp=(0, 66, 98, 36), fenv=(0, 54, 12, 32),
  filter=("lp12", 96, 26, 94, 64), shaper=108, env_mod=106, env_dst="shape", drift=24, sends=(22, 28),
  genres=("modular", "ambient", "techno"))
P("wt lead", "lead", "wavetable", 1, 52, 58, mode="legato", glide=20, amp=(0, 70, 108, 38), fenv=(0, 58, 26, 36),
  filter=("lp24", 88, 32, 96, 64), g2=("analog", 76, 64, 42), width=58, env_mod=102, env_dst="timbre",
  sends=(20, 26), genres=("synthpop", "dnb"))
P("fm lead", "lead", "fm", 4, 68, 48, mode="legato", glide=16, amp=(0, 64, 96, 34), fenv=(0, 52, 18, 32),
  filter=("lp12", 102, 20, 88, 64), env_mod=96, env_dst="timbre", sends=(24, 22), genres=("synthpop", "electro"))
P("acid lead", "lead", "analog", 80, 16, 2, mode="legato", glide=26, amp=(0, 64, 88, 34), fenv=(0, 50, 10, 30),
  filter=("acid", 56, 88, 114, 64), shaper=40, sends=(28, 20), genres=("acid", "techno"))

# ---- PADS & STRINGS (analog, wavetable, chord, modal) ------------------------------------
P("warm pad", "pad", "analog", 72, 48, 5, amp=(64, 92, 110, 88), fenv=(58, 92, 64, 84),
  filter=("ladder", 64, 26, 92, 64), g2=("analog", 76, 28, 40), width=96, drift=38,
  lfo=("wave", 36, 78, "filter free", 0, 1), fx1=("juno", 2, 0, 84), sends=(24, 54), genres=("ambient", "house"))
P("wt drift", "pad", "wavetable", 4, 44, 46, amp=(60, 90, 108, 86), fenv=(54, 90, 60, 82),
  filter=("lp12", 78, 22, 88, 64), width=108, drift=28, lfo=("drift", 28, 64, "synth free", 2, 64),
  fx1=("chorus", 40, 64, 76), sends=(28, 58), genres=("ambient", "generative"))
P("vocal pad", "voice", "wavetable", 3, 56, 32, amp=(54, 88, 106, 82), fenv=(48, 86, 54, 78),
  filter=("bp12", 74, 42, 86, 64), g2=("noise", 82, 0, 18), width=92, drift=26,
  lfo=("wave", 32, 76, "synth free", 2, 1), sends=(24, 52), genres=("ambient", "lofi"))
P("strings", "strings", "analog", 64, 52, 7, amp=(52, 86, 114, 78), fenv=(44, 84, 70, 74),
  filter=("lp12", 86, 14, 80, 64), width=102, drift=30, lowcut=36, fx1=("juno", 2, 0, 92), sends=(18, 48),
  genres=("synthpop", "ambient", "house"))
P("spiral pad", "pad", "wavetable", 5, 30, 84, amp=(58, 92, 104, 88), fenv=(52, 90, 52, 84),
  filter=("lp24", 72, 34, 92, 64), width=112, env_mod=96, env_dst="timbre", fx1=("phaser", 36, 64, 72),
  sends=(30, 56), genres=("ambient", "dub"))
P("choir", "voice", "wavetable", 3, 74, 18, amp=(56, 90, 112, 82), fenv=(48, 88, 66, 78),
  filter=("lp12", 82, 24, 82, 64), g2=("analog", 76, 0, 34), width=96, drift=24, fx1=("chorus", 32, 58, 72),
  sends=(20, 56), genres=("ambient", "cinematic"))

# ---- PLUCKS, BELLS & PHYSICAL MODAL (modal, fm, analog) ----------------------------------
P("marimba", "pluck", "modal", 1, 68, 38, amp=(0, 74, 0, 52), fenv=(0, 60, 0, 44),
  filter=("lp12", 112, 8, 72, 64), width=64, sends=(24, 34), genres=("ambient", "generative", "house"))
P("nylon", "pluck", "modal", 0, 58, 34, amp=(0, 82, 0, 56), fenv=(0, 64, 0, 48),
  filter=("lp12", 104, 10, 76, 64), width=52, drift=18, sends=(22, 36), genres=("lofi", "ambient", "generative"))
P("wine glass", "bell", "modal", 2, 76, 18, amp=(10, 94, 0, 74), fenv=(8, 82, 0, 66),
  filter=("lp12", 118, 12, 72, 64), width=84, sends=(30, 54), genres=("ambient", "generative"))
P("tubular", "bell", "modal", 3, 86, 22, amp=(0, 96, 0, 76), fenv=(0, 80, 0, 66),
  filter=("lp12", 120, 10, 74, 64), width=92, sends=(28, 52), genres=("ambient", "techno"))
P("bamboo", "voice", "modal", 4, 62, 26, amp=(18, 80, 92, 52), fenv=(16, 72, 48, 48),
  filter=("lp12", 96, 16, 78, 64), width=56, drift=28, lfo=("wobble", 88, 72, 64, 40, 0),
  sends=(26, 46), genres=("ambient", "lofi", "generative"))
P("tabla", "drum", "modal", 5, 74, 48, amp=(0, 66, 0, 44), fenv=(0, 46, 0, 36),
  filter=("lp12", 110, 18, 82, 64), env_mod=84, env_dst="pitch", width=48, sends=(20, 26),
  genres=("world", "techno", "generative"))
P("fm bell", "bell", "fm", 21, 74, 104, amp=(0, 92, 0, 72), fenv=(0, 74, 0, 64),
  filter=("lp12", 116, 10, 76, 64), width=76, env_mod=92, env_dst="timbre", sends=(28, 52),
  genres=("ambient", "electro", "generative"))
P("arp pluck", "pluck", "analog", 64, 24, 3, amp=(0, 54, 0, 38), fenv=(0, 46, 0, 34),
  filter=("lp24", 54, 34, 106, 64), width=68, drift=18, sends=(32, 28), genres=("house", "trance", "generative"))
P("buchla", "pluck", "analog", 0, 10, 1, amp=(0, 64, 0, 46), fenv=(0, 52, 0, 40),
  filter=("lp12", 78, 22, 92, 64), shaper=116, env_mod=116, env_dst="shape", width=40, sends=(36, 44),
  genres=("modular", "generative", "ambient"))

# ---- FX & TEXTURE (x-mod, wavetable, modal, noise) ---------------------------------------
P("ring sci", "fx", "fm", 19, 86, 64, amp=(8, 84, 54, 68), fenv=(4, 72, 20, 60),
  filter=("bp12", 78, 62, 98, 64), g2=("x-mod", 71, 20, 92), width=92,
  lfo=("drift", 58, 78, "filter free", 0, 64), sends=(38, 48), genres=("techno", "electro", "fx"))
P("zap", "fx", "analog", 32, 0, 1, mode="mono", amp=(0, 48, 0, 28), fenv=(0, 36, 0, 24),
  filter=("acid", 64, 88, 114, 48), env_mod=126, env_dst="pitch", shaper=56, sends=(30, 24),
  genres=("electro", "techno", "fx"))
P("wind", "fx", "analog", 0, 0, 1, amp=(54, 92, 96, 86), fenv=(48, 88, 60, 82),
  filter=("bp12", 64, 78, 88, 48), g2=("noise", 72, 0, 110), volume=88, width=80,
  lfo=("drift", 26, 72, "filter free", 0, 64), sends=(24, 64), genres=("ambient", "fx"))
P("wt glitch", "fx", "wavetable", 8, 64, 96, amp=(0, 58, 24, 42), fenv=(0, 46, 0, 36),
  filter=("hp12", 52, 54, 100, 64), g2=("x-mod", 80, 60, 76), env_mod=114, env_dst="timbre", width=88,
  sends=(34, 38), genres=("glitch", "techno", "fx"))

# ---- SAMPLE / SLICE / GRANULAR (sample) --------------------------------------------------
P("sample", "keys", "sample", smp("piano"), 0, 0, amp=(0, 84, 80, 52), fenv=(0, 64, 127, 44),
  filter=("lp12", 120, 0, 64, 64), sends=(12, 24), genres=("lofi", "house"))
P("break 16", "loop", "sample", smp("classic"), 64, 4, mode="mono", amp=(0, 127, 127, 16), fenv=(0, 64, 127, 16),
  filter=("lp12", 127, 0, 64, 64), genres=("dnb", "jungle", "hiphop"))
P("grain cloud", "pad", "sample", smp("bowl"), 42, 5, amp=(48, 92, 108, 86), fenv=(40, 88, 64, 80),
  filter=("lp12", 96, 16, 78, 64), width=92, sends=(32, 60), genres=("ambient", "generative"))
