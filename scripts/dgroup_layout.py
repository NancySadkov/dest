#!/usr/bin/env python3
"""Per-symbol DGROUP layout audit of the globals files against the original image.

Compiles one or more st_globals*.c files alone (fncmp.compile_module, own staging dir), then for
every public of the OBJ's _DATA/_BSS segments finds the original DGROUP offset of the same object
(audit/aliases.tsv, audit/symbols.tsv `2410:xxxx` and `2000:yyyy` = 2410:(yyyy-0x4100), or a
`_2410_xxxx` / `dgroupString(s)_XXXX` name suffix) and reports, in our emission order:

  * runs: maximal stretches of consecutive symbols whose (our - original) offset delta is constant;
    a new run starts wherever a gap was lost/invented, an object has the wrong size, or objects
    are out of the original's order;
  * size mismatches: our size (to our next public) vs the original's (to the next original
    symbol, or to the next symbol we define if that comes first in the original);
  * byte mismatches against audit/dgroup_2410.bin (initialised part, offsets < 0x8900) for every
    symbol, and nonzero bytes for BSS symbols (offsets >= 0x8934).

Usage: python scripts/dgroup_layout.py [st_globals4 st_globals5 ...] [--keep] [--verbose]
       --keep reuses the last OBJ in tmp/fncmp/<module>.
       python scripts/dgroup_layout.py --align st_globals5 recordUpdateTick 8934 949a
       lists the original's symbols beside ours (placed relative to the anchor) over a range.
"""
import csv
import glob
import io
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "scripts"))
sys.argv, _args = sys.argv[:1], sys.argv[1:]
import fncmp  # noqa: E402

IMG = open(os.path.join(ROOT, "audit", "dgroup_2410.bin"), "rb").read()
DATA_END = 0x8900          # end of the original's initialised _DATA (C0's tail data after it)
BSS_START = 0x8934         # 2000:ca34


def _orig_symbols():
    """name(upper, no leading _) -> original DGROUP offset; and the sorted list of all starts."""
    byname = {}
    starts = set()
    for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "symbols.tsv"), encoding="utf-8"),
                            delimiter="\t"):
        a, blk, n = r["address"], r["block"], r["name"]
        if a.count(":") != 1:
            continue
        s, o = a.split(":")
        try:
            s, o = int(s, 16), int(o, 16)
        except ValueError:
            continue
        if blk == "2410_DATA_DGROUP" and s == 0x2410:
            off = o
        elif blk == "2000_BSS" and s == 0x2000:
            off = o - 0x4100
        else:
            continue
        if "+" in n or "[" in n:
            continue
        if n in ("DATASEG", "DGROUP", "_DATA"):
            continue
        starts.add(off)
        byname.setdefault(n.lstrip("_"), off)
        byname.setdefault(n.upper().lstrip("_"), off)
    for line in io.open(os.path.join(ROOT, "audit", "aliases.tsv"), encoding="utf-8"):
        p = line.split()
        if len(p) < 2 or line.startswith("#") or ":" not in p[1]:
            continue
        s, o = p[1].split(":")
        s, o = int(s, 16), int(o, 16)
        if s == 0x2410:
            off = o
        elif s == 0x2000:
            off = o - 0x4100
        else:
            continue
        byname[p[0].lstrip("_")] = off
        byname.setdefault(p[0].upper().lstrip("_"), off)
        starts.add(off)
    return byname, sorted(starts)


BYNAME, STARTS = _orig_symbols()
# generated names carry the original offset: `<text>_2410_XXXX`, `dgroupString(s)_XXXX`, and the
# explicit gap fillers `pad_XXXX`
SUFFIX = re.compile(r"(?:_2410_|^DGROUPSTRINGS?_|^PAD_)([0-9A-F]{3,4})$")
# blobs named after the symbol that follows them rather than their own start
# (doc/integration_todo.md); keyed by our name
MISNAMED = {"DGROUPSTRINGS_7144": 0x6E77, "DGROUPSTRINGS_74AC": 0x7175,
            "DGROUPSTRINGS_78E0": 0x74B8, "DGROUPSTRINGS_7AF9": 0x78E8,
            "DGROUPSTRINGS_7FB5": 0x7DCA, "DGROUPSTRINGS_80F0": 0x806A}

