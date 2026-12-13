"""Keep DGROUP globals in DGROUP: `far` belongs on the extern, never on the definition.

The original declared many DGROUP globals `extern T far X;`, so its code reaches them with
`mov ax,seg X / mov es,ax` - but they are *defined* in DGROUP.  In Borland C a `far` on a
definition moves the variable into its own far data segment, which breaks DGROUP's byte layout
and makes any DS-relative access wrong.

For every global defined in st_globals*.c whose original address (audit/symbols.tsv) lies in
DGROUP, this removes the variable-level `far` from the definition and spells the extern's
variable-level `far` as DGFAR, which st_globals.h defines as `far` except inside st_globals*.c
(where the declarations must agree with the near definitions).

usage: python scripts/fix_dgroup_far.py [--dry]
"""
import csv, glob, io, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src", "decompiled")
DG_LO, DG_HI = 0x24100, 0x34100

lin = {}
for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "symbols.tsv")), delimiter="\t"):
    a = r["address"]
    if a.count(":") != 1:
        continue
    try:
        s, o = (int(x, 16) for x in a.split(":"))
    except ValueError:
        continue
    lin.setdefault(r["name"], (s - 0x1000) * 16 + o + 0x10000)


def in_dgroup(name):
    cands = [name, re.sub(r"_[0-9a-fA-F]{4}_[0-9a-fA-F]{4}$", "", name)]
    m = re.search(r"_([0-9a-fA-F]{4})_([0-9a-fA-F]{4})$", name)
    if m:
        l = (int(m.group(1), 16) - 0x1000) * 16 + int(m.group(2), 16) + 0x10000
        return DG_LO <= l < DG_HI
    for c in cands:
        if c in lin:
            return DG_LO <= lin[c] < DG_HI
    return None


DECL = re.compile(r"^(?P<pre>(?:extern\s+)?[A-Za-z_][^=;\[(]*?\s)far\s+(?P<name>[A-Za-z_]\w*)\s*(?P<post>[\[=;])")
dry = "--dry" in sys.argv
moved, unknown = [], []
for path in sorted(glob.glob(os.path.join(SRC, "st_globals*.c"))):
    out = []
    for line in io.open(path, encoding="latin-1"):
        m = DECL.match(line)
        if m and not line.startswith("extern"):
            d = in_dgroup(m.group("name"))
            if d is None and os.path.basename(path) in ("st_globals4.c", "st_globals5.c"):
                d = True    # renamed since the audit; these two files hold DGROUP's data
            if d:
                line = m.group("pre") + m.group("name") + line[m.end("name"):]
                moved.append(m.group("name"))
            elif d is None:
                unknown.append(m.group("name"))
        out.append(line)
    if not dry:
        io.open(path, "w", encoding="latin-1", newline="").write("".join(out))
    # the near definitions must see near externs
    if not dry:
        s = io.open(path, encoding="latin-1", newline="").read()
        if "#define DGFAR" not in s:
            s = s.replace('#include "recovered.h"', '#define DGFAR\n#include "recovered.h"', 1)
            io.open(path, "w", encoding="latin-1", newline="").write(s)

hp = os.path.join(SRC, "st_globals.h")
hs = io.open(hp, encoding="latin-1", newline="").read().splitlines(True)
movedset = set(moved)
# globals defined far in a far data segment keep their far extern
farset = set()
for path in sorted(glob.glob(os.path.join(SRC, "st_globals*.c"))):
    for line in io.open(path, encoding="latin-1"):
        m = DECL.match(line)
        if m and not line.startswith("extern"):
            farset.add(m.group("name"))
n = 0
for i, line in enumerate(hs):
    m = DECL.match(line)
    if m and line.startswith("extern") and (m.group("name") in movedset or (in_dgroup(m.group("name")) and m.group("name") not in farset)):
        hs[i] = m.group("pre") + "DGFAR " + m.group("name") + line[m.end("name"):]
        n += 1
text = "".join(hs)
if "#define DGFAR" not in text:
    text = text.replace("#define ST_GLOBALS_H\n",
                        "#define ST_GLOBALS_H\n\n/* DGROUP globals the original reached through ES (`extern T far X`).  st_globals*.c\n"
                        "   define them in DGROUP and so see them near. */\n#ifndef DGFAR\n#define DGFAR far\n#endif\n", 1)
    text = text.replace("#define ST_GLOBALS_H\r\n",
                        "#define ST_GLOBALS_H\r\n\r\n/* DGROUP globals the original reached through ES (`extern T far X`).  st_globals*.c\r\n"
                        "   define them in DGROUP and so see them near. */\r\n#ifndef DGFAR\r\n#define DGFAR far\r\n#endif\r\n", 1)
if not dry:
    io.open(hp, "w", encoding="latin-1", newline="").write(text)
print("definitions made near:", len(moved), " externs -> DGFAR:", n, " unknown address:", len(unknown))
print("unknown:", " ".join(unknown[:40]))
