"""Generate the SDL3 port's DOS memory image (tmp/port/gen/port_image.asm) from the Turbo C build.

The port keeps DOS conventional memory as one 1 MiB + 64 KiB arena, `port_image`, laid out like the
rebuild's memory under the state harness: the PSP at 087D, the program loaded at 088D, so each far
data segment (GLOB5/25/35/45_DATA, one per st_globals file) and DGROUP sit at the linear address
they have in DOS.  Their bytes are the rebuild's own initial data, taken from REBUILT.EXE, so every
global the game defines in st_globals*.c is at its DOS offset, next to the same neighbours (the
game reads Ofs/Seg word pairs and runs of them as far pointers and arrays).  Each such global gets
its C name as a public label.  Far pointers stored in that data (the EXE's relocations) become the
native addresses of their targets in the arena; the five that point at C runtime code are left
null.  The port does not compile st_globals*.c.

    python scripts/port_genimage.py [--exe tmp/buildsrc/REBUILT.EXE] [--map tmp/buildsrc/REBUILT.MAP]
    python scripts/port_genimage.py --wasm --out tmp/web/gen     # the browser build's port_image.s
"""
import argparse, glob, os, re, struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOAD_SEG = 0x088D             # load segment of the rebuild under the harness (PSP 087D)
MEM_SIZE = 0x110000
DATA_CLASSES = ('FAR_DATA', 'DATA', 'BSS', 'STACK')
# C runtime state the port's platform layer keeps at the rebuild's addresses (the labels are C
# names in port/src/port_dos.c): the far heap's chain words (in its code segment), the heap break
# and limits, the PSP segment, rand()'s seed (the RAND module's 4 data bytes)
FIXED_SEGS = (0x0040, 0xA000, 0xB800)        # BIOS data area, VGA memory, text screen
CRT_LABELS = [('___FIRST', 'port_crt_first'), ('__BRKLVL', 'port_crt_brklvl'),
              ('__HEAPBASE', 'port_crt_heapbase'), ('__HEAPTOP', 'port_crt_heaptop'),
              ('__PSP', 'port_crt_psp'), ('__OSMAJOR', 'port_crt_osmajor'),
              ('segment:_STACK', 'port_crt_stack'), ('module:RAND', 'port_crt_randseed'),
              ('module:FBRK', 'port_crt_xsize'),
              # gameasm.asm keeps its state in its code segment, in front of these routines
              ('_AUDIO_INIT', 'port_asm_audio_init'), ('_XMS_INIT', 'port_asm_xms_init'),
              ('_EMS_INIT', 'port_asm_ems_init'), ('_EMS_READ', 'port_asm_ems_read'),
              ('_RAND8', 'port_asm_rand8'), ('_IOERRORHNDLRINSTALL', 'port_asm_ioerr_install')]


def crt_module_data(path, module):
    """linear image address of a C runtime module's _DATA bytes (TLINK /s detailed map)"""
    for l in open(path, encoding='latin-1'):
        m = re.match(r'\s*([0-9A-F]{4}):([0-9A-F]{4}) ([0-9A-F]{4}) C=DATA\s+S=_DATA\s+G=DGROUP\s+M=(\w+)', l)
        if m and m.group(4) == module and int(m.group(3), 16):
            return int(m.group(1), 16) * 16 + int(m.group(2), 16)
    return None


def game_globals():
    """names defined at file scope in src/st_globals*.c"""
    names = set()
    for p in glob.glob(os.path.join(ROOT, 'src', 'st_globals*.c')):
        t = open(p, encoding='latin-1').read()
        t = re.sub(r'/\*.*?\*/', '', t, flags=re.S)
        t = re.sub(r'"(?:\\.|[^"\\])*"', '""', t)
        t = '\n'.join(l for l in t.split('\n') if not l.lstrip().startswith('#'))
        depth, buf = 0, []
        for ch in t:
            if ch == '{':
                depth += 1
            elif ch == '}':
                depth -= 1
            elif depth == 0:
                buf.append(ch)
        for st in ''.join(buf).split(';'):
            st = st.strip()
            if not st or st.startswith(('typedef', 'extern')):
                continue
            st = st.split('=')[0].rstrip()                  # the declarator, without its initializer
            while True:                                     # drop trailing [..] / (..) groups and ')'
                t2 = re.sub(r'(\[[^\]]*\]|\([^()]*\))\s*$', '', st).rstrip().rstrip(')').rstrip()
                if t2 == st:
                    break
                st = t2
            ids = [x for x in re.findall(r'[A-Za-z_]\w*', st) if x not in ('far', 'near', 'huge', 'DGFAR', 'const')]
            if len(ids) >= 2:
                names.add(ids[-1])
    return names


