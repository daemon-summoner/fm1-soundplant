#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""SoundPlant's factory presets generator for unified EG_FLORA."""
import collections
import json
import re
import runpy
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / "presets"))
import lib  # noqa: E402

FILES = ["flora"]


def load():
    lib.PRESETS.clear()
    for n in FILES:
        runpy.run_path(str(HERE / "presets" / f"{n}.py"), run_name="presets." + n)
    ps = sorted(lib.PRESETS, key=lambda p: lib.ENGINES.index(p["engine"]))
    seen = set()
    for p in ps:
        assert p["name"] not in seen, f"two presets named {p['name']}"
        seen.add(p["name"])
    return ps


def fields(p):
    lf, ch, fl, ins = p["lfo"], p["fx1"], p["filter"], p["fx2"]
    dest = lib.DESTS.index(lf[3]) if lf[0] in ("off", "wave", "drift") else lf[3]
    f = [("ENGINE", "EG_" + p["engine"].upper())]
    f += [(f"E{i + 1}", v) for i, v in enumerate(p["knobs"])]
    f += [("VMODE", "VM_" + p["mode"].upper()), ("PORTA", p["glide"]), ("BEND", p["bend"]), ("VOLUME", p["volume"])]
    f += list(zip(("A", "D", "S", "R"), p["amp"])) + list(zip(("FA", "FD", "FS", "FR"), p["fenv"]))
    f += [("CUT", fl[1]), ("RES", fl[2]), ("FENV", fl[3]), ("KTRK", fl[4]), ("FTYPE", "FT_" + fl[0].upper())]
    f += [("SEND1", p["sends"][0]), ("SEND2", p["sends"][1])]
    f += [("LTYPE", "LT_" + lf[0].upper()), ("LSPEED", lf[1]), ("LAMT", lf[2]), ("LDEST", dest), ("LX", lf[4]),
          ("LX2", lf[5])]
    f += [("CTYPE", "EF_" + ch[0].upper()), ("CAMT", ch[1]), ("CTONE", ch[2]), ("CMIX", ch[4])]
    f += [(f"X{i + 1}", v) for i, v in enumerate(p["x"])] + [("OCT", p["octave"] + 2)]
    f += [("O2FINE", p["fine"]), ("O2WAVE", p["g2_mode"]), ("O2SHAPE", p["g2_shape"])]
    f += [("KSYNC", p["shaper"]), ("KSWEEP", p["env_mod"]), ("KCROSS", p["env_dst"]), ("KSUB", p["sub_wave"])]
    f += [("ROPS", 0), ("RRATIO", 0), ("RDEPTH", 0), ("RFB", 0), ("KANALOG", p["drift"])]
    f += [("ITYPE", "EF_" + ins[0].upper()), ("I1", ins[1]), ("I2", ins[2]), ("I3", ins[3]), ("HPF", p["lowcut"])]
    f += [("S1K3", ch[3])] + [(f"S1X{i + 1}", v) for i, v in enumerate(ch[5:])] + [("S2MIX", ins[4])]
    f += [(f"S2X{i + 1}", v) for i, v in enumerate(ins[5:])]
    f += [(f"ME{i}", v) for i, v in enumerate(p["menv"])]
    return {k: str(v) for k, v in f}


EXTRA = ["O2FINE", "O2WAVE", "O2SHAPE", "KSYNC", "KSWEEP", "KCROSS", "KSUB", "ROPS", "RRATIO", "RDEPTH", "RFB", "KANALOG",
         "ITYPE", "I1", "I2", "I3", "HPF", "S1K3", "S1X1", "S1X2", "S1X3", "S1X4", "S2MIX", "S2X1", "S2X2", "S2X3",
         "S2X4"] + [f"ME{i}" for i in range(14)]


def sound_order():
    h = (HERE.parent / "app" / "dsp" / "synth.h").read_text()
    i = h.index("enum {\n    TP_ENGINE")
    names = re.findall(r"\bTP_([A-Z0-9]+)\b", h[i:h.index("TP_PLAYER", i)])
    return names + EXTRA


