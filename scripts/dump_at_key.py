"""Sample DGROUP at the Nth BIOS key read - a third runtime point, past `_INIT_CFG`.

`tmp/dump_at.py` patches a function's entry, which only reaches resident code; the original's interactive
paths go through VROOMM thunks that are packed and relocated at load.  This harness patches nothing: it
installs the INT 16h TSR from tmp/make_dump_tsr.py, which counts AH=00 calls and writes the caller's
64 KB (DS:0) to handle 1 on the Nth one.  The batch file redirects stdout to DGR.BIN, so the dump lands in
a file exactly as with the other harnesses.

Usage: python tmp/dump_at_key.py [N]      (default 2)
Writes tmp/dgrun2_orig/DGR.BIN and tmp/dgrun2_ours/DGR.BIN, so scripts/compare_runtime.py runs unchanged.
"""

import importlib
import io
import os
import shutil
import subprocess
import sys

ROOT = r"C:\Users\nangl\d\code\dest"
N = sys.argv[1] if len(sys.argv) > 1 else "2"
# TSR_PRESS=1 makes the TSR also report a key as available on AH=01, so a menu that polls the
# keyboard before reading it advances.  Both executables get the identical TSR, so the input
# sequence stays scripted and the two runs stay comparable.
PRESS = os.environ.get("TSR_PRESS", "0")
# TSR_KEYSEQ=1 makes the TSR return a rotating key sequence instead of always Enter, so a loop
# waiting for a key that is not Enter still receives one.
KEYSEQ = os.environ.get("TSR_KEYSEQ", "0")

sys.path.insert(0, os.path.join(ROOT, "scripts"))
tsr = importlib.import_module("make_dump_tsr")


def ours_slot():
    """Our own GUnits DGROUP offset, from the link map (it moves when the layout changes)."""
    import re
    pat = re.compile(r"^\s*([0-9A-Fa-f]{4}):([0-9A-Fa-f]{4})\s+(?:\S+\s+)?(\S+)\s*$")
    for line in io.open(os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.MAP"),
                        encoding="latin-1", errors="replace"):
        m = pat.match(line.rstrip("\n"))
        if m and m.group(3).upper() == "_GUNITS":
            return int(m.group(2), 16)
    raise SystemExit("_GUNITS not found in REBUILT.MAP")


def build_tsr(n, slot=None, press=0, keyseq=0):
    """Re-run make_dump_tsr with this N (and optional DGROUP slot) and return its image bytes."""
    saved = sys.argv
    argv = ["make_dump_tsr.py", str(n), os.path.join(ROOT, "tmp", "DUMPTSR.COM")]
    if slot is not None:
        argv.append(hex(slot)); argv.append(str(press)); argv.append(str(keyseq))
    sys.argv = argv
    try:
        importlib.reload(tsr)
        return open(os.path.join(ROOT, "tmp", "DUMPTSR.COM"), "rb").read()
    finally:
        sys.argv = saved


def run(tag, exe_path, slot=None):
    d = os.path.join(ROOT, "tmp", "dgrun2_" + tag)
    if os.path.isdir(d):
        shutil.rmtree(d)
    os.makedirs(d)
    shutil.copyfile(exe_path, os.path.join(d, "STRONG.EXE"))
    for n in ("STRONG.DAT", "STRONG.FLI"):
        p = os.path.join(ROOT, "game", n)
        if os.path.exists(p):
            shutil.copyfile(p, os.path.join(d, n))
    open(os.path.join(d, "KEY.COM"), "wb").write(build_tsr(N, slot, PRESS, KEYSEQ))
    os.makedirs(os.path.join(d, "strong.sav"), exist_ok=True)
    open(os.path.join(d, "strong.sav", "game.cfg"), "wb").write(b"111")
    bat = ["@echo off", "c:", "cd \\", "KEY.COM", "STRONG.EXE", "echo DONE > DONE.FLG"]
    open(os.path.join(d, "GO.BAT"), "w", encoding="ascii", newline="\r\n").write("\n".join(bat) + "\n")
    conf = ["[sdl]", "output = surface", "[dosbox]", "machine = svga_s3", "memsize = 16",
            "[cpu]", "core = normal", "cputype = 386", "cycles = max",
            "[mixer]", "nosound = true", "[autoexec]",
            "mount c " + d, "c:", "call GO.BAT"]
    path = os.path.join(ROOT, "tmp", "dgrun2_%s.conf" % tag)
    open(path, "w", encoding="ascii", newline="\r\n").write("\n".join(conf) + "\n")
    subprocess.run([sys.executable, os.path.join(ROOT, "scripts", "fbov", "run_dosbox.py"),
                    "--conf", path, "--wait", "40"], check=False)
    out = os.path.join(d, "DGR.BIN")
    data = open(out, "rb").read() if os.path.exists(out) else None
    print("%s: %s" % (tag, ("%d bytes" % len(data)) if data else "no dump"))
    return data


# The second block is the segment GUnits points at; each executable has its own slot.
o = run("orig", os.path.join(ROOT, "game", "STRONG.EXE"), 0x8995)
u = run("ours", os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.EXE"), ours_slot())
if not o or not u:
    raise SystemExit("a dump is missing - try a different N")
