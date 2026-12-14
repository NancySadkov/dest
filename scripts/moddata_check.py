#!/usr/bin/env python3
"""Check each module's own initialised data (string literals, local-array initialisers, statics)
against the original image.

The original compiler put every module's literals into DGROUP in source order, so a rebuilt
module's _DATA segment must be found byte for byte as one run of the original DGROUP.  The run is
followed greedily (globals that live in st_globals*.c split it into several runs); bytes that
cannot be found in the original at all are reported.

usage: moddata_check.py [OBJ ...]      (default: the game modules in tmp/buildsrc)
"""
import collections, glob, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fncmp

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DG = 0x1410            # DGROUP paragraph in the original load image
DG_INIT = 0x8700       # initialised part
WINDOW = 0x1000        # how far apart the pieces of one module's data may lie


def orig_dgroup():
    d = open(os.path.join(ROOT, "game", "STRONG.EXE"), "rb").read()
    hdr = struct.unpack("<H", d[8:10])[0] * 16
    return d[hdr + DG * 16: hdr + DG * 16 + DG_INIT]


def check(path, dg, verbose=True):
    data, segnames, pubs, fix = fncmp.parse_obj(path)
    idx = [i for i, n in segnames.items() if n == "_DATA"]
    if not idx or not data.get(idx[0]):
        return None
    seg = bytes(data[idx[0]])
    masked = set()
    for off in fix.get(idx[0], {}):
        masked.update(range(off, off + 4))
    # Greedy placement: follow the current run of the original while it matches; where it stops,
    # look the next bytes up again (the nearest occurrence wins).  Bytes that occur nowhere in the
    # original DGROUP at that point are the findings.
    votes = collections.Counter()
    for o in range(0, len(seg) - 8, 2):
        if not any(x in masked for x in range(o, o + 8)) and len(set(seg[o:o + 8])) >= 3:
            q = dg.find(seg[o:o + 8])
            while q >= 0:
                votes[q - o] += 1
                q = dg.find(seg[o:o + 8], q + 1)
    anchor = votes.most_common(1)[0][0] if votes else None
    placed = []                    # (module offset, original offset, length)
    unplaced = []
    o, delta = 0, None
    n = len(seg)
    while o < n:
        if o in masked:
            o += 1
            continue
        if delta is not None and 0 <= delta + o < len(dg) and dg[delta + o] == seg[o]:
            placed[-1][2] += 1
            o += 1
            continue
        found = None
        for ln in (12, 8, 6, 4, 3):
            e = o + ln
            if e > n or any(b in masked for b in range(o, e)):
                continue
            chunk = seg[o:e]
            cands = []
            q = dg.find(chunk)
            while q >= 0:
                cands.append(q - o)
                q = dg.find(chunk, q + 1)
            if anchor is not None:             # the module's data lies within one small area
                cands = [d for d in cands if abs(d - anchor) <= WINDOW]
            if cands:
                found = min(cands, key=lambda d: abs(d - (delta if delta is not None else d)))
                break
        if found is None:
            if unplaced and o - unplaced[-1][1] <= 2:
                unplaced[-1][1] = o
            else:
                unplaced.append([o, o])
            o += 1
            continue
        delta = found
        placed.append([o, delta + o, 0])
    if not placed and n <= 8 and dg.find(seg) >= 0:          # too short to anchor: any occurrence
        placed, unplaced = [[0, dg.find(seg), n]], []
    first = placed[0][1] - placed[0][0] if placed else None
    return (n, first, [(a, b, seg[max(0, a - 6):b + 7]) for a, b in unplaced], placed)


def main():
    objs = [a for a in sys.argv[1:] if a != "-v"] or sorted(glob.glob(os.path.join(ROOT, "tmp", "buildsrc", "*.OBJ")))
    dg = orig_dgroup()
    total = 0
    for p in objs:
        name = os.path.basename(p)
        if name.upper().startswith(("GLOB", "CRTL", "OVL", "NOOVL")):
            continue
        r = check(p, dg)
        if r is None:
            continue
        size, delta, runs, placed = r
        if delta is None:
            print("%-12s %5d bytes: NOT FOUND in the original DGROUP" % (name, size))
            total += 1
            continue
        print("%-12s %5d bytes, first at 2410:%04x, %d runs of the original  %s" % (
              name, size, delta, len(placed), "ok" if not runs else "%d UNPLACED" % len(runs)))
        if "-v" in sys.argv:
            for a, q, ln in placed:
                print("      +%04x..%04x = 2410:%04x" % (a, a + ln - 1, q))
        for a, b, ctx in runs[:12]:
            print("    +%04x..%04x not in the original here; context %r" % (a, b, ctx))
        total += len(runs)
    print("%d unplaced runs" % total)
    return 1 if total else 0


if __name__ == "__main__":
    sys.exit(main())
