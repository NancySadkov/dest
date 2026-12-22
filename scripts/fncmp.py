#!/usr/bin/env python3
"""Compare recompiled functions against the original STRONG.EXE, instruction by instruction.

The original was built with Borland C++ 3.0 (-ml).  A faithful C rewrite compiled with the
same compiler reproduces the original instruction stream almost exactly, so this is the
per-function equivalence oracle used while rewriting src/decompiled:

  python scripts/fncmp.py stash                 # every function of a module
  python scripts/fncmp.py stash fmReadIntoHimem # one function, with a diff
  python scripts/fncmp.py stash --keep          # reuse the last compile
  python scripts/fncmp.py --all                       # whole tree summary (slow)

Normalisation:
  * far calls (`lcall`, `push cs; call near`, `nop; push cs; call near`) become `fcall NAME`;
  * jump targets become instruction indices relative to the function start;
  * relocated operands (fixups in the OBJ, MZ/VROOMM relocations or DGROUP offsets in the
    original) become symbolic: `&NAME` for an offset, `SEG` for a segment;
  * symbols are compared by name after stripping the leading underscore.

The result per function is `match` (identical normalised streams), or a similarity ratio and,
with a function name, a unified diff.  Symbol-name disagreements are listed separately.
"""
import csv
import collections
import difflib
import io
import os
import re
import shutil
import struct
import subprocess
import sys

import capstone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src", "decompiled")
BUILDSRC = os.path.join(ROOT, "tmp", "buildsrc")
TC = os.path.join(ROOT, "tools", "BC30")
CFLAGS = os.environ.get("TCFLAGS") or "-ml -1 -G -O -d -c -w- -a- -I. -ID:\\INCLUDE"
# modules the original compiled differently (ovc31 was optimised for size: pop cx cleanups)
# Per-module options go in the source as `#pragma option` (see config.c).
MODULE_CFLAGS = {}

EXE = open(os.path.join(ROOT, "game", "STRONG.EXE"), "rb").read()
IMG = struct.unpack("<H", EXE[8:10])[0] * 16
DGROUP = 0x2410

MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
MD.detail = False


# ---------------------------------------------------------------- original-side symbol tables
def _load_tables():
    funcs = {}
    for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "functions.tsv")), delimiter="\t"):
        p = r["address"].split(":")
        if len(p) != 2:
            continue
        try:
            k = (int(p[0], 16), int(p[1], 16))
        except ValueError:
            continue
        funcs[k] = (r["name"], int(r["size"] or 0))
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
        cur = lin_sym.get(lin)
        if cur is None or ("+" in cur and "+" not in n) or cur in ("DATASEG", "DGROUP", "_DATA"):
            lin_sym[lin] = n
    stub = {}
    for line in io.open(os.path.join(SRC, "ovr_stubs.c"), encoding="latin-1"):
        m = re.match(r"/\* ([0-9a-f]{4}):([0-9a-f]{4}) -> (\w+) \*/", line)
        if m:
            stub[(int(m.group(1), 16), int(m.group(2), 16))] = m.group(3)
    index = {}
    for r in csv.DictReader(io.open(os.path.join(SRC, "index.tsv")), delimiter="\t"):
        s, o = r["address"].split(":")
        index.setdefault(r["module"], []).append((r["name"], int(s, 16), int(o, 16), int(r["size"])))
    ovfix = {}
    for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "fbov_fixups.csv"))):
        ovfix[(int(r["code_seg"], 16), int(r["site_ofs"], 16))] = int(r["target_seg"], 16)
    nrel = struct.unpack("<H", EXE[6:8])[0]
    relofs = struct.unpack("<H", EXE[0x18:0x1a])[0]
    reloc = set()
    for i in range(nrel):
        o, s = struct.unpack("<HH", EXE[relofs + 4 * i: relofs + 4 * i + 4])
        reloc.add(s * 16 + o)
    # functions.tsv/index.tsv sizes are Ghidra's and are sometimes truncated (a function whose
    # body Ghidra split stops at the first piece).  A function extends to the next known
    # function start in its segment, so use that whenever it is larger.
    # ...except where data follows the function in the code segment: there the listed size holds.
    #   55fe:30f8..344f (after bldrec_applyBuildBonus) is a table of in-segment offsets
    data_follows = {(0x55fe, 0x2f90)}
    starts = {}
    for (s_, o_) in list(funcs) + [(e[1], e[2]) for v in index.values() for e in v]:
        starts.setdefault(s_, set()).add(o_)
    starts = {k: sorted(v) for k, v in starts.items()}
    for mod, ents in index.items():
        fixed = []
        for (n_, s_, o_, z_) in ents:
            nxt = [x for x in starts.get(s_, ()) if x > o_]
            if nxt and nxt[0] - o_ > z_ and (s_, o_) not in data_follows:
                z_ = nxt[0] - o_
            fixed.append((n_, s_, o_, z_))
        index[mod] = fixed
    return funcs, lin_sym, stub, index, ovfix, reloc


