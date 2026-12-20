#!/usr/bin/env python3
"""Write stand-in input files for the developers' `grab` pass (STRONG.EXE grab), which rebuilds
STRONG.DAT from loose picture, sound, music and text files that the game does not ship.

The pictures are not the game's: each is a 320x200 picture of coloured 8x8 tiles (colour 0,
the transparent one, nowhere), so every cut the pass makes has pixels in it.  The formats
alternate so that the reader's paths all run: uncompressed PBM, ByteRun1-compressed PBM, and
interleaved bit-plane ILBM.  Sounds are minimal Creative Voice files (one 8-bit block), songs a
small XMIDI-looking blob, font sheets
(*font*.lbm) glyph boxes marked as the font cutter expects, (stored as they are), animations a copy of the shipped STRONG.FLI, and
the text and sound-driver files short placeholders.  The
files stored under a literal name (dos_files) are found in all of src/decompiled.  The stash names come from stshNamePool in
src/decompiled/st_globals5.c; the driver and text names from ovc20_stash.c and ovc48_assets2.c.

Usage: python scripts/make_grab_assets.py [OUTDIR]      (default tmp/grabassets)
The `grab_full` scenario copies OUTDIR onto the run's drive (`set assets`).
"""
import os
import re
import shutil
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W, H = 320, 200


def stash_names():
    s = open(os.path.join(ROOT, "src", "decompiled", "st_globals5.c"), encoding="latin-1").read()
    i = s.index("char stshNamePool[] =")
    j = s.index(";", i)
    pool = "".join(p.replace("\\0", "\0").replace("\\\\", "\\")
                   for p in re.findall(r'"((?:[^"\\]|\\.)*)"', s[i:j]))
    # StshNames entries that point outside the pool (read from the original's table at run time)
    outside = ["2.voc", "6.voc", "figcas01.lbm", "figcas02.lbm", "l1.lbm", "l2.lbm"]
    return sorted({n for n in pool.split("\0") if n} | set(outside))


def quoted(path, start, end):
    s = open(os.path.join(ROOT, "src", "decompiled", path), encoding="latin-1").read()
    return re.findall(r'"([a-z0-9_]+\.[a-z]+)"', s[s.index(start):s.index(end, s.index(start))])


def dos_files():
    """The files stored with a literal name (stshStoreDosFile("NAME", ...)) in any module: the
    sound drivers, an animation and a saved game."""
    names = set()
    for f in os.listdir(os.path.join(ROOT, "src", "decompiled")):
        if f.endswith(".c"):
            s = open(os.path.join(ROOT, "src", "decompiled", f), encoding="latin-1").read()
            names |= set(re.findall(r'stshStoreDosFile\("([^"]+)"', s))
    return sorted(names)


def chunk(cid, data):
    """An IFF chunk: its id, its length, its data padded to an even length."""
    return cid + struct.pack(">I", len(data)) + data + b"\0" * (len(data) & 1)


