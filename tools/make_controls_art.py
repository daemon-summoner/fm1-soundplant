#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The controls guide poster (docs/img/controls.svg): the FM-1 drawn once, a card per control joined to it by leader
lines, then holds, keys per page, button pages and the rest. Every word is in GUIDE and the tables above it; the text is
outlined with make_readme_art's font reader and measured, and a string that does not fit exits 1 naming it.
  python3 tools/make_controls_art.py [OUT.svg]   (the same bytes on every run)"""

import itertools
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import make_readme_art as art

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs" / "img" / "controls.svg"

BG, PANEL, PANEL2, LINE, TEXT, MUTED = art.BG, art.PANEL, art.PANEL2, art.LINE, art.TEXT, art.MUTED
SECTION = {
    "device": art.INKS[0],
    "shift": art.INKS[3],
    "keys": art.INKS[7],
    "pages": art.INKS[2],
    "keep": art.INKS[6],
}
USE, HOLD, TXT, KV, CHIPS = "use", "hold", "txt", "kv", "chips"

# ---- the hardware -------------------------------------------------------------------------------------------------------
BUTTONS_TOP = ("FX", "SEL", "ENV", "LFO", "EDIT", "GLO")
BUTTONS_BOTTOM = ("HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC")
ENCODERS = ("MASTER", "SELECT", "PRESETS", "ALGORITHM")
KNOBS = ("KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4")
OCTAVES = ("OCT-", "OCT+")
WHITE_KEYS = 16
# black key N stands over the gap after this white key (counted from 1): groups of 3, 2, 3, 2 and 1
BLACK_AFTER_WHITE = (1, 2, 3, 5, 6, 8, 9, 10, 12, 13, 15)


def kvs(*pairs):
    return [(KV, a, b) for a, b in pairs]


# ---- the words ------------------------------------------------------------------------------------------------------------
GUIDE = {
    "title": "SoundPlant controls guide for the FM-1",
    "name": ("FM-1 CONTROLS", "SoundPlant"),
    "tagline": "Every button, knob and key: what it does, what a hold does, and where each page lives.",
    "legend": [
        (USE, "press, tap or turn"),
        (HOLD, "hold it, then use something else"),
    ],
    "legend_note": "SELECT is the big knob, SEL the button. White keys 1-16 and black keys 1-11 count from the left.",
    "footer": "Hold any button except HOME for about a second and the FM-1 shows that button's own help card.",
    "device_alt": (
        "The FM-1: knobs MASTER and SELECT over PRESETS and ALGORITHM with OCT- and OCT+ below, a 240 x 240 screen, "
        "KNOB 1-4 at top right, a grid of 12 buttons (FX SEL ENV LFO EDIT GLO over HOME SAVE ARP SEQ PLAY REC), "
        "and 27 keys: 16 white and 11 black in groups of 3, 2, 3, 2 and 1."
    ),
    "screen_tag": ("SEQ", "Steps"),
    "sections": {
        "device": ("THE DEVICE", "Every control, what it does and what a hold of it does"),
        "shift": ("SHIFT LAYERS", "Hold a button, or a white key on Steps, then use something else"),
        "keys": ("THE KEYS", "What the white and black keys do on each page"),
        "pages": ("WHERE EACH BUTTON GOES", "Press the button, then turn SELECT to walk its pages in order"),
        "new": ("SOUNDPLANT PAGES", "Where the generative, chord and glitch tools live"),
        "rec": ("RECORDING", "Live, step by step, and the settings"),
        "save": ("SAVE AND LOAD", "Projects, sounds and the demos"),
        "lights": ("LIGHTS", "What the lit buttons and keys tell you"),
    },
    "device": {
        "left": [
            ("MASTER", [(TXT, "Output volume. An analog pot.")]),
            (
                "SELECT",
                [
                    (USE, "Turn: next page; in a list, the row."),
                    (HOLD, "HOME + turn: tempo, 1 BPM a click."),
                ],
            ),
            (
                "ALGORITHM",
                [
                    (USE, "Turn: the track, T1-T8 then COND, THROW, WEAVE, MOD."),
                    (HOLD, "EDIT + turn: change engine."),
                ],
            ),
            (
                "PRESETS",
                [
                    (USE, "Turn: step sound, pattern or scene."),
                    (HOLD, "HOME + turn: next scene. SEQ + turn: sound."),
                ],
            ),
            (
                "OCT-",
                [
                    (USE, "Steps: bar back. Else: keys down."),
                    (HOLD, "SEQ + OCT: pattern octave down."),
                ],
            ),
            (
                "OCT+",
                [
                    (USE, "Steps: bar on. Else: keys up."),
                    (HOLD, "SEQ + OCT: pattern octave up."),
                ],
            ),
        ],
        "top": [
            (
                "SCREEN",
                [
                    (TXT, "Page name on top, hints below."),
                    (HOLD, "Any button but HOME, 0.9 s: its help card."),
                ],
            ),
            ("KNOB 1", [(KV, "Steps", "pattern"), (KV, "Held step", "VELOCITY"), (KV, "REC held", "CLICK")]),
            ("KNOB 2", [(KV, "Steps", "length"), (KV, "Held step", "LENGTH"), (KV, "REC held", "COUNT")]),
            ("KNOB 3", [(KV, "Steps", "step scale"), (KV, "Held step", "CHANCE"), (KV, "REC held", "QUANT")]),
            ("KNOB 4", [(KV, "Steps", "groove"), (KV, "Held step", "PITCH"), (KV, "REC held", "MODE")]),
        ],
        "right": [
            (
                "FX",
                [
                    (USE, "Inserts 1-2, Sends, Throws."),
                    (HOLD, "Step held + FX: effect locks."),
                ],
            ),
            (
                "SEL",
                [
                    (USE, "Opens the page's list."),
                    (HOLD, "SEL + knob: clear its motion."),
                ],
            ),
            (
                "ENV",
                [
                    (USE, "Envelope, Filter, Mod envs."),
                    (HOLD, "Step held + ENV: env locks."),
                ],
            ),
            ("LFO", [(USE, "LFO and LFO 2."), (HOLD, "Step held + LFO: LFO locks.")]),
            (
                "EDIT",
                [
                    (USE, "Engine, Osc 2, Mod, Mix, Play."),
                    (HOLD, "EDIT + ALGORITHM: engine."),
                ],
            ),
            (
                "GLO",
                [
                    (USE, "Mix, FX, Master, LFO, Setup."),
                    (TXT, "On a GLO page: back to Mix."),
                ],
            ),
        ],
        "bottom": [
            (
                "HOME",
                [
                    (USE, "Arrange, Song, Garden."),
                    (HOLD, "Shift layer: REC undo, PLAY redo."),
                ],
            ),
            (
                "SAVE",
                [
                    (USE, "Saves the project to its slot."),
                    (HOLD, "SAVE + white key: a slot or sound."),
                ],
            ),
            (
                "ARP",
                [
                    (USE, "Players, Weave, Gen, Chord Studio."),
                    (HOLD, "Step held + ARP: tricks."),
                ],
            ),
            (
                "SEQ",
                [
                    (USE, "Steps, Steps 2."),
                    (HOLD, "SEQ + keys: pick notes."),
                ],
            ),
            (
                "PLAY",
                [
                    (USE, "Start; press again to stop."),
                    (HOLD, "SEQ + PLAY: from this bar."),
                ],
            ),
            (
                "REC",
                [
                    (USE, "Stopped: step record. Playing: hold."),
                    (HOLD, "Stopped: knobs set CLICK, COUNT, QUANT, MODE."),
                ],
            ),
        ],
        "keys": (
            "KEYS",
            [
                (
                    TXT,
                    "27 keys, F3 to G5: 16 white and 11 black, numbered from the left. They play the track, "
                    "or act as steps, scenes and mutes by page (THE KEYS, below).",
                ),
                (HOLD, "HOME + white 1-3 loads a project. SAVE + white key saves."),
            ],
        ),
    },
    # (title, rows, key column, is a hold, note)
    "shift": [
        (
            "HOLD HOME",
            kvs(
                ("REC", "undo"),
                ("PLAY", "redo"),
                ("PRESETS", "next scene, at the next bar"),
                ("a knob", "reset to its default"),
                ("SELECT", "tempo, 1 BPM a click"),
                ("KNOB 1", "Arrange: tempo in tenths of a BPM"),
                ("KNOB 3", "Arrange, Song: morph to the next scene"),
                ("white 1-3", "load project 1-3 (asks if unsaved)"),
            ),
            110,
            True,
            "Keys do not play while HOME is held.",
        ),
        (
            "HOLD SEQ",
            kvs(
                ("keys", "play the track and pick the notes a step will write"),
                ("white key", "tap a step: it gets those notes"),
                ("OCT- OCT+", "move the whole pattern an octave (not a kit)"),
                ("PRESETS", "change the track's sound"),
                ("PLAY", "start from the bar on screen; on Song, loop the change"),
                ("black key", "kit: pick the drum sound without playing it"),
            ),
            110,
            True,
            None,
        ),
        (
            "HOLD A WHITE KEY ON STEPS",
            kvs(
                ("KNOB 1", "VELOCITY (kit: of the shown sound)"),
                ("KNOB 2", "LENGTH"),
                ("KNOB 3", "CHANCE, then the A:B cycles"),
                ("KNOB 4", "PITCH in semitones (kit: that sound's tune)"),
                ("OCT- OCT+", "nudge the step earlier, later"),
                ("white key right", "let go: sets the step's length"),
                ("ARP", "tricks: KNOB 1 and 3 pick, KNOB 2 and 4 set"),
                ("EDIT ENV FX LFO", "lock page: knobs lock values on the step"),
                ("SEL", "list: remove note, copy, paste, clear locks"),
                ("SEQ", "chord entry: keys write a chord; again to leave"),
                ("black key", "kit: add or remove that drum sound"),
                ("PRESETS", "kit: cycle the sounds on the step"),
                ("2 or more steps", "every edit reaches all the held steps"),
            ),
            150,
            True,
            None,
        ),
        (
            "HOLD SAVE",
            kvs(
                ("white 1-3", "save the project to slot 1-3"),
                ("white 1-16", "on a sound page: keep the sound as user preset U1-U16"),
            ),
            110,
            True,
            None,
        ),
        (
            "HOLD EDIT",
            kvs(("keys", "play the track's sound"), ("ALGORITHM", "change engine: flora, kit, midi")),
            110,
            True,
            None,
        ),
        (
            "HOLD REC",
            kvs(
                ("playing", "records while held; knobs you turn are recorded"),
                ("stopped", "KNOB 1-4 become CLICK, COUNT, QUANT, MODE"),
            ),
            110,
            True,
            None,
        ),
        (
            "HOLD SEL",
            kvs(
                ("a knob", "turn: clear its motion (held step: that lock)"),
                ("black key", "on Mix: that track plays wet only; again: on"),
            ),
            110,
            True,
            None,
        ),
        (
            "OCT- AND OCT+ IN EVERY CONTEXT",
            kvs(
                ("Steps, Bar", "bar back, bar on"),
                ("SEQ held", "pattern down, up an octave"),
                ("step held", "nudge the step earlier, later"),
                ("chord entry", "keyboard octave down, up"),
                ("step record", "cursor back, skip; REC held: clear"),
                ("Arrange, Song", "OCT- scenes 1-16, OCT+ 17-32"),
                ("Weave, MOD", "the bar the rows show"),
                ("Slices, key held", "OCT+ adds a cut, OCT- removes it"),
                ("all other pages", "keyboard octave, -4 to +4"),
            ),
            150,
            False,
            None,
        ),
        (
            "KNOB TRICKS",
            kvs(
                ("HOME + knob", "reset it to its default"),
                ("SEL + knob", "clear its motion (held step: its lock)"),
                ("REC + knob", "playing: the move is recorded as motion"),
                ("turn fast", "bigger steps when clicks come under 60, 30, 15 ms"),
                ("KNOB GLIDE", "GLO, Setup, SEL: hand-turned knobs walk to the value over 1-64 bars"),
                ("MOTION", "same list: smooth, or still (each move lands at once)"),
                ("MORPH", "HOME + KNOB 3 on Arrange or Song"),
                ("EUCLID", "SEQ, SEL: spreads the hits over the pattern"),
            ),
            120,
            True,
            None,
        ),
        (
            "THE 16 STEP TRICKS",
            [
                (TXT, "Hold a step, press ARP, then pick one."),
                (
                    CHIPS,
                    [
                        "none", "pulse", "hold", "ratchet", "velocity", "ramp up", "ramp down", "random",
                        "glide", "bend", "tonality", "jump", "cycle lock", "cycle trick", "cycle step", "flam",
                    ],
                ),
            ],
            0,
            True,
            None,
        ),
    ],
    "keys": {
        "left": [
            ("Steps", "white: tap a step. black: nothing. With SEQ or REC held, every key plays."),
            ("Steps, kit", "white: the shown sound on or off. black 1-11: pick and play a sound."),
            (
                "Arrange",
                "white: cue scene (OCT+: 17-32), again: now, hold 0.9 s: clear. "
                "black: mute T1-T8, 9 COND, 10 THROW, 11 MOD.",
            ),
            ("Song", "white: add that scene after the picked slot. black: mutes as on Arrange."),
            ("Mix", "black 1-8: mute (hold: solo, double tap: latch it). 9, 10: FX I, FX II. white: play."),
            ("Throws", "hold a key to throw an effect. Lab mode: keys 1-24 fire glitches."),
            ("Kit pages", "EDIT pages: white toggles the shown sound on the bar. black N: pick sound N."),
            ("Sound pages", "every key plays the selected track (Engine to Players)."),
        ],
        "right": [
            ("FX I, FX II", "every key plays the last instrument track."),
            ("Slices", "each key plays its slice and picks it. Hold one: OCT+ cuts, OCT- joins."),
            (
                "Chord Studio",
                "left white 1-7: chord degrees. left black 1-5: colour, sus, invert, borrow, strum. "
                "right white: melody. right black 6-11: trill, harm, oct, surge, flip, scoop.",
            ),
            ("COND", "the held keys are the chord, the lowest is the root."),
            ("Weave", "WEAVE track: white 1-10 weave a track in while held. Weave page: black 1-10."),
            ("MOD Lanes", "white 1-16 are the steps. Tap sets a value; hold + KNOB 4 sets it."),
            ("GLO LFO", "black 1-8 choose the tracks it moves. Kit: white 1-11 pick a sound."),
            ("Garden, Setup", "every key plays."),
        ],
    },
    "pages": [
        ("HOME", None, ["Arrange", "Song", "*Garden"]),
        ("SEQ", None, ["Steps", "Steps 2"]),
        ("EDIT", "Flora", ["Engine", "Osc 2", "Mod", "Mix", "Play", "Play 2"]),
        ("EDIT", "kit", ["Engine", "Sound", "Sends"]),
        ("ENV", "Flora", ["Envelope", "Filter", "Filter env", "Mod env 1", "Mod env 2"]),
        ("ENV", "kit", ["Envelope", "Filter", "Kit env", "Kit filter"]),
        ("FX", None, ["Insert 1", "Insert 2", "Sends", "*Throws"]),
        ("LFO", None, ["LFO", "LFO 2"]),
        ("ARP", "player", ["Players", "Players 2", "Hold", "Weave", "*Gen", "*Gen timbre", "*Chord Studio", "*Chord Split"]),
        ("ARP", "kit, off", ["Players", "Weave", "*Gen", "*Gen timbre", "*Chord Studio", "*Chord Split"]),
        ("GLO", None, ["Mix", "FX I", "FX II", "Master EQ", "Master FX", "Master filter", "Master out", "LFO", "*Setup"]),
    ],
    "pages_left": 6,
    "pages_notes": [
        "A green outline marks a page SoundPlant added. SEQ on the MOD track opens Lanes.",
        "Flora with a custom-sliced sample adds Slices after Engine. A kit sound with more than 4 knobs adds Engine 2.",
        "A MIDI track has no envelope or LFO page: ENV and LFO say so and show Engine.",
    ],
    "new": [
        (
            "CHORD STUDIO",
            [
                ("reach", "ARP, then SELECT (two pages)"),
                ("knobs", "SPLIT, BANK (16 packs), VOICING, PERFORM"),
                ("page 2", "V-LEAD, L-NBR, CH TRK, MEL TRK"),
                ("keys", "left half: chord degrees and modifiers; right half: melody and embellishers"),
                ("PRESETS", "next chord bank"),
                ("SEL", "PROG GEN: generate, re-time, mutate a progression"),
            ],
        ),
        (
            "GLITCH LAB",
            [
                ("reach", "FX, SELECT to Throws, MODE = glitch lab"),
                ("knobs", "LATCH, MODE, TARGET, DEPTH"),
                ("keys", "keys 1-24 fire glitches while held. REC armed: a key writes a THROW step"),
                ("SEL", "BAKE GLITCH TO BAR, GATE PATTERN, STAIR MODE. Perform macros RISER, DROP, MELT, BREAKDOWN"),
            ],
        ),
        (
            "GARDEN",
            [
                ("reach", "HOME, SELECT twice"),
                ("knobs", "ENERGY, EVOLVE, CHORDS, BLOOM"),
                ("PRESETS", "step the history; with none, the chords"),
                ("SEL", "STYLE, PLANT ALL, PLANT STATIC, GROW SONG, FREEZE ALL, HISTORY, RE-SEED, SNAP BACK ALL"),
            ],
        ),
        (
            "GEN, PER TRACK",
            [
                ("reach", "ARP, then SELECT: Gen, Gen timbre"),
                ("KNOB 1", "MODE: off, seed, turing, euclid, contour"),
                ("timbre", "TIMBRE, DEPTH, ACCENT"),
                ("PRESETS", "next seed"),
                ("SEL", "FREEZE TO PATTERN, RE-SEED, ANCHOR, SNAP BACK, HISTORY"),
            ],
        ),
        (
            "SETUP",
            [
                ("reach", "GLO, SELECT to Setup"),
                ("knobs", "LIGHTS, CLOCK, NOTES, THEME (8 themes)"),
                ("SEL", "MOTION smooth or still, KNOB GLIDE, LOAD PROJECT, Bluetooth and MIDI rows"),
            ],
        ),
        (
            "ALSO REACHED BY A BUTTON",
            [
                ("MORPH", "HOME + KNOB 3 on Arrange or Song"),
                ("EUCLID", "SEQ, SEL, EUCLID row"),
                ("QUICK LOAD", "HOME + white key 1-3"),
                ("NEW SOUNDS", "HOME, SEL, other: RANDOMIZE SOUNDS"),
                ("REC STRIP", "REC armed, stopped: 16 cells of the bar"),
            ],
        ),
    ],
    "rec": [
        ("live", "start PLAY, hold REC: it records while held"),
        ("REC + PLAY", "records from step 1, with the COUNT; REC again stops"),
        ("step record", "stopped: tap REC. Each key writes the cursor step. OCT skips or backs. REC + OCT clears"),
        ("settings", "stopped, hold REC: CLICK off, rec only, on. COUNT off, 1, 2 bars, first note. QUANT. MODE auto, overdub, replace, extend"),
        ("undo", "HOME + REC undo, HOME + PLAY redo"),
    ],
    "save": [
        ("SAVE tap", "saves to the project's slot; asks if it holds another project"),
        ("SAVE + white 1-3", "that project slot"),
        ("SAVE + white 1-16", "on a sound page: user preset U1-U16"),
        ("HOME + white 1-3", "quick load; asks first if unsaved (SEL yes, HOME no)"),
        ("GLO, Setup, SEL", "LOAD PROJECT: the 3 slots, then the demos (SAVE TO copies one)"),
        ("EDIT, SEL", "SAVE AS PRESET: U1 to U64"),
    ],
    "lights": [
        ("PLAY", "green while playing, red while recording"),
        ("REC", "lit: recording, waiting for the first note, or step record on"),
        ("SAVE", "lit: unsaved changes"),
        ("page button", "the group of the page you are on"),
        ("keys", "Steps: notes mid, playhead bright. Arrange: scene dim, playing bright, cued blinks. Mix: selected bright"),
        ("Setup LIGHTS", "0 keys dark, 1 keys and button glow, 2 keys only"),
    ],
}

# ---- geometry ---------------------------------------------------------------------------------------------------------------
W, MX = 1500, 40
IW = W - 2 * MX
LH, PAD, ICON_W, CHIP_H = 21, 14, 26, 38
LEFT_W, RIGHT_X, RIGHT_W = 340, 1160, 300
DX, DW = 440, 640
KEY_TOP, KEY_W_H, KEY_B_H = 296, 190, 120
KEY_WHITE, KEY_BLACK = "#dfe6ff", "#151a33"
DH = KEY_TOP + KEY_W_H + 14
CLUSTER = {"MASTER": (52, 56), "SELECT": (128, 56), "PRESETS": (52, 140), "ALGORITHM": (128, 140)}
OCT_X = {"OCT-": 52, "OCT+": 128}
OCT_Y = 204


class FitError(Exception):
    """A string, card or leader the layout cannot hold."""


def fail(msg):
    raise FitError(msg)


def clip_name(s):
    return s if len(s) <= 60 else s[:57] + "..."


# ---- leaders ------------------------------------------------------------------------------------------------------------------
def boxes_hit(a, b, pad):
    return a[0] - pad < b[2] and b[0] - pad < a[2] and a[1] - pad < b[3] and b[1] - pad < a[3]


def seg_box(p, q):
    return (min(p[0], q[0]), min(p[1], q[1]), max(p[0], q[0]), max(p[1], q[1]))


def leader_hits(poly, others, keep, skip):
    """True when the polyline runs within 2.5 px of another leader, or through a kept-out box other than its own."""
    segs = [seg_box(p, q) for p, q in zip(poly, poly[1:])]
    for o in others:
        for t in (seg_box(p, q) for p, q in zip(o, o[1:])):
            if any(boxes_hit(s, t, 2.5) for s in segs):
                return True
    for name, box in keep:
        if name not in skip and any(boxes_hit(s, box, 0.5) for s in segs):
            return True
    return False


def length(poly):
    return sum(abs(p[0] - q[0]) + abs(p[1] - q[1]) for p, q in zip(poly, poly[1:]))


def dedupe(poly):
    return [p for i, p in enumerate(poly) if i == 0 or p != poly[i - 1]]


def route(name, count, variants, make, placed, keep, skips):
    """The shortest crossing-free set of `count` leaders. make(ranks, variant) gives their polylines, ranks being a
    permutation of the lanes; `placed` is what is already drawn."""
    best = None
    for ranks in itertools.permutations(range(count)):
        for variant in range(variants):
            polys = [dedupe(q) for q in make(ranks, variant)]
            if any(
                leader_hits(poly, placed + polys[:i] + polys[i + 1 :], keep, skips[i]) for i, poly in enumerate(polys)
            ):
                continue
            total = sum(length(q) for q in polys)
            if best is None or total < best[0]:
                best = (total, polys)
    if best is None:
        fail(f"no leader routing for {name} without a crossing")
    return best[1]


def glyph_id(n):
    s = ""
    while True:
        s = chr(97 + n % 26) + s
        n //= 26
        if not n:
            return "g" + s


# ---- the poster -----------------------------------------------------------------------------------------------------------------
class Poster(art.Doc):
    def __init__(self, title):
        super().__init__(W, 0, title, "")
        self.said, self.keep, self.leaders, self.ids = [], [], [], {}

    def adv(self, weight, s, size):
        f = art.font(weight)
        try:
            return sum(f.advance(f.glyph_of(ch)) for ch in s) * size / f.upm
        except ValueError as e:
            fail(f"{clip_name(s)!r}: {e}")

    def text(self, weight, s, size, x, y, fill, anchor="start"):
        f = art.font(weight)
        sc, pos, parts = size / f.upm, 0, []
        for ch in s:
            g = f.glyph_of(ch)
            if f._points(g):
                key = (weight, ch)
                if key not in self.ids:
                    self.ids[key] = glyph_id(len(self.ids))
                    self.glyphs[self.ids[key]] = f'<path id="{self.ids[key]}" d="{f.outline(g, 1.0)}"/>'
                parts.append(f'<use href="#{self.ids[key]}"' + (f' x="{pos}"' if pos else "") + "/>")
            pos += f.advance(g)
        dx = {"start": 0.0, "middle": -pos * sc / 2, "end": -pos * sc}[anchor]
        return (
            f'<g transform="translate({art.num(x + dx, 1)} {art.num(y, 1)}) scale({art.num(sc, 4)})" fill="{fill}">'
            f'{"".join(parts)}</g>'
        )

    def put(self, weight, s, size, x, y, fill, anchor="start", maxw=None, what=""):
        w = self.adv(weight, s, size)
        if maxw is not None and w > maxw + 0.01:
            fail(f"{what}{clip_name(s)!r} is {w:.0f} px wide, room for {maxw:.0f}")
        self.body.append(self.text(weight, s, size, x, y, fill, anchor))
        return w

    def wrap(self, weight, s, size, maxw, what):
        lines, cur = [], ""
        for word in s.split(" "):
            w = self.adv(weight, word, size)
            if w > maxw:
                fail(f"{what}{clip_name(word)!r} is {w:.0f} px wide, room for {maxw:.0f}")
            trial = word if not cur else cur + " " + word
            if self.adv(weight, trial, size) <= maxw:
                cur = trial
            else:
                lines.append(cur)
                cur = word
        lines.append(cur)
        return lines

    def flow(self, names, maxw, what):
        """Chips in lines no wider than maxw: [[(name, width), ...], ...]."""
        lines, cur, x = [], [], 0
        for n in names:
            w = self.adv("SemiBold", n.lstrip("*"), 17) + 22
            if w > maxw:
                fail(f"{what}{clip_name(n)!r} is {w:.0f} px wide, room for {maxw:.0f}")
            if cur and x + w > maxw:
                lines.append(cur)
                cur, x = [], 0
            cur.append((n, w))
            x += w + 8
        return lines + [cur]

    # shapes
    def rect(self, x, y, w, h, fill, stroke=None, rx=0, sw=1.5):
        st = f' stroke="{stroke}" stroke-width="{art.num(sw)}"' if stroke else ""
        self.body.append(
            f'<rect x="{art.num(x, 1)}" y="{art.num(y, 1)}" width="{art.num(w, 1)}" height="{art.num(h, 1)}"'
            + (f' rx="{art.num(rx, 1)}"' if rx else "")
            + f' fill="{fill}"{st}/>'
        )

    def circle(self, cx, cy, r, fill, stroke=None, sw=1.5):
        st = f' stroke="{stroke}" stroke-width="{art.num(sw)}"' if stroke else ""
        self.body.append(f'<circle cx="{art.num(cx, 1)}" cy="{art.num(cy, 1)}" r="{art.num(r, 1)}" fill="{fill}"{st}/>')

    def path(self, d, stroke, sw, fill="none"):
        self.body.append(
            f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{art.num(sw)}" stroke-linecap="round" '
            f'stroke-linejoin="round"/>'
        )

    def icon(self, kind, cx, cy, color):
        if kind == USE:
            self.circle(cx, cy, 6, "none", color, 2)
            self.circle(cx, cy, 2.2, color)
        else:
            self.circle(cx, cy, 5.5, color)
            self.path(
                f"M{art.num(cx, 1)} {art.num(cy - 9.5, 1)}A9.5 9.5 0 1 1 {art.num(cx - 9.5, 1)} {art.num(cy, 1)}", color, 2
            )

    @staticmethod
    def tint(color, t):
        return art.mix(PANEL, color, t)

    # cards
    def rows(self, rows, w, kw, what):
        out, y = [], 0
        for r in rows:
            kind = r[0]
            if kind in (USE, HOLD):
                lines = self.wrap("Medium", r[1], 17, w - 2 * PAD - ICON_W, what)
                out.append((kind, y, lines))
                h = LH * len(lines)
            elif kind == TXT:
                lines = self.wrap("Medium", r[1], 17, w - 2 * PAD, what)
                out.append((kind, y, lines))
                h = LH * len(lines)
            elif kind == CHIPS:
                lines = self.flow(r[1], w - 2 * PAD, what)
                out.append((kind, y, lines))
                h = CHIP_H * len(lines) - 8
            else:
                key, val = r[1], r[2]
                kwid = self.adv("Bold", key, 17)
                if kwid > kw - 8:
                    fail(f"{what}key {clip_name(key)!r} is {kwid:.0f} px wide, room for {kw - 8:.0f}")
                lines = self.wrap("Medium", val, 17, w - 2 * PAD - kw, what)
                out.append((KV, y, (key, lines)))
                h = LH * len(lines)
            y += h + 5
        return out, y

    def layout(self, w, title, rows, kw, note):
        what = f"card {title!r}: "
        body, bh = self.rows(rows, w, kw, what)
        note_lines = self.wrap("Medium", note, 17, w - 2 * PAD, what) if note else []
        top = 46 if title else 12
        return what, body, bh, note_lines, top, top + bh + (LH * len(note_lines) + 4 if note else 0) + 6

    def measure_card(self, w, title, rows, kw=0, note=None):
        return self.layout(w, title, rows, kw, note)[5]

    def card(self, x, y, w, color, title, rows, kw=0, h=None, hold=False, name=None, note=None):
        what, body, bh, note_lines, top, need = self.layout(w, title, rows, kw, note)
        if h is not None and need > h + 0.01:
            fail(f"{what}the rows need {need:.0f} px, the card has {h:.0f} (last row: {clip_name(str(rows[-1][-1]))!r})")
        h = need if h is None else h
        self.rect(x, y, w, h, PANEL, art.mix(LINE, color, 0.55), 12)
        if title:
            self.rect(x, y + 12, 5, 26, color, None, 2)
            tx = x + PAD
            if hold:
                self.icon(HOLD, tx + 8, y + 24, color)
                tx += ICON_W
            self.put("Bold", title, 21, tx, y + 31, color, maxw=x + w - PAD - tx, what=what)
        for kind, ry, data in body:
            by = y + top + ry
            if kind in (USE, HOLD):
                self.icon(kind, x + PAD + 8, by + 10, color)
                for i, ln in enumerate(data):
                    self.put("Medium", ln, 17, x + PAD + ICON_W, by + 15 + i * LH, TEXT)
            elif kind == TXT:
                for i, ln in enumerate(data):
                    self.put("Medium", ln, 17, x + PAD, by + 15 + i * LH, TEXT)
            elif kind == CHIPS:
                for i, line in enumerate(data):
                    cx = x + PAD
                    for n, cw in line:
                        self.chip(cx, by + i * CHIP_H, n.lstrip("*"), color, n.startswith("*"))
                        cx += cw + 8
            else:
                key, lines = data
                self.put("Bold", key, 17, x + PAD, by + 15, color)
                for i, ln in enumerate(lines):
                    self.put("Medium", ln, 17, x + PAD + kw, by + 15 + i * LH, TEXT)
        for i, ln in enumerate(note_lines):
            self.put("Medium", ln, 17, x + PAD, y + top + bh + 19 + i * LH, MUTED)
        said = " ".join(", ".join(r[1]) if r[0] == CHIPS else " ".join(str(t) for t in r[1:]) for r in rows)
        self.said.append(f"{title}: {said}" + (f" {note}" if note else ""))
        if name:
            self.keep.append((f"card:{name}", (x, y, x + w, y + h)))
        return h

    def chip(self, x, y, text, color, mark=False):
        w = self.adv("SemiBold", text, 17) + 22
        self.rect(x, y, w, 30, self.tint(color, 0.14), art.INKS[7] if mark else color, 8, 2 if mark else 1.5)
        self.put("SemiBold", text, 17, x + 11, y + 21, TEXT)
        return w

    def header(self, y, n, key, title, sub):
        color = SECTION[key]
        self.rect(MX, y, IW, 64, self.tint(color, 0.16), None, 12)
        self.rect(MX, y, 8, 64, color, None, 4)
        self.circle(MX + 44, y + 32, 20, color)
        self.put("Bold", str(n), 26, MX + 44, y + 42, BG, "middle")
        tw = self.put("Bold", title, 34, MX + 78, y + 44, TEXT)
        if MX + 78 + tw + 40 + self.adv("Medium", sub, 19) > MX + IW - 20:
            fail(f"section {title!r}: its subtitle {clip_name(sub)!r} does not fit beside the title")
        self.put("Medium", sub, 19, MX + IW - 20, y + 42, color, "end")
        self.said.append(f"SECTION {n}, {title}: {sub}.")
        return y + 64

    # the FM-1
    def keybed(self, x, y, w, hw, hb, nsize, white_fill, black_fill):
        pitch = w / WHITE_KEYS
        for i in range(WHITE_KEYS):
            self.rect(x + i * pitch, y, pitch, hw, white_fill, "#9aa6d8", 0, 1)
            self.put("Bold", str(i + 1), nsize, x + (i + 0.5) * pitch, y + hw - 9, BG, "middle")
        bw = pitch * 0.62
        for n, after in enumerate(BLACK_AFTER_WHITE):
            self.rect(x + after * pitch - bw / 2, y, bw, hb, black_fill, LINE, 3, 1.5)
            self.put("Bold", str(n + 1), nsize, x + after * pitch, y + hb - 13, TEXT, "middle")

    def knob(self, cx, cy, r, color, tick):
        self.circle(cx, cy, r, PANEL2, color, 2)
        self.path(f"M{art.num(cx, 1)} {art.num(cy - r + 4, 1)}V{art.num(cy - r + 4 + tick, 1)}", color, 2.5)

    def device(self, dy, g):
        """Draws the FM-1 with its top edge at dy and returns each control's box, name -> (x0, y0, x1, y1)."""
        ctl, c = {}, SECTION["device"]
        self.rect(DX, dy, DW, DH, "#0a0d1e", LINE, 22, 2)
        for name, (cx, cy) in CLUSTER.items():
            ax, ay = DX + cx, dy + cy
            self.knob(ax, ay, 24, c, 10)
            self.circle(ax, ay, 12, "#0a0d1e", LINE, 1.5)
            ctl[name] = (ax - 24, ay - 24, ax + 24, ay + 24)
        for name, cx in OCT_X.items():
            x0, y0 = DX + cx - 28, dy + OCT_Y
            self.rect(x0, y0, 56, 28, PANEL2, c, 8, 1.5)
            self.put("SemiBold", name, 15, x0 + 28, y0 + 19, TEXT, "middle")
            ctl[name] = (x0, y0, x0 + 56, y0 + 28)
        sx, sy, ss = DX + 180, dy + 36, 160
        self.rect(sx, sy, ss, ss, "#04050c", art.mix(LINE, c, 0.6), 8, 2)
        self.rect(sx + 6, sy + 6, ss - 12, 26, PANEL2, None, 5)
        self.rect(sx + 12, sy + 10, 38, 18, c, None, 5)
        page, tag = g["screen_tag"]
        self.put("Bold", page, 15, sx + 31, sy + 24, BG, "middle")
        self.put("SemiBold", tag, 15, sx + 58, sy + 24, TEXT)
        for i in range(16):
            self.rect(sx + 9 + i * 9.5, sy + 44, 7, 14, c if i in (0, 3, 6, 8, 11, 14) else PANEL2, None, 2)
        for i, v in enumerate((0.7, 0.35, 0.55, 0.2)):
            self.rect(sx + 12, sy + 68 + i * 14, 136, 7, PANEL2, None, 3)
            self.rect(sx + 12, sy + 68 + i * 14, 136 * v, 7, art.INKS[i + 1], None, 3)
        ctl["SCREEN"] = (sx, sy, sx + ss, sy + ss)
        for i, name in enumerate(KNOBS):
            ax, ay = DX + 397 + 66 * i, dy + 46
            self.knob(ax, ay, 17, c, 6)
            ctl[name] = (ax - 17, ay - 17, ax + 17, ay + 17)
        for names, cy in ((BUTTONS_TOP, 130), (BUTTONS_BOTTOM, 176)):
            for j, name in enumerate(names):
                ax, ay = DX + 384 + 44 * j, dy + cy
                self.rect(ax - 20, ay - 14, 40, 28, PANEL2, c, 7, 1.5)
                self.put("SemiBold", name, 15, ax, ay + 5, TEXT, "middle")
                ctl[name] = (ax - 20, ay - 14, ax + 20, ay + 14)
        self.keybed(DX + 12, dy + KEY_TOP, DW - 24, KEY_W_H, KEY_B_H, 15, KEY_WHITE, KEY_BLACK)
        ctl["KEYS"] = (DX + 12, dy + KEY_TOP, DX + DW - 12, dy + KEY_TOP + KEY_W_H)
        for name, b in ctl.items():
            if name != "KEYS":
                self.keep.append((f"ctl:{name}", (b[0] - 3, b[1] - 3, b[2] + 3, b[3] + 3)))
        self.said.append(g["device_alt"])
        return ctl