FUNCS, LINSYM, STUB, INDEX, OVFIX, RELOC = _load_tables()
DGIMG = open(os.path.join(ROOT, "audit", "dgroup_2410.bin"), "rb").read()


def _load_addr():
    """symbol name -> offset the original uses to address it (DGROUP- or own-segment-relative)"""
    addr = {}
    for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "symbols.tsv")), delimiter="\t"):
        a = r["address"]
        if a.count(":") != 1 or "+" in r["name"] or "[" in r["name"]:
            continue
        try:
            sg, of = int(a.split(":")[0], 16), int(a.split(":")[1], 16)
        except ValueError:
            continue
        lin = sg * 16 + of
        if DGROUP * 16 <= lin < DGROUP * 16 + 0x10000:
            addr.setdefault(r["name"], lin - DGROUP * 16)
        else:
            addr.setdefault(r["name"], of)
    ap = os.path.join(ROOT, "audit", "aliases.tsv")
    if os.path.exists(ap):
        for line in io.open(ap):
            p = line.split()
            if len(p) >= 2 and not line.startswith("#"):
                sg, of = p[1].split(":")
                sg, of = int(sg, 16), int(of, 16)
                lin = sg * 16 + of
                if DGROUP * 16 <= lin < DGROUP * 16 + 0x10000:
                    addr[p[0]] = lin - DGROUP * 16
                else:
                    addr[p[0]] = of
                FUNC_ALIAS[p[0]] = p[2] if len(p) > 2 else p[0]
    return addr


FUNC_ALIAS = {}
ADDR = _load_addr()


_SHOWN = {}


def shown(name):
    """Both sides compare by the original's function names; display our current name instead."""
    if name is None:
        return None
    rev = _SHOWN.get(len(FUNC_ALIAS))
    if rev is None:
        rev = {}
        for new, old in FUNC_ALIAS.items():
            if old != new:
                rev.setdefault(old, new)
        _SHOWN.clear()
        _SHOWN[len(FUNC_ALIAS)] = rev
    base = name[4:] if name.startswith("ovr_") else name
    return rev.get(name) or rev.get(base) or name


def canon(name):
    if name is None:
        return None
    name = re.sub(r"\+\d+$", "", name)
    name = name.lstrip("_")
    name = re.sub(r"^F_(?=[LNP])", "", name).replace("@", "_at_")
    return name


def dsym(off, seg=DGROUP):
    lin = seg * 16 + off
    if lin in LINSYM:
        return LINSYM[lin], 0
    for d in range(1, 0x800):
        n = LINSYM.get(lin - d)
        if n and "+" not in n:
            return n, d
    return None, 0


def orig_fname(seg, off):
    if (seg, off) in STUB:
        return STUB[(seg, off)]
    if (seg, off) in FUNCS:
        return FUNCS[(seg, off)][0]
    return LINSYM.get(seg * 16 + off) or "%04x:%04x" % (seg, off)