def pixels(seed, sprite=False):
    """Coloured 8x8 tiles; with `sprite`, the frame-step marker (0xFE) in every fourth column
    too, so that the row under any frame of a sprite sheet has the markers stshRleAnims looks
    for (every picture gets them: the sprite sheets are not told apart by name, and to the
    other cutters 0xFE is one more colour)."""
    rows = []
    for y in range(H):
        rows.append(bytes(0xFE if sprite and x % 4 == 3 else 1 + ((x // 8 + y // 8 + seed) % 31)
                          for x in range(W)))
    return rows


FONT_H, MARK = 8, 0xFF


def font_rows(seed):
    """A font sheet as stshProcessFontSub cuts it: 96 glyphs in rows of 26, each glyph opened
    and closed by a marker pixel (0xFF) on its row's marker line, the glyph's pixels below it;
    a marker in column 0 under the first row gives the height (FONT_H)."""
    sheet = [bytearray(1 + ((x // 3 + y + seed) % 13) for x in range(W)) for y in range(H)]
    for r in range(4):
        y = r * (FONT_H + 2)
        for g in range(26):
            sheet[y][g * 12] = sheet[y][g * 12 + 6] = MARK
    sheet[FONT_H + 1][0] = MARK
    return [bytes(r) for r in sheet]


def byterun1(row):
    out, i = bytearray(), 0
    while i < len(row):
        j = i
        while j < len(row) and j - i < 128 and row[j] == row[i]:
            j += 1
        if j - i >= 2:
            out += bytes([(257 - (j - i)) & 0xFF, row[i]])
            i = j
        else:
            j = i
            while j < len(row) and j - i < 128 and (j + 1 >= len(row) or row[j + 1] != row[j]):
                j += 1
            j = max(j, i + 1)
            out += bytes([j - i - 1]) + row[i:j]
            i = j
    return bytes(out)


def planar(row):
    """One ILBM row: 8 bit-planes of 320 bits each."""
    out = bytearray()
    for p in range(8):
        for b in range(0, W, 8):
            v = 0
            for k in range(8):
                v = (v << 1) | ((row[b + k] >> p) & 1)
            out.append(v)
    return bytes(out)


def lbm(seed, kind, font=False, sprite=False):
    rows = font_rows(seed) if font else pixels(seed, sprite)
    cmap = bytes((i * 4 + c * 85) & 0xFF for i in range(256) for c in range(3))
    compression = 1 if kind == 1 else 0
    bmhd = struct.pack(">HHhhBBBBHBBhh", W, H, 0, 0, 8, 0, compression, 0, 0, 10, 11, W, H)
    if kind == 2:
        body = b"".join(planar(r) for r in rows)
        form = b"ILBM"
    else:
        body = b"".join(byterun1(r) if compression else r for r in rows)
        form = b"PBM "
    data = form + chunk(b"BMHD", bmhd) + chunk(b"CMAP", cmap) + chunk(b"BODY", body)
    return b"FORM" + struct.pack(">I", len(data)) + data


def voc(seed):
    n = 600 + seed * 7
    data = bytes(128 + ((i * (seed + 3)) % 64) - 32 for i in range(n))
    hdr = b"Creative Voice File\x1a" + struct.pack("<HHH", 26, 0x010A, 0x1129)
    blk = bytes([1]) + struct.pack("<I", n + 2)[:3] + bytes([0x9C, 0])
    return hdr + blk + data + b"\0"


def xmi(seed):
    body = b"XDIRINFO" + struct.pack(">IH", 2, 1) + b"CAT " + struct.pack(">I", 24 + seed) + \
        b"XMIDFORM" + bytes(range(seed % 7, seed % 7 + 12 + seed))
    return b"FORM" + struct.pack(">I", len(body)) + body


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "tmp", "grabassets")
    if os.path.isdir(out):
        shutil.rmtree(out)
    os.makedirs(out)
    fli = open(os.path.join(ROOT, "game", "STRONG.FLI"), "rb").read()
    counts = {}
    for k, name in enumerate(stash_names()):
        ext = name.rsplit(".", 1)[-1].lower()
        if ext == "dat":
            continue                         # STRONG.DAT: the pass writes it
        path = os.path.join(out, *name.upper().split("\\"))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        data = {"lbm": lambda: lbm(k, k % 3, "font" in name.lower(), True), "voc": lambda: voc(k % 50),
                "xmi": lambda: xmi(k % 40), "fli": lambda: fli}[ext]()
        open(path, "wb").write(data)
        counts[ext] = counts.get(ext, 0) + 1
    for name in dos_files():
        if name.endswith(".fli"):
            data = fli
        elif name.startswith("save."):          # a saved game: one of the shipped ones
            data = open(os.path.join(ROOT, "game", "STRONG.SAV", "SAVE.000"), "rb").read()
        else:
            data = b"\xC3" + ("stand-in %s\r\n" % name).encode() * 4
        open(os.path.join(out, name.upper()), "wb").write(data)
        counts["dosfile"] = counts.get("dosfile", 0) + 1
    for name in quoted("ovc48_assets2.c", "void stshInitTxtFiles", "\n}\n"):
        open(os.path.join(out, name.upper()), "wb").write(
            ("Stand-in text for %s.\r\nA second line.\r\n" % name).encode())
        counts["txt"] = counts.get("txt", 0) + 1
    print(out, counts)


main()
