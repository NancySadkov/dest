# State-comparison harness (`scripts/stateharn.py`)

AGENTS.md step 6: run the original and the rebuild through the same scripted scenario in the modded
DOSBox-X (`emulator/dosbox-x-mod.exe`, TCP control channel), sample their state at game-level sync
points and report the first divergence per category.

## Running

    # original vs original (determinism check) - two emulators in parallel
    python scripts/stateharn.py pair --a game/STRONG.EXE --b game/STRONG.EXE \
        --scenario scripts/scenarios/demo.scn --out tmp/sh/oo --port 24100

    # original vs rebuild
    python scripts/stateharn.py pair --a game/STRONG.EXE \
        --b tmp/buildsrc/REBUILT.EXE --bmap tmp/buildsrc/REBUILT.MAP \
        --scenario scripts/scenarios/demo.scn --out tmp/sh/or --port 24110

    # single run, and comparing two finished runs again (no emulator needed)
    python scripts/stateharn.py run --exe X.EXE [--map X.MAP] --scenario S --out DIR --port P
    python scripts/stateharn.py compare DIR_A DIR_B [--out DIR]

`pair` uses ports P and P+1, writes `OUT/A`, `OUT/B` and `OUT/compare/` and exits 0 only when the
result is CLEAN. Each run gets a fresh directory: `drive/` (the exe copied as STRONG.EXE,
STRONG.DAT/FLI, DIR.TXT, a copy of STRONG.SAV), `dosbox.conf`, `harn.log` (the control-channel
transcript), `run.json` (samples, sync events, srand8 log, status) and raw samples per sample `k`:
`mem_k.bin` (0..A0000), `text_k.bin` (B8000), `vram_k.bin` + `.meta` (fbdump), `wav_k.wav`.
`compare/` holds `report.txt`, `report.json`, `unmatched.tsv` and the A/B PNGs of the first sample
whose video differs. `demo.scn` takes about 75 s per pair.

Both runs get the same emulator configuration: S3 SVGA, 386 normal core, `cycles=fixed 20000`, no
EMS/XMS/UMB, SB16 220/7/1/5 with OPL2, PC speaker, `nosound` (the mixer still renders, it is only
not played), turbo on (emulated time is unaffected), `fastbioslogo=true`.

## Determinism

