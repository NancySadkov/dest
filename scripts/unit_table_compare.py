"""Compare the live unit table between the two executables through the emulator harness.

The pre-init_buffers blocker was not input handling in general but one specific prompt: the game
asks `Sound (1. PC Speaker  2. Sound B  5. Roland  6. Off):` before init_game completes, and none
of the keys the INT 16h TSR synthesised was 1/2/5/6.  Answering it starts the game and init_buffers
runs: GUnits becomes a real far pointer (6155:0004 in the original) and GGameState leaves 0.

This drives each executable to that state, reads GUnits / GUnitCount / GGameState out of DGROUP by
segment arithmetic (no patching of either EXE), dumps the pointed-to segment, and compares the
unit_t records.

Usage: python scripts/unit_table_compare.py [--only orig|ours]
"""

import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "emulator"))
from h import Harn                                          # noqa: E402

EXES = {
    "orig": os.path.join(ROOT, "game", "STRONG.EXE"),
    "ours": os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.EXE"),
}
ONLY = sys.argv[sys.argv.index("--only") + 1] if "--only" in sys.argv else None


def ours_offsets():
    """Our DGROUP offsets, read from the link map - they move when the layout changes."""
    want = {"_GGAMESTATE": "state", "_GUNITS": "units", "_GUNITCOUNT": "count"}
    out = {}
    pat = re.compile(r"^\s*([0-9A-Fa-f]{4}):([0-9A-Fa-f]{4})\s+(?:\S+\s+)?(\S+)\s*$")
    for line in open(os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.MAP"),
                     encoding="latin-1", errors="replace"):
        m = pat.match(line.rstrip("\n"))
        if m and m.group(3) in want:
            out.setdefault(want[m.group(3)], int(m.group(2), 16))
    return out.get("state"), out.get("units"), out.get("count")


ORIG_OFF = (0x898E, 0x8995, 0x8999)


def word(h, lin):
    d = h.peek(lin, 2)
    if not d or len(d) < 2:
        return None
    return d[0] | (d[1] << 8)


def dword(h, lin):
    d = h.peek(lin, 4)
    if not d or len(d) < 4:
        return None
    return d[0] | (d[1] << 8), d[2] | (d[3] << 8)


def ds_of(h):
    m = re.search(r"\bDS=([0-9A-Fa-f]{4})", h.cmd("regs", resp_wait=0.5))
    return int(m.group(1), 16) if m else None


def run(tag, exe, offs):
    d = os.path.join(ROOT, "tmp", "unit_" + tag)
    os.makedirs(os.path.join(d, "strong.sav"), exist_ok=True)
    for n in ("STRONG.DAT", "STRONG.FLI"):
        src = os.path.join(ROOT, "game", n)
        if os.path.exists(src):
            _copy(src, os.path.join(d, n))
    _copy(exe, os.path.join(d, "STRONG.EXE"))
    open(os.path.join(d, "strong.sav", "game.cfg"), "wb").write(b"111")
    conf = ["[sdl]", "output = surface", "[dosbox]", "machine = svga_s3", "memsize = 16",
            "[cpu]", "core = normal", "cputype = 386", "cycles = max",
            "[mixer]", "nosound = true", "[autoexec]",
            "mount c " + d, "c:", "STRONG.EXE"]
    cpath = os.path.join(ROOT, "tmp", "unit_%s.conf" % tag)
    open(cpath, "w", encoding="ascii", newline="\r\n").write("\n".join(conf) + "\n")

    p = subprocess.Popen([sys.executable, os.path.join(ROOT, "scripts", "fbov", "run_dosbox.py"),
                          "--conf", os.path.abspath(cpath), "--wait", "120", "--keep"],
                         stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
    pid = None
    for line in p.stdout.read().split("\n"):
        if line.strip().isdigit():
            pid = int(line.strip())
    h = Harn()
    state_off, units_off, count_off = offs
    try:
        for _ in range(60):
            if "320x" in h.cmd("ping"):
                break
            time.sleep(1)
        h.cmd("key 1", resp_wait=0.8)
        best = None
        for _ in range(40):
            ds = ds_of(h)
            if ds is not None:
                base = ds << 4
                gu = dword(h, base + units_off)
                uc = word(h, base + count_off)
                gs = word(h, base + state_off)
                if gu and (gu[0] or gu[1]) and uc:
                    best = (ds, gu, uc, gs)
                    break
            time.sleep(1.5)
        if not best:
            print("%s: never reached a populated GUnits" % tag)
            return None
        ds, gu, uc, gs = best
        print("%s: DS=%04x GUnits=%04x:%04x GUnitCount=%d GGameState=%d"
              % (tag, ds, gu[1], gu[0], uc, gs))
        seg = gu[1]
        raw = b""
        for k in range(0, uc * 9, 200):
            chunk = h.peek((seg << 4) + k, min(200, uc * 9 - k))
            if not chunk:
                break
            raw += chunk
        open(os.path.join(ROOT, "tmp", "unit_%s.bin" % tag), "wb").write(raw)
        print("%s: captured %d bytes of the unit table (%d records)" % (tag, len(raw), uc))
        return uc
    finally:
        if pid:
            subprocess.run(["taskkill", "/PID", str(pid), "/F"], capture_output=True)


def _copy(a, b):
    import shutil
    shutil.copyfile(a, b)


def main():
    offs = {"orig": ORIG_OFF, "ours": ours_offsets()}
    print("offsets:", {k: tuple(hex(x) for x in v) for k, v in offs.items()})
    for tag in ("orig", "ours"):
        if ONLY and tag != ONLY:
            continue
        run(tag, EXES[tag], offs[tag])
        time.sleep(1)
    a = os.path.join(ROOT, "tmp", "unit_orig.bin")
    b = os.path.join(ROOT, "tmp", "unit_ours.bin")
    if not (os.path.exists(a) and os.path.exists(b)):
        print("comparison needs both captures")
        return
    A, B = open(a, "rb").read(), open(b, "rb").read()
    n = min(len(A), len(B)) // 9
    first = None
    for i in range(n):
        if A[i * 9:(i + 1) * 9] != B[i * 9:(i + 1) * 9]:
            first = i
            print("FIRST DIVERGENCE at unit %d:" % i)
            print("  orig %s" % A[i * 9:(i + 1) * 9].hex())
            print("  ours %s" % B[i * 9:(i + 1) * 9].hex())
            break
    if first is None:
        print("unit table: %d records compared, all identical" % n)
    else:
        same = sum(1 for i in range(n) if A[i * 9:(i + 1) * 9] == B[i * 9:(i + 1) * 9])
        print("unit table: %d of %d records identical" % (same, n))


main()
