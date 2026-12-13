"""Attempt a first link of the recovered tree and report what is missing.

Runs TLINK in DOSBox over every staged .obj with Turbo C's large-model startup
(c0l) and libraries, then prints the linker's error list.  This is the step that
turns "58/58 modules compile" into a concrete list of what still separates us
from a runnable REBUILT.EXE.
"""
import os
import re
import struct
import subprocess
import sys

ROOT = r"C:\Users\nangl\d\code\dest"
BUILDSRC = os.path.join(ROOT, "tmp", "buildsrc")
TC = os.path.join(ROOT, "tools", "BC30")   # TLINK + libs from BC++ 3.0


def add_missing_relocations(exe, mapf):
    """Relocate far transfers whose segment word TLINK left unrelocated.

    With -V (VROOMM) TLINK encodes cross-segment calls as VROOMM fixups and
    omits the DOS relocation, expecting the overlay manager to patch them at
    startup.  Our startup never initialises it, so those calls jump to segment 0
    (the interrupt vector table) and the program hangs.  This appends the missing
    (offset, 0) entries so the DOS loader adds the load segment.

    Returns the number of entries added.
    """
    import struct
    b = bytearray(open(exe, "rb").read())
    img = struct.unpack("<H", b[8:10])[0] * 16
    nrel = struct.unpack("<H", b[6:8])[0]
    relofs = struct.unpack("<H", b[0x18:0x1a])[0]
    # Existing relocations, as the linear address of the word they patch.  TLINK
    # emits (offset-within-segment, segment-paragraph) pairs, so the raw offset
    # field is NOT the image offset: comparing raw offsets made this pass add a
    # second entry for words TLINK had already relocated, and DOS then added the
    # load base twice - every such far call landed at 2*loadbase+seg and hung.
    rel = set()
    for i in range(nrel):
        o, s = struct.unpack("<HH", b[relofs + 4 * i: relofs + 4 * i + 4])
        rel.add(s * 16 + o)

    # segment table: paragraph -> (start, length, class)
    segs = {}
    for line in open(mapf, encoding="latin-1", errors="replace"):
        m = re.match(r"^\s*([0-9A-F]{5})H\s+([0-9A-F]{5})H\s+([0-9A-F]{5})H\s+(\S+)\s+(\S+)", line)
        if m:
            start, length = int(m.group(1), 16), int(m.group(3), 16)
            segs[start >> 4] = (start, length, m.group(5))

    code = list(segs.items())
    ranges = [(s, s + l) for p, (s, l, c) in code if c == "CODE" and l]

    # instruction starts, when a disassembler is available
    starts = None
    try:
        import capstone
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
        starts = set()
        for s, l, c in segs.values():
            if c != "CODE" or not l:
                continue
            for ins in md.disasm(bytes(b[img + s:img + s + l]), s):
                starts.add(ins.address)
    except Exception:
        starts = None

    hits = []
    body = b[img:]
    for i in range(len(body) - 5):
        if body[i] not in (0x9A, 0xEA):
            continue
        if starts is not None and i not in starts:
            continue
        off, seg = struct.unpack("<HH", body[i + 1:i + 5])
        if seg not in segs:
            continue
        tstart, tlen, tclass = segs[seg]
        # Overlay call thunks jump into STUBSEG segments (O01_SEG, O09_SEG, ...);
        # those targets need the same relocation as resident CODE ones.
        if tclass not in ("CODE", "STUBSEG") or off >= tlen:
            continue
        if not any(s <= i < e for s, e in ranges):
            continue
        if (i + 3) in rel:
            continue
        rel.add(i + 3)
        hits.append(i + 3)
    if not hits:
        return 0

    # e_cp/e_cblp describe the *resident load image*, not the file size: the
    # tail of the file holds the overlay segments.  Only the header growth is
    # added to the load image.
    need = 4 * len(hits)
    spare = img - (relofs + 4 * nrel)
    grow = 0 if need <= spare else ((need - spare + 15) // 16) * 16
    old_load = (struct.unpack("<H", b[4:6])[0] - 1) * 512 + struct.unpack("<H", b[2:4])[0]
    head = bytearray(b[:relofs])
    table = b[relofs:relofs + 4 * nrel]
    hits = [h for h in hits if 0 <= h <= 0xFFFF]
    table += b"".join(struct.pack("<HH", o, 0) for o in hits)
    table += b"\0" * (grow + spare - need)
    image = bytes(b[img:])
    new_img = relofs + len(table)
    new_img = (new_img + 15) // 16 * 16
    table += b"\0" * (new_img - (relofs + len(table)))
    out = bytearray(head + table + image)
    struct.pack_into("<H", out, 6, nrel + len(hits))          # e_crlc
    struct.pack_into("<H", out, 8, new_img // 16)             # e_cparhdr
    load = old_load + (new_img - img)                         # resident image
    struct.pack_into("<H", out, 4, (load + 511) // 512)       # e_cp
    struct.pack_into("<H", out, 2, load - ((load - 1) // 512) * 512)  # e_cblp
    open(exe, "wb").write(out)
    return len(hits)


# Runtime library: CM.LIB is the medium-model build, CL.LIB the large one.  The
# original is large model (C0L startup, 20-byte FILE with far pointers), and the
# library must match the objects' pointer model or its formatter silently writes
# through far pointers into the wrong place (measured: vsprintf returned a length
# and left the buffer empty with CM.LIB under -mm objects).
LIBNAME = os.environ.get("TCLIB", "CL.LIB")


def main():
    skip = set(a.upper() for a in sys.argv[1:] if a.startswith("--skip=") is False)
    objs = sorted(n for n in os.listdir(BUILDSRC) if n.lower().endswith(".obj"))
    # EXCLUDE_OBJS=OVL.OBJ,OVR.OBJ lets the overlay experiments drop modules
    # compiler machinery is provided by the toolchain, not by our recovery
    # o45 (unitinfo) and o49 (agents) are excluded so the resident image fits
    # below the 640 KiB conventional-memory limit; stexcl.c supplies their
    # symbols as return-0 stand-ins.
    DEFAULT_EXCLUDE = "OVL.OBJ,O45.OBJ,O49.OBJ,O22.OBJ"
    _excl = [x.strip().upper() for x in
             (os.environ.get("EXCLUDE_OBJS", DEFAULT_EXCLUDE)).split(",")
             if x.strip()]
    if _excl:
        objs = [o for o in objs if o.upper() not in _excl]
        print("excluding:", ", ".join(_excl))
    # Our tree contains a recovered CRT (crtl.c).  Linking Turbo C's C0L startup
    # and CL.LIB as well duplicates it, so the first link excludes the recovered
    # CRT object and lets the library provide those symbols.
    # The recovered CRT (crtl.c) is the program's own runtime, so it is linked by
    # default; --without-crtl reproduces the older, startup-only link.
    #
    # Measured 2026-11-29: crtl.c defines 127 functions, 119 referenced from other modules, and it
    # is a *linker segment*, not a semantic unit - Turbo C's runtime plus game code the linker
    # placed there.  Split into util.c (18 game helpers: audio, XMS/EMS block layer, stsh scan,
    # rand8/srand8, IO-error handler) and rtc.c (20 compiler-helper symbols Ghidra spells
    # LDIV_at_ for Turbo C's LDIV@), the recovered CRT is not needed for the link: with it excluded
    # the link closes with 0 undefined symbols, i.e. the toolchain CRT is sufficient.
    #
    # It is still not the default, and the measurements say why.  The library must match the
    # startup's model: C0L (large startup) + CM.LIB (medium) linked but the image exited to DOS
    # before main (DS=PSP 0749, CS=F000 idle); C0L + CL.LIB (TCLIB=CL.LIB) reaches main - the
    # DGROUP marker proved it - and blocks in the same BIOS key read as the original (DS=DGROUP,
    # CS=F000:CFA1).  But that result is layout-sensitive: deleting the 3-byte diagnostic marker
    # from main made the identical configuration exit immediately again.  So the split exposes a
    # latent startup bug (far-pointer tables and the hard-coded original-CRT segment in
    # _exitbuf/_exitfopen/_exitopen are the prime suspects) rather than being blocked on the entry.
    # Working tree: tmp/refactor/{util.c,rtc.c}; analysis: tmp/crtl_split_findings.md.
    # the recovered CRT is gone: the link uses CL.LIB (see LIBNAME) exactly as the original did
    print("objects:", len(objs))
    bat = ["@echo off", "set PATH=D:\\BIN", "set LIB=D:\\LIB"]
    # TLINK syntax: <objs>,<exe>,<map>,<libs>  -- the comma after the last object
    # is what separates inputs from outputs
    # printf("%f") pulls in the floating-point printer, which needs the emulator
    # library; without it TLINK reports a fixup overflow on __REALCVT.
    # C0L is the startup used here.  Its DATASEG carries no 25-byte "Null pointer
    # assignment" string, which is the original image's header shape: with C0M our
    # _DATA lands at DGROUP:0xaa and _StartTime at +21, with C0L they land at 0x94 and
    # +0, and diff_dgroup sum|delta| falls from 72,064 to 44,867 with every other gate
    # unchanged.  C0's own code never runs (the entry is patched to _STARTX below), so
    # only its data symbols matter, and C0L supplies the same _psp/errno/_StartTime/
    # heap set that CM.LIB and OVERLAY.LIB expect - an earlier note here claimed C0M
    # "must match -mm", which is not true once C0's startup is bypassed.
    # Resident: the startup, the recovered CRT, the drivers, the globals and the
    # overlay thunks.  Everything else (the recovered game modules O01..O50) becomes
    # an overlay - TLINK's /o applies to the modules that follow it.
    RESIDENT = ("CRTL.OBJ", "MAIN.OBJ", "MOUSE.OBJ", "VIDEO.OBJ", "OVL.OBJ",
                "STUBS.OBJ", "INTRINS.OBJ", "OVR.OBJ", "GAMEASM.OBJ", "RTC.OBJ")
    # With /o a module that init_game calls *before* VROOMM exists cannot be an overlay: main
    # reaches it through an INT 3Fh stub and, with no manager installed yet, lands in segment 0.
    # O09 carries init_game itself (which performs _OvrInitExt/_OvrInitEms), so it is resident in
    # the overlay link only - the ordinary link's object order is deliberately left untouched.
    OVERLAY_RESIDENT = ("O09.OBJ", "O18.OBJ")
    def is_resident(n):
        u = n.upper()
        if u in RESIDENT or u.startswith("GLOB"):
            return True
        return bool(os.environ.get("WITH_OVERLAY")) and u in OVERLAY_RESIDENT

    res = [o for o in objs if is_resident(o)]
    ovl = [o for o in objs if not is_resident(o)]
    # Link order decides DGROUP order.  The original's game data begins at
    # DGROUP:0x0000 (_DATA first), so the globals modules are linked before the
    # recovered CRT: crtl.c's own copy of the C0 startup data then lands after the
    # game data instead of in front of it.  Measured: sum|delta| 276,979 -> 238,507
    # with match count and runtime sample unchanged.
    # The original's DGROUP places MAIN.OBJ's string literals immediately after the C0 startup
    # data (0x0094: "%d \r", "Sorry, you may not pass time during a battle.", "Time passes...")
    # and only then bigcompFrame / TextBlitFlag / MouseX / ... at 0x00D8.  Linking MAIN first
    # reproduces that; the alphabetically-first GLOB* objects otherwise take the 0x0094 slot.
    res.sort(key=lambda n: (n.upper() == "CRTL.OBJ", n.upper() != "MAIN.OBJ", n))
    # C0L.OBJ supplies the startup's data symbols (_psp, errno, _StartTime, the
    # heap variables, _terminate) that CM.LIB and OVERLAY.LIB expect.  The
    # original's entry is startx (CRTL), not C0's _startup, so the linked EXE's
    # entry is moved to _STARTX below.
    rsp = ((os.environ.get("C0OBJ") or "D:\\LIB\\C0L.OBJ") + " " + " ".join(res) + " /o " + " ".join(ovl) +
           " /m /s" + ",REBUILT.EXE,REBUILT.MAP,D:\\LIB\\OVERLAY.LIB D:\\LIB\\" + LIBNAME + "")
    if not os.environ.get("WITH_OVERLAY"):
        # Ordinary (non-VROOMM) link - now the default.  With /o the generated
        # thunks bind to TLINK's resident STUBSEG copies, whose bodies are
        # INT 3Fh stubs; without a VROOMM manager that never returns, which is
        # exactly where the rebuild used to stop (doc/step6_entry.md).
        rsp = ((os.environ.get("C0OBJ") or "D:\\LIB\\C0L.OBJ") + " " + " ".join(res) + " " + " ".join(ovl) +
               " /m /s" + ",REBUILT.EXE,REBUILT.MAP,D:\\LIB\\" + LIBNAME + " D:\\LIB\\EMU.LIB")
    with open(os.path.join(BUILDSRC, "LINK.RSP"), "w", encoding="ascii",
              newline="\r\n") as f:
        f.write(rsp + "\n")
    bat.append("D:\\BIN\\TLINK.EXE @LINK.RSP > LINK.LOG")
    if os.path.exists(os.path.join(BUILDSRC, "LINK.LOG")):
        os.remove(os.path.join(BUILDSRC, "LINK.LOG"))
    for name in ("REBUILT.EXE", "REBUILT.MAP", "DONE.FLG"):
        p = os.path.join(BUILDSRC, name)
        if os.path.exists(p):
            os.remove(p)
    bat.append("echo done > DONE.FLG")
    with open(os.path.join(BUILDSRC, "LINK.BAT"), "w", encoding="ascii",
              newline="\r\n") as f:
        f.write("\n".join(bat) + "\n")

    conf = [
        "[sdl]", "output = surface",
        "[dosbox]", "machine = svga_s3", "memsize = 16",
        "[cpu]", "core = normal", "cputype = 386", "cycles = max",
        "[mixer]", "nosound = true",
        "[autoexec]",
        "mount c " + BUILDSRC,
        "mount d " + TC,
        "mount e " + os.path.join(ROOT, "tools", "BC30"),
        "c:",
        "call LINK.BAT",
        "exit",
    ]
    path = os.path.join(ROOT, "tmp", "link.conf")
    with open(path, "w", encoding="ascii", newline="\r\n") as f:
        f.write("\n".join(conf) + "\n")

    subprocess.run([sys.executable,
                    os.path.join(ROOT, "scripts", "fbov", "run_dosbox.py"),
                    "--conf", path, "--until",
                    os.path.join(BUILDSRC, "DONE.FLG"), "--wait", "180"],
                   check=False)

    log = os.path.join(BUILDSRC, "LINK.LOG")
    if os.path.exists(log):
        text = open(log, encoding="ascii", errors="replace").read()
        errors = [l for l in text.splitlines() if "rror" in l or "ndefined" in l]
        print("--- LINK.LOG:", len(errors), "error/undefined lines")
        for line in errors[:20]:
            print("   ", line.strip()[:110])
        for line in text.splitlines()[-6:]:
            print("   ", line.strip()[:110])
    exe = os.path.join(BUILDSRC, "REBUILT.EXE")
    mapf = os.path.join(BUILDSRC, "REBUILT.MAP")
    if os.path.exists(exe) and os.path.exists(mapf):
        n = 0 if os.environ.get("NO_RELOC_FIX") else add_missing_relocations(exe, mapf)
        print("relocations added for cross-segment far transfers:", n)
        m = None if os.environ.get("STOCK_STARTUP") else re.search(
            r"^\s*([0-9A-F]{4}):([0-9A-F]{4})\s+(?:idle\s+)?_STARTX\s*$",
            open(mapf, encoding="latin-1", errors="replace").read(), re.M)
        if m:
            cs, ip = int(m.group(1), 16), int(m.group(2), 16)
            with open(exe, "r+b") as f:
                f.seek(0x14)
                f.write(struct.pack("<HH", ip, cs))
            print("entry patched to _STARTX %04X:%04X" % (cs, ip))
        else:
            print("WARNING: _STARTX not found in the map; entry left at C0's _startup")
    print("REBUILT.EXE exists:", os.path.exists(exe),
          os.path.getsize(exe) if os.path.exists(exe) else "")


main()
