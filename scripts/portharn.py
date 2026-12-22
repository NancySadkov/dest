#!/usr/bin/env python3
"""State harness for the SDL3 port: run tmp/port/StrongSDL.exe through the scenarios of
scripts/scenarios and compare its state with the DOS rebuild's runs under scripts/stateharn.py.

    python scripts/portharn.py run --scenario scripts/scenarios/agent.scn --out tmp/sh/port/agent/P
    python scripts/portharn.py suite [names...]     # run the port, compare with tmp/sh/suite/NAME/B

The port, started with --monitor, is what the modded DOSBox-X is to stateharn.py: a machine to stop
and start, read and write (see port/src/port_harness.c for its protocol).  PortRunner is stateharn's
Runner with the machine swapped, so every scenario command means the same thing in both, and the
run directory it writes is the same kind (mem_NNN.bin, vram, text, wav, run.json) that
`stateharn.py compare` reads.

The port's memory has the DOS layout of the rebuild under the harness (PSP 087D, load segment 088D),
so the rebuild's map resolves every row in it.  Two things differ, and run.json carries what is
needed to read them: a far pointer the port stores is a host address (into the arena that holds
DOS memory, or of a game routine), and its routines are host functions, located by the port's own
map (tmp/port/StrongSDL.map).
"""
import argparse, bisect
import io
import json
import os
import queue
import re
import shutil
import subprocess
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stateharn as SH                                         # noqa: E402

# The mixer output is the port's own (Nuked OPL3, its own XMIDI player and sample mixer), not
# DOSBox's emulation of the sound cards: a level that differs is informational (see WAV_CAT).
SH.WAV_CAT = "driver"
SH.SONG_END_CAT = "driver"         # see stateharn.SONG_END_ROWS: when a song ends is playback time
SH.JUMPS_CAT = "timing"           # see stateharn.JUMPS_CAT: the port's clock is not DOS's CPU

ROOT = SH.ROOT
PORT_EXE = os.path.join(ROOT, "tmp", "port", "StrongSDL.exe")
PORT_MAP = os.path.join(ROOT, "tmp", "port", "StrongSDL.map")
REBUILT = os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.EXE")
REBUILT_MAP = os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.MAP")
PSP, LOADSEG = 0x087D, 0x088D
ARENA_SIZE = 0x110000
PPT = 2000                     # routine entries per BIOS tick (`set ppt N` in a scenario)


def load_host_modules(path):
    """[(host address, object file)] of every symbol of the port's map, sorted: the module a
    code address belongs to."""
    out = []
    for line in io.open(path, encoding="latin-1"):
        m = re.match(r"^\s*0001:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S+)\s*$", line)
        if m:
            out.append((int(m.group(2), 16), m.group(3)))
    out.sort()
    return out


def load_host_map(path):
    """{name: host address} of the port's functions and data, the set of game routines, and
    the host data symbols of the game's own modules (globals outside the arena, string
    literals' arrays) as {name: host address}."""
    names, game, gdata = {}, set(), {}
    for line in io.open(path, encoding="latin-1"):
        m = re.match(r"^\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(f\s+)?(?:i\s+)?(\S+)\s*$", line)
        if not m:
            continue
        name, addr, obj = m.group(1), int(m.group(2), 16), m.group(4)
        if name.startswith("_") and "@" not in name:
            names.setdefault(name[1:], addr)
            if m.group(3) and obj.startswith("g_"):
                game.add(name[1:])
            elif not m.group(3) and obj.startswith("g_"):
                gdata.setdefault(name[1:], addr)
    return names, game, gdata


