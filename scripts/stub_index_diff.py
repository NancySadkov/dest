"""Compare which STRONG.DAT record every far pointer global refers to, original vs rebuild.

usage: stub_index_diff.py MEM_ORIG MEM_REBUILT REBUILT.MAP
Both memory images are harness dumps (linear 0..640K) taken at the same point of the game.
"""
import re, struct, sys, csv, io, os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOAD = 0x823
REC = 0x15

def fp(m, lin):
    o, s = struct.unpack("<HH", m[lin:lin + 4])
    return s * 16 + o

def orig_syms():
    out = {}
    for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "symbols.tsv")), delimiter="\t"):
        a, n = r["address"], r["name"]
        if a.count(":") != 1 or re.search(r"[.\[+ ]", n):
            continue
        try:
            s, o = (int(x, 16) for x in a.split(":"))
        except ValueError:
            continue
        if s == 0x2000:
            s, o = 0x2410, o - 0x4100
        if s < 0x1000:
            continue
        out[(s - 0x1000 + LOAD) * 16 + o] = n.lower()
    ap = os.path.join(ROOT, "audit", "aliases.tsv")
    for line in io.open(ap):
        p = line.split()
        if len(p) >= 2 and not line.startswith("#") and len(p) == 2:
            s, o = (int(x, 16) for x in p[1].split(":"))
            out[(s - 0x1000 + LOAD) * 16 + o] = p[0].lower()
    return out

def map_syms(path):
    out = {}
    for line in io.open(path, encoding="latin-1"):
        m = re.match(r"^\s*([0-9A-F]{4}):([0-9A-F]{4})\s+(?:idle\s+)?_(\w+)\s*$", line)
        if m:
            out[(int(m.group(1), 16) + LOAD) * 16 + int(m.group(2), 16)] = m.group(3).lower()
    return out

def scan(m, syms, base, lo, hi):
    """{(symbol, delta): record index} for every far pointer into the record table."""
    addrs = sorted(syms)
    import bisect
    res = {}
    count = 4000
    for lin in range(lo, hi - 3):
        p = fp(m, lin)
        d = p - base
        if 0 <= d < count * REC and d % REC == 0 and struct.unpack("<H", m[lin + 2:lin + 4])[0] != 0:
            i = bisect.bisect_right(addrs, lin) - 1
            if i < 0:
                continue
            res[(syms[addrs[i]], lin - addrs[i])] = d // REC
    return res

def main():
    a = open(sys.argv[1], "rb").read()
    b = open(sys.argv[2], "rb").read()
    sa, sb = orig_syms(), map_syms(sys.argv[3])
    na = {v: k for k, v in sa.items()}
    nb = {v: k for k, v in sb.items()}
    base_a = fp(a, na["stshctptr"])
    base_b = fp(b, nb["stshctptr"])
    ra = scan(a, sa, base_a, LOAD * 16, base_a)
    rb = scan(b, sb, base_b, LOAD * 16, base_b)
    both = sorted((ra[k], k) for k in ra if k in rb)
    print("pointers: orig %d, rebuild %d, common %d" % (len(ra), len(rb), len(both)))
    last = None
    for ia, k in both:
        d = rb[k] - ia
        if d != last:
            print("  orig idx %4d  rebuild %4d  (shift %+d)  %s+%d" % (ia, rb[k], d, k[0], k[1]))
            last = d
    only_a = sorted((ra[k], k) for k in ra if k not in rb)
    only_b = sorted((rb[k], k) for k in rb if k not in ra)
    print("only in orig: %d  e.g. %s" % (len(only_a), only_a[:8]))
    print("only in rebuild: %d  e.g. %s" % (len(only_b), only_b[:8]))

main()
