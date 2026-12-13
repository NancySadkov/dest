"""Replace hard-coded DGROUP far-pointer initialisers in st_globals*.c with symbol addresses.

The recovered data files initialised far pointers with the ORIGINAL executable's DGROUP segment
baked in, in two forms:

    (a)  (void far *)(0x24100000UL + 0x1d11UL)
    (b)  far_t pairs { 0x2915, 0x2410 }            (ofs, seg)

In the rebuild DGROUP sits at another segment with another layout, so both point at garbage.
This script maps every original DGROUP offset to the definition in st_globals*.c that holds it
(by the original address of that definition: audit/symbols.tsv, audit/aliases.tsv or the
`dgroupStrings_XXXX` / `_2410_xxxx` name suffix) and emits a link-time relocatable address:

    Sym                       target is the start of array Sym
    &Sym                      target is the start of scalar/struct Sym
    Sym + 0x12                target is inside byte array Sym
    (char far *)&Sym + 0x12   target is inside any other object

Each mapping is verified against audit/dgroup_2410.bin: for byte arrays the NUL-terminated
bytes at the target must equal our initialiser's bytes at the same position.

Form (a) keeps its cast.  Form (b) is rewritten only inside the variables listed in FAR_T_VARS,
which are retyped to real far-pointer arrays (same 4-byte ofs:seg layout); the matching
st_globals.h externs and use sites are edited separately (by hand).

usage: python scripts/fix_dgroup_ptr_inits.py [--apply] [--verbose]
"""
import io
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src", "decompiled")
FILES = ["st_globals.c", "st_globals2.c", "st_globals3.c", "st_globals4.c", "st_globals5.c",
         "st_globals9.c"]
TARGET_FILES = ["st_globals3.c", "st_globals4.c", "st_globals5.c"]
BIN = open(os.path.join(ROOT, "audit", "dgroup_2410.bin"), "rb").read()

APPLY = "--apply" in sys.argv
VERBOSE = "--verbose" in sys.argv

# far_t variables in st_globals*.c that become far-pointer arrays: name -> new element type.
FAR_T_VARS = {
    "GUnitDescriptions": "char far *",
    "CPKeys": "char far *",
    "worldMenuLabels": "char far *",
    "GAlignmentsNames": "char far *",
    "GStatsLabels": "char far *",
    "GPlayerTitles": "char far *",
    "AlignmentVictories": "char far *",
    "ManageResultPtrs": "char far *",
    "LevelBandLabels": "char far *",
    "LevelRangeLabels": "char far *",
    "RampTables": "uint8_t far *",
    "GDoneStrPtr": "char far *",
    "GStrangeTable": "char far *",
    "GSeasonNames": "char far *",
    "AdvisorAllWellMsg": "char far *",
    "RankMsgPtrs": "char far *",
    "CureSpellPtrs": "char far *",
    "PersonWordPtrs": "char far *",
    "far_t_2410_78e4": "char far *",
    "GTxtFiles": "char far *",
    "StatsTabPtrs": "char far *",
}
# Variables whose far_t pairs sit inside a struct whose field is retyped in st_types.h.
FAR_T_IN_STRUCT = {"GStructures"}

BYTE_TYPES = {"uint8_t", "char", "unsigned char", "undefined", "undefined1", "byte", "sbyte",
              "int8_t", "signed char"}
SIZES = {"uint16_t": 2, "int16_t": 2, "int": 2, "unsigned": 2, "short": 2, "word": 2,
         "undefined2": 2, "ushort": 2, "uint": 2, "unsigned int": 2, "DW": 2,
         "uint32_t": 4, "long": 4, "unsigned long": 4, "undefined4": 4, "far_t": 4,
         "int32_t": 4, "dword": 4}
INT_TYPES = {"uint16_t", "int16_t", "int", "unsigned", "short", "word", "undefined2", "ushort",
             "uint", "unsigned int", "uint32_t", "long", "unsigned long", "undefined4", "int32_t",
             "dword"}
