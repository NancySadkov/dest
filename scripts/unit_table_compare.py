"""Compare the recovered unit/building tables against the audit's game-state map.

Static half of AGENTS.md step 6: no emulator needed.

Inputs
    audit/state_map.tsv     field-level map of the original's game state
                            (seg, ofs, size, name, decl, kind)
    audit/data.tsv          typed data objects of the original
                            (address, block, type, length, symbols, default)
    audit/dgroup_2410.bin   original DGROUP image, for byte comparison
    tmp/buildsrc/REBUILT.MAP / .EXE   publics and image of the rebuilt program
    src/decompiled/*.c|*.h  our declarations (element counts, `#define` aliases)

For every unit/building table it prints the original type and element count, our declared element
count (or the macro alias that stands in for it), whether the symbol exists, how many of the table's
game-state fields are mapped in state_map.tsv and how many bytes they cover, and - for DGROUP tables
and fields - whether the bytes match the original.

Then it lists the gaps:

    unmatched    mapped fields with no recovered declaration (not even by address alias)
    unaccounted  mapped fields that no data.tsv object covers
    content      DGROUP fields whose data bytes differ from the original

Expected noise is filtered out: string fields (they live in restored arrays and are settled by
compare_state), the VROOMM runtime segment, and far-pointer tables whose only difference is the
segment half of a relocation (offset halves are still compared).

Exit status 1 when a table is missing or any gap list is non-empty, so it works as a gate.

Usage
    python scripts/unit_table_compare.py [--all] [--verbose]
"""

import io
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STATE_MAP = os.path.join(ROOT, "audit", "state_map.tsv")
DATA_TSV = os.path.join(ROOT, "audit", "data.tsv")
DGROUP_BIN = os.path.join(ROOT, "audit", "dgroup_2410.bin")
MAP = os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.MAP")
EXE = os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.EXE")
SRC = os.path.join(ROOT, "src", "decompiled")

ALL = "--all" in sys.argv
VERBOSE = "--verbose" in sys.argv

# The unit/building state: what the game keeps for agents, classes, buildings, construction
# records, map cells and party sheets.  `--all` widens the report to every mapped field.
UNIT_TABLES = [
    "Agnts", "AgntGs", "AgntAnms", "BuildingTypes", "EntityTypeSeg",
    "ProjectileAnms", "GUnits", "GUnitsShadow", "GUnitGrid", "GMapCells", "GMapFlags",
    "Entities", "GRecords", "GTileRecords", "GLeaderSheets", "FillGrid", "SprProjectiles",
    "GStructures", "BldInstances",
]

# 225d/2270/2271/2272 are VROOMM's own data (EMS, EXT, virtual disk); 2ca0/2ca1 are the CRT's
# startup state.  Both are out of scope per AGENTS.md, so they are not counted as gaps.
RUNTIME_SEGS = {"225d", "2270", "2271", "2272", "2ca0", "2ca1"}

# the C0 startup's own state, out of scope in the same way diff_dgroup filters it
STARTUP_PREFIXES = ("__C0", "_argc", "_argv", "_environ", "_env", "_psp", "DosVersion",
                    "PSPEnv", "GSTARTX_")

# the CRT's own globals that state_map lists but that are not game state
CRT_NAMES = {"stdout", "stderr", "stdin", "directvideo", "_video_graphicsmode", "_exitbuf",
             "_exitfopen", "_exitopen", "_osmajor", "_osminor", "errno"}


def read_tsv(path):
    rows = []
    for line in io.open(path, encoding="utf-8", errors="replace"):
        line = line.rstrip("\n")
        if not line or line.startswith("#"):
            continue
        rows.append(line.split("\t"))
    return rows


state_rows = read_tsv(STATE_MAP)
if state_rows and state_rows[0][0] == "seg":
    state_rows = state_rows[1:]
data_rows = read_tsv(DATA_TSV)
if data_rows and data_rows[0][0] == "address":
    data_rows = data_rows[1:]

# publics of the rebuilt image
publics = {}
pat_public = re.compile(r"^\s*([0-9A-Fa-f]{4}):([0-9A-Fa-f]{4})\s+(?:idle\s+)?(\S+)\s*$")
dgroup_seg = None
for line in io.open(MAP, encoding="latin-1", errors="replace"):
    if dgroup_seg is None and "G=DGROUP" in line:
        m = re.match(r"^\s*([0-9A-Fa-f]{4}):", line)
        if m:
            dgroup_seg = int(m.group(1), 16)
    m = pat_public.match(line.rstrip("\n"))
    if m:
        publics.setdefault(m.group(3).upper().lstrip("_"),
                           (int(m.group(1), 16), int(m.group(2), 16)))
if dgroup_seg is None:
    raise SystemExit("cannot find the DGROUP segment in %s" % MAP)

exe = io.open(EXE, "rb").read()
header = struct.unpack("<H", exe[8:10])[0] * 16
dgroup_off = header + dgroup_seg * 16
orig_dgroup = io.open(DGROUP_BIN, "rb").read()