def section_device(p, y, g, n):
    d, color = g["device"], SECTION["device"]
    y = p.header(y, n, "device", *g["sections"]["device"])
    bw = (IW - 5 * 14) / 6
    top_w = (IW - 4 * 16) / 5
    th = max(p.measure_card(top_w, t, r, 92) for t, r in d["top"])
    ch = max(p.measure_card(LEFT_W, t, r) for t, r in d["left"])
    ch = max([ch] + [p.measure_card(RIGHT_W, t, r) for t, r in d["right"]])
    bh = max(p.measure_card(bw, t, r) for t, r in d["bottom"])
    kh = p.measure_card(DW, *d["keys"])
    top_y = y + 20
    dy = top_y + th + 54
    pitch = ch + 10
    col_bottom = max(dy + 6 * pitch - 10, dy + DH + 24 + kh)
    ly0 = col_bottom + 16
    bot_y = ly0 + 6 * 8 + 18
    ctl = p.device(dy, g)
    xs_top = [MX + i * (top_w + 16) for i in range(5)]
    xs_bot = [MX + i * (bw + 14) for i in range(6)]
    for i, (name, rows) in enumerate(d["top"]):
        p.card(xs_top[i], top_y, top_w, color, name, rows, kw=92, h=th, name=name)
    for i, (name, rows) in enumerate(d["left"]):
        p.card(MX, dy + i * pitch, LEFT_W, color, name, rows, h=ch, name=name)
    for i, (name, rows) in enumerate(d["right"]):
        p.card(RIGHT_X, dy + i * pitch, RIGHT_W, color, name, rows, h=ch, name=name)
    for i, (name, rows) in enumerate(d["bottom"]):
        p.card(xs_bot[i], bot_y, bw, color, name, rows, h=bh, name=name)
    kname, krows = d["keys"]
    keys_y = dy + DH + 24
    p.card(DX, keys_y, DW, color, kname, krows, h=kh, name=kname)

    keep, placed = p.keep, []
    mx = lambda n: (ctl[n][0] + ctl[n][2]) / 2
    my = lambda n: (ctl[n][1] + ctl[n][3]) / 2
    cmid = lambda i: dy + i * pitch + ch / 2

    def lay(order, count, variants, make, label):
        skips = [{f"card:{n}", f"ctl:{n}"} for n in order]
        polys = route(label, count, variants, make, placed, keep, skips)
        p.leaders.extend(zip(order, polys))
        placed.extend(polys)

    # left: the knobs and octave buttons, reached through the gutter and the gaps between the knobs
    left = [t for t, _ in d["left"]]
    entry = {
        "MASTER": lambda gx: [(gx, my("MASTER")), (ctl["MASTER"][0], my("MASTER"))],
        "SELECT": lambda gx: [(gx, dy + 92), (mx("SELECT"), dy + 92), (mx("SELECT"), ctl["SELECT"][3])],
        "ALGORITHM": lambda gx: [(gx, dy + 104), (mx("ALGORITHM"), dy + 104), (mx("ALGORITHM"), ctl["ALGORITHM"][1])],
        "PRESETS": lambda gx: [(gx, my("PRESETS")), (ctl["PRESETS"][0], my("PRESETS"))],
        "OCT-": lambda gx: [(gx, my("OCT-")), (ctl["OCT-"][0], my("OCT-"))],
        "OCT+": lambda gx: [(gx, dy + 250), (mx("OCT+"), dy + 250), (mx("OCT+"), ctl["OCT+"][3])],
    }

    def make_left(ranks, variant):
        polys = []
        for i, name in enumerate(left):
            gx = MX + LEFT_W + 12 + ranks[i] * 8
            polys.append([(MX + LEFT_W, cmid(i)), (gx, cmid(i))] + entry[name](gx))
        return polys

    lay(left, 6, 1, make_left, "the left cards")

    # top: the screen and the four knobs, from the cards above the device
    top = [t for t, _ in d["top"]]

    def make_top(ranks, variant):
        polys = []
        for i, name in enumerate(top):
            ax = xs_top[i] + 44 + variant * 100
            lane = top_y + th + 10 + ranks[i] * 8
            polys.append([(ax, top_y + th), (ax, lane), (mx(name), lane), (mx(name), ctl[name][1])])
        return polys

    lay(top, 5, 2, make_top, "the top cards")

    # bottom row of buttons: under the grid, out to the inner gutter, down past the columns, along to the cards below
    bot = [t for t, _ in d["bottom"]]

    def make_bottom(ranks, variant):
        polys = []
        for i, name in enumerate(bot):
            lane = dy + 204 + ranks[i] * 8
            gx = DX + DW + 6 + (ranks[i] if variant & 1 else 5 - ranks[i]) * 6
            ly = ly0 + (ranks[i] if variant & 2 else 5 - ranks[i]) * 8
            ax = xs_bot[i] + 44
            polys.append([(mx(name), ctl[name][3]), (mx(name), lane), (gx, lane), (gx, ly), (ax, ly), (ax, bot_y)])
        return polys

    lay(bot, 6, 4, make_bottom, "the bottom cards")

    # top row of buttons: over the grid, out to the outer gutter, down to the right column
    right = [t for t, _ in d["right"]]

    def make_right(ranks, variant):
        polys = []
        for i, name in enumerate(right):
            lane = dy + 72 + ranks[i] * 7
            gx = DX + DW + 44 + (ranks[i] if variant == 0 else 5 - ranks[i]) * 6
            polys.append([(mx(name), ctl[name][1]), (mx(name), lane), (gx, lane), (gx, cmid(i)), (RIGHT_X, cmid(i))])
        return polys

    lay(right, 6, 2, make_right, "the right cards")

    kx = DX + DW / 2
    p.leaders.append(("KEYS", [(kx, keys_y), (kx, ctl["KEYS"][3])]))
    for width, stroke in ((5.5, BG), (2, color)):
        for _, poly in p.leaders:
            p.path("M" + "L".join(f"{art.num(a, 1)} {art.num(b, 1)}" for a, b in poly), stroke, width)
    for _, poly in p.leaders:
        p.circle(*poly[-1], 3.6, color, BG, 1.5)
    return bot_y + bh


