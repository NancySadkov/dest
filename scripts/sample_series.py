"""Step 6: sample the running game at several points and report where the state diverges.

The existing harness patches `main` (entry / init_game) or installs an INT 16h TSR that dumps
the caller's 64 KB at DS:0 on the Nth BIOS key read.  This driver runs that harness for a list
of N, keeps each dump, and compares the pair through scripts/compare_runtime.py --tsv so the
result is a per-symbol record rather than a single number.

Two things matter for reading the report:

  * the dumps are compared *by symbol*, never byte for byte: the two executables lay DGROUP out
    differently (the rebuild deletes the string tables), so raw offsets mean different things.
    compare_runtime --tsv does that mapping.
  * the report is grouped into 4 KB blocks by original DGROUP address, so a divergence points at
    a region of the data segment instead of at one of 1,800 names.  The block label is the first
    original symbol in it.

The pointer-target state (the GUnits table, Entities, the leader sheets) lives outside DGROUP -
those globals hold far pointers to heap and overlay memory, which the 64 KB DS:0 dump does not
reach.  Sampling it needs a TSR that follows the pointers; that is the next step, and it is
called out here so the absence is not mistaken for parity.

Usage: python scripts/sample_series.py [N ...]        (default: 1 2 4)
Writes tmp/series/<tag>/<N>.bin and tmp/series/report.tsv, and prints the summary.
"""

import io
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KEYS = [int(a) for a in sys.argv[1:]] or [1, 2, 4]
SERIES = os.path.join(ROOT, "tmp", "series")
BLOCK = 0x1000

# original DGROUP symbols, for the block labels
import csv
sym = sorted((int(r["offset"], 16), r["name"])
             for r in csv.DictReader(io.open(os.path.join(ROOT, "audit", "dgroup_data.csv"),
                                             encoding="latin-1", errors="replace")))


def block_label(base):
    for off, name in sym:
        if off >= base:
            return name
    return "?"


def sample(n):
    """Run the harness once; return the two saved dump paths."""
    out = {}
    subprocess.run([sys.executable, os.path.join(ROOT, "scripts", "dump_at_key.py"), str(n)],
                   cwd=ROOT, check=True, capture_output=True)
    for tag in ("orig", "ours"):
        src = os.path.join(ROOT, "tmp", "dgrun2_" + tag, "DGR.BIN")
        dst_dir = os.path.join(SERIES, tag)
        os.makedirs(dst_dir, exist_ok=True)
        dst = os.path.join(dst_dir, "%d.bin" % n)
        shutil.copyfile(src, dst)
        out[tag] = dst
    return out


def compare(n, paths):
    env = dict(os.environ)
    env["RUNTIME_ORIG"] = paths["orig"]
    env["RUNTIME_OURS"] = paths["ours"]
    out = subprocess.run([sys.executable, os.path.join(ROOT, "scripts", "compare_runtime.py"),
                          "--tsv"], cwd=ROOT, env=env, capture_output=True, text=True).stdout
    rows = []
    for line in out.split("\n"):
        f = line.rstrip("\r").split("\t")
        if len(f) == 4 and f[0] not in ("name",) and not f[0].startswith("#"):
            rows.append((f[0], int(f[1], 16), int(f[2], 16), f[3]))
    return rows, out


os.makedirs(SERIES, exist_ok=True)
report = ["key\tblock\tblock_label\tname\torig_off\tours_off\tstatus"]
summary = []
first_bad = None
for n in KEYS:
    print("sampling key #%d ..." % n, flush=True)
    paths = sample(n)
    rows, raw = compare(n, paths)
    bad = [r for r in rows if r[3] == "DIFFERENT"]
    crt = [r for r in rows if r[3] == "crt-owned"]
    summary.append((n, len(rows), len(rows) - len(bad) - len(crt), len(crt), len(bad)))
    for name, off, oofs, status in sorted(rows, key=lambda r: r[1]):
        report.append("%d\t%04x\t%s\t%s\t%04x\t%04x\t%s"
                      % (n, off & ~(BLOCK - 1), block_label(off & ~(BLOCK - 1)),
                         name, off, oofs, status))
        if status == "DIFFERENT" and first_bad is None:
            first_bad = (n, name, off)

with io.open(os.path.join(SERIES, "report.tsv"), "w", encoding="utf-8", newline="\n") as fh:
    fh.write("\n".join(report) + "\n")

print()
print("%-6s %8s %10s %10s %10s" % ("key", "symbols", "game-same", "crt-owned", "DIFFERENT"))
for n, tot, same, crt, bad in summary:
    print("%-6d %8d %10d %10d %10d" % (n, tot, same, crt, bad))
print("\ncoverage: %d of the original's %d DGROUP symbols are matched at runtime;"
      " the rest are the deleted string tables (settled) and names with no rebuilt"
      " counterpart." % (summary[0][1] if summary else 0, len(sym)))
if first_bad:
    print("\nfirst game-data divergence: key #%d, %s (original DGROUP 0x%04x)"
          % first_bad)
else:
    print("\nno game-data divergence at any sampled point")
print("report: tmp/series/report.tsv")
