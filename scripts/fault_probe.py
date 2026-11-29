"""Watch an image go from "waiting for a key" to wherever it goes, via the emulator channel.

The rebuild runs (it never returns to DOS) and its DGROUP is at the runtime segment the link map
predicts, relocated: the map's link-time 606B appears as 688E.  It blocks in the BIOS keyboard wait
(CS=F000:CFA1, the int 16h idle loop) exactly like the original.  What differs is what happens
when the key arrives:

    original   waits at F000:CFA1  ->  key 1  ->  mode 320x400, game running
    rebuild    waits at F000:CFA1  ->  key 1  ->  CS=0000 IP=0005 DS=FFFF

CS=0000 IP=0005 is inside the interrupt vector table, the signature of an exception whose vector
is null - an `int 0` (divide overflow) that jumps to a 0000:0000 handler and executes the IVT bytes,
or an indirect call through a null far pointer. That is a real difference to chase, and this script
is how to chase it: it reports the register set at every transition, so the last valid CS:IP before
the fault is visible.

Usage: python scripts/fault_probe.py <orig|ours> [keys...]
"""

import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "emulator"))
from h import Harn                                          # noqa: E402

TAG = sys.argv[1] if len(sys.argv) > 1 else "ours"
KEYS = sys.argv[2:] or ["1", "enter", "enter", "enter"]

CONF = {
    "orig": os.path.join(ROOT, "tmp", "harness_orig.conf"),
    "ours": os.path.join(ROOT, "tmp", "clean_ours.conf"),
}[TAG]


def regs(h):
    r = h.cmd("regs", resp_wait=0.4)
    out = {}
    for k in ("CS", "DS", "SS", "ES"):
        m = re.search(k + r"=([0-9A-Fa-f]{4})", r)
        out[k] = m.group(1) if m else "?"
    m = re.search(r"ESP=([0-9A-Fa-f]{8})", r)
    out["SP"] = m.group(1)[-4:] if m else "0000"
    m = re.search(r"EIP=([0-9A-Fa-f]{8})", r)
    out["IP"] = m.group(1)[-4:] if m else "?"
    return out


def show(tag, r, h):
    print("  %-14s CS=%s IP=%s DS=%s SS=%s mode=%s"
          % (tag, r["CS"], r["IP"], r["DS"], r["SS"], h.cmd("ping").strip()[-9:]))


def bios_buffer(h):
    """Head and tail of the BIOS keyboard ring buffer: equal means empty."""
    d = h.peek(0x41A, 4)
    if not d or len(d) < 4:
        return None
    return d[0] | (d[1] << 8), d[2] | (d[3] << 8)


def stack_words(h, r):
    idx = int(r.get("SP", "0"), 16)
    d = h.peek((int(r["SS"], 16) << 4) + idx, 24)
    if not d:
        return []
    return [d[k] | (d[k + 1] << 8) for k in range(0, min(24, len(d)), 2)]


p = subprocess.Popen([sys.executable, os.path.join(ROOT, "scripts", "fbov", "run_dosbox.py"),
                      "--conf", CONF, "--wait", "90", "--keep"],
                     stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
pid = int(p.stdout.read().strip() or 0)
try:
    h = Harn()
    time.sleep(7)
    show("before keys", regs(h), h)
    bb = bios_buffer(h)
    print("  BIOS keyboard buffer 40:1A=%s 40:1C=%s  (equal = empty)"
          % (("%04x" % bb[0], "%04x" % bb[1]) if bb else ("?", "?")))
    r0 = regs(h)
    print("  stack top: %s" % " ".join("%04x" % w for w in stack_words(h, r0)))
    prev = None
    for k in KEYS:
        h.cmd("key " + k, resp_wait=0.5)
        time.sleep(1.6)
        r = regs(h)
        show("after key " + k, r, h)
        if r["CS"] == "0000":
            print("  -> control transferred to CS=0000: a null interrupt vector.  The last sane"
                  " state above is where to breakpoint.")
            break
        prev = r
finally:
    if pid:
        subprocess.run(["taskkill", "/PID", str(pid), "/F"], capture_output=True)