def table(ps):
    """the presets as each engine's template (the value most of its presets have, field by field) and each preset's
    differences from it: a mask of the fields that differ (PS_MASK bytes, bit i field i), then their values. The mask
    packed: its first three bytes (the sound's first 24 fields: nearly always some differ), a byte whose bit j says
    mask byte 3 + j follows, those that do (the rest 0), then the values (synth.c preset_sound)"""
    order = sound_order()
    fs = [fields(p) for p in ps]
    tpl = {}
    for e in dict.fromkeys(p["engine"] for p in ps):
        mine = [f for f, p in zip(fs, ps) if p["engine"] == e]
        tpl[e] = [collections.Counter(f[k] for f in mine).most_common(1)[0][0] for k in order]
    data, at = [], []
    for f, p in zip(fs, ps):
        t = tpl[p["engine"]]
        mask = [0] * ((len(order) + 7) // 8)
        vals = []
        for i, k in enumerate(order):
            if f[k] != t[i]:
                mask[i >> 3] |= 1 << (i & 7)
                vals.append(f[k])
        at.append(len(data))
        assert len(mask) <= 11
        head = sum(1 << j for j, m in enumerate(mask[3:]) if m)
        data += [str(m) for m in mask[:3]] + [str(head)] + [str(m) for m in mask[3:] if m] + vals
    return order, tpl, data, at


def _enums():
    vals = {}
    for p in (HERE.parent / "app" / "dsp" / "efx.h", HERE.parent / "app" / "dsp" / "synth.h"):
        text = re.sub(r"/\*.*?\*/|//[^\n]*", " ", p.read_text(), flags=re.S)
        for m in re.finditer(r"enum\s*\{([^}]*)\}", text):
            v = 0
            for item in m.group(1).split(","):
                item = item.strip()
                if not item:
                    continue
                if "=" in item:
                    k, expr = [x.strip() for x in item.split("=", 1)]
                    if expr in vals:
                        v = vals[expr]
                    elif re.fullmatch(r"0x[0-9a-fA-F]+|\d+", expr):
                        v = int(expr, 0)
                    else:
                        continue
                else:
                    k = item
                vals[k] = v
                v += 1
    return vals


def blob():
    import struct
    ps = load()
    order, tpl, data, at = table(ps)
    ev = _enums()
    rv = lambda s: int(s, 0) if re.fullmatch(r"-?\d+|0x[0-9a-fA-F]+", s) else ev[s]
    nengine = ev["NENGINE"]
    ps_n = len(order)
    tpl_bytes = bytearray(nengine * ps_n)
    for e, vals in tpl.items():
        eg = ev["EG_" + e.upper()]
        for i, v in enumerate(vals):
            tpl_bytes[eg * ps_n + i] = rv(v) & 0xFF
    data_bytes = bytes(rv(x) & 0xFF for x in data)
    str_pool, rows = bytearray(), bytearray()
    for p, off in zip(ps, at):
        no = len(str_pool)
        str_pool.extend(p["name"].encode("ascii") + b"\0")
        rows += struct.pack("<BBHHH", ev["EG_" + p["engine"].upper()], ev["RL_" + p["role"].upper()], off, no, 0)
    tpl_off = 20
    tpl_pad = (-len(tpl_bytes)) % 4
    row_off = tpl_off + len(tpl_bytes) + tpl_pad
    data_off = row_off + len(rows)
    data_pad = (-len(data_bytes)) % 4
    str_off = data_off + len(data_bytes) + data_pad
    hdr = struct.pack("<HBBIIII", len(ps), nengine, ps_n, tpl_off, row_off, data_off, str_off)
    return hdr + bytes(tpl_bytes) + bytes(tpl_pad) + bytes(rows) + data_bytes + bytes(data_pad) + bytes(str_pool)


def write(path, full=False):
    ps = load()
    order, tpl, data, at = table(ps)
    out = ["/* generated by tools/gen_presets.py — do not edit */"]
    if full:
        out.append(f"static const uint8_t PRESET_FULL[][{len(order)}] = {{")
        for p in ps:
            f = fields(p)
            out.append("    {" + ", ".join(f[k] for k in order) + "},")
        out.append("};")
    else:
        out.append(f"static const uint8_t PRESET_TPL[NENGINE][PS_N] = {{")
        for e, vals in tpl.items():
            out.append(f"    [EG_{e.upper()}] = {{" + ", ".join(vals) + "},")
        out.append("};")
        out.append("static const uint8_t PRESET_DATA[] = {")
        for i in range(0, len(data), 20):
            out.append("    " + ", ".join(data[i:i + 20]) + ",")
        out.append("};")
        out.append("const preset_t PRESETS[] = {")
        for p, o in zip(ps, at):
            out.append(f'    {{"{p["name"]}", EG_{p["engine"].upper()}, RL_{p["role"].upper()}, {o}}},')
        out.append("};")
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_text("\n".join(out) + "\n")


if __name__ == "__main__":
    if sys.argv[1:] == ["--json"]:
        print(json.dumps(load(), indent=2))
    elif len(sys.argv) == 3 and sys.argv[1] == "--full":
        write(sys.argv[2], full=True)
    elif len(sys.argv) == 2:
        write(sys.argv[1])
    else:
        sys.exit("usage: gen_presets.py OUT.h | --full OUT.h | --json")