# ---------------------------------------------------------------- OMF parsing
def _idx(pl, j):
    v = pl[j]
    if v & 0x80:
        return ((v & 0x7F) << 8) | pl[j + 1], j + 2
    return v, j + 1


def parse_obj(path):
    """Return (segments {idx: bytearray}, segnames {idx: name}, pubs {name: (seg, off)},
    fixups {seg: {offset: (loc, kind, target, selfrel)}})."""
    d = open(path, "rb").read()
    lnames = [None]
    segnames = {}
    grpnames = {}
    ext = [None]
    pubs = {}
    data = {}
    fix = {}
    last = None          # (seg, offset) of the preceding LEDATA
    i = 0
    threads_f = {}
    threads_t = {}
    nseg = 0
    ngrp = 0
    while i + 3 <= len(d):
        t = d[i]
        ln = d[i + 1] | (d[i + 2] << 8)
        pl = d[i + 3:i + 3 + ln - 1]
        i += 3 + ln
        if t == 0x96:
            j = 0
            while j < len(pl):
                n = pl[j]
                lnames.append(pl[j + 1:j + 1 + n].decode("ascii", "replace"))
                j += 1 + n
        elif t == 0x98:
            nseg += 1
            j = 1
            if (pl[0] >> 5) == 0:
                j += 3
            j += 2
            nm, j = _idx(pl, j)
            segnames[nseg] = lnames[nm]
        elif t == 0x9A:
            ngrp += 1
            nm, _ = _idx(pl, 0)
            grpnames[ngrp] = lnames[nm]
        elif t in (0x8C, 0x8D):
            j = 0
            while j < len(pl):
                n = pl[j]
                ext.append(pl[j + 1:j + 1 + n].decode("ascii", "replace"))
                j += 1 + n
                _, j = _idx(pl, j)
        elif t == 0xB0:      # COMDEF
            j = 0
            while j < len(pl):
                n = pl[j]
                ext.append(pl[j + 1:j + 1 + n].decode("ascii", "replace"))
                j += 1 + n
                _, j = _idx(pl, j)
                dt = pl[j]
                j += 1

                def clen(j):
                    b = pl[j]
                    if b <= 0x80:
                        return j + 1
                    return j + 1 + {0x81: 2, 0x84: 3, 0x88: 4}[b]
                if dt == 0x61:
                    j = clen(j)
                    j = clen(j)
                else:
                    j = clen(j)
        elif t in (0x90, 0x91):
            j = 0
            _, j = _idx(pl, j)
            seg, j = _idx(pl, j)
            if seg == 0:
                j += 2
            w = 4 if t == 0x91 else 2
            while j < len(pl):
                n = pl[j]
                name = pl[j + 1:j + 1 + n].decode("ascii", "replace")
                j += 1 + n
                off = int.from_bytes(pl[j:j + w], "little")
                j += w
                _, j = _idx(pl, j)
                pubs[name] = (seg, off)
        elif t in (0xA0, 0xA1):
            seg, j = _idx(pl, 0)
            w = 4 if t == 0xA1 else 2
            off = int.from_bytes(pl[j:j + w], "little")
            j += w
            body = pl[j:]
            buf = data.setdefault(seg, bytearray())
            if len(buf) < off + len(body):
                buf.extend(b"\0" * (off + len(body) - len(buf)))
            buf[off:off + len(body)] = body
            last = (seg, off)
        elif t in (0x9C, 0x9D):
            j = 0
            while j < len(pl):
                b = pl[j]
                if not (b & 0x80):
                    # THREAD subrecord
                    method = (b >> 2) & 7
                    num = b & 3
                    j += 1
                    if b & 0x40:
                        if method < 4:
                            v, j = _idx(pl, j)
                        else:
                            v = None
                        threads_f[num] = (method, v)
                    else:
                        v, j = _idx(pl, j)
                        threads_t[num] = (method & 3, v)
                    continue
                locat = (b << 8) | pl[j + 1]
                j += 2
                selfrel = not (locat & 0x4000)
                loc = (locat >> 10) & 0xF
                dro = locat & 0x3FF
                fd = pl[j]
                j += 1
                if fd & 0x80:
                    pass
                else:
                    fm = (fd >> 4) & 7
                    if fm < 4:
                        _, j = _idx(pl, j)
                pbit = (fd >> 2) & 1
                if fd & 0x08:
                    tm, tv = threads_t[fd & 3]
                else:
                    tm = fd & 3
                    tv, j = _idx(pl, j)
                tdisp = 0
                if not pbit:
                    tdisp = pl[j] | (pl[j + 1] << 8)
                    j += 2
                if tm == 0:
                    target = ("seg", segnames.get(tv, "seg%d" % tv))
                elif tm == 1:
                    target = ("grp", grpnames.get(tv, "grp%d" % tv))
                elif tm == 2:
                    target = ("ext", ext[tv] if tv < len(ext) else "ext%d" % tv)
                else:
                    target = ("frame", None)
                seg, base = last
                fix.setdefault(seg, {})[base + dro] = (loc, target[0], target[1], selfrel, tv, tdisp)
        elif t == 0x8A or t == 0x8B:
            break
    return data, segnames, pubs, fix


