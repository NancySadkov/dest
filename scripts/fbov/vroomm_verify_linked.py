#!/usr/bin/env python3
"""Build linked harnesses and substitute pure-C overlay functions.

Some recovered functions reference DGROUP symbols by offset.  A standalone OMF
object leaves those offsets unresolved, so the bytes cannot be compared with
the original image.  This tool links the module against the recovered DGROUP
(`dglink.obj`), which resolves them exactly as in the original, then verifies
each pure-C function and patches it into the staged VROOMM EXE.

Usage:
  python scripts/fbov/vroomm_verify_linked.py 3381:ov_3381 48ac:ov_48ac ...
"""
import argparse
import csv
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LINK = os.path.join(ROOT, "tmp", "linkbuild")
EMU = os.path.join(ROOT, "emulator", "dosbox-x-mod.exe")


def chunk_plan(module, srcdir):
    seg = module[3:]
    plan = []
    i = 0
    while os.path.exists(os.path.join(srcdir, "c%s%d.c" % (seg, i))):
        plan.append(("c", "c%s%d" % (seg, i)))
        a = "a%s%d" % (seg, i)
        if os.path.exists(os.path.join(srcdir, a + ".asm")):
            plan.append(("a", a))
        i += 1
    return plan or None


def filter_stubs(srcdir, module, plan):
    text = open(os.path.join(ROOT, "scripts", "fbov", "stubs.c"),
                encoding="ascii").read()
    if plan:
        hdr = open(os.path.join(srcdir, "k%s.h" % module[3:]),
                   encoding="ascii").read()
        defined = set(re.findall(
            r"__cdecl16far\s+(f_[0-9a-f]{4}_[0-9a-f]+)\s*\(", hdr))
    else:
        src = open(os.path.join(srcdir, module + ".c"),
                   encoding="ascii").read()
        defined = set(re.findall(
            r"__cdecl16far\s+(f_[0-9a-f]{4}_[0-9a-f]+)\s*\([^)]*\)\s*\{",
            src))
        defined |= set(re.findall(
            r"unsigned char (f_[0-9a-f]{4}_[0-9a-f]+)\[\]", src))
    out = []
    for line in text.splitlines():
        m = re.search(r"(f_[0-9a-f]{4}_[0-9a-f]+)\s*\(", line)
        if m and m.group(1) in defined:
            continue
        out.append(line)
    return "\n".join(out) + "\n"


def write_link_batch(module, plan):
    comp = []
    objs = []
    if plan:
        for kind, base in plan:
            if kind == "c":
                comp.append("D:\\BIN\\TCC.EXE -ml -1 -G -O -ID:\\INCLUDE "
                            "-IC:\\ -LD:\\LIB -w- -c %s.c" % base)
                objs.append(base + ".obj")
            else:
                comp.append("E:\\BIN\\TASM.EXE /mx " + base + ".asm")
                objs.append(base + ".obj")
    else:
        comp.append("D:\\BIN\\TCC.EXE -ml -1 -G -O -ID:\\INCLUDE -IC:\\ "
                    "-LD:\\LIB -w- -c %s.c" % module)
        objs.append(module + ".obj")
    comp.append("D:\\BIN\\TCC.EXE -ml -1 -G -O -ID:\\INCLUDE -IC:\\ -LD:\\LIB -w- -c stubs.c")
    objs += ["start.obj", "stubs.obj"]
    open(os.path.join(LINK, "link.rsp"), "w", newline="").write(
        "/m dglink.obj " + " ".join(objs) + ", out.exe, out.map\r\n")
    bat = ("@echo off\r\nmode con lines=50\r\n" + "\r\n".join(comp) +
           "\r\nD:\\BIN\\TLINK.EXE @link.rsp\r\npause\r\n")
    open(os.path.join(LINK, "ovlink.bat"), "w", newline="").write(bat)
    conf = (
        "[sdl]\nfullscreen = false\noutput = surface\n"
        "[dosbox]\nmachine = svga_s3\nmemsize = 16\n"
        "[cpu]\ncore = normal\ncputype = 386\ncycles = max\n"
        "[mixer]\nnosound = true\n[sblaster]\nsbtype = none\n[midi]\nmididevice = none\n"
        "[autoexec]\nmount c " + LINK.replace("\\", "\\\\") + "\n"
        "mount d " + os.path.join(ROOT, "tools", "TC30").replace("\\", "\\\\") + "\n"
        "mount e " + os.path.join(ROOT, "tools", "BC30").replace("\\", "\\\\") + "\n"
        "c:\ncall ovlink.bat\n"
    )
    path = os.path.join(ROOT, "tmp", "ovlink.conf")
    open(path, "w").write(conf)
    return path


