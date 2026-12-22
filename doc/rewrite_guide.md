# Module rewrite guide

How to turn one `src/decompiled/<module>.c` from raw Ghidra output into clean, maintainable C
that compiles with the supplied Borland C++ 3.0 and is functionally identical to the original
STRONG.EXE, function by function. `src/decompiled/stash.c` is the reference result.

## Ground truth

The current C in the tree is Ghidra output. Use it for names and intent only. Do not trust its
semantics. Known bug classes in it:

- phantom register parameters (`diArg`, `siArg`, `dxVal`, `in_AX`, `unaff_*`);
- wrong return ABIs (`__return_storage_ptr__`, `uint32_t *retStorage` for functions that
  return a long in DX:AX);
- `CONCAT22`/`CONCAT31` and `(uint8_t *)&(x)` byte-pokes in place of real types;
- `(T *)int` casts, which in the large model build a far pointer with a garbage, sign-extended
  segment;
- hard-coded `0x2410` segments in far pointers;
- extra or missing call arguments;
- signed and unsigned comparisons swapped;
- `char` versus `unsigned char` returns swapped.

**The disassembly of the original is the specification.**

| Tool | Use |
|---|---|
| `python scripts/adis.py <name\|seg:off> [end]` | Annotated disassembly of one original function. It resolves far and near call targets (overlay stubs, relocations), DGROUP globals by name, `mov ax,SEG / mov es,ax` far-global accesses and string literals. |
| `python scripts/fncmp.py <module>` | Compiles the module alone, in `tmp/fncmp/<module>`, with the original's compiler flags. It then compares every function instruction by instruction with the original: data and call targets are resolved through the symbol tables, and segment values are masked. Prints `match` or `diff` with a similarity %. |
| `python scripts/fncmp.py <module> <function>` | The same for one function, plus a unified diff (original `-`, rebuilt `+`). |
| `python scripts/fncmp.py <module> --keep --audit` | Per function, what it does independently of register allocation and layout: the calls in order, the constants used, whether the original reserves SI/DI, and index sizes that cut the original short (`SIZE`). Data addresses are paired by the bytes they point to (relocated bytes masked). |
| `grep '^<module>' src/decompiled/index.tsv` | The functions of a module: address, name, size, signature. |
| `audit/symbols.tsv`, `audit/far_globals.tsv` | Original data symbols, and which globals the original declared `far`. |

`fncmp` uses its own staging directory, so modules can be compiled in parallel. Never run
`scripts/build_standalone.py` or `scripts/link_standalone.py`. Those are the integrator's
full build and use the shared `tmp/buildsrc`.

## Workflow for each function

1. Run `adis.py` on the function. Work out its real signature: arguments are at `[bp+6]`,
   `[bp+8]` and so on (far model; a long or far pointer takes 4 bytes). The return value is
   in AL/AX/DX:AX. `mov ah,0` after an AL result means `unsigned char`; `cbw` means `char`.
   Check how callers use the result.
2. Write the function as idiomatic C from the disassembly: real types, struct members, array
   indexing, `for` and `while` loops, `switch`, named constants and string literals. Use the
   Ghidra text only to reuse good names.
3. Run `fncmp.py <module> <function>` and iterate. Exact matches are common when the C is
   faithful. Remaining differences must be **non-semantic** only:
   - register allocation;
   - the order of independent instructions;
   - jump layout and branch inversion with the same meaning;
   - the shared epilogue (the original jumps to one `leave/retf`, while BCC 3.0 duplicates it);
   - the stack offsets of locals.

   Anything else, such as a different constant, call, argument, comparison signedness or
   operand width, is a bug in the C. Fix it.

   Two more differences are known to be non-semantic:
   - A DGROUP global reached through `ES` (`mov ax,SEG / mov es,ax`) in one build and through
     `DS` in the other. The original's modules declared the same global `far` in some places
     and not in others, and one shared header cannot reproduce both.
   - `fcall ?` for a near call that fncmp cannot name.

   Since fncmp now extends each function to the next known function start, the comparison
   covers the whole body even where `functions.tsv` has a truncated size.
   `audit/far_globals.tsv` sometimes names the wrong symbol for an address. Trust `adis.py`
   on the actual access.
   Codegen tips that others have confirmed:
   - `mov al,X / mov ah,0 / or ax,ax` (or `test ax`) in the original comes from the `!`
     operator (`!(x & 2)`, `!flag`). A plain `if (x & 2)` compiles to `test byte ptr`.
   - A small struct copy through `F_SCOPY` in the original, against an inline `rep movsw` in
     ours, is a known flag difference and is accepted.
