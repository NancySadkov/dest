"""Rebuild the instrumented DOSBox-X (emulator/dosbox-x-mod.exe) after a harness change.

The Makefile that ships in emulator/ (Makefile.dosbox) was generated in another checkout, so every
path in it and in the generated .d dependency files points at a directory that no longer exists.
This script rewrites those paths to this tree, then runs make with the w64devkit toolchain.

Why this exists: several investigations (the per-write CS:EIP sweep in particular) need the
harness itself to change, and without a repeatable rebuild it is easy to conclude - wrongly - that
the emulator "cannot be rebuilt here".

Usage:
    python scripts/build_emulator.py [target ...]

With no arguments it builds the default `all` target (the executable).
"""

import glob
import io
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EMU = os.path.join(ROOT, "emulator")
MAKEFILE = os.path.join(EMU, "Makefile.dosbox")
TMP_MAKEFILE = os.path.join(ROOT, "tmp", "Makefile.emulator")
TOOLCHAIN = r"C:\soft\w64devkit\bin"
STALE = re.compile(r"C:/Users/nangl/d/code/(?:re|shsorc)/emulator", re.I)
THIS = "C:/Users/nangl/d/code/dest/emulator"


def remap_makefile():
    if not os.path.exists(MAKEFILE):
        sys.exit("missing %s" % MAKEFILE)
    text = io.open(MAKEFILE, encoding="latin-1").read()
    out, n = STALE.subn(THIS, text)
    os.makedirs(os.path.dirname(TMP_MAKEFILE), exist_ok=True)
    io.open(TMP_MAKEFILE, "w", encoding="latin-1", newline="").write(out)
    print("makefile: %d paths remapped -> %s" % (n, os.path.relpath(TMP_MAKEFILE, ROOT)))


def remap_deps():
    changed = 0
    for f in glob.glob(os.path.join(EMU, "*.d")):
        text = io.open(f, encoding="latin-1", errors="replace").read()
        out, n = STALE.subn(THIS, text)
        if n:
            io.open(f, "w", encoding="latin-1", newline="").write(out)
            changed += 1
    print("deps: %d .d files remapped" % changed)


def main():
    remap_makefile()
    remap_deps()

    env = os.environ.copy()
    env["PATH"] = TOOLCHAIN + os.pathsep + env.get("PATH", "")
    if not os.path.exists(os.path.join(TOOLCHAIN, "make.exe")):
        sys.exit("missing toolchain: %s" % TOOLCHAIN)

    targets = sys.argv[1:] or ["all"]
    make = os.path.join(TOOLCHAIN, "make.exe")
    cmd = [make, "-f", os.path.relpath(TMP_MAKEFILE, EMU), "-j", "8"] + targets
    print("running:", " ".join(cmd))
    rc = subprocess.call(cmd, cwd=EMU, env=env)
    if rc != 0:
        sys.exit(rc)
    exe = os.path.join(EMU, "dosbox-x-mod.exe")
    if os.path.exists(exe):
        print("built %s (%d bytes)" % (os.path.relpath(exe, ROOT), os.path.getsize(exe)))


if __name__ == "__main__":
    main()