# Structs whose arrays are targeted element-wise (sizeof, checked against the layout).
STRUCT_SIZES = {"anm_t": 30}


def strip_comments(text):
    return re.sub(r"/\*.*?\*/", lambda m: " " * len(m.group(0)) if "\n" not in m.group(0)
                  else re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)


# ---- original names -------------------------------------------------------------------------
orig_addr = {}
for line in io.open(os.path.join(ROOT, "audit", "symbols.tsv"), encoding="utf-8", errors="replace"):
    p = line.rstrip("\n").split("\t")
    if len(p) < 3:
        continue
    m = re.match(r"^(2410|2000):([0-9a-fA-F]{4})$", p[0])
    if not m:
        continue
    off = int(m.group(2), 16) - (0x4100 if m.group(1) == "2000" else 0)
    orig_addr.setdefault(p[2], off)
for line in io.open(os.path.join(ROOT, "audit", "aliases.tsv"), encoding="utf-8", errors="replace"):
    if line.startswith("#"):
        continue
    p = line.rstrip("\n").split("\t")
    if len(p) >= 2:
        m = re.match(r"^2410:([0-9a-fA-F]{4})$", p[1].strip())
        if m:
            orig_addr[p[0].strip()] = int(m.group(1), 16)


def name_offset(name):
    m = re.search(r"(?:dgroupStrings_|_2410_)([0-9A-Fa-f]{4})$", name)
    if m:
        return int(m.group(1), 16)
    return orig_addr.get(name)


# ---- our definitions ------------------------------------------------------------------------
def c_bytes(init):
    """Bytes of a byte-array initialiser: string literals, numbers and char literals."""
    out = bytearray()
    tok = re.compile(r'"((?:[^"\\]|\\.)*)"|\'((?:[^\'\\]|\\.)+)\'|(0[xX][0-9A-Fa-f]+|\d+)|([{},\s])|(.)',
                     re.S)
    for m in tok.finditer(init):
        if m.group(1) is not None:
            out += unescape(m.group(1))
        elif m.group(2) is not None:
            out += unescape(m.group(2))
        elif m.group(3) is not None:
            out.append(int(m.group(3), 0) & 0xFF)
        elif m.group(5) is not None:
            return None
    return bytes(out)


def unescape(s):
    out = bytearray()
    i = 0
    while i < len(s):
        c = s[i]
        if c != "\\":
            out += c.encode("latin-1")
            i += 1
            continue
        n = s[i + 1]
        if n == "x":
            m = re.match(r"[0-9A-Fa-f]{1,2}", s[i + 2:])
            out.append(int(m.group(0), 16))
            i += 2 + len(m.group(0))
        elif n in "01234567":
            m = re.match(r"[0-7]{1,3}", s[i + 1:])
            out.append(int(m.group(0), 8) & 0xFF)
            i += 1 + len(m.group(0))
        else:
            out.append({"n": 10, "r": 13, "t": 9, "a": 7, "b": 8, "f": 12, "v": 11, "0": 0}
                       .get(n, ord(n)))
            i += 2
    return bytes(out)


defs = []   # (start, size, name, kind, data)  kind: 'array'|'scalar'


def parse_defs(fname):
    text = strip_comments(io.open(os.path.join(SRC, fname), encoding="latin-1").read())
    i, depth, n = 0, 0, len(text)
    stmt_start = 0
    while i < n:
        c = text[i]
        if c == '"':
            j = i + 1
            while text[j] != '"':
                j += 2 if text[j] == "\\" else 1
            i = j + 1
            continue
        if c == "'":
            j = i + 1
            while text[j] != "'":
                j += 2 if text[j] == "\\" else 1
            i = j + 1
            continue
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
        elif c == ";" and depth == 0:
            handle_stmt(text[stmt_start:i].strip())
            stmt_start = i + 1
        elif c == "#" and depth == 0 and (i == 0 or text[i - 1] == "\n"):
            j = text.find("\n", i)
            stmt_start = j + 1
            i = j
        i += 1