class PortEmu:
    """StrongSDL.exe --monitor and its stdin/stdout line protocol (the Emu interface)."""

    def __init__(self, log=None):
        self.proc = None
        self.lines = queue.Queue()
        self.halts = queue.Queue()
        self.log = log
        self.halted = False
        self.cover = None               # where close() writes the routines entered (cover.txt)

    def launch(self, exe, root, args, console):
        """`console`: the file that gets the game's console output (printf, error messages)."""
        cmd = [exe, "--monitor", "--root", root] + (args.split() if args else [])
        self.proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=open(console, "wb"), bufsize=0)
        threading.Thread(target=self._reader, daemon=True).start()

    def _reader(self):
        for raw in self.proc.stdout:
            s = raw.decode("latin-1").rstrip("\r\n")
            if self.log:
                self.log.write("< " + s + "\n")
            if s.startswith("HALT: "):
                self.halts.put(s[6:])
            else:
                self.lines.put(s)
        self.lines.put(None)
        self.halts.put(None)

    def alive(self):
        return self.proc is not None and self.proc.poll() is None

    def close(self):
        if self.alive() and self.cover:
            try:
                self.cmd("cover " + self.cover, timeout=10)
            except SH.HarnError:
                pass
        if self.alive():
            try:
                self.proc.stdin.write(b"quit\n")
                self.proc.stdin.flush()
                self.proc.wait(5)
            except (OSError, subprocess.TimeoutExpired):
                pass
        if self.alive():
            self.proc.kill()

    def send(self, c):
        if self.log:
            self.log.write("> " + c + "\n")
        try:
            self.proc.stdin.write((c + "\n").encode("latin-1"))
            self.proc.stdin.flush()
        except OSError:
            raise SH.HarnError("port exited")

    def cmd(self, c, expect=("OK",), timeout=30):
        self.send(c)
        deadline = time.time() + timeout
        while True:
            try:
                s = self.lines.get(timeout=max(0.01, deadline - time.time()))
            except queue.Empty:
                raise SH.HarnError("timeout waiting for the port's reply to %s" % c)
            if s is None:
                raise SH.HarnError("port exited")
            if s.startswith("ERR"):
                if "ERR" in expect:
                    return s
                raise SH.HarnError("%s -> %s" % (c, s))
            if s.startswith(expect):
                return s

    def peek(self, lin, n):
        out = b""
        while len(out) < n:
            k = min(256, n - len(out))
            s = self.cmd("peek %X %u" % (lin + len(out), k), expect=("DATA",))
            out += bytes.fromhex(s[5:])
        return out

    def w16(self, lin):
        return int.from_bytes(self.peek(lin, 2), "little")

    def w32(self, lin):
        return int.from_bytes(self.peek(lin, 4), "little")

    def poke8(self, lin, v):
        self.cmd("pokeb %X %X" % (lin, v & 0xFF))

    def poke16(self, lin, v):
        self.cmd("pokew %X %X" % (lin, v & 0xFFFF))

    def poke32(self, lin, v):
        self.cmd("poked %X %X" % (lin, v & 0xFFFFFFFF))

    def dump(self, lin, n, path):
        self.cmd("dump %X %X %s" % (lin, n, path), expect=("OK dump",), timeout=60)

    def run(self):
        while not self.halts.empty():
            self.halts.get_nowait()
        self.send("run")
        self.halted = False

    def wait_halt(self, timeout):
        try:
            s = self.halts.get(timeout=timeout)
        except queue.Empty:
            raise SH.HarnError("timeout: no halt within %ds" % timeout)
        if s is None:
            raise SH.HarnError("port exited")
        if s.startswith("CRASH"):
            raise SH.HarnError("port crashed: %s" % self.symbolize_crash(s))
        self.halted = True
        self.last_halt = s
        return s

    def symbolize_crash(self, s):
        inv = getattr(self, "inv", {})
        return re.sub(r"\b([0-9A-F]{8})\b", lambda m: inv.get(int(m.group(1), 16), m.group(1)), s)

    def halt(self):
        self.send("halt")
        return self.wait_halt(30)


_C_PARAMS = {}
_C_RET_PTR = {}                 # routine: whether it returns a pointer


