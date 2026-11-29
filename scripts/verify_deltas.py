"""Verify each delta change as: |change| == the string bytes lying in the span it spans.

`diff_dgroup` reports our_offset - orig_offset.  A change between two anchors is caused by objects
present in one image and not the other.  With the string-literal decision in force, the deleted
DGROUP string tables are the only such objects, and an object present in *both* contributes nothing
to the change.  So the test is arithmetic, not "is every byte text":

    |delta_now - delta_prev|  ==  sum of the lengths of the string symbols in [prev, now)

If that holds for a change, the change is fully accounted for by the deleted strings.  Spans that
also contain ordinary variables are fine - those are matched in both images and cancel.

Usage: python scripts/verify_deltas.py
"""

import csv
import io
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMG = open(os.path.join(ROOT, "audit", "dgroup_2410.bin"), "rb").read()

syms = []
for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "dgroup_data.csv"),
                                encoding="latin-1", errors="replace")):
    init = (r.get("init") or "").strip()
    is_string = init.startswith('"') or r["name"].startswith(("s_", "S_"))
    syms.append((int(r["offset"], 16), int(r["length"]), r["name"], is_string))
syms.sort()

pairs = os.path.join(ROOT, "tmp", "_deltas_pairs.tsv")
subprocess.run([sys.executable, os.path.join(ROOT, "scripts", "diff_dgroup.py"),
                "--pairs", pairs], cwd=ROOT, capture_output=True)
matched = []
for line in io.open(pairs, encoding="utf-8"):
    f = line.rstrip("\n").split("\t")
    if len(f) >= 3:
        matched.append((int(f[0], 16), f[1], int(f[2], 16)))
matched.sort()

runs = []
for off, name, oofs in matched:
    d = oofs - off
    if not runs or runs[-1][0] != d:
        runs.append([d, off, name])

# Byte ranges covered by any declared symbol, so unlabelled padding can be identified.
covered = bytearray(len(IMG))
for o, ln, n, s in syms:
    for k in range(o, min(o + ln, len(IMG))):
        covered[k] = 1

print("%-32s %6s %7s %7s %7s  %s"
      % ("anchor", "orig", "change", "strings", "padding", "verdict"))
ok = bad = 0
for i in range(1, len(runs)):
    prev_d, prev_off = runs[i - 1][0], runs[i - 1][1]
    d, off, name = runs[i][0], runs[i][1], runs[i][2]
    string_bytes = sum(ln for o, ln, n, s in syms if s and prev_off <= o < off)
    # Unlabelled bytes inside the span that are zero: alignment padding.  It moves the delta too,
    # and the two linkers need not agree on how much of it to emit - measured here as exactly one
    # byte at several string/object boundaries.
    pad_bytes = sum(1 for k in range(prev_off, off)
                    if not covered[k] and IMG[k] == 0)
    change = abs(d - prev_d)
    # Two consistent readings: our linker emitted the same alignment padding as the original (only
    # the strings moved), or it dropped that padding entirely (strings plus padding moved).
    if change == string_bytes:
        good, how = True, "explained (strings)"
    elif change == string_bytes + pad_bytes and pad_bytes:
        good, how = True, "explained (strings+pad)"
    else:
        good, how = False, "  <-- UNEXPLAINED"
    ok += good
    bad += not good
    print("%-32s %6x %7d %7d %7d  %s"
          % (name[:32], off, change, string_bytes, pad_bytes, how))

print()
print("%d delta changes: %d explained by deleted strings plus unlabelled zero padding,"
      " %d not" % (len(runs) - 1, ok, bad))
