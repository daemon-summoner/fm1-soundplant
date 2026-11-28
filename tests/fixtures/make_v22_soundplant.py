#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""tests/fixtures/store_v22_soundplant.bin: a project as SoundPlant saved it at its own format 22, before it took
upstream's format numbers (upstream's 22 is knit's Osc 2 page; SoundPlant's 22 was polish). That file is upstream's
format 21 layout (tracks without TP_O2WAVE and TP_O2SHAPE, a 16-value master) with three bytes of SoundPlant's:
master[3] the polish, rsv[8] KNOB GLIDE's bars, rsv[3] bit 2 MOTION still. No build of that format exists any more, so
the file is store_v21.bin (the tracks, patterns, presets and user kit of tests/fixtures/make_v21.xy) with its settings'
format word made 22 and those three bytes set: polish 77, glide 5 bars, motion still. The header is stored raw, so
these are the bytes such a build writes. tests/scenarios/migrate.xy loads it.
  python3 tests/fixtures/make_v22_soundplant.py"""
import struct
from pathlib import Path

HERE = Path(__file__).resolve().parent
OBJ_SETTINGS = 2            # app.h OBJ_PROJ0: slot 1's settings object (the store file: a length, then the bytes, per object)
SET_FORMAT, SET_RSV, SET_MASTER = 4, 32, 42
POLISH, GLIDE_BARS, MOTION_STILL = 77, 5, 2

src = (HERE / "store_v21.bin").read_bytes()
objs, at = [], 0
while at < len(src):
    (n,) = struct.unpack_from("<i", src, at)
    at += 4
    objs.append(src[at : at + max(n, 0)] if n >= 0 else None)
    at += max(n, 0)
assert at == len(src), "store_v21.bin: not whole store objects"

s = bytearray(objs[OBJ_SETTINGS])
assert struct.unpack_from("<II", s, 0) == (0x384D4F4C, 21), "slot 1's settings are not a format 21 project's"
assert s[SET_MASTER + 3] == 0 and s[SET_RSV + 3] & MOTION_STILL == 0, "store_v21.bin already carries these bytes"
struct.pack_into("<I", s, SET_FORMAT, 22)
s[SET_MASTER + 3] = POLISH
s[SET_RSV + 8] = GLIDE_BARS
s[SET_RSV + 3] |= MOTION_STILL
objs[OBJ_SETTINGS] = bytes(s)

out = bytearray()
for o in objs:
    out += struct.pack("<i", -1 if o is None else len(o)) + (o or b"")
(HERE / "store_v22_soundplant.bin").write_bytes(out)