def masonry(p, y, key, cards, cols):
    """Cards dealt, in order, to whichever of `cols` equal columns is shortest. cards: (title, rows, kw, hold, note)."""
    color, gap = SECTION[key], 20
    w = (IW - (cols - 1) * gap) / cols
    ends = [0] * cols
    for title, rows, kw, hold, note in cards:
        i = ends.index(min(ends))
        ends[i] += p.card(MX + i * (w + gap), y + ends[i], w, color, title, rows, kw=kw, hold=hold, note=note) + 16
    return y + max(ends) - 16


def section_shift(p, y, g, n):
    y = p.header(y, n, "shift", *g["sections"]["shift"]) + 20
    return masonry(p, y, "shift", g["shift"], 3)


def section_keys(p, y, g, n):
    k, color = g["keys"], SECTION["keys"]
    y = p.header(y, n, "keys", *g["sections"]["keys"]) + 20
    w = (IW - 20) / 2
    ends = []
    for x, rows in ((MX, k["left"]), (MX + w + 20, k["right"])):
        cy = y
        for title, text in rows:
            if p.adv("Bold", title, 17) > 128:
                fail(f"keys row {clip_name(title)!r} is wider than its label column")
            lines = p.wrap("Medium", text, 17, w - 150 - 12, f"keys row {title!r}: ")
            hh = LH * len(lines) + 12
            p.rect(x, cy, w, hh, PANEL, art.mix(LINE, color, 0.35), 8, 1.2)
            p.put("Bold", title, 17, x + 12, cy + 21, color)
            for i, ln in enumerate(lines):
                p.put("Medium", ln, 17, x + 150, cy + 21 + i * LH, TEXT)
            p.said.append(f"{title}: {text}")
            cy += hh + 6
        ends.append(cy)
    return max(ends) - 6


