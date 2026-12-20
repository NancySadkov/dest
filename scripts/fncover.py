"""Which game functions the harness scenarios execute.

The emulator offers 16 code breakpoints, too few to watch 700 function entries, so the coverage
build marks them itself: a copy of the tree is staged in tmp/cover/src, every C function there
gets, as its first declaration,

    char coverMark_ = (CoverBits[N] = 1);

and GLOBCOV.C (resident, like the other GLOB* objects) defines `unsigned char far CoverBits[...]`.  That build runs every scenario on its
own (stateharn `run`, the rebuild only: the marks cost time, so it is not compared), and the
bytes of CoverBits in the memory dumps say which functions ran.  Those are written, by name, to
tmp/cover/hits/<scenario>.txt, and the run (its memory dumps take ~70 MB) is deleted.  Routines written in assembly
(gameasm.asm, mouseasm.asm, ovc01asm.asm) are not marked.

  python scripts/fncover.py build                  # tmp/cover/src/REBUILT.EXE + funcs.tsv
  python scripts/fncover.py run [names] [--jobs 3] # tmp/cover/hits/<scenario>.txt
  python scripts/fncover.py report                 # covered / not covered, per module
"""
import argparse
import glob
import io
import os
import re
import shutil
import struct
import subprocess
import sys
import threading

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
COVER = os.path.join(ROOT, "tmp", "cover")
SRC = os.path.join(COVER, "src")
RUNS = os.path.join(COVER, "runs")
HITS = os.path.join(COVER, "hits")
FUNCS = os.path.join(COVER, "funcs.tsv")
SCEN = os.path.join(ROOT, "scripts", "scenarios")
MAXF = 1024
SKIP = {"glob.c", "glob2.c", "glob3.c", "glob4.c", "glob5.c", "globcov.c", "noovl.c", "rtc.c"}
CTRL = ("if", "for", "while", "switch", "return", "sizeof")


def definitions(lines):
    """(index of the `{` line, function name) of every function definition: a `{` alone in
    column 0 after a header that ends with `)`."""
    out = []
    for i, l in enumerate(lines):
        if l.rstrip("\r") != "{" or i == 0:
            continue
        h = lines[i - 1].rstrip("\r")
        if not h.endswith(")") or "=" in h or h.lstrip().startswith(CTRL):
            continue
        j = i - 1
        text = h
        while "(" not in text and j > 0:          # a parameter list over several lines
            j -= 1
            text = lines[j].rstrip("\r") + " " + text
        m = re.search(r"([A-Za-z_]\w*)\s*\(", text)
        if m:
            out.append((i, m.group(1)))
    return out


def build():
    env = dict(os.environ, STAGE_OUT=SRC)
    subprocess.run([sys.executable, os.path.join(ROOT, "scripts", "stage_build.py")], env=env, check=True)
    n = 0
    rows = []
    for p in sorted(glob.glob(os.path.join(SRC, "*.[cC]"))):
        base = os.path.basename(p).lower()
        if base in SKIP:
            continue
        raw = io.open(p, "rb").read().decode("latin-1")
        nl = "\r\n" if "\r\n" in raw else "\n"
        lines = raw.split("\n")
        defs = definitions(lines)
        if not defs:
            continue
        for i, name in reversed(defs):
            k = n + defs.index((i, name))
            lines.insert(i + 1, "  char coverMark_ = (CoverBits[%d] = 1);%s" % (k, "\r" if nl == "\r\n" else ""))
        for k, (i, name) in enumerate(defs):
            rows.append((n + k, base[:-2], name))
        n += len(defs)
        head = "extern unsigned char far CoverBits[];" + ("\r" if nl == "\r\n" else "")
        io.open(p, "wb").write((head + "\n" + "\n".join(lines)).encode("latin-1"))
    assert n <= MAXF
    io.open(os.path.join(SRC, "globcov.c"), "w", newline="\r\n").write(
        "/* function coverage marks (scripts/fncover.py) */\nunsigned char far CoverBits[%d];\n" % MAXF)
    with io.open(FUNCS, "w", newline="\n") as f:
        for r in rows:
            f.write("%d\t%s\t%s\n" % r)
    subprocess.run([sys.executable, os.path.join(ROOT, "scripts", "build_standalone.py"), "--keep-stage"],
                   env=env, check=True)
    subprocess.run([sys.executable, os.path.join(ROOT, "scripts", "link_standalone.py")],
                   env=dict(env, WITH_OVERLAY="1"), check=True)
    print("%d functions marked; %s" % (n, os.path.join(SRC, "REBUILT.EXE")))


