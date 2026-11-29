"""Run the AGENTS.md section-5 grep checks over the exported tree.

One row per grep in AGENTS.md, in the same order, plus one extra row that the list
does not cover (`bStack_` is not in the `[iusc]` character class).  Run after every
export: this table is the progress ratchet for "properly decompiled code".
"""
import glob
import io
import os
import re
import sys

TREE = sys.argv[1] if len(sys.argv) > 1 else "src/decompiled"

CHECKS = [
    # AGENTS.md lists this first: a name carrying `_uses` was a guess at what a callee
    # does (e.g. `ovc15_usesStshRealloc`); it has to be investigated and renamed.
    ("_uses", r"_uses"),
    ("char [N] = \"\"", r'char [_0-9A-Za-z]*\[[0-9]*\] = "'),
    ('" + [0-9a-bA-Z]', r'" \+ [0-9a-bA-Z]'),
    ("argN_", r"arg[0-9]_"),
    ("arg_", r"arg_[a-za-z]"),
    ("undefined[24]", r"undefined[24]"),
    ("ram0x", r"ram0x"),
    ("in_REG", r"in_(?:AX|BX|CX|DX|ST|EAX|EBX|ECX|EDX|CF|ECF)"),
    ("[iusbc]Var", r"[iusbc]Var[_0-9]"),
    ("p[iusbc]Var", r"p[iusbc]Var[_0-9]"),
    ("p[iusc]Stack_", r"p[iusc]Stack_"),
    ("[iusc]Stack_", r"[iusc]Stack_"),
    ("bStack_ (not in list)", r"bStack_"),
    ("in_stack_", r"in_stack_[_0-9A-Za-z+]"),
    ("stack0x", r"stack0x"),
    ("unaff_SS", r"unaff_SS"),
    ("unaff_ES", r"unaff_ES"),
    ("unaff_DI", r"unaff_DI"),
    ("unaff_SI", r"unaff_SI"),
    ("param_", r"param_[_0-9]"),
    ("valueN", r"value[0-9]"),
    ("numN", r"num[_0-9]"),
    ("ptrN", r"ptr[_0-9]"),
    ("(A) idx*stride", r"\(\([_0-9A-Za-z]*\)[0-9A-Za-z]* \+ [_0-9A-Za-z]* \* 0x[0-9A-Za-z]\)"),
    ("(B) idx*stride", r"\([0-9A-Za-z]* \+ [_0-9A-Za-z]* \* 0x[0-9A-Za-z]\)"),
    ("(C) idx*stride", r"\([_0-9A-Za-z]*\)[0-9A-Za-z]* \+ [_0-9A-Za-z]* \* 0x[0-9A-Za-z]"),
    ("(D) far const", r"[0-9a-b] \* 0x[0-9a-b]....[0-9a-b]"),
    ("LAB_", r"LAB_"),
    ("->pad_... + 0x", r"->pad_\w* \+ 0x"),
    # not in AGENTS' list: an unresolved parameter list.  Ghidra writes `...`
    # when it cannot determine the rest of the signature; the number of such
    # functions is tracked by scripts/param_infer.py.
    ("...)", r"\.\.\.\)"),
]


# AGENTS.md's IMPORTANT section: "Overlays VROOM runtime gets supplied by the compiler - it is none
# of our business ... Same applies to the C runtime - Turbo C we use has CRt matching to the
# original."  ovl.c is the VROOMM overlay manager and crtl.c is the C runtime startup/heap code, so
# their decompiler residue is not game code and is reported separately instead of in TOTAL.
SUPPLIED = {"crtl.c", "ovl.c"}


def main():
    files = sorted(glob.glob(os.path.join(TREE, "*.c")))
    print("tree:", TREE, " files:", len(files))
    total = 0
    supplied_total = 0
    for label, pat in CHECKS:
        rx = re.compile(pat)
        n = 0
        supplied = 0
        worst = []
        worst_supplied = []
        for p in files:
            t = io.open(p, encoding="utf-8", errors="ignore").read()
            c = len(rx.findall(t))
            if not c:
                continue
            if os.path.basename(p) in SUPPLIED:
                supplied += c
                worst_supplied.append((c, os.path.basename(p)))
            else:
                n += c
                worst.append((c, os.path.basename(p)))
        worst.sort(reverse=True)
        total += n
        supplied_total += supplied
        line = "%-22s %7d   %s" % (label, n,
                                   ", ".join("%s=%d" % (f, c) for c, f in worst[:3]))
        if supplied:
            line += "   [supplied: %s]" % ", ".join(
                "%s=%d" % (f, c) for c, f in sorted(worst_supplied, reverse=True))
        print(line)
    print("TOTAL %d   (game code; %d more in the compiler-supplied crtl.c/ovl.c)"
          % (total, supplied_total))


main()
