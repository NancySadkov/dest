"""Byte-compare every typed data object of the original against the rebuilt image.

Step 6 wants the whole game state mapped and comparable.  ``compare_state`` does this for DGROUP;
``unit_table_compare`` checks the tables' sizes and counts.  This script covers the rest: for every
object in ``audit/data.tsv`` it finds the matching symbol in the rebuilt ``MAP`` and compares the
original's bytes with ours.

Where the bytes come from
    original   game/STRONG.EXE at ``header + (segment - 0x1000) * 16 + offset`` for every segment
               inside the original's DOS load image (its data segments are resident; the overlay
               segments are not, and are reported as skipped)
    rebuilt    tmp/buildsrc/REBUILT.EXE at ``header + segment * 16 + offset``

Far pointers are compared on their *offset* halves only: the segment half is a relocation (the
original stores 0x1410 for DGROUP, we store the link segment), so a pointer-only difference is
counted separately rather than as a mismatch.

Usage
    python scripts/compare_data_bytes.py [--list] [--skip-strings]
"""

import io
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

LIST = "--list" in sys.argv
SKIP_STRINGS = "--skip-strings" in sys.argv

ORIG = os.path.join(ROOT, "game", "STRONG.EXE")
OURS = os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.EXE")
MAP = os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.MAP")
DATA = os.path.join(ROOT, "audit", "data.tsv")
SRC = os.path.join(ROOT, "src", "decompiled")

orig = io.open(ORIG, "rb").read()
ours = io.open(OURS, "rb").read()
O_HDR = struct.unpack("<H", orig[8:10])[0] * 16
O_CBLP, O_CP = struct.unpack("<2H", orig[2:6])
O_IMG = (O_CP - 1) * 512 + O_CBLP if O_CBLP else O_CP * 512
O_BASE = 0x1000                      # the original's DOS load base
R_HDR = struct.unpack("<H", ours[8:10])[0] * 16

# publics of the rebuilt image
publics = {}
pat = re.compile(r"^\s*([0-9A-Fa-f]{4}):([0-9A-Fa-f]{4})\s+(?:idle\s+)?(\S+)\s*$")
bss_ranges = []
code_segs = set()
dgroup_seg = None
for line in io.open(MAP, encoding="latin-1", errors="replace"):
    if dgroup_seg is None and "G=DGROUP" in line:
        m = re.match(r"^\s*([0-9A-Fa-f]{4}):", line)
        if m:
            dgroup_seg = int(m.group(1), 16)
    m = pat.match(line.rstrip("\n"))
    if m:
        publics.setdefault(m.group(3).upper().lstrip("_"),
                           (int(m.group(1), 16), int(m.group(2), 16)))
        continue
    #   SEG:OFS  LEN C=BSS S=... G=DGROUP M=FILE.C   (the detailed per-module map)
    m = re.match(r"^\s*([0-9A-Fa-f]{4}):([0-9A-Fa-f]{4})\s+([0-9A-Fa-f]{4,})\s+C=BSS\b", line)
    if m:
        seg = int(m.group(1), 16)
        bss_ranges.append((seg, int(m.group(2), 16), int(m.group(2), 16) + int(m.group(3), 16)))
        continue
    #   SEG:OFS  LEN C=CODE S=...
    m = re.match(r"^\s*([0-9A-Fa-f]{4}):([0-9A-Fa-f]{4})\s+[0-9A-Fa-f]+\s+C=CODE\b", line)
    if m:
        code_segs.add(int(m.group(1), 16))


def is_bss(seg, ofs):
    return any(s == seg and lo <= ofs < hi for s, lo, hi in bss_ranges)


by_addr = {}
for name, (seg, ofs) in publics.items():
    by_addr[(seg, ofs)] = name