def kill_dosbox():
    subprocess.run(
        ["powershell", "-NoProfile", "-Command",
         "Get-Process | Where-Object {$_.ProcessName -match 'dosbox'} | "
         "Stop-Process -Force -ErrorAction SilentlyContinue"],
        capture_output=True)


def build_harness(module, wait, srcdir):
    os.makedirs(LINK, exist_ok=True)
    src = os.path.join(srcdir, module + ".c")
    if not os.path.exists(src):
        raise SystemExit("missing source: " + src)
    plan = chunk_plan(module, srcdir)
    if plan:
        seg = module[3:]
        open(os.path.join(LINK, "k%s.h" % seg), "wb").write(
            open(os.path.join(srcdir, "k%s.h" % seg), "rb").read())
        for kind, base in plan:
            ext = ".c" if kind == "c" else ".asm"
            open(os.path.join(LINK, base + ext), "wb").write(
                open(os.path.join(srcdir, base + ext), "rb").read())
    else:
        open(os.path.join(LINK, module + ".c"), "wb").write(open(src, "rb").read())
    open(os.path.join(LINK, "stubs.c"), "w", newline="").write(
        filter_stubs(srcdir, module, plan))
    conf = write_link_batch(module, plan)
    kill_dosbox()
    for name in ("OUT.EXE", "OUT.MAP"):
        p = os.path.join(LINK, name)
        if os.path.exists(p):
            os.remove(p)
    subprocess.run([sys.executable, os.path.join(ROOT, "scripts", "fbov", "run_dosbox.py"),
                    "--conf", conf, "--wait", str(wait)], check=True)
    return os.path.join(LINK, "OUT.EXE"), os.path.join(LINK, "OUT.MAP")


def parse_map(map_path, seg):
    text = open(map_path, encoding="ascii", errors="replace").read()
    segname = "OV_%04X_TEXT" % seg
    if not re.search(r"^\s*[0-9A-F]{5}H\s+[0-9A-F]{5}H\s+[0-9A-F]{5}H\s+%s\s" % segname,
                     text, re.M):
        raise SystemExit("segment %s missing from map" % segname)
    syms = {}
    for m in re.finditer(r"^\s*[0-9A-F]{4}:[0-9A-F]{4}\s+(_F_%04X_[0-9A-F]+)\s*$"
                         % seg, text, re.M):
        syms[int(m.group(1).rsplit("_", 1)[1], 16)] = m.group(1)
    return segname, syms


def is_recovered(body):
    """True if the body is more than a raw `asm db` byte dump."""
    for line in body.splitlines():
        s = line.strip()
        if s in ("{", "}"):
            continue
        s = re.sub(r"/\*.*?\*/", "", s).strip()
        s = re.sub(r"//.*$", "", s).strip()
        if not s:
            continue
        if re.match(r"asm\s+db\b", s):
            continue
        if re.match(r"unsigned\s+char\s+pad\s*\[", s):
            continue
        if s == "(void)pad;":
            continue
        return True
    return False


def pure_functions(src, seg):
    prefix = "f_%04x_" % seg
    text = open(src, encoding="ascii", errors="replace").read()
    out = {}
    for m in re.finditer(r"__cdecl16far\s+(%s[0-9a-f]+)\s*\([^)]*\)\s*\{" % prefix, text):
        name = m.group(1)
        i = m.end() - 1
        depth = 0
        for j in range(i, len(text)):
            if text[j] == "{":
                depth += 1
            elif text[j] == "}":
                depth -= 1
                if depth == 0:
                    out[name] = is_recovered(text[i:j + 1])
                    break
    return out


def codesize(seg):
    for r in csv.DictReader(open(os.path.join(ROOT, "audit", "fbov_overlays.csv"))):
        if int(r["code_seg"], 16) == seg:
            return int(r["codesz"], 16)
    raise SystemExit("segment missing from overlay table")