def read_map(path):
    segs, pubs = [], {}
    for l in open(path, encoding='latin-1'):
        m = re.match(r'\s*([0-9A-F]{5})H\s+([0-9A-F]{5})H\s+([0-9A-F]{5})H\s+(\w+)\s+(\w+)', l)
        if m:
            segs.append((int(m.group(1), 16), int(m.group(2), 16) + 1, m.group(4), m.group(5)))
        m = re.match(r'\s*([0-9A-F]{4}):([0-9A-F]{4})\s+(?:idle\s+|Abs\s+)?(\w+)\s*$', l)
        if m:
            pubs.setdefault(m.group(3).upper(), int(m.group(1), 16) * 16 + int(m.group(2), 16))
    return segs, pubs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--exe', default=os.path.join(ROOT, 'tmp', 'buildsrc', 'REBUILT.EXE'))
    ap.add_argument('--map', default=os.path.join(ROOT, 'tmp', 'buildsrc', 'REBUILT.MAP'))
    ap.add_argument('--out', default=os.path.join(ROOT, 'tmp', 'port', 'gen'))
    ap.add_argument('--wasm', action='store_true', help='port_image.s for the browser build instead')
    a = ap.parse_args()
    exe = open(a.exe, 'rb').read()
    nrel, hdr, relo = struct.unpack_from('<H', exe, 6)[0], struct.unpack_from('<H', exe, 8)[0], struct.unpack_from('<H', exe, 0x18)[0]
    img = bytearray(exe[hdr * 16:])
    segs, pubs = read_map(a.map)
    data = [(s, e) for s, e, name, cls in segs if cls in DATA_CLASSES and e > s]
    lo, hi = min(s for s, e in data), max(e for s, e in data)
    base = LOAD_SEG * 16
    # relocated far pointers inside the data
    ptrs = {}
    for i in range(nrel):
        off, seg = struct.unpack_from('<HH', exe, relo + 4 * i)
        lin = seg * 16 + off
        if lo <= lin < hi and lin >= 2:
            tseg = struct.unpack_from('<H', img, lin)[0] if lin + 2 <= len(img) else 0
            toff = struct.unpack_from('<H', img, lin - 2)[0]
            t = tseg * 16 + toff
            ptrs[lin - 2] = (base + t) if lo <= t < hi else None
        elif lin + 2 <= lo:                       # a segment fixup in the code: as DOS loads it
            struct.pack_into('<H', img, lin, (struct.unpack_from('<H', img, lin)[0] + LOAD_SEG) & 0xFFFF)
    # far pointers to fixed DOS addresses (BIOS data area, VGA, text screen) carry no relocation:
    # the C declarations say which globals hold one
    for path in sorted(glob.glob(os.path.join(ROOT, 'src', 'st_globals*.c'))):
        for m in re.finditer(r'\bfar_t\s+(\w+)\s*=\s*\{\s*(0x[0-9A-Fa-f]+|\d+)\s*,\s*(0x[0-9A-Fa-f]+|\d+)\s*\}',
                             open(path, encoding='latin-1').read()):
            seg = int(m.group(3), 0)
            if seg in FIXED_SEGS:
                at = pubs.get('_' + m.group(1).upper())
                if at is None:
                    raise SystemExit('fixed far pointer %s not in the map' % m.group(1))
                ptrs[at] = seg * 16 + int(m.group(2), 0)
    names = game_globals()
    labels, missing = {}, []
    for n in sorted(names):
        lin = pubs.get('_' + n.upper())
        if lin is None:                           # TLINK cut long names short
            cands = [k for k in pubs if len(k) >= 30 and ('_' + n.upper()).startswith(k)]
            lin = pubs[max(cands, key=len)] if cands else None
        if lin is None or not lo <= lin < hi:
            missing.append(n)
        else:
            labels.setdefault(lin, []).append(n)
    if missing:
        raise SystemExit('globals not found in the map data segments: %s' % ', '.join(missing[:30]))
    for crt, label in CRT_LABELS:
        if crt.startswith('segment:'):
            lin = next((s for s, e, name, cls in segs if name == crt[8:]), None)
        elif crt.startswith('module:'):
            lin = crt_module_data(a.map, crt[7:])
        else:
            lin = pubs.get(crt)
        if lin is None:
            raise SystemExit('C runtime symbol %s not in the map' % crt)
        labels.setdefault(lin, []).append(label)
    os.makedirs(a.out, exist_ok=True)
    names_all = sorted(set(x for l in labels.values() for x in l))
    # MASM for the Windows build (cdecl names take a leading underscore), LLVM's wasm assembler for
    # the browser build (port/build_web.py)
    if a.wasm:
        starts = sorted(base + k for k in labels) + [MEM_SIZE]
        size = {}
        for k, l in labels.items():
            nxt = next(x for x in starts if x > base + k)
            for n in l:
                size[n] = nxt - (base + k)
        fmt = dict(head=['# generated by scripts/port_genimage.py from %s - do not edit' % os.path.basename(a.exe),
                         '\t.section .data.port_image,"",@', '\t.globl port_image', '\t.p2align 4', 'port_image:'],
                   public='\t.globl %s', label='%s:', zeros='\t.zero %d', bytes='\t.byte ', byte='%d',
                   ptr='\t.int32 port_image+0x%X', null='\t.int32 0',
                   tail=['\t.size port_image, %d' % MEM_SIZE] + ['\t.size %s, %d' % (n, size[n]) for n in names_all],
                   file='port_image.s', newline='\n')
    else:
        fmt = dict(head=['; generated by scripts/port_genimage.py from %s - do not edit' % os.path.basename(a.exe),
                         '.386', '.model flat', 'PUBLIC _port_image', 'PORTIMG SEGMENT PARA PUBLIC \'DATA\'',
                         '_port_image LABEL BYTE'],
                   public='PUBLIC _%s', label='_%s LABEL BYTE', zeros='    db %d dup(0)', bytes='    db ',
                   byte='%03Xh', ptr='    dd _port_image+0%Xh', null='    dd 0', tail=['PORTIMG ENDS', 'END'],
                   file='port_image.asm', newline='\r\n')
    out = list(fmt['head'])
    w = out.append
    pos = 0                                       # arena offset written so far
    def zeros(n):
        nonlocal pos
        if n > 0:
            w(fmt['zeros'] % n)
            pos += n
    for n in names_all:
        w(fmt['public'] % n)
    row = []
    def flush():
        nonlocal pos
        if row:
            w(fmt['bytes'] + ','.join(fmt['byte'] % b for b in row))
            pos += len(row)
            row.clear()
    zeros(base)                                   # below the program: PSP and DOS (built at run time)
    lin = 0                                       # the code too: the harness reads the far heap's
    while lin < hi:                               # variables and code in it
        if lin in labels:
            flush()
            for n in labels[lin]:
                w(fmt['label'] % n)
        if lin in ptrs:
            flush()
            t = ptrs[lin]
            w(fmt['ptr'] % t if t is not None else fmt['null'])
            pos += 4
            lin += 4
            continue
        row.append(img[lin] if lin < len(img) else 0)
        lin += 1
        if len(row) == 16:
            flush()
    flush()
    zeros(MEM_SIZE - pos)
    out += fmt['tail']
    open(os.path.join(a.out, fmt['file']), 'w', newline=fmt['newline']).write('\n'.join(out) + '\n')
    print('image: code+data 00000-%05X (data from %05X) at arena %05X, %d labels, %d pointers (%d null)' % (
        hi, lo, base, sum(len(v) for v in labels.values()), len(ptrs), sum(1 for v in ptrs.values() if v is None)))


if __name__ == '__main__':
    main()
