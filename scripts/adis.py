#!/usr/bin/env python3
"""Annotated disassembly of a function in the original STRONG.EXE.

usage: python scripts/adis.py <name | seg:off> [end_off]

Resolves far calls (relocated CRT/resident/overlay-stub targets), near calls inside the
same segment, and DGROUP memory operands ([0xNNNN] with DS) to the symbol names recorded
in audit/symbols.tsv / audit/functions.tsv.  The function end defaults to the size in
audit/functions.tsv.
"""
import csv, io, os, re, struct, sys
import capstone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = open(os.path.join(ROOT, "game", "STRONG.EXE"), "rb").read()
IMG = struct.unpack("<H", EXE[8:10])[0] * 16
DGROUP = 0x2410

funcs = {}      # (seg, off) -> (name, size)
byname = {}
for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "functions.tsv")), delimiter="\t"):
    parts = r["address"].split(":")
    if len(parts) != 2:
        continue
    try:
        k = (int(parts[0], 16), int(parts[1], 16))
    except ValueError:
        continue
    funcs[k] = (r["name"], int(r["size"] or 0))
    byname.setdefault(r["name"], k)

lin_sym = {}
for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "symbols.tsv")), delimiter="\t"):
    a = r["address"]
    if a.count(":") != 1:
        continue
    s, o = a.split(":")
    try:
        lin = int(s, 16) * 16 + int(o, 16)
    except ValueError:
        continue
    n = r["name"]
    if lin not in lin_sym or ("+" in lin_sym[lin] and "+" not in n) or lin_sym[lin] in ("DATASEG", "DGROUP"):
        lin_sym[lin] = n

# MZ relocations: image offsets of segment words
NREL = struct.unpack("<H", EXE[6:8])[0]
RELOFS = struct.unpack("<H", EXE[0x18:0x1a])[0]
RELOC = set()
for _i in range(NREL):
    _o, _s = struct.unpack("<HH", EXE[RELOFS + 4 * _i: RELOFS + 4 * _i + 4])
    RELOC.add(_s * 16 + _o)

OVFIX = {}
for _r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "fbov_fixups.csv"))):
    OVFIX[(int(_r["code_seg"], 16), int(_r["site_ofs"], 16))] = int(_r["target_seg"], 16)

def segsym(seg, off):
    lin = seg * 16 + off
    if lin in lin_sym:
        return lin_sym[lin]
    for d in range(1, 64):
        if lin - d in lin_sym and "+" not in lin_sym[lin - d]:
            return "%s+%d" % (lin_sym[lin - d], d)
    return None

# overlay stub -> target names (from ovr_stubs.c comments)
stub = {}
for line in io.open(os.path.join(ROOT, "src", "decompiled", "ovr_stubs.c"), encoding="latin-1"):
    m = re.match(r"/\* ([0-9a-f]{4}):([0-9a-f]{4}) -> (\w+) \*/", line)
    if m:
        stub[(int(m.group(1), 16), int(m.group(2), 16))] = m.group(3)

def dsym(off):
    lin = DGROUP * 16 + off
    if lin in lin_sym:
        return lin_sym[lin]
    for d in range(1, 64):
        if lin - d in lin_sym:
            return "%s+%d" % (lin_sym[lin - d], d)
    return None

def fname(seg, off):
    if (seg, off) in stub:
        return stub[(seg, off)] + " (ovr)"
    if (seg, off) in funcs:
        return funcs[(seg, off)][0]
    n = lin_sym.get(seg * 16 + off)
    return n

def main():
    a = sys.argv[1]
    if ":" in a:
        s, o = a.split(":"); seg, off = int(s, 16), int(o, 16)
    else:
        seg, off = byname[a]
    size = funcs.get((seg, off), ("", 0x100))[1] or 0x100
    end = int(sys.argv[2], 16) if len(sys.argv) > 2 else off + size
    lin = (seg - 0x1000) * 16
    code = EXE[IMG + lin + off: IMG + lin + end]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    print("; %04x:%04x %s" % (seg, off, funcs.get((seg, off), ("?",))[0]))
    regseg = {}
    for i in md.disasm(code, off):
        note = ""
        base = lin + i.address
        rel = [k for k in range(i.size) if base + k in RELOC]
        ovt = [OVFIX[(seg, i.address + k)] for k in range(i.size) if (seg, i.address + k) in OVFIX]
        ops = i.op_str
        if i.mnemonic == "lcall" and ovt:
            m = re.match(r"(0x[0-9a-f]+|\d+), (0x[0-9a-f]+|\d+)", ops)
            if m:
                nm = fname(ovt[0], int(m.group(2), 0))
                print("%04x  %-6s %-30s; %s" % (i.address, i.mnemonic, ops, nm or "%04x:%s" % (ovt[0], m.group(2))))
                continue
        if (rel or ovt) and i.mnemonic in ("mov", "push") and re.search(r"0x[0-9a-f]+$|\d+$", ops):
            v = ovt[0] if ovt else int(ops.split()[-1], 16) + 0x1000
            note += " seg %04x" % v
            if i.mnemonic == "mov":
                regseg[ops.split(",")[0]] = v
        if i.mnemonic == "mov" and ops.startswith("es, "):
            r = ops[4:]
            if r in regseg:
                regseg["es"] = regseg[r]
            else:
                regseg.pop("es", None)
        elif i.mnemonic == "les":
            regseg.pop("es", None)
        if "es:[" in ops and "es" in regseg:
            m = re.search(r"es:\[[^\]]*?(0x[0-9a-f]+)\]", ops)
            d = int(m.group(1), 16) if m else 0
            n = segsym(regseg["es"], d)
            if n:
                note += " " + n
        if i.mnemonic == "lcall":
            m = re.match(r"(0x[0-9a-f]+|\d+), (0x[0-9a-f]+|\d+)", i.op_str)
            if m:
                ts = int(m.group(1), 0) + 0x1000; to = int(m.group(2), 0)
                note = fname(ts, to) or "%04x:%04x" % (ts, to)
        elif i.mnemonic in ("call", "jmp") and re.match(r"^0x[0-9a-f]+$", i.op_str) and i.mnemonic == "call":
            note = fname(seg, int(i.op_str, 16)) or ""
        for m in re.finditer(r"(?<![es]s:)\[(0x[0-9a-f]+)\]", i.op_str):
            if "ss:" in i.op_str or "cs:" in i.op_str or "es:" in i.op_str:
                break
            n = dsym(int(m.group(1), 16))
            if n:
                note += " " + n
        for m in re.finditer(r"\[(bx|si|di|bx \+ si|bx \+ di)? ?\+ (0x[0-9a-f]+)\]", i.op_str):
            if "es:" in i.op_str or "ss:" in i.op_str:
                break
            v = int(m.group(2), 16)
            if v >= 0x100:
                n = dsym(v)
                if n:
                    note += " " + n
        if i.mnemonic in ("mov", "push") and re.search(r", 0x[0-9a-f]{3,4}$|^0x[0-9a-f]{3,4}$", i.op_str):
            v = int(i.op_str.split()[-1], 16)
            n = dsym(v)
            if n and v > 0x100:
                note += " (=&%s?)" % n
        print("%04x  %-6s %-30s%s" % (i.address, i.mnemonic, i.op_str, ("; " + note.strip()) if note.strip() else ""))

main()