def verify_module(exe, map_path, seghex, module, srcdir, all_funcs=False):
    seg = int(seghex, 16)
    segname, syms = parse_map(map_path, seg)
    bad = [(o, s) for o, s in syms.items()
           if int(s.rsplit("_", 1)[1], 16) != o]
    if bad:
        print("  layout: %d/%d symbol(s) shifted (e.g. %s at %04X, want %04X)"
              % (len(bad), len(syms), bad[0][1], bad[0][0],
                 int(bad[0][1].rsplit("_", 1)[1], 16)))
    offsets = sorted(syms)
    if all_funcs:
        pure = {("f_%04x_%04x" % (seg, ofs)): True for ofs in offsets}
    else:
        pure = pure_functions(os.path.join(srcdir, module + ".c"), seg)
    total = codesize(seg)
    obj = None
    if not chunk_plan(module, srcdir):
        for name in (module.upper() + ".OBJ", module + ".OBJ"):
            p = os.path.join(LINK, name)
            if os.path.exists(p):
                obj = p
                break
    passed = 0
    for idx, ofs in enumerate(offsets):
        name = "f_%04x_%04x" % (seg, ofs)
        if not pure.get(name, False):
            continue
        size = (offsets[idx + 1] if idx + 1 < len(offsets) else total) - ofs
        if size <= 0:
            continue
        base = [sys.executable, os.path.join(ROOT, "scripts", "fbov", "vroomm_subst.py"),
                "--overlay-seg", seghex, "--ofs", "0x%X" % ofs, "--len", str(size)]
        # A standalone object keeps the module's original internal layout, so
        # layout-relative data (e.g. switch jump tables) stays correct.  Use
        # the linked image only when DGROUP-relative offsets need resolving.
        r = None
        if obj:
            r = subprocess.run(base + ["--obj", obj, "--name", name],
                               capture_output=True, text=True)
        how = "standalone"
        if r is None or r.returncode != 0:
            r = subprocess.run(
                [sys.executable, os.path.join(ROOT, "scripts", "fbov", "link_compare.py"),
                 "--symbol", syms[ofs], "--segname", segname, "--overlay-seg", seghex,
                 "--ofs", "0x%X" % ofs, "--size", str(size), "--show", "0"],
                capture_output=True, text=True)
            how = "linked"
            if r.returncode != 0:
                print("  DIFF %s ofs=%04X size=%d: %s"
                      % (name, ofs, size, (r.stdout or r.stderr).strip().splitlines()[-1]))
                continue
            r = subprocess.run(
                base + ["--linked-exe", exe, "--linked-map", map_path,
                        "--symbol", syms[ofs], "--segname", segname],
                capture_output=True, text=True)
        if r.returncode == 0:
            passed += 1
            print("  PASS %s ofs=%04X size=%d (%s)" % (name, ofs, size, how))
        else:
            print("  FAIL %s ofs=%04X: %s"
                  % (name, ofs, (r.stderr or r.stdout).strip().splitlines()[-1]))
    print("  %s: %d function(s) accepted" % (module, passed))
    return passed


def verify_standalone(seghex, module, srcdir, all_funcs=False):
    """Verify against the standalone OMF object when the linked harness fails."""
    if chunk_plan(module, srcdir):
        print("  chunked module: no standalone object")
        return 0
    obj = None
    for name in (module.upper() + ".OBJ", module + ".OBJ"):
        p = os.path.join(LINK, name)
        if os.path.exists(p):
            obj = p
            break
    if obj is None:
        print("  no standalone object available")
        return 0
    src = os.path.join(srcdir, module + ".c")
    cmd = [sys.executable, os.path.join(ROOT, "scripts", "fbov", "vroomm_verify_module.py"),
           "--obj", obj, "--seg", seghex, "--src", src]
    if all_funcs:
        cmd.append("--all")
    r = subprocess.run(cmd, capture_output=True, text=True)
    print(r.stdout.rstrip())
    m = re.search(r"passed (\d+)", r.stdout)
    return int(m.group(1)) if m else 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("modules", nargs="+", metavar="SEG:MODULE",
                    help="overlay segment and recovered source, e.g. 3381:ov_3381")
    ap.add_argument("--wait", type=int, default=30, help="seconds for the DOS build")
    ap.add_argument("--all", action="store_true",
                    help="verify every function, including raw asm/pad bodies")
    ap.add_argument("--src-dir", default=os.path.join(ROOT, "src"),
                    help="directory holding the recovered module sources")
    a = ap.parse_args()

    total = 0
    for spec in a.modules:
        if ":" not in spec:
            raise SystemExit("expected SEG:MODULE, got " + spec)
        seghex, module = spec.split(":", 1)
        print("=== %s (%s) ===" % (module, seghex))
        exe, map_path = build_harness(module, a.wait, a.src_dir)
        if not (os.path.exists(exe) and os.path.exists(map_path)):
            print("  link harness failed; trying standalone object")
            total += verify_standalone(seghex, module, a.src_dir, a.all)
            continue
        total += verify_module(exe, map_path, seghex, module, a.src_dir, a.all)
    print("total accepted:", total)


if __name__ == "__main__":
    main()
