"""Give the decompiled source fixed-width integer types.

Turbo C's `int`/`unsigned`/`short` are 16 bits and `long` is 32: every such spelling (and the
Ghidra aliases uint/word/ushort/dword/ulong) becomes int16_t/uint16_t/int32_t/uint32_t, so the
same source keeps its meaning under a compiler whose int is 32 bits (the SDL3 port).  Pointers
keep their own types; char types and floating point are left alone.  Comments, strings and
character constants are not touched.  For Turbo C the new names are typedefs of the old types,
so the executable is unchanged byte for byte.

    python scripts/retype_fixed.py [files...]     # default: src/decompiled/*.c *.h
"""
import glob, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KW = {'signed', 'unsigned', 'short', 'long', 'int', 'char', 'float', 'double'}
ALIAS = {'uint': 'uint16_t', 'word': 'uint16_t', 'ushort': 'uint16_t',
         'dword': 'uint32_t', 'ulong': 'uint32_t'}
TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[A-Za-z_]\w*|\s+|.', re.S)
KEEP_LINE = re.compile(r'^\s*typedef\b.*\b(int8_t|uint8_t|int16_t|uint16_t|int32_t|uint32_t)\s*;')


def fixed(words):
    w = set(words)
    if w & {'char', 'float', 'double'}:
        return None
    if 'long' in w:
        return 'uint32_t' if 'unsigned' in w else 'int32_t'
    return 'uint16_t' if 'unsigned' in w else 'int16_t'


def convert(text):
    toks = [m.group(0) for m in TOKEN.finditer(text)]
    out, i, n = [], 0, len(toks)
    while i < n:
        t = toks[i]
        if t in KW:
            j, words, last = i, [], i
            while j < n and (toks[j] in KW or toks[j].isspace()):
                if toks[j] in KW:
                    words.append(toks[j]); last = j
                j += 1
            rep = fixed(words)
            # `int main(`: the C start-up's signature
            k = last + 1
            while k < n and toks[k].isspace():
                k += 1
            if rep and words == ['int'] and k < n and toks[k] == 'main':
                rep = None
            if rep is None:
                out.extend(toks[i:last + 1])
            else:
                out.append(rep)
            i = last + 1
            continue
        out.append(ALIAS.get(t, t))
        i += 1
    return ''.join(out)


def main():
    files = sys.argv[1:] or sorted(glob.glob(os.path.join(ROOT, 'src', 'decompiled', '*.c')) +
                                   glob.glob(os.path.join(ROOT, 'src', 'decompiled', '*.h')))
    changed = 0
    for p in files:
        raw = open(p, 'rb').read().decode('latin-1')
        lines = raw.split('\n')
        # convert line-preserving: protected lines are kept as they are
        res = []
        buf = []
        for l in lines:
            if KEEP_LINE.match(l):
                if buf:
                    res.append(convert('\n'.join(buf))); buf = []
                res.append(l)
            else:
                buf.append(l)
        if buf:
            res.append(convert('\n'.join(buf)))
        new = '\n'.join(res)
        if new != raw:
            open(p, 'wb').write(new.encode('latin-1'))
            changed += 1
    print('%d files changed' % changed)


if __name__ == '__main__':
    main()