def handle_stmt(stmt):
    if not stmt or stmt.startswith("extern") or stmt.startswith("typedef"):
        return
    head, _, init = stmt.partition("=")
    head = " ".join(head.split())
    m = re.match(r"^(.*?)([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)$", head)
    if not m:
        return
    typ, name, dims = m.group(1).strip(), m.group(2), m.group(3)
    start = name_offset(name)
    if start is None:
        return
    base = re.sub(r"\b(far|near|huge|static|const|volatile)\b", " ", typ)
    base = " ".join(base.split())
    is_ptr = "*" in typ
    dimv = [d.strip() for d in re.findall(r"\[([^\]]*)\]", dims)]
    count = 1
    for d in dimv:
        try:
            count *= int(d, 0)
        except ValueError:
            count = None
            break
    data = None
    if is_ptr:
        esz = 4
    elif base in BYTE_TYPES:
        esz = 1
        if init.strip():
            data = c_bytes(init)
    elif base in STRUCT_SIZES:
        esz = STRUCT_SIZES[base]
    else:
        esz = SIZES.get(base)
        if base in INT_TYPES and init.strip() and dimv:
            nums = re.findall(r"-?(?:0[xX][0-9A-Fa-f]+|\d+)", init)
            if re.fullmatch(r"[\s{},xXA-Fa-f0-9-]*", init):
                mask = (1 << (8 * esz)) - 1
                data = b"".join((int(v, 0) & mask).to_bytes(esz, "little") for v in nums)
    size = esz * count if (esz and count) else None
    if size is None and data is not None:
        size = len(data)
    if data is not None and size is not None and len(data) < size:
        data = data + b"\0" * (size - len(data))
    if data is not None and len(data) >= 4 and any(data):
        # The name or comment offset is not always the object's own start (some blobs were
        # named after the symbol that follows them), so place byte arrays by their content:
        # the occurrence in the original image nearest the named offset.
        hits, k = [], BIN.find(data)
        while k >= 0:
            hits.append(k)
            k = BIN.find(data, k + 1)
        if hits:
            found = min(hits, key=lambda h: abs(h - start))
            if found != start and VERBOSE:
                print("placed %s at %04x (name says %04x, %d hits)" % (name, found, start, len(hits)))
            start = found
        else:
            print("warning: %s content not found in the original image" % name)
            data = None
    defs.append((start, size, name, "array" if dimv else "scalar", data, esz, base))


for f in FILES:
    parse_defs(f)
defs.sort(key=lambda d: (d[0], d[1] or 0, d[2]))


def lookup(off):
    best = None
    for d in defs:
        start, size = d[0], d[1]
        if start <= off and (off < start + (size or 1)):
            if best is None or start > best[0] or (start == best[0] and (size or 0) > (best[1] or 0)):
                best = d
    return best


def cstr(buf, at):
    end = buf.find(b"\0", at)
    return buf[at:end if end >= 0 else at + 16]


unmapped = {}
unverified = {}


