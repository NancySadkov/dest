# Integration to-do (collected from the module rewrites)

## DGROUP data now emitted twice
A rewritten module emits its own string literals and initialised locals, while `st_globals*.c`
still defines the same bytes as globals. Once every module is rewritten, remove the copies in
the globals files, then check the DGROUP image against `audit/dgroup_2410.bin`
(`scripts/diff_dgroup.py`).
- st_globals5.c `RankMsgPtrs[19]`, `fullWidthRect`, `dgroupStrings_6E00` (0x6b3a..0x6e00): ovc40_showBackdropScreen
- `mouseSaveRect4` (0x7ec), `dgroupStrings_07F8` (0x7f8..0x844): ovc12
- st_globals5.c `dgroupStrings_5CF2` (0x5cf2..0x5dc7, pause/gold/paging strings): ovc28
- st_globals5.c `s_Define_region_to_command__s_loya_2410_648f` .. `s_Region_selection_aborted__2410_6577` (0x648f..0x6591): ovc34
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
- The rebuild's DGROUP drops several of the original's BSS gaps (e.g. 0x92a8..0x92c5 was restored for
  `LeaderSpawnUnits`; `talkwin9Cut5..2` sit at 0x9284..0x92a8 in the original). Part of the layout audit.
- Compiler-flag question (non-semantic): several originals call `F_SCOPY` for small struct copies and
  push `lea ax; push ss` where BCC -G inlines `rep movsw`. Check whether those modules used other flags.
- `ovc22`/`ovc23` reach `LeaderSpawnUnits` through raw `-0x6d44`; `ovc22`/`ovc24` index from the wrong
  base `worldMenuLabels`. Their rewrites should fix this; verify.
- `AudioSeg` (218e:0000, int16_t[276]) is two tables: words 0..137 and the is-sample flags at
  218e:0114 (words 138..275). Split it into two named arrays and drop the `AudioIsSample` defines in
  ovc11/ovc20. The comment in st_globals4.c above it is wrong.
- `digsnd_t` is defined locally in both ovc11 and ovc20, and ovc20 has a local `stgx_t`: move them to
  st_types.h.
- `stshAllocStub` (p44.h) returns `far_t`; make it `void far *` (removes casts in ovc20).
- Duplicated data to drop from st_globals5.c: `PlaceErrPtrs` (2410:45b9) and `dgroupStrings_45C5`
  (now ovc18 locals), and the strings at 0x4802..0x4925 (ovc20).
- `GPopulationLo/Hi` is one `long` (the common fund) and `TimerSeed` is `unsigned long`. Retype both and
  remove the local cast macros in ovc21/ovc09.
- `GUnits[].unitType` is the owning leader for building units: rename the field (ovc09/13/18/22 use it).
- More initialised locals now duplicated (ovc21): the class titles `GPlayerTitles[18..31]`, the abilities
  tables, `GKeepDiscardStrings`, `AlignmentVictories[3..4]`, `LevelBandLabels`, `LevelRangeLabels`,
  `levelRangeTails`, `panelClipRect`.
- Delete `ovr_thunks.asm` (staged as ovr.asm, OVR.OBJ in the link) and `ovr_stubs.c`'s role in the
  build once no module references `ovr_*` names. The thunks jump to old names that the rewrites renamed,
  so they will fail to link. `ovr_stubs.c` stays as documentation for fncmp's stub map.
- `bldng_randomStrangeChar` really picks a building type from a class list; rename it.
- `agntG_t.shortName[11]` (+0x4e) holds codes; byte 0 is the class's first building type.
- `ovc41_compute3` takes `uint32_t` but is passed an entity pointer (check in the ovc41 rewrite).
- Six DGROUP blobs are named after the *following* symbol, not their own start: dgroupStrings_7144
  (really 0x6e77), 74AC (0x7175), 78E0 (0x74b8), 7AF9 (0x78e8), 7FB5 (0x7dca), 80F0 (0x806a). Rename once
  ovc41/42/45/47 are rewritten.
- `GStrangeTable[0..48]` point at odd byte offsets inside `uint16_t strangeTableData[55]`; retype that as bytes.
- `alignUp4` is indexed under ovc23 as 55fe:3450, but it is 5943:0000, the first function of ovc24's
  segment (ovc24 calls it near). Move it to ovc24_entities.c / p24.h and fix index.tsv.
