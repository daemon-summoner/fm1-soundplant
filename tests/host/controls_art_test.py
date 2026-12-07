#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The controls guide poster (docs/img/controls.svg): what tools/make_controls_art.py writes, a card and a drawing for
every control (the key bed against base/include/plat.h), shown by README.md and docs/MANUAL.md, outlined and with
nothing external; a string that does not fit stops the generator. Each check also runs on a broken sample.
  tests/host/controls_art_test.py [ROOT]  (tests/run_tests.sh runs it; ROOT: another tree holding the same files)"""

import contextlib
import copy
import io
import re
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = (
    Path(sys.argv[1]).resolve()
    if len(sys.argv) > 1
    else Path(__file__).resolve().parents[2]
)
sys.path.insert(0, str(ROOT / "tools"))
import make_controls_art as gen
import make_manual

POSTER = ROOT / "docs" / "img" / "controls.svg"
SVG_MAX = 400 * 1024
SVG_NS = "{http://www.w3.org/2000/svg}"
OLD = re.compile(r"(?<![A-Za-z])" + "lo" + "om" + r"(?![A-Za-z])", re.IGNORECASE)

bad = 0


def check(what, ok):
    global bad
    print(f"{what:<88} {'ok' if ok else 'FAIL'}")
    bad += not ok


def card_titles(guide):
    """every card title of the device section, by side"""
    dev = guide["device"]
    return {
        side: [title for title, _rows in dev[side]]
        for side in ("left", "top", "right", "bottom")
    } | {"keys": [dev["keys"][0]]}


def device_problems(guide, svg):
    """what the poster lacks of the FM-1's controls: a card in the data, the card's words in the SVG's description"""
    out = []
    want = {
        "left": set(gen.ENCODERS) | set(gen.OCTAVES),
        "top": {"SCREEN"} | set(gen.KNOBS),
        "right": set(gen.BUTTONS_TOP),
        "bottom": set(gen.BUTTONS_BOTTOM),
        "keys": {"KEYS"},
    }
    have = card_titles(guide)
    for side, names in want.items():
        if set(have[side]) != names or len(have[side]) != len(names):
            out.append(
                f"{side}: cards {sorted(have[side])}, controls {sorted(names)}"
            )
    desc = ET.fromstring(svg).find(SVG_NS + "desc").text or ""
    for name in sorted(set().union(*want.values())):
        if not re.search(r"(?m)^" + re.escape(name) + r": \S", desc):
            out.append(f"{name}: no card in the description")
    return out


def svg_problems(raw):
    """what makes an SVG unfit for the page: not XML, no title or description, a <text>, a script, anything loaded"""
    out = []
    if len(raw) >= SVG_MAX:
        out.append(f"{len(raw)} bytes, over {SVG_MAX}")
    try:
        root = ET.fromstring(raw)
    except ET.ParseError as e:
        return out + [f"not XML: {e}"]
    for tag in ("title", "desc"):
        el = root.find(SVG_NS + tag)
        if el is None or not (el.text or "").strip():
            out.append(f"no {tag}")
    for el in root.iter():
        tag = el.tag.removeprefix(SVG_NS)
        if tag in ("text", "script", "foreignObject", "image", "style"):
            out.append(f"<{tag}>")
        for k, v in el.attrib.items():
            name = k.rsplit("}", 1)[-1]
            if name.startswith("on"):
                out.append(f"event handler {name}")
            if name == "href" and not v.startswith("#"):
                out.append(f"external href {v[:40]}")
            if "url(" in v and "url(#" not in v:
                out.append(f"external url {v[:40]}")
    return out


def targets(text):
    """every link and image target of a markdown / HTML file"""
    return [
        a or b
        for a, b in re.findall(
            r"""\]\(([^)\s]+)[^)]*\)|\b(?:href|src)=["']([^"']+)["']""", text
        )
    ]


def shows_poster(path, text):
    """whether a markdown file links or embeds the poster, by the path from the file to it"""
    here = path.parent
    return any(
        (here / t.split("#")[0]).resolve() == POSTER.resolve() for t in targets(text)
    )


def broken_run(change):
    """gen.main on a copy of the words that change() has broken: (exit status, stderr, did it write a file)"""
    guide = copy.deepcopy(gen.GUIDE)
    change(guide)
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp) / "x.svg"
        err = io.StringIO()
        with contextlib.redirect_stderr(err), contextlib.redirect_stdout(io.StringIO()):
            rc = gen.main([str(out)], guide)
        return rc, err.getvalue(), out.exists()


committed_raw = POSTER.read_bytes()
fresh = gen.build()

# ---- 1: the committed poster is what the generator writes
check("the committed poster is what the generator writes", committed_raw.decode("utf-8") == fresh)
check("the generator writes the same bytes twice", gen.build() == fresh)
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp) / "controls.svg"
    with contextlib.redirect_stdout(io.StringIO()):
        rc = gen.main([str(out)])
    check(
        "the generator's own entry point writes those bytes, with unix newlines",
        rc == 0 and out.read_bytes() == committed_raw and b"\r" not in committed_raw,
    )