# ---------------------------------------------------------------- normalisation
JUMPS = {"jmp", "je", "jne", "jl", "jle", "jg", "jge", "jb", "jbe", "ja", "jae", "js", "jns",
         "jo", "jno", "jp", "jnp", "jcxz", "loop", "loope", "loopne"}


def render(code, start, marks):
    """Disassemble `code` (already patched) and normalise.

    marks: {byte offset within code: (kind, name)} where kind is 'seg' (segment word, shown as
    SEG), 'far' (far call target, shown by name), 'near' (near call target name) or 'unres'
    (an operand that could not be mapped onto the original; shown as ?name).
    Returns a list of normalised instruction strings."""
    insns = [(a, sz, mn, ops) for (a, sz, mn, ops) in MD.disasm_lite(bytes(code), start)]
    index = {a: k for k, (a, _, _, _) in enumerate(insns)}
    out = []
    k = 0
    while k < len(insns):
        a, sz, mn, ops = insns[k]
        rel = a - start
        mk = [marks[rel + j] for j in range(sz) if rel + j in marks]
        if mn == "nop" and k + 2 < len(insns) and insns[k + 1][2] == "push" and \
                insns[k + 1][3] == "cs" and insns[k + 2][2] == "call":
            k += 1
            continue
        if mn == "push" and ops == "cs" and k + 1 < len(insns) and insns[k + 1][2] == "call":
            a2, sz2, _, _ = insns[k + 1]
            m2 = [marks[a2 - start + j] for j in range(sz2) if a2 - start + j in marks]
            out.append("fcall " + (m2[0][1] if m2 else "?"))
            k += 2
            continue
        if mn == "lcall":
            out.append("fcall " + (mk[0][1] if mk else "?"))
            k += 1
            continue
        if mn in JUMPS or mn == "call":
            m = re.match(r"^0x([0-9a-f]+)$", ops)
            if m:
                tgt = int(m.group(1), 16)
                if mk:
                    ops = mk[0][1]
                elif tgt in index:
                    ops = "L%d" % index[tgt]
                else:
                    ops = "L?%+d" % (tgt - start)
            out.append("%s %s" % (mn, ops))
            k += 1
            continue
        for kind, name in mk:
            if kind == "unres":
                ops += "  ; ?" + name
        out.append("%s %s" % (mn, ops))
        k += 1
    return out


