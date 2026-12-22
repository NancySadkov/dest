#!/usr/bin/env python3
"""Create a DOS/TC30-friendly staging tree with 8.3 filenames.

src/decompiled names each overlay module after what it does (party.c); its header's first
line gives the overlay number ("party.c, overlay 22 - ...").  This script copies the tree to
tmp/buildsrc with the original's overlay numbering (party.c -> o22.c), so objects, code
segments and the link order do not depend on the file names, and rewrites the single local
include (recovered.h -> st.h).
"""
import io
import os
import re
import shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.environ.get("STAGE_SRC") or os.path.join(ROOT, "src", "decompiled")   # a snapshot of the tree
OUT = os.environ.get("STAGE_OUT") or os.path.join(ROOT, "tmp", "buildsrc")
# STAGE_ONLY=<source.c> stages the headers plus that one module (fncmp's private builds)
ONLY = os.environ.get("STAGE_ONLY")

# Modules not to stage, from scripts/model/build_skip.txt (one name per line).
SKIP_MODULES = {"ovr_stubs.c"}   # comments only: the stub map fncmp reads
_skip = os.path.join(os.path.dirname(os.path.abspath(__file__)), "model",
                     "build_skip.txt")
if os.path.isfile(_skip):
    for _l in io.open(_skip, encoding="utf-8"):
        _l = _l.strip()
        if _l and not _l.startswith("#"):
            SKIP_MODULES.add(_l)

HEADERS = {
    "st_compat.h": "compat.h",
    "st_types.h": "types.h",
    "st_consts.h": "consts.h",
    "st_globals.h": "glob.h",
    "st_artifacts.h": "art.h",
    "st_functions.h": "func.h",
}

OVERLAY_RE = re.compile(r"^(?:/\*|;)[^\n]*\n(?:\s*\*|;)\s*[\w.]+, overlay (\d+) - ", re.M)

def overlay_number(name):
    """The overlay a module came from: the header's first line says "<file>, overlay NN - ..."."""
    with io.open(os.path.join(SRC, name), encoding="latin-1") as f:
        head = f.read(400)
    m = OVERLAY_RE.match(head)
    return m.group(1) if m else None

def short_module(name):
    m = re.match(r"st_globals(\d*)\.c$", name)
    if m:
        return "glob%s.c" % (m.group(1) or "")
    if name == "ovr_stubs.c":
        return "ovrstub.c"
    if name in ("crtl.c", "main.c", "mouse.c", "video.c", "ovl.c"):
        return name
    # overlay modules stage as oNN.c, so objects, code segments and link order follow the
    # original's overlay numbers whatever the source file is called
    n = overlay_number(name)
    if n:
        return "o%s.c" % n
    m = re.match(r"ovc(\d+).*\.c$", name)       # snapshots from before the rename
    if m:
        return "o%s.c" % m.group(1)
    return re.sub(r"[^A-Za-z0-9_.]", "_", name)

def main():
    if os.path.isdir(OUT):
        shutil.rmtree(OUT)
    os.makedirs(OUT)
    mapping = {}
    for src, dst in HEADERS.items():
        # DOS tools want CRLF; normalise whatever mix the working tree holds.
        b = open(os.path.join(SRC, src), "rb").read().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
        open(os.path.join(OUT, dst), "wb").write(b)
    # the per-module prototype headers (party.h, putil.h, ...) keep their 8.3 names
    for name in sorted(os.listdir(SRC)):
        if re.match(r"^\w{1,8}\.h$", name) and name not in HEADERS and name != "recovered.h":
            b = open(os.path.join(SRC, name), "rb").read().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
            open(os.path.join(OUT, name), "wb").write(b)
    # hand-written assembly: gameasm.asm, mouseasm.asm and an overlay's (drvasm.asm, overlay
    # 01 -> o01asm.asm)
    for name in sorted(os.listdir(SRC)):
        if not name.endswith(".asm") or ONLY:
            continue
        n = overlay_number(name)
        m = re.match(r"ovc(\d+)asm\.asm$", name)
        short = "o%sasm.asm" % n if n else ("o%sasm.asm" % m.group(1) if m else name)
        b = open(os.path.join(SRC, name), "rb").read().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
        open(os.path.join(OUT, short), "wb").write(b)
    with open(os.path.join(OUT, "st.h"), "w", encoding="ascii") as f:
        f.write("/* DOS/TC30 staging aggregate header. */\n")
        f.write("#ifndef ST_AGGREGATE_H\n#define ST_AGGREGATE_H\n")
        for dst in ("compat.h", "types.h", "consts.h", "glob.h", "art.h", "func.h"):
            f.write('#include "%s"\n' % dst)
        f.write("#endif\n")
    for name in sorted(os.listdir(SRC)):
        if not name.endswith(".c"):
            continue
        if name in SKIP_MODULES:
            continue
        if ONLY and name != ONLY:
            continue
        short = short_module(name)
        mapping[short] = name
        with open(os.path.join(SRC, name), "r", encoding="utf-8", errors="replace") as f:
            s = f.read()
        s = s.replace('#include "recovered.h"', '#include "st.h"')
        # each module gets its own code segment (far code model): the recovered
        # program is ~250 KB of code, far more than one 64 KB segment can hold
        # With VROOMM (-V) TLINK overlays each module's *default* code segment, so
        # the per-module codeseg must be suppressible.
        no_seg = set(x.strip().lower() for x in
                     os.environ.get("NO_CODESEG_MODULES", "").split(",") if x.strip())
        if name.lower() in no_seg:
            s = s.replace('#include "st.h"',
                          '#include "st.h"\n#pragma codeseg _TEXT', 1)
        elif not os.environ.get("SUPPRESS_CODESEG"):
            seg = re.sub(r"[^A-Za-z0-9_]", "_", short.rsplit(".", 1)[0]).upper()
            s = s.replace('#include "st.h"',
                          '#include "st.h"\n#pragma codeseg %s_SEG' % seg, 1)
        s = s.replace("\r\n", "\n")
        with open(os.path.join(OUT, short), "w", encoding="ascii", errors="replace",
                  newline="\r\n") as f:
            f.write(s)
    with open(os.path.join(OUT, "MAP.TXT"), "w", encoding="ascii") as f:
        for s in sorted(mapping, key=lambda x: (len(x), x)):
            f.write("%-12s %s\n" % (s, mapping[s]))
    print("staged %d modules in %s" % (len(mapping), OUT))
    for s in sorted(mapping, key=lambda x: (len(x), x)):
        print("  %-12s %s" % (s, mapping[s]))

if __name__ == "__main__":
    main()