# ---- 2: every control is in the data, in the description and in the drawing
check("12 buttons, 6 over 6, all different", len(set(gen.BUTTONS_TOP + gen.BUTTONS_BOTTOM)) == 12 and len(gen.BUTTONS_TOP) == len(gen.BUTTONS_BOTTOM) == 6)
check("MASTER, SELECT, PRESETS, ALGORITHM, KNOB 1-4 and OCT-/OCT+", gen.ENCODERS == ("MASTER", "SELECT", "PRESETS", "ALGORITHM") and gen.KNOBS == ("KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4") and gen.OCTAVES == ("OCT-", "OCT+"))
problems = device_problems(gen.GUIDE, fresh)
check("every control has a card in the data and in the description", not problems)
for p in problems:
    print("   ", p)
check(
    "every card says something, in non-blank words",
    all(
        rows and all(str(t).strip() for r in rows for t in r[1:])
        for side in ("left", "top", "right", "bottom")
        for _title, rows in gen.GUIDE["device"][side]
    ),
)
cut = copy.deepcopy(gen.GUIDE)
cut["device"]["left"] = [c for c in cut["device"]["left"] if c[0] != "OCT+"]
check("a poster with no OCT+ card is caught", any("OCT+" in p for p in device_problems(cut, fresh)))
check(
    "a description with no ALGORITHM card is caught",
    any("ALGORITHM" in p for p in device_problems(gen.GUIDE, fresh.replace("ALGORITHM: ", "ALGORITHM "))),
)
extra = copy.deepcopy(gen.GUIDE)
extra["device"]["top"].append(("KNOB 5", [(gen.TXT, "x")]))
check("a card for a control the FM-1 has not is caught", any("KNOB 5" in p for p in device_problems(extra, fresh)))

plat = (ROOT / "base" / "include" / "plat.h").read_text(encoding="utf-8")
keys = {
    colour: [int(n) for n in re.search(r"#define PLAT_" + colour + r"_KEYS \{([^}]*)\}", plat).group(1).split(",")]
    for colour in ("WHITE", "BLACK")
}
after = tuple(sum(w < b for w in keys["WHITE"]) for b in keys["BLACK"])
run, sizes = 1, []
for a, b in zip(after, after[1:]):
    if b - a == 1:
        run += 1
    else:
        sizes.append(run)
        run = 1
sizes.append(run)
check(
    "the key bed is plat.h's: 16 white, 11 black, black N over the gap after the white key the firmware puts it at",
    gen.WHITE_KEYS == len(keys["WHITE"]) == 16 and len(keys["BLACK"]) == 11 and gen.BLACK_AFTER_WHITE == after,
)
check("the black keys come in groups of 3, 2, 3, 2 and 1", sizes == [3, 2, 3, 2, 1])
check(
    "the description says so",
    f"{gen.WHITE_KEYS} white and {len(gen.BLACK_AFTER_WHITE)} black in groups of 3, 2, 3, 2 and 1" in ET.fromstring(fresh).find(SVG_NS + "desc").text,
)
rects = [e for e in ET.fromstring(fresh).iter(SVG_NS + "rect")]
white = [e for e in rects if e.get("fill") == gen.KEY_WHITE]
black = [e for e in rects if e.get("fill") == gen.KEY_BLACK]
check("the drawing has 16 white and 11 black keys", len(white) == 16 and len(black) == 11)
pitch = float(white[1].get("x")) - float(white[0].get("x"))
drawn = tuple(
    round((float(b.get("x")) + float(b.get("width")) / 2 - float(white[0].get("x"))) / pitch)
    for b in black
)
check("each drawn black key sits over the gap the firmware puts it at", drawn == after)
check(
    "a key bed with one black key moved is caught",
    drawn[:-1] + (drawn[-1] - 1,) != after,
)

# ---- 3: the README and the manual show the poster
readme = (ROOT / "README.md").read_text(encoding="utf-8")
manual_path = ROOT / "docs" / "MANUAL.md"
manual = manual_path.read_text(encoding="utf-8")
check("the poster file exists", POSTER.is_file())
check("README.md shows docs/img/controls.svg", shows_poster(ROOT / "README.md", readme))
check("docs/MANUAL.md shows docs/img/controls.svg", shows_poster(manual_path, manual))
check(
    "README.md links the poster from its image, with alt text",
    re.search(
        r'<a href="docs/img/controls\.svg"><img src="docs/img/controls\.svg"[^>]*alt="[^"]{20,}"', readme
    )
    is not None,
)
check(
    "a README that does not mention the poster is caught",
    not shows_poster(ROOT / "README.md", readme.replace("controls.svg", "controls-gone.svg")),
)
check(
    "a manual that points at the wrong folder is caught",
    not shows_poster(manual_path, manual.replace('src="img/controls.svg"', 'src="docs/img/controls.svg"')),
)
check("a link to a poster that is not there does not resolve", not (ROOT / "docs" / "img" / "controls-gone.svg").exists())
with tempfile.TemporaryDirectory() as tmp:
    page = Path(tmp) / "manual.html"
    subprocess.run(
        [sys.executable, str(ROOT / "tools" / "make_manual.py"), str(manual_path), str(page)],
        check=True,
        stdout=subprocess.DEVNULL,
    )
    html = page.read_text(encoding="utf-8")
