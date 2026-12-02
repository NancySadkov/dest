"""Measure the ORIGINAL's heap ceiling from its configuration screen.

`h.peek` returns at most 64 bytes per call, so conventional memory is fetched with the harness
`dump` command and searched for known DGROUP strings to locate DGROUP.  Then, following Turbo C's
layout used by the rebuild's own probe:

    0x85 (unused)   0x87 __heapbase.ofs   0x89 __heapbase.seg
    0x8b __brklvl.ofs   0x8d __brklvl.seg   0x8f __heaptop.ofs   0x91 __heaptop.seg
"""

import os
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "emulator"))
sys.path.insert(0, os.path.join(ROOT, "tmp"))
from h import Harn  # noqa: E402

CONF = os.path.join(ROOT, "tmp", "orig_ours.conf")
WAIT = float(sys.argv[1]) if len(sys.argv) > 1 else 6.0
EMU = os.path.join(ROOT, "emulator")

p = subprocess.Popen([sys.executable, os.path.join(ROOT, "scripts", "fbov", "run_dosbox.py"),
                      "--conf", CONF, "--wait", "8", "--keep"],
                     stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
pid = int(p.stdout.read().strip() or 0)
try:
    h = Harn()
    for _ in range(80):
        if "720x400" in (h.cmd("ping", resp_wait=0.1) or ""):
            break
        time.sleep(0.3)
    time.sleep(WAIT)

    chunks = [(0x10000, 0x20000), (0x30000, 0x20000), (0x50000, 0x20000),
              (0x70000, 0x20000), (0x90000, 0x10000)]
    blob = {}
    for base, length in chunks:
        fn = "mem_%05X.bin" % base
        h.cmd("dump %X %X %s" % (base, length, fn), resp_wait=1.5)
        path = os.path.join(EMU, fn)
        if os.path.exists(path):
            blob[base] = open(path, "rb").read()

    needles = [(b"Sound (1.", 0x5F00), (b"strong.sav\x00", 0x5E30), (b"Demo cancelled.\x00", 0x7165)]
    cands = {}
    for base, data in blob.items():
        for nd, ofs in needles:
            i = data.find(nd)
            while i >= 0:
                lin = base + i
                if (lin - ofs) % 16 == 0:
                    cands.setdefault(ofs, set()).add((lin - ofs) // 16)
                i = data.find(nd, i + 1)
    for ofs, segs in cands.items():
        print("offset %04X found; DGROUP candidates: %s"
              % (ofs, ", ".join("%04X" % s for s in sorted(segs)[:6])))
    if not cands:
        print("no DGROUP candidate found; dumped %d bytes" % sum(len(v) for v in blob.values()))

    for seg in sorted({s for v in cands.values() for s in v}):
        d = h.peek((seg << 4) + 0x85, 14)
        if not d or len(d) < 14:
            continue
        w = [d[i] | d[i + 1] << 8 for i in range(0, 14, 2)]
        hb, hbs = w[1], w[2]
        br, brs = w[3], w[4]
        ht, hts = w[5], w[6]
        print("  DS=%04X heapbase=%04X:%04X brklvl=%04X:%04X heaptop=%04X:%04X"
              % (seg, hbs, hb, brs, br, hts, ht))
        print("         used %d bytes, free (ceiling) %d bytes"
              % ((brs - hbs) * 16 + (br - hb), (hts - brs) * 16 + (ht - br)))
finally:
    if pid:
        subprocess.run(["taskkill", "/PID", str(pid), "/F"], capture_output=True)
