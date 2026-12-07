#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""tools/fm1_drive.py against a simulated FM-1 that speaks the screen reader's protocol the way the firmware does
(base/device/announce.c: silent until a HELLO, dropped after 5 s without one, SELECT moving a list less than it is
asked, nothing said when a list's end stops it): navigation by what the screen says, the style row, a destructive
row refused before any SEL is pressed, a missing page or row reported with what was seen, a question never answered
without `confirm`, the unmute CCs. Needs no MIDI.
  tests/host/drive_test.py [ROOT]  (tests/run_tests.sh runs it; ROOT: another tree holding the same files)"""

import sys
from pathlib import Path

ROOT = (
    Path(sys.argv[1]).resolve()
    if len(sys.argv) > 1
    else Path(__file__).resolve().parents[2]
)
sys.path.insert(0, str(ROOT / "tools"))
import fm1_drive as fd


class Clock:
    """the time the tool and the simulated FM-1 share: sleeping advances it, nothing waits"""

    def __init__(self):
        self.t = 1000.0

    def time(self):
        return self.t

    def sleep(self, s):
        self.t += s


CLOCK = Clock()
fd.time = CLOCK
fr = fd.fr
PAGES = ["Mix", "Arrange", "Song", "Garden"]
GLO_PAGES = ["Mix", "FX I", "Setup"]
HINT = "PRESETS: history. SEL: style, plant, song. SELECT: page."
PROJ_ROWS = ["PROJ 1", "PROJ 2", "PROJ 3", "LOAD PROJECT", "SAVE TO", "NEW PROJECT"]
PICKS = ["Project 1", "Project 2", "Project 3", "Demo: House", "Demo: Ambient"]
ROWS = ["STYLE", "PLANT ALL", "PLANT STATIC", "GROW SONG", "FREEZE ALL", "CLEAR SONG"] + [f"ROW {k}" for k in range(7, 27)]


class Msg:
    def __init__(self, data, due=0.0):
        self.type = "sysex"
        self.data = data
        self.due = due


class Port:
    def __init__(self, dev):
        self.dev = dev
        self.sent = []

    def iter_pending(self):
        ready = [m for m in self.dev.q if m.due <= CLOCK.t]
        self.dev.q = [m for m in self.dev.q if m.due > CLOCK.t]
        return ready

    def send(self, m):
        self.sent.append(m)


class Mido:
    class Message:
        def __init__(self, type, **kw):
            self.type = type
            self.kw = kw


class FakeFM1(Mido):
    """the FM-1: a page chain, GLO's list (the projects, then a page's rows), the Garden's list, a song that is
    a slot's or a built-in one's; says what changes only while a reader is listening; a song changed while a slot
    is open is written over it (AUTOSAVE)"""

    def __init__(self, port=None, grow_says=True, slot=2, loads=True, play_lag=1.2, play_works=True, slow=0.0):
        self.heard = -99.0
        self.q = []
        self.page = 0
        self.chain = PAGES
        self.list = False
        self.row = 0
        self.asking = None
        self.style = 0
        self.slot = slot                      # the open slot, 0-based; None: a built-in song
        self.pick = 1
        self.dirty = False
        self.glo_pg = 0
        self.grown = 0
        self.styled = 0
        self.written = []                     # the slots a generated song was written over
        self.loads = []
        self.grow_says = grow_says
        self.loads_work = loads
        self.is_playing = False
        self.flip_at = None
        self.play_lag = play_lag
        self.slow = slow
        self.play_works = play_works
        self.presses = []
        self.out = Port(self)
        self.inp = Port(self)
        self.mido = Mido

    def listening(self):
        return CLOCK.t - self.heard <= 5.0

    def say(self, *texts, delay=0.0):
        if self.listening():
            for t in texts:
                self.q.append(Msg(fr.SR + [16, 0] + list(t.encode("ascii")), CLOCK.t + delay))

    def rows(self):
        page = self.chain[self.page]
        if self.chain is GLO_PAGES:
            return PROJ_ROWS + ["ROW A", "ROW B"]
        return ROWS if page == "Garden" else ["ROW A", "ROW B"]

    def where(self):
        if self.asking:
            return self.asking[0]
        if self.list:
            return f"{self.chain[self.page]} list. {self.rowtext()}"
        self.settle()
        return f"{self.chain[self.page]}, page {self.page + 1} of {len(self.chain)}. {'playing' if self.is_playing else 'stopped'}, tempo 120, scene 1."

    def settle(self):
        """a PLAY press takes effect play_lag s later (the song starts at its bar)"""
        if self.flip_at is not None and CLOCK.t >= self.flip_at:
            self.is_playing = not self.is_playing
            self.flip_at = None

    def rowtext(self):
        name = self.rows()[self.row]
        val = ""
        if name == "STYLE":
            val = f" {['any', 'house', 'techno', 'ambient'][self.style]}"
        elif name.startswith("PROJ "):
            n = int(name[5]) - 1
            name += " (OPEN)" if n == self.slot else ""
            val = ", 120 bpm, 1 scene"
        elif name == "LOAD PROJECT":
            val = f" {PICKS[self.pick]}" + (" (open)" if self.pick == self.slot else "")
        return f"{name}{val}, {self.row + 1} of {len(self.rows())}"

    def sysex(self, data):
        if list(data[:3]) == fr.SR and data[3] == 1:
            if not self.listening():
                self.heard = CLOCK.t
                self.say(self.where())
            self.heard = CLOCK.t
        elif list(data[:3]) == fr.SR and data[3] == 3:
            self.settle()
            self.say(HINT)
            # (the answer comes late while a song plays and the engine is busy)
            self.say(self.where(), delay=self.slow if self.is_playing else 0.0)

    def yes(self):
        action = self.asking[1]
        self.asking = None
        action()

    def load(self):
        self.loads.append(self.pick)
        if self.loads_work:
            self.slot = self.pick if self.pick < 3 else None
        self.dirty = False
        self.list = False
        self.say("LOADED")

    def run(self, args):
        CLOCK.t += 0.3
        cmd, a = args[0], args[1]
        if cmd == "tap":
            self.presses.append(a)
            if a == "HOME" and (self.asking or self.list):
                self.asking = None
                self.list = False
            elif a == "HOME":
                self.chain = PAGES
                self.page = 0
                self.row = 0
            elif a == "GLO":
                # the page last visited; on one of its pages: the first
                self.page = 0 if self.chain is GLO_PAGES else self.glo_pg
                self.chain = GLO_PAGES
                self.list = False
                self.row = 0
                self.say(self.where())
            elif a == "PLAY":
                self.settle()
                if self.play_works:
                    self.flip_at = CLOCK.t + self.play_lag
            elif a == "SEL" and self.asking:
                self.yes()
            elif a == "SEL" and not self.list:
                self.list = True
                self.say(self.where())
            elif a == "SEL":
                self.act(self.rows()[self.row])
        elif cmd == "turn":
            n = int(args[2])
            if a == "SELECT" and self.list:
                # a big turn moves part of the way (a detent in four): the firmware's own pace is not the caller's
                moved = max(-4, min(4, n))
                row = max(0, min(len(self.rows()) - 1, self.row + moved))
                if row != self.row:
                    self.row = row
                    self.say("ALGO: change. SEL: back.", self.rowtext())
            elif a == "SELECT":
                self.page = (self.page + n) % len(self.chain)
                self.row = 0
                if self.chain is GLO_PAGES:
                    self.glo_pg = self.page
                self.say(self.where())
            elif a == "ALGO" and self.list and self.rows()[self.row] == "STYLE":
                self.style = (self.style + n) % 4
                self.styled += 1
                self.say(self.rowtext())
            elif a == "ALGO" and self.list and self.rows()[self.row] == "LOAD PROJECT":
                self.pick = (self.pick + n) % len(PICKS)
                self.say(self.rowtext())

    def act(self, name):
        if name == "GROW SONG" and self.grow_says:
            self.grown += 1
            self.dirty = True
            if self.slot is not None:
                self.written.append(self.slot)
            self.say(f"4-SCENE SONG {['any', 'house', 'techno', 'ambient'][self.style]}")
        elif name == "CLEAR SONG":
            self.asking = ("CLEAR THE SONG? SEL: yes. HOME: no.", lambda: self.say("DONE"))
            self.say(self.where())
        elif name == "LOAD PROJECT":
            if self.dirty:
                self.asking = ("LOSE UNSAVED CHANGES? SEL: yes. HOME: no.", self.load)
                self.say(self.where())
            else:
                self.load()


MADE = []


def make(port=None, **kw):
    MADE.append(FakeFM1(port, **kw))
    return MADE[-1]


def drive(**kw):
    fr.FM1 = lambda port=None: make(port, **kw)
    return fd.Drive()


def raises(fn, *needles):
    try:
        fn()
    except SystemExit as e:
        text = str(e)
        assert all(n in text for n in needles), f"stopped for another reason than {needles}: {text}"
        return text
    raise AssertionError(f"expected a stop mentioning {needles}")


def main():
    # pages: found by name through SELECT, wherever it starts; a page that is not there is reported with those seen
    d = drive()
    assert "Garden, page 4 of 4" in d.page("Garden")
    assert "Mix, page 1 of 4" in d.page("Mix")
    raises(lambda: d.page("Nowhere"), "no page 'Nowhere'", "Mix", "Garden")

    # lists: a row is reached from the last row, from the first, and from the middle, though SELECT moves four at most
    for start in (0, 12, len(ROWS) - 1):
        d = drive()
        d.page("Garden")
        d.fm.row = start
        d.list_open()
        d.fm.row = start
        got = d.row("GROW SONG")
        assert got == "GROW SONG, 4 of 26", got
    raises(lambda: d.row("NO SUCH ROW"), "no row 'NO SUCH ROW'", "26 rows", "GROW SONG")

    # a row that destroys is refused by name, before any SEL is pressed
    d = drive()
    d.page("Garden")
    d.list_open()
    presses = len(d.fm.presses)
    raises(lambda: d.row("CLEAR SONG"), "destroys data")
    assert d.fm.presses[presses:] == [], d.fm.presses[presses:]

    # a question is never answered by `do`, `home` or `grow`: only by `confirm`
    d = drive()
    d.page("Garden")
    d.list_open()
    d.fm.row = ROWS.index("CLEAR SONG")
    d.fm.say(d.fm.rowtext())
    d.fm.act("CLEAR SONG")
    assert "?" in d.screen()
    assert "DONE" not in " ".join(d.said(0.5)), "a question was answered without confirm"
    assert "?" not in d.home()
    raises(lambda: d.confirm(), "nothing asks a question")

    # STYLE: the row's value is turned until it says the style asked for; an unknown style is refused
    d = drive()
    d.page("Garden")
    d.list_open()
    assert "STYLE ambient" in d.style("ambient")
    raises(lambda: d.style("polka"), "style 'polka'")

    # grow: the style set, the action pressed, the answer read, the lists left; a silent firmware is a failure
    d = drive(slot=None)
    said = d.garden("GROW SONG", "techno")
    assert "4-SCENE SONG techno" in said, said
    assert d.fm.list is False
    assert fd.run(drive(slot=None), ["grow", "house"]) is None
    raises(lambda: fd.run(drive(slot=None, grow_says=False), ["grow", "house"]), "grow did not say it was done")

    # the reader is kept listening through a long walk (a HELLO each 1.5 s: it is dropped after 5 s without one; a walk of 26 rows takes longer)
    d = drive()
    d.page("Garden")
    d.list_open()
    d.row("PLANT STATIC")
    CLOCK.t += 6.0
    d.row("GROW SONG")
    assert d.fm.listening()

    # the open slot is read from GLO's list (each slot, and none), and GLO is left after
    for slot in (0, 1, 2, None):
        d = drive(slot=slot)
        assert d.open_slot() == (None if slot is None else slot + 1), slot
        assert d.fm.chain is PAGES
    d = drive()
    d.fm.run(["tap", "GLO"])                  # (left on a page of GLO: Garden is found through HOME)
    d.fm.run(["turn", "SELECT", "1"])
    assert "Garden, page 4 of 4" in d.page("Garden")

    # a generated song is written over the open slot by AUTOSAVE: grow and plant refuse while a slot is open, and press nothing
    d = drive()
    raises(lambda: d.garden("GROW SONG", "techno"), "Project 3 is open", "scratch", "--overwrite-open")
    assert d.fm.grown == 0 and d.fm.styled == 0 and d.fm.written == [], (d.fm.grown, d.fm.written)
    raises(lambda: fd.run(d, ["plant", "house"]), "Project 3 is open")
    assert d.fm.styled == 0 and d.fm.written == []

    # scratch: a built-in song is loaded, from whatever the pick said; the song made on it is written nowhere
    for pick in range(len(PICKS)):
        d = drive()
        d.fm.pick = pick
        d.scratch()
        assert d.fm.slot is None and d.fm.loads[-1] >= 3, (pick, d.fm.slot, d.fm.loads)
        d.garden("GROW SONG", "techno")
        assert d.fm.grown == 1 and d.fm.written == [], (pick, d.fm.written)
    d = drive(slot=None)
    assert "scratch one" in d.scratch()
    assert d.fm.loads == []

    # demo: a built-in song by part of its name, from any starting point; no slot afterwards; a name nobody offers is reported
    for want, pick in (("house", 3), ("AMBIENT", 4)):
        d = drive()
        assert "LOADED" in d.demo(want)
        assert d.fm.slot is None and d.fm.loads[-1] == pick, (want, d.fm.slot, d.fm.loads)
    raises(lambda: drive().demo("polka"), "never said", "polka")
    raises(lambda: drive(loads=False).demo("house"), "Project 3 is open")
    d = drive()
    d.fm.dirty = True                          # the song in memory has unsaved changes: the question is the player's
    assert "confirm" in d.demo("house") and d.fm.loads == [] and d.fm.asking
    raises(lambda: fd.run(d, ["demo", "house", "play"]), "next command is 'play'")
    assert "PLAY" not in d.fm.presses, d.fm.presses
    fd.run(d, ["confirm"])
    assert d.fm.slot is None and d.fm.loads[-1] == 3
    d = drive()
    fd.run(d, ["demo", "ambient", "grow", "house"])
    assert d.fm.grown == 1 and d.fm.written == []

    # a load that does not take is reported, not assumed
    raises(lambda: drive(loads=False).scratch(), "Project 3 is still open")
    raises(lambda: drive(loads=False, slot=None).load(1), "the open slot is None")

    # scratch never discards the open project's unsaved changes: the question is dismissed and the run stops
    d = drive()
    d.fm.dirty = True
    raises(lambda: d.scratch(), "unsaved changes")
    assert d.fm.loads == [] and d.fm.slot == 2 and d.fm.asking is None

    # the whole line: scratch, a song made, the player's project loaded back (asked about the song: confirm answers)
    d = drive()
    fd.run(d, ["scratch", "grow", "house", "load", "3", "confirm"])
    assert d.fm.slot == 2 and d.fm.written == [] and d.fm.loads[-1] == 2 and d.fm.asking is None, (d.fm.slot, d.fm.loads)
    d = drive()
    fd.run(d, ["scratch", "grow", "house", "load", "3"])
    assert d.fm.slot is None and d.fm.asking, "the question was answered without confirm"
    d = drive(slot=None)
    assert "LOADED" in d.load(1) and d.fm.slot == 0

    # a row that saves over a project or replaces it is refused by name
    d = drive()
    d.glo_list()
    for name in ("SAVE TO", "NEW PROJECT"):
        presses = len(d.fm.presses)
        raises(lambda: d.row(name), "destroys data")
        assert d.fm.presses[presses:] == []

    # --overwrite-open is the caller's word that the slot is a scratch one
    d = drive()
    d.overwrite_open = True
    assert "4-SCENE SONG" in d.garden("GROW SONG", "techno")
    assert d.fm.written == [2]
    MADE.clear()
    drive(slot=1)
    assert fd.main(["--overwrite-open", "grow", "house"]) == 0
    assert MADE[-1].grown == 1 and MADE[-1].written == [1]
    MADE.clear()
    drive()
    raises(lambda: fd.main(["grow", "house"]), "Project 3 is open")

    # play and stop: one PLAY press each, however long the song takes to start (a second press would stop it again)
    d = drive(play_lag=2.5)
    d.transport(True)
    assert d.fm.presses.count("PLAY") == 1 and d.fm.is_playing, d.fm.presses
    d.transport(False)
    assert d.fm.presses.count("PLAY") == 2 and not d.fm.is_playing
    d.transport(False)
    assert d.fm.presses.count("PLAY") == 2, "pressed PLAY with the transport already stopped"
    d = drive()                               # (from inside a list, which says no transport)
    d.page("Garden")
    d.list_open()
    d.transport(True)
    assert d.fm.is_playing and d.fm.presses.count("PLAY") == 1
    d = drive(play_works=False)
    raises(lambda: d.transport(True), "PLAY did not leave the transport playing")
    assert d.fm.presses.count("PLAY") == 2

    # while a song plays the FM-1 answers late (2.4 s), after its hint line: it is waited for, never taken for "stopped"
    d = drive(play_lag=0.5, slow=2.4)
    d.transport(True)
    assert d.fm.presses.count("PLAY") == 1 and d.fm.is_playing, d.fm.presses
    d.transport(True)
    assert d.fm.presses.count("PLAY") == 1, "a late answer was read as stopped and PLAY pressed again"
    assert d.scene() == "1" and d.playing()
    d.transport(False)
    assert d.fm.presses.count("PLAY") == 2 and not d.fm.is_playing
    d = drive(slow=40.0)
    d.fm.is_playing = True
    assert d.scene() == "?", "a scene that was not said is not guessed"
    raises(lambda: d.playing(), "did not say playing or stopped")

    # measure: the FM-1's drop and steal counters run from power-on, so the summary reports what happened during the
    # measurement, per scene; a profiler that answers with no audio frames is a failure
    import contextlib
    import io

    counters = iter([(80, 4000), (80, 4010), (83, 4030), (83, 4041), (90, 4060)])
    scenes = iter(["1", "1", "2", "2"])

    def snap(fm, detail=False):
        drops, steals = next(counters)
        return {"drops": drops, "steals": steals}

    def diff(a, b):
        return {"stage": {"all": 70.0 + b["drops"] % 7, "master": 14.0}, "worst": {"all": 100.0 + b["drops"]},
                "voices": 3, "cap": 8, "guard": 19}

    real = fd.pr.snap, fd.pr.diff, fd.pr.line, fd.pr.detail_text
    fd.pr.snap, fd.pr.diff, fd.pr.line, fd.pr.detail_text = snap, diff, lambda d: "line", lambda d: "detail"
    try:
        d = drive()
        d.scene = lambda: next(scenes)
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            d.measure(4.0, 1.0)
        text = out.getvalue()
        assert "scene 1: 2 readings" in text and "drops +3, steals +30" in text, text
        assert "scene 2: 2 readings" in text and "drops +7, steals +30" in text, text
        fd.pr.diff = lambda a, b: None
        counters = iter([(0, 0)] * 10)
        raises(lambda: drive().measure(2.0, 1.0), "no audio frames")
    finally:
        fd.pr.snap, fd.pr.diff, fd.pr.line, fd.pr.detail_text = real

    # unmute: CC 9 = 0 on channels 0..7 (MIDI channels 1..8)
    d = drive()
    d.unmute()
    sent = [m.kw for m in d.fm.out.sent if m.type == "control_change"]
    assert sent == [{"channel": c, "control": 9, "value": 0} for c in range(8)], sent
    print("drive_test: all passed")


if __name__ == "__main__":
    main()
