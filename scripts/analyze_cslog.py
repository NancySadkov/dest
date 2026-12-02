"""Find the first wild CS transition in the overlay build's cslog."""

import io
import re
import os
import sys

path = sys.argv[1] if len(sys.argv) > 1 else os.path.join("emulator", "csovr.log")
lines = io.open(path, encoding="latin-1", errors="replace").read().splitlines()
print("lines:", len(lines))

pat = re.compile(r"\s*(\d+)\s+CS ([0-9A-F]{4}) -> ([0-9A-F]{4})\s+caused by lin ([0-9A-F]+) "
                 r"CS:([0-9A-F]{4}) EIP:([0-9A-F]+)\s+bytes (.*)$")

recs = []
for ln in lines:
    m = pat.match(ln)
    if m:
        recs.append((int(m.group(1)), m.group(2), m.group(3), int(m.group(4), 16),
                     m.group(5), m.group(6), m.group(7)))

print("parsed:", len(recs))

# histogram of destination segments, to see what is legit
from collections import Counter
c = Counter(r[2] for r in recs)
print("top destination segments:", c.most_common(12))

# first transition into an implausible segment
BOGUS = {"6A00", "4E65"}
first = None
for i, r in enumerate(recs):
    if r[2] in BOGUS:
        first = i
        break
if first is None:
    print("no bogus destination found")
else:
    print("\nfirst bogus transition at record %d (line %d)" % (first, recs[first][0]))
    for r in recs[max(0, first - 12):first + 6]:
        print("   %7d  CS %s -> %s  lin %06X  CS:%s EIP:%s  bytes %s"
              % (r[0], r[1], r[2], r[3], r[4], r[5], r[6][:32]))