def orig_function(seg, off, size):
    lin = (seg - 0x1000) * 16
    code = bytearray(EXE[IMG + lin + off: IMG + lin + off + size])
    marks = {}
    # a relocated word is a far call's segment only when a 5-byte CALL FAR instruction really
    # starts three bytes before it (a 0x9A data or operand byte there does not make it one)
    far_calls = set(a - off for (a, sz, mn, ops) in MD.disasm_lite(bytes(code), off)
                    if sz == 5 and code[a - off] == 0x9A)
    for j in range(size):
        if lin + off + j in RELOC or (seg, off + j) in OVFIX:
            tseg = OVFIX.get((seg, off + j))
            if tseg is None:
                tseg = struct.unpack("<H", code[j:j + 2])[0] + 0x1000
            if j - 3 in far_calls:
                tofs = struct.unpack("<H", code[j - 2:j])[0]
                marks[j - 2] = ("far", shown(canon(orig_fname(tseg, tofs))))
                code[j - 2:j + 2] = b"\0\0\0\0"
            else:
                marks[j] = ("seg", None)
                code[j:j + 2] = b"\0\0"
    # near calls to functions outside this one
    for (a, sz, mn, ops) in MD.disasm_lite(bytes(code), off):
        if mn == "call" and sz == 3 and code[a - off] == 0xE8:
            tgt = (a + 3 + struct.unpack("<h", code[a - off + 1:a - off + 3])[0]) & 0xFFFF
            if not (off <= tgt < off + size):
                marks[a - off + 1] = ("near", shown(canon(orig_fname(seg, tgt))))
    return render(code, off, marks)


def _string_at(buf, v):
    e = buf.find(b"\0", v)
    return bytes(buf[v:e + 1]) if e >= 0 else None


def compiled_function(data, pubs, fix, segnames, name):
    key = "_" + name if "_" + name in pubs else name
    if key not in pubs:
        return None
    seg, off = pubs[key]
    starts = sorted(o for (s_, o) in pubs.values() if s_ == seg and o > off)
    end = starts[0] if starts else len(data.get(seg, b""))
    code = bytearray(data[seg][off:end])
    pub_at = {(s_, o): n for n, (s_, o) in pubs.items()}
    datasegs = [k for k, v in segnames.items() if v in ("_DATA", "_BSS")]
    marks = {}
    fx = fix.get(seg, {})
    for pos in sorted(fx):
        if not (off <= pos < end):
            continue
        j = pos - off
        loc, kind, target, selfrel, tv, tdisp = fx[pos]
        if loc == 3:                                  # far pointer: call target
            tname = target
            if kind == "seg":
                tofs = struct.unpack("<H", code[j:j + 2])[0] + tdisp
                tname = pub_at.get((tv, tofs), target)
            marks[j] = ("far", shown(canon(FUNC_ALIAS.get(canon(tname), tname))))
            code[j:j + 4] = b"\0\0\0\0"
        elif loc == 2:                                # segment word
            marks[j] = ("seg", None)
            code[j:j + 2] = b"\0\0"
        elif selfrel:                                 # near call
            tgt = tdisp
            nm = target if kind == "ext" else pub_at.get((tv, tgt), "%s:%04x" % (target, tgt))
            marks[j] = ("near", shown(canon(FUNC_ALIAS.get(canon(nm), nm))))
        else:                                         # offset of a data symbol
            v = struct.unpack("<H", code[j:j + 2])[0]
            mapped = None
            if kind == "ext":
                nm = canon(target)
                if nm in ADDR:
                    mapped = (ADDR[nm] + v) & 0xFFFF
                else:
                    marks[j] = ("unres", nm)
            else:
                # a literal / static in our own data segment: find the same bytes in the original
                src = None
                if kind == "seg" and segnames.get(tv) in ("_DATA",):
                    src = data.get(tv)
                elif kind == "grp":
                    src = data.get(datasegs[0]) if datasegs else None
                st = _string_at(src, v) if src is not None and v < len(src) else None
                if st and len(st) > 2 and DGIMG.count(st) == 1:
                    mapped = DGIMG.find(st)
                else:
                    marks[j] = ("unres", "%s+%x" % (target, v))
            if mapped is not None:
                code[j:j + 2] = struct.pack("<H", mapped)
    # near calls to other functions of the same segment carry no fixup: name them here
    for (a, sz, mn, ops) in MD.disasm_lite(bytes(code), off):
        if mn == "call" and sz == 3 and code[a - off] == 0xE8 and (a - off + 1) not in marks:
            tgt = (a + 3 + struct.unpack("<h", code[a - off + 1:a - off + 3])[0]) & 0xFFFF
            if not (off <= tgt < end) and (seg, tgt) in pub_at:
                nm = pub_at[(seg, tgt)]
                marks[a - off + 1] = ("near", shown(canon(FUNC_ALIAS.get(canon(nm), nm))))
    return render(code, off, marks)


