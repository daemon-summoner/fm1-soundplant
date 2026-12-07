#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Drive an attached FM-1 as a player does, to reproduce and measure what happens on the hardware (for an agent
session or by hand): make a song in the Garden, play it, read the audio load, look for crashes. Built on
base/tools/fm1_remote.py (buttons, encoders, the screen reader) and tools/perf_read.py (the profiler). Needs mido
with python-rtmidi; run it with that Python.

  tools/fm1_drive.py COMMAND [ARG ...] [COMMAND ...]      commands run in order; any failure stops with its reason
    screen                      the screen in words (what the screen reader says now)
    home                        leave any list or question (never answers a question yes)
    page NAME                   HOME, then SELECT until the screen says "NAME, page" (Mix Arrange Song Garden ...)
    list                        open the page's SEL list
    row NAME                    move to the row called NAME in the open list (refuses a row that destroys: CLEAR..)
    set NAME N                  row NAME, then turn ALGO N detents (an enumerated or numeric row's value); prints it
    do NAME                     row NAME, then SEL; prints what it says (a question stops here: see confirm)
    confirm                     SEL = yes to the question on the screen (only after a do that asked one)
    scratch                     load a built-in song, which has no project slot, so what is made next is never saved
                                over a project (a question about unsaved changes stops it: the changes are the
                                player's)
    demo NAME                   load the built-in song whose name has NAME (dark, viper, night): a fixed workload
                                to compare builds on; a question about unsaved changes is answered by `confirm`
    load N                      load Project N (1..3); when the song in memory has unsaved changes the FM-1 asks
                                first: answer it with `confirm`
    grow [STYLE]                Garden: STYLE (any house techno acid ambient dnb synthwave lofi idm), GROW SONG:
                                a 4-scene song
    plant [STYLE]               Garden: STYLE, PLANT ALL: the current scene
                                (grow and plant refuse while a project slot is open: AUTOSAVE would write the song
                                over it three seconds after it stops; `scratch` first, or --overwrite-open)
    unmute                      CC 9 = 0 on MIDI channels 1..8 (a generated song starts with tracks muted at the
                                mixer, and the bus and the voices then do not run)
    play | stop                 PLAY until the screen says playing / stopped
    notes N[,N..] [SECS]        MIDI notes (60 = middle C) on channel 12, to the selected instrument track, held SECS (1)
    cc N=V [N=V ..]             control changes on the master channel (11), e.g. 14=40
    measure [SECS] [EVERY]      the profiler every EVERY s (3) for SECS (15), with its parts; then a summary: the
                                audio load's mean and worst block, the voices and guard, and the missed blocks and
                                voice steals during the window (the FM-1's own counters run from power-on); the
                                scene the song was in is read at each reading
    crashes                     the crash history kept in flash ("none saved" is the good answer)
  Example, one song's load per scene, the player's project kept:
    fm1_drive.py scratch grow techno unmute play measure 40 3 stop crashes load 3 confirm
  --port NAME: the FM-1's MIDI port (part of its name).  --overwrite-open: let grow and plant change an open slot.
Navigation reads every answer: a row or page it cannot find stops the run and lists what it did see, so a
changed UI is reported, not stepped through blind. A generated song changes the song in memory, and AUTOSAVE (a
setting of each project) writes a change over the open slot three seconds after the FM-1 stops: grow and plant
refuse while a slot is open. Do not switch AUTOSAVE to get round it: turning it either way saves the project at
once. Back the device up first with base/tools/fm1_backup.py when its projects matter."""

import re
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "base" / "tools"))
sys.path.insert(0, str(ROOT / "tools"))
import fm1_remote as fr
import perf_read as pr

STYLES = [
    "any",
    "house",
    "techno",
    "acid",
    "ambient",
    "dnb",
    "synthwave",
    "lofi",
    "idm",
]
DESTRUCTIVE = re.compile(
    r"\b(CLEAR|DELETE|FORGET|ERASE|RESET|FORMAT|WIPE|REMOVE|DISCONNECT|SAVE TO|NEW PROJECT)\b"
)
PAGE_RE = re.compile(r"([\w ]+), page (\d+) of (\d+)")
ON_SCREEN = re.compile(
    r"\bpage \d+ of \d+|\blist\.|\?"
)  # (the screen's words, not a page's hint line: "SELECT: page.")
PLAY_RE = re.compile(r"\b(playing|stopped)\b")
NOTE_CH = 11  # (channel 12: the selected instrument track)
MASTER_CH = 10  # (channel 11: the master controls)


class Stop(SystemExit):
    pass


def fail(msg):
    raise Stop(f"fm1_drive: {msg}")


class Drive:
    def __init__(self, port=None):
        self.fm = fr.FM1(port)
        self.hello_t = 0.0
        self.overwrite_open = False
        self.said(0.4)

    def beat(self):
        """HELLO again every 1.5 s: the FM-1 drops a reader it has not heard for 5 s and then says nothing"""
        if time.time() - self.hello_t > 1.5:
            self.fm.sysex(fr.SR + [1, 1])
            self.hello_t = time.time()

    def said(self, secs=0.7, until=None):
        """what the screen reader says over the next secs (each message a string), ending early once until(text)"""
        out, end = [], time.time() + secs
        while time.time() < end:
            self.beat()
            for m in self.fm.inp.iter_pending():
                if (
                    m.type == "sysex"
                    and list(m.data[:3]) == fr.SR
                    and len(m.data) > 5
                    and m.data[3] == 16
                ):
                    out.append(bytes(m.data[5:]).decode("latin1", "replace"))
                    if until and until(out[-1]):
                        return out
            time.sleep(0.01)
        return out

    def idle(self, secs):
        self.said(secs)

    def screen(self):
        self.said(0.15)
        self.fm.sysex(fr.SR + [3])
        said = self.said(2.5, until=ON_SCREEN.search)
        return said[-1] if said and ON_SCREEN.search(said[-1]) else " ".join(said)

    def tap(self, btn, secs=0.5, until=None):
        self.fm.run(["tap", btn])
        return self.said(secs, until)

    def turn(self, enc, n, secs=0.5, until=None):
        self.fm.run(["turn", enc, str(n)])
        return self.said(secs, until)

    def home(self):
        for _ in range(6):
            s = self.screen()
            if " list." in s or "?" in s:
                self.tap("HOME")
            elif PAGE_RE.search(s):
                return s
        fail(
            f"HOME did not leave the list or question; the screen says: {self.screen()}"
        )

    def page(self, name, via=None):
        s = self.home()
        if via:
            self.tap(via, 0.8)
            s = self.screen()
        seen = []
        for attempt in range(2):
            turned = []
            for _ in range(14):
                m = PAGE_RE.search(s)
                if not m:
                    fail(f"no page on the screen while looking for {name!r}: {s!r}")
                if m.group(1).strip().lower() == name.lower():
                    return s
                head = f"{m.group(1).strip()} {m.group(2)}/{m.group(3)}"
                if (
                    head in turned
                ):  # (a whole turn of this group of pages, and not there)
                    break
                turned.append(head)
                self.turn("SELECT", 1, 0.6, until=ON_SCREEN.search)
                s = self.screen()
            seen += turned
            if via or attempt:
                break
            self.tap(
                "HOME", 0.8
            )  # (the group the walk started in has no such page: HOME's own)
            s = self.screen()
        fail(f"no page {name!r} reached by SELECT; saw: {'; '.join(seen)}")

    def list_open(self):
        said = self.tap("SEL", 1.0, until=lambda t: " list." in t or "?" in t)
        s = " ".join(said)
        if " list." not in s:
            fail(f"SEL did not open a list; the screen says: {self.screen()}")
        return re.sub(r"^.*?(\w+ list\.)", r"\1", s)

    def row(self, name):
        want = re.compile(rf"(^|\. ){re.escape(name)}\b", re.IGNORECASE)
        if DESTRUCTIVE.search(name.upper()):
            fail(f"row {name!r} destroys data; refused (press it by hand)")
        s = self.screen()
        if " list." not in s:
            fail(f"row {name}: no list is open (screen: {s})")
        if want.search(self.body(s)):
            return self.body(s)
        seen, total = [], None
        body = self.step(0)
        for _ in range(
            80
        ):  # (to the first row: SELECT moves what it likes of a big turn)
            m = re.search(r"(\d+) of \d+", body)
            if not m or int(m.group(1)) <= 1:
                break
            body = self.step(-4 if int(m.group(1)) > 6 else -1)
        for _ in range(80):
            if want.search(body):
                return body
            seen.append(body.split(",")[0])
            m = re.search(r"(\d+) of (\d+)", body)
            if m:
                total = int(m.group(2))
                if int(m.group(1)) >= total:
                    break
            body = self.step(1)
        fail(f"no row {name!r} in the list ({total} rows); saw: {'; '.join(seen)}")

    def step(self, n):
        """SELECT n detents in a list: the row it lands on, as the reader says it (the screen's, if it said nothing)"""
        said = self.turn("SELECT", n, 0.6, until=lambda t: " of " in t) if n else []
        row = " ".join(t for t in said if " of " in t)
        return self.body(row or self.screen())

    @staticmethod
    def body(s):
        """a list row's words: the screen text without the page's 'X list.' lead and the hint lines"""
        return re.sub(r"^.*? list\.\s*", "", s).strip()

    def set_row(self, name, n):
        self.row(name)
        self.turn("ALGO", n, 0.6)
        return self.screen()

    def do(self, name):
        self.row(name)
        return " ".join(self.tap("SEL", 1.2))

    def confirm(self):
        s = self.screen()
        if "?" not in s:
            fail(f"nothing asks a question; the screen says: {s}")
        return " ".join(self.tap("SEL", 1.2))

    def style(self, style):
        """Garden's STYLE row to style (turn ALGO until the row says it)"""
        if style not in STYLES:
            fail(f"style {style!r}: one of {' '.join(STYLES)}")
        body = self.row("STYLE")
        for _ in range(len(STYLES) + 1):
            if re.search(rf"STYLE {style}\b", body):
                return body
            self.turn("ALGO", 1, 0.5)
            body = self.body(self.screen())
        fail(f"STYLE never said {style!r}; last: {body}")

    def glo_list(self):
        """GLO's list open (it opens with the projects, on every GLO page)"""
        self.home()
        self.tap("GLO", 0.8)
        return self.list_open()

    def leave_glo(self):
        self.home()
        self.tap("HOME", 0.8)

    def open_slot(self):
        """the project slot (1..3) the FM-1 has open, None when the song in memory has none (a built-in song, a new
        one): GLO's list marks the open slot's row (OPEN)"""
        self.glo_list()
        found = None
        body = self.row("PROJ 1")
        for n in (1, 2, 3):
            if not re.match(rf"PROJ {n}\b", body):
                fail(f"GLO's list: expected the row PROJ {n}, it says: {body}")
            if "(OPEN)" in body.upper():
                found = n
            if n < 3:
                body = self.step(1)
        self.leave_glo()
        return found

    def pick_project(self, wanted, what):
        """GLO's LOAD PROJECT row turned until its text satisfies wanted, then SEL; what the FM-1 says"""
        self.glo_list()
        body = self.row("LOAD PROJECT")
        for _ in range(40):
            if wanted(body):
                break
            self.turn("ALGO", 1, 0.5)
            body = self.body(self.screen())
        else:
            fail(f"LOAD PROJECT never said {what}; last: {body}")
        return " ".join(self.tap("SEL", 1.5))

    def scratch(self):
        if self.open_slot() is None:
            return "no slot is open: the song in memory is a scratch one"
        said = self.pick_project(
            lambda b: not re.search(r"Project \d", b), "a built-in song"
        )
        s = self.screen()
        if "?" in s:
            self.home()
            fail(
                f"the open project has unsaved changes ({s}); they are the player's: not discarded"
            )
        slot = self.open_slot()
        if slot is not None:
            fail(
                f"a built-in song was picked but Project {slot} is still open; the FM-1 said: {said}"
            )
        return said

    def demo(self, name):
        """a built-in song by (part of) its name, from GLO's LOAD PROJECT list: a fixed workload to compare builds on;
        it has no project slot. A question about unsaved changes is the player's: `confirm` answers it"""
        want = name.lower()
        said = self.pick_project(
            lambda b: re.search(r"Demo: ", b) and want in b.lower(),
            f"the built-in song {name!r}",
        )
        s = self.screen()
        if "?" in s:
            return f"{s} (`confirm` discards the unsaved changes and loads the song)"
        slot = self.open_slot()
        if slot is not None:
            fail(
                f"the song {name!r} was picked but Project {slot} is open; the FM-1 said: {said}"
            )
        return said

    def load(self, n):
        said = self.pick_project(
            lambda b: re.search(rf"Project {n}\b", b), f"Project {n}"
        )
        s = self.screen()
        if "?" in s:
            return f"{s} (`confirm` discards the unsaved changes and loads Project {n})"
        slot = self.open_slot()
        if slot != n:
            fail(
                f"Project {n} was picked but the open slot is {slot}; the FM-1 said: {said}"
            )
        return said

    def guard_open_project(self):
        """a generated song is a change to the song in memory, which AUTOSAVE writes over the open slot"""
        if self.overwrite_open:
            return
        slot = self.open_slot()
        if slot is not None:
            fail(
                f"Project {slot} is open: AUTOSAVE would write the song over it three seconds after it stops. "
                "Run `scratch` first (a built-in song has no slot), or pass --overwrite-open"
            )

    def garden(self, action, style):
        self.guard_open_project()
        self.page("Garden")
        self.list_open()
        if style:
            self.style(style)
        said = self.do(action)
        self.home()
        self.home()
        return said

    def unmute(self):
        for ch in range(8):
            self.fm.out.send(
                self.fm.mido.Message("control_change", channel=ch, control=9, value=0)
            )
            time.sleep(0.01)

    def playing(self):
        """the transport as the page says it. The FM-1 answers late while a song plays (and says its hints and other
        things between): the question is asked again, and a screen that never says it is a failure, not "stopped"
        (a PLAY pressed on that guess would stop the song)"""
        for _ in range(3):
            self.fm.sysex(fr.SR + [3])
            for t in reversed(self.said(2.0, until=PLAY_RE.search)):
                m = PLAY_RE.search(t)
                if m:
                    return m.group(1) == "playing"
        fail(f"the screen did not say playing or stopped in 6 s: {self.screen()!r}")

    def transport(self, want):
        self.home()
        for _ in range(2):
            if self.playing() == want:
                return
            self.tap("PLAY", 0.5)
            end = (
                time.time() + 4.0
            )  # (a song may take a moment to start: a second press would stop it)
            while time.time() < end and self.playing() != want:
                self.idle(0.5)
        if self.playing() != want:
            fail(f"PLAY did not leave the transport {'playing' if want else 'stopped'}")

    def notes(self, notes, secs):
        for n in notes:
            self.fm.out.send(
                self.fm.mido.Message("note_on", channel=NOTE_CH, note=n, velocity=110)
            )
        self.idle(secs)
        for n in notes:
            self.fm.out.send(
                self.fm.mido.Message("note_off", channel=NOTE_CH, note=n, velocity=0)
            )

    def cc(self, pairs):
        for p in pairs:
            n, v = (int(x) for x in p.split("="))
            self.fm.out.send(
                self.fm.mido.Message(
                    "control_change", channel=MASTER_CH, control=n, value=v
                )
            )

    def scene(self):
        """the scene the page says is playing ("?" when the FM-1 did not say it in time: it answers late under load)"""
        self.fm.sysex(fr.SR + [3])
        for t in reversed(self.said(3.0, until=lambda t: re.search(r"scene \d+", t))):
            m = re.search(r"scene (\d+)", t)
            if m:
                return m.group(1)
        return "?"

    def measure(self, secs, every):
        prev = pr.snap(self.fm, detail=True)
        t0, rows = time.time(), []
        while time.time() - t0 < secs:
            self.idle(every)
            cur = pr.snap(self.fm, detail=True)
            d = pr.diff(prev, cur)
            if not d:
                prev = cur
                continue
            d["new_drops"] = (
                cur["drops"] - prev["drops"]
            ) & 0xFFFFFFFF  # (the FM-1's counters run from power-on)
            d["new_steals"] = (
                cur.get("steals", 0) - prev.get("steals", 0)
            ) & 0xFFFFFFFF
            prev = cur
            rows.append((self.scene(), d))
            print(
                f"[{time.time() - t0:5.1f}s scene {rows[-1][0]}] " + pr.line(d),
                flush=True,
            )
            print(pr.detail_text(d), flush=True)
        if not rows:
            fail(
                "measure: the profiler answered with no audio frames (is the FM-1 running the audio engine?)"
            )
        by = {}
        for sc, d in rows:
            by.setdefault(sc, []).append(d)
        print(
            "summary (per scene: readings, audio load mean / worst block %, master %, voices, guard, "
            "missed blocks and voice steals during the measurement)"
        )
        for sc, ds in sorted(by.items()):
            mean = sum(d["stage"]["all"] for d in ds) / len(ds)
            worst = max(d["worst"]["all"] for d in ds)
            mst = sum(d["stage"]["master"] for d in ds) / len(ds)
            last = ds[-1]
            print(
                f"  scene {sc}: {len(ds)} readings, load {mean:.1f} / {worst:.0f}, master {mst:.1f}, "
                f"voices {last['voices']}/{last['cap']}, guard {last['guard']}, "
                f"drops +{sum(d['new_drops'] for d in ds)}, steals +{sum(d['new_steals'] for d in ds)}"
            )
        return rows


def unanswered(said, after):
    """a load left asking about unsaved changes: only `confirm` may follow, or what runs next would play or change the
    song that was not replaced"""
    if "`confirm`" in said and after and after[0] != "confirm":
        fail(f"the FM-1 is asking about unsaved changes and the next command is {after[0]!r}, not `confirm`")


def run(dr, args):
    i = 0
    while i < len(args):
        c = args[i]
        rest = args[i + 1 :]
        if c == "screen":
            print("screen:", dr.screen())
        elif c == "home":
            print("home:", dr.home())
        elif c == "page" and rest:
            print("page:", dr.page(rest[0]))
            i += 1
        elif c == "list":
            print("list:", dr.list_open())
        elif c == "row" and rest:
            print("row:", dr.row(rest[0]))
            i += 1
        elif c == "set" and len(rest) >= 2:
            print("set:", dr.set_row(rest[0], int(rest[1])))
            i += 2
        elif c == "do" and rest:
            print("do:", dr.do(rest[0]))
            i += 1
        elif c == "confirm":
            print("confirm:", dr.confirm())
        elif c in ("grow", "plant"):
            style = rest[0] if rest and rest[0] in STYLES else None
            said = dr.garden("GROW SONG" if c == "grow" else "PLANT ALL", style)
            print(f"{c}:", said)
            if "4-SCENE SONG" not in said and "PLANTED" not in said:
                fail(f"{c} did not say it was done: {said!r}")
            i += 1 if style else 0
        elif c == "scratch":
            print("scratch:", dr.scratch())
        elif c == "demo" and rest:
            said = dr.demo(rest[0])
            print("demo:", said)
            i += 1
            unanswered(said, args[i + 1 :])
        elif c == "load" and rest and rest[0] in ("1", "2", "3"):
            said = dr.load(int(rest[0]))
            print("load:", said)
            i += 1
            unanswered(said, args[i + 1 :])
        elif c == "unmute":
            dr.unmute()
            print("unmute: CC 9 = 0 on channels 1..8")
        elif c == "play":
            dr.transport(True)
            print("play:", dr.screen())
        elif c == "stop":
            dr.transport(False)
            print("stop:", dr.screen())
        elif c == "notes" and rest:
            dr.notes(
                [int(x) for x in rest[0].split(",")],
                float(rest[1])
                if len(rest) > 1 and re.match(r"[\d.]+$", rest[1])
                else 1.0,
            )
            i += 2 if len(rest) > 1 and re.match(r"[\d.]+$", rest[1]) else 1
        elif c == "cc" and rest:
            pairs = [a for a in rest if re.match(r"\d+=\d+$", a)]
            dr.cc(pairs)
            print("cc:", " ".join(pairs))
            i += len(pairs)
        elif c == "measure":
            nums = [a for a in rest[:2] if re.match(r"[\d.]+$", a)]
            dr.measure(
                float(nums[0]) if nums else 15.0,
                float(nums[1]) if len(nums) > 1 else 3.0,
            )
            i += len(nums)
        elif c == "crashes":
            dr.fm.run(["crashes"])
        else:
            fail(f"unknown or incomplete command {c!r}\n\n{__doc__}")
        i += 1


def main(argv):
    port = None
    if argv[:1] == ["--port"] and len(argv) > 1:
        port, argv = argv[1], argv[2:]
    if not argv or argv[0] in ("-h", "--help"):
        print(__doc__)
        return 0
    over = "--overwrite-open" in argv
    argv = [a for a in argv if a != "--overwrite-open"]
    dr = Drive(port)
    dr.overwrite_open = over
    run(dr, argv)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