* `fastbioslogo=true` removes the one host-time dependence of the emulated boot (the BIOS logo
  waits one *host* second while polling INT 16h, which shifted the PIT phase against DOSBox's 1 ms
  scheduling grid; mixer, SB DMA and the game's stack contents then differed by a few cycles).
* Start barrier: the autoexec runs `HGATE.COM` (written by the harness) before the game; it sleeps
  in `HLT` until the harness sets word 0000:04F0. The harness reads the absolute emulated time at
  an IRQ0 from the power-on WAV capture (22050 frames/s), counts IRQ0s up to `startirq` (default
  600, about 33 s emulated) and releases the gate there, so the game always starts at the same
  emulated instant.
* At the game's first INT 21h (DS = its PSP, AH = 30h) the BIOS tick counter is set to `tick0` and
  the midnight flag cleared.
* `srand8` is breakpointed throughout: a seed within 0x40 ticks of the BIOS counter is
  time-derived and is replaced by `timeseed` (and `TimerSeed` with it); constant seeds are logged
  and compared. CRT `rand()` is never seeded, so it needs nothing.
* Input is injected only while the CPU is halted at a sync point: keys go straight into the BIOS
  keyboard ring (0040:001E..003D), the mouse goes through the DOS mouse driver (`mabs`/`mdown`/`mup`).

Result: two original runs of `demo.scn` (9 samples: config prompt, intro, self-running demo,
mouse move, click, keys) are byte-identical in every memory dump, VRAM dump and WAV interval,
both run sequentially and in parallel.

## Scenario language (`scripts/scenarios/*.scn`)

One op per line, `#` comments. Ticks are BIOS ticks (18.2 Hz emulated time).

| op | meaning |
|---|---|
| `set KEY VALUE` | `cycles`, `args` (game command line), `tick0`, `timeseed`, `turbo`, `startirq`, `timeout` (s of host time per wait), `mouse_xscale` (2: the game sets the driver's x range to 0..639) |
| `ticks N` | run N BIOS ticks |
| `key NAME...` | push keys (`enter`, `esc`, `space`, `f1`.., arrows, single characters) |
| `type TEXT` | push the characters of TEXT |
| `keyread [N] [MAXTICKS]` | run until the game consumed N keys (BIOS ring head moved) |
| `mouse X Y` | move the pointer to game coordinates (320x200) |
| `down` / `up` | left button |
| `click X Y [HOLD]` | move, 1 tick, press, HOLD ticks (default 2), release |
| `call ROUTINE [N] [MAXTICKS]` | run until ROUTINE was entered N times; ROUTINE is a function name (resolved per exe: audit tables / map file), `int:XX` (current handler of vector XX) or `@LINEAR` |
| `until GLOBAL OP VALUE [MAXTICKS]` | run until the 16-bit global satisfies `==`, `!=`, `>=`, `<=` (tested at every BIOS tick) |
| `sample [LABEL]` | take a sample |

MAXTICKS defaults to 1080 (one minute); 0 means unlimited. A wait that does not complete stops the
run (`status` in run.json); the comparison then reports DIVERGED and the reason.

## What is compared

Every item is compared per sample; for each category the report gives the first diverging sample,
the item (symbol and field/offset), both values, the original address, and the per-sample count of
diverging items.

* **game** - every `audit/state_map.tsv` row plus the DGROUP BSS rows of `audit/dgroup_data.csv`
  above 2410:8900 that state_map lacks, plus state the original keeps in its code segment
  (gameasm vectors and XMS/EMS move structures, `rand8` output and state at 1000:06F2..06F7).
  Pointer-reachable heap: the Borland far heap is walked from `__first` (found through farmalloc's
  `mov dx,cs:[__first]`); used blocks are compared by contents, free blocks by size; each block is
  named after the global that points at it. Typed tables (`HEAP_TABLES`, currently `GUnits` x
  `GUnitCount`, 9-byte records) are compared field by field. The srand8 seed sequence is compared.
* **ui** - UI globals (mouse, cursor, menus, blit rects, text cursor...; `UI_RE`), mouse driver
  position/buttons (`mstate`), BDA video mode, shift state and keyboard ring pointers.
* **video** - BIOS mode, text screen, and VRAM as rendered pixels: each byte of the first 256 KB is
  looked up in the VGA DAC palette (mode 13h chain-4 is decoded from DOSBox's planar layout) and
  compared as RGB; the report gives page/x/y, both indices and colours and the number of differing
  bytes, and the palette separately.
* **audio** - audio driver globals (`AUDIO_RE`: AIL handles, sound buffers, gameasm audio vector)
  and the mixer output: a WAV per sample interval (wavstop/wavstart at each sample), compared
  frame by frame (first differing frame and time, frame counts, RMS).
* **music** - music driver globals (`MUSIC_RE`).
* informational, never fail a comparison: **timing** (tick-derived globals), **runtime** (CRT,
  VROOMM, startup segments), **const** (string literals and other data that must never change).

Normalisation: a 4-byte far pointer (or a 2-byte segment word) compares equal when both sides name
the same thing: `Symbol+offset` inside the image, `heap[i]+offset`, `dos[i]+offset` (DOS MCB
chain), `psp+offset`, `bios:XXX`, or pointers to equal C strings. Raw `DGROUP`/load/PSP segments
are recognised as such. The VROOMM overlay buffer (the first heap block of the original, size
`__ovrbuffer`) is runtime state and is taken out of the heap list, so heap indices line up with the
non-overlaid rebuild.

Symbol resolution: for the original, rows are at their audit address (image offset =
(seg-0x1000)*16+ofs; runtime linear = load segment*16 + image offset). For the rebuild, by name in
the TLINK map's "Publics by Value" (leading underscore stripped, case-insensitive), then by a
`_2410_XXXX` address tag in a public name, then by base symbol + delta for fields of a named array
or struct; code-segment state is anchored on the routine that owns it. Rows that resolve in only
one executable are not compared; they are counted per category in the report and listed in
`compare/unmatched.tsv`. Names the audit tables give to two addresses (`AMBIGUOUS`, e.g.
AudioHandles, DIGHandle, MusHandle, GWorkDir) are always reported unmatched rather than guessed.

The map-file path was validated with a synthetic map generated from the original's symbol tables:
the original run as "rebuild" against itself compares CLEAN apart from those ambiguous names.

## Known gaps

* Only the left mouse button is wired; `shot` uses the emulator's `bmp`, which is wrong in mode 13h
  (use the PNGs from `compare/`).
* The whole VRAM is compared; the CRTC start address (which page is visible) is not captured.
* DGROUP's stack is not compared, nor free heap blocks' contents. Stack space inside a used heap
  block (the sound driver's block holds its private stack) is compared like any other contents,
  so stale stack bytes can show up there against the rebuild. OPL/SB register files are covered
  only through the WAV.
* `until` reads a 16-bit value and is tested once per tick.
* The rebuild's heap must allocate blocks in the same order and sizes for block-by-block
  comparison to line up; a size difference is reported at the first block that differs.
* The first divergence of the original against an unfinished rebuild will often be in startup
  (a crash or missing symbols shows up as a stopped run or a large unmatched count).