# typed data.tsv objects, for containment: a field inside a known object is read from our symbol for
# that object (e.g. `agnt_someptr` at 1726:0017 inside `Agnts`, or `ntt_type` at 195d:26d5 which is
# the last byte of `BuildingTypes`).
data_spans = []
for _r in [l.rstrip("\n").split("\t") for l in io.open(DATA, encoding="utf-8", errors="replace")]:
    if len(_r) < 6 or _r[0] == "address" or ":" not in _r[0]:
        continue
    try:
        _seg = int(_r[0].split(":")[0], 16)
        _ofs = int(_r[0].split(":")[1], 16)
        _len = int(_r[3])
    except ValueError:
        continue
    for _n in [x.strip() for x in _r[4].split(";") if x.strip()]:
        data_spans.append((_seg, _ofs, _ofs + _len, _n))
data_spans.sort()

# DGROUP publics sorted, for containment lookups (a field inside a restored array)
dg_publics = sorted((ofs, name) for (seg, ofs), name in by_addr.items()
                    if seg == dgroup_seg)

# relocations recorded for the original image: the word at (seg, ofs) is patched at load time, so
# its file value differs by construction (1410 -> 2410 for DGROUP).  Mask those words.
relocs = {}
for line in io.open(os.path.join(ROOT, "audit", "fbov_relocs.csv"), encoding="utf-8",
                    errors="replace"):
    f = line.rstrip("\n").split(",")
    if len(f) < 3 or f[0] == "index":
        continue
    try:
        relocs.setdefault(int(f[1], 16), set()).add(int(f[2], 16))
    except ValueError:
        continue


def mask_relocs(seg, ofs, data):
    """Blank the words the original's loader patches, so only real data is compared."""
    out = bytearray(data)
    for r in relocs.get(seg, ()):
        if ofs <= r < ofs + len(out):
            k = r - ofs
            out[k:k + 2] = b"\x00\x00"
    return bytes(out)

# `#define Name (... base + delta)` aliases
alias = {}
for fn in sorted(os.listdir(SRC)):
    if not fn.endswith((".h", ".c")):
        continue
    for line in io.open(os.path.join(SRC, fn), encoding="latin-1", errors="replace"):
        m = re.match(r"\s*#define\s+(\w+)\s+.*?\b(\w+)\s*\+\s*(0x[0-9A-Fa-f]+|\d+)", line)
        if m:
            alias[m.group(1).upper()] = (m.group(2).upper(), int(m.group(3), 0))


def ours_bytes(name, length, want_seg=None, want_ofs=None):
    # Audit names the tree deliberately spells differently, because TLINK folds case and a data
    # object cannot share its name with a function: `MiceSaveArea` (224a:0000, the 289-byte blob) is
    # `MiceSaveAreaVar` here, and `miceSaveArea` is the routine that writes it.
    NAME_ALIAS = {"MICESAVEAREA": "MICESAVEAREAVAR"}
    name = NAME_ALIAS.get(name.upper(), name)
    # DGROUP objects are addressed by offset first: several audit names repeat at different
    # offsets (`s_empty` at 0x273a, 0x611f, 0x78d8), so a name-only lookup picks the wrong one.
    if want_seg == 0x2410 and dgroup_seg is not None:
        s = (dgroup_seg, want_ofs)
        if s in by_addr:
            off = R_HDR + s[0] * 16 + s[1]
            if is_bss(*s):
                return b""
            return ours[off:off + length]
        # containment: a field inside one of our restored arrays
        best = None
        for o, n in dg_publics:
            if o <= want_ofs:
                best = (o, n)
            else:
                break
        if best is not None:
            off = R_HDR + dgroup_seg * 16 + want_ofs
            return ours[off:off + length]
    s = publics.get(name.upper().lstrip("_"))
    if s:
        if is_bss(*s):
            return b""
        if s[0] in code_segs:
            # a same-named *function* (e.g. the audit's `MiceSaveArea` blob vs our
            # `miceSaveArea` routine); the data object is a different thing
            return None
        off = R_HDR + s[0] * 16 + s[1]
        return ours[off:off + length]
    # a field inside a typed data.tsv object: read it out of our symbol for that object
    for oseg, oofs, oend, oname in data_spans:
        if oseg == want_seg and oofs <= want_ofs < oend:
            s = publics.get(oname.upper().lstrip("_"))
            if s:
                if is_bss(*s):
                    return b""
                off = R_HDR + s[0] * 16 + s[1] + (want_ofs - oofs)
                return ours[off:off + length]
            # try the object's other aliases (e.g. `AgntSeg` may be absent while `Agnts` exists)
    a = alias.get(name.upper())
    if a:
        s = publics.get(a[0].lstrip("_"))
        if s:
            if is_bss(*s):
                return b""
            off = R_HDR + s[0] * 16 + s[1] + a[1]
            return ours[off:off + length]
    return None


