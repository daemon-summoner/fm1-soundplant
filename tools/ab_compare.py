#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""How far an approximate DSP change moved the sound: two directories of the same renders (tools/render_presets.sh
[--roles] run on the old tree and on the new one, copied apart; the dry/ folder holds the voices alone) compared file
by file, in dB. Per file: the level (whole-file RMS) and the peak, the long-term spectrum's shape (24 log bands, 60 Hz
.. 16 kHz, mean absolute difference), the spectrogram distance (mean absolute dB difference of 2048-point frames, over
the bins within 60 dB of the frame's loudest, so the floor does not count), the energy above 12 kHz, and the click
measure (the largest one-sample step against the RMS: a splice or a switch shows). A file is flagged when the level
moves more than --level dB, the shape more than --shape dB, the spectrogram more than --spec dB, or the click measure
more than --click times. Exits 1 when any file is flagged or missing. Needs numpy.
  ab_compare.py OLD_DIR NEW_DIR [--level 0.5] [--shape 1.5] [--spec 3.0] [--click 1.5] [--json FILE]"""

import argparse
import json
import sys
import wave
from pathlib import Path

import numpy as np

NF, HOP, SR = 2048, 1024, 44100
EDGES = np.geomspace(60.0, 16000.0, 25)
FREQ = np.fft.rfftfreq(NF, 1.0 / SR)
BANDS = [(FREQ >= EDGES[i]) & (FREQ < EDGES[i + 1]) for i in range(24)]
HIGH = FREQ >= 12000.0


def load(path):
    with wave.open(str(path), "rb") as w:
        if w.getsampwidth() != 2:
            sys.exit(f"{path}: expected 16-bit PCM")
        ch = w.getnchannels()
        a = (
            np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(np.float64)
            / 32768.0
        )
    return a.reshape(-1, ch).mean(axis=1)


def db(x):
    return 10.0 * np.log10(np.maximum(x, 1e-20))


def spectra(x):
    win = np.hanning(NF)
    starts = range(0, max(len(x) - NF, 1), HOP)
    return np.array(
        [np.abs(np.fft.rfft(np.pad(x, (0, NF))[s : s + NF] * win)) ** 2 for s in starts]
    )


def measure(old, new):
    n = min(len(old), len(new))
    old, new = old[:n], new[:n]
    rms = lambda x: float(np.sqrt(np.mean(x * x)) + 1e-12)
    so, sn = spectra(old), spectra(new)
    shape = lambda s: db(np.array([np.sum(s.sum(axis=0)[m]) for m in BANDS]) + 1e-20)
    bo, bn = shape(so), shape(sn)
    bo, bn = bo - bo.max(), bn - bn.max()
    do, dn = db(so), db(sn)
    live = do >= do.max(axis=1, keepdims=True) - 60.0
    spec = float(np.mean(np.abs(do - dn)[live])) if live.any() else 0.0
    click = lambda x: float(np.max(np.abs(np.diff(x))) / rms(x)) if n > 1 else 0.0
    high = lambda s: float(db(s[:, HIGH].sum()) - db(s.sum()))
    return {
        "level": float(20.0 * np.log10(rms(new) / rms(old))),
        "peak": float(
            20.0
            * np.log10((np.max(np.abs(new)) + 1e-12) / (np.max(np.abs(old)) + 1e-12))
        ),
        "shape": float(np.mean(np.abs(bo - bn))),
        "spec": spec,
        "high": high(sn) - high(so),
        "click": click(new) / max(click(old), 1e-12),
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("old")
    ap.add_argument("new")
    ap.add_argument("--level", type=float, default=0.5)
    ap.add_argument("--shape", type=float, default=1.5)
    ap.add_argument("--spec", type=float, default=3.0)
    ap.add_argument("--click", type=float, default=1.5)
    ap.add_argument("--json")
    a = ap.parse_args()
    old, new = Path(a.old), Path(a.new)
    names = sorted(p.relative_to(old).as_posix() for p in old.rglob("*.wav"))
    if not names:
        sys.exit(f"no .wav files under {old}")
    rows, bad = {}, 0
    print(f"{'file':<34} {'level':>6} {'peak':>6} {'shape':>6} {'spec':>6} {'hi12k':>6} {'click':>6}")
    for n in names:
        if not (new / n).is_file():
            print(f"{n:<34} missing in {new}")
            bad += 1
            continue
        m = measure(load(old / n), load(new / n))
        flag = (
            abs(m["level"]) > a.level
            or m["shape"] > a.shape
            or m["spec"] > a.spec
            or m["click"] > a.click
        )
        bad += flag
        rows[n] = dict(m, flagged=bool(flag))
        mark = "  <-- moved" if flag else ""
        print(
            f"{n[:34]:<34} {m['level']:+6.2f} {m['peak']:+6.2f} {m['shape']:6.2f} {m['spec']:6.2f} "
            f"{m['high']:+6.1f} {m['click']:6.2f}{mark}"
        )
    vals = list(rows.values())
    if vals:
        print(
            f"files {len(vals)}, flagged {sum(v['flagged'] for v in vals)}; "
            f"mean level {np.mean([v['level'] for v in vals]):+.2f} dB, "
            f"mean shape {np.mean([v['shape'] for v in vals]):.2f} dB, "
            f"mean spec {np.mean([v['spec'] for v in vals]):.2f} dB, "
            f"worst spec {max(v['spec'] for v in vals):.2f} dB"
        )
    if a.json:
        Path(a.json).write_text(json.dumps(rows, indent=1))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
