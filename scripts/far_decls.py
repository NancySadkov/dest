#!/usr/bin/env python3
"""List DGROUP variables the original addresses through an explicit segment load
(mov ax,DGROUP / mov es,ax / es:[ofs]) - i.e. variables its headers declared `far`.

usage: python scripts/far_decls.py > audit/far_globals.tsv
"""
import os, sys, re, struct, csv, io
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fncmp as F
import capstone
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
hits = {}
for mod, lst in F.INDEX.items():
    for name, seg, off, size in lst:
        lin = (seg - 0x1000) * 16
        code = F.EXE[F.IMG + lin + off: F.IMG + lin + off + size]
        regseg = {}
        for a, sz, mn, ops in md.disasm_lite(code, off):
            segv = None
            for j in range(sz):
                if lin + a + j in F.RELOC:
                    segv = struct.unpack("<H", code[a - off + j:a - off + j + 2])[0] + 0x1000
                elif (seg, a + j) in F.OVFIX:
                    segv = F.OVFIX[(seg, a + j)]
            if mn == "mov" and segv is not None and "," in ops:
                regseg[ops.split(",")[0]] = segv
                continue
            if mn == "mov" and ops.startswith("es, "):
                r = ops[4:]
                if r in regseg:
                    regseg["es"] = regseg[r]
                else:
                    regseg.pop("es", None)
                continue
            if mn in ("les", "pop") and ops.startswith("es") or (mn == "les"):
                regseg.pop("es", None)
            if "es:[" in ops and regseg.get("es") == F.DGROUP:
                m = re.search(r"es:\[([^\]]*)\]", ops)
                inner = m.group(1)
                d = re.findall(r"0x[0-9a-f]+", inner)
                if "bp" in inner:
                    continue
                v = int(d[-1], 16) if d else 0
                n, delta = F.dsym(v)
                if n:
                    hits.setdefault(n, set()).add(mod)
for n in sorted(hits):
    print("%s\t%s" % (n, ",".join(sorted(hits[n]))))
