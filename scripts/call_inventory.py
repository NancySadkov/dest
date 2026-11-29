"""Itemise one function's image call sites against the calls its C body makes.

`structural_deficits.py` reports one net delta per function, which hides *which* call is
absent.  This is the instrument that turns a delta into a list: every `call`/`lcall` in the
function's byte range is resolved to a name (audit/functions_real.tsv, with
audit/overlay_segments.csv for the `lcall` windows), the body's calls are counted the same
way `screen_calls.py` counts them, and the sites with no body counterpart are printed with
their address so each one can be justified or fixed.

Two counting rules matter when reading the output:

  * the C side counts the function's own signature line as a call (it reads `name(`), so the
    body total is one higher than the number of calls - `structural_deficits.py` subtracts
    it, this script does not;
  * a body call written with the `ovr_` alias is mapped onto the image's plain name, so
    `ovr_ovc45_rankPercent` and `ovc45_rankPercent` are the same target.

`AMBIG(...)` means the window appears at that offset in several candidate segments, i.e.
audit/overlay_segments.csv has not resolved that runtime window yet - it is a gap in the
audit, not a guess about the code.

Usage: python scripts/call_inventory.py <seg>:<ofs> <module.c>
"""

import csv
import io
import os
import re
import struct
import sys
from collections import Counter, defaultdict

import capstone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SEG, OFS = (int(x, 16) for x in sys.argv[1].split(":"))
SRC = sys.argv[2]