check(
    "the manual page shows it as one full-width figure linked to the file",
    '<figure class="wide"><a href="img/controls.svg"><img src="img/controls.svg"' in html,
)
check(
    "every other image of the manual stays a thumbnail",
    html.count('<figure><img src="img/') == len(make_manual.IMG.findall(manual)) - 1,
)


def moves_images(src):
    """whether the site tool moves both the sources and the links of the manual's img/ to the site's ../img/"""
    return all(f"'{a}=\"img/', '{a}=\"../img/'" in src for a in ("src", "href"))


pages = (ROOT / "tools" / "make_pages.py").read_text(encoding="utf-8")
check("the site tool moves the manual's image sources and links to the site's img/", moves_images(pages))
check(
    "a site tool that moves sources only is caught",
    not moves_images(pages.replace("'href=\"img/'", "'xref=\"img/'")),
)

# ---- 4: the SVG is well-formed, outlined and self-contained
check("the poster is well-formed: title and description, no <text>, nothing external, under 400 KB", not svg_problems(committed_raw))
for p in svg_problems(committed_raw):
    print("   ", p)
root = ET.fromstring(committed_raw)
check("it is 1500 wide, labelled by its title and description", root.get("viewBox", "").startswith("0 0 1500 ") and root.get("role") == "img" and root.get("aria-labelledby") == "ti de")
check("its description is the guide in words (every section, every card)", all(t in (root.find(SVG_NS + "desc").text or "") for t, _sub in gen.GUIDE["sections"].values()))
check("it is drawn with outlined glyphs, not font references", len(root.findall(f"{SVG_NS}defs/{SVG_NS}path")) + len(root.findall(f"{SVG_NS}path")) > 40 and b"font-family" not in committed_raw)
good = committed_raw.replace(b"<title", b"<title ", 1)
check("the sample the next checks break is clean", not svg_problems(good))
check("an SVG that is not XML is caught", any(p.startswith("not XML") for p in svg_problems(good[:-20])))
check("an SVG with no description is caught", "no desc" in svg_problems(re.sub(rb"<desc.*?</desc>", b"<desc/>", good, flags=re.S)))
check("an SVG with live text is caught", "<text>" in svg_problems(good.replace(b"</svg>", b"<text>x</text></svg>")))
check("an SVG with a script is caught", "<script>" in svg_problems(good.replace(b"</svg>", b"<script>x()</script></svg>")))
check("an SVG that loads an outside file is caught", any(p.startswith("external href") for p in svg_problems(good.replace(b"</svg>", b'<use href="https://example.org/a.svg#x"/></svg>'))))
check("an SVG with a handler is caught", "event handler onload" in svg_problems(good.replace(b"<g ", b'<g onload="x()" ', 1)))
check("an SVG over the size budget is caught", any("bytes" in p for p in svg_problems(good + b" " * SVG_MAX)))

# ---- 5: a string that does not fit stops the generator
def first_row(guide):
    return guide["device"]["left"][0][1]


def too_wide_row(guide):
    first_row(guide)[0] = (gen.TXT, "W" * 80)


def too_wide_value(guide):
    guide["shift"][0][1][0] = (gen.KV, "REC", "W" * 80)


def too_wide_footer(guide):
    guide["footer"] = "W" * 200


def too_wide_chip(guide):
    guide["pages"][0] = ("HOME", None, ["W" * 60])


def missing_glyph(guide):
    first_row(guide)[0] = (gen.TXT, "snow ☃ man")


for name, change, needle in (
    ("a word wider than its card", too_wide_row, "W" * 40),
    ("a value wider than its column", too_wide_value, "W" * 40),
    ("a footer wider than the poster", too_wide_footer, "W" * 40),
    ("a chip wider than its column", too_wide_chip, "W" * 40),
    ("a character the font has no glyph for", missing_glyph, "\u2603"),
):
    rc, err, wrote = broken_run(change)
    check(f"{name}: exit 1, the string named, nothing written", rc == 1 and needle in err and not wrote)
rc, err, wrote = broken_run(lambda guide: None)
check("the same words unbroken: exit 0, the file written, no complaint", rc == 0 and wrote and not err)

# ---- the name SoundPlant was forked from is nowhere in the generator, this test or the poster
for path in (ROOT / "tools" / "make_controls_art.py", Path(__file__), POSTER):
    check(f"{path.name} does not use the old project name", not OLD.search(path.read_text(encoding="utf-8")))

print("controls poster:", "all ok" if not bad else f"{bad} FAILED")
sys.exit(1 if bad else 0)
