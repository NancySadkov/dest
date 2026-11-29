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

print("%-32s %6s %6s %7s %7s  %s"
      % ("anchor", "orig", "span", "change", "strings", "verdict"))
ok = bad = 0
for i in range(1, len(runs)):
    prev_d, prev_off = runs[i - 1][0], runs[i - 1][1]
    d, off, name = runs[i][0], runs[i][1], runs[i][2]
    span = off - prev_off
    string_bytes = sum(ln for o, ln, n, s in syms
                       if s and prev_off <= o < off)
    change = abs(d - prev_d)
    good = change == string_bytes
    ok += good
    bad += not good
    print("%-32s %6x %6d %7d %7d  %s"
          % (name[:32], off, span, change, string_bytes,
             "explained" if good else "  <-- UNEXPLAINED"))

print()
print("%d delta changes: %d equal the deleted-string bytes in their span, %d do not"
      % (len(runs) - 1, ok, bad))
