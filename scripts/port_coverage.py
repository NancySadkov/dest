"""Which game routines the port's scenario runs entered, and which none did.

Each port run (scripts/portharn.py) leaves cover.txt in its directory: the host address of every
routine entered and how often.  This maps them to the routines of the game's own modules (the
g_*.obj of tmp/port/StrongSDL.map), totals them per module and lists the routines no run reached.

    python scripts/port_coverage.py [--out REPORT] [RUN_DIR ...]

With no RUN_DIR it reads every tmp/sh/port/*/P.  A routine called only through the harness's
`invoke` counts as entered too: scenarios use it to reach the few routines no input leads to.
"""
import argparse
import collections
import glob
import io
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORT_MAP = os.path.join(ROOT, "tmp", "port", "StrongSDL.map")
NOT_GAME = ("g_rtc.obj",)       # the compiler's helpers (long shifts and products, huge pointers)


def game_routines(path):
    """{host address: (name, module)} of the routines of the game's modules."""
    out = {}
    for line in io.open(path, encoding="latin-1"):
        m = re.match(r"^\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+f\s+(?:i\s+)?(\S+)\s*$", line)
        if (m and m.group(3).startswith("g_") and m.group(3) not in NOT_GAME
                and m.group(1).startswith("_") and "@" not in m.group(1)):
            out.setdefault(int(m.group(2), 16), (m.group(1)[1:], m.group(3)[2:-4]))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--map", default=PORT_MAP)
    ap.add_argument("--out", default=os.path.join(ROOT, "tmp", "sh", "port", "coverage.txt"))
    ap.add_argument("dirs", nargs="*")
    a = ap.parse_args()
    dirs = a.dirs or sorted(glob.glob(os.path.join(ROOT, "tmp", "sh", "port", "*", "P")))
    routines = game_routines(a.map)
    hits = collections.Counter()
    first = {}
    runs = 0
    for d in dirs:
        p = os.path.join(d, "cover.txt")
        if not os.path.exists(p):
            continue
        runs += 1
        scen = os.path.basename(os.path.dirname(d)) if os.path.basename(d) == "P" else os.path.basename(d)
        for line in io.open(p):
            addr, n = line.split()
            addr = int(addr, 16)
            if addr in routines:
                hits[addr] += int(n)
                first.setdefault(addr, scen)
    if not runs:
        sys.exit("no cover.txt under %s" % ", ".join(dirs))

    per = collections.defaultdict(lambda: [0, 0, []])
    for addr, (name, mod) in routines.items():
        e = per[mod]
        e[0] += 1
        if hits[addr]:
            e[1] += 1
        else:
            e[2].append(name)
    total = len(routines)
    hit = sum(1 for a_ in routines if hits[a_])
    lines = ["port routine coverage over %d runs: %d of %d game routines entered (%.1f%%)"
             % (runs, hit, total, 100.0 * hit / total), ""]
    lines.append("%-24s %5s %5s %6s" % ("module", "hit", "all", "%"))
    for mod in sorted(per):
        n, h, _ = per[mod]
        lines.append("%-24s %5d %5d %5.1f%%" % (mod, h, n, 100.0 * h / n))
    lines += ["", "routines no run entered:"]
    for mod in sorted(per):
        if per[mod][2]:
            lines.append("  %s: %s" % (mod, " ".join(sorted(per[mod][2]))))
    text = "\n".join(lines) + "\n"
    io.open(a.out, "w").write(text)
    print(lines[0])
    print("report:", a.out)


if __name__ == "__main__":
    main()