def section_pages(p, y, g, n):
    y = p.header(y, n, "pages", *g["sections"]["pages"]) + 20
    color = SECTION["pages"]
    w, label = (IW - 20) / 2, 164
    rows, split = g["pages"], g["pages_left"]
    ends = []
    for x, part in ((MX, rows[:split]), (MX + w + 20, rows[split:])):
        cy = y
        for button, sub, chips in part:
            bw = p.adv("Bold", button, 19) + 24
            p.rect(x, cy, bw, 30, color, None, 8)
            p.put("Bold", button, 19, x + bw / 2, cy + 22, BG, "middle")
            if sub:
                p.put("Medium", sub, 17, x + bw + 10, cy + 22, MUTED, maxw=label - bw - 20, what="page row ")
            lines = p.flow(chips, w - label, f"page row {button}: ")
            for i, line in enumerate(lines):
                cx = x + label
                for j, (chip, cw) in enumerate(line):
                    p.chip(cx, cy + i * CHIP_H, chip.lstrip("*"), color, chip.startswith("*"))
                    cx += cw
                    if j < len(line) - 1:
                        p.path(
                            f"M{art.num(cx + 2, 1)} {art.num(cy + i * CHIP_H + 9, 1)}"
                            f"L{art.num(cx + 7, 1)} {art.num(cy + i * CHIP_H + 15, 1)}"
                            f"L{art.num(cx + 2, 1)} {art.num(cy + i * CHIP_H + 21, 1)}",
                            color,
                            2.2,
                        )
                        cx += 8
            p.said.append(
                f"{button}{' (' + sub + ')' if sub else ''}: " + ", ".join(c.lstrip("*") for c in chips) + "."
            )
            cy += CHIP_H * len(lines) + 8
        ends.append(cy)
    y = max(ends) + 4
    for note in g["pages_notes"]:
        for ln in p.wrap("Medium", note, 17, IW, "page note "):
            p.put("Medium", ln, 17, MX, y + 15, MUTED)
            y += LH
        p.said.append(note)
    return y


