"""Drive the emulator's control channel to sample game state, with no EXE patching.

The modded DOSBox-X exposes a socket API (emulator/harn.py): `ping`, `regs`, `peek <lin> <n>`,
`dump`, `key <name>`.  That is a better instrument than the INT 16h TSR for two reasons: memory is
read from outside the machine (so nothing is patched), and input is injected by the emulator (so a
prompt can be driven however it wants to read the keyboard).

This samples GGameState / GUnitCount / GUnits out of the original's DGROUP while sending keys, and
reports the first point at which init_buffers has run (GUnitCount == 0xF8).

Usage: python scripts/harness_probe.py [max_keypresses]
"""

import os
import re
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "emulator"))
from h import Harn                                    # noqa: E402

MAX = int(sys.argv[1]) if len(sys.argv) > 1 else 12
GGAMESTATE = 0x898E
GUNITS = 0x8995
GUNITCOUNT = 0x8999


def word(h, lin):
    d = h.peek(lin, 2)
    return None if not d or len(d) < 2 else d[0] | (d[1] << 8)


def dgroup_seg(h):
    """DS as the game currently has it - that is where DGROUP lives at run time."""
    r = h.cmd("regs", resp_wait=0.6)
    m = re.search(r"\bDS\s*=\s*([0-9A-Fa-f]{4})", r)
    return int(m.group(1), 16) if m else None


h = Harn()
print("banner:", h.buf.decode(errors="replace").strip()[:80])

print("ping:", h.cmd("ping").strip()[:70])

for step in range(MAX):
    ds = dgroup_seg(h)
    if ds is None:
        print("step %2d: no DS from regs" % step)
        break
    base = ds << 4
    gs = word(h, base + GGAMESTATE)
    uc = word(h, base + GUNITCOUNT)
    gu_lo = word(h, base + GUNITS)
    gu_hi = word(h, base + GUNITS + 2)
    print("step %2d  DS=%04x  GGameState=%-5s GUnitCount=%-5s GUnits=%04x:%04x"
          % (step, ds, gs, uc, gu_hi or 0, gu_lo or 0))
    if uc == 0xF8:
        print("  init_buffers has run (GUnitCount = 0xF8)")
        break
    h.cmd("key enter", resp_wait=0.5)
    time.sleep(1.5)
