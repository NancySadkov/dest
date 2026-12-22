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

## Round 2: applied

Six Haiku agents researched the remaining literals by domain (game state and music, sound
effects, agent fields, building and sheet fields, menus and keys, world and AI code). Where a game
table holds the answer, the names were generated from the table rather than taken from the agents.

| Domain | Names | Source of truth |
|---|---|---|
| Building categories (`bldtp_t.unitType`) | `BCAT_HOUSE` 0 … `BCAT_OUTPOST` 0x12, `BCAT_TRADING_POST` 0x16, `BCAT_ARENA` 0x17, `BCAT_ARMORY` 0x1D, `BCAT_NONE` 0xFF | `BuildingTypes[]`: every row of a category shares one function (forge, metalworks and swordmaker are 1) |
| Building flags (`flags`, `flags2`, `kind`) | `BLDF_WALL_EW` … `BLDF_GATE`; `BLDF2_GUILD` … `BLDF2_GROUND`; `BKIND_NATURAL`/`BUILDING`/`BRIDGE` | the rows carrying each bit (`flags2` 0x40 only on the three mines, 0x20 only on trees) |
| Audio ids (`play_sfx`, `CurSfxType3`, `CurMusicType`) | `SFX_<file>` for .voc samples, `MUS_<file>` for .xmi cues, `AUDIO_NONE` 0xFF | `AudioFileIds[]` → `StshNames[]`: the id is the index of the file it plays |
| Agent kinds (`gindex`) | `GKIND_FIGHTER` 0 … `GKIND_MINDARK` 0x29, `NUM_GKINDS` 42 | the names in `AgntGs[]` |
| Agent state flags (`agnt_t.flags`) | `AF_TURNED`, `AF_CHARMED`, `AF_HELD`, `AF_ASLEEP`, `AF_WEBBED`, `AF_PARALYZED`, `AF_STONED` …; masks `AF_INACTIVE`, `AF_IMMOBILE`, `AF_NO_HEAL` | the spells and effects that set and clear them (ovc27, ovc41, ovc49) |
| Sides | `SIDE_PLAYER` for `faction == 0` and `ai == 0` | round 1 |
| Directions, compass, menu mode | `DIR_*`, `BIGCOMP_*`, `MENU_MODE_*` (moved from module copies) | ovc41 scrolling, ovc26 path steps |
| Menus | `MAINMENU_*`, `MSGDELAY_*`, `WORLD_*` (ovc16), `ACTMENU_*` (ovc45), `UIMENU_CANCEL`, `ANSWER_YES` | the menu strings |
| Keys | `KEY_ALT_*`, `KEY_CTRL_M`, `KEY_CTRL_S` | INT 16h scan codes; the hot-key handler in ovc02 |

Corrections from the review:

- **"Hospitals" were outposts.** ovc35's `UNIT_HOSPITAL` (0x12) is the outpost category, and its
  limit and title rule are about outposts. `UNIT_LEADER` (0x17) is the arena.
- **Sound names.** 0x3B is `cleric.voc` (turn undead, heal, challenge) and 0x1B is `magic.voc`
  (charm, stoning, an agent appearing), so the old `SFX_HEAL` and `SFX_CHARM` were renamed after the
  file. `SFX_ALARM` 0x52 is the music cue `attack1.xmi`.
- **Bridge directions.** `flags2` 0x08 is set on the e/w bridge, so the old ovc45 names were swapped.
  `BF2_ON_WATER` (0x20) is the tree bit. ovc26's `BLDF_BLOCKS_PATH` (0x0C) is the bridge mask.
- **Attack codes.** ovc41's `KIND_FIGHTER/ARCHER/DRAGON` (0/2/4) are `agnt_t.attack` values:
  `ATK_MELEE`, `ATK_MISSILE`, `ATK_BREATH`.
- **Name clashes.** ovc33's stats-menu codes `ACT_*` are now `STATMENU_*` (ovc49's `ACT_*` are agent
  actions). ovc41's `AF_FIXED_STRENGTH` is `AF_ASLEEP`; `AF_NO_LOSS` is `AF_INACTIVE`.
- **Spells.** The cleric's hold person (spell 9) is `SPELL_HOLD_PERSON_CLERIC`; ovc27's
  `Spells[8]`/`Spells[10]` are `Spells[SPELL_HOLD_PERSON_CLERIC - 1]` and
  `Spells[SPELL_FINGER_OF_DEATH - 1]`.

## Not named, on purpose

- **`GGameState`** is written but never read: it is a trace marker that the debug log prints. Its
  61 values would need names invented by position.
- **Screen coordinates** (`TextBlitX/Y`, mouse hit boxes): one-off layout numbers.
- **Low-confidence values**: placement quality codes, construction-record states, the agent
  `flags` bits 0x01/0x10/0x64, `AgntGs[].flags2` 0x10 and several `flags3` bits, animation frame
  ids, music cues named only by situation. The research for these is in `tmp/magic/r2_*.md`.
- **0xF8** (number of building types, first placed-unit index) still has several local names.

## Possible quirks of the original

The agents flagged these as possible quirks of the original. The code keeps the original's
behaviour:

- ovc16 `CANCEL_HIT`: operator precedence (`MouseY <= 0xB5 | 0x0E`).
- ovc28 lines 365–366: a mouse test that is always true.
- ovc03 line 166: `ch > FONT_CHARS`, possibly off by one.