def section_new(p, y, g, n):
    y = p.header(y, n, "pages", *g["sections"]["new"]) + 20
    return masonry(p, y, "pages", [(t, kvs(*rows), 100, False, None) for t, rows in g["new"]], 3)


def section_keep(p, y, g, n):
    color, gap = SECTION["keep"], 20
    w = (IW - 2 * gap) / 3
    cols = []
    for i, key in enumerate(("rec", "save", "lights")):
        title, sub = g["sections"][key]
        x = MX + i * (w + gap)
        p.rect(x, y, w, 56, p.tint(color, 0.16), None, 12)
        p.rect(x, y, 8, 56, color, None, 4)
        p.circle(x + 38, y + 28, 18, color)
        p.put("Bold", str(n + i), 24, x + 38, y + 37, BG, "middle")
        p.put("Bold", title, 28, x + 66, y + 38, TEXT, maxw=w - 80, what="section ")
        p.said.append(f"SECTION {n + i}, {title}: {sub}.")
        cols.append((x, sub, kvs(*g[key])))
    h = max(p.measure_card(w, sub, rows, 136) for x, sub, rows in cols)
    for x, sub, rows in cols:
        p.card(x, y + 68, w, color, sub, rows, kw=136, h=h)
    return y + 68 + h


def title_block(p, g):
    y0 = 36
    for i, c in enumerate(art.INKS):
        p.rect(MX + i * IW / 8, y0, IW / 8 + 0.5, 6, c)
    a, b = g["name"]
    wa = p.put("Bold", a, 60, MX, y0 + 76, TEXT)
    p.put("Bold", b, 60, MX + wa + 18, y0 + 76, SECTION["device"])
    for i, ln in enumerate(p.wrap("Medium", g["tagline"], 22, 760, "tagline ")):
        p.put("Medium", ln, 22, MX, y0 + 112 + i * 28, MUTED)
    lx = MX + IW - 470
    p.rect(lx, y0 + 26, 470, 118, PANEL, LINE, 12)
    for i, (kind, text) in enumerate(g["legend"]):
        p.icon(kind, lx + 24, y0 + 54 + i * 28, SECTION["device"] if kind == USE else SECTION["shift"])
        p.put("Medium", text, 17, lx + 46, y0 + 60 + i * 28, TEXT, maxw=410, what="legend ")
    for i, ln in enumerate(p.wrap("Medium", g["legend_note"], 17, 430, "legend note ")):
        p.put("Medium", ln, 17, lx + 20, y0 + 118 + i * LH, MUTED)
    p.said.append(g["title"] + ". " + g["tagline"] + " " + g["legend_note"])
    for kind, text in g["legend"]:
        p.said.append(("Press: " if kind == USE else "Hold: ") + text)
    return y0 + 176


def build(guide=None):
    g = GUIDE if guide is None else guide
    p = Poster(g["title"])
    y = title_block(p, g)
    for n, section in enumerate((section_device, section_shift, section_keys, section_pages, section_new, section_keep), 1):
        y = section(p, y, g, n) + 28
    p.put("Medium", g["footer"], 19, W / 2, y + 14, MUTED, "middle", maxw=IW, what="footer ")
    p.said.append(g["footer"])
    p.h = int(y + 44)
    p.desc = "\n".join(p.said)
    return p.svg(18)


def main(argv=None, guide=None):
    argv = sys.argv[1:] if argv is None else argv
    out = Path(argv[0]) if argv else OUT
    try:
        svg = build(guide)
    except FitError as e:
        print(f"make_controls_art: {e}", file=sys.stderr)
        return 1
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write(svg)
    print(f"{out} {len(svg)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
