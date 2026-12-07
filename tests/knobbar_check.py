#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""A knob's bar, as tests/scenarios/knobbar.xy filmed it (one frame every 16 ms; K2 of the Filter page, normal and large
type): a knob at rest draws the same band in every frame; a turned knob's bar glides to its value, never stepping back and
never passing it, and holds there; under MOTION still it is on its value in the first frame.
  tests/knobbar_check.py DIR"""
import sys
from glob import glob
from itertools import pairwise

from PIL import Image, ImageChops

BAND = {"n": (0, 158, 240, 208), "l": (0, 136, 240, 208)}      # app/gfx_soundplant.c BANDS: the knobs' rows
BAR_Y = {"n": 201, "l": 200}                                   # a row through the bar's core
TRACK = (90, 72, 49)                                           # the bar's track at that row (tape deck theme)
INSIDE_X = 72                                                  # a pixel always inside the fill: its colour is the fill's now
X0, X1 = 62, 122                                               # K2's column
EPS = 0.03                                                     # px: the fill's sub-pixel edge is read from 5-6-5 pixels
MIN_TRAVEL = 5.0                                               # px a turn of 24 clicks moves the bar by
MIN_GLIDE = 3                                                  # frames caught between the start and the end of a glide
HOLD = 8                                                       # the last frames of a film: the bar has landed


def frames(d, name, want):
    paths = sorted(glob(f"{d}/{name}_*.png"))
    assert len(paths) == want, f"{name}: {len(paths)} frames (knobbar.xy writes {want})"
    return [Image.open(p).convert("RGB") for p in paths]


def fill_px(im, size):
    """The bar's lit length in px along its core row, as the sum of each pixel's share of fill over track (the colour of
    the fill itself is read inside it: it fades from lit to the track's ink after a touch)"""
    y = BAR_Y[size]
    fc = im.getpixel((INSIDE_X, y))
    d = [f - t for f, t in zip(fc, TRACK)]
    n = sum(v * v for v in d)
    total = 0.0
    for x in range(X0, X1):
        p = im.getpixel((x, y))
        total += min(1.0, max(0.0, sum((q - t) * v for q, t, v in zip(p, TRACK, d)) / n))
    return total


def band(im, size):
    return im.crop(BAND[size])


def same(a, b, size):
    return not ImageChops.difference(band(a, size), band(b, size)).getbbox()


def glide(ims, size, rest, up, fails, label):
    """frames of a bar going from `rest` to its value: a non-stop, non-overshooting walk that ends and stays"""
    p = [fill_px(im, size) for im in ims]
    end = p[-1]
    sign = 1.0 if up else -1.0
    print(f"knobbar {label}: rest {rest:.2f} px, then " + " ".join(f"{v:.2f}" for v in p))
    if sign * (end - rest) < MIN_TRAVEL:
        fails.append(f"{label}: the bar moved {end - rest:+.2f} px (want {sign * MIN_TRAVEL:+.1f} or more)")
    for i, (a, b) in enumerate(pairwise(p)):
        if sign * (b - a) < -EPS:
            fails.append(f"{label}: frame {i + 1} stepped back, {a:.2f} to {b:.2f}")
    peak = max(p) if up else min(p)
    if sign * (peak - end) > EPS:
        fails.append(f"{label}: the bar passed its value ({peak:.2f} against {end:.2f})")
    mid = [v for v in p if sign * (v - rest) > 1.0 and sign * (end - v) > 1.0]
    if len(mid) < MIN_GLIDE:
        fails.append(f"{label}: {len(mid)} frames between the start and the end (want {MIN_GLIDE} or more): it jumped")
    if any(abs(v - end) > EPS for v in p[-HOLD:]):
        fails.append(f"{label}: the bar was still moving in the last {HOLD} frames")
    return end


def check_size(d, size, fails):
    rest = frames(d, f"rest_{size}", 6)
    for i, im in enumerate(rest[1:], 1):
        if not same(rest[0], im, size):
            fails.append(f"{size}: the knobs changed at rest (frame {i})")
    r0 = fill_px(rest[0], size)
    top = glide(frames(d, f"up_{size}", 24), size, r0, True, fails, f"{size} up")
    glide(frames(d, f"down_{size}", 24), size, top, False, fails, f"{size} down")
    return top


def main(d):
    fails = []
    top = {s: check_size(d, s, fails) for s in ("n", "l")}
    still = frames(d, "still_n", 3)
    sp = [fill_px(im, "n") for im in still]
    print(f"knobbar still: {' '.join(f'{v:.2f}' for v in sp)}")
    if any(abs(v - top["n"]) > EPS for v in sp):
        fails.append(f"MOTION still: the bar was not on its value in the first frame ({sp[0]:.2f} against {top['n']:.2f})")
    if not all(same(still[0], im, "n") for im in still[1:]):
        fails.append("MOTION still: the knobs changed after the bar landed")
    print("knobbar: " + ("FAIL: " + "; ".join(fails) if fails else "ok"))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