# ---------------------------------------------------------------- driver
def asm_companion(module):
    """src/decompiled/ovcNNasm.asm holds a module's hand-written assembly routines."""
    p = os.path.join(ROOT, "src", "decompiled", module.split("_")[0] + "asm.asm")
    return p if os.path.isfile(p) else None


def compile_module(module):
    """Stage and compile one module in a private directory; return (OBJ path, stem).

    Every module gets its own staging tree (tmp/fncmp/<module>) and DOSBox config, so
    several fncmp runs on different modules can proceed at the same time."""
    srcname = None
    names = sorted(os.listdir(os.path.join(ROOT, "src", "decompiled")))
    if module + ".c" in names:
        srcname = module + ".c"
    for n in names if srcname is None else ():
        if n.endswith(".c") and n.startswith(module):
            srcname = n
            break
    if srcname is None:
        raise SystemExit("no source for " + module)
    out = os.path.join(ROOT, "tmp", "fncmp", module)
    env = dict(os.environ, STAGE_OUT=out, STAGE_ONLY=srcname)
    subprocess.run([sys.executable, os.path.join(ROOT, "scripts", "stage_build.py")],
                   check=True, stdout=subprocess.DEVNULL, env=env)
    short = None
    for line in io.open(os.path.join(out, "MAP.TXT")):
        p = line.split()
        if len(p) == 2 and p[1] == srcname:
            short = p[0]
    if short is None:
        raise SystemExit("no staged module for " + module)
    stem = short[:-2]
    flags = MODULE_CFLAGS.get(module, CFLAGS)
    bat = ["@echo off", "set INCLUDE=D:\\INCLUDE", "set PATH=D:\\BIN",
           "D:\\BIN\\BCC.EXE %s %s > %s.log" % (flags, short, stem)]
    asm = asm_companion(module)
    if asm:
        shutil.copyfile(asm, os.path.join(out, stem + "ASM.ASM"))
        bat.append("D:\\BIN\\TASM.EXE /mx %sASM.ASM > %sASM.LOG" % (stem, stem))
    bat.append("echo done > DONE.FLG")
    with open(os.path.join(out, "FNCMP.BAT"), "w", newline="\r\n") as f:
        f.write("\n".join(bat) + "\n")
    conf = ["[sdl]", "output = surface", "[dosbox]", "machine = svga_s3", "memsize = 16",
            "[cpu]", "core = normal", "cputype = 386", "cycles = max", "[mixer]", "nosound = true",
            "[autoexec]", "mount c " + out, "mount d " + TC, "c:", "call FNCMP.BAT"]
    cp = os.path.join(out, "fncmp.conf")
    with open(cp, "w", newline="\r\n") as f:
        f.write("\n".join(conf) + "\n")
    subprocess.run([sys.executable, os.path.join(ROOT, "scripts", "fbov", "run_dosbox.py"),
                    "--conf", cp, "--until", os.path.join(out, "DONE.FLG"), "--wait", "300"],
                   check=False, stdout=subprocess.DEVNULL)
    log = io.open(os.path.join(out, stem + ".log"), encoding="latin-1").read()
    if asm:
        log += io.open(os.path.join(out, stem + "ASM.LOG"), encoding="latin-1").read()
    errs = [l for l in log.splitlines() if l.lstrip().startswith(("Error", "Warning", "**Error", "*Warning"))]
    if errs:
        print("\n".join(errs[:40]))
    return os.path.join(out, stem.upper() + ".OBJ"), stem


