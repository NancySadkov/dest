# Integration to-do

What is left of the list collected while the modules were rewritten. Everything else on that list
is done; the last batch (2026-12-14) is at the end, for anyone who meets the old names.

## Open

Known and accepted:

- **DGROUP is about 15 KB larger than the original's.** A rewritten module emits its own string
  literals and initialised locals, while `st_globals4.c` / `st_globals5.c` still define the same
  bytes as layout blobs (`dgroupStrings_XXXX`, `s_*`). The blobs keep every named global at the
  original's relative position, which `scripts/dgroup_layout.py` checks and the state harness's
  row resolution relies on, so they stay. The game has the memory: the harness pads the two
  programs to the same top of memory and they then allocate identically.
- `init_textFilenameJumpTable`, `audioCommandSwitch` and `ovc28_codeOffsetTable` are code-segment
  switch tables in the original; here they sit in `_DATA` and are unused.

Not re-checked since they were noted (none changes behaviour that a harness scenario covers):

- `stg_t` grew to 10 bytes with a `data[1]` row member (ovc06); nothing embeds it.
- Several originals call `F_SCOPY` for small struct copies where BCC -G inlines `rep movsw`
  (a compiler-flag question; no effect on behaviour).
- `alignUp4` is indexed under ovc23 as 55fe:3450, but it is 5943:0000, the first function of
  ovc24's segment (ovc24 calls it near); it probably returns `int`.
- `dgroupStrings_564D` from +0x33 on is ovc24's own literals.
- `season_checkEndGame` leaves AL unset on some paths in the original (its caller ovc24 tests it).
- `mapSquareFarLeftX` may be signed (the original does signed arithmetic on it).
- `IndexPermA..D` are 12 bytes each (2410:893c..896c) and `BoltSprites` is 4 far pointers
  (2410:91ec..91fb): both were widened by a rewrite; the layout check passes.
- 23ba:0020 is presumed to be `bldng_selectBuildingType` (the `city` scenario now runs it in both
  programs with equal results, which supports it).

## Renames and retypes of 2026-12-14

| old | new |
|---|---|
| `GfxRndSeed`, `GfxRndSeed2` | `GViewMapX`, `GViewMapY` (the map cell the 3-D view looks at) |
| `GPopulationLo`, `GPopulationHi` | `long GCommonFund` |
| `DW TimerSeed` | `unsigned long TimerSeed` |
| `uint16_t timePassing` | `uint8_t timePassing` + `unused_0162` |
| `bldng_textArena` | `bldng_requirementMet` |
| `bldng_strangeChar`, `bldng_randomStrangeChar` | `bldng_firstTypeOfList`, `bldng_randomTypeOfList` |
| `uint16_t strangeTableData[55]` + tail byte | `uint8_t strangeTableData[111]`, written as counted lists |
| `unit_t.unitType` | `unit_t.owner` (the owning leader) |
| `brect_t` `x, y, w, h` | `x1, y1, x2, y2` (inclusive corners) |
| `mapSquareLeftX/RightX/TopY/BottomY` | `mapSquareFarLeftX/FarRightX/NearLeftX/NearRightX` |
| `GGCTemplate` (in `dgroupStrings_5DF8`) | `char cfgLine[4]`, the line `write_game_cfg` writes, one setting at a time; it keeps the last one (the IRQ) |
| `ovc45_findEntityAt(..., unsigned far *found, ...)` | `int far *found`, as in `ovc45_choosePartyAt` |
| `SquareLeftX/RightX/TopY/BottomY` | `bandSquareFarLeftX/FarRightX/NearLeftX/NearRightX` |
| `ScreenOriginY/X`, `RowScreenY/X` | `mapRowFarY/NearY`, `bandRowFarY/NearY` |
| `dgroupStrings_7144, 74AC, 78E0, 7AF9, 7FB5, 80F0` | `dgroupStrings_6E77, 7175, 74B8, 78E8, 7DCA, 806A` (their own start offsets) |
| `digsnd_t` (ovc11, ovc20), `stgx_t` (ovc20) | one definition each in `st_types.h` |
| `agnt_compute1, 3, 4, 5` | `agnt_groundYAtColumn`, `agnt_spotUnavailable`, `agnt_cellOccupied`, `agnt_zeroHealth` |
| `agnt_compute8 .. 16` | `agnt_entityWeaponBonus`, `agnt_weaponBonus`, `agnt_entityArmorBonus`, `agnt_armorBonus`, `agnt_isFacedBy`, `agnt_startHeldOrSleeping`, `agnt_rankBand`, `agnt_canFaceRank`, `agnt_weaponCanHurt` |
| `driver_compute1 .. 5` | `driver_terrainShadeSloped`, `driver_terrainShadeFlat`, `driver_cornerPattern`, `driver_cornerPatternMirrored`, `driver_fillTriangle` |
| `driver_scan1`, `driver_scan2`, `driver_drawLine_compute`, `driver_loop1`, `driver_loop3`, `drawLine2` | `driver_ditherRun`, `driver_fillTriangleSpans`, `driver_pixelOffset`, `driver_hLine`, `fli_readColorChunk`, `unrle_mirrorTransparent` |
| `be4`, `be2`, `blit_compute1`, `stshRleType2`, `uiReadKey2`, `stshTR_S_stubify0` | `swapBytes32`, `swapBytes16`, `blit_plotRowSloped`, `stshRleCutHotspot`, `uiWaitKeyOrMouse`, `stshStubBuildingCells` |
| `init_assets1`, `init_assets2`, `ems_init2`, `ems_memmove1`, `ems_memmove2` | `init_lateBuildingGfx`, `init_remainingAssets`, `ems_initKeepBx`, `ems_read`, `ems_write` |
| `ovc22_wrapDirection`, `ovc22_assignBuildBudget`, `ovc22_assignBuildBudget4`, `ovc24_turnEntity`, `ovc22_isOnScreenRow2` | `ovc22_bonusCode`, `ovc22_issueWeapon`, `ovc22_issueArmor`, `ovc24_wearWeapon`, `ovc22_isOnScreenRowNear` |
| sheet `dirBudgetIn`, `dirBudget`, `ringBudgetIn`, `ringBudget` | `weaponsMade`, `weaponStock`, `armorMade`, `armorStock` |
| `agntG_t.shortName[13]` (+0x43) | `level`, `levelBonus`, `alignment`, `cls`, `baseAc`, `xpValue`, `strongholdType`, `firstBuildingType` and unused bytes |
| `bldtp_t.halfWidth` (+0x1e, a word) | `upgradeStep`, `menuHidden` (two bytes) |
| `entity_t` = `agnt_t base` + `tick` + `dir`, read through per-module `ENT_*` byte views | a struct of its own: `troops`, `exp`, `status`, `flags`, `engaged`, `mark`, `party`, `path[20]`, `pathPos`, `pathLen`, `hp`, `hpMax`, `orders`, `tick`, `gear` |
| `entity_t.dir` | `gear`: weapon bonus code `% 6`, armour bonus code `/ 6 % 6` |
| offsets 0, 7, 14, 21 into `GUnitDescriptions` | `CLASS_TITLE`, `CLASS_PLURAL`, `CLASS_SINGULAR`, `CLASS_NOUN` |

The originals' names stay in `audit/` (Ghidra's export); `audit/aliases.tsv` maps the new names
to the original addresses for fncmp and the harness.
