#!/usr/bin/env python3
"""Which overlay modules a set of harness runs loaded.

    python scripts/ovl_coverage.py SUITE_DIR [SUITE_DIR ...]

Reads the file-call trace of every rebuild run (SUITE_DIR/<scenario>/B/run.json, scenarios that
`set iotrace 1`) and matches the overlay manager's seeks in REBUILT.EXE against the file offset in
each overlay stub segment's header.  A module the list calls "never loaded" has no function that
any scenario entered from outside it: the state comparison says nothing about that module.
It is coverage by module, not by function: one call into a module counts for the whole module.
"""
import glob
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.EXE")
MAP = os.path.join(ROOT, "tmp", "buildsrc", "REBUILT.MAP")
STUB_HEADER = 0x20          # an overlay stub segment starts with a header of this size
STUB_FILEOFF = 4            # ... which holds the module's offset in the overlay area here (long)
OVERLAY_RECORD_HEADER = 0x10
SEEK_SET = 0


def stub_segments():
    """[(module, image offset, size)] of the stub segments that have entries."""
    out = []
    for line in open(MAP, encoding="latin-1"):
        m = re.match(r"\s*([0-9A-F]{5})H\s+[0-9A-F]{5}H\s+([0-9A-F]{5})H\s+(\w+)\s+STUBSEG", line)
        if m and int(m.group(2), 16) >= STUB_HEADER:
            out.append((m.group(3), int(m.group(1), 16), int(m.group(2), 16)))
    return out


def module_offsets():
    """{file offset of an overlay: module name}"""
    exe = open(EXE, "rb").read()
    header = struct.unpack_from("<H", exe, 8)[0] * 16
    last, pages = struct.unpack_from("<HH", exe, 2)
    overlays = pages * 512 - (512 - last if last else 0)     # they follow the load image
    offs = {}
    for name, start, _size in stub_segments():
        fileoff, codesize = struct.unpack_from("<LH", exe, header + start + STUB_FILEOFF)
        if codesize:                          # the code follows a 16-byte record header
            offs[overlays + fileoff + OVERLAY_RECORD_HEADER] = re.sub(r"_(TEXT|SEG)$", "", name)
    return offs


def loads(run_json, offs):
    """{module: times loaded} from the seeks on the executable's handle."""
    run = json.load(open(run_json))
    count = {}
    for ev in run.get("io", []):
        if ev["op"] == "seek" and ev["al"] == SEEK_SET:
            mod = offs.get(ev["cx"] << 16 | ev["dx"])
            if mod:
                count[mod] = count.get(mod, 0) + 1
    return count


def main(argv):
    if not argv:
        sys.exit(__doc__)
    offs = module_offsets()
    by_module = {}
    scenarios = []
    for suite in argv:
        for path in sorted(glob.glob(os.path.join(suite, "*", "B", "run.json"))):
            name = os.path.basename(os.path.dirname(os.path.dirname(path)))
            count = loads(path, offs)
            if not count:
                continue                      # no file trace in this scenario
            scenarios.append(name)
            for mod, n in count.items():
                by_module.setdefault(mod, {})[name] = n
    mods = sorted(set(offs.values()))
    print("%d overlay modules, %d scenarios with a file trace: %s" % (len(mods), len(scenarios), " ".join(scenarios)))
    for mod in mods:
        hit = by_module.get(mod, {})
        print("%-16s %s" % (mod, "loaded in %2d: %s" % (len(hit), " ".join(sorted(hit))) if hit else "NEVER LOADED"))
    never = [m for m in mods if m not in by_module]
    print("never loaded: %d of %d  %s" % (len(never), len(mods), " ".join(never)))


if __name__ == "__main__":
    main(sys.argv[1:])
