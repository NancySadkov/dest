#!/usr/bin/env python3
"""State-comparison harness (AGENTS.md step 6): run STRONG.EXE or REBUILT.EXE headless in the
modded DOSBox-X, drive a deterministic scenario, sample game / UI / video / audio / music state at
game-level sync points, and compare two runs category by category.

    python scripts/stateharn.py run     --exe game/STRONG.EXE --scenario scripts/scenarios/demo.scn --out tmp/sh/origA
    python scripts/stateharn.py run     --exe tmp/buildsrc/REBUILT.EXE --map tmp/buildsrc/REBUILT.MAP ...
    python scripts/stateharn.py compare tmp/sh/origA tmp/sh/origB
    python scripts/stateharn.py pair    --a game/STRONG.EXE --b game/STRONG.EXE --scenario ... --out tmp/sh/oo

See doc/state_harness.md for the scenario language, the categories and the normalisation rules.
"""

import argparse
import csv
import glob
import io
import json
import os
import queue
import re
import shutil
import socket
import struct
import subprocess
import sys
import threading
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EMU = os.path.join(ROOT, "emulator", "dosbox-x-mod.exe")
GAME = os.path.join(ROOT, "game")
AUDIT = os.path.join(ROOT, "audit")
DG_ORIG = 0x2410            # Ghidra segment of the original's DGROUP
MEM_SIZE = 0xA0000          # conventional memory, dumped whole at every sample
BDA_TICKS = 0x46C
BDA_KB_HEAD, BDA_KB_TAIL, BDA_KB_START, BDA_KB_END = 0x41A, 0x41C, 0x480, 0x482


# ---------------------------------------------------------------------------------------------
# emulator control channel

class HarnError(Exception):
    pass


class Emu:
    """One modded DOSBox-X process and its TCP control channel.

    The harness answers each command with a line ("OK ...", "DATA ...", "ERR ...") and reports a
    breakpoint asynchronously ("HALT: ..." + register dump).  A reader thread splits the stream
    into lines; commands wait for the reply they expect, halts are waited for separately.
    """

    def __init__(self, port, log=None):
        self.port = port
        self.proc = None
        self.sock = None
        self.lines = queue.Queue()
        self.halts = queue.Queue()
        self.dump_done = threading.Event()
        self.log = log
        self.halted = False
        self._pending = []          # lines read while waiting for something else

    # -- process ---------------------------------------------------------------------------
    def launch(self, conf, cwd, extra_env=None):
        env = os.environ.copy()
        env.update(extra_env or {})
        env["SDL_VIDEODRIVER"] = "dummy"
        env["SDL_AUDIODRIVER"] = "dummy"
        env["HARNPORT"] = str(self.port)
        flags = 0x08000000 if os.name == "nt" else 0          # CREATE_NO_WINDOW
        self.proc = subprocess.Popen([EMU, "-noconsole", "-conf", conf], cwd=cwd, env=env,
                                     creationflags=flags, stdout=subprocess.DEVNULL,
                                     stderr=subprocess.DEVNULL)
        t0 = time.time()
        while time.time() - t0 < 30:
            if self.proc.poll() is not None:
                raise HarnError("emulator exited during start-up (port %d busy?)" % self.port)
            try:
                self.sock = socket.create_connection(("127.0.0.1", self.port), timeout=2)
                break
            except OSError:
                time.sleep(0.2)
        else:
            raise HarnError("no harness on port %d" % self.port)
        self.sock.settimeout(None)
        threading.Thread(target=self._reader, daemon=True).start()
        self._wait_line(lambda l: l.startswith("HARNESS ready"), 10)

    def close(self):
        try:
            if self.sock:
                self.sock.close()
        except OSError:
            pass
        if self.proc and self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(timeout=5)
            except Exception:
                self.proc.kill()

    def alive(self):
        return self.proc is not None and self.proc.poll() is None

    # -- socket ----------------------------------------------------------------------------
    def _reader(self):
        buf = b""
        while True:
            try:
                d = self.sock.recv(65536)
            except OSError:
                break
            if not d:
                break
            buf += d
            while b"\n" in buf:
                line, buf = buf.split(b"\n", 1)
                s = line.decode("latin-1").rstrip("\r")
                if self.log:
                    self.log.write("< " + s + "\n")
                if s.startswith("HALT:"):
                    self.dump_done.clear()
                    self.halts.put(s)
                self.lines.put(s)
                if "(send 'run' to continue" in s:
                    self.dump_done.set()
        self.lines.put(None)

    def _wait_line(self, pred, timeout):
        deadline = time.time() + timeout
        while True:
            left = deadline - time.time()
            if left <= 0:
                raise HarnError("timeout waiting for harness reply")
            try:
                s = self.lines.get(timeout=left)
            except queue.Empty:
                continue
            if s is None:
                raise HarnError("harness connection closed (emulator died?)")
            if pred(s):
                return s

    def send(self, c):
        # every command waits for its own reply, so anything still queued is stale (the
        # register dump that follows a HALT, RESUMED, ...)
        try:
            while True:
                if self.lines.get_nowait() is None:
                    self.lines.put(None)
                    break
        except queue.Empty:
            pass
        if self.log:
            self.log.write("> " + c + "\n")
        self.sock.sendall((c + "\n").encode("latin-1"))

    def cmd(self, c, expect=("OK",), timeout=30):
        self.send(c)
        s = self._wait_line(lambda l: l.startswith(expect) or l.startswith("ERR"), timeout)
        if s.startswith("ERR") and "ERR" not in expect:
            raise HarnError("%s -> %s" % (c, s))
        return s

    # -- memory (CPU halted: heavy commands execute at once) -------------------------------
    def peek(self, lin, n):
        out = b""
        while len(out) < n:
            k = min(64, n - len(out))
            s = self.cmd("peek %X %u" % (lin + len(out), k), expect=("DATA",))
            out += bytes.fromhex(s[4:].replace(" ", ""))
        return out

    def w16(self, lin):
        return struct.unpack("<H", self.peek(lin, 2))[0]

    def w32(self, lin):
        return struct.unpack("<I", self.peek(lin, 4))[0]

    def poke8(self, lin, v):
        self.cmd("pokeb %X %X" % (lin, v & 0xFF))

    def poke16(self, lin, v):
        self.poke8(lin, v)
        self.poke8(lin + 1, v >> 8)

    def poke32(self, lin, v):
        self.cmd("poked %X %X" % (lin, v & 0xFFFFFFFF))

    def dump(self, lin, n, path):
        self.cmd("dump %X %X %s" % (lin, n, path), expect=("OK dump",), timeout=60)

    def regs(self):
        self.send("regs")
        # A breakpoint halt prints its own register dump, whose tail may still be queued.
        # Collect one complete dump: start over at every EAX line, finish at EFLAGS.
        got = {}
        while not ("EAX" in got and "EFLAGS" in got):
            s = self._wait_line(lambda l: "=" in l and l[:3] in ("EAX", "ESI", "EIP", "EFL"), 20)
            if s.startswith("EAX"):
                got = {}
            for k, v in re.findall(r"([A-Z]+)=([0-9A-F]+)", s):
                got.setdefault(k, int(v, 16))
        return got

    # -- execution -------------------------------------------------------------------------
    def run(self):
        while not self.halts.empty():
            self.halts.get_nowait()
        self.send("run")
        self.halted = False

    def wait_halt(self, timeout):
        """Block until a breakpoint halts the CPU; returns the HALT text."""
        deadline = time.time() + timeout
        while True:
            if not self.alive():
                raise HarnError("emulator exited")
            try:
                s = self.halts.get(timeout=min(1.0, max(0.01, deadline - time.time())))
                self.halted = True
                # The register dump that follows HALT arrives a little later and could interleave
                # with the next command's reply: wait for its closing "(send 'run' ...)" line.
                self.dump_done.wait(2.0)
                return s
            except queue.Empty:
                if time.time() > deadline:
                    raise HarnError("timeout: no halt within %ds" % timeout)

    def halt(self):
        self.send("halt")
        return self.wait_halt(30)


# ---------------------------------------------------------------------------------------------
# run directory + emulator configuration (identical for every executable)

GAME_FILES = ("STRONG.DAT", "STRONG.FLI", "DIR.TXT", "debug.txt")

# HGATE.COM: the start barrier.  It sleeps in HLT until the harness sets the word at 0000:04F0
# (BIOS inter-application area) during an IRQ0, then exits to let the shell start the game.  The
# harness releases it at a fixed IRQ0 index counted from power-on (see Runner.boot), so the game
# starts at the same absolute emulated instant in every run: PIT, VGA, mixer and DSP phases match.
#   xor ax,ax / mov es,ax / l: sti / hlt / cmp word es:[4F0],0 / je l / mov word es:[4F0],0 /
# Before it exits it clears all memory from 64K above itself to the top of conventional memory
# (the game's image covers what is below), so heap bytes the game allocates and never writes hold
# zero in every run instead of whatever the boot left there:
#   cli / mov bx,cs / add bx,1000h / mov dx,[2] / xor ax,ax / cld /
#   f: cmp bx,dx / jae d / mov es,bx / xor di,di / mov cx,8 / rep stosw / inc bx / jmp f /
#   d: sti / mov dx,<bytes> / int 27h      (not INT 21h: the harness watches that for the game)
# It ends by staying resident with a chosen size (gate_com).  The two executables of a pair differ
# in size; the smaller one gets the difference as padding below it, so both programs end at the
# same address: the far heap that follows has the same segment numbers and the same free memory
# in both runs.  That matters beyond tidiness - the game reads a few words outside its arrays
# (far-heap block headers, which hold segment numbers) and acts on them.
HGATE_COM = (b"\x31\xC0\x8E\xC0\xFB\xF4\x26\x83\x3E\xF0\x04\x00\x74\xF6"
             b"\x26\xC7\x06\xF0\x04\x00\x00"
             b"\xFA\x8C\xCB\x81\xC3\x00\x10\x8B\x16\x02\x00\x31\xC0\xFC"
             b"\x3B\xDA\x73\x0C\x8E\xC3\x31\xFF\xB9\x08\x00\xF3\xAB\x43\xEB\xF0"
             b"\xFB")
GATE_KEEP = 0x20                            # paragraphs HGATE itself needs (PSP + code)


def gate_com(pad=0):
    """HGATE.COM that stays resident with `pad` extra paragraphs."""
    if GATE_KEEP + pad > 0xFFF:
        raise HarnError("executables differ by more than INT 27h can pad")
    return HGATE_COM + b"\xBA" + struct.pack("<H", (GATE_KEEP + pad) * 16) + b"\xCD\x27"
GATE_FLAG = 0x4F0
MAX_COUNTED = 12                            # `count` routines (16 code breakpoints in all)
CLOCK_STALL = 8                             # real ticks without the awaited event = a timer wait
CLOCK_JUMP = 1000                           # ticks; longer than any wait in the game
PIT_PERIOD = 65536.0 / 1193182.0            # seconds between IRQ0s at the BIOS rate


CONF = """[sdl]
output = surface
autolock = false
[dosbox]
machine = svga_s3
memsize = 16
vmemsize = 1
synchronize time = false
fastbioslogo = true
[cpu]
core = normal
cputype = 386
cycles = fixed {cycles}
turbo = {turbo}
stop turbo on key = false
[dos]
xms = {xms}
ems = {ems}
umb = false
hard drive data rate limit = 0
[mixer]
nosound = true
rate = 22050
[sblaster]
sbtype = {sbtype}
sbbase = 220
irq = 7
dma = 1
hdma = 5
oplmode = {oplmode}
[midi]
mididevice = none
[speaker]
pcspeaker = true
[autoexec]
mount c {drive}
c:
echo HARNESS-WAIT
HGATE.COM
STRONG.EXE {args}
echo done > DONE.FLG
"""


