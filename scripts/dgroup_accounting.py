"""Close the DGROUP size accounting between the two images.

Our DGROUP differs from the original's for exactly three reasons, and this checks the totals add
up:

    ours  ==  original extent  -  deleted string tables  +  retained string arrays  +  extras

1. **deleted strings** - the 1,457 DGROUP string arrays the tree no longer declares, whose literals
   now live in the code segment.  Counted from audit/dgroup_data.csv.
2. **retained strings** - the ones code still indexes, kept as byte arrays in st_globals*.c.  They
   are present in both images, but our linker emits them grouped rather than interleaved as the
   original did, which is what makes diff_dgroup's delta wander (see verify_deltas.py).
3. **extras** - declarations with no original counterpart, e.g. the documented GUESS paddings.

The residual after (1) and (2) is the total for (3); if it comes out small, the layout difference is
accounted for and the per-delta wander is reordering rather than size defects.

Usage: python scripts/dgroup_accounting.py
"""

import csv
import io
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# _DATA segment length from tmp/buildsrc/REBUILT.MAP (regenerate with scripts/link_standalone.py).
MAP = os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.MAP")
OUR_LEN = None
for line in io.open(MAP, encoding="latin-1", errors="replace"):
    m = re.match(r"^\s*[0-9A-F]+H\s+[0-9A-F]+H\s+([0-9A-F]+)H\s+_DATA\s+DATA\s*$", line.rstrip())
    if m:
        OUR_LEN = int(m.group(1), 16)
if OUR_LEN is None:
    raise SystemExit("_DATA segment not found in REBUILT.MAP - run scripts/link_standalone.py")

rows = list(csv.DictReader(io.open(os.path.join(ROOT, "audit", "dgroup_data.csv"),
                                   encoding="latin-1", errors="replace")))
extent = 0
string_bytes = 0
for r in rows:
    o = int(r["offset"], 16)
    ln = int(r["length"])
    extent = max(extent, o + ln)
    init = (r.get("init") or "").strip()
    if init.startswith('"') or r["name"].startswith(("s_", "S_")):
        string_bytes += ln

resid = OUR_LEN - (extent - string_bytes)

WIDTH = {"uint16_t": 2, "undefined1": 1, "undefined2": 2, "undefined4": 4,
         "uint8_t": 1, "uint32_t": 4, "word": 2, "byte": 1, "short": 2,
         "char": 1, "int": 2, "uint": 2, "long": 4, "ulong": 4}


def size_of(ty, count):
    if "*" in ty:
        w = 4 if "far" in ty else 2
    else:
        w = None
        for k, v in sorted(WIDTH.items(), key=lambda kv: -len(kv[0])):
            if re.search(r"\b" + k + r"\b", ty):
                w = v
                break
        w = w or 1
    return w * count


retained = []
for fn in sorted(os.listdir(os.path.join(ROOT, "src", "decompiled"))):
    if not (fn.startswith("st_globals") and fn.endswith(".c")):
        continue
    text = io.open(os.path.join(ROOT, "src", "decompiled", fn), encoding="latin-1").read()
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    for m in re.finditer(r"^([A-Za-z_][\w \*]*?)\s+(s_[A-Za-z0-9_]*)\s*(\[(\d+)\])?\s*=",
                         text, re.M):
        ty, name = m.group(1), m.group(2)
        count = int(m.group(4)) if m.group(4) else 1
        retained.append((size_of(ty, count), name))
retained.sort(reverse=True)
kept = sum(sz for sz, _ in retained)

print("original DGROUP extent          %#07x  %6d bytes" % (extent, extent))
print("  of which string symbols                 %6d bytes" % string_bytes)
print("original minus all strings      %#07x  %6d bytes" % (extent - string_bytes, extent - string_bytes))
print("our _DATA segment                         %6d bytes" % OUR_LEN)
print("residual                                  %+6d bytes" % resid)
print()
print("retained string arrays in our tree (%d)    %6d bytes" % (len(retained), kept))
print("  largest:")
for sz, name in retained[:8]:
    print("    %4d  %s" % (sz, name[:56]))
print()
print("residual - retained = %+d bytes of objects with no original counterpart"
      % (resid - kept))