# Original offsets where a new run legitimately starts in our objects: the data in between
# belongs to the C runtime / overlay manager, which the compiler's libraries supply.
EXPECTED_BREAKS = {
    0x88BD: "0x8512..0x88bd is the VROOMM/C runtime's initialised data",
    0x8934: "0x88f6..0x8934 is C0's data (argc/argv/brk); BSS starts at 0x8934",
}


def _foreign_names():
    """names the original defines outside DGROUP (code-segment tables, overlay header)"""
    out = set()
    for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "symbols.tsv"), encoding="utf-8"),
                            delimiter="\t"):
        if r["block"] not in ("2410_DATA_DGROUP", "2000_BSS"):
            out.add(r["name"])
    return out


FOREIGN = _foreign_names()


def orig_offset(name):
    if name.lstrip("_") in BYNAME:         # exact case first: BlitFrame vs blitFrame
        return BYNAME[name.lstrip("_")]
    k = name.upper().lstrip("_")
    if k in MISNAMED:
        return MISNAMED[k]
    if k in BYNAME:
        return BYNAME[k]
    m = SUFFIX.search(k)
    if m:
        return int(m.group(1), 16)
    return None


def analyse(module, keep=False, verbose=False):
    if keep and glob.glob(os.path.join(ROOT, "tmp", "fncmp", module, "*.OBJ")):
        obj = glob.glob(os.path.join(ROOT, "tmp", "fncmp", module, "*.OBJ"))[0]
    else:
        obj, _ = fncmp.compile_module(module)
    data, segn, pubs, fix = fncmp.parse_obj(obj)
    print("=" * 78)
    print("%s  (%s)" % (module, os.path.relpath(obj, ROOT)))
    counts = dict(runs=0, size=0, bytes=0, unmapped=0, syms=0, explained=0)
    for seg, sname in sorted(segn.items()):
        if sname not in ("_DATA", "_BSS"):
            continue
        buf = data.get(seg, bytearray())
        segfix = fix.get(seg, {})
        # bytes patched by fixups (pointers): not comparable as raw bytes
        skip = set()
        for fo, f in segfix.items():
            skip.update(range(fo, fo + {0: 1, 1: 2, 2: 2, 3: 4, 5: 2, 9: 2, 11: 6, 13: 4}.get(f[0], 2)))
        syms = sorted((o, n) for n, (s, o) in pubs.items() if s == seg)
        if not syms:
            continue
        print("-- segment %s: %d publics, %d bytes" % (sname, len(syms), len(buf)))
        ours_orig = set(orig_offset(n) for _, n in syms)
        run_delta = None
        run_start = None
        for i, (off, name) in enumerate(syms):
            counts["syms"] += 1
            our_size = (syms[i + 1][0] if i + 1 < len(syms) else len(buf)) - off
            oo = orig_offset(name)
            if sname == "_BSS":
                # uninitialised: emitted after all of _DATA, so not part of the recreated layout
                print("   %04x %-40s size %5d  extra (uninitialised, _BSS)" % (off, name, our_size))
                continue
            if name.lstrip("_") in FOREIGN and name.lstrip("_") not in BYNAME:
                counts["explained"] += 1
                print("   %04x %-40s size %5d  FOREIGN: not DGROUP data in the original" % (
                    off, name, our_size))
                continue
            if oo is None:
                counts["unmapped"] += 1
                if run_delta is None:
                    print("   %04x %-40s size %5d  ?? no original offset" % (off, name, our_size))
                    continue
                oo = off - run_delta       # unnamed in the original: assume it continues the run
                if verbose:
                    print("   %04x %-40s (inferred orig %04x)" % (off, name, oo))
            # original size: to the next original start that is either one we define, or any
            j = next((x for x in STARTS if x > oo), None)
            k = min((x for x in ours_orig if x is not None and x > oo), default=None)
            nxt_any = j
            orig_size_def = (k - oo) if k is not None else None
            orig_size_any = (j - oo) if j is not None else None
            delta = off - oo
            notes = []
            if delta != run_delta:
                why = EXPECTED_BREAKS.get(oo)
                if why and run_delta is not None:
                    counts["explained"] += 1
                    notes.append("expected run break (%s)" % why)
                else:
                    counts["runs"] += 1
                    notes.append("RUN delta %+d (%s)" % (delta, "start" if run_delta is None
                                                         else "%+d" % (delta - run_delta)))
                run_delta = delta
            # the size check: next symbol of ours (in our order) should sit where the original
            # next-defined symbol sits
            nxt_name = syms[i + 1][1] if i + 1 < len(syms) else None
            nxt_oo = orig_offset(nxt_name) if nxt_name else None
            if nxt_name and nxt_oo is None:
                nxt_oo = oo + our_size     # unnamed next symbol: checked through the run delta
            if nxt_oo is not None and nxt_oo - oo != our_size and nxt_oo in EXPECTED_BREAKS:
                pass                       # reported at the break
            elif nxt_oo is not None and nxt_oo - oo != our_size:
                counts["size"] += 1
                notes.append("SIZE ours %d, original next-ours %s at +%d (next any +%s)" % (
                    our_size, nxt_name, nxt_oo - oo, orig_size_any))
            # byte comparison
            mism = []
            for b in range(our_size):
                o = oo + b
                if off + b in skip:
                    continue
                ours_b = buf[off + b] if off + b < len(buf) else 0
                if o < DATA_END:
                    ref = IMG[o]
                elif o >= BSS_START:
                    ref = 0
                else:
                    ref = None
                if ref is not None and ours_b != ref:
                    mism.append(b)
            if mism:
                counts["bytes"] += 1
                notes.append("BYTES %d differ (first at +%d)" % (len(mism), mism[0]))
            if notes or verbose:
                print("   %04x %-40s orig %04x size %5d  %s" % (off, name, oo, our_size,
                                                             "; ".join(notes)))
    print("summary %s: %d symbols, %d runs, %d size mismatches, %d byte mismatches, %d unmapped "
          "(inferred from their run), %d explained" % (
              module, counts["syms"], counts["runs"], counts["size"], counts["bytes"],
              counts["unmapped"], counts["explained"]))
    return counts