def pointer_only(a, b):
    """All 4-byte far pointers differ only in their segment halves."""
    if len(a) != len(b) or len(a) % 4 or not a:
        return False
    for i in range(0, len(a), 4):
        if a[i:i + 2] != b[i:i + 2]:
            return False
    return any(a[i:i + 4] != b[i:i + 4] for i in range(0, len(a), 4))


def _ours_dgroup():
    """DGROUP's segment in our link image, from the map's segment table (the _DATA line)."""
    with open(os.path.join("tmp", "buildsrc", "REBUILT.MAP"), errors="replace") as f:
        for line in f:
            m = re.match(r"\s*([0-9A-F]{5})H\s+[0-9A-F]{5}H\s+[0-9A-F]{5}H\s+_DATA\s+DATA", line)
            if m:
                return int(m.group(1), 16) >> 4
    return 0x2410


OURS_DGROUP = _ours_dgroup()


def normalize_segment_words(a, b):
    """Blank segment words that differ only between the original's DOS load base and DGROUP.

    The original's resident image stores DGROUP as segment 0x1410; a source initialiser in our tree
    spells the same pointer as 0x2410.  That is a relocation, not data, and audit/fbov_relocs.csv
    does not list every one (it covers the image's relocation table, not literals the compiler
    folded).  A pointer to a named DGROUP object in our tree is relocated by the linker instead, so
    our image holds DGROUP's link segment there.  Only 0x1410 against one of those two is
    normalised.
    """
    out_a, out_b = bytearray(a), bytearray(b)
    n = min(len(a), len(b))
    for i in range(n - 1):
        wa = a[i] | (a[i + 1] << 8)
        wb = b[i] | (b[i + 1] << 8)
        if wa != wb and wa == 0x1410 and wb in (0x2410, OURS_DGROUP):
            out_a[i:i + 2] = b"\x00\x00"
            out_b[i:i + 2] = b"\x00\x00"
    return bytes(out_a), bytes(out_b)


# C0/CRT-owned objects and the audit's own synthetic markers.  compare_state already excludes the
# former as "startup-owned" (the Turbo C start-up initialises them, not the game), and FBOV_header is a
# marker the audit added rather than game data.
CRT_OWNED = ("__brklvl", "_brklvl", "_exitbuf", "_exitfopen", "_exitopen", "InitStart", "InitEnd",
             "_realcvt", "printfFormatJumpTable", "__setargv", "_heapbase", "__heapbase",
             "_heaptop", "__heaptop", "_stklen", "__stklen", "_osmajor", "_osminor", "_version",
             "_argc", "_argv", "_environ")
SYNTHETIC = ("FBOV_header",)


# VROOMM's own data segment (overlay manager tables, EMS/XMS/vdisk state): AGENTS.md assigns the
# overlay runtime to the toolchain, and unit_table_compare excludes the same segments.
RUNTIME_SEGS = {"225d", "226e", "2272", "2277"}


def is_owned(syms):
    for s in syms.split(";"):
        s = s.strip()
        if s in SYNTHETIC or s.startswith(CRT_OWNED):
            return True
    return False