def c_params(name):
    """The kinds of the C parameters of game routine `name`, from its definition in
    src/decompiled: "ptr" (a far pointer), "long" (32 bits) or "word"."""
    if not _C_PARAMS:
        for f in os.listdir(os.path.join(ROOT, "src", "decompiled")):
            if not f.endswith(".c"):
                continue
            src = io.open(os.path.join(ROOT, "src", "decompiled", f), encoding="latin-1").read()
            for m in re.finditer(r"^([A-Za-z_][\w \t*]*?)\b(\w+)\(([^;{}()]*)\)\s*\{", src, re.M):
                _C_RET_PTR.setdefault(m.group(2), "*" in m.group(1))
                ps = []
                for p in m.group(3).split(","):
                    p = p.strip()
                    if not p or p == "void" or p == "...":
                        continue
                    if "*" in p or p.startswith("far_t"):
                        ps.append("ptr")
                    elif re.match(r"(unsigned |signed )?(u?int32_t|long)\b", p):
                        ps.append("long")
                    else:
                        ps.append("word")
                _C_PARAMS.setdefault(m.group(2), ps)
    if name not in _C_PARAMS:
        raise SH.HarnError("invoke: no C definition of %s found" % name)
    return _C_PARAMS[name]


class PortRunner(SH.Runner):
    def __init__(self, out, scenario, exe=PORT_EXE, hostmap=PORT_MAP, verbose=True):
        super().__init__(REBUILT, REBUILT_MAP, out, 0, scenario, verbose=verbose)
        self.port_exe = exe
        self.host, self.game_routines, self.host_gdata = load_host_map(hostmap)
        self.host_mods = load_host_modules(hostmap)
        self._host_mod_keys = [a for a, o in self.host_mods]
        self.cross_only = {}          # overlaid routine -> its module: see routine_lin
        self.host_arena = self.host["port_image"]

    def module_of(self, addr):
        i = bisect.bisect_right(self._host_mod_keys, addr) - 1
        return self.host_mods[i][1] if i >= 0 else None

    def routine_lin(self, name):
        a = self.host.get(name)
        if a is None:
            raise SH.HarnError("routine %s not found in the port" % name)
        # The DOS harness breaks on an overlaid routine at its entry stub, which only calls from
        # other modules go through: a call from the routine's own module is no entry there, nor
        # here (see step).
        if self.layout.stub(name) is not None:
            self.cross_only[a] = self.module_of(a)
        return a

    def boot(self):
        os.makedirs(self.out, exist_ok=True)
        drive = os.path.join(self.out, "drive")
        if os.path.isdir(drive):
            shutil.rmtree(drive)
        os.makedirs(drive)
        for n in SH.GAME_FILES:
            p = os.path.join(SH.GAME, n)
            if os.path.exists(p):
                shutil.copy2(p, os.path.join(drive, n))
        shutil.copytree(os.path.join(SH.GAME, "STRONG.SAV"), os.path.join(drive, "STRONG.SAV"))
        if self.scn["assets"]:
            shutil.copytree(os.path.join(ROOT, self.scn["assets"]), drive, dirs_exist_ok=True)
        self.drive = drive
        self.emu = PortEmu(log=io.open(os.path.join(self.out, "harn.log"), "w"))
        self.emu.inv = dict((a, n) for n, a in self.host.items())
        self.emu.cover = os.path.join(self.out, "cover.txt")
        self.emu.launch(self.port_exe, drive, self.scn["args"], os.path.join(self.out, "console.log"))
        h = self.emu.wait_halt(60)
        if h != "START":
            raise SH.HarnError("port did not start: %s" % h)
        self.psp, self.loadseg = PSP, LOADSEG
        self.emu.poke32(SH.BDA_TICKS, self.scn["tick0"])
        self.emu.poke8(0x470, 0)
        self.emu.cmd("ppt %d" % int(self.scn.get("ppt", PPT)))
        self.emu.cmd("iotrace %d" % (1 if self.scn["iotrace"] else 0))
        self.srand_lin = self.routine_lin("srand8")
        self.lin21 = None
        self.code_wanted = set()
        self.host_funcs = self._host_funcs()
        self.say("port started: PSP %04x, load segment %04x, %d routines" %
                 (self.psp, self.loadseg, len(self.host_funcs)))
        self.wav_start()

    def _host_funcs(self):
        """host address -> DOS linear address of every game routine, as a far pointer to it
        would hold it in the rebuild: the overlay entry stub for an overlaid routine."""
        tmp = os.path.join(self.out, "arena.bin")
        self.emu.dump(0, 0xA0000, tmp)
        mem = open(tmp, "rb").read()
        os.remove(tmp)
        out = {}
        for name in self.game_routines:
            lin = None
            try:
                st = self.layout.stub(name)
            except Exception:
                st = None
            if st is not None and not isinstance(st, int):
                seg, size, off = st
                base = (self.loadseg + seg) * 16
                for e in range(0x20, size - 4, 5):
                    b = mem[base + e:base + e + 5]
                    tgt = SH.u16(b, 2) if b[0] == 0xCD else SH.u16(b, 1) if b[0] == 0xEA else None
                    if tgt == off:
                        lin = base + e
                        break
            if lin is None:
                o = self.layout.routine(name)
                if o is not None and o < self.layout.static_end:
                    lin = self.loadseg * 16 + o
            if lin is not None:
                out[self.host[name]] = lin
        return out

    def arm(self, code, writes):
        code = set(code) | {self.srand_lin} | set(self.counted)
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
        while True:
            self.emu.run()
            h = self.emu.wait_halt(timeout)
            if h.startswith("IO "):
                self.io_hit = False
                self.on_io(json.loads(h[3:]))
                if self.io_hit and self.io_wanted:
                    return "io", 0
                continue
            m = re.search(r"BP hit: #\d+ at ([0-9A-F]+)", h)
            if m:
                lin = int(m.group(1), 16)
                if lin in self.cross_only:
                    c = re.search(r"caller=([0-9A-F]+)", h)
                    if c and self.module_of(int(c.group(1), 16)) == self.cross_only[lin]:
                        continue
                if lin == self.srand_lin:
                    self.on_srand8_port(h)
                    if self.srand_lin in self.code_wanted:
                        return "code", lin
                    continue
                if lin in self.counted:
                    self.counts[self.counted[lin]] += 1
                    if lin in self.code_wanted:
                        return "code", lin
                    continue
                return "code", lin
            m = re.search(r"MEMWRITE hit: bp#\d+ phys=([0-9A-F]+)", h)
            if m:
                lin = int(m.group(1), 16)
                if lin == SH.BDA_TICKS:
                    self.ticks += 1
                    if self.clock is not None:
                        self.emu.poke32(SH.BDA_TICKS, self.clock)
                if lin in self.counted_writes:
                    self.counts[self.counted_writes[lin]] += 1
                    if lin not in self.writes_wanted:
                        continue
                return "write", lin
            return "other", h

    def on_io(self, ev):
        ev["k"] = len(self.samples)
        ev["t"] = self.emu.w32(SH.BDA_TICKS) - self.scn["tick0"]
        self.io_log.append(ev)
        used = ev["used"]
        if self.io_pending is not None:
            new = [h for h in used if h not in self.io_prev_used]
            if new:
                self.io_names[new[0]] = self.io_pending
            self.io_pending = None
        self.io_prev_used = used
        if "name" in ev:
            if ev["op"] in ("open", "create"):
                self.io_pending = ev["name"].upper()
            mine = not ev["name"].upper().endswith(".EXE")
        else:
            mine = not self.io_names.get(ev["bx"], "").endswith(".EXE") and ev["bx"] >= 5
            if ev["op"] == "close":
                self.io_names.pop(ev["bx"], None)
        if mine:
            self.io_game += 1
            self.io_hit = True

    def on_srand8_port(self, h):
        seed = int(re.search(r"seed=([0-9A-F]+)", h).group(1), 16)
        now = self.emu.w32(SH.BDA_TICKS)
        timed = 0 <= (now - seed) & 0xFFFFFFFF <= 0x40 and seed != 0
        if timed:
            canon = self.scn["timeseed"]
            self.emu.cmd("seed %X" % canon)
            for name in ("TimerSeed", "GSeed"):
                ts = self.row_lin(name)
                if ts is not None and self.emu.w32(ts) == seed:
                    self.emu.poke32(ts, canon)
            self.srand_log.append([len(self.samples), "time->%08x" % canon])
        else:
            self.srand_log.append([len(self.samples), "%08x" % seed])

    def invoke(self, name, args):
        """`invoke` as the DOS harness's (see stateharn), called from the routine entry the
        port is halted at.  The port has no overlays, so `load:LOADER` only calls LOADER first,
        for whatever it does.  A token is one C argument, except that a number given for a far
        pointer or a 32-bit parameter takes two (offset and segment, or low and high word)."""
        e = self.emu
        ret = "none"
        if args and args[-1].startswith("="):
            ret, args = args[-1][1:], args[:-1]
        keys = [t[4:] for t in args if t.startswith("key:")]
        load = [t[5:] for t in args if t.startswith("load:")]
        args = [t for t in args if not t.startswith(("key:", "load:"))]
        self.invoke_slot = self.INVOKE_SCRATCH
        if load:
            lname, _, largs = load[0].partition(":")
            self._invoke_call(lname, [t for t in largs.split(",") if t], "none", [])
        val, bufs = self._invoke_call(name, args, ret, keys)
        self.invokes += 1
        key = "invoke %d %s" % (self.invokes, name)
        if val is not None:
            self.counts[key] = val
        if bufs:
            self.counts[key + " args"] = " ".join(e.peek(b, n).hex() for b, n in bufs)
        self.say("invoked %s(%s) -> %s" % (name, " ".join(args), val))

    def _invoke_call(self, name, tokens, ret, keys):
        e = self.emu
        fn = self.host.get(name)
        if fn is None:
            raise SH.HarnError("invoke: routine %s not found in the port" % name)
        params = c_params(name)
        vals, bufs, toks, slot = [], [], list(tokens), self.invoke_slot
        for kind in params:
            if not toks:
                break
            t = toks.pop(0)
            if t.startswith(("str:", "buf:")):
                data = t[4:].replace("_", " ").encode("latin-1") + b"\0" if t[0] == "s" \
                    else bytes.fromhex(t[4:])
                if len(data) > 0x40 or slot + len(data) > 0x3C0:
                    raise SH.HarnError("invoke: %s does not fit the scratch area" % t)
                for i, b in enumerate(data):
                    e.poke8(slot + i, b)
                vals.append(self.host_arena + slot)
                bufs.append((slot, len(data)))
                slot += (len(data) + 15) & ~15
            elif t.startswith(("far:", "ptr:")):
                kind_, ref = t[:3], t[4:]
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
                    raise SH.HarnError("invoke: %s does not resolve for the port" % ref)
                if kind_ == "far":
                    vals.append((e.w32(lin + 4 * idx) + ofs) & 0xFFFFFFFF)
                else:
                    vals.append(self.host_addr_of(lin + ofs))
            elif kind in ("ptr", "long"):
                lo = int(t, 0) & 0xFFFF
                hi = int(toks.pop(0), 0) & 0xFFFF if toks else 0
                if kind == "ptr":                  # a far pointer as offset and segment
                    vals.append(self.host_arena + hi * 16 + lo if hi or lo else 0)
                else:
                    vals.append(lo | hi << 16)
            else:
                vals.append(int(t, 0) & 0xFFFF)
        if toks:
            raise SH.HarnError("invoke: %s takes %d arguments: %s left over" % (name, len(params), toks))
        self.invoke_slot = slot
        e.cmd("invoke %X %d %d %s" % (fn, 1 if ret == "str" else 0, len(vals),
                                     " ".join("%X" % (v & 0xFFFFFFFF) for v in vals)))
        if keys:
            SH.bda_push_key(e, SH.key_word(keys[0]))
        got = {}

        def done(k, l):
            if k == "write" and l == SH.BDA_KB_HEAD and keys:
                SH.bda_push_key(e, SH.key_word(keys[0]))
            if k == "other" and isinstance(l, str) and l.startswith("INVOKED"):
                got["h"] = l
                return True
            return False
        self.wait(done, code=[], writes=[SH.BDA_KB_HEAD] if keys else [], max_ticks=18 * 60,
                  what="call %s (invoked)" % name)
        if keys:
            e.poke16(SH.BDA_KB_TAIL, e.w16(SH.BDA_KB_HEAD))
        h = got["h"]
        r = int(re.search(r"eax=([0-9A-F]+)", h).group(1), 16)
        if ret == "al":
            return r & 0xFF, bufs
        if ret == "ax":
            if _C_RET_PTR.get(name) and self.host_arena <= r < self.host_arena + ARENA_SIZE:
                # a far pointer: DOS's AX is its offset, which for the game's allocations (a
                # paragraph and a header) is that of the normalised pointer
                return (r - self.host_arena) & 0xF, bufs
            return r & 0xFFFF, bufs
        if ret == "str":
            return bytes.fromhex(re.search(r"str=([0-9A-F]*)", h).group(1)).decode("latin-1"), bufs
        return None, bufs

    def host_addr_of(self, lin):
        """The host address of DOS linear address `lin`: in the port's own data for a module's
        statics (host.data), else in the arena."""
        for addr, size, dl in self.host_data_table():
            if dl <= lin < dl + size:
                return addr + lin - dl
        return self.host_arena + lin

    def far_target(self, name, ofs):
        """The DOS linear address OFS bytes into the block the far pointer variable NAME (or
        `NAME[i]`) points to; here the variable holds a host pointer into the arena."""
        idx = 0
        if name.endswith("]") and "[" in name:
            name, idx = name[:-1].split("[")
            idx = int(idx, 0)
        lin = self.row_lin(name)
        if lin is None:
            raise SH.HarnError("%s does not resolve" % name)
        v = self.emu.w32(lin + 4 * idx)
        if not self.host_arena <= v < self.host_arena + ARENA_SIZE:
            raise SH.HarnError("%s[%d] = %08X is not a pointer into the arena" % (name, idx, v))
        return v - self.host_arena + ofs

    def do(self, op, a):
        if op == "countwrite" and len(a) > 1:
            lin = self.far_target(a[0], int(a[1], 0))
            self.counted_writes[lin] = "write %s+%s" % (a[0], a[1])
            self.counts.setdefault("write %s+%s" % (a[0], a[1]), 0)
            self.armed = None
            return
        if op == "pokefar":
            self.emu.poke8(self.far_target(a[0], int(a[1], 0)), int(a[2], 0))
            return
        return super().do(op, a)

    def sample(self, label):
        k = len(self.samples)
        d = self.out
        self.emu.dump(0, SH.MEM_SIZE, os.path.join(d, "mem_%03d.bin" % k))
        self.emu.dump(0xB8000, 4000, os.path.join(d, "text_%03d.bin" % k))
        bmp = self.emu.cmd("fbdump %s" % os.path.join(d, "vram_%03d.bin" % k))
        ms = self.emu.cmd("mstate", expect=("MSTATE",))
        self.emu.cmd("wavstop")
        self.wav_idx += 1
        self.wav_start()
        rec = {"index": k, "label": label, "ticks": self.ticks, "keys_read": self.keys_read,
               "clock_jumps": self.clock_jumps, "calls": dict(self.counts), "cs_ip": "port",
               "mouse": dict((a, int(b)) for a, b in re.findall(r"\b(x|y|btn)=(-?\d+)", ms)),
               "video": bmp, "wav": "wav_%03d.wav" % k}
        self.samples.append(rec)
        self.say("sample %d %-14s ticks=%d  %s" % (k, label, self.ticks,
                                                   self.emu.cmd("ping", expect=("PONG",)).split()[-1]))

    def host_data_table(self):
        """[[host address, size, DOS linear address]] of the game modules' data that lives in
        the port's own data rather than in the arena (a module's statics and initialised
        tables): a pointer to it is read as a pointer to the same variable of the DOS build.
        A variable's size is the distance to the next host symbol (at most 64K)."""
        base = self.loadseg * 16
        addrs = sorted(set(self.host.values()))
        out = []
        for name, addr in self.host_gdata.items():
            o = self.layout.sym.get(name.upper())
            if o is None or self.host_arena <= addr < self.host_arena + ARENA_SIZE:
                continue
            i = bisect.bisect_right(addrs, addr)
            size = min(addrs[i] - addr, 0x10000) if i < len(addrs) else 1
            out.append([addr, size, base + o])
        return sorted(out)

    def go(self):
        meta = super().go()
        meta["port_exe"] = self.port_exe
        meta["host"] = {"arena": self.host_arena, "size": ARENA_SIZE,
                        "funcs": dict((str(a), l) for a, l in getattr(self, "host_funcs", {}).items()),
                        "data": self.host_data_table()}
        json.dump(meta, io.open(os.path.join(self.out, "run.json"), "w"), indent=1)
        return meta


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("run")
    p.add_argument("--scenario", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--ppt", type=int, help="routine entries per tick (overrides the scenario)")
    p = sub.add_parser("suite", help="run the port through scenarios and compare with the DOS rebuild's runs")
    p.add_argument("--dos", default=os.path.join(ROOT, "tmp", "sh", "suite"),
                   help="stateharn suite directory holding NAME/B (rebuild) and NAME/N (noise) runs")
    p.add_argument("--out", default=os.path.join(ROOT, "tmp", "sh", "port"))
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("names", nargs="*")
    p = sub.add_parser("recompare", help="compare the port runs already made again (after a change to the comparison)")
    p.add_argument("--dos", default=os.path.join(ROOT, "tmp", "sh", "suite"))
    p.add_argument("--out", default=os.path.join(ROOT, "tmp", "sh", "port"))
    p.add_argument("names", nargs="*")
    p = sub.add_parser("compare1", help="(internal) run one scenario and compare")
    p.add_argument("name")
    p.add_argument("--dos", required=True)
    p.add_argument("--out", required=True)
    a = ap.parse_args()
    sdir = os.path.join(ROOT, "scripts", "scenarios")
    if a.cmd == "run":
        r = PortRunner(a.out, a.scenario)
        if a.ppt:
            r.scn["ppt"] = a.ppt
        m = r.go()
        print("status:", m["status"])
        sys.exit(0 if m["status"] == "ok" else 1)
    def compare_one(name):
        out = os.path.join(a.out, name)
        dos = os.path.join(a.dos, name)
        noise = os.path.join(dos, "N")
        return SH.compare(os.path.join(dos, "B"), os.path.join(out, "P"), os.path.join(out, "compare"),
                          noise=noise if os.path.isdir(noise) else None)
    if a.cmd == "compare1":
        PortRunner(os.path.join(a.out, a.name, "P"), os.path.join(sdir, a.name + ".scn")).go()
        verdict, text = compare_one(a.name)
        print(text)
        sys.exit(0 if verdict == "CLEAN" else 1)
    if a.cmd == "recompare":
        names = a.names or sorted(n for n in os.listdir(a.out) if os.path.isdir(os.path.join(a.out, n, "P")))
        clean = 0
        for nm in names:
            verdict = compare_one(nm)[0]
            clean += verdict == "CLEAN"
            print("%-12s %s" % (nm, verdict), flush=True)
        print("RECOMPARE: %d of %d scenarios clean" % (clean, len(names)))
        sys.exit(0 if clean == len(names) else 1)
    if a.cmd == "suite":
        names = a.names or sorted(f[:-4] for f in os.listdir(sdir) if f.endswith(".scn"))
        names = [n for n in names if os.path.isdir(os.path.join(a.dos, n, "B"))]
        os.makedirs(a.out, exist_ok=True)
        pending, running, verdicts = list(names), [], {}
        while pending or running:
            while pending and len(running) < a.jobs:
                nm = pending.pop(0)
                log = open(os.path.join(a.out, nm + ".log"), "w")
                pr = subprocess.Popen([sys.executable, os.path.abspath(__file__), "compare1", nm,
                                       "--dos", a.dos, "--out", a.out], stdout=log, stderr=subprocess.STDOUT)
                running.append((nm, pr, log))
            time.sleep(1)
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
        print("PORT SUITE: %s (%d of %d scenarios clean)" % ("CLEAN" if ok else "DIVERGED",
              sum(v == "CLEAN" for v in verdicts.values()), len(verdicts)))
        sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