MARK = re.compile(r"^/\* ([0-9a-f]{4}):([0-9a-f]{4}) \*/$")
IDENTS = re.compile(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\(")
COMMENTS = re.compile(r"/\*.*?\*/", re.S)

names = {}
starts = defaultdict(set)
for line in io.open(os.path.join(ROOT, "audit", "functions_real.tsv"), encoding="latin-1"):
    f = line.rstrip("\n").split("\t")
    if len(f) < 2 or ":" not in f[0]:
        continue
    s, o = (int(x, 16) for x in f[0].split(":"))
    names[(s, o)] = f[1]
    starts[s].add(o)
for s in starts:
    starts[s] = sorted(starts[s])

windows = {}
resolved = {}
for line in io.open(os.path.join(ROOT, "audit", "overlay_segments.csv"), encoding="latin-1"):
    f = line.rstrip("\n").split("\t")
    if len(f) >= 2 and re.match(r"^[0-9a-fA-F]{2,4}$", f[0]):
        w = int(f[0], 16)
        windows[w] = [int(x, 16) for x in f[1].split(",") if x]
        # a row marked resolved lists the resident segment first: the rest are the other
        # modules that happen to have an entry at the offsets the caller uses.
        resolved[w] = len(f) >= 4 and f[3].strip().lower() == "yes"

# Per-(window, offset) resolutions: a window normally holds whichever overlay is resident, and
# audit/overlay_segments.csv can only list the candidates.  Where the arity of the call, the
# caller's own fixup targets and the module's slot table leave exactly one module, the pair is
# recorded here with its evidence.
slot_names = {}
_ods = os.path.join(ROOT, "audit", "overlay_slots.csv")
if os.path.exists(_ods):
    for r in csv.DictReader(io.open(_ods, encoding="latin-1")):
        slot_names[(int(r["window"], 16), int(r["offset"], 16))] = r["callee"]

b = io.open(os.path.join(ROOT, "game", "STRONG.EXE"), "rb").read()
img = struct.unpack("<H", b[8:10])[0] * 16
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)

nxt = next(o for o in starts[SEG] if o > OFS)
base = img + (SEG - 0x1000) * 16
code = b[base + OFS:base + nxt]

sites = []
indirect = []
amb = 0
for ins in md.disasm(code, OFS):
    if ins.mnemonic == "lcall":
        m = re.match(r"(0x[0-9a-f]+|0),\s*(0x[0-9a-f]+)", ins.op_str)
        if not m:
            indirect.append((ins.address, "lcall " + ins.op_str))
            continue
        tseg = int(m.group(1), 0)
        tofs = int(m.group(2), 16)
        if tseg == 0:
            label = names.get((0x1000, tofs), "resident:%04x" % tofs)
        elif (tseg, tofs) in slot_names:
            label = slot_names[(tseg, tofs)]
        elif (tseg, tofs) in names:
            label = names[(tseg, tofs)]
        else:
            cands = [s for s in windows.get(tseg, []) if (s, tofs) in names]
            if resolved.get(tseg) and cands:
                label = names[(cands[0], tofs)]
            elif len(cands) == 1:
                label = names[(cands[0], tofs)]
            elif cands:
                amb += 1
                label = "AMBIG(" + "|".join(names[(c, tofs)] for c in cands) + ")"
            else:
                label = "window%03x:%04x" % (tseg, tofs)
        sites.append((ins.address, label, "lcall %04x,%04x" % (tseg, tofs)))
    elif ins.mnemonic == "call":
        m = re.match(r"0x([0-9a-f]+)", ins.op_str)
        if not m:
            indirect.append((ins.address, "call " + ins.op_str))
            continue
        tofs = int(m.group(1), 16)
        sites.append((ins.address, names.get((SEG, tofs), "near:%04x" % tofs),
                      "call %04x" % tofs))

body_text = io.open(os.path.join(ROOT, "src", "decompiled", SRC), encoding="latin-1").read()
L = body_text.split("\n")
marks = [(k, int(m.group(1), 16), int(m.group(2), 16))
         for k in range(len(L)) for m in [MARK.match(L[k].strip())] if m]
groups = []
for ln, s, o in marks:
    if groups and groups[-1][1] == s and groups[-1][2] == o:
        groups[-1] = (ln, s, o)
    else:
        groups.append((ln, s, o))
idx = next(i for i, g in enumerate(groups) if g[1] == SEG and g[2] == OFS)
end_ln = groups[idx + 1][0] - 1 if idx + 1 < len(groups) else len(L) - 1
body = COMMENTS.sub("", "\n".join(L[groups[idx][0]:end_ln + 1]))

known = set(names.values())
body_counts = Counter(m.group(1) for m in IDENTS.finditer(body)
                      if m.group(1) in known or m.group(1).startswith("ovr_")
                      or m.group(1).startswith("litoa"))


def canon(n):
    return n[4:] if n.startswith("ovr_") else n


img_c = Counter()
for k, v in Counter(l for _, l, _ in sites).items():
    img_c[canon(k)] += v
body_c = Counter()
for k, v in body_counts.items():
    body_c[canon(k)] += v

print("image calls: %d direct + %d indirect = %d   body call identifiers: %d   "
      "ambiguous windows: %d"
      % (len(sites), len(indirect), len(sites) + len(indirect),
         sum(body_counts.values()), amb))
for addr, raw in indirect:
    print("  indirect %04x  %s" % (addr, raw))

print()
print("%-38s %5s %5s" % ("target", "image", "body"))
for t in sorted(set(img_c) | set(body_c)):
    a, c = img_c[t], body_c[t]
    flag = "" if a == c else ("  <<< image only" if c == 0 else
                              ("  >>> body only" if a == 0 else
                               "  %+d" % (c - a)))
    print("%-38s %5d %5d%s" % (t, a, c, flag))
print()
print("net: image %d  body %d  delta %+d (the body total includes the signature line)"
      % (sum(img_c.values()), sum(body_c.values()),
         sum(body_c.values()) - sum(img_c.values())))

only = [s for s in sites if canon(s[1]) not in body_c]
if only:
    print("\nimage sites with no body counterpart (%d):" % len(only))
    for addr, label, raw in only:
        print("  %04x  %-26s %s" % (addr, label[:72], raw))
