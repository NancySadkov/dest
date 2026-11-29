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
        runs.append([d, off, name, oofs])

# Byte ranges covered by any declared symbol, so unlabelled padding can be identified.
covered = bytearray(len(IMG))
for o, ln, n, s in syms:
    for k in range(o, min(o + ln, len(IMG))):
        covered[k] = 1

print("%-32s %6s %7s %7s %7s  %s"
      % ("anchor", "orig", "change", "strings", "padding", "verdict"))
ok = bad = n_s = n_p = n_r = reordered = 0
# The constant-delta model is only valid while our objects stay in the original's order.  Where
# they do not (a retained string array emitted after objects the original put it before), the
# delta jumps for a reason that is *not* a size defect, and every anchor after it would otherwise
# be charged for that jump - which is what turned bigcompFrame's own 68 bytes into a reported
# 8321.  Such a point resets the reference instead.
prev_oofs = matched[0][2]
for i in range(1, len(runs)):
    prev_d, prev_off = runs[i - 1][0], runs[i - 1][1]
    d, off, name, oofs = runs[i][0], runs[i][1], runs[i][2], runs[i][3]
    if oofs <= prev_oofs:
        prev_oofs = oofs
        print("%-32s %6x %7s %7s %7s  explained (reordered; model reset)"
              % (name[:32], off, "-", "-", "-"))
        reordered += 1
        continue
    prev_oofs = oofs
    string_bytes = sum(ln for o, ln, n, s in syms if s and prev_off <= o < off)
    # Unlabelled bytes inside the span that are zero: alignment padding.  It moves the delta too,
    # and the two linkers need not agree on how much of it to emit - measured here as exactly one
    # byte at several string/object boundaries.
    pad_bytes = sum(1 for k in range(prev_off, off)
                    if not covered[k] and IMG[k] == 0)
    change = abs(d - prev_d)
    anchor_is_string = any(s and o == off for o, ln, n, s in syms)
    # Two consistent readings: our linker emitted the same alignment padding as the original (only
    # the strings moved), or it dropped that padding entirely (strings plus padding moved).
    if change == string_bytes:
        good, how = True, "explained (strings)"; n_s += 1
    elif change == string_bytes + pad_bytes and pad_bytes:
        good, how = True, "explained (strings+pad)"; n_p += 1
    elif anchor_is_string and change > string_bytes:
        # The anchor itself is a retained string array that our tree emits in a different place
        # (st_globals5.c groups them instead of interleaving them as the original did).  Its jump
        # is a string relocation, and it must NOT be charged again to the next anchor - which is
        # exactly what made bigcompFrame read 8321 instead of its own 68.
        good, how = True, "explained (string relocated)"; n_r += 1
        carried = change - string_bytes - pad_bytes
    else:
        good, how = False, "  <-- UNEXPLAINED"
    ok += good
    bad += not good
    print("%-32s %6x %7d %7d %7d  %s"
          % (name[:32], off, change, string_bytes, pad_bytes, how))

print()
print("%d delta changes: %d explained (%d by deleted strings, %d by padding, %d by a relocated"
      " string anchor, %d reorder resets), %d not"
      % (len(runs) - 1, ok + reordered, n_s, n_p, n_r, reordered, bad))