def expr_for(off, want_cast):
    """C expression for the far address of original DGROUP offset `off`."""
    d = lookup(off)
    if d is None:
        unmapped[off] = unmapped.get(off, 0) + 1
        return None
    start, size, name, kind, data, esz, base = d
    delta = off - start
    if data is not None:
        mine = cstr(data, delta)
        theirs = cstr(BIN, off)[:len(mine)]
        if mine != theirs:
            unverified[off] = (name, delta, mine, theirs)
            return None
    elif delta or True:
        orig = BIN[off:off + (size - delta if size else 4)]
        if VERBOSE:
            print("note: %04x -> %s+%#x not byte-checked (%s)" % (off, name, delta, orig[:8].hex()))
    if delta == 0:
        e = name if kind == "array" else "&" + name
        return "(%s)%s" % (want_cast, e) if want_cast else e
    if data is not None and kind == "array" and esz == 1:
        e = "%s + %#x" % (name, delta)
        return "(%s)(%s)" % (want_cast, e) if want_cast else e
    if base in STRUCT_SIZES and kind == "array" and delta % esz == 0:
        e = "&%s[%d]" % (name, delta // esz)
        return "(%s)%s" % (want_cast, e) if want_cast else e
    if kind == "array":
        return "((char far *)%s + %#x)" % (name, delta)
    return "((char far *)&%s + %#x)" % (name, delta)


# ---- rewrite --------------------------------------------------------------------------------
CAST_RE = re.compile(r"\(([A-Za-z_][\w ]*?far \*)\)\(0x24100000UL \+ 0x([0-9a-fA-F]+)UL\)")
PAIR_RE = re.compile(r"\{\s*0x([0-9A-Fa-f]+),\s*0x2410\s*\}")
NULL_PAIR_RE = re.compile(r"\{\s*0x0,\s*0x0\s*\}")

counts = {}
for fname in TARGET_FILES:
    path = os.path.join(SRC, fname)
    text = io.open(path, encoding="latin-1", newline="").read()
    EOL = "\r\n" if "\r\n" in text else "\n"
    n_conv = [0]

    def sub_cast(m):
        e = expr_for(int(m.group(2), 16), m.group(1))
        if e is None:
            return m.group(0)
        n_conv[0] += 1
        return e

    text = CAST_RE.sub(sub_cast, text)

    # far_t definitions: find "far_t NAME" or struct vars at line start and rewrite their body
    def rewrite_var(text, name, elem):
        m = re.search(r"^(far_t |unk01_t |%s)(%s)\b" % (re.escape(elem or "@"), re.escape(name)),
                      text, re.M)
        if not m:
            return text
        end = text.index(";", m.end())
        body = text[m.end():end]

        def sub_pair(pm):
            e = expr_for(int(pm.group(1), 16), (elem or "char far *").strip())
            if e is None:
                return pm.group(0)
            n_conv[0] += 1
            return e

        body = PAIR_RE.sub(sub_pair, body)
        head = m.group(0)
        if elem is not None:
            body = NULL_PAIR_RE.sub("0", body)
            head = elem + name
            if "[" not in body.split("=")[0]:
                # scalar: "= { x }" -> "= x"
                body = re.sub(r"=\s*\{\s*(.*?)\s*\}\s*$", r"= \1", body, flags=re.S)
            else:
                body = reflow(body, head)
        return text[:m.start()] + head + body + text[end:]

    def reflow(body, head):
        """Re-wrap '[N] = { a, b, ... }' at 100 columns, 4-space continuation indent."""
        m = re.match(r"^(\s*\[[^\]]*\]\s*=\s*)\{(.*)\}\s*$", body, re.S)
        if not m:
            return body
        items, depth, cur = [], 0, ""
        for ch in m.group(2):
            if ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
            if ch == "," and depth == 0:
                items.append(" ".join(cur.split()))
                cur = ""
            else:
                cur += ch
        if cur.strip():
            items.append(" ".join(cur.split()))
        lines, line = [], head + m.group(1) + "{"
        for k, it in enumerate(items):
            piece = " " + it + ("," if k + 1 < len(items) else " }")
            if len(line) + len(piece) > 100:
                lines.append(line)
                line = "   " + piece
            else:
                line += piece
        lines.append(line)
        return (EOL.join(lines))[len(head):]

    for name, elem in FAR_T_VARS.items():
        text = rewrite_var(text, name, elem)
    for name in FAR_T_IN_STRUCT:
        text = rewrite_var(text, name, None)

    counts[fname] = n_conv[0]
    if APPLY:
        io.open(path, "w", encoding="latin-1", newline="").write(text)

for f, c in counts.items():
    print("%s: %d converted" % (f, c))
for off, n in sorted(unmapped.items()):
    print("UNMAPPED %04x x%d  bin=%r" % (off, n, cstr(BIN, off)))
for off, (name, delta, mine, theirs) in sorted(unverified.items()):
    print("MISMATCH %04x %s+%#x ours=%r orig=%r" % (off, name, delta, mine, theirs))
if not APPLY:
    print("(dry run; pass --apply to write)")
