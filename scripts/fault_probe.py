"""Watch an image go from "waiting for a key" to wherever it goes, via the emulator channel.

**Is the rebuild's `main` reached?  Yes, and the load delta explains why it looked otherwise.**
`_MAIN` is at link-time `021B:000E` in REBUILT.MAP and DGROUP at `606B`; at run time DGROUP reads
`688E`, so the load delta is `+0x823` and code runs at `021B + 0x823 = 0A3E`.  Setting
`GGameState = 0x1234` as the first statement of `main` and reading `688E:2F13` back returned
`0x1234`, so execution reaches `main` and `DS=688E` really is our DGROUP.  An earlier attempt that
poked `MK_FP(0xB800,0) = 'Z'` and then read `B800:0000` found the DOSBox banner instead - a false
negative from the video page, not evidence that `main` was unreachable.  Probe DGROUP, not video.

With the delta applied, the stack's far return `0a3e:0047` maps to link-time `021B:0047`, i.e.
inside `main` (which starts at `000E`), so the block is downstream of a call made from `main` and
`main`'s own return address is still on the stack - consistent with the call chain
`main -> init_game -> ... -> biosReadKey`.

The original blocks at the sound prompt: it prints `Sound (1. PC Speaker ...)` and waits.
The rebuild blocks in a **blocking** `biosReadKey` before any console output: the BIOS keyboard
ring buffer is empty (`40:1A == 40:1C`), so `biosKeyAvail()` is right and `init_base`'s drain loop
exits immediately; the text buffer still holds the DOSBox banner, so `clrscr()`/`printf` were
never reached.

**CORRECTION - it is not a keyboard wait at all; the rebuild has jumped into empty ROM.**

The `CS=F000:CFA6..CFB2` I had been reading as "the BIOS int 16h idle loop" is not code. Reading the
ROM through the channel and disassembling it shows the region is zeros:

    F000:cfa0  sti
    F000:cfa2  add byte ptr [bx + si], al     <- 00 00
    ...                                          (the whole rest of the range)

The IP walk I observed (CFA6, CFA7, CFA8, CFAB, ... CFB2) is the CPU executing consecutive `00 00`
opcodes, two bytes at a time, through empty ROM. So the rebuild performs a wild far call/jump whose
target is `F000:CFA6` and spins there. That is a crash, not an input wait, and it explains every
symptom at once: no console output, keys having no effect, and the process never returning to DOS.

This invalidates the whole "blocking biosReadKey" line of reasoning, including the ten call sites
eliminated with sentinels - those negatves are still correct measurements, they were just aimed at
the wrong question.

The sentinel work is not wasted, though, and two of its results stand on their own: the method is
sound (scratch byte plus verifying the `C6 06` encoding is in the built image), and the negative
for `stExit`/`stshRead`/`input_folder_name`/`gameProcessKey`/`blitLetter`/`gfxRlePrepare`/
`ovc07_signum`/`sub_OVC04_0001`/`grabLbm`/`constr_drawPieceIcons` says none of those error paths was
entered - consistent with a call through a bad pointer rather than a game-visible error.

Next: find the far call whose target is `F000:CFA6`. The stack holds the caller; the useful probe is
to read `SS:SP` at the spin and look for a `CS:IP` pair with segment near `F000`, then map the offset
into whichever image is loaded there - or, more directly, watch the last valid `CS:IP` before the jump
by sampling at ~50 ms intervals through the channel.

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