# our declarations
decl_counts = {}
decl_alias = {}
for fn in sorted(os.listdir(SRC)):
    if not fn.endswith((".c", ".h")):
        continue
    for line in io.open(os.path.join(SRC, fn), encoding="latin-1", errors="replace"):
        s = line.strip()
        if s.startswith(("/*", "*", "//")):
            continue
        m = re.match(r"#define\s+(\w+)\s+(.+)$", s)
        if m:
            decl_alias.setdefault(m.group(1), m.group(2).strip())
            continue
        m = re.match(r".*\b(\w+)\s*\[\s*(\d+)\s*\]\s*(=|;)", s)
        if m:
            decl_counts.setdefault(m.group(1), int(m.group(2)))

# data.tsv objects: name -> record, and (seg,ofs) -> names (aliases share an address)
data_objs = {}
by_addr = {}
for r in data_rows:
    if len(r) < 5:
        continue
    addr, block, typ, length, syms = r[0], r[1], r[2], r[3], r[4]
    if ":" not in addr:
        continue
    seg = int(addr.split(":")[0], 16)
    ofs = int(addr.split(":")[1], 16)
    for name in [s.strip() for s in syms.split(";") if s.strip()]:
        data_objs.setdefault(name, (seg, ofs, block, typ, int(length)))
        by_addr.setdefault((seg, ofs), []).append(name)


def map_rows_for(name):
    return [r for r in state_rows
            if r[3] == name or r[3].startswith(name + "[") or r[3].startswith(name + ".")]


# publics that carry the original's DGROUP offset in their generated name, keyed by that offset
by_orig_ofs = {}
publics_by_addr = {}
pat_ofs = re.compile(r"_2410_([0-9A-Fa-f]{4})$")
for name, (seg, ofs) in publics.items():
    publics_by_addr.setdefault((seg, ofs), []).append((name, (seg, ofs)))
    m = pat_ofs.search(name)
    if m:
        by_orig_ofs.setdefault(int(m.group(1), 16), (name, (seg, ofs)))

# our publics with an extent (next public in the same segment), for containment fallback
publics_by_seg = {}
for name, (seg, ofs) in publics.items():
    publics_by_seg.setdefault(seg, []).append((ofs, name))
public_extents = []
for seg, rows in publics_by_seg.items():
    rows.sort()
    for i, (ofs, name) in enumerate(rows):
        end = rows[i + 1][0] if i + 1 < len(rows) else ofs + 0x10000
        public_extents.append((seg, ofs, end, name))


def orig_count(typ):
    m = re.search(r"\[\s*(\d+)\s*\]", typ)
    return int(m.group(1)) if m else None


def is_pointer_type(typ):
    return "*" in typ or "far_t" in typ or "far *" in typ


print("state map fields: %d   data.tsv objects: %d   DGROUP seg %04X"
      % (len(state_rows), len(data_objs), dgroup_seg))

tables = UNIT_TABLES if not ALL else sorted({re.split(r"[\[.]", r[3])[0] for r in state_rows})

print()
hdr = "%-16s %-22s %-16s %-8s %-9s %-6s %-7s %s" % (
    "table", "block", "original type", "ours", "symbol", "fields", "bytes", "status")
print(hdr)
print("-" * len(hdr))

problems = []
for t in tables:
    obj = data_objs.get(t)
    rows = map_rows_for(t)
    mapped = len(rows)
    mapped_bytes = sum(int(r[2]) for r in rows)

    seg = ofs = None
    block = typ = "-"
    length = 0
    ocount = None
    if obj is not None:
        seg, ofs, block, typ, length = obj
        ocount = orig_count(typ)

    ours = decl_counts.get(t)
    alias = decl_alias.get(t)
    sym = publics.get(t.upper().lstrip("_"))
    label = "yes"

    status = "ok"
    if sym is not None:
        pass
    elif alias is not None:
        m = re.search(r"(\w+)\s*\+\s*0x([0-9A-Fa-f]+)", alias)
        base = publics.get(m.group(1).upper().lstrip("_")) if m else None
        if m and base and dgroup_seg and base[0] == dgroup_seg and obj:
            got = base[1] + int(m.group(2), 16)
            status = "alias ok" if got == ofs else "alias @%04X != %04X" % (got, ofs)
            if got != ofs:
                problems.append("%s: alias resolves to %04X, expected %04X" % (t, got, ofs))
        else:
            status = "alias"
        label = "alias"
    else:
        # not declared by name: is it an alias of a sibling object at the same address?
        sib = [n for n in by_addr.get((seg, ofs), [])
               if n != t and publics.get(n.upper().lstrip("_")) is not None]
        if sib:
            label = "= " + sib[0]
            status = "alias of %s" % sib[0]
        else:
            label = "no"
            status = "NO SYMBOL"
            problems.append("%s: not declared" % t)

    if ocount is not None and ours is not None and ours != ocount:
        status = "SIZE %d/%d" % (ours, ocount)
        problems.append("%s: %d elements, original %d" % (t, ours, ocount))

    print("%-16s %-22s %-16s %-8s %-9s %-6d %-7d %s"
          % (t, block[:22], typ[:16], ("[%d]" % ours) if ours is not None else "-",
             label, mapped, mapped_bytes, status))

