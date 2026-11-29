"""Compare the pointer-reachable game state between the two running executables.

The DS:0 dump in scripts/compare_runtime.py cannot see the game's unit/building table: `GUnits`
is a far pointer (DGROUP 0x8995 in the original, a different offset in the rebuild) to heap
memory, so the table lives outside DGROUP.  The key TSR now appends a second 0xFFFF-byte block -
the segment that pointer names - which makes the table comparable:

    block 0   DS:0 of the caller (DGROUP)
    block 1   segment named by the far pointer at that executable's GUnits slot

Each executable is sampled with its own slot, because the two DGROUP layouts differ; the slot is
read from audit/dgroup_data.csv for the original and from tmp/buildsrc/REBUILT.MAP for the
rebuild, never hard-coded.

The table is `unit_t` (9 bytes: bldType, level, unitType, flags, x, y, timer) and the live prefix
is `GUnitCount` entries, which is also read per executable.  A divergence is reported with the
record index and the field, so it points at a unit rather than a byte offset.

Run-to-run instability: a DGROUP dump is not byte-stable between runs of the same binary
(scripts/dump_extra_segment.py measured _StartTime and a cluster at 0xa86e..0xa881), so block 0
is not compared wholesale here - only the two scalars below, which are stable.

Usage: python scripts/compare_game_state.py [--orig PATH] [--ours PATH]
"""

import csv
import io
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BLOCK = 0xFFFF                      # each dump block is 0xFFFF bytes
FIELDS = ["bldType", "level", "unitType", "flags", "x.ofs", "x.seg", "timer"]
STRIDE = 9


def arg(name, default):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


ORIG = arg("--orig", os.path.join(ROOT, "tmp", "dgrun2_orig", "DGR.BIN"))
OURS = arg("--ours", os.path.join(ROOT, "tmp", "dgrun2_ours", "DGR.BIN"))


def orig_slot(name):
    for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "dgroup_data.csv"),
                                    encoding="latin-1", errors="replace")):
        if r["name"] == name:
            return int(r["offset"], 16)
    raise SystemExit("%s not in dgroup_data.csv" % name)


def ours_slot(name):
    want = "_" + name.upper()
    pat = re.compile(r"^\s*([0-9A-Fa-f]{4}):([0-9A-Fa-f]{4})\s+(?:\S+\s+)?(\S+)\s*$")
    for line in io.open(os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.MAP"),
                        encoding="latin-1", errors="replace"):
        m = pat.match(line.rstrip("\n"))
        if m and m.group(3) == want:
            return int(m.group(2), 16)
    raise SystemExit("%s not in REBUILT.MAP" % want)


def split(path):
    data = open(path, "rb").read()
    if len(data) < 2 * BLOCK:
        raise SystemExit("%s is %d bytes - the TSR was built without a slot"
                         % (path, len(data)))
    return data[:BLOCK], data[BLOCK:2 * BLOCK]


def word(buf, off):
    return struct.unpack("<H", buf[off:off + 2])[0]


def record_units(dg, seg):
    """(count, pointer) - the live unit count and the GUnits far pointer."""
    return word(dg, o_unitcount), (word(dg, o_gunits), word(dg, o_gunits + 2))


o_gunits = orig_slot("GUnits")
u_gunits = ours_slot("GUnits")
o_unitcount, u_unitcount = orig_slot("GUnitCount"), ours_slot("GUnitCount")
o_state, u_state = orig_slot("GGameState"), ours_slot("GGameState")

o_dg, o_seg = split(ORIG)
u_dg, u_seg = split(OURS)

oc, o_ptr = record_units(o_dg, o_seg)
uc, u_ptr = record_units(u_dg, u_seg)

print("GUnits slot: original %#06x -> %04x:%04x, rebuild %#06x -> %04x:%04x"
      % (o_gunits, o_ptr[1], o_ptr[0], u_gunits, u_ptr[1], u_ptr[0]))
print("GUnitCount:  original %d, rebuild %d" % (oc, uc))
print("GGameState:  original %d, rebuild %d" % (word(o_dg, o_state), word(u_dg, u_state)))

problems = []
if oc != uc:
    problems.append("GUnitCount differs: %d vs %d" % (oc, uc))
if word(o_dg, o_state) != word(u_dg, u_state):
    problems.append("GGameState differs")

n = min(oc, uc)
shown = 0
first = None
for i in range(n):
    a = o_seg[i * STRIDE:(i + 1) * STRIDE]
    b = u_seg[i * STRIDE:(i + 1) * STRIDE]
    if a == b:
        continue
    if first is None:
        first = i
    if shown < 10:
        where = []
        for k in range(STRIDE):
            if a[k] != b[k]:
                where.append("%s %02x!=%02x" % (FIELDS[k] if k < len(FIELDS) else "+%d" % k,
                                                a[k], b[k]))
        print("  unit %3d differs: %s" % (i, ", ".join(where)))
        shown += 1

print()
if first is None:
    print("unit table: %d live of %d records compared, all identical" % (n, BLOCK // STRIDE))
else:
    print("unit table: FIRST DIVERGENCE at unit %d (of %d compared)" % (first, n))
for p in problems:
    print("scalar: %s" % p)
print()
print("RESULT: %s" % ("game state matches" if not problems and first is None
                      else "DIVERGENCE"))