def compare_one(fname, seg, off, size, data, pubs, fix, segnames, show):
    a = orig_function(seg, off, size)
    b = compiled_function(data, pubs, fix, segnames, fname)
    if b is None:
        return "missing", 0.0
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    ratio = sm.ratio()
    if show:
        for line in difflib.unified_diff(a, b, "original", "rebuilt", lineterm="", n=2):
            print(line)
    return ("match" if a == b else "diff"), ratio


_NAME2ADDR = {}


def target_key(name):
    """A call target as the original's address, whatever name either side knows it by."""
    if not _NAME2ADDR:
        for (sg, of), (nm, _) in FUNCS.items():
            _NAME2ADDR.setdefault(canon(nm), (sg, of))
        for mod in INDEX.values():
            for nm, sg, of, _ in mod:
                _NAME2ADDR[canon(nm)] = (sg, of)
        for new, old in FUNC_ALIAS.items():
            if canon(old) in _NAME2ADDR:
                _NAME2ADDR.setdefault(canon(new), _NAME2ADDR[canon(old)])
        for (sg, of), nm in STUB.items():        # a stub is its target
            if canon(nm) in _NAME2ADDR:
                _NAME2ADDR["%04x:%04x" % (sg, of)] = _NAME2ADDR[canon(nm)]
    n = name[4:] if name.startswith("ovr_") else name
    k = _NAME2ADDR.get(n) or _NAME2ADDR.get(name)
    if k is None:
        m = re.match(r"^([0-9a-f]{4}):([0-9a-f]{4})$", name)
        if m:
            k = (int(m.group(1), 16), int(m.group(2), 16))
    return "%04x:%04x" % k if k else name


HELPERS = re.compile(r"^(F_|N_)?(SCOPY|LXMUL|LDIV|LUDIV|LMOD|LUMOD|LXLSH|LXRSH|LXURSH|PADD|PSUB|PCMP|PADA|PSBP|SPUSH)")


def audit_features(lines):
    """What a function does, independent of register allocation and code layout: the calls it
    makes (in order) and the constants / absolute addresses it uses."""
    calls = []
    consts = collections.Counter()
    for ln in lines:
        mn, _, ops = ln.partition(" ")
        if mn in ("fcall", "call"):
            t = ops.strip()
            if not HELPERS.match(t.replace("_at_", "")):
                calls.append(target_key(t))
            continue
        if mn in JUMPS or mn in ("enter", "lea", "ret", "retf", "leave"):
            continue
        if mn in ("sub", "add") and ops.startswith("sp,"):
            continue
        ops = re.sub(r"\[bp [+-] 0x[0-9a-f]+\]|\[bp [+-] \d+\]", "", ops)
        ops = re.sub(r";.*", "", ops)
        for h in re.findall(r"0x[0-9a-f]+|\b\d+\b", ops):
            v = int(h, 0) & 0xFFFF
            if v >= 0x8000:
                v = 0x10000 - v
            if v > 4:
                consts[v] += 1
    return calls, consts