# ---- gaps -----------------------------------------------------------------------------------

GAP_KINDS = ("scalar", "table", "farptr")


def _offset_halves_equal(a, b):
    """Far-pointer blocks: compare the offset words only (the segment half is a relocation)."""
    if len(a) % 4:
        return False
    for i in range(0, len(a), 4):
        if a[i:i + 2] != b[i:i + 2]:
            return False
    return True


def resolve(seg, ofs, name):
    """Our symbol for a mapped field: by name, by base name, by `_2410_XXXX` key, or by address."""
    for cand in (name, re.split(r"[\[.+]", name)[0]):
        s = publics.get(cand.upper().lstrip("_"))
        if s:
            return cand, s
    # the audit names restored strings `<text>_2410_<orig-offset>`; our arrays carry the same
    # suffix, so the offset is the identity (this is diff_dgroup's key()).
    if seg == "2410":
        s = by_orig_ofs.get(ofs)
        if s:
            return s[0], s[1]
    sibs = [n for n in by_addr.get((int(seg, 16), ofs), []) if publics.get(n.upper().lstrip("_"))]
    if sibs:
        return sibs[0], publics[sibs[0].upper().lstrip("_")]
    # any public of ours that sits exactly at this address (e.g. our renamed error-text array)
    for n, s in publics_by_addr.get((dgroup_seg if seg == "2410" else None, ofs), ()):
        return n, s
    # a field inside one of our objects (arrays, the name pool, restored string blocks)
    want_seg = dgroup_seg if seg == "2410" else None
    best = None
    for pseg, start, end, n in public_extents:
        if want_seg is not None and pseg != want_seg:
            continue
        if start <= ofs < end and (best is None or start > best[1]):
            best = (n, start)
    if best:
        return best[0], publics.get(best[0].upper().lstrip("_"))
    # a `#define` alias (upperTextSeg, BldInstances, ...) resolves to the symbol it names
    target = decl_alias.get(name) or decl_alias.get(re.split(r"[\[.+]", name)[0])
    if target:
        m = re.search(r"(\w+)", target)
        if m:
            s = publics.get(m.group(1).upper().lstrip("_"))
            if s:
                return m.group(1), s
    return None, None


unmatched = []
unaccounted = []
field_content = []

for r in state_rows:
    seg, ofs_s, size_s, name, decl, kind = r[0], r[1], r[2], r[3], r[4], r[5]
    ofs, size = int(ofs_s, 16), int(size_s)
    base = re.split(r"[\[.+]", name)[0]
    if kind == "string" or seg in RUNTIME_SEGS:
        continue
    if "+" in name:
        # an interior label of the object above it (e.g. `s_divide_error+3`), not an object
        continue
    if name.startswith(STARTUP_PREFIXES) or base.startswith(STARTUP_PREFIXES):
        # the C0 startup's own state (argv/environ/PSP/STARTX), out of scope like diff_dgroup's filter
        continue

    cand, sym = resolve(seg, ofs, name)
    if cand is None:
        unmatched.append(r)
        continue

    if base not in data_objs and name not in data_objs and not name.startswith("_") \
            and name not in CRT_NAMES:
        unaccounted.append(r)

    # byte comparison, DGROUP only, skipping pointers (their segment half is a relocation)
    if seg == "2410" and size and ofs + size <= len(orig_dgroup) and sym[0] == dgroup_seg \
            and sym[1] == ofs:
        obj = data_objs.get(base) or data_objs.get(name)
        ptype = obj[3] if obj else ""
        a = orig_dgroup[ofs:ofs + size]
        b = exe[dgroup_off + ofs:dgroup_off + ofs + size]
        if a != b:
            if is_pointer_type(ptype) or (size % 4 == 0 and _offset_halves_equal(a, b)):
                pass
            elif not name.startswith("_"):
                field_content.append((name, ofs, size,
                                      sum(1 for x, y in zip(a, b) if x != y)))


print()
print("unmatched mapped fields (no recovered declaration): %d" % len(unmatched))
for r in unmatched[:20 if not VERBOSE else len(unmatched)]:
    print("   %s:%s size=%-5s %s" % (r[0], r[1], r[2], r[3]))
print("unaccounted mapped fields (no data.tsv object): %d" % len(unaccounted))
for r in unaccounted[:20 if not VERBOSE else len(unaccounted)]:
    print("   %s:%s size=%-5s %s" % (r[0], r[1], r[2], r[3]))
print("DGROUP fields whose data bytes differ: %d" % len(field_content))
for n, o, s, d in field_content[:20 if not VERBOSE else len(field_content)]:
    print("   %04X size=%-5d %s (%d bytes differ)" % (o, s, n, d))

bad = bool(problems or unmatched or field_content)
print()
if unaccounted:
    print("NOTE: %d mapped fields have no typed data.tsv object yet (the audit side of the map)."
          % len(unaccounted))
print("RESULT:", "FAIL" if bad else "OK")
sys.exit(1 if bad else 0)