def run(names, jobs):
    names = names or sorted(os.path.basename(p)[:-4] for p in glob.glob(os.path.join(SCEN, "*.scn")))
    todo = list(names)
    lock = threading.Lock()

    def worker(port):
        while True:
            with lock:
                if not todo:
                    return
                nm = todo.pop(0)
            out = os.path.join(RUNS, nm)
            with io.open(os.path.join(RUNS, nm + ".log"), "w") as log:
                subprocess.run([sys.executable, os.path.join(ROOT, "scripts", "stateharn.py"), "run",
                                "--exe", os.path.join(SRC, "REBUILT.EXE"), "--map", os.path.join(SRC, "REBUILT.MAP"),
                                "--scenario", os.path.join(SCEN, nm + ".scn"), "--out", out, "--port", str(port)],
                               stdout=log, stderr=subprocess.STDOUT)
            ok = os.path.exists(os.path.join(out, "run.json"))
            if ok:
                rows = [l.rstrip("\n").split("\t") for l in io.open(FUNCS)]
                hit = covered_in(out, cover_offset())
                with io.open(os.path.join(HITS, nm + ".txt"), "w", newline="\n") as f:
                    for k, mod, name in rows:
                        if int(k) in hit:
                            f.write("%s\t%s\n" % (mod, name))
                shutil.rmtree(out, ignore_errors=True)
            with lock:
                print(nm, "done" if ok else "FAILED (see %s.log)" % out)

    os.makedirs(RUNS, exist_ok=True)
    os.makedirs(HITS, exist_ok=True)
    th = [threading.Thread(target=worker, args=(26000 + 10 * j,)) for j in range(jobs)]
    for t in th:
        t.start()
    for t in th:
        t.join()


def cover_offset():
    """CoverBits' offset in the load image, from the coverage build's map."""
    for line in io.open(os.path.join(SRC, "REBUILT.MAP"), encoding="latin-1"):
        m = re.match(r"\s*([0-9A-F]{4}):([0-9A-F]{4})\s+_CoverBits\b", line, re.I)
        if m:
            return int(m.group(1), 16) * 16 + int(m.group(2), 16)
    raise SystemExit("_CoverBits not in the map")


def covered_in(d, ofs):
    """The marks set in run directory d (any sample's memory dump)."""
    import json
    run_ = json.load(io.open(os.path.join(d, "run.json")))
    load = run_.get("loadseg") or run_["psp"] + 0x10
    hit = set()
    for p in sorted(glob.glob(os.path.join(d, "mem_*.bin"))):
        mem = io.open(p, "rb").read()
        base = load * 16 + ofs
        bits = mem[base: base + MAXF]
        hit |= set(i for i, b in enumerate(bits) if b == 1)
    return hit


def report():
    rows = [l.rstrip("\n").split("\t") for l in io.open(FUNCS)]
    index = {(mod, name): int(k) for k, mod, name in rows}
    hit = {}
    for p in sorted(glob.glob(os.path.join(HITS, "*.txt"))):
        hit[os.path.basename(p)[:-4]] = set(index[tuple(l.split())] for l in io.open(p) if tuple(l.split()) in index)
    allhit = set().union(*hit.values()) if hit else set()
    print("scenarios: %d" % len(hit))
    for nm, h in sorted(hit.items()):
        print("  %-14s %4d functions" % (nm, len(h & set(range(len(rows))))))
    print("covered: %d of %d functions" % (len(allhit & set(range(len(rows)))), len(rows)))
    bymod = {}
    for k, mod, name in rows:
        bymod.setdefault(mod, [0, 0, []])
        bymod[mod][1] += 1
        if int(k) in allhit:
            bymod[mod][0] += 1
        else:
            bymod[mod][2].append(name)
    with io.open(os.path.join(COVER, "uncovered.tsv"), "w", newline="\n") as f:
        for mod, (c, t, miss) in sorted(bymod.items()):
            print("  %-6s %3d / %3d   %s" % (mod, c, t, " ".join(miss)))
            for nm in miss:
                f.write("%s\t%s\n" % (mod, nm))


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("build")
    p = sub.add_parser("run")
    p.add_argument("names", nargs="*")
    p.add_argument("--jobs", type=int, default=3)
    sub.add_parser("report")
    a = ap.parse_args()
    if a.cmd == "build":
        build()
    elif a.cmd == "run":
        run(a.names, a.jobs)
    else:
        report()


main()