def align(module, anchor, lo, hi):
    """Side-by-side listing of the original's symbols and ours over [lo, hi), with our symbols
    placed relative to `anchor` (a symbol name present in both)."""
    obj = glob.glob(os.path.join(ROOT, "tmp", "fncmp", module, "*.OBJ"))[0]
    data, segn, pubs, fix = fncmp.parse_obj(obj)
    seg, base = pubs["_" + anchor]
    shift = orig_offset(anchor) - base
    syms = sorted((o, n) for n, (s, o) in pubs.items() if s == seg)
    ours = {}
    for i, (o, n) in enumerate(syms):
        sz = (syms[i + 1][0] if i + 1 < len(syms) else len(data[seg])) - o
        if lo <= o + shift < hi:
            ours[o + shift] = (n, sz, orig_offset(n))
    orig = {}
    for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "symbols.tsv"), encoding="utf-8"),
                            delimiter="\t"):
        a, blk, n = r["address"], r["block"], r["name"]
        if blk == "2410_DATA_DGROUP" and a.startswith("2410:"):
            off = int(a[5:], 16)
        elif blk == "2000_BSS" and a.startswith("2000:"):
            off = int(a[5:], 16) - 0x4100
        else:
            continue
        if lo <= off < hi and n not in ("DATASEG", "DGROUP", "_DATA"):
            orig.setdefault(off, n)
    for k in sorted(set(orig) | set(ours)):
        u = ours.get(k)
        us = ""
        if u:
            us = "%-30s size %-5d %s" % (u[0], u[1], "" if u[2] == k else "(unnamed)"
                                         if u[2] is None else "MISPLACED (orig %04x)" % u[2])
        print("%04x  %-30s | %s" % (k, orig.get(k, ""), us))


def main():
    if "--align" in _args:
        i = _args.index("--align")
        module, anchor, lo, hi = _args[i + 1], _args[i + 2], int(_args[i + 3], 16), int(_args[i + 4], 16)
        align(module, anchor, lo, hi)
        return
    keep = "--keep" in _args
    verbose = "--verbose" in _args
    mods = [a for a in _args if not a.startswith("--")] or ["st_globals4", "st_globals5"]
    for m in mods:
        analyse(m, keep, verbose)


if __name__ == "__main__":
    main()
