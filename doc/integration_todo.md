# Integration to-do (collected from the module rewrites)

## DGROUP data now emitted twice
A rewritten module emits its own string literals and initialised locals, while `st_globals*.c`
still defines the same bytes as globals. Once every module is rewritten, remove the copies in
the globals files, then check the DGROUP image against `audit/dgroup_2410.bin`
(`scripts/diff_dgroup.py`).
- st_globals5.c `RankMsgPtrs[19]`, `fullWidthRect`, `dgroupStrings_6E00` (0x6b3a..0x6e00): ovc40_showBackdropScreen
- `mouseSaveRect4` (0x7ec), `dgroupStrings_07F8` (0x7f8..0x844): ovc12
- `GRecords`: lives in far segment 21f2 in the original, defined in DGROUP here

## Callers to re-check at integration
Prototypes were fixed from the callee's disassembly; callers in modules that were not yet
rewritten still pass Ghidra's argument lists. Every remaining compile error after the rewrite
is one of these.

## Layout checks
- `MicePtrs` looks like a 4-entry far-pointer array indexed by MiceIndex (0x8b8e). With the
  latches at 0x8bae, `MiceCursors[4]` should land at 0x8b9e. `st_globals5.c` declares
  `MicePtrs` as a single `far_t`; check it against the DGROUP image.
- `miceBlitAtSeg` (pvideo.h) takes `far_t src`; it should probably be `void far *`
  (decide when video.c is finished).
- `GStaticBuffer` grew from 1 to 80 bytes (0x8bb1), and `RowColumnMax`/`RowColumnMin` were added
  (0x8c01/0x8c13) in st_globals5.c (ovc09). Check that nothing else was defined over that range.
- `TimerSeed` and `GPopulationLo/Hi` are probably `long` (the original stores them as 32-bit values).

## Behaviour to restore
- `init_assets(int updateFile)` (ovc44, 6ffe:02f7): init_game passes the GDebug flag; ovc44
  defines it `(void)`, which loses the debug path that rewrites the stash. ovc09 declares a local
  prototype; move it to p44.h when ovc44 is rewritten.
- `DigIsPlaying` lived at DGROUP 0x8f92 in the original but was missing from the BSS layout (and so
  was the padding after `placementStatus`); ovc11 now defines it. Check the BSS layout there.
- `cmidpakComSeg` is declared 1 byte but should be 2.
- `GLeaderSheets` (st_globals9.c) is in far segment 217a in the original; define it far.
- `GfxRndSeed`/`GfxRndSeed2` are really the view centre X/Y: rename them.
- st_globals.h declares `flashPaletteEf`/`mouseSaveRect1` twice and still uses `undefined1` types.
- `stg_t` grew to 10 bytes with a `data[1]` row member (ovc06); nothing embeds it, but check sizeof users.
- st_globals5 DGROUP layout around 0x8a00..0x9200 drifts from symbols.tsv (e.g. csite*Ofs entries
  at +8). Run a full per-symbol offset audit of the linked DGROUP against audit/symbols.tsv.
- stmiss.c removed (GMiceDS/SS/SP now live in mouseasm.asm; `__DATA` was unused). It existed to
  put the original's "" at DGROUP:0x94; re-check that offset after linking.
- `grec_t.reserved08` is the building type: rename to `bldType` (ovc02/21/22/45).
- `bldng_textArena` should be renamed (e.g. `bldng_canBuild`).
- `timePassing` (2410:0161) is used as a byte everywhere: retype it to `unsigned char`.
