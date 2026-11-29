#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Validate fmhub.json, app/fm1.toml, and firmware.json against The Firmware Hub's
auto-update contract and fm1-base's firmware.json rules, with negative tests proving
each check rejects malformed metadata.
  tests/host/fmhub_test.py"""

import io
import json
import re
import struct
import sys
import tempfile
import tomllib
from pathlib import Path
from urllib.parse import urlsplit

ROOT = Path(__file__).resolve().parents[2]
VALID_KINDS = {"synth", "groove", "drums", "chords", "tracker", "other"}
URL_KEYS = ("play", "editor", "cheat", "video")
SOUND_PREFIXES = ("none", "own", "CC0: ", "public domain: ", "licensed: ")
AUDIO_EXTS = {".wav", ".aif", ".aiff", ".flac", ".mp3", ".ogg", ".syx", ".sf2"}
RESERVED_PREFIXES = {"FM-1_0", "FM-1_10", "FM-1_11", "FM-1_900", "FM-1_980"}
HTML_RE = re.compile(r"<[a-zA-Z!/][^>]*>")
LINK_RE = re.compile(r"https?://|www\.", re.IGNORECASE)
COLOR_RE = re.compile(r"^#[0-9a-fA-F]{6}$")
VERIFY_RE = re.compile(r"^hub-[0-9a-f]{4,}$")
PREFIX_RE = re.compile(r"^FM-1_\d+$")

bad = 0


def check(what, ok):
    global bad
    print(f"  {'ok  ' if ok else 'FAIL'} {what}")
    bad += not ok


def image_dims(data):
    """Return (fmt, width, height) for PNG, JPEG, or WebP headers without external deps."""
    if len(data) >= 24 and data[:8] == b"\x89PNG\r\n\x1a\n" and data[12:16] == b"IHDR":
        w, h = struct.unpack(">II", data[16:24])
        return "png", w, h
    if len(data) >= 30 and data[:4] == b"RIFF" and data[8:12] == b"WEBP":
        chunk = data[12:16]
        if chunk == b"VP8X" and len(data) >= 30:
            w = 1 + int.from_bytes(data[24:27], "little")
            h = 1 + int.from_bytes(data[27:30], "little")
            return "webp", w, h
        if chunk == b"VP8 " and len(data) >= 30:
            w = struct.unpack_from("<H", data, 26)[0] & 0x3FFF
            h = struct.unpack_from("<H", data, 28)[0] & 0x3FFF
            return "webp", w, h
        if chunk == b"VP8L" and len(data) >= 25:
            bits = struct.unpack_from("<I", data, 21)[0]
            return "webp", (bits & 0x3FFF) + 1, ((bits >> 14) & 0x3FFF) + 1
    if len(data) >= 4 and data[:2] == b"\xff\xd8":
        i = 2
        while i + 9 <= len(data):
            if data[i] != 0xFF:
                break
            marker = data[i + 1]
            if marker in (0xC0, 0xC1, 0xC2):
                h, w = struct.unpack_from(">HH", data, i + 5)
                return "jpeg", w, h
            if marker in (0xD8, 0xD9, 0x01) or 0xD0 <= marker <= 0xD7:
                i += 2
                continue
            seg = struct.unpack_from(">H", data, i + 2)[0]
            if seg < 2:
                break
            i += 2 + seg
    return None, 0, 0


def repo_has_audio(root):
    for p in root.rglob("*"):
        if not p.is_file():
            continue
        rel = p.relative_to(root)
        if any(part in ("build", ".git", "node_modules") for part in rel.parts):
            continue
        if p.suffix.lower() in AUDIO_EXTS:
            return True
    return False


def hex_luma(color):
    r = int(color[1:3], 16) / 255.0
    g = int(color[3:5], 16) / 255.0
    b = int(color[5:7], 16) / 255.0
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def validate_fmhub(data, root, has_audio=None):
    """Return list of human-readable errors for an fmhub.json object."""
    errs = []
    if not isinstance(data, dict):
        return ["fmhub.json root must be a JSON object"]

    what = data.get("what")
    if not isinstance(what, str) or not what.strip():
        errs.append("what: required non-empty string")
    else:
        if len(what) > 300:
            errs.append(f"what: {len(what)} chars exceeds 300-char Hub limit")
        if HTML_RE.search(what):
            errs.append("what: must be plain text without HTML tags")
        if LINK_RE.search(what):
            errs.append("what: must not contain URLs")

    author = data.get("author")
    if author is not None:
        if not isinstance(author, str) or not author.strip():
            errs.append("author: must be a non-empty string")
        elif len(author) > 60:
            errs.append(f"author: {len(author)} chars exceeds 60-char Hub limit")

    kinds = data.get("kinds")
    if not isinstance(kinds, list) or not kinds:
        errs.append("kinds: must be a non-empty list")
    else:
        bad_kinds = [k for k in kinds if not isinstance(k, str) or k not in VALID_KINDS]
        if bad_kinds:
            errs.append(f"kinds: unsupported value(s) {bad_kinds}")
        if len(set(kinds)) != len(kinds):
            errs.append("kinds: duplicate entries")

    img = data.get("image")
    if not isinstance(img, str) or not img or img.startswith("/") or ".." in Path(img).parts:
        errs.append("image: must be a safe repo-relative path")
    else:
        p = root / img
        if not p.is_file():
            errs.append(f"image: file not found ({img})")
        else:
            raw = p.read_bytes()
            if len(raw) > 300 * 1024:
                errs.append(f"image: {len(raw)} B exceeds 300 KB Hub limit")
            fmt, w, h = image_dims(raw)
            if fmt not in ("png", "webp", "jpeg"):
                errs.append("image: must be PNG, WebP, or JPEG")
            elif w != h or not (240 <= w <= 1024):
                errs.append(f"image: must be square 240..1024 px, got {w}x{h}")

    color = data.get("color")
    if color is not None:
        if not isinstance(color, str) or not COLOR_RE.match(color):
            errs.append(f"color: must be #RRGGBB hex, got {color!r}")
        elif hex_luma(color) < 0.25:
            errs.append(f"color: {color} is too dark for dark UI cards (luma {hex_luma(color):.2f} < 0.25)")

    for key in URL_KEYS:
        if key not in data:
            continue
        val = data[key]
        if not isinstance(val, str):
            errs.append(f"{key}: must be an https:// URL string")
            continue
        u = urlsplit(val)
        if u.scheme != "https" or not u.netloc:
            errs.append(f"{key}: must be a valid https:// URL, got {val!r}")

    if has_audio is None:
        has_audio = repo_has_audio(root)
    sounds = data.get("sounds")
    if has_audio and not isinstance(sounds, str):
        errs.append("sounds: required when repository contains audio/sample assets")
    if sounds is not None:
        if not isinstance(sounds, str) or not sounds.strip():
            errs.append("sounds: must be a non-empty string")
        elif not any(
            sounds == p if not p.endswith(" ") else sounds.startswith(p) and len(sounds) > len(p)
            for p in SOUND_PREFIXES
        ):
            errs.append(f"sounds: must start with one of {SOUND_PREFIXES}")

    if "verify" in data:
        v = data["verify"]
        if not isinstance(v, str) or not VERIFY_RE.match(v):
            errs.append(f"verify: must match hub-<hex>, got {v!r}")

    return errs


def validate_toml_and_firmware_json(toml_data, fw_json, fmhub_data, root):
    errs = []
    prefix = toml_data.get("id_prefix", "")
    if not isinstance(prefix, str) or not PREFIX_RE.match(prefix):
        errs.append(f"fm1.toml id_prefix: invalid format {prefix!r}")
    elif prefix in RESERVED_PREFIXES:
        errs.append(f"fm1.toml id_prefix: {prefix} collides with reserved/existing Hub prefix")

    toml_author = toml_data.get("author", "")
    if not toml_author or toml_author == "Charles Vestal":
        errs.append(f"fm1.toml author: must identify SoundPlant's maintainer, got {toml_author!r}")
    if fmhub_data.get("author") and toml_author != fmhub_data.get("author"):
        errs.append(f"author mismatch: fm1.toml={toml_author!r} vs fmhub.json={fmhub_data.get('author')!r}")

    desc = toml_data.get("description", "")
    if not isinstance(desc, str) or not desc.strip() or len(desc) > 600:
        errs.append(f"fm1.toml description: required string <= 600 chars (got {len(desc)})")
    if "eleven engines" in desc.lower():
        errs.append("fm1.toml description: still contains stale upstream 'eleven engines' wording")

    shot = toml_data.get("screenshot", "")
    if not isinstance(shot, str) or not shot.endswith(".png") or not (root / shot).is_file():
        errs.append(f"fm1.toml screenshot: must point to existing PNG ({shot!r})")
    else:
        fmt, w, h = image_dims((root / shot).read_bytes())
        if fmt != "png" or w != h or w < 240:
            errs.append(f"fm1.toml screenshot: must be square PNG >= 240 px, got {fmt} {w}x{h}")

    if fw_json is not None:
        if fw_json.get("author") != toml_author:
            errs.append(f"firmware.json author {fw_json.get('author')!r} != fm1.toml {toml_author!r}")
        if fw_json.get("description") != desc:
            errs.append("firmware.json description is out of sync with app/fm1.toml (rebuild host/firmware)")
        if fw_json.get("screenshot") != shot:
            errs.append(f"firmware.json screenshot {fw_json.get('screenshot')!r} != fm1.toml {shot!r}")
        flash = fw_json.get("hardware", {}).get("flash", [])
        if "856014" not in flash or "B36014" not in flash:
            errs.append(f"firmware.json hardware.flash must support both Puya (856014) and UC (B36014): {flash}")

    return errs


def make_png(w, h, pad=0):
    """Minimal valid PNG header + dummy payload bytes for negative size/dimension tests."""
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + struct.pack(">I", 13) + b"IHDR" + ihdr + b"\x00" * (4 + pad)


def main():
    print("-- fmhub.json, app/fm1.toml, and firmware.json contract checks")
    fmhub_path = ROOT / "fmhub.json"
    toml_path = ROOT / "app" / "fm1.toml"
    fw_path = ROOT / "firmware.json"

    fmhub = json.loads(fmhub_path.read_text(encoding="utf-8"))
    toml_data = tomllib.loads(toml_path.read_text(encoding="utf-8"))
    fw_json = json.loads(fw_path.read_text(encoding="utf-8")) if fw_path.is_file() else None

    hub_errs = validate_fmhub(fmhub, ROOT)
    check(f"fmhub.json valid for The Firmware Hub ({hub_errs})", not hub_errs)

    meta_errs = validate_toml_and_firmware_json(toml_data, fw_json, fmhub, ROOT)
    check(f"app/fm1.toml + firmware.json consistent and Hub-safe ({meta_errs})", not meta_errs)

    # Negative tests: prove every rule rejects invalid input
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        (tmp / "card.png").write_bytes(make_png(240, 240))
        (tmp / "rect.png").write_bytes(make_png(320, 240))
        (tmp / "tiny.png").write_bytes(make_png(128, 128))
        (tmp / "huge.png").write_bytes(make_png(240, 240, pad=310 * 1024))
        base_ok = {
            "what": "Clean pocket groovebox firmware for FM-1.",
            "author": "daemon-summoner",
            "kinds": ["groove", "synth"],
            "image": "card.png",
            "color": "#5eead4",
            "play": "https://example.com/emu/",
            "sounds": "none",
        }
        check("negative-test baseline passes", not validate_fmhub(base_ok, tmp, has_audio=True))

        cases = [
            ("what > 300 chars", {**base_ok, "what": "x" * 301}, True),
            ("what with HTML tag", {**base_ok, "what": "Nice <b>synth</b>"}, True),
            ("what with URL", {**base_ok, "what": "See https://example.com"}, True),
            ("empty kinds", {**base_ok, "kinds": []}, True),
            ("invalid kind", {**base_ok, "kinds": ["modular"]}, True),
            ("missing image", {**base_ok, "image": "nope.png"}, True),
            ("non-square image", {**base_ok, "image": "rect.png"}, True),
            ("too-small image", {**base_ok, "image": "tiny.png"}, True),
            ("oversized image (>300KB)", {**base_ok, "image": "huge.png"}, True),
            ("path traversal image", {**base_ok, "image": "../card.png"}, True),
            ("too-dark color", {**base_ok, "color": "#090b10"}, True),
            ("non-https play URL", {**base_ok, "play": "http://example.com/emu/"}, True),
            ("missing sounds when audio present", {k: v for k, v in base_ok.items() if k != "sounds"}, True),
            ("invalid sounds prefix", {**base_ok, "sounds": "MIT samples"}, True),
            ("malformed verify token", {**base_ok, "verify": "bad-token"}, True),
        ]
        for label, payload, has_aud in cases:
            errs = validate_fmhub(payload, tmp, has_audio=has_aud)
            check(f"rejects {label}", bool(errs))

        check("accepts valid verify token", not validate_fmhub({**base_ok, "verify": "hub-9a4f02c1"}, tmp, has_audio=True))

        bad_toml = {**toml_data, "id_prefix": "FM-1_10"}
        check("rejects colliding id_prefix FM-1_10", bool(validate_toml_and_firmware_json(bad_toml, fw_json, fmhub, ROOT)))
        bad_author = {**toml_data, "author": "Charles Vestal"}
        check("rejects stale upstream author", bool(validate_toml_and_firmware_json(bad_author, fw_json, fmhub, ROOT)))

    print("fmhub tests passed" if not bad else "FMHUB TESTS FAILED")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
