#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""SoundPlant's resource region (fm1-base's device/res.c; fm1.toml resources): what the firmware keeps out of its image,
written by the installer after an update and read in place. Its sections:
  N9S1  the 909 cymbals' samples (tools/gen_909res.py: dsp/d909.c reads them)
  LFL1  the biggest face L, its tables and glyphs (tools/gen_font.py in_region: app/gfx_soundplant.c soundplant_face_load;
        large type's sizes are that face shrunk as it is drawn)
  LFM1  the knob values' face M, the same
  LFB1  the headers' face B, the same
  LFX1  the small face XS (labels, units, hints), the same
  WTB1  the wavetable engine's nine tables (tools/gen_wavetables.py in_region: dsp/synth.c reads them)
  DMS1  the built-in demo songs (app/builtin_songs.h: app/project.c reads them)
  KIT1  the factory drum kits (tools/gen_kits.py: app/pages.c & app/ui.c read them)
  HLP1  the button help cards (app/pages.c & app/ui.c read them)
  PRS1  the factory presets (tools/gen_presets.py: dsp/synth.c reads them)
  RPG1  the Bard RPG 4-bpp sprites (tools/gen_rpg.py: app/garden.c reads them)
The payload (little-endian): u32 magic "LRS1", u16 count, u16 0; count entries of u32 tag, u32 offset (from the
payload's start), u32 length; the sections, each 4-aligned. Deterministic: the same bytes every run.

  gen_res.py OUT.bin
"""
import re
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
import gen_909res  # noqa: E402
import gen_font  # noqa: E402
import gen_kits  # noqa: E402
import gen_presets  # noqa: E402
import gen_rpg  # noqa: E402
import gen_wavetables  # noqa: E402
import make_demo_songs  # noqa: E402

MAGIC = 0x3153524C                                # "LRS1"


def tag(s): return struct.unpack("<I", s.encode())[0]


def demos_blob():
    """DMS1: u16 count, u16 0; count * 40-byte headers (name[13], pad[3], u32 data_off, u16 set_n, pat_n, set_raw, 0,
    u32 pat_raw, crc, pat_crc); song data blobs (4-aligned)."""
    songs = make_demo_songs.parse((ROOT / "app" / "builtin_songs.h").read_text())
    head_sz = 4 + 40 * len(songs)
    hdrs, body, at = bytearray(), bytearray(), head_sz
    for s in songs:
        nm = s["name"].encode("ascii")[:12]
        nm += b"\0" * (13 - len(nm))
        d = s["data"]
        hdrs += nm + b"\0\0\0" + struct.pack(
            "<IHHHHIII", at, s["set_n"], s["pat_n"], s["set_raw"], 0, s["pat_raw"], s["crc"], s["pat_crc"]
        )
        pad = (-len(d)) % 4
        body += d + b"\0" * pad
        at += len(d) + pad
    return struct.pack("<HH", len(songs), 0) + bytes(hdrs) + bytes(body)


def kits_blob():
    """KIT1: u16 count, u16 0; count * 12-byte NUL-padded names; count * 11 * 13 bytes of key settings."""
    kits = gen_kits.KITS
    names = bytearray()
    data = bytearray()
    for name, keys in kits:
        b = name.encode("ascii")[:11]
        names += b + b"\0" * (12 - len(b))
        for k in keys:
            data += bytes(gen_kits.key_bytes(k))
    return struct.pack("<HH", len(kits), 0) + bytes(names) + bytes(data)


def _parse_enum(path, first_sym):
    text = re.sub(r"/\*.*?\*/|//[^\n]*", " ", Path(path).read_text(), flags=re.S)
    m = re.search(rf"enum\s*\{{\s*({first_sym}\b[^}}]*)\}}", text)
    if not m:
        raise SystemExit(f"gen_res: enum starting with {first_sym} not found in {path}")
    out, val = {}, 0
    for item in m.group(1).split(","):
        item = item.strip()
        if not item:
            continue
        if "=" in item:
            k, v = [x.strip() for x in item.split("=", 1)]
            val = int(v, 0)
        else:
            k = item
        out[k] = val
        val += 1
    return out


CARDS = [
    ("B_SEQ", ["P_BAR"], "Bars", "Hold SEQ and press black key 1-4 to jump to that bar.",
     "Hold two to loop them. Tap one twice to loop it."),
    ("B_SEQ", ["P_MOD"], "MOD lanes", "Each lane moves a knob over the pattern's steps. Tap a step for",
     "a value, hold it and turn KNOB 4. SEL adds lanes; ALGO picks one."),
    ("B_SEQ", None, "Steps", "The white keys are the bar's 16 steps. Hold SEQ and play notes,",
     "then press steps to write them. Hold several to edit them all."),
    ("B_EDIT", ["P_STEPS", "P_BAR"], "Lock", "Hold a step and press EDIT, ENV, FX or LFO for its knobs.",
     "Turn one to lock it. Hold SEL and turn it to clear."),
    ("B_EDIT", ["P_SLICES"], "Slices", "Press a key or turn PRESETS to choose a slice.",
     "Hold its key and press OCT+ to split it, OCT- to merge it back."),
    ("B_EDIT", None, "Engine", "Press PRESET for the next sound.",
     "Hold EDIT to play the keys or turn ALGORITHM for the engine."),
    ("B_ENV", None, "Envelope", "The amp's envelope, the filter, its envelope.",
     "Press PRESET on Filter for its type. A kit's key pages come first."),
    ("B_FX", None, "Effects", "Insert 1 and 2, Sends, Throws: keys throw.",
     "Press PRESET for the next effect, SEL for them all."),
    ("B_LFO", None, "LFO", "Type, then its first three knobs.", "Turn SELECT for its fourth and fifth."),
    ("B_ARP", None, "Players", "Arp, strum, hold or random; last page, Weave.",
     "Random: tap steps for slots, hold one and press SEQ for the pool."),
    ("B_ARP", ["P_STEPS", "P_BAR"], "Tricks", "Hold a step and press ARP. Turn KNOB 1 and 3 for its tricks,",
     "KNOB 2 and 4 for their values. Let go of the step when done."),
    ("B_GLO", ["P_MFILT"], "Master filter", "KNOB 1 drums, KNOB 2 melodic, KNOB 3 the whole mix.",
     "Left a low-pass, right a high-pass. KNOB 4: resonance."),
    ("B_GLO", None, "Mix", "Black keys mute the sound, SEL held: wet only. Hold: solo.",
     "A kit's key held: white keys its sounds. SEL: projects."),
    ("B_HOME", ["P_GARDEN"], "Beat Machine", "Black 1-8 mute; White 1-8 tap reroll, hold lock.",
     "W9 fill, W10 swap sound, W11 break/drop, W12 roll beat."),
    ("B_HOME", None, "Arrange", "White keys are scenes, black keys mute notes.",
     "Hold HOME: REC undo, PLAY redo, KNOB 3 morph, white 1 to 3 loads."),
    ("B_SEL", ["P_CHARACTER", "P_INSERT", "P_FX1", "P_FX2", "P_MASTER2"], "Effects",
     "Every effect, then its extras. Press SEL on one to use it.", "Dimmed: no memory left for it."),
    ("B_SEL", None, "Lists", "Actions, then knobs. Press SEL to run one.",
     "Turn SELECT to move, ALGORITHM to change it."),
    ("B_SAVE", ["P_STEPS", "P_BAR"], "Save", "Tap to save. Hold a step and press SEL to clear its locks.",
     "Hold SAVE and press white key 1 to 3 to save to that slot."),
    ("B_SAVE", ["P_ENGINE", "P_PLAY", "P_PLAY2", "P_SUB", "P_OSC2", "P_KMOD", "P_SLICES", "P_ENV", "P_ENV2",
                "P_KITF", "P_FILTER", "P_CHARACTER", "P_INSERT", "P_LFO", "P_LFO2"],
     "Save", "Tap to save the project.",
     "Hold SAVE and press a white key to save the sound as a preset."),
    ("B_SAVE", None, "Save", "Tap to save now. SoundPlant also saves when stopped and quiet.",
     "Hold SAVE and press white key 1 to 3 to save to that slot."),
    ("B_REC", None, "Recording", "While playing, tap REC to record. Tap again to stop.",
     "Stopped: tap REC to write steps, or hold it to set up recording."),
    ("B_PLAY", ["P_SONG"], "Play", "Press to play the song from the slot picked, again to stop.",
     "For the top, use PLAY SONG on SEL."),
    ("B_PLAY", None, "Play", "Press to start or stop, twice quickly to start from the top.",
     "Hold HOME and press PLAY to redo."),
    ("B_OCTDN", ["P_STEPS", "P_BAR"], "Bar", "Press for the bar before. Hold a step and press to nudge it earlier.",
     "In step record, press to step back."),
    ("B_OCTUP", ["P_STEPS", "P_BAR"], "Bar", "Press for the next bar. Hold a step and press to nudge it later.",
     "In step record, press to step on."),
    ("B_OCTDN", ["P_SLICES"], "Octave", "Press for the keys an octave lower.",
     "Hold a slice's key and press to merge it back."),
    ("B_OCTUP", ["P_SLICES"], "Octave", "Press for the keys an octave higher.",
     "Hold a slice's key and press to split it."),
    ("B_OCTDN", None, "Octave", "Press for the keys an octave lower.", None),
    ("B_OCTUP", None, "Octave", "Press for the keys an octave higher.", None),
]


def cards_blob():
    """HLP1: u16 count, u16 0; count * 20-byte entries (u8 btn, pad[3], u32 pages_lo, u32 pages_hi,
    u16 title_off, u16 l1_off, u16 l2_off (0=none), u16 0); NUL-terminated string pool (offset 0 unused)."""
    btns = _parse_enum(ROOT / "base" / "include" / "plat.h", "B_FX")
    pages = _parse_enum(ROOT / "app" / "pages.c", "P_ARRANGE")
    pool, seen = bytearray(b"\0"), {}

    def intern(s):
        if s is None:
            return 0
        if s not in seen:
            seen[s] = len(pool)
            pool.extend(s.encode("ascii") + b"\0")
        return seen[s]

    recs = bytearray()
    for btn_s, pg_list, title, l1, l2 in CARDS:
        if pg_list is None:
            mask = (1 << 64) - 1
        else:
            mask = 0
            for p in pg_list:
                mask |= 1 << pages[p]
        recs += struct.pack(
            "<B3xIIHHHH", btns[btn_s], mask & 0xFFFFFFFF, mask >> 32, intern(title), intern(l1), intern(l2), 0
        )
    return struct.pack("<HH", len(CARDS), 0) + bytes(recs) + bytes(pool)


def payload():
    sections = [
        ("N9S1", gen_909res.payload()),
        ("LFL1", gen_font.in_region("L")),
        ("LFM1", gen_font.in_region("M")),
        ("LFB1", gen_font.in_region("B")),
        ("LFX1", gen_font.in_region("XS")),
        ("WTB1", gen_wavetables.in_region()),
        ("DMS1", demos_blob()),
        ("KIT1", kits_blob()),
        ("HLP1", cards_blob()),
        ("PRS1", gen_presets.blob()),
        ("RPG1", gen_rpg.blob()),
    ]
    head = 8 + 12 * len(sections)
    out, at, table = b"", head, b""
    for t, b in sections:
        b += bytes(-len(b) % 4)
        table += struct.pack("<III", tag(t), at, len(b))
        out += b
        at += len(b)
    return struct.pack("<IHH", MAGIC, len(sections), 0) + table + out


def main(argv):
    if len(argv) != 2:
        raise SystemExit(__doc__)
    p = payload()
    Path(argv[1]).parent.mkdir(parents=True, exist_ok=True)
    Path(argv[1]).write_bytes(p)
    print(f"  ok    the resource region: {len(p)} B (909 cymbals, four faces, wavetables, demos, kits, cards, presets)")


if __name__ == "__main__":
    main(sys.argv)