- `dgroupStrings_564D` from +0x33 on is now ovc24's own literals: drop that part of the pool.
- `season_checkEndGame` leaves AL unset on some paths in the original (its caller ovc24 tests it).
- `ovc45_getUnitType` should be `int` in p45.h (returns AL with AH cleared; callers test AX).
- ovc48_assets2.c:829 writes `tmstrsSprites6`; it should probably be the new `tmstrsSprites8` (0x919e).
- `mapSquareLeftX` may be signed (the original does signed arithmetic on it).
- `GUnits[].unitType` (+2) is the owner's party index (it indexes GLeaderSheets).
- 0x30f8..0x344f in ovc23's segment is a table of in-segment offsets (probably the overlay fixup table),
  not code; fncmp counts it into bldrec_applyBuildBonus.
- `alignUp4` probably returns `int` (callers do signed arithmetic on it).
- `GUnitDescriptions[28]` is four 7-entry class-name tables (capitalised, plural +7, lower case +14,
  noun +21): add named constants for the offsets.
- ovc42 now emits its own unitTypeTable, spawnGindexTable, lowerScreenRect, s_demo_cancelled and
  dgroupStrings_74AC (0x7145..0x747d): drop them from st_globals5.c.
- `brect_t` fields are x1,y1,x2,y2 (inclusive corners), not x,y,w,h: rename.
- `BuildingTypes[].halfWidth` (+0x1e) is read as a byte growth step in the demo; check its type.
- fncmp names the original's ui_drawLeaderPanel call `ovc28_textHalflingCastle` (stale stub map name).
- Rename `init_assets1` (ovc46; loads building graphics for types 0xab..0xd9) to e.g. `loadBuildingGfxAB_D9` once ovc44 is done (caller ovc44_strong_dat.c).
- `IndexPermA..D` are 12 bytes each (2410:893c..896c); ovc41 widened them, so recheck them in the layout audit.
- `GfxRndSeed` (2410:899f) is a signed int cursor x: retype and rename it after checking every user.
- Make the entity-index pointer type the same in `ovc45_findEntityAt` and `ovc45_choosePartyAt`.
- `unit_t.unitType` is the owning leader index (reported by 3 agents): rename it to `owner` across the modules.
- BoltSprites widened to 4 far pointers (2410:91ec..91fb): check with the layout audit.
- ovc45 module data: "person"/"people" (14 bytes, PersonWordPtrs' strings) are missing from its string pool;
  place them in the DGROUP layout. 23ba:0020 is presumed to be `bldng_selectBuildingType` (unconfirmed).
- `GPopulationLo/Hi` is the common treasury (COMMON_FUND): make it one `long` and rename it.
- Layout audit done (scripts/dgroup_layout.py: st_globals5 clean). Still to do: drop
  init_textFilenameJumpTable, audioCommandSwitch and ovc28_codeOffsetTable from _DATA (they are code-segment
  switch tables in the original); after the full link, check absolute DGROUP offsets with scripts/diff_dgroup.py.
- ovc10 now emits its own shadeTable (0x745), the local initialiser at 0x74f (rowBandOrigin is really [4])
  and dgroupStrings_0755: drop those copies from st_globals4.c.
- Misread globals: mapSquareTopY/BottomY and SquareTopY/BottomY are x coordinates; ScreenOriginX and
  RowScreenX are y values; GfxRndSeed/GfxRndSeed2 are the map cursor x/y. Rename them across modules.
- FIRST ORIGINAL-VS-REBUILD RUN (2026-12-13), scripts/scenarios/demo.scn:
  * Non-overlay link (default): the rebuild stops at start-up with "Error 20" = stExit(0x14) in
    ovc17_stash.c (stash cache cannot free memory). Everything resident leaves too little far heap;
    the original is a VROOMM overlay build. See doc/dgroup_heap_limit.md and the -G/-G- note in
    build_standalone.py.
  * Overlay link (WITH_OVERLAY=1): links clean (537,040 bytes) but hangs after the config sample (no
    timer halt within 180 s; harness log tmp/sh/rb2/harn.log). Next: find where it hangs (trace the
    overlay manager start-up in init_game: O09/O18 resident, _OvrInitExt/_OvrInitEms) and make the overlay
    link run; then re-run `stateharn.py pair` and fix divergences.
- 92 unreferenced string blobs in st_globals4/5.c (s_*, dgroupStrings_*) are now emitted by the modules'
  own literals: remove them (the AGENTS.md "char X[] = \"...\"" check still flags 14).
