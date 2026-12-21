# Named constants (magic numbers)

`src/decompiled/st_consts.h` holds the named values of the game's domain that several modules
share. A value that only one module uses stays as a `#define` in that module. Each name is
checked against the game's own tables or code. Where the research agents disagreed, the table
was trusted over the guess.

## How the names were found

1. Inventory. Every integer literal above 1 in `src/decompiled/*.c` (comments stripped) was
   collected: 4,965 candidate lines.
2. Research. Ten Haiku agents read the candidates in context and proposed a domain, name,
   confidence and evidence for each, one group of modules per agent: 5,495 rows, 1,890
   distinct names.
3. Review. The proposals were checked against the game's data. Round 1 applies only the domains
   whose meaning the data settles. The rest is listed below for round 2.

`#define`s generate no code. Round 1 therefore leaves every object module's code the same,
which the rebuild comparison checks.

## Round 1: applied

| Domain | Names | Source of truth |
|---|---|---|
| Classes (`char_sheet_t.cls`, `agntG_t.cls`, `SAVE_CLASS`, `G_KIND`) | `CLASS_FIGHTER` 0, `MAGE`, `CLERIC`, `THIEF`, `DWARF`, `ELF`, `CLASS_HALFLING` 6, `NUM_CLASSES` 7, `NO_CLASS` 0xFF | `GUnitDescriptions` order; the class switches in ovc15/ovc18/ovc22 |
| Alignment | `ALIGN_LAWFUL` 0, `ALIGN_NEUTRAL` 1, `ALIGN_CHAOTIC` 2 | `GAlignmentsNames`; `AlignmentGoals[2]` is the chaotic goal |
| Titles (`titleIndex`) | `TITLE_NONE` 0, `TITLE_BARON` 1 … `TITLE_EMPEROR` 9 | `GPlayerTitles[titleIndex - 1][gender]` |
| Difficulty | `DIFF_PEACEFUL` 1, `DIFF_AGGRESSIVE` 2, `DIFF_HOSTILE` 3, `DIFF_CUSTOM` 4 | the ovc16 "Hostility level" menu |
| Seasons (`GSeason`) | `SEASON_SPRING` 0, `SEASON_FALL` 1, `SEASON_WINTER` 2 | ovc37 season names |
| Sides (`agntG_t.ai`) | `SIDE_PLAYER` 0, `SIDE_COMPUTER` 1 | ovc24 |
| Sentinels | `NO_PARTY`, `NO_LEADER` (0xFF) | they were duplicated in many modules |
| BIOS keys | `KEY_ESC` 0x011B, `KEY_ENTER` 0x1C0D, arrows, `KEY_PADn`, `KEY_Fn`, letters … | INT 16h scan code << 8, plus the ASCII code |
| Building types (`BuildingTypes[]` rows) | `BT_<name>` e.g. `BT_IRON_MINE` 0x70, `BT_MAIN_CASTLE` 0x89, `BT_ARENA` 0xC7 | `BuildingTypes[i].name`; a repeated name gets its ordinal (`BT_TREE_1` … `BT_TREE_6`) |
| Stash ids (`StshNames[]` rows) | `STASH_<FILE>_<EXT>` e.g. `STASH_STRONG_DAT` 0, `STASH_FIRE_LBM` 37 | `StshNames`; a repeated file name gets its directory or ordinal |

Only the building types and stash ids that the code uses are defined.

Other fixes from the review:

- **Duplicate defines.** Modules' own copies of these names were removed.
  - Local names were renamed to the shared ones: `CLS_*` → `CLASS_*`, `CLASS_NONE` → `NO_CLASS`,
    `KEY_ESCAPE` → `KEY_ESC`, `KEY_PAD_n` → `KEY_PADn`, `BLD_MAIN_STRONGHOLD` → `BT_MAIN_CASTLE`.
  - ovc31's bare ASCII codes (0x1B, 0x0D, 0x20) became `ASCII_ESC`, `ASCII_ENTER`, `ASCII_SPACE`.
- **Spell names.** ovc27's spell numbers 12–14 were off by one against `Spells[]`. They are now
  `SPELL_DEATH` 12 (level < 8 only), `SPELL_DISINTEGRATE` 13 and `SPELL_FLESH_TO_STONE` 14
  (turns the victim to stone).
- **Signed class field.** `agntG_t.cls` is a signed `char`, so it is compared with
  `(char)NO_CLASS`. Turbo C folds that cast, so the code does not change.

## Research that was wrong

These agent proposals did not match the game's data and were not used:

- **Alignment order.** One agent read it as chaotic = 0. `AlignmentGoals` shows lawful = 0,
  chaotic = 2.
- **Difficulty.** One agent proposed Custom = 3. The menu returns 4 for "Custom".
- **Building-table names.** Many `BLD_*` rows were not building types: `resource` codes,
  `BLD_CELL` coordinates, levels, sizes. Where the rows were building types, the guessed names
  were often wrong (0xC3 is the builder's hall, not a marketplace). The names now come from the
  table itself.

## Round 2: open

These candidates are recorded in the research but not applied, because the evidence is weak or
the proposals conflict:

- **Sound effect ids (`SFX_*`).** 0x3B (heal vs. challenge) and 0x1B (charm vs. enter) are
  ambiguous.
- **Game-state values (`GSTATE_*`).** They double as real states and trace markers.
- **Agent flag bits.**
  - flags 0x80: `AF_ASLEEP` vs. `AF_FIXED_STRENGTH`.
  - flags 0x02.
  - flags3 0x800: `AF3_MINDARK` vs. `GCLS_SOLITARY`.
- **Building flags.** `flags2` 0x20: on water, vs. tree and dwarf uses.
- **Unit types.**
  - 0x12: `UT_OUTPOST` vs. ovc35's `UNIT_HOSPITAL`.
  - 0x17: `UNIT_LEADER` vs. `UT_ARENA`.
- **0xF8.** `FIRST_BUILDING` vs. `NO_UNIT`.
- **`NO_AGENT`.** 0xFF vs. -1.
- **`ACT_*` names.** They clash between ovc33 and ovc49.
- **Palette indices.** 0xEC `COL_TEXT_EDGE` vs. `COL_SHADOW`.
- **Low-confidence domains.** Layout coordinates, animation ids, `GMenuItem` values and building
  sides (`BLDSIDE`).

## Possible quirks of the original

The agents flagged these as possible quirks of the original. The code keeps the original's
behaviour:

- ovc16 `CANCEL_HIT`: operator precedence (`MouseY <= 0xB5 | 0x0E`).
- ovc28 lines 365–366: a mouse test that is always true.
- ovc03 line 166: `ch > FONT_CHARS`, possibly off by one.
