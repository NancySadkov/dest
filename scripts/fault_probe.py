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

**The CPU really is inside our `int 16h`, and the ROM read I once used to deny it was faulty.**

Two measurements settle it, both taken at the spin:

    IVT[0x16]            = A0 CF 00 F0   -> F000:CFA0, a legitimate BIOS handler
    F000:CFA0            = FB FE 38 2D 00 CF 90 90 ...   (sti / inc / sub / ...)

An earlier peek of the same address returned zeros and I concluded the rebuild had jumped into
empty ROM.  That was wrong - the read was faulty; `F000:FFF0` still returned the reset vector
`EA 5B E0 00 F0` in the same run, so peeking ROM does work, and the region genuinely holds code.
The IP walk (CFA6, CFA7, CFB2, ...) is the BIOS keyboard handler polling, i.e. a key wait.

The stack nails the callee: `[SS:13CE] ip=0921 cs=0ACB`, and with the measured load delta
(`DS 688E - link 606B = +0x823`) that is link-time `02A8:0921` = THKS_TEXT, where
`_BIOSREADKEYRAW` sits at `02A8:091D` - so `0x0921` is exactly the instruction after its `int 16h`.
The block is `biosReadKeyRaw`, reached through `biosReadKey` (ovc01_driver.c:48).

**The rebuild's console output never appears - but the write is accepted, so it is not the write.**

Instrumenting `printf` (crtl.c:4478, our own implementation) with scratch-byte markers settles what
happens:

    musDrvExtra[1] = 0x77            printf was entered
    musDrvExtra[2] = 0x21            the int 21h / library write is reached
    musDrvExtra[3] = 0x30            the write returned 48 = the formatted length

So `vsprintf` formats 48 bytes (the "4. Adlib ... Off):" line) and the DOS write accepts all 48.
Nothing lands in video memory: scanning every text page (`B8000..BFFFF`, chars and attributes) for
the text finds none of it. A BIOS teletype (`int 10h ah=0Eh`) issued as the first statement of
`main` also leaves no mark, and the original's own prompt is console-direct (its `OUT.TXT` stays
empty under redirection while the prompt still appears on screen).

Two earlier claims of mine are corrected here, because both were wrong:

  * "the BDA at 0040:0000 is zeroed" - a peek bug: I added 0x400 twice and read 40:0449 instead of
    40:0049.  The BDA is intact: 40:49=03 (mode 3), 40:4A=50 (80 columns), 40:63=D4.
  * "the rebuild jumped into empty ROM at F000:CFA6" - also a bad peek.  `IVT[0x16] = F000:CFA0` and
    that address holds `FB FE 38 2D 00 CF ...`, real BIOS code, with `F000:FFF0` returning the reset
    vector in the same run.

**The actual step-6 blocker is a termination, not a wait.** With the first prompt answered (key `1`),
the rebuild leaves its DGROUP and never reaches the marker after `init_game`:

    before key   DS=6890, musDrvExtra[0] = 0x01   (main entered, init_game not returned)
    after  key   DS=FFFF (HEAD build) / DS=C28E (instrumented build), DGROUP reused

Verified on both the HEAD build (449,018 bytes, DS=FFFF) and an instrumented one (DS=C28E), so the
termination is pre-existing and not caused by any diagnostic.  The marker after `init_game` (0x02)
is never set, so the process dies *inside* `init_game` when the first key arrives - which is why
`GUnits` is never populated and the unit-table comparison cannot run.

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