4. Keep `/* seg:off */` (the original address) above each function, and a one-line comment on
   what the function does when its name does not say it.

## Code conventions

- Large model. Code pointers and data pointers are far unless the original shows otherwise.
  Use `void far *`, `char far *`, `MK_FP(seg, ofs)`, `FP_SEG`, `FP_OFF`. Use `huge` or
  explicit paragraph arithmetic only where the original normalises segments.
- Types: `int` and `unsigned` (16-bit), `long` and `unsigned long` (32-bit), `char` and
  `unsigned char`. The `uint8_t`/`uint16_t`/`int16_t`/`uint32_t` typedefs are fine where width
  matters. Choose signedness from the instructions: `jl`/`jg`/`idiv`/`sar`/`cbw` mean signed;
  `jb`/`ja`/`div`/`shr`/`mov ah,0` mean unsigned.
- DGROUP globals the original reached through `mov ax,SEG / mov es,ax` are declared
  `extern T DGFAR X;` in `st_globals.h`. DGFAR is `far` everywhere except in
  `st_globals*.c`. **Never put `far` on a DGROUP variable's definition:** Borland C then moves
  the variable out of DGROUP, which breaks the byte-exact data layout. Only variables that
  live in a far data segment in the original (for example `StshPtrs` in 1ef4) are defined
  `far`. Do not use near-alias macros to force DS access; a DS-versus-ES difference is
  accepted as non-semantic.
- Long arithmetic compiles to the runtime helpers (`LXMUL@`, `LDIV@`, `LXLSH@`, …). Write
  ordinary C (`a * b` with longs) and never call `LXMUL_at_` and friends. Those names are
  Ghidra artefacts and will be deleted.
- Use the Turbo C library (`<dos.h>` `int86`/`intdosx`/`geninterrupt`, `<mem.h>`,
  `<string.h>`, `<io.h>`, …) as the original did. Pseudo-registers (`_AX`, `_DX`, …) are
  allowed only where the original clearly used them, for example `geninterrupt` sequences.
- Prefer struct member access to offset arithmetic. If a struct in `st_types.h` is wrong or
  untyped (`pad_xx`, `field_0x12`), fix it there (see the ownership rules).
- Give `goto` labels descriptive names. No `LAB_`, `iVar1`, `param_1`, `uVar`, `pbVar`,
  `in_AX`, `unaff_`, `CONCAT`, `SUB21`, `ZEXT`, `_uses`, or `extraout_`. The checks in
  `AGENTS.md` step 5 must come up empty for your module.
- Call other functions directly by their real name, never through `ovr_X` thunks.
  `ovr_stubs.c` only documents the overlay stub addresses.
- Keep string literals as literals, in the same order of use as the original.
- Do not reverse the C runtime or the VROOMM overlay manager. The compiler supplies them.

## Source file names

Each overlay module is named after what it does, in at most 7 characters so the name also fits
DOS. The first line of its header gives the overlay it came from (`party.c, overlay 22 - ...`).
`scripts/stage_build.py` reads that number and stages the module as `oNN.c`, so object names,
code segments and the link order follow the original whatever the file is called. The
prototype header has the module's name (`party.h`). Function prefixes such as `ovc22_` are
the older names and still say which overlay a function came from.