def audit_one(fname, seg, off, size, data, pubs, fix, segnames):
    a = orig_function(seg, off, size)
    b = compiled_function(data, pubs, fix, segnames, fname)
    if b is None:
        return ["MISSING"]
    ca, ka = audit_features(a)
    cb, kb = audit_features(b)
    out = []
    if ca != cb:
        ma, mb = collections.Counter(ca), collections.Counter(cb)
        if ma != mb:
            out.append("CALLS  orig-only %s  rebuilt-only %s" % (dict(ma - mb), dict(mb - ma)))
        else:
            out.append("call order differs")
    # A function that saves SI/DI without using them was written that way on purpose (`_SI; _DI;`):
    # one of its callees destroys them.  The rebuilt function must not keep locals there.
    def reg_use(lines):
        use = {}
        for r in ("si", "di"):
            body = [l for l in lines if re.search(r"\b%s\b" % r, l)]
            saved = any(l.strip() == "push " + r for l in body)
            used = any(l.strip() not in ("push " + r, "pop " + r) for l in body)
            use[r] = (saved, used)
        return use
    ua, ub = reg_use(a), reg_use(b)
    for r in ("si", "di"):
        if ua[r] == (True, False) and ub[r] != (True, False):
            out.append("REGS   original reserves %s (saved, never used); rebuilt %s" % (
                r, "uses it" if ub[r][1] else "does not save it"))
    if any("L?" in ln for ln in a):
        out.append("SIZE   the index's size ends the original function early (a jump leaves it)")
    oa, ob = ka - kb, kb - ka
    if oa or ob:
        # a literal or static the rebuild keeps in its own _DATA has another offset than in the
        # original's DGROUP: pair the offsets whose bytes agree (initialised data is byte-exact)
        dk = [k for k, v in segnames.items() if v == "_DATA"]
        dseg = data.get(dk[0], b"") if dk else b""
        masked = set()                    # bytes the linker fills in (pointers in the data)
        for pos, (loc, *_rest) in (fix.get(dk[0], {}) if dk else {}).items():
            masked.update(range(pos, pos + (4 if loc == 3 else 2)))
        ol = [k for k, n in oa.items() for _ in range(n)]
        def same(u, v):
            # the object's length is not known: the longest window, of 16 bytes down to 4, with
            # at least two bytes the linker does not fill in
            for n in (16, 12, 8, 6, 4):
                w = bytes(dseg[v:v + n]) if v < len(dseg) else b""
                keep = [i for i in range(len(w)) if v + i not in masked]
                if len(keep) >= 2 and all(u + i < len(DGIMG) and DGIMG[u + i] == w[i] for i in keep):
                    return True
            return False
        for v in [k for k, n in ob.items() for _ in range(n)]:
            for u in ol:
                if same(u, v):
                    ol.remove(u)
                    ob[v] -= 1
                    break
        oa = collections.Counter(ol)
        ob = +ob
    if oa or ob:
        da = {hex(k): n for k, n in oa.items()}
        db = {hex(k): n for k, n in ob.items()}
        out.append("consts orig-only %s  rebuilt-only %s" % (da, db))
    return out


def main():
    args = [x for x in sys.argv[1:] if not x.startswith("--")]
    keep = "--keep" in sys.argv
    if not args:
        print(__doc__)
        return
    module = args[0]
    only = args[1] if len(args) > 1 else None
    if module not in INDEX:
        raise SystemExit("unknown module " + module)
    if keep:
        out = os.path.join(ROOT, "tmp", "fncmp", module)
        stem = None
        for line in io.open(os.path.join(out, "MAP.TXT")):
            p = line.split()
            if len(p) == 2 and p[1].startswith(module):
                stem = p[0][:-2]
        obj = os.path.join(out, stem.upper() + ".OBJ")
    else:
        obj, stem = compile_module(module)
    if not os.path.exists(obj):
        raise SystemExit("compile failed: " + obj)
    objs = [parse_obj(obj)]
    aobj = os.path.join(os.path.dirname(obj), stem.upper() + "ASM.OBJ")
    if os.path.exists(aobj):
        objs.append(parse_obj(aobj))
    total = 0
    good = 0
    for name, seg, off, size in INDEX[module]:
        if only and name != only:
            continue
        data, segnames, pubs, fix = objs[0]
        for o in objs:
            if name in o[2] or "_" + name in o[2]:
                data, segnames, pubs, fix = o
                break
        if "--audit" in sys.argv:
            for msg in audit_one(name, seg, off, size, data, pubs, fix, segnames):
                print("AUDIT %s %04x:%04x %s: %s" % (module, seg, off, name, msg))
            continue
        st, ratio = compare_one(name, seg, off, size, data, pubs, fix, segnames, bool(only))
        total += 1
        good += st == "match"
        print("%-8s %5.1f%%  %04x:%04x %s" % (st, ratio * 100, seg, off, name))
    print("%d/%d functions match" % (good, total))


if __name__ == "__main__":
    main()
