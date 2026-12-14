#!/usr/bin/env python3
"""Check that the far data segments of the rebuild keep the original's layout.

For every state row of the original that the rebuild's map resolves by name or alias, the
distance (rebuild image offset - original image offset) is printed wherever it changes: a change
means a variable is missing, extra or of another size just before it.

usage: fardata_layout.py REBUILT.MAP [--dgroup]
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stateharn as S


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    with_dgroup = "--dgroup" in sys.argv
    lb = S.Layout("rebuild", None, args[0])
    last_seg, last_delta, bad = None, None, 0
    for r in sorted(S.ROWS, key=lambda r: (r.seg, r.ofs)):
        if r.seg < 0x1400 or r.seg >= 0x2CA0 or (r.seg == S.DG_ORIG and not with_dgroup):
            continue
        o, how = lb.resolve(r)
        if o is None or how.startswith("base+") or how == "addr-tag":
            continue
        delta = o - ((r.seg - 0x1000) * 16 + r.ofs)
        if last_delta is not None and delta != last_delta:
            print("%04x:%04x %-28s shifts by %+d (%s)" % (r.seg, r.ofs, r.name, delta - last_delta, how))
            bad += 1
        last_seg, last_delta = r.seg, delta
    print("%d layout shifts" % bad)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