| overlay | file | segment | | overlay | file | segment |
|---|---|---|---|---|---|---|
| 01 | `driver.c` | 2d63 | | 26 | `path.c` | 5d45 |
| 02 | `draw.c` | 2e25 | | 27 | `spells.c` | 5ded |
| 03 | `font.c` | 302d | | 28 | `ui.c` | 6018 |
| 04 | `lbm.c` | 30e6 | | 29 | `anim.c` | 6190 |
| 05 | `error.c` | 3168 | | 30 | `waves.c` | 619c |
| 06 | `blit.c` | 317e | | 31 | `config.c` | 6257 |
| 07 | `shapes.c` | 32c9 | | 32 | `heap.c` | 6316 |
| 08 | `cursor.c` | 3338 | | 33 | `stats.c` | 6386 |
| 09 | `init.c` | 3381 | | 34 | `orders.c` | 6616 |
| 10 | `mapview.c` | 36ce | | 35 | `bldmenu.c` | 676c |
| 11 | `audio.c` | 3a5b | | 36 | `rating.c` | 67d1 |
| 12 | `agent.c` | 3b1d | | 37 | `season.c` | 67e7 |
| 13 | `minimap.c` | 3d16 | | 38 | `scores.c` | 68ac |
| 14 | `turn.c` | 3f0b | | 39 | `advisor.c` | 690b |
| 15 | `sprite.c` | 4207 | | 40 | `palette.c` | 69c8 |
| 16 | `menu.c` | 4528 | | 41 | `fight.c` | 6a8f |
| 17 | `stash.c` | 474a | | 42 | `demo.c` | 6d7a |
| 18 | `leader.c` | 48ac | | 43 | `fli.c` | 6fbe |
| 19 | `save.c` | 49fd | | 44 | `loadgfx.c` | 6ffe |
| 20 | `stcache.c` | 4b0a | | 45 | `land.c` | 77eb |
| 21 | `manage.c` | 4d05 | | 46 | `lategfx.c` | 7a57 |
| 22 | `party.c` | 5087 | | 47 | `bldinfo.c` | 7e7c |
| 23 | `bldrec.c` | 55fe | | 48 | `restgfx.c` | 81b9 |
| 24 | `battle.c` | 5943 | | 49 | `agentai.c` | 8699 |
| 25 | `intel.c` | 5b66 | | 50 | `textui.c` | 8adb |

Overlay 01 is hand-written assembly in `drvasm.asm` (staged as `o01asm.asm`).

## Ownership rules (several agents work in this checkout at the same time)

- **Yours:** `src/decompiled/<module>.c` and its prototype header `src/decompiled/<module>.h`
  (`main`/`mouse`/`video` → `pmain.h`/`pmouse.h`/`pvideo.h`). Prototypes
  of the functions defined in your module go in your header and must match your definitions.
- **Shared, edit with care:** `st_types.h` (structs), `st_globals.h` (externs),
  `st_globals*.c` (definitions) and other modules' `pNN.h`. Make small, targeted edits, and
  re-read the region right before editing, because someone else may have changed it.
  - You may retype a global or a struct field to its real type **with the same size and
    layout**. Never change the size, order or initial bytes of data in `st_globals*.c`:
    data must stay byte-exact.
  - You may rename a struct field or a global to a better name only if you update every use
    in `src/decompiled` (word-boundary replace) in the same step. When you rename a global,
    append `newName<TAB>2410:offset` (its original address) to `audit/aliases.tsv`. This is
    the one file in `audit/` you may edit, and it lets fncmp resolve the new name.
  - If a call from your module disagrees with another module's prototype, read that
    function's disassembly. If the prototype is wrong, fix that one line in the owner's
    `pNN.h`, then mention it in your report.
  - To rename a function: change its definition, its prototype, every caller in
    `src/decompiled`, and its `name` column in `src/decompiled/index.tsv`. fncmp matches by
    that name.
- Don't touch `scripts/`, `audit/`, `AGENTS.md`, other modules' `.c` files (except
  mechanical renames as above), or git state. **Do not commit.**

## Definition of done for a module

- `python scripts/fncmp.py <module>` compiles with no errors and lists every function.
- Every function is either an exact `match`, or you have inspected its diff and it is
  non-semantic only.
- None of the AGENTS.md greps hit the module.
- Final report back to the integrator:
  - a table of function, final similarity % and the reason for any diff;
  - every shared-header edit you made;
  - anything you suspect is wrong elsewhere (for example a caller in another module that
    passes the wrong arguments).

## State of the tree (2026-12-19)

All 774 game functions are written; 234 compile to the original's instructions exactly, and the
mean similarity is 86%.  `fncmp --audit` over all 53 modules leaves 96 findings in 70 functions,
and every one was read against the original and found non-semantic: string and initialiser
tables at other offsets (same bytes), jump-table bytes disassembled as code, constants folded
differently (`(x-12)*2+0x34c` against `x*2+0x334`), a block-copy done by `F_SCOPY` or inline,
`_ctype` reached through the C runtime's symbol, the mouse handler's code-segment slots two bytes
higher (the module starts at offset 2 in the original), callees known by two names, and index
sizes too short (rechecked over the whole function).  No logic difference was found.