rows = [l.rstrip("\n").split("\t") for l in io.open(DATA, encoding="utf-8", errors="replace")]
rows = [r for r in rows if len(r) >= 6 and r[0] != "address"]

same = reloc = diff = missing = skipped = owned = 0
owned_list = []
diffs = []
missing_list = []
skipped_list = []

for addr, block, typ, length_s, syms, _default in rows:
    if ":" not in addr:
        continue
    seg, ofs = int(addr.split(":")[0], 16), int(addr.split(":")[1], 16)
    length = int(length_s)
    if addr.split(":")[0].lower() in RUNTIME_SEGS:
        owned += 1
        owned_list.append((addr, syms))
        continue
    if is_owned(syms):
        owned += 1
        owned_list.append((addr, syms))
        continue
    if SKIP_STRINGS and (typ.startswith("char[") or "char[" in typ):
        continue
    if seg < O_BASE or (seg - O_BASE) * 16 + ofs + length > O_IMG:
        skipped += 1
        skipped_list.append((addr, syms))
        continue
    o_off = O_HDR + (seg - O_BASE) * 16 + ofs
    want = orig[o_off:o_off + length]

    # audit rows can alias several names onto one address (`AudioSeg;AudioFileIds`); the object is
    # accounted for when any of them matches.  A row with no symbol name at all (the duplicate
    # "+1 leather armor" at 2410:6249) is still compared, by address.
    best = None            # (rank, name, want_m, got_m)  rank 0 identical, 1 reloc, 2 diff
    for name in (([s.strip() for s in syms.split(";") if s.strip()]) or [""]):
        got = ours_bytes(name, length, seg, ofs)
        if got is None:
            continue
        if got == b"":
            # BSS in our image: the original's bytes are what they are, so compare against zeros
            # rather than skipping - an uninitialised object that the original actually initialises
            # is a real difference.
            got = b"\x00" * length
        want_m = mask_relocs(seg, ofs, want)
        got_m = mask_relocs(seg, ofs, got)
        want_m, got_m = normalize_segment_words(want_m, got_m)
        if got_m == want_m:
            best = (0, name or "?", want_m, got_m)
            break
        if best is None or best[0] > 1:
            if pointer_only(want_m, got_m):
                best = (1, name or "?", want_m, got_m)
            elif best is None or best[0] > 2:
                best = (2, name or "?", want_m, got_m)

    if best is None:
        missing += 1
        missing_list.append((addr, syms, length))
        continue
    rank, name, want_m, got_m = best
    if rank == 0:
        same += 1
    elif rank == 1:
        reloc += 1
    else:
        diff += 1
        n = min(len(want_m), len(got_m))
        first = next((i for i in range(n) if want_m[i] != got_m[i]), 0)
        diffs.append((addr, name, length, first,
                      want_m[first:first + 8],
                      got_m[first:first + 8] if first < len(got_m) else b"<short>"))



total = same + reloc + diff + missing
print("start-up-owned objects (not game data): %d" % owned)
print("data.tsv objects compared: %d   identical %d   relocation-only %d   DIFFERENT %d   no symbol %d   not in the original image %d"
      % (total + skipped, same, reloc, diff, missing, skipped))

if LIST:
    print("\ndiffering objects:")
    for addr, name, length, first, w, g in diffs:
        print("   %s %-34s len=%-5d first diff +0x%X  orig %s  ours %s"
              % (addr, name, length, first, w.hex(" "), g.hex(" ")))
    print("objects with no symbol in the rebuilt image:")
    for addr, name, length in missing_list:
        print("   %s %-34s len=%d" % (addr, name, length))
    print("skipped (not a resident segment of the original):")
    for addr, syms in skipped_list[:20]:
        print("   %s %s" % (addr, syms))

sys.exit(1 if (diff or missing) else 0)