def shell_rows_blank(text):
    """The text screen with the rows of the harness's own batch blanked: once the game has
    ended, DOS goes on with the batch (`echo done > DONE.FLG` and the prompt after it), which is
    not the game's output and which the port, having no shell, does not show."""
    if not text:
        return text
    t = bytearray(text)
    for r in range(len(t) // 160):
        if bytes(t[r * 160:r * 160 + 48:2]) == b"C:\\>echo done > DONE.FLG":
            t[r * 160:] = b" \x07" * ((len(t) - r * 160) // 2)
            break
    return bytes(t)


def drive_files(drive):
    """{relative name: [size, sha1]} of every file on the run's C: drive when the run ended (the
    executable, the start gate and the batch's DONE.FLG excepted): what the game wrote - saves, configuration, high
    scores - is compared like any other state."""
    import hashlib
    out = {}
    if not drive or not os.path.isdir(drive):
        return out
    for root, _, names in os.walk(drive):
        for n in names:
            rel = os.path.relpath(os.path.join(root, n), drive).replace(os.sep, "/").upper()
            if rel in ("STRONG.EXE", "HGATE.COM", "DONE.FLG"):
                continue
            d = open(os.path.join(root, n), "rb").read()
            out[rel] = [len(d), hashlib.sha1(d).hexdigest()]
    return out


def prepare_rundir(out, exe, cycles, args, turbo=True, pad=0, sbtype="sb16", oplmode="opl2",
                   xms="false", ems="false", assets=""):
    drive = os.path.join(out, "drive")
    if os.path.isdir(drive):
        shutil.rmtree(drive)
    os.makedirs(drive)
    shutil.copyfile(exe, os.path.join(drive, "STRONG.EXE"))     # the name the game expects
    for n in GAME_FILES:
        p = os.path.join(GAME, n)
        if os.path.exists(p):
            shutil.copy2(p, os.path.join(drive, n))
    open(os.path.join(drive, "HGATE.COM"), "wb").write(gate_com(pad))
    shutil.copytree(os.path.join(GAME, "STRONG.SAV"), os.path.join(drive, "STRONG.SAV"))
    if assets:                                     # extra files for the run (`set assets`)
        shutil.copytree(os.path.join(ROOT, assets), drive, dirs_exist_ok=True)
    conf = os.path.join(out, "dosbox.conf")
    io.open(conf, "w", encoding="ascii", newline="\r\n").write(
        CONF.format(cycles=cycles, drive=drive, args=args, turbo="true" if turbo else "false",
                    sbtype=sbtype, oplmode=oplmode, xms=xms, ems=ems))
    return drive, conf


# ---------------------------------------------------------------------------------------------
# keyboard: keys go straight into the BIOS keyboard ring (0040:001E..003D).  Both executables read
# keys through INT 16h / the ring pointers, so this is exact and independent of host timing.

SCAN = {
    "esc": (0x01, 0x1B), "escape": (0x01, 0x1B), "enter": (0x1C, 0x0D), "return": (0x1C, 0x0D),
    "space": (0x39, 0x20), "tab": (0x0F, 0x09), "backspace": (0x0E, 0x08),
    "up": (0x48, 0), "down": (0x50, 0), "left": (0x4B, 0), "right": (0x4D, 0),
    "home": (0x47, 0), "end": (0x4F, 0), "pgup": (0x49, 0), "pgdn": (0x51, 0),
    "ins": (0x52, 0), "del": (0x53, 0),
}
for _i in range(10):
    SCAN["f%d" % (_i + 1)] = (0x3B + _i, 0)
_ROW = {"1234567890-=": 0x02, "qwertyuiop[]": 0x10, "asdfghjkl;'`": 0x1E, "\\zxcvbnm,./": 0x2B}
_SHIFTED = dict(zip('!@#$%^&*()_+{}:"~|<>?', "1234567890-=[];'`\\,./"))
CHAR_SCAN = {}
for _row, _base in _ROW.items():
    for _k, _c in enumerate(_row):
        CHAR_SCAN[_c] = _base + _k
for _c in "abcdefghijklmnopqrstuvwxyz":
    SCAN["alt+" + _c] = (CHAR_SCAN[_c], 0)


def key_word(name):
    """BIOS key word (scan << 8 | ascii) for a key name or a single character."""
    if name in SCAN:
        sc, asc = SCAN[name]
        return sc << 8 | asc
    if name.startswith("0x"):
        return int(name, 16)
    if len(name) == 1:
        c = name
        if c == " ":
            return 0x3920
        base = c.lower() if c.isalpha() else _SHIFTED.get(c, c)
        if base not in CHAR_SCAN:
            raise ValueError("no scancode for %r" % c)
        return CHAR_SCAN[base] << 8 | ord(c)
    raise ValueError("unknown key %r" % name)


def bda_push_key(emu, word):
    start, end = emu.w16(BDA_KB_START), emu.w16(BDA_KB_END)
    head, tail = emu.w16(BDA_KB_HEAD), emu.w16(BDA_KB_TAIL)
    nxt = tail + 2
    if nxt >= end:
        nxt = start
    if nxt == head:
        raise HarnError("BIOS keyboard buffer full")
    emu.poke16(0x400 + tail, word)
    emu.poke16(BDA_KB_TAIL, nxt)


# ---------------------------------------------------------------------------------------------
# state inventory: one row per state_map.tsv symbol (plus the DGROUP BSS rows from
# dgroup_data.csv that state_map does not list, plus the original's code-segment state).  The rows
# are defined by the ORIGINAL's tables and are the same for every executable; each executable
# resolves them to its own addresses (Layout).

RUNTIME_SEGS = {0x225D, 0x2270, 0x2271, 0x2272, 0x2CA0, 0x2CA1}    # VROOMM manager + CRT data
UI_RE = re.compile(
    r"^(Mice|Mouse|mouse|CFG_Mice|Menu|menu|GMenu|Highlight|BlitRects|CrossBlit|ScreenMode|"
    r"GPaused|MsgShown|keyboardInputMode|promptRect|TextBlit|messageDelay|MessageDelay|Cancelled|"
    r"DrawBusy|noAnimBlit|lowerScreenRect|fullWidthRect|panelClipRect|agentClipRect|upperText|"
    r"worldMenuLabels|GGameState|BlitLetterType|InputEvent|rightButton|mapDirty|menuBarShown|"
    r"msgFormat|selectedPartyIndex|GameRunning)")
AUDIO_RE = re.compile(r"^(Audio|audio|DIG|Sfx|sfx|CurSfx|CurrentlyPlayingSfx|gameasm_audio)")
MUSIC_RE = re.compile(r"^(Mus|MUS|Mid|MID|CurMusicType|CurrentTrack|FM)")
# BattleDelay: agnt_drawCursorFrame's frame skip (the arena moves at every third call while it
# animates), a count of calls of a loop the clock paces, like BlitFrame
TIMING_RE = re.compile(r"(Tick|tick|Cycle|Deadline|^InputEventTime|^GTimeHi|^GDailyTimeCounter|^FlashToggle$|^BlitFrame$|^CrossBlitCount2$|^BattleDelay$)")
# (CrossBlitCount2 counts the idle loop's passes modulo 3; where a sample falls in that is chance
# unless the sample is taken at a call of the loop's own routines.)
# Palette entries minimap_flashPalette toggles every 9 ticks while the game idles (a blink).
FLASH_PALETTE = (0xEB, 0xEE, 0xEF)
CONTROL_CATS = ("game", "ui", "video", "audio", "music", "io")          # divergence here = failure
INFO_CATS = ("timing", "runtime", "const", "driver")                          # reported, not a failure

# The original's hand-written helpers keep state in code segment 1000 (src/decompiled/gameasm.asm);
# each item is located in the other executable relative to the public routine that follows it.
CODE_STATE = [  # name, original 1000:offset, size, anchor routine, category
    ("gameasm_audio_init_vec", 0x0264, 4, "audio_init", "audio"),
    ("gameasm_audio_done_vec", 0x0268, 4, "audio_init", "audio"),
    ("gameasm_xms_entry", 0x02B1, 4, "xms_init", "runtime"),
    ("gameasm_xms_kb", 0x02B5, 2, "xms_init", "game"),
    ("gameasm_xms_hnd", 0x02B7, 2, "xms_init", "game"),
    ("gameasm_xms_move", 0x02B9, 16, "xms_init", "game"),
    ("gameasm_ems_hnd", 0x04B1, 2, "ems_init", "game"),
    ("gameasm_ems_move", 0x05B3, 18, "ems_memmove1", "game"),
    ("gameasm_rnd_out", 0x06F2, 1, "rand8", "game"),
    ("gameasm_rnd_state", 0x06F3, 5, "rand8", "game"),
    ("gameasm_ioerr_retry", 0x076E, 2, "ioErrorHndlrInstall", "runtime"),
    ("gameasm_ioerr_code", 0x0770, 2, "ioErrorHndlrInstall", "runtime"),
    ("gameasm_ioerr_saved", 0x0772, 4, "ioErrorHndlrInstall", "runtime"),
]

# typed heap tables: (pointer global, count global, stride, [(field, offset, size)])
HEAP_TABLES = [
    ("GUnits", "GUnitCount", 9, [("bldType", 0, 1), ("level", 1, 1), ("unitType", 2, 1),
                                 ("flags", 3, 1), ("x", 4, 2), ("y", 6, 2), ("timer", 8, 1)]),
]

IDENT = re.compile(r"[A-Za-z_$@?][\w$@?]*")


def categorize(seg, name, kind):
    if seg in RUNTIME_SEGS or name.startswith("_") or name in (
            "DGROUP", "DATASEG", "errno", "stdout", "stderr", "directvideo", "PSPEnv",
            "GSTARTX_SavedVectors", "BDA_DailyTimeCounter", "brk_normalize_xsize") \
            or name.startswith(("vprint", "InitStart", "ExitStart", "InitEnd", "crtInit",
                                "edata", "FBOV_header")):
        return "runtime"
    if name.startswith(("s_", "u_")):          # string literals (and words inside them)
        return "const"
    if TIMING_RE.search(name):
        return "timing"
    if UI_RE.match(name):
        return "ui"
    if AUDIO_RE.match(name):
        return "audio"
    if MUSIC_RE.match(name):
        return "music"
    return "game"


# The original's far data segments (each paragraph aligned, DGROUP follows the last).
FAR_DATA_SEGS = (0x1529, 0x1539, 0x16B3, 0x1703, 0x1726, 0x17F8, 0x195D, 0x1EF4, 0x217A, 0x218E,
                 0x21B1, 0x21F2, 0x222B, 0x224A)
DG_STATE_START = 0x94          # DGROUP below this is the C start-up's own (copyright, vectors)


class Row:
    __slots__ = ("key", "seg", "ofs", "size", "name", "kind", "cat", "base", "delta")

    def __init__(self, seg, ofs, size, name, kind, cat=None):
        self.seg, self.ofs, self.size, self.name, self.kind = seg, ofs, size, name, kind
        self.key = "%04x:%04x %s" % (seg, ofs, name)
        self.cat = cat or categorize(seg, name, kind)
        m = IDENT.match(name)
        self.base = m.group(0) if m else name
        self.delta = 0


def load_rows():
    rows = []
    seen_dg = set()
    for line in io.open(os.path.join(AUDIT, "state_map.tsv"), encoding="latin-1").read().splitlines()[1:]:
        f = line.split("\t")
        if len(f) < 6:
            continue
        seg, ofs, size = int(f[0], 16), int(f[1], 16), int(f[2])
        rows.append(Row(seg, ofs, size, f[3], f[5]))
        if seg in (DG_ORIG, 0x2CA0, 0x2CA1):
            seen_dg.add((seg - DG_ORIG) * 16 + ofs)
    for r in csv.DictReader(io.open(os.path.join(AUDIT, "dgroup_data.csv"), encoding="latin-1",
                                    errors="replace")):
        ofs = int(r["offset"], 16)
        if ofs >= 0x8900 and ofs not in seen_dg:        # BSS that state_map does not list
            kind = "farptr" if "*" in r["decl"] or "far_t" in r["decl"] else "scalar"
            rows.append(Row(DG_ORIG, ofs, max(1, int(r["length"])), r["name"], kind))
    # bytes of the data segments that no row names: compared all the same
    cover = {}
    for r in rows:
        cover.setdefault(r.seg, []).append((r.ofs, r.size))
    for i, seg in enumerate(FAR_DATA_SEGS):
        end = ((FAR_DATA_SEGS[i + 1] if i + 1 < len(FAR_DATA_SEGS) else DG_ORIG) - seg) * 16
        if seg == 0x224A:
            end = 0x130                            # the overlay manager's own data follows
        pos = 0
        for o, n in sorted(cover.get(seg, [])) + [(end, 0)]:
            if o > pos:
                rows.append(Row(seg, pos, o - pos, "unnamed_%04x_%04x" % (seg, pos), "scalar",
                                "audio" if seg in (0x1703, 0x218E) else "game"))
            pos = max(pos, o + n)
    pos, before = 0, None                          # a gap after a C runtime item is its tail
    for r in sorted((r for r in rows if r.seg == DG_ORIG), key=lambda r: r.ofs):
        if r.ofs > pos and pos >= DG_STATE_START:
            rows.append(Row(DG_ORIG, pos, r.ofs - pos, "unnamed_2410_%04x" % pos, "scalar",
                            "runtime" if before == "runtime" else None))
        if r.ofs + r.size >= pos:
            pos, before = r.ofs + r.size, r.cat
    for name, ofs, size, anchor, cat in CODE_STATE:
        rows.append(Row(0x1000, ofs, size, name, "scalar", cat))
    # base-relative offsets (element views such as `Agnts[0].y` resolve through `Agnts`)
    origaddr = {}
    for r in rows:
        if r.name == r.base:
            origaddr.setdefault(r.base.upper(), (r.seg, r.ofs))
    for line in io.open(os.path.join(AUDIT, "symbols.tsv"), encoding="latin-1").read().splitlines()[1:]:
        f = line.split("\t")
        if len(f) >= 3 and re.match(r"^[0-9a-f]{4}:[0-9a-f]{4}$", f[0]) and IDENT.fullmatch(f[2]):
            s, o = f[0].split(":")
            origaddr.setdefault(f[2].upper(), (int(s, 16), int(o, 16)))
    for r in rows:
        b = origaddr.get(r.base.upper())
        if b and b[0] == r.seg and b[1] <= r.ofs:
            r.delta = r.ofs - b[1]
        elif r.name != r.base:
            r.base = None                     # no usable base: only the exact name can resolve
    for name, ofs, size, anchor, cat in CODE_STATE:
        pass
    return rows


def code_state_row(name):
    for n, ofs, size, anchor, cat in CODE_STATE:
        if n == name:
            return ofs, anchor
    return None


# ---------------------------------------------------------------------------------------------
# per-executable layout: where each row, routine and static symbol lives, as an offset from the
# load image base (run-time linear = load segment * 16 + image offset)

AUTOGEN = re.compile(r"^(DAT|LAB|PTR|FUN|SUB|switchD|caseD|s|u|ram|BYTE|WORD|DWORD|EXT)_")


def exe_need(path):
    """Paragraphs the executable occupies once loaded (load image + minimum allocation)."""
    import struct
    d = open(path, "rb").read(0x1C)
    lastp, pages, nrel, hdr, minal = struct.unpack_from("<HHHHH", d, 2)
    img = pages * 512 - ((512 - lastp) if lastp else 0) - hdr * 16
    return (img + 15) // 16 + minal


def exe_image_size(path):
    h = open(path, "rb").read(32)
    cblp, cp, _, cparhdr = struct.unpack("<HHHH", h[2:10])
    return cp * 512 - ((512 - cblp) if cblp else 0) - cparhdr * 16


def _load_aliases():
    out = {}
    p = os.path.join(ROOT, "audit", "aliases.tsv")
    if os.path.exists(p):
        for line in io.open(p, encoding="latin-1"):
            f = line.split()
            if len(f) == 2 and not line.startswith("#") and f[1].count(":") == 1:
                sg, of = (int(x, 16) for x in f[1].split(":"))
                out[(sg, of)] = f[0]
    return out


ALIASES = _load_aliases()


class Layout:
    def __init__(self, kind, exe, mapfile=None):
        self.kind = kind
        self.sym = {}            # upper-case name -> image offset (data + code)
        self.far = {}            # upper-case name -> (segment paragraph in the image, offset)
        self.tags = {}           # "_2410_XXXX" address tags (rebuild names carrying them)
        self._stubs = None       # original: overlay stub of each function (see stub())
        self._ovl = None         # original: module and offset of each overlaid function (ovl())
        self._stubpara = None    # original: stub segment of each entry stub (stub_para())
        self._cache, self._anchors = {}, None      # resolve() results; named rows per segment
        self.stubsegs = {}       # rebuild: paragraph -> size of each overlay stub segment
        if kind == "orig":
            self._load_orig()
        else:
            self._load_map(mapfile)
        self.symlist = sorted((o, n) for n, o in self.sym.items() if o < self.static_end)
        g = self.far.get("GGAMESTATE") or self.far.get("GUNITS")
        self.dgroup_para = g[0] if g else (DG_ORIG - 0x1000)
        self._symofs = [o for o, n in self.symlist]

    # original: audit tables, Ghidra segment numbering (image offset = (seg - 0x1000) * 16 + ofs)
    def _load_orig(self):
        def add(name, seg, ofs):
            if seg < 0x2D63:                  # Ghidra places overlay code above DGROUP's BSS
                self.sym.setdefault(name.upper(), (seg - 0x1000) * 16 + ofs)
                self.far.setdefault(name.upper(), (seg - 0x1000, ofs))
        for line in io.open(os.path.join(AUDIT, "functions.tsv"), encoding="latin-1").read().splitlines()[1:]:
            f = line.split("\t")
            if re.match(r"^[0-9a-f]{4}:[0-9a-f]{4}$", f[0]):
                s, o = f[0].split(":")
                add(f[2], int(s, 16), int(o, 16))
        for r in load_rows():
            if r.name == r.base and not AUTOGEN.match(r.name):
                add(r.name, r.seg, r.ofs)
        for line in io.open(os.path.join(AUDIT, "symbols.tsv"), encoding="latin-1").read().splitlines()[1:]:
            f = line.split("\t")
            if len(f) >= 4 and re.match(r"^[0-9a-f]{4}:[0-9a-f]{4}$", f[0]) and \
                    IDENT.fullmatch(f[2]) and not AUTOGEN.match(f[2]):
                s, o = f[0].split(":")
                add(f[2], int(s, 16), int(o, 16))
        self.static_end = (DG_ORIG - 0x1000) * 16 + 0x9530      # end of DGROUP BSS

    # rebuild: TLINK /m /s map; C names carry a leading underscore and may be upper-cased
    def _load_map(self, mapfile):
        text = io.open(mapfile, encoding="latin-1", errors="replace").read()
        stop = 0
        for m in re.finditer(r"^\s*([0-9A-F]{5})H\s+([0-9A-F]{5})H\s+([0-9A-F]{5})H\s+(\S+)[ \t]+(\S+)",
                             text, re.M):
            if m.group(5) != ":OVY":           # overlay code is not part of the loaded image
                stop = max(stop, int(m.group(2), 16) + 1)
            if m.group(5) == "STUBSEG" and int(m.group(3), 16) > 0x20:
                self.stubsegs[int(m.group(1), 16) >> 4] = int(m.group(3), 16)
        sect = text.split("Publics by Value")[-1] if "Publics by Value" in text else text
        for m in re.finditer(r"^\s*([0-9A-F]{4}):([0-9A-F]{4})\s+((?:Abs|idle)\s+)*(\S+)\s*$",
                             sect, re.M):
            if m.group(3) and "Abs" in m.group(3):
                continue
            name = m.group(4)
            if name.startswith("_"):
                name = name[1:]
            ofs = int(m.group(1), 16) * 16 + int(m.group(2), 16)
            self.sym.setdefault(name.upper(), ofs)
            self.far.setdefault(name.upper(), (int(m.group(1), 16), int(m.group(2), 16)))
            t = re.search(r"_2410_([0-9A-Fa-f]{4})$", name)
            if t:
                self.tags.setdefault(int(t.group(1), 16), ofs)
        self.static_end = stop or (max(self.sym.values()) + 0x10000)

    def routine(self, name):
        return self.sym.get(name.upper())

    def stub_para(self, name):
        """Original: the image paragraph of the stub segment holding ROUTINE's entry stub."""
        self.stub(name)
        if self._stubpara is None:
            self._stubpara = {}
            p = os.path.join(ROOT, "src", "decompiled", "ovr_stubs.c")
            for m in re.finditer(r"/\* ([0-9a-f]{4}):([0-9a-f]{4}) -> (\w+) \*/",
                                 io.open(p, encoding="latin-1").read()):
                self._stubpara.setdefault(m.group(3).upper(), int(m.group(1), 16) - 0x1000)
        return self._stubpara[name.upper()]

    def ovl(self, name):
        """(module, offset in the module's code segment) of an overlaid function: the module is
        the Ghidra segment of its code (original, from the address comment before each function
        in src/decompiled) or its stub segment (rebuild, from the map).  None for resident code."""
        if self.kind == "orig":
            if self._ovl is None:
                self._ovl = {}
                for p in sorted(glob.glob(os.path.join(ROOT, "src", "decompiled", "*.c"))):
                    for m in re.finditer(r"/\* ([0-9a-f]{4}):([0-9a-f]{4}) \*/\s*\n((?:\s*/\*.*?\*/\s*\n)*)"
                                         r"\s*[^\n;{]*?\b(\w+)\s*\(",
                                         io.open(p, encoding="latin-1").read(), re.S):
                        if int(m.group(1), 16) >= 0x2D63:
                            self._ovl.setdefault(m.group(4).upper(),
                                                 (int(m.group(1), 16), int(m.group(2), 16)))
            return self._ovl.get(name.upper())
        f = self.far.get(name.upper())
        if f and f[0] in self.stubsegs:
            return f
        return None

    def stub(self, name):
        """Where an overlaid function is entered from outside its module: the image offset of its
        stub (original, from the stub map in ovr_stubs.c), or (stub segment paragraph, size,
        function offset) for a rebuild, whose 5-byte stub entries are read from memory.  None for
        resident code."""
        if self.kind == "orig":
            if self._stubs is None:
                self._stubs = {}
                p = os.path.join(ROOT, "src", "decompiled", "ovr_stubs.c")
                for m in re.finditer(r"/\* ([0-9a-f]{4}):([0-9a-f]{4}) -> (\w+) \*/",
                                     io.open(p, encoding="latin-1").read()):
                    self._stubs.setdefault(m.group(3).upper(),
                                           (int(m.group(1), 16) - 0x1000) * 16 + int(m.group(2), 16))
            return self._stubs.get(name.upper())
        f = self.far.get(name.upper())
        if f and f[0] in self.stubsegs:
            return (f[0], self.stubsegs[f[0]], f[1])
        return None

    def resolve(self, row):
        """(image offset, how) for a state row, or (None, None)."""
        if self.kind == "orig":
            return (row.seg - 0x1000) * 16 + row.ofs, "orig"
        hit = self._cache.get(row.key)
        if hit is None:
            hit = self._resolve_named(row)
            if hit[0] is None:
                hit = self._resolve_between(row)
            self._cache[row.key] = hit
        return hit

    def _resolve_between(self, row):
        """A row whose name the rebuild does not have: when the nearest named rows below and
        above it (same segment) lie exactly as far apart in the rebuild as in the original, the
        data between them was laid out alike, and the row sits at the same distance from both."""
        import bisect
        if self._anchors is None:
            self._anchors = {}
            for r in ROWS:
                o = self._resolve_named(r)[0]
                if o is not None and r.seg != 0x1000:
                    self._anchors.setdefault(r.seg, []).append((r.ofs, o))
            for v in self._anchors.values():
                v.sort()
        v = self._anchors.get(row.seg, [])
        i = bisect.bisect_right(v, (row.ofs, 1 << 30))
        if 0 < i < len(v):
            (o1, r1), (o2, r2) = v[i - 1], v[i]
            if r2 - r1 == o2 - o1:
                return r1 + (row.ofs - o1), "between"
        elif v and row.seg != DG_ORIG:             # edge of a far data segment (these are laid
            o1, r1 = v[0] if i == 0 else v[-1]     # out like the original: fardata_layout.py)
            return r1 + (row.ofs - o1), "beside"
        return None, None

    def _resolve_named(self, row):
        if row.seg == 0x1000 and row.name.startswith("gameasm_"):
            ofs, anchor = code_state_row(row.name)
            a = self.sym.get(anchor.upper())
            orig_anchor = None
            for line in FUNC_1000:
                if line[0] == anchor:
                    orig_anchor = line[1]
            if a is None or orig_anchor is None:
                return None, None
            return a + (ofs - orig_anchor), "anchor:" + anchor
        n = row.name.upper()
        al = ALIASES.get((row.seg, row.ofs))         # audit/aliases.tsv: our name for that address
        if al and al.upper() in self.sym:
            return self.sym[al.upper()], "alias"
        if (row.base or row.name).upper() in AMBIGUOUS:
            return None, None
        if n in self.sym:
            return self.sym[n], "exact"
        if row.seg in (DG_ORIG, 0x2CA0, 0x2CA1):
            dg = (row.seg - DG_ORIG) * 16 + row.ofs
            if dg in self.tags:
                return self.tags[dg], "addr-tag"
        if row.base and row.base.upper() in self.sym:
            return self.sym[row.base.upper()] + row.delta, "base+%d" % row.delta
        return None, None

    def symbolize(self, ofs):
        import bisect
        i = bisect.bisect_right(self._symofs, ofs) - 1
        if i < 0:
            return "image+%x" % ofs
        o, n = self.symlist[i]
        if ofs - o >= 0x10000:
            return "image+%x" % ofs
        return "%s+%x" % (n, ofs - o)


FUNC_1000 = [("audio_init", 0x026C), ("xms_init", 0x02C9), ("ems_init", 0x04B3),
             ("ems_memmove1", 0x05C5), ("rand8", 0x06F8), ("ioErrorHndlrInstall", 0x0776)]


# ---------------------------------------------------------------------------------------------
# scenario runner

class Runner:
    """Drives one executable through a scenario and writes raw samples + run.json to OUT.

    Determinism: fixed-cycle CPU, no EMS/XMS/UMB, input only ever injected while the CPU is halted
    at a sync point (BIOS keyboard ring / DOS mouse driver state), BIOS tick counter set to a fixed
    value at the game's first INT 21h, and every time-derived srand8 seed replaced by a constant.
    """

    def __init__(self, exe, mapfile, out, port, scenario, verbose=True, pad=0, speed=1.0):
        self.pad = pad             # paragraphs of padding below the program (see gate_com)
        self.exe = os.path.abspath(exe)
        self.kind = "map" if mapfile else "orig"
        self.mapfile = os.path.abspath(mapfile) if mapfile else None
        self.out = os.path.abspath(out)
        self.port = port
        self.scn = parse_scenario(scenario)
        self.scn["cycles"] = int(self.scn["cycles"] * speed)    # the noise run of a pair is slower
        self.scn_path = scenario
        self.verbose = verbose
        self.layout = Layout(self.kind, self.exe, self.mapfile)
        self.samples = []
        self.srand_log = []
        self.io_log = []
        self.dosmem_log = []        # DOS memory calls (48h/49h/4Ah), for diagnosis; not compared
        self.io_names, self.io_pending, self.io_prev_used = {}, None, []
        self.io_game, self.io_hit = 0, False
        self.events = []
        self.ticks = 0              # BIOS ticks seen since the start sync
        self.clock = None           # the BIOS tick count held while the clock is stopped
        self.clock_jumps = 0        # waits on the timer ended by a jump (see wait)
        self.clock_jump = CLOCK_JUMP    # its size in ticks (`clock jump N`)
        self.clock_stall = CLOCK_STALL  # real ticks that make a timer wait (`clock stall N`)
        self.step_stall = 150           # ... and a wait of another kind in `step` (`clock stepstall N`)
        self.counted = {}           # `count`: breakpoint address -> routine name
        self.counted_writes = {}    # `countwrite`: watched address -> count name
        self.writes_wanted = set()
        self.counts = {}            # routine name -> entries so far
        self.invokes = 0            # `invoke` calls so far
        self.stub_lins = set()      # breakpoint addresses that are overlay stub entries
        self.keys_read = 0
        self.code_bps = set()
        self.write_bps = set()
        self.armed = (None, None)
        self.wav_idx = 0

    def say(self, *a):
        msg = " ".join(str(x) for x in a)
        self.events.append(msg)
        if self.verbose:
            print("[%s] %s" % (os.path.basename(self.out), msg), flush=True)

    # -- addresses -------------------------------------------------------------------------
    def lin(self, image_ofs):
        return self.loadseg * 16 + image_ofs

    def row_lin(self, name):
        if name.startswith("@"):                   # raw linear address (debugging)
            return int(name[1:], 16)
        for r in ROWS:
            if r.name == name:
                o, how = self.layout.resolve(r)
                return None if o is None else self.lin(o)
        o = self.layout.sym.get(name.upper())
        return None if o is None else self.lin(o)

    def routine_lin(self, name):
        if name.startswith("int:"):                # the handler an interrupt vector points at now
            iv = self.emu.peek(int(name[4:], 16) * 4, 4)
            return (iv[2] | iv[3] << 8) * 16 + (iv[0] | iv[1] << 8)
        if name.startswith("@"):                   # raw linear address
            return int(name[1:], 16)
        st = self.layout.stub(name)                # overlaid: break on its resident entry stub
        if st is not None:
            if isinstance(st, int):
                self.stub_lins.add(self.lin(st))
                return self.lin(st)
            seg, size, off = st                    # rebuild: find the entry that names the offset
            base = self.lin(seg * 16)
            raw = self.emu.peek(base, size)
            for e in range(0x20, size - 4, 5):
                tgt = u16(raw, e + 2) if raw[e] == 0xCD else u16(raw, e + 1) if raw[e] == 0xEA else None
                if tgt == off:
                    self.stub_lins.add(base + e)
                    return base + e
            raise HarnError("no overlay stub for %s (only cross-module calls have one)" % name)
        o = self.layout.routine(name)
        if o is None:
            raise HarnError("routine %s not found for %s" % (name, self.kind))
        return self.lin(o)

    # -- breakpoints -----------------------------------------------------------------------
    def arm(self, code, writes):
        code = set(code) | {self.srand_lin} | set(self.counted)
        if self.scn["iotrace"]:
            code.add(self.lin21)
        writes = set(writes) | set(self.counted_writes)
        if self.armed == (code, writes):
            return
        self.emu.cmd("bpclear")
        self.emu.cmd("bpwriteclear")
        for a in sorted(code):
            self.emu.cmd("bp %X" % a)
        for a in sorted(writes):
            self.emu.cmd("bpwritel %X" % a)
        self.armed = (code, writes)

    def step(self, timeout):
        """Resume, wait for the next halt; returns ('code', lin) / ('write', lin) / ('other', text).
        srand8 hits are handled here and never returned."""
        while True:
            self.emu.run()
            h = self.emu.wait_halt(timeout)
            m = re.search(r"BP hit: #\d+ at ([0-9A-F]+)", h)
            if m:
                lin = int(m.group(1), 16)
                if lin == self.srand_lin:
                    self.on_srand8()
                    if self.srand_lin in self.code_wanted:
                        return "code", lin
                    continue
                if lin == getattr(self, "lin21", None) and self.scn["iotrace"]:
                    self.io_hit = False
                    self.on_int21()
                    if self.io_hit and self.io_wanted:
                        return "io", lin
                    continue
                # An overlay stub entry that still holds INT 3Fh traps into the overlay manager,
                # which loads the module, patches the entry to a far jump and runs it again.
                # Whether that first pass happens depends on what is in memory (it differs
                # between the two programs), so it is not an entry of the routine: neither
                # `count` nor `call` sees it.
                if lin in self.stub_lins and self.emu.peek(lin, 2) == b"\xCD\x3F":
                    continue
                if lin == getattr(self, "skip_entry", None):   # see invoke
                    self.skip_entry = None
                    continue
                if lin in self.counted:            # a counted routine: note the entry and go on
                    self.counts[self.counted[lin]] += 1
                    if lin in self.code_wanted:
                        return "code", lin
                    continue
                return "code", lin
            m = re.search(r"MEMWRITE hit: bp#\d+ phys=([0-9A-F]+)", h)
            if m:
                lin = int(m.group(1), 16)
                if lin == BDA_TICKS:
                    self.ticks += 1
                    self.skip_entry = None         # the stub's second pass came before this
                    if self.clock is not None:     # stopped: undo the BIOS's increment
                        self.emu.poke32(BDA_TICKS, self.clock)
                if lin in self.counted_writes:     # a counted write: note it and go on
                    self.counts[self.counted_writes[lin]] += 1
                    if lin not in self.writes_wanted:
                        continue
                return "write", lin
            return "other", h

    # File calls of DOS (INT 21h), logged at entry.  The handle an open returns is not known yet at
    # that point, so every entry also records which handles the PSP's handle table has in use:
    # the compare step pairs each open with the handle that appears before the next call.
    IO_CALLS = {0x3C: "create", 0x3D: "open", 0x3E: "close", 0x3F: "read", 0x40: "write",
                0x41: "delete", 0x42: "seek", 0x4E: "findfirst", 0x56: "rename", 0x3B: "chdir"}

    def on_int21(self):
        r = self.emu.regs()
        ax = r["EAX"] & 0xFFFF
        ah = ax >> 8
        if ah in (0x48, 0x49, 0x4A):
            self.dosmem_log.append({"ah": ah, "bx": r["EBX"] & 0xFFFF, "es": r.get("ES"),
                                    "game_io": self.io_game,
                                    "t": self.emu.w32(BDA_TICKS) - self.scn["tick0"]})
            return
        if ah not in self.IO_CALLS:
            return
        jft = self.emu.peek(self.psp * 16 + 0x18, 20)
        used = [i for i in range(20) if jft[i] != 0xFF]
        ev = {"k": len(self.samples), "op": self.IO_CALLS[ah], "al": ax & 0xFF,
              "bx": r["EBX"] & 0xFFFF, "cx": r["ECX"] & 0xFFFF, "dx": r["EDX"] & 0xFFFF,
              "used": used, "t": self.emu.w32(BDA_TICKS) - self.scn["tick0"]}
        if ah in (0x3C, 0x3D, 0x41, 0x4E, 0x56, 0x3B):
            raw = self.emu.peek(r["DS"] * 16 + (r["EDX"] & 0xFFFF), 80)
            ev["name"] = raw.split(b"\0")[0].decode("latin-1")
        self.io_log.append(ev)
        # live count of the game's own file calls (everything but the overlay manager's reads of
        # the executable): the scenario's `iocall N` syncs on it
        if self.io_pending is not None:
            new = [h for h in used if h not in self.io_prev_used]
            if new:
                self.io_names[new[0]] = self.io_pending
            self.io_pending = None
        self.io_prev_used = used
        if "name" in ev:
            if ah in (0x3C, 0x3D):
                self.io_pending = ev["name"].upper()
            mine = not ev["name"].upper().endswith(".EXE")
        else:
            mine = not self.io_names.get(ev["bx"], "").endswith(".EXE") and ev["bx"] >= 5
            if ah == 0x3E:
                self.io_names.pop(ev["bx"], None)
        if mine:
            self.io_game += 1
            self.io_hit = True

    def on_srand8(self):
        r = self.emu.regs()
        sp = r["SS"] * 16 + (r["ESP"] & 0xFFFF)
        seed = self.emu.w32(sp + 4)
        now = self.emu.w32(BDA_TICKS)
        timed = 0 <= (now - seed) & 0xFFFFFFFF <= 0x40 and seed != 0
        if timed:
            canon = self.scn["timeseed"]
            self.emu.poke32(sp + 4, canon)
            for name in ("TimerSeed", "GSeed"):    # the globals the game keeps that seed in
                ts = self.row_lin(name)            # (GSeed: a random world's seed; it is saved)
                if ts is not None and self.emu.w32(ts) == seed:
                    self.emu.poke32(ts, canon)
            self.srand_log.append([len(self.samples), "time->%08x" % canon])
        else:
            self.srand_log.append([len(self.samples), "%08x" % seed])

    def stub_seg(self, name):
        """The run-time segment of the stub segment holding ROUTINE's entry stub."""
        st = self.layout.stub(name)
        if isinstance(st, int):                    # original: from the stub map's segment
            return self.loadseg + self.layout.stub_para(name)
        return self.loadseg + st[0]

    def module_stub_seg(self, module):
        """The run-time stub segment of an overlay module (as Layout.ovl() names it)."""
        if self.kind != "orig":
            return self.loadseg + module
        for n, (m, o) in self.layout._ovl.items():
            if m == module and self.layout.stub(n) is not None:
                return self.loadseg + self.layout.stub_para(n)
        raise HarnError("invoke: no entry stub in module %04X" % module)

    INVOKE_SCRATCH = 0x2C0                         # vectors B0h-EFh: arguments in memory

    def invoke_args(self, args, ds, slot=None):
        """The words `invoke` pushes for its arguments, first argument first: a number is one
        word; `far:NAME[+OFS]` (or `far:NAME[i][+OFS]`) the far pointer stored in NAME, plus OFS;
        `ptr:NAME[+OFS]` the far address of the variable NAME itself, plus OFS (DS-relative in
        DGROUP, normalised elsewhere); `str:TEXT`
        a pointer to TEXT (`_` for a space) and `buf:HEX` one to the bytes HEX, both placed in
        16-byte slots of scratch memory in the unused interrupt vectors B0h-EFh.  Returns the
        words and the (linear address, size) of each buffer."""
        e = self.emu
        words, bufs = [], []
        if slot is None:
            slot = self.INVOKE_SCRATCH
        for t in args:
            if t.startswith(("str:", "buf:")):
                data = t[4:].replace("_", " ").encode("latin-1") + b"\0" if t[0] == "s" \
                    else bytes.fromhex(t[4:])
                if len(data) > 0x40 or slot + len(data) > 0x3C0:
                    raise HarnError("invoke: %s does not fit the scratch area" % t)
                for i, b in enumerate(data):
                    e.poke8(slot + i, b)
                words += [slot & 0xF, slot >> 4]
                bufs.append((slot, len(data)))
                slot += (len(data) + 15) & ~15
            elif t.startswith(("far:", "ptr:")):
                kind, ref = t[:3], t[4:]
                ofs = 0
                if "+" in ref:
                    ref, o = ref.split("+")
                    ofs = int(o, 0)
                idx = 0
                if ref.endswith("]") and "[" in ref:
                    ref, i = ref[:-1].split("[")
                    idx = int(i, 0)
                lin = self.row_lin(ref)
                if lin is None:
                    raise HarnError("invoke: %s does not resolve for %s" % (ref, self.kind))
                if kind == "far":
                    lin += 4 * idx
                    words += [(e.w16(lin) + ofs) & 0xFFFF, e.w16(lin + 2)]
                else:
                    lin += ofs
                    if 0 <= lin - ds * 16 < 0x10000:
                        words += [lin - ds * 16, ds]
                    else:                          # a far data segment: a normalised pointer
                        words += [lin & 0xF, lin >> 4]
            else:
                words.append(int(t, 0) & 0xFFFF)
        self.invoke_slot = slot                    # where the next buffer would go
        return words, bufs

    def invoke(self, name, args):
        """`invoke ROUTINE [ARG...] [=al|=ax|=str]`: call ROUTINE, a function the game never
        calls, from where the last `call` stopped (an overlay entry stub).  A ROUTINE with an
        entry stub of its own is called through it (the overlay manager loads its module); one
        without is called inside its module, which must be in memory: the header of the module's
        stub segment names the segment it is loaded at.  The stopped stub is
        turned for one pass into a far jump to a trampoline in the unused interrupt vectors
        80h-8Fh, which saves the registers, pushes the arguments, calls ROUTINE, pops, restores
        the stub and jumps back to it: the game then goes on as before, with whatever ROUTINE
        changed.  With =al/=ax/=str the result (AL, AX, or the string at DX:AX) is stored with the
        entry counts under "invoke N ROUTINE" (N counts the calls), and so compared, and so are
        `buf:`/`str:` arguments as the call left them, under "invoke N ROUTINE args".  `key:NAME` keeps the key NAME in
        the BIOS buffer while ROUTINE runs, for one that waits for keys.  `load:LOADER[:A,B]`
        first calls LOADER (with arguments A, B, written as for ROUTINE), a routine of ROUTINE's module with an entry
        stub, so that the module is in memory, and finds it at run time."""
        e = self.emu
        ret = "none"
        if args and args[-1].startswith("="):
            ret, args = args[-1][1:], args[:-1]
        keys = [t[4:] for t in args if t.startswith("key:")]
        load = [t[5:] for t in args if t.startswith("load:")]
        args = [t for t in args if not t.startswith(("key:", "load:"))]
        r = e.regs()
        cs, ip, ds = r["CS"], r["EIP"] & 0xFFFF, r["DS"]
        p = cs * 16 + ip
        raw = e.peek(p, 5)
        last = getattr(self, "last_call", None)
        inv = getattr(self, "inv", None)
        chained = inv is not None and p == inv["halt"]
        if chained:                                # still in the trampoline of the last invoke
            raw = inv["raw"]
        elif last is None or p not in self.stub_lins or raw[0] not in (0xCD, 0xEA):
            raise HarnError("invoke: not stopped at an overlay entry stub (`call` one first)")
        if self.layout.stub(name) is not None:     # through its own stub
            target = self.routine_lin(name)
            seg = self.stub_seg(name)
            off = target - seg * 16
        else:
            want = self.layout.ovl(name)
            if want is None:
                raise HarnError("invoke: %s is not an overlaid function of %s" % (name, self.kind))
            # Where the module is: its stub segment's header holds the segment it is loaded at
            # (word 10h; 0 while it is not in memory).
            stubseg = self.module_stub_seg(want[0])
            seg, off = e.w16(stubseg * 16 + 0x10), want[1]
            if seg == 0 and not load:
                raise HarnError("invoke: %s's module is not in memory (give load:ROUTINE, a routine "
                                "of it with an entry stub, to load it first)" % name)
        words, bufs = self.invoke_args(args, ds)
        # A frame first (push bp / mov bp, sp): the stopped stub's caller has pushed its far
        # return address, and the overlay manager finds return addresses into modules it moves
        # by walking the BP chain; without the frame, one moved meanwhile would come back to the
        # old place.
        if chained:                                # go on in the other half of the area
            base = 0x260 if inv["base"] == 0x200 else 0x200
            code = bytearray()
            stub, ret_to = inv["stub"], inv["ret_to"]
        else:
            base = 0x200
            code = bytearray(b"\x55\x8B\xEC")                             # push bp; mov bp, sp
            code += b"\x50\x53\x51\x52\x06\x56\x57\x1E"                   # push ax bx cx dx es si di ds
            stub, ret_to = p, (ip, cs)
        ptr = None
        if load:
            # load:LOADER[:A,B..]: call LOADER (with its entry stub, so the overlay manager loads
            # its module, ROUTINE's) first, then take the module's segment from the stub header
            # at run time: between two stops the module may be swapped out again.
            lname, _, largs = load[0].partition(":")
            if self.layout.stub(lname) is None or \
                    (self.layout.ovl(lname) or (None,))[0] != (self.layout.ovl(name) or (0,))[0]:
                raise HarnError("invoke: load:%s is not an entry stub of %s's module" % (lname, name))
            lseg = self.stub_seg(lname)
            loff = self.routine_lin(lname) - lseg * 16
            lwords, _ = self.invoke_args([t for t in largs.split(",") if t], ds,
                                         slot=self.invoke_slot)
            for w in reversed(lwords):
                code += b"\x68" + struct.pack("<H", w)                    # push imm16
            code += b"\x9A" + struct.pack("<HH", loff, lseg)              # call far LOADER
            if lwords:
                code += b"\x81\xC4" + struct.pack("<H", 2 * len(lwords))   # add sp, n
            if self.layout.stub(name) is None:
                code += b"\x1E\xB8" + struct.pack("<H", stubseg)          # push ds; mov ax, stubseg
                code += b"\x8E\xD8\xA1\x10\x00\x1F"                          # mov ds, ax; mov ax, [10h]; pop ds
                ptr = len(code)
                code += b"\x2E\xA3\x00\x00"                                  # mov cs:[ptr+2], ax
        for w in reversed(words):
            code += b"\x68" + struct.pack("<H", w)                        # push imm16
        if ptr is not None:
            call_at = len(code)
            code += b"\x2E\xFF\x1E\x00\x00"                                # call far cs:[ptr]
        else:
            code += b"\x9A" + struct.pack("<HH", off, seg)                # call far ROUTINE
        if words:
            code += b"\x81\xC4" + struct.pack("<H", 2 * len(words))        # add sp, n
        back = len(code)
        code += b"\x1F\x5F\x5E\x07\x5A\x59\x5B\x58\x5D"                 # pop them again, and bp
        code += b"\xEA" + struct.pack("<HH", *ret_to)                    # jmp far on
        if ptr is not None:                        # the far pointer: ROUTINE's offset, the segment
            at = len(code)
            code += struct.pack("<HH", off, 0)
            code[ptr + 2:ptr + 4] = struct.pack("<H", base - 0x200 + at + 2)
            code[call_at + 3:call_at + 5] = struct.pack("<H", base - 0x200 + at)
        if len(code) > 0x60:
            raise HarnError("invoke: the trampoline for %s does not fit (%d bytes)" % (name, len(code)))
        tramp = 0x200                              # its segment (0020h): both halves in it
        for i, b in enumerate(code):
            e.poke8(base + i, b)
        jump = b"\xEA" + struct.pack("<HH", 0, tramp >> 4)
        if chained:                                # the halted trampoline jumps to this one
            for i, b in enumerate(b"\xEA" + struct.pack("<HH", base - 0x200, tramp >> 4)):
                e.poke8(p + i, b)
        else:
            for i, b in enumerate(jump):
                e.poke8(p + i, b)
        mx = 18 * 60
        if keys:
            # The routine waits for keys (a debugging dump): one key stays in the BIOS buffer
            # while it runs, put back each time one is read; what is left is dropped after.
            bda_push_key(e, key_word(keys[0]))

        def done(k, l):
            if k == "write" and l == BDA_KB_HEAD:
                bda_push_key(e, key_word(keys[0]))
            return k == "code" and l == base + back
        self.wait(done, code=[base + back], writes=[BDA_KB_HEAD] if keys else [],
                  max_ticks=mx, what="call %s (invoked)" % name)
        if keys:
            e.poke16(BDA_KB_TAIL, e.w16(BDA_KB_HEAD))
        now = e.peek(stub, 5)
        if now == raw and not chained or now == jump or chained and now == raw:
            # Put the stub back, and go on where it jumps (not through it: that would be a
            # second entry, seen by `call` and `count`).
            for i, b in enumerate(raw):
                e.poke8(stub + i, b)
            ret_to = (u16(raw, 1), u16(raw, 3))
        else:
            # The overlay manager swapped the stopped stub's module out (and maybe in again)
            # during the call, rewriting the stub from the patched jump, whose offset was the
            # trampoline's: put the routine's offset back (INT 3Fh form: bytes 2-3; far jump:
            # bytes 1-2).  The trampoline then goes on where the stub now leads: straight into
            # the module when it is loaded; else through the stub, whose INT 3Fh loads it and
            # runs the stub again, a pass that is not an entry of the routine (skipped once).
            at = 2 if now[0] == 0xCD else 1
            e.poke8(stub + at, raw[1])
            e.poke8(stub + at + 1, raw[2])
            now = e.peek(stub, 5)
            if now[0] == 0xEA:
                ret_to = (u16(now, 1), u16(now, 3))
            else:
                ret_to = inv["ret_to0"] if chained else (ip, cs)
                self.skip_entry = stub
        for i, b in enumerate(struct.pack("<HH", *ret_to)):
            e.poke8(base + back + 10 + i, b)
        self.inv = {"halt": base + back, "base": base, "stub": stub, "raw": raw, "ret_to": ret_to,
                    "ret_to0": inv["ret_to0"] if chained else (ip, cs)}
        r = e.regs()
        ax, dx = r["EAX"] & 0xFFFF, r["EDX"] & 0xFFFF
        if ret == "al":
            val = ax & 0xFF
        elif ret == "ax":
            val = ax
        elif ret == "str":
            val = e.peek(dx * 16 + ax, 64).split(b"\0")[0].decode("latin-1")
        else:
            val = None
        self.invokes += 1                          # keys numbered: a routine may be called twice
        key = "invoke %d %s" % (self.invokes, name)
        if val is not None:
            self.counts[key] = val
        if bufs:
            self.counts[key + " args"] = " ".join(e.peek(b, n).hex() for b, n in bufs)
        self.say("invoked %s(%s) -> %s" % (name, " ".join(args), val))

    def wait(self, pred, code=(), writes=(), max_ticks=None, what="?"):
        """Run until pred(kind, lin) is true.  BIOS ticks are always counted when max_ticks is set."""
        writes = set(writes)
        if max_ticks == 0:                         # 0 = no limit, and no tick breakpoint
            max_ticks = None
        if max_ticks is not None or self.clock is not None:
            writes.add(BDA_TICKS)
        exact = what.startswith("call ") or what.startswith("iocall")
        jumpy = exact or what == "key read"        # waits a clock jump may end (see below)
        last_move = self.ticks
        self.code_wanted = set(code)
        self.writes_wanted = set(writes)
        self.io_wanted = what.startswith("iocall")
        self.arm(code, writes)
        t0 = self.ticks
        while True:
            kind, lin = self.step(self.scn["timeout"])
            if pred(kind, lin):
                return True
            if self.clock is not None and jumpy and self.ticks - last_move >= self.clock_stall:
                # The clock is stopped and the event has not come for a while: the game is in
                # a loop that waits for ticks (a message on screen, or a menu that looks at the
                # keyboard once per tick).  One jump longer than any
                # such wait ends it at once; each wait takes exactly one jump in either program,
                # and between jumps the clock still stands, so both stay in step.
                self.clock += self.clock_jump
                self.emu.poke32(BDA_TICKS, self.clock)
                self.clock_jumps += 1
                gs = self.row_lin("GGameState")
                self.say("clock jump %d waiting for %s, %d ticks into the wait, game state %s" %
                         (self.clock_jumps, what, self.ticks - t0,
                          "?" if gs is None else self.emu.w16(gs)))
                last_move = self.ticks
            if max_ticks is not None and self.ticks - t0 >= max_ticks:
                self.say("TIMEOUT waiting for %s after %d ticks" % (what, max_ticks))
                if what.startswith("call ") or what.startswith("iocall"):
                    # an exact sync point that never came: everything after it would be out of
                    # step, so the run ends here (with the samples taken so far)
                    raise HarnError("timeout waiting for %s" % what)
                return False

    # -- start-up sync ---------------------------------------------------------------------
    def boot(self):
        os.makedirs(self.out, exist_ok=True)
        self.drive, conf = prepare_rundir(self.out, self.exe, self.scn["cycles"], self.scn["args"],
                                            bool(self.scn["turbo"]), pad=self.pad,
                                            sbtype=self.scn["sbtype"], oplmode=self.scn["oplmode"],
                                            xms=self.scn["xms"], ems=self.scn["ems"],
                                            assets=self.scn["assets"])
        self.emu = Emu(self.port, log=io.open(os.path.join(self.out, "harn.log"), "w"))
        boot_wav = os.path.join(self.out, "boot.wav")
        self.emu.launch(conf, self.out, {"HARNESS_WAV": boot_wav})   # mixer capture from power-on
        t0 = time.time()
        p = os.path.join(self.out, "txt.bin")
        while True:            # wait (without halting) until the shell sits in HGATE.COM
            self.emu.dump(0xB8000, 4000, p)
            if b"HARNESS-WAIT" in open(p, "rb").read()[::2]:
                break
            if time.time() - t0 > 60:
                raise HarnError("DOS shell never reached the start barrier")
            time.sleep(0.05)
        # Absolute emulated time at an IRQ0: the power-on capture holds exactly 22050 frames/s.
        self.emu.cmd("bpwritel %X" % BDA_TICKS)
        self.emu.wait_halt(60)
        self.emu.cmd("wavstop")
        frames = len(wav_data(boot_wav) or b"") // 4
        t_abs = frames / 22050.0
        irq = int(round((t_abs - self.scn["pitphase"]) / PIT_PERIOD))
        resid = t_abs - self.scn["pitphase"] - irq * PIT_PERIOD
        self.say("start barrier: IRQ0 #%d at %.4f s since power-on (residual %+.1f ms)" %
                 (irq, t_abs, resid * 1000))
        if irq >= self.scn["startirq"]:
            raise HarnError("boot took too long: IRQ0 #%d already past `set startirq %d`" %
                            (irq, self.scn["startirq"]))
        while irq < self.scn["startirq"]:          # count IRQ0s up to the release instant
            self.emu.run()
            h = self.emu.wait_halt(60)
            if "MEMWRITE" in h:
                irq += 1
        self.emu.poke16(GATE_FLAG, 1)
        self.emu.cmd("bpwriteclear")
        iv = self.emu.peek(0x84, 4)
        lin21 = (iv[2] | iv[3] << 8) * 16 + (iv[0] | iv[1] << 8)
        self.lin21 = lin21
        self.emu.cmd("bp %X" % lin21)
        for _ in range(50):                        # the game's first INT 21h: DS = its PSP
            self.emu.run()
            self.emu.wait_halt(120)
            r = self.emu.regs()
            ah = (r["EAX"] >> 8) & 0xFF
            if self.emu.peek(r["DS"] * 16, 2) == b"\xCD\x20" and ah not in (0x00, 0x4B, 0x4C):
                if ah != 0x30:
                    raise HarnError("first game INT 21h has AH=%02x, expected 30h" % ah)
                break
        else:
            raise HarnError("never saw the game's first INT 21h")
        self.psp = r["DS"]
        self.loadseg = self.psp + 0x10
        self.emu.cmd("bpclear")
        self.emu.poke32(BDA_TICKS, self.scn["tick0"])
        self.emu.poke8(0x470, 0)
        self.srand_lin = self.routine_lin("srand8")
        self.code_wanted = set()
        self.say("game PSP %04x, load segment %04x, first INT 21h AX=%04x" %
                 (self.psp, self.loadseg, r["EAX"] & 0xFFFF))
        self.wav_start()

    def wav_start(self):
        p = os.path.join(self.out, "wav_%03d.wav" % self.wav_idx)
        self.emu.cmd("wavstart %s" % p)

    # -- sampling --------------------------------------------------------------------------
    def sample(self, label):
        k = len(self.samples)
        d = self.out
        self.emu.dump(0, MEM_SIZE, os.path.join(d, "mem_%03d.bin" % k))
        self.emu.dump(0xB8000, 4000, os.path.join(d, "text_%03d.bin" % k))
        bmp = self.emu.cmd("fbdump %s" % os.path.join(d, "vram_%03d.bin" % k), expect=("OK",))
        ms = self.emu.cmd("mstate", expect=("MSTATE",))
        r = self.emu.regs()
        self.emu.cmd("wavstop")
        self.wav_idx += 1
        self.wav_start()
        rec = {"index": k, "label": label, "ticks": self.ticks, "keys_read": self.keys_read,
               "clock_jumps": self.clock_jumps, "calls": dict(self.counts),
               "cs_ip": "%04x:%04x" % (r["CS"], r["EIP"] & 0xFFFF),
               "mouse": dict((a, int(b)) for a, b in re.findall(r"\b(x|y|btn)=(-?\d+)", ms)),
               "video": bmp, "wav": "wav_%03d.wav" % (k + 0)}
        self.samples.append(rec)
        self.say("sample %d %-14s ticks=%d at %s  %s" % (k, label, self.ticks, rec["cs_ip"],
                                                         self.emu.cmd("ping", expect=("PONG",)).split()[-1]))

    # -- scenario commands -----------------------------------------------------------------
    def do(self, op, a):
        e = self.emu
        if op == "ticks":
            n = int(a[0])
            t0 = self.ticks
            self.wait(lambda k, l: k == "write" and l == BDA_TICKS and self.ticks - t0 >= n,
                      writes=[BDA_TICKS], what="ticks")
        elif op == "key":
            for k in a:
                bda_push_key(e, key_word(k))
        elif op == "type":
            for c in " ".join(a):
                bda_push_key(e, key_word(c))
        elif op == "keyread":
            n = int(a[0]) if a else 1
            mx = int(a[1]) if len(a) > 1 else 18 * 60
            got = [0]

            def pred(k, l):
                if k == "write" and l == BDA_KB_HEAD:
                    got[0] += 1
                    self.keys_read += 1
                return got[0] >= n
            self.wait(pred, writes=[BDA_KB_HEAD], max_ticks=mx, what="key read")
        elif op == "mouse":
            x, y = int(a[0]), int(a[1])
            e.cmd("mabs %d %d" % (x * self.scn["mouse_xscale"], y))
        elif op in ("down", "up"):
            btn = a[0] if a else "left"
            if btn != "left":
                raise HarnError("only the left button is wired in the harness")
            e.cmd("mdown" if op == "down" else "mup")
        elif op == "click":
            x, y = int(a[0]), int(a[1])
            hold = int(a[2]) if len(a) > 2 else 2
            self.do("mouse", [x, y])
            self.do("ticks", ["1"])
            e.cmd("mdown")
            self.do("ticks", [str(hold)])
            e.cmd("mup")
        elif op == "call":
            lin = self.routine_lin(a[0])
            self.last_call = a[0]
            n = int(a[1]) if len(a) > 1 else 1
            mx = int(a[2]) if len(a) > 2 else 18 * 60
            got = [0]

            def pred(k, l):
                if k == "code" and l == lin:
                    got[0] += 1
                return got[0] >= n
            self.wait(pred, code=[lin], max_ticks=mx, what="call %s" % a[0])
        elif op == "count":                        # count the entries of routines from here on
            for name in a:
                if len(self.counted) >= MAX_COUNTED:
                    raise HarnError("count: at most %d routines (the emulator has 16 code "
                                    "breakpoints)" % MAX_COUNTED)
                self.counted[self.routine_lin(name)] = name
                self.counts.setdefault(name, 0)
            self.armed = None
        elif op == "countwrite":
            # `countwrite NAME [OFS]`: count the writes to one byte from here on, stored with the
            # entry counts.  With OFS, NAME is a far pointer variable and the byte is at OFS in
            # the block it points to (a unit's troop count in Entities: one write per unit lost
            # or regained, wherever in the game the write comes from).
            lin = self.row_lin(a[0])
            if lin is None:
                raise HarnError("countwrite: %s does not resolve for %s" % (a[0], self.kind))
            name = a[0]
            if len(a) > 1:
                lin = self.emu.w16(lin + 2) * 16 + self.emu.w16(lin) + int(a[1], 0)
                name = "%s+%s" % (a[0], a[1])
            self.counted_writes[lin] = "write " + name
            self.counts.setdefault("write " + name, 0)
            self.armed = None
        elif op == "iocall":                       # run to the game's Nth file call (needs iotrace)
            n = int(a[0])
            mx = int(a[1]) if len(a) > 1 else 18 * 60
            if not self.scn["iotrace"]:
                raise HarnError("iocall needs `set iotrace 1`")
            if self.io_game < n:
                self.wait(lambda k, l: self.io_game >= n, max_ticks=mx, what="iocall %d" % n)
        elif op == "until":
            name, cmp_, val = a[0], a[1], int(a[2], 0)
            mx = int(a[3]) if len(a) > 3 else 18 * 60
            lin = self.row_lin(name)
            if lin is None:
                raise HarnError("until: %s does not resolve for %s" % (name, self.kind))
            ops = {"==": lambda v: v == val, "!=": lambda v: v != val,
                   ">=": lambda v: v >= val, "<=": lambda v: v <= val}
            if ops[cmp_](e.w16(lin)):
                return
            self.wait(lambda k, l: ops[cmp_](e.w16(lin)), max_ticks=mx, what="until %s" % name)
        elif op == "onwrite":                      # run to the Nth write of a variable's first byte
            n = int(a[1]) if len(a) > 1 else 1
            mx = int(a[2]) if len(a) > 2 else 18 * 60
            lin = self.row_lin(a[0])
            if lin is None:
                raise HarnError("onwrite: %s does not resolve for %s" % (a[0], self.kind))
            for _ in range(n):
                if not self.wait(lambda k, l: k == "write" and l == lin, writes=[lin], max_ticks=mx,
                                 what="call (write of) %s" % a[0]):
                    break
        elif op == "invoke":
            self.invoke(a[0], a[1:])
        elif op == "pokefar":
            # `pokefar NAME OFFSET VALUE`: store one byte at OFFSET in the block the far pointer
            # variable NAME points to.  It sets up a state the game's own keys cannot reach (a
            # hostile unit on a defended square), the same way in both programs.  `NAME[i]`
            # follows the i-th far pointer of an array of them (a leader's sheet in
            # GLeaderSheets).
            name, idx = a[0], 0
            if name.endswith("]") and "[" in name:
                name, idx = name[:-1].split("[")
                idx = int(idx, 0)
            lin = self.row_lin(name)
            if lin is None:
                raise HarnError("pokefar: %s does not resolve for %s" % (name, self.kind))
            lin += 4 * idx
            e.poke8(e.w16(lin + 2) * 16 + e.w16(lin) + int(a[1], 0), int(a[2], 0))
        elif op == "poke":
            # `poke NAME OFFSET VALUE`: store one byte at OFFSET from the variable NAME itself
            # (`pokefar` follows a far pointer instead): a turn counter moved on, the same way in
            # both programs.
            lin = self.row_lin(a[0])
            if lin is None:
                raise HarnError("poke: %s does not resolve for %s" % (a[0], self.kind))
            e.poke8(lin + int(a[1], 0), int(a[2], 0))
        elif op == "tickjump":
            # Move the BIOS clock forward.  The game paces itself by elapsed ticks (a turn every 91,
            # an agent step every 3), counted from stamps it took earlier; the two executables
            # reach the same game event at different times (overlay loads), so those stamps are in
            # different phase.  After a jump larger than every interval all of them have expired
            # in both programs, and the pacing restarts in step.  Use it right after a `call`.
            if self.clock is not None:
                self.clock += int(a[0], 0)
                e.poke32(BDA_TICKS, self.clock)
            else:
                e.poke32(BDA_TICKS, e.w32(BDA_TICKS) + int(a[0], 0))
        elif op == "step":
            # `step N [ROUTINE]`: with the clock stopped, N times move it one tick and run to the
            # next entry of ROUTINE (agnt_drawCursorFrame: once per main-view pass, which the
            # main view runs once a tick) or of draw_pollConfirm (once per poll of a message's
            # wait, inputUpdate and its kin, the only callers).  Units then move as with the clock
            # running, tick by tick, at the same game points in both programs, unlike a jump of
            # many ticks, after which a pass sees them all at once.  (A pass with units on the
            # cursor square, or a turn of the AI with many leaders, takes several ticks of the
            # emulator.)  A wait of another kind, 150 emulator ticks without either, gets its
            # tick from the emulator's clock instead (counted in the log; such a tick lands at
            # the same game point in both programs only if the game is waiting on the clock;
            # `clock stepstall N` sets that wait for a stretch that computes for longer).
            # `stop:ROUTINE` (any number) ends the steps early at an entry of ROUTINE.
            if self.clock is None:
                raise HarnError("step: needs `clock stop`")
            stops = [self.routine_lin(x[5:]) for x in a[1:] if x.startswith("stop:")]
            a = [x for x in a if not x.startswith("stop:")]
            name = a[1] if len(a) > 1 else "agnt_drawCursorFrame"
            lins = [self.routine_lin(name), self.routine_lin("draw_pollConfirm")]
            self.last_call = name
            t0 = [0]
            stray = 0
            for _ in range(int(a[0], 0)):
                self.clock += 1
                e.poke32(BDA_TICKS, self.clock)
                t0[0] = self.ticks
                got = []

                def pred(k, l):
                    if (k == "code" and (l in lins or l in stops)
                            or k == "write" and l == BDA_TICKS and self.ticks > t0[0] + self.step_stall):
                        got.append((k, l))
                        return True
                    return False
                self.wait(pred, code=lins + stops, writes=[BDA_TICKS], max_ticks=0,
                          what="step (call %s)" % name)
                if got and got[0][0] == "code" and got[0][1] in stops:
                    break
                if got and got[0][0] == "write":
                    stray += 1
            if stray:
                self.say("step: %d ticks from the emulator's clock" % stray)
        elif op == "clock":
            # `clock stop` holds the BIOS tick count the game sees (every increment is undone
            # before the game can read it); `clock run` lets it go again.  The game is real-time:
            # buildings go up, animations advance and turns pass by elapsed ticks, and the two
            # executables never take exactly the same time between two game events.  With the
            # clock stopped, time moves only by `tickjump` at exact game events, identically in
            # both programs.  (The harness still counts real ticks for its own waits; the sound
            # drivers run off the timer interrupt itself and are not affected.)  A part of the
            # game that waits for ticks to pass needs `clock run`.
            if a[0] == "stop":
                self.clock = e.w32(BDA_TICKS)
            elif a[0] == "run":
                self.clock = None
            elif a[0] == "jump":
                # The size of the jump that ends a timer wait while the clock is stopped.  The
                # default is longer than any wait in the game, but it is also eleven turns: an
                # arena battle, which waits a tick or two before every step of its agents,
                # needs a small one (`clock jump 2`) for the fight to be more than a blur of
                # turns.  A longer wait then takes several jumps, the same number in both
                # programs.
                self.clock_jump = int(a[1], 0)
            elif a[0] == "stall":
                # How many real ticks without the awaited event are taken for a timer wait.
                # A computation that takes longer than this (a turn with hundreds of units)
                # would get its jump in the middle, at a place that depends on the CPU speed.
                self.clock_stall = int(a[1], 0)
            elif a[0] == "stepstall":
                # The same for `step`: how many real ticks without a main-view pass or a poll
                # are taken for a wait of another kind (150 unless set).
                self.step_stall = int(a[1], 0)
            else:
                raise HarnError("clock stop|run|jump N|stall N|stepstall N")
        elif op == "sample":
            self.sample(a[0] if a else "s%d" % len(self.samples))
        elif op == "emu":                          # raw harness command (debugging aid)
            self.say(e.cmd(" ".join(a), expect=("OK", "DATA")))
        elif op == "shot":
            e.cmd("bmp %s" % os.path.join(self.out, "shot_%s.bmp" % (a[0] if a else "x")))
        else:
            raise HarnError("unknown scenario op %s" % op)

    def go(self):
        status = "ok"
        lineno = 0
        try:
            self.boot()
            for lineno, op, a in self.scn["steps"]:
                if not self.emu.alive():
                    raise HarnError("emulator exited")
                self.do(op, a)
        except (HarnError, OSError) as ex:
            status = "error: %s" % ex
            self.say("RUN STOPPED at scenario step: %s (scenario line %d)" % (ex, lineno))
            try:                                   # keep the state and the screen as a last sample
                if self.emu.alive():
                    if not self.emu.halted:
                        self.emu.halt()
                    self.sample("stopped")
            except Exception:
                pass
        finally:
            try:
                if self.emu.alive() and self.emu.halted:
                    self.emu.cmd("wavstop")
            except Exception:
                pass
            if hasattr(self, "emu"):
                self.emu.close()
        meta = {"exe": self.exe, "kind": self.kind, "map": self.mapfile, "scenario": self.scn_path,
                "psp": getattr(self, "psp", None), "loadseg": getattr(self, "loadseg", None),
                "status": status, "samples": self.samples, "srand8": self.srand_log,
                "io": self.io_log, "dosmem": self.dosmem_log, "files": drive_files(getattr(self, "drive", None)),
                "ticks": self.ticks, "events": self.events}
        json.dump(meta, io.open(os.path.join(self.out, "run.json"), "w"), indent=1)
        return meta


def parse_scenario(path):
    scn = {"cycles": 20000, "args": "", "tick0": 0x10000, "timeseed": 0x00012345, "turbo": 1,
           "startirq": 600, "pitphase": 0.0, "iotrace": 0, "noise": 0.0,
           "timeout": 180, "mouse_xscale": 2, "sbtype": "sb16", "oplmode": "opl2", "xms": "false",
           "ems": "false", "assets": "", "steps": []}
    for n, line in enumerate(io.open(path, encoding="utf-8").read().splitlines(), 1):
        line = line.split("#", 1)[0].strip() if not line.lstrip().startswith("type") else line.strip()
        if not line:
            continue
        w = line.split()
        if w[0] == "set":
            k = w[1]
            v = " ".join(w[2:])
            scn[k] = float(v) if k in ("pitphase", "noise") else int(v, 0) if k in ("cycles", "tick0", "timeseed", "timeout", "mouse_xscale", "turbo", "startirq", "iotrace") else v
        else:
            scn["steps"].append((n, w[0], w[1:]))
    return scn


ROWS = load_rows()
# names the audit tables give to more than one address: a rebuild has one symbol for them, so
# they cannot be resolved by name (reported as unmatched, "ambiguous")
AMBIGUOUS = set(n for n, c in __import__("collections").Counter(
    r.name.upper() for r in ROWS if r.name == r.base).items() if c > 1)



# ---------------------------------------------------------------------------------------------
# snapshot extraction: one sample of one run, with pointer normalisation

def u16(b, o):
    return b[o] | b[o + 1] << 8


def u32(b, o):
    return u16(b, o) | u16(b, o + 2) << 16


class Snapshot:
    def __init__(self, run, layout, k):
        self.run, self.L, self.k = run, layout, k
        self.dir = run["_dir"]
        self.mem = open(os.path.join(self.dir, "mem_%03d.bin" % k), "rb").read()
        self.psp = run["psp"]
        self.loadseg = run["loadseg"]
        self.base = self.loadseg * 16
        self.dgroup_seg = self.loadseg + layout.dgroup_para
        self.stack = None                      # (linear start, size) from the EXE header's SS:SP
        try:
            import struct
            hdr = open(run["exe"], "rb").read(0x1C)
            ss, sp = struct.unpack_from("<HH", hdr, 0x0E)
            self.stack = ((self.loadseg + ss) * 16, sp)
        except (OSError, KeyError, struct.error):
            pass
        # A run of the SDL3 port (scripts/portharn.py) keeps the DOS memory layout, but a far
        # pointer it stores is a host address: into the arena that holds DOS memory, or of a game
        # routine.  far_lin reads both kinds as the DOS linear address they stand for.
        host = run.get("host") or {}
        self.host_arena = host.get("arena")
        self.host_size = host.get("size", 0)
        self.host_funcs = dict((int(a), l) for a, l in host.get("funcs", {}).items())
        self.host_data = host.get("data", [])      # [host address, size, DOS linear address]
        self._host_data_keys = [x[0] for x in self.host_data]
        self.heap = self._walk_heap()
        self.ovrbuf = self._take_overlay_buffer()
        self.dos = self._walk_dos()
        self._hstarts = [b[0] * 16 for b in self.heap]

    # -- memory structure ------------------------------------------------------------------
    def _walk_heap(self):
        """Borland far heap, from the __first/__last words farmalloc keeps in its code segment."""
        f = self.L.far.get("FARMALLOC")
        if not f:
            return []
        cs = (self.loadseg + f[0]) * 16
        code = self.mem[cs + f[1]:cs + f[1] + 0x40]
        i = code.find(b"\x2E\x8B\x16")             # mov dx, cs:[__first]
        if i < 0:
            return []
        var = u16(code, i + 3)
        first, last = u16(self.mem, cs + var), u16(self.mem, cs + var + 2)
        self.heap_vars = (first, last, u16(self.mem, cs + var + 4))
        blocks = []
        seg = first
        while seg and len(blocks) < 20000 and seg < 0xA000:
            size = u16(self.mem, seg * 16)
            blocks.append((seg, size, u16(self.mem, seg * 16 + 2)))
            if seg == last or size == 0:
                break
            seg += size
        return blocks

    def _take_overlay_buffer(self):
        """The VROOMM overlay buffer (__ovrbuffer paragraphs) is the first far-heap block of an
        overlaid executable.  It is runtime state (which overlays happen to be resident), so it is
        taken out of the heap list: the block indices then line up with a non-overlaid rebuild."""
        for r in ROWS:
            if r.name in ("__ovrbuffer", "_ovrbuffer"):
                o, how = self.L.resolve(r)
                break
        else:
            return None
        if o is None or not self.heap:
            return None
        paras = u16(self.mem, self.base + o)
        seg, size, used = self.heap[0]
        if paras and used and paras <= size <= paras + 2:
            self.heap = self.heap[1:]
            return (seg, size)
        return None

    def _walk_dos(self):
        """DOS memory blocks after the program's own (MCB chain from PSP-1)."""
        out = []
        mcb = self.psp - 1
        n = 0
        while n < 200 and mcb < 0xA000:
            sig = self.mem[mcb * 16]
            size = u16(self.mem, mcb * 16 + 3)
            if sig not in (0x4D, 0x5A):
                break
            if mcb != self.psp - 1:
                out.append((mcb + 1, size, u16(self.mem, mcb * 16 + 1)))
            if sig == 0x5A:
                break
            mcb += size + 1
            n += 1
        return out

    def mem_top(self):
        """The segment just past the program's DOS memory block (normally the top of memory)."""
        return self.psp + u16(self.mem, (self.psp - 1) * 16 + 3)

    def heap_block(self, lin):
        import bisect
        i = bisect.bisect_right(self._hstarts, lin) - 1
        if i >= 0:
            seg, size, _ = self.heap[i]
            if lin < (seg + size) * 16:
                return i
        return None

    # -- normalisation ---------------------------------------------------------------------
    def norm_lin(self, lin):
        if lin < 0x500:
            return "bios:%03x" % lin
        if lin >= 0xA0000:
            return "hw:%05x" % lin
        if self.stack and self.stack[0] <= lin < self.stack[0] + self.stack[1]:
            return "stack+%x" % (lin - self.stack[0])
        rel = lin - self.base
        if 0 <= rel < self.L.static_end:
            return self.L.symbolize(rel)
        i = self.heap_block(lin)
        if i is not None:
            return "heap[%d]+%x" % (i, lin - self.heap[i][0] * 16)
        if self.ovrbuf and self.ovrbuf[0] * 16 <= lin < sum(self.ovrbuf) * 16:
            return "ovrbuf+%x" % (lin - self.ovrbuf[0] * 16)
        for j, (seg, size, owner) in enumerate(self.dos):
            if seg * 16 <= lin < (seg + size) * 16:
                return "dos[%d]+%x" % (j, lin - seg * 16)
        if self.psp * 16 <= lin < self.base:
            return "psp+%x" % (lin - self.psp * 16)
        if self.stack and self.stack[0] <= lin < self.stack[0] + 0x10000:
            # above the header's SP: the stack the C start-up set up (_stklen), with the program
            # name and the arguments copied to its top (argv points there)
            return "stack+%x" % (lin - self.stack[0])
        return None

    def far_lin(self, d):
        """The linear address far pointer value `d` points to."""
        if self.host_arena is not None:
            if self.host_arena <= d < self.host_arena + self.host_size:
                return d - self.host_arena
            if d in self.host_funcs:
                return self.host_funcs[d]
            i = self.host_data_at(d)
            if i is not None:
                a, size, lin = self.host_data[i]
                return lin + d - a
        return ((d >> 16) * 16 + (d & 0xFFFF)) & 0xFFFFF

    def host_data_at(self, d):
        """Index in host_data of the port variable that host address `d` falls in, or None."""
        import bisect
        i = bisect.bisect_right(self._host_data_keys, d) - 1
        if i >= 0 and d < self.host_data[i][0] + self.host_data[i][1]:
            return i
        return None

    def norm_far(self, d):
        if d == 0:
            return "NULL"
        if self.host_arena is not None and (self.host_arena <= d < self.host_arena + self.host_size
                                            or d in self.host_funcs or self.host_data_at(d) is not None):
            return self.norm_lin(self.far_lin(d))
        seg, off = d >> 16, d & 0xFFFF
        if not (seg == 0x40 or self.psp <= seg < 0xA000 or 0xA000 <= seg < 0xC000):
            return None
        return self.norm_lin((seg * 16 + off) & 0xFFFFF)

    def norm_seg(self, s):
        if s == self.dgroup_seg:
            return "DGROUP"
        if s == self.loadseg:
            return "LOADSEG"
        if s == self.psp:
            return "PSP"
        if self.stack and s * 16 == self.stack[0]:
            return "SS"
        if not self.psp <= s < 0xA000:
            return None
        top = u16(self.mem, self.psp * 16 + 2)
        if top - 16 <= s <= top:
            return "MEMTOP-%d" % (top - s)
        n = self.norm_lin(s * 16)
        if n and n.startswith("heap["):            # a paragraph inside a heap block (the game's
            return n                               # own allocator hands out segments)
        return n if n and n.endswith("+0") else None

    def cstr(self, d):
        lin = self.far_lin(d)
        b = self.mem[lin:lin + 128]
        e = b.find(b"\0")
        if e < 2:
            return None
        s = b[:e]
        return s if all(32 <= c < 127 or c in (9, 10, 13) or c >= 128 for c in s) else None

    def describe(self, b):
        """Human form of a value: hex, plus the pointer reading for 4/2-byte values."""
        h = b[:24].hex() + ("..." if len(b) > 24 else "")
        if len(b) == 4:
            n = self.norm_far(u32(b, 0))
            if n and n != "NULL":
                h += " (%s)" % n
        elif len(b) == 2:
            h += " (%d)" % u16(b, 0)
        elif len(b) == 1:
            h += " (%d)" % b[0]
        return h

    # -- rows ------------------------------------------------------------------------------
    def row_bytes(self, row):
        o, how = self.L.resolve(row)
        if o is None:
            return None
        lin = self.base + o
        return self.mem[lin:lin + row.size]

    def row_window(self, row, pad):
        o, how = self.L.resolve(row)
        if o is None or o < pad:
            return None
        lin = self.base + o
        return self.mem[lin - pad:lin + row.size + pad]

    def row_lin(self, name):
        if name.startswith("@"):                   # raw linear address (debugging)
            return int(name[1:], 16)
        for r in ROWS:
            if r.name == name:
                o, _ = self.L.resolve(r)
                return None if o is None else self.base + o
        o = self.L.sym.get(name.upper())
        return None if o is None else self.base + o

    def far_at(self, name):
        """Linear address the far pointer variable `name` points to, or None."""
        p = self.row_lin(name)
        if p is None:
            return None
        v = u32(self.mem, p)
        return self.far_lin(v) if v else None


def ptr_equal(sa, sb, x, y):
    if x == y:
        return True
    na, nb = sa.norm_far(x), sb.norm_far(y)
    if na is not None and na == nb:
        return True
    if na is not None and nb is not None:          # pointers to equal C strings (string pools)
        ca, cb = sa.cstr(x), sb.cstr(y)
        if ca is not None and ca == cb:
            return True
    return False


def adopt_ptrs(a, b, sa, sb):
    """For a run of the SDL3 port (`sb`): where `b` holds a host pointer to the same place as the
    DOS far pointer at the same offset of `a`, put `a`'s bytes into `b` (bytearray), so that the
    heuristics below, which patch single bytes, see one representation."""
    if sb.host_arena is None or a == b:
        return
    n = min(len(a), len(b))
    i = 0
    while i < n:
        j = min(n, i + 256)
        if a[i:j] == b[i:j]:
            i = j
            continue
        while i < j and a[i] == b[i]:
            i += 1
        if i >= j:
            continue
        starts = [s for s in range(max(0, i - 3), i + 1) if s + 4 <= n]
        # an exact pointer first: the torn match is loose and would take a pointer one byte off
        s = next((s for s in starts if ptr_equal(sa, sb, u32(a, s), u32(b, s))), None)
        if s is None:
            s = next((s for s in starts if torn_ptr_equal(a, b, s, sa, sb)), None)
        if s is None:
            s = next((s for s in starts if stale_half_ptr_equal(a, b, s, sa, sb)), None)
        if s is not None:
            b[s:s + 4] = a[s:s + 4]
            i = s + 4
        else:
            i += 1


def torn_ptr_equal(a, b, s, sa, sb):
    """A pointer whose top byte both programs overwrote with the same byte (stale pointers in
    freed memory a later block reuses): `b`'s host pointer completed with the arena's top byte
    against `a`'s DOS pointer with any segment high byte; the three bytes left (offset and the
    segment's low byte) must agree."""
    if a[s + 3] != b[s + 3]:
        return False
    hb = u32(b, s) & 0xFFFFFF | (sb.host_arena & 0xFF000000)
    if not sb.host_arena <= hb < sb.host_arena + 0x110000:
        return False
    lo = u32(a, s) & 0xFFFFFF
    return any(ptr_equal(sa, sb, lo | x << 24, hb) for x in range(256))


def stale_half_ptr_equal(a, b, s, sa, sb):
    """A pointer whose offset word both programs overwrote with the same word (a 16-bit store
    into freed memory a later block reuses): only the segment half is left of the old pointer,
    a DOS segment in `a` and the top half of a host address in `b`.  Those agree when the 64 KB
    the DOS segment spans overlaps the 64 KB of the arena the host half spans."""
    if a[s:s + 2] != b[s:s + 2]:
        return False
    lo = (u16(b, s + 2) << 16) - sb.host_arena
    if not -0xFFFF <= lo < sb.host_size:
        return False
    da = u16(a, s + 2) * 16
    return da <= lo + 0xFFFF and lo <= da + 0xFFFF


def first_diff(a, b, sa, sb, stale=()):
    """Offset of the first difference that pointer normalisation cannot explain, or None.
    `stale`: high-byte differences of relocated segments to accept on a lone byte (see compare)."""
    if a == b:
        return None
    n = min(len(a), len(b))
    i = 0
    while i < n:
        if a[i] == b[i]:
            i += 1
            continue
        nxt = None
        for s in range(max(0, i - 3), i + 1):
            if s + 4 <= n and ptr_equal(sa, sb, u32(a, s), u32(b, s)):
                nxt = s + 4
                break
        if nxt is None:
            for s in (i - 1, i):
                if s >= 0 and s + 2 <= n:
                    x, y = sa.norm_seg(u16(a, s)), sb.norm_seg(u16(b, s))
                    if x is not None and x == y:
                        nxt = s + 2
                        break
        if nxt is None and stale and (b[i] - a[i]) & 0xFF in stale and \
                (i + 1 >= n or a[i + 1] == b[i + 1]):
            nxt = i + 1
        if nxt is None:
            return i
        i = nxt
    return None if len(a) == len(b) else n


# ---------------------------------------------------------------------------------------------
# video / audio artefacts

def load_vram(d, k):
    p = os.path.join(d, "vram_%03d.bin" % k)
    if not os.path.exists(p):
        return None
    fb = open(p, "rb").read()[:0x40000]
    meta = io.open(p + ".meta", encoding="latin-1").read().splitlines()
    info = dict(re.findall(r"(\w+)=(\S+)", meta[0]))
    pal = []
    for line in meta[1:]:
        if line.startswith("pal "):
            _, i, r, g, b = line.split()
            pal.append((int(r), int(g), int(b)))
    txt = open(os.path.join(d, "text_%03d.bin" % k), "rb").read()
    with open(os.path.join(d, "mem_%03d.bin" % k), "rb") as fh:
        fh.seek(0x449)
        bios_mode = fh.read(1)[0]
    return {"fb": fb, "pal": pal, "mode": bios_mode, "vgamode": int(info.get("mode", -1)),
            "is_text": bios_mode in (0, 1, 2, 3, 7),
            "size": "%sx%s" % (info.get("width"), info.get("height")), "text": txt}


def vram_layout(fb):
    """'chain4' when only the first 4 bytes of each 16 hold data (mode 13h as DOSBox-X stores
    it), else 'planar' (unchained: linear offset = y*320 + x)."""
    for i in range(0, len(fb), 16):
        if fb[i + 4:i + 16].strip(b"\0"):
            return "planar"
    return "chain4"


def vram_xy(layout, off):
    if layout == "chain4":
        a = (off >> 4) * 4 + (off & 3)
    else:
        a = off
    return "page %d x=%d y=%d" % (a // 64000, a % 320, (a % 64000) // 320)


def vram_png(v, path):
    try:
        from PIL import Image
    except ImportError:
        return
    pal = []
    for r, g, b in v["pal"]:
        pal += [r * 4 & 255, g * 4 & 255, b * 4 & 255]
    fb = v["fb"]
    if vram_layout(fb) == "chain4":
        px = bytes(fb[16 * (a >> 2) + (a & 3)] for a in range(64000))
        im = Image.frombytes("P", (320, 200), px)
    else:
        im = Image.frombytes("P", (320, len(fb) // 320), fb)
    im.putpalette(pal + [0] * (768 - len(pal)))
    im.convert("RGB").save(path)


def wav_data(path):
    if not os.path.exists(path):
        return None
    b = open(path, "rb").read()
    i = b.find(b"data")
    if i < 0:
        return b""
    return b[i + 8:]


# ---------------------------------------------------------------------------------------------
# comparison

class Divergence:
    def __init__(self, cat, k, label, item, field, a, b, extra=""):
        self.cat, self.k, self.label, self.item, self.field = cat, k, label, item, field
        self.a, self.b, self.extra = a, b, extra

    def text(self):
        return ("sample %d (%s): %s%s\n        A: %s\n        B: %s%s" %
                (self.k, self.label, self.item, (" " + self.field) if self.field else "",
                 self.a, self.b, ("\n        " + self.extra) if self.extra else ""))

    def json(self):
        return dict(self.__dict__)


def load_run(d):
    run = json.load(io.open(os.path.join(d, "run.json")))
    run["_dir"] = os.path.abspath(d)
    lay = Layout(run["kind"], run["exe"], run["map"])
    return run, lay


def io_stream(run):
    """The run's file calls as comparable tuples: handles become file names, and the calls on the
    executable itself (the overlay manager loading code) are left out."""
    names = {}                     # handle -> name
    out = []
    pending = None                 # name of an open whose handle is not known yet
    prev_used = None
    for ev in run.get("io", []):
        if pending is not None and prev_used is not None:
            new = [h for h in ev["used"] if h not in prev_used]
            if new:
                names[new[0]] = pending
            pending = None
        prev_used = ev["used"]
        op = ev["op"]
        if op in ("open", "create"):
            nm = ev["name"].replace("/", "\\").split("\\")[-1].upper()
            pending = nm
            if not nm.endswith(".EXE"):
                out.append((ev["k"], op, nm, ev["al"]))
        elif op in ("delete", "findfirst", "rename", "chdir"):
            out.append((ev["k"], op, ev["name"].replace("/", "\\").split("\\")[-1].upper(), 0))
        else:
            h = ev["bx"]
            nm = names.get(h, "handle%d" % h)
            if nm.endswith(".EXE"):
                continue
            if h < 5:
                continue                           # console
            if op == "seek":
                out.append((ev["k"], op, nm, (ev["al"], ev["cx"] << 16 | ev["dx"])))
            elif op in ("read", "write"):
                out.append((ev["k"], op, nm, ev["cx"]))
            else:
                out.append((ev["k"], op, nm, 0))
                names.pop(h, None)
    return out


# State that depends on where things lie in memory even in the original, so it cannot be compared:
# (owning global of the heap block, byte offset in the block's data, bits to ignore, why).
LAYOUT_DEPENDENT = [
    # init_generateMap decides MAPF_FLIPPED (0x04) from the heights of the row below; for the last
    # row (59) that is one row past GMapCells: whatever memory follows it, the header of the next
    # far-heap block (whose second word is a segment number), that block's bytes, and the DOS
    # memory block headers the C runtime left there while the heap grew (their place follows the
    # load address).  So the bit of every cell of row 59 follows the memory layout, in the
    # original too.  What the game derives from it (water flags, the picture) is still compared.
    ("GMapFlags", (59 * 148 + col) * 2, 0x04, "reads past GMapCells")
    for col in range(148)
]


ENTITY_SIZE = 0x37             # sizeof(entity_t)

# State the game advances by the BIOS clock, not by its own events.  The two programs reach a
# game event after slightly different emulated time (the original spends longer loading overlays),
# so these may differ by the ticks that lag is worth; such a difference is reported as timing.
#  - grec_t.buildTimer (GRecords, 21f2:0000, 18-byte records): +1 every 2 ticks while a building
#    goes up (draw_advanceRecordFrames)
#  - BlitFrame: the idle animation in the control panel, a frame every 4 ticks
#    (minimap_flashPalette); it is drawn in ANIM_RECT and touches its picture in the resource
#    cache, which moves that record in the cache's use order (cte_t.prev/next)
GREC_SEG, GREC_SIZE, GREC_TIMER_TOL = 0x21F2, 18, 4
ANIM_RECT = (211, 175, 223, 178)
CTE_SIZE, CTE_LINKS = 21, (9, 17)
# The resource cache's most and least recently used records (StshCacheHead / StshCacheTail): the
# idle animation's picture is touched at each frame, so they follow the frame as the use order does.
CACHE_END_ROWS = ("Stsh_2410_47f6", "Stsh_2410_47f6.seg", "StshCtPtr2", "StshCtPtr2.seg")


# Mixer-output comparison (d) in compare(): the level tolerance, and the interval length under
# which an interval is all edge and not judged: 15%, half a second.
# WAV_CAT is the category of a level that differs beyond them: "audio" (a failure) between two
# DOSBox runs; scripts/portharn.py makes it "driver" (informational) for the port, whose mixer
# and OPL core are not DOSBox's emulation of the sound cards (what the game asks them to play
# is still compared: the game's sound and music state rows).
WAV_TOL = 0.15
WAV_EDGE_S = 0.5
WAV_CAT = "audio"

# The music sequence is freed when the MIDI driver reports the song over (audio.c, the caller
# of midGetSequenceStatus), which the driver decides by playback time: in DOSBox by the emulated
# timer, which keeps running while the harness holds the game's clock, in the port by its virtual
# ticks.  SONG_END_CAT is the category of MUSHandle being freed in one program and not yet in the
# other: None (judged by the row's own category) between two DOSBox runs; scripts/portharn.py
# makes it "driver".  A handle that differs while held in both is still compared.
SONG_END_ROWS = ("MUSHandle", "MUSHandle.seg")
SONG_END_CAT = None

# The count of waits on the timer that a clock jump ended.  Between two DOSBox runs a different
# count means the programs waited differently ("game").  The port's clock moves by routine
# entries, not by DOS's CPU, so a long computation can stall past `clock stall` in one program
# only and take a jump there that changes nothing the game keeps; scripts/portharn.py makes it
# "timing" (what such a jump does change, the game's state, is still compared).
JUMPS_CAT = "game"


# agnt_t.facing (+0x0F) and agnt_t.missileLeft (+0x0B, copied from facing) of Agnts (1726:0000,
# 24 records of 0x34 bytes).  agentai_pickAnimation leaves `facing` unset for a stunned agent and a
# dying one with the 0x12 animation, and the original stores what its stack slot [bp-2] holds: the
# low byte of the frame pointer agentai_thinkAgent saved there, i.e. of a stack address, which
# follows the call chain the battle runs under (0xAA, 0xB4, ...).  The game reads both fields only
# as zero or not (the blitters' mirror flag included), so nonzero values compare equal.
AGNT_SEG, AGNT_SIZE, AGNT_END, AGNT_BOOL_FIELDS = 0x1726, 0x34, 24 * 0x34, (0x0B, 0x0F)


def mask_agent_bools(r, a, b):
    """Make Agnts' facing/missileLeft bytes that are both nonzero equal."""
    a, b = bytearray(a), bytearray(b)
    for i in range(len(a)):
        o = r.ofs + i
        if o < AGNT_END and o % AGNT_SIZE in AGNT_BOOL_FIELDS and a[i] != b[i] and a[i] and b[i]:
            b[i] = a[i]
    return bytes(a), bytes(b)


def mask_build_timers(r, a, b):
    """Make grec_t.buildTimer words that differ by at most GREC_TIMER_TOL equal.  Returns
    (a, b, index of the first record masked or None)."""
    a, b, first = bytearray(a), bytearray(b), None
    for o in range((-r.ofs) % GREC_SIZE, len(a) - 1, GREC_SIZE):
        x, y = u16(a, o), u16(b, o)
        if x != y and abs(x - y) <= GREC_TIMER_TOL:
            b[o:o + 2] = a[o:o + 2]
            if first is None:
                first = (r.ofs + o) // GREC_SIZE
    return bytes(a), bytes(b), first


# Runs recorded before the overlay routines were renamed (commit b0add865) count routines under
# their old names, ovcNN_name: the module the overlay number became.
OVC_MODULES = dict(enumerate((
    None, "driver", "draw", "font", "lbm", "error", "blit", "shapes", "cursor", "init", "mapview",
    "audio", "agent", "minimap", "turn", "sprite", "menu", "stash", "leader", "save", "stcache",
    "manage", "party", "bldrec", "battle", "intel", "path", "spells", "ui", "anim", "waves",
    "config", "heap", "stats", "orders", "bldmenu", "rating", "season", "scores", "advisor",
    "palette", "fight", "demo", "fli", "loadgfx", "land", "lategfx", "bldinfo", "restgfx",
    "agentai", "textui")))


def renamed(name):
    return re.sub(r"\bovc(\d\d)_", lambda m: (OVC_MODULES.get(int(m.group(1))) or m.group(0)[:-1]) + "_", name)


def compare(da, db, out=None, max_list=40, noise=None, collect=None):
    """Compare two runs.  `noise` is a third run: the executable of `da` again at another CPU
    speed.  The game free-runs against the BIOS clock in places (a turn every 91 ticks, redraws
    throttled to 2 ticks), so some state - which animation frames were drawn, hence the order of
    resource loads and the cache - depends on speed in the original itself.  Whatever differs
    between `da` and `noise` at a sample is not determined by the game and is reported as timing.
    `collect`: internal, receives the raw divergences instead of a report."""
    noise_keys, noise_io = set(), None
    if noise:
        got = {}
        compare(da, noise, noise=None, collect=got)
        noise_keys = set((dv.k, dv.item) for dv in got["all"] if dv.cat in CONTROL_CATS)
        noise_io = got["io_bad"]
    ra, la = load_run(da)
    rb, lb = load_run(db)
    n = min(len(ra["samples"]), len(rb["samples"]))
    cats = CONTROL_CATS + INFO_CATS
    first = {c: None for c in cats}
    counts = {c: [] for c in cats}                 # per sample: diverging items
    details = {c: [] for c in cats}                # every divergence at the first diverging sample
    everything = []                                # every divergence at every sample (all.txt)
    unmatched = {}
    for r in ROWS:
        if la.resolve(r)[0] is None or lb.resolve(r)[0] is None:
            unmatched.setdefault(r.cat, []).append(r)
    unmatched_keys = set(r.key for v in unmatched.values() for r in v)

    def hit(dv):
        if (dv.k, dv.item) in noise_keys and dv.cat in CONTROL_CATS:
            dv.extra = ("%s (%s; the original varies here with CPU speed)" % (dv.extra, dv.cat)).strip()
            dv.cat = "timing"
        c = dv.cat
        if first[c] is None or first[c].k == dv.k:
            if first[c] is None:
                first[c] = dv
            details[c].append(dv)
        everything.append(dv)
        cur[c] += 1

    for k in range(n):
        sa_meta, sb_meta = ra["samples"][k], rb["samples"][k]
        label = sa_meta["label"]
        sa, sb = Snapshot(ra, la, k), Snapshot(rb, lb, k)
        cur = {c: 0 for c in cats}

        # (a) static state rows, by category
        owners = {}
        fa0, fb0 = sa.row_lin("BlitFrame"), sb.row_lin("BlitFrame")
        idle_shift = None not in (fa0, fb0) and sa.mem[fa0] != sb.mem[fb0]     # see ANIM_RECT
        for r in ROWS:
            if r.key in unmatched_keys:
                continue
            a, b = sa.row_bytes(r), sb.row_bytes(r)
            if r.seg == GREC_SEG and a != b:
                a, b, rec = mask_build_timers(r, a, b)
                if rec is not None:
                    hit(Divergence("timing", k, label, "GRecords[%d].buildTimer" % rec, "",
                                   "", "", "wall-clock counter, within %d" % GREC_TIMER_TOL))
                if a == b:
                    continue
            if r.seg == AGNT_SEG and r.ofs < AGNT_END and a != b:
                a, b = mask_agent_bools(r, a, b)
                if a == b:
                    continue
            if r.size >= 4 and (r.size == 4 or r.kind in ("farptr", "table")):
                for o in range(0, r.size - 3, 4):      # remember which global owns which heap block
                    nm = sa.norm_far(u32(a, o)) or ""
                    if nm.startswith("heap[") and nm.split("+")[0] not in owners:
                        owners[nm.split("+")[0]] = (r.name if o == 0 else "%s+%d" % (r.name, o), r.cat)
            i = first_diff(a, b, sa, sb)
            if i is not None:
                # a far pointer may straddle this row and its neighbours (rows follow symbol
                # labels, not types): retry with 3 bytes of context on each side
                wa, wb = sa.row_window(r, 3), sb.row_window(r, 3)
                if wa is not None and wb is not None:
                    j = first_diff(wa, wb, sa, sb)
                    while j is not None and not (3 <= j < 3 + r.size):
                        if j >= 3 + r.size:
                            j = None
                            break
                        nj = first_diff(wa[j + 1:], wb[j + 1:], sa, sb)
                        j = None if nj is None else j + 1 + nj
                    i = None if j is None else j - 3
            if i is not None:
                w = 4 if r.size >= 4 and r.kind in ("farptr", "table") else min(r.size, 2) if r.size <= 2 else 1
                s0 = i - i % w if w > 1 else i
                cat = r.cat
                if SONG_END_CAT and r.name in SONG_END_ROWS and (not any(a) or not any(b)):
                    cat = SONG_END_CAT             # the song ended in one program only
                if idle_shift and r.name in CACHE_END_ROWS:
                    cat = "timing"                 # the idle animation touched another picture last
                hit(Divergence(cat, k, label, r.name, ("+%d" % i) if r.size > 1 else "",
                               sa.describe(a[s0:s0 + max(w, 1)] if r.size > 4 else a),
                               sb.describe(b[s0:s0 + max(w, 1)] if r.size > 4 else b),
                               "orig %04x:%04x size %d" % (r.seg, r.ofs, r.size)))

        # typed heap tables
        for ptr, cnt, stride, fields in HEAP_TABLES:
            pa, pb = sa.row_lin(ptr), sb.row_lin(ptr)
            ca, cb = sa.row_lin(cnt), sb.row_lin(cnt)
            if None in (pa, pb, ca, cb):
                continue
            na, nb = u16(sa.mem, ca), u16(sb.mem, cb)
            fa, fb_ = u32(sa.mem, pa), u32(sb.mem, pb)
            if not fa or not fb_:
                continue
            la_, lb_ = sa.far_lin(fa), sb.far_lin(fb_)
            for i in range(min(na, nb, 4096)):
                ea = sa.mem[la_ + i * stride:la_ + (i + 1) * stride]
                eb = sb.mem[lb_ + i * stride:lb_ + (i + 1) * stride]
                if ea != eb:
                    for fname, fo, fs in fields:
                        if ea[fo:fo + fs] != eb[fo:fo + fs]:
                            hit(Divergence("game", k, label, "%s[%d].%s" % (ptr, i, fname), "",
                                           sa.describe(ea[fo:fo + fs]), sb.describe(eb[fo:fo + fs])))
                            break

        # far heap, block by block (contents of used blocks; free blocks by size only)
        ent_a, ent_b = sa.far_at("Entities"), sb.far_at("Entities")
        fa_, fb_ = sa.row_lin("BlitFrame"), sb.row_lin("BlitFrame")
        anim_shift = None not in (fa_, fb_) and sa.mem[fa_] != sb.mem[fb_]
        cte_a = sa.far_at("LbmBigcomp50x42") if anim_shift else None     # a record of the table
        anim_noted = False
        arena_a = sa.row_lin("HeapMin")
        arena_a = None if arena_a is None else u16(sa.mem, arena_a) * 16
        if len(sa.heap) != len(sb.heap):
            hit(Divergence("game", k, label, "far heap", "block count", len(sa.heap), len(sb.heap)))
        for i in range(min(len(sa.heap), len(sb.heap))):
            (sga, sza, fla), (sgb, szb, flb) = sa.heap[i], sb.heap[i]
            own, cat = owners.get("heap[%d]" % i, ("", "game"))
            item = "heap[%d]%s" % (i, (" (%s)" % own) if own else "")
            if sza != szb or bool(fla) != bool(flb):
                hit(Divergence(cat, k, label, item, "header", "size %d used %d" % (sza, bool(fla)),
                               "size %d used %d" % (szb, bool(flb))))
                continue
            if not fla:
                continue
            a = sa.mem[sga * 16 + 4:(sga + sza) * 16]
            b = sb.mem[sgb * 16 + 4:(sgb + szb) * 16]
            # The sound drivers (DIGPAK, MIDPAK and its .ADV) are third-party images loaded from
            # disk; their private state follows the sound card and the timer, not the game.
            if any(sig in a[:64] for sig in (b"DIGPAK", b"MIDPAK", b"Copyright")):
                cat = "driver"
            # DOS leaves the first five bytes of a memory control block wherever the program's
            # block once ended (the C runtime grows it step by step, in 1 KB steps counted from
            # its PSP).  Heap bytes the game never wrote keep them; where they lie depends on the
            # executable's size and load address, not on the game.  When the game has written over
            # the first bytes of such a header (the same in both programs), its tail can be left:
            # owner 0 and the size of the free block that followed, top of memory - segment - 1.
            a, b = bytearray(a), bytearray(b)
            adopt_ptrs(a, b, sa, sb)
            for o in range(12, len(a) - 5, 16):
                for x, y, sx, sgx in ((a, b, sa, sga), (b, a, sb, sgb)):
                    if x[o] in (0x4D, 0x5A) and x[o + 1] == 0 and x[o + 2] == 0 and not any(y[o:o + 5]):
                        x[o:o + 5] = b"\0" * 5    # one side: a free block's header; other: nothing
                        break
                    free = sx.mem_top() - ((sgx * 16 + 4 + o) >> 4) - 1
                    tail = bytes((0, 0, free & 0xFF, free >> 8 & 0xFF))
                    n_ = next((n_ for n_ in range(1, 5) if x[o + n_:o + 5] == tail[n_ - 1:] and
                               any(x[o + n_:o + 5]) and not any(y[o + n_:o + 5]) and
                               x[o:o + n_] == y[o:o + n_]), None)
                    if n_ is not None:
                        x[o + n_:o + 5] = b"\0" * (5 - n_)
                        break
            # A header that lay at the block's own paragraph keeps only its fifth byte, the free
            # size's high byte, after the heap wrote its 4-byte block header over the rest; the
            # other program has there whatever the game left (its header lay elsewhere).  The
            # free block then ran to the top of conventional memory.
            for x, y, sx, sgx in ((a, b, sa, sga), (b, a, sb, sgb)):
                top = u16(sx.mem, 0x413) * 64        # top of conventional memory (BIOS, in KB)
                if a and x[0] != y[0] and x[0] == (top - sgx - 1) >> 8 & 0xFF:
                    x[0] = y[0]
                    break
            for name, o, bits, why in LAYOUT_DEPENDENT:
                if own == name and o < len(a):
                    a[o] &= ~bits & 0xFF
                    b[o] &= ~bits & 0xFF
            # attact_updateEngaged ORs the flags of the four cells around alignUp4(x) - 2; for an
            # entity at x < 2 in row 0 (unused records sit at 0,0) those are the two words before
            # GMapFlags: the far-heap header, whose second word is a segment number.  The
            # "engaged" byte (+0x18) of such records follows the memory layout, in the original too.
            if ent_a is not None and ent_a == sga * 16 + 4 and ent_b == sgb * 16 + 4:
                for o in range(0, len(a) - ENTITY_SIZE + 1, ENTITY_SIZE):
                    for x in (a, b):
                        if u16(x, o) < 2 and u16(x, o + 2) == 0:
                            a[o + 0x18] = b[o + 0x18] = 0
            if cte_a is not None and sga * 16 <= cte_a < (sga + sza) * 16:      # see ANIM_RECT
                for o in range(0, len(a) - CTE_SIZE + 1, CTE_SIZE):
                    if a[o + CTE_LINKS[0]:o + CTE_LINKS[1]] != b[o + CTE_LINKS[0]:o + CTE_LINKS[1]]:
                        if not anim_noted:
                            anim_noted = True
                            hit(Divergence("timing", k, label, item, "record %d use order" % (o // CTE_SIZE),
                                           "", "", "the idle animation is in another frame"))
                        b[o + CTE_LINKS[0]:o + CTE_LINKS[1]] = a[o + CTE_LINKS[0]:o + CTE_LINKS[1]]
            # The stash arena is reused without clearing, so a block can keep half of an old far
            # pointer: the high byte of a segment whose low byte was overwritten.  It differs by
            # the high byte of the distance between the two programs' heaps (or one more, carry).
            stale = ()
            if arena_a is not None and sga != sgb and sga * 16 <= arena_a < (sga + sza) * 16:
                d = (sgb - sga) >> 8 & 0xFF
                stale = (d, (d + 1) & 0xFF)
            a, b = bytes(a), bytes(b)
            j = first_diff(a, b, sa, sb, stale)
            if j is not None:
                hit(Divergence(cat, k, label, item, "+%d" % (j + 4), sa.describe(a[j:j + 4]),
                               sb.describe(b[j:j + 4])))

        # rng: srand8 seed sequence up to this sample
        sra = [s[1] for s in ra["srand8"] if s[0] <= k]
        srb = [s[1] for s in rb["srand8"] if s[0] <= k]
        if sra != srb:
            j = next((i for i in range(min(len(sra), len(srb))) if sra[i] != srb[i]),
                     min(len(sra), len(srb)))
            hit(Divergence("game", k, label, "srand8 seeds", "call #%d" % j,
                           sra[j] if j < len(sra) else "-", srb[j] if j < len(srb) else "-"))

        # (b) UI extras: DOS mouse driver, BIOS keyboard / video mode
        for f in ("x", "y", "btn"):
            va, vb = sa_meta["mouse"].get(f), sb_meta["mouse"].get(f)
            if va != vb:
                hit(Divergence("ui", k, label, "mouse driver", f, va, vb))
        for nm, o, sz in (("BDA video mode", 0x449, 1), ("BDA keyboard flags", 0x417, 2),
                          ("BDA keyboard head", 0x41A, 2), ("BDA keyboard tail", 0x41C, 2)):
            if sa.mem[o:o + sz] != sb.mem[o:o + sz]:
                hit(Divergence("ui", k, label, nm, "", sa.mem[o:o + sz].hex(), sb.mem[o:o + sz].hex()))

        ca, cb = ra["samples"][k].get("calls", {}), rb["samples"][k].get("calls", {})
        ca, cb = ({renamed(nm): v for nm, v in c.items()} for c in (ca, cb))
        for name in sorted(set(ca) | set(cb)):
            if ca.get(name) != cb.get(name):
                hit(Divergence("game", k, label, "entries of " + name, "", ca.get(name), cb.get(name)))

        ja, jb = ra["samples"][k].get("clock_jumps", 0), rb["samples"][k].get("clock_jumps", 0)
        if ja != jb:
            hit(Divergence(JUMPS_CAT, k, label, "waits on the timer (clock jumps)", "", ja, jb))

        # (c) video: VGA memory as palette colours, palette, mode, text buffer
        va, vb = load_vram(ra["_dir"], k), load_vram(rb["_dir"], k)
        if va and vb:
            if va["mode"] != vb["mode"] or va["size"] != vb["size"]:
                hit(Divergence("video", k, label, "video mode", "", "%d %s" % (va["mode"], va["size"]),
                               "%d %s" % (vb["mode"], vb["size"])))
            elif va["is_text"]:
                va["text"], vb["text"] = shell_rows_blank(va["text"]), shell_rows_blank(vb["text"])
                if va["text"] != vb["text"]:
                    j = next(i for i in range(len(va["text"])) if va["text"][i] != vb["text"][i])
                    hit(Divergence("video", k, label, "text screen", "row %d col %d" % (j // 160, j % 160 // 2),
                                   va["text"][j - j % 2:j - j % 2 + 2].hex(), vb["text"][j - j % 2:j - j % 2 + 2].hex()))
            else:
                # the blink phase follows the clock, not the game: reported as timing, and the
                # pixels are compared as if both were in A's phase
                fl = [i for i in FLASH_PALETTE if va["pal"][i] != vb["pal"][i]]
                if fl:
                    hit(Divergence("timing", k, label, "flash palette phase", "[%d]" % fl[0],
                                   va["pal"][fl[0]], vb["pal"][fl[0]]))
                    vb["pal"] = list(vb["pal"])
                    for i in fl:
                        vb["pal"][i] = va["pal"][i]
                ta = bytes(_rgb_table(va["pal"]))
                tb = bytes(_rgb_table(vb["pal"]))
                if va["fb"] != vb["fb"] or ta != tb:
                    diff = _first_pixel_diff(va, vb, ANIM_RECT if anim_shift else None)
                    if diff is not None:
                        j, cnt = diff
                        lay = vram_layout(va["fb"])
                        ia, ib = va["fb"][j], vb["fb"][j]
                        hit(Divergence("video", k, label, "pixel", "%s (%s)" % (vram_xy(lay, j), lay),
                                       "index %d rgb %s" % (ia, va["pal"][ia]),
                                       "index %d rgb %s" % (ib, vb["pal"][ib]),
                                       "%d of %d VRAM bytes differ in colour" % (cnt, len(va["fb"]))))
                    pj = next((i for i in range(256) if va["pal"][i] != vb["pal"][i]), None)
                    if pj is not None:
                        hit(Divergence("video", k, label, "palette", "[%d]" % pj, va["pal"][pj], vb["pal"][pj]))

        # (d) audio output: the mixer capture for the interval that ends at this sample
        wa = wav_data(os.path.join(ra["_dir"], "wav_%03d.wav" % k))
        wb = wav_data(os.path.join(rb["_dir"], "wav_%03d.wav" % k))
        if (wa is not None or wb is not None) and wa != wb:
            wa, wb = wa or b"", wb or b""
            m = min(len(wa), len(wb))
            j = next((i for i in range(0, m, 4) if wa[i:i + 4] != wb[i:i + 4]), m)
            # The two builds reach a sync point after different emulated time (overlay loads), so
            # the capture of an interval is shifted and cut differently: sample-exact equality is
            # only expected between two runs of one executable.  The length of the interval is
            # time, not sound; a level within 15% is "the same sounds", and the exact first
            # difference is kept as timing information.
            ra_, rb_ = _arms(wa), _arms(wb)
            close = (min(len(wa), len(wb)) >= 0.5 * max(len(wa), len(wb), 1) and
                     abs(ra_ - rb_) <= max(WAV_TOL * max(ra_, rb_), 50.0))  # 50: near silence
            if max(len(wa), len(wb)) < 4 * 22050 * WAV_EDGE_S:   # too short: all edge, nothing to judge
                close = True
            if not close:
                # a sound that straddles the sample point lands in different intervals, and one
                # longer than a short interval in several: judge this interval together with up to
                # two before it and two after it
                def span(run, lo, hi):
                    parts = [wav_data(os.path.join(run["_dir"], "wav_%03d.wav" % kk)) for kk in range(lo, hi + 1)]
                    return None if any(x is None for x in parts) else b"".join(parts)
                for lo in range(k, max(k - 2, 0) - 1, -1):
                    for hi in range(k, min(k + 2, n - 1) + 1):
                        if close or (lo, hi) == (k, k):
                            continue
                        ua, ub = span(ra, lo, hi), span(rb, lo, hi)
                        if ua is not None and ub is not None and \
                                abs(_arms(ua) - _arms(ub)) <= max(WAV_TOL * max(_arms(ua), _arms(ub)), 50.0):
                            close = True
            hit(Divergence("timing" if close else WAV_CAT, k, label, "mixer output (wav)", "frame %d (%.3f s into the interval)" % (j // 4, j / 4 / 22050.0),
                           "%d frames, level %.1f" % (len(wa) // 4, ra_), "%d frames, level %.1f" % (len(wb) // 4, rb_)))

        for c in cats:
            counts[c].append(cur[c])

    # (z) the file calls, as one sequence over the whole run (their split over the samples moves
    # with load times, so only order and content are compared)
    ia, ib = io_stream(ra), io_stream(rb)
    bad = None
    if ia or ib:
        m = min(len(ia), len(ib))
        bad = next((i for i in range(m) if ia[i][1:] != ib[i][1:]), None)
        if bad is not None and noise_io is not None and noise_io <= bad:
            io_note = ("%d / %d file calls, first difference at #%d; the original's own order varies "
                       "with CPU speed from #%d on (timing)" % (len(ia), len(ib), bad, noise_io))
            bad = None
        elif bad is not None:
            dv = Divergence("io", ia[bad][0], "file call #%d" % bad, "%s %s" % ia[bad][1:3], "",
                            str(ia[bad][3]), "%s %s %s" % ib[bad][1:], "of %d / %d calls" % (len(ia), len(ib)))
            first["io"] = dv
            details["io"].append(dv)
            everything.append(dv)
            io_note = "%d / %d file calls, first difference at #%d" % (len(ia), len(ib), bad)
        else:
            io_note = "%d / %d file calls, identical over the first %d" % (len(ia), len(ib), m)
    else:
        io_note = None
    counts["io"] = [len([e for e in ia if e[0] == k]) - len([e for e in ib if e[0] == k]) for k in range(n)] \
        if first["io"] is not None else []

    # (y) the files on the drive at the end of the run
    fa, fb = ra.get("files") or {}, rb.get("files") or {}
    fa, fb = ({k: v for k, v in f.items() if k != "DONE.FLG"} for f in (fa, fb))    # the batch's

    def still_open(r):
        """The files the game has open when the run ends: what it wrote to them may still sit in
        the emulator's (host) file buffer and not be on the disk yet."""
        names = set()
        for _, op, name, _ in io_stream(r):
            if op in ("open", "create"):
                names.add(name)
            elif op == "close":
                names.discard(name)
        return names
    open_ab = still_open(ra) | still_open(rb)
    for name in sorted(set(fa) | set(fb)):
        if fa.get(name) != fb.get(name) and name in open_ab:
            hit(Divergence("timing", n - 1, "end of run", "file " + name, "",
                           fa.get(name, "absent"), fb.get(name, "absent"),
                           "still open: its last writes may not have reached the disk"))
        elif fa.get(name) != fb.get(name):
            extra = ""
            pa, pb = (os.path.join(r["_dir"], "drive", name) for r in (ra, rb))
            if os.path.exists(pa) and os.path.exists(pb):
                xa, xb = open(pa, "rb").read(), open(pb, "rb").read()
                j = next((i for i in range(min(len(xa), len(xb))) if xa[i] != xb[i]), min(len(xa), len(xb)))
                extra = "first difference at byte %d: %s / %s; %d bytes differ" % (
                    j, xa[j:j + 8].hex(), xb[j:j + 8].hex(),
                    sum(1 for i in range(min(len(xa), len(xb))) if xa[i] != xb[i]))
            dv = Divergence("io", n - 1, "end of run", "file " + name, "",
                            fa.get(name, "absent"), fb.get(name, "absent"), extra)
            if first["io"] is None:
                first["io"] = dv
                details["io"].append(dv)
            everything.append(dv)
    if collect is not None:
        collect["all"], collect["io_bad"] = everything, bad
        return None, None
    lines = []
    P = lines.append
    if noise:
        P("noise: %s  (A's executable at another speed; %d sample items vary)" % (noise, len(noise_keys)))
    P("A: %s  [%s, %s, %d samples]" % (da, os.path.basename(ra["exe"]), ra["status"], len(ra["samples"])))
    P("B: %s  [%s, %s, %d samples]" % (db, os.path.basename(rb["exe"]), rb["status"], len(rb["samples"])))
    if len(ra["samples"]) != len(rb["samples"]):
        P("NOTE: sample counts differ; compared the first %d" % n)
    for k in range(n):
        if ra["samples"][k]["label"] != rb["samples"][k]["label"]:
            P("NOTE: sample %d labels differ (%s / %s)" % (k, ra["samples"][k]["label"], rb["samples"][k]["label"]))
    P("")
    verdict = "CLEAN"
    for c in cats:
        tag = "" if c in CONTROL_CATS else " (informational)"
        if first[c] is None:
            P("%-8s clean over %d samples%s" % (c, n, tag))
        else:
            if c in CONTROL_CATS:
                verdict = "DIVERGED"
            P("%-8s FIRST DIVERGENCE%s; diverging items per sample: %s" % (c, tag, counts[c]))
            P("      " + first[c].text())
            more = details[c][1:max_list]
            if more:
                P("      also at that sample (%d more): %s%s" % (
                    len(details[c]) - 1, ", ".join(d.item + ((" " + d.field) if d.field else "") for d in more),
                    " ..." if len(details[c]) > max_list else ""))
    P("")
    if io_note:
        P("file I/O: " + io_note)
    um = sum(len(v) for v in unmatched.values())
    P("unmatched state rows (name resolves in one executable only): %d  %s" % (
        um, ", ".join("%s %d" % (c, len(v)) for c, v in sorted(unmatched.items()))))
    for tag, r in (("A", ra), ("B", rb)):
        if r["status"] != "ok":
            verdict = "DIVERGED"
            P("run %s did not complete: %s" % (tag, r["events"][-1] if r.get("events") else r["status"]))
    if len(ra["samples"]) != len(rb["samples"]) or n == 0:
        verdict = "DIVERGED"
    P("RESULT: %s" % verdict)
    text = "\n".join(lines)
    if out:
        os.makedirs(out, exist_ok=True)
        io.open(os.path.join(out, "report.txt"), "w", encoding="utf-8").write(text + "\n")
        with io.open(os.path.join(out, "all.txt"), "w", encoding="utf-8") as f:
            for dv in everything:
                f.write("%-7s %d %-8s %s %s | A %s | B %s | %s\n"
                        % (dv.cat, dv.k, dv.label, dv.item, dv.field, dv.a, dv.b, dv.extra))
        json.dump({"verdict": verdict, "samples": n, "counts": counts,
                   "first": {c: (first[c].json() if first[c] else None) for c in cats},
                   "details": {c: [d.json() for d in details[c]] for c in cats}},
                  io.open(os.path.join(out, "report.json"), "w"), indent=1, default=str)
        with io.open(os.path.join(out, "unmatched.tsv"), "w", encoding="utf-8") as fh:
            fh.write("category\torig_seg\torig_ofs\tsize\tname\tresolves_in_A\tresolves_in_B\n")
            for c, v in sorted(unmatched.items()):
                for r in v:
                    fh.write("%s\t%04x\t%04x\t%d\t%s\t%s\t%s\n" % (c, r.seg, r.ofs, r.size, r.name,
                             la.resolve(r)[0] is not None, lb.resolve(r)[0] is not None))
        if first["video"] is not None:
            k = first["video"].k
            for tag, rr in (("A", ra), ("B", rb)):
                v = load_vram(rr["_dir"], k)
                if v and not v["is_text"]:
                    vram_png(v, os.path.join(out, "video_%s_%03d.png" % (tag, k)))
    return verdict, text


def _rgb_table(pal):
    for r, g, b in pal:
        yield r
        yield g
        yield b


def _first_pixel_diff(va, vb, skip=None):
    pa, pb = va["pal"], vb["pal"]
    fa, fb = va["fb"], vb["fb"]
    same_idx = [pa[i] == pb[i] for i in range(256)]
    first, cnt = None, 0
    m = min(len(fa), len(fb))
    lay = vram_layout(fa) if skip else None
    # fast path: chunked compare, then per byte inside differing chunks
    for c in range(0, m, 4096):
        x, y = fa[c:c + 4096], fb[c:c + 4096]
        if x == y and all(same_idx[v] for v in set(x)):
            continue
        for i in range(len(x)):
            if pa[x[i]] != pb[y[i]]:
                if skip:
                    o = c + i
                    o = (o >> 4) * 4 + (o & 3) if lay == "chain4" else o
                    if skip[0] <= o % 320 <= skip[2] and skip[1] <= (o % 64000) // 320 <= skip[3]:
                        continue
                cnt += 1
                if first is None:
                    first = c + i
    return None if first is None else (first, cnt)


def _arms(w, blk=2048, floor=40.0):
    """The level of the sound in w: the RMS over its blocks above near silence.  Two captures of
    one passage then agree when one holds more silence than the other (an interval that starts
    or ends at another moment of the music)."""
    import array
    a = array.array("h")
    a.frombytes(w[:len(w) - len(w) % 2])
    tot = n = 0
    for i in range(0, len(a), blk):
        b = a[i:i + blk:7]
        if not b:
            continue
        sq = sum(v * v for v in b)
        if sq > floor * floor * len(b):
            tot += sq
            n += len(b)
    return (tot / n) ** 0.5 if n else 0.0


def _rms(w):
    import array
    a = array.array("h")
    a.frombytes(w[:len(w) - len(w) % 2])
    if not a:
        return 0.0
    return (sum(v * v for v in a[::7]) / max(1, len(a[::7]))) ** 0.5


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("run")
    p.add_argument("--exe", required=True)
    p.add_argument("--map")
    p.add_argument("--scenario", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--port", type=int, default=24000)
    p = sub.add_parser("pair", help="run two executables in parallel on one scenario, then compare")
    p.add_argument("--a", required=True, help="executable A (original: game/STRONG.EXE)")
    p.add_argument("--amap")
    p.add_argument("--b", required=True)
    p.add_argument("--bmap")
    p.add_argument("--scenario", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--port", type=int, default=24000)
    p.add_argument("--noise", type=float, nargs="?", const=0.93, default=0,
                   help="also run A at this fraction of the CPU speed (default 0.93) and report what "
                        "differs between the two A runs as timing")
    p = sub.add_parser("suite", help="pair-run every scenario in scripts/scenarios and print the verdicts")
    p.add_argument("--a", default=os.path.join(GAME, "STRONG.EXE"))
    p.add_argument("--b", default=os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.EXE"))
    p.add_argument("--bmap", default=os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.MAP"))
    p.add_argument("--out", default=os.path.join(ROOT, "tmp", "sh", "suite"))
    p.add_argument("--port", type=int, default=25000)
    p.add_argument("--jobs", type=int, default=3)
    p.add_argument("names", nargs="*", help="scenario names (default: all)")
    p = sub.add_parser("compare")
    p.add_argument("a")
    p.add_argument("b")
    p.add_argument("--noise", help="run directory of A's executable at another speed")
    p.add_argument("--out")
    a = ap.parse_args()
    if a.cmd == "compare":
        verdict, text = compare(a.a, a.b, noise=a.noise, out=a.out or os.path.join(os.path.dirname(os.path.abspath(a.a)),
                                "cmp_%s_%s" % (os.path.basename(a.a), os.path.basename(a.b))))
        print(text)
        sys.exit(0 if verdict == "CLEAN" else 1)
    if a.cmd == "pair":
        na, nb = exe_need(a.a), exe_need(a.b)      # both programs end at the same address (gate_com)
        top = max(na, nb)
        # a scenario whose course depends on emulated real time (sound effects that start when
        # the previous one has ended) asks for the noise run itself: `set noise 0.93`
        a.noise = a.noise or parse_scenario(a.scenario)["noise"]
        runs = [Runner(a.a, a.amap, os.path.join(a.out, "A"), a.port, a.scenario, pad=top - na),
                Runner(a.b, a.bmap, os.path.join(a.out, "B"), a.port + 1, a.scenario, pad=top - nb)]
        if a.noise:
            runs.append(Runner(a.a, a.amap, os.path.join(a.out, "N"), a.port + 2, a.scenario,
                               pad=top - na, speed=a.noise))
        th = [threading.Thread(target=r.go) for r in runs]
        for t in th:
            t.start()
        for t in th:
            t.join()
        verdict, text = compare(os.path.join(a.out, "A"), os.path.join(a.out, "B"),
                                os.path.join(a.out, "compare"),
                                noise=os.path.join(a.out, "N") if a.noise else None)
        print(text)
        sys.exit(0 if verdict == "CLEAN" else 1)
    if a.cmd == "suite":
        import subprocess
        sdir = os.path.join(ROOT, "scripts", "scenarios")
        names = a.names or sorted(f[:-4] for f in os.listdir(sdir) if f.endswith(".scn"))
        os.makedirs(a.out, exist_ok=True)
        pending, running, verdicts = list(enumerate(names)), [], {}
        while pending or running:
            while pending and len(running) < a.jobs:
                i, nm = pending.pop(0)
                log = open(os.path.join(a.out, nm + ".log"), "w")
                pr = subprocess.Popen([sys.executable, os.path.abspath(__file__), "pair", "--a", a.a, "--b", a.b,
                                       "--bmap", a.bmap, "--scenario", os.path.join(sdir, nm + ".scn"),
                                       "--out", os.path.join(a.out, nm), "--port", str(a.port + 10 * i)],
                                      stdout=log, stderr=subprocess.STDOUT)
                running.append((nm, pr, log))
            time.sleep(2)
            for item in list(running):
                nm, pr, log = item
                if pr.poll() is not None:
                    log.close()
                    running.remove(item)
                    rep = os.path.join(a.out, nm, "compare", "report.json")
                    verdicts[nm] = json.load(open(rep))["verdict"] if os.path.exists(rep) else "NO REPORT"
                    print("%-12s %s   (%s)" % (nm, verdicts[nm], os.path.join(a.out, nm, "compare", "report.txt")))
                    sys.stdout.flush()
        ok = all(v == "CLEAN" for v in verdicts.values())
        print("SUITE: %s (%d of %d scenarios clean)" % ("CLEAN" if ok else "DIVERGED",
              sum(v == "CLEAN" for v in verdicts.values()), len(verdicts)))
        sys.exit(0 if ok else 1)
    if a.cmd == "run":
        m = Runner(a.exe, a.map, a.out, a.port, a.scenario).go()
        print("status:", m["status"])


if __name__ == "__main__":
    main()
