typedef unsigned char   undefined;

typedef unsigned char    bool;
typedef unsigned char    byte;
typedef unsigned long    dword;
typedef unsigned long    qword;
typedef char    sbyte;
typedef unsigned char    uchar;
typedef unsigned int    uint;
typedef unsigned long    uint16;
typedef unsigned long    ulong;
typedef unsigned long    ulonglong;
typedef unsigned char    undefined1;
typedef unsigned int    undefined2;
typedef unsigned long    undefined4;
typedef unsigned short    ushort;
typedef unsigned int    word;
typedef struct ui_menu_t ui_menu_t, *Pui_menu_t;

typedef struct far_t far_t, *Pfar_t;

typedef uint uint16_t;

struct far_t {
    uint16_t ofs;
    uint16_t seg;
};

/* The far pointer held in far_t `v`, as an lvalue of type `T far *` (the original declared
   these globals as plain far pointers). */
#define FAR_T_AS(T, v) (*(T far * far *)&(v))

struct ui_menu_t {
    struct far_t title; /* dialog title entry */
    struct far_t items[3]; /* selectable menu entries */
};

typedef struct entity_t entity_t, *Pentity_t;

typedef struct agnt_t agnt_t, *Pagnt_t;

typedef uchar uint8_t;

typedef struct agntG_t agntG_t, *PagntG_t;

typedef struct spr_t spr_t, *Pspr_t;

typedef struct anm_t anm_t, *Panm_t;

typedef char int8_t;

typedef int int16_t;

struct agntG_t { /* generic agent data, which can be shared by several agents */
    byte ai; /* 0 = player controlled, 1 = computer */
    byte type;
    uint8_t nanims; /* number of animation definitions in anms */
    struct spr_t far *sprs[6]; /* sprite stash handles */
    sbyte extents[3][3]; /* three (left,right,height) triples, one per draw path */
    char far *name;
    struct anm_t far *anms; /* animation definitions */
    short sprfls[6]; /* sprite file ids */
    uint8_t dmgDice; /* number of damage dice rolled */
    uint8_t dmgSides; /* sides per die, passed to randBelow */
    byte dmgBonus; /* GUESS: byte between dmgSides (+0x39) and strength (+0x3b). The manual states Strength drives damage (manual.txt:382) and damage is dice+sides, so a bonus byte at this position is the natural inference. No code reads or writes it. */
    byte strength; /* base strength for this generic agent, copied into each instance */
    word flags; /* only ever masked */
    word flags2; /* 16-bit flag word: every access is a mask test, e.g. 6a8f:1cf3 TEST word ptr ES:[BX+0x3e],0x40 and 8699:0c44 TEST ...,0x200. */
    word flags3; /* 16-bit flag word: 6a8f:1dba TEST word ptr ES:[BX+0x40],0x100; 8699:0939 TEST ...,0x2000. */
    byte rank; /* rank level compared against agnt_3b1d_1bc1()'s ladder */
    char shortName[13]; /* Byte array at +0x43.  The original's own symbols place shortName[3] at
                           195d:271c and shortName[4] at 195d:271d, and code reads it as a small
                           0..6 code, not as text: 4207:25dd loads es=0x60, offset gindex*0x95 +
                           0x271c, then `if (al == 0xff) al = 0; switch (al - 1) case 0..5` picks a
                           width/height pair, and ovc15_sprite uses `shortName[3] * 0x94 + level*4`
                           as an animation-set index.  So the field is really an animation-set
                           selector that the original's debug info happened to name shortName. */
    byte hitSound; /* Hit/damage sound selector: 6a8f:1c74 compares it with 0, 0x15 and 3 and otherwise calls play_sfx(value,0) when the agent takes damage, with play_sfx values 0x3d/0x3e, 21/71 and 0x14/0x15 for the special cases. */
    uint8_t actSound; /* action sound id; 0xff = use default (4) */
    int8_t yOffset;
    uint8_t levelLimit; /* level cap: 4/8/0xc, 0xff = none; compared with entity level */
    short prtfls[6]; /* portrait file ids */
    struct far_t prts[6]; /* portrait stash handles */
    struct far_t prtpals[6]; /* portrait palettes */
    char far *wpn_name;
    uint8_t wpnAmmo; /* +0x94: last byte of the class record (0x14 in the live records).  Despite the name, ovc22_spawnForLeaders uses it as the spawn roll: a leader spawns a squad when randBelow(wpnAmmo) < its stats[5]. */
};

struct spr_t { /* one sprite set (0xb0 bytes), indexed by animation id (anm_t.frmid) */
    struct anm_t far *anms[22]; /* the animation definition of each id, 0 if unused */
    struct frm_t far *frames[22]; /* each id's frame chain; stash handles once stored */
};

struct agnt_t {
    int16_t x; /* map x (signed: compared with jl/jg, clamped at 0) */
    int16_t y; /* map y (signed) */
    uint16_t targetX; /* requested target x (word: +4/+5) */
    uint16_t targetY; /* requested target y */
    uint16_t destX; /* destination x, 0 when the target is the current square */
    uint16_t destY; /* destination y, 0 when the target is the current square */
    uint8_t target; /* index of another agent record, 0xff = none */
    uint8_t gindex; /* index of the generic agent record (stride 0x95) */
    uint8_t animFrame; /* animation frame cursor, 0xff = none */
    uint8_t level; /* agent level, compared with per-kind thresholds and used as table[level*4] */
    uint8_t health; /* hit points, initialised to 100 and per type */
    uint8_t animVariant;
    uint8_t frameIndex; /* index into the frame table pointed to by agnt_t+0x13 */
    struct far_t far *frames; /* CONCAT22(*(u16*)(i*0x34+0x15), *(u16*)(i*0x34+0x13)) is indexed by a frame id ((int)p + id*4) */
    struct entity_t far *entity; /* far pointer to this agent's entity record */
    uint16_t owner; /* index of the entity that owns this agent */
    struct agntG_t far *gdata; /* far pointer to this agent's generic record */
    uint8_t strength; /* per-agent combat strength, summed per faction by attact_3f0b_28eb */
    uint8_t strengthMax; /* upper bound applied to strength */
    uint8_t timer; /* countdown: reset to 5 or 10, decremented per tick */
    uint8_t combatState;
    uint8_t moveState;
    uint16_t screenX; /* agent screen x, read into CrossBlitX */
    uint16_t screenY; /* agent screen y, read into CrossBlitY */
    uint8_t teamCode; /* GUESS: byte between screenY and flags, read only as ==2 in the BothFactions branch of ovc49_agentIsActive; no writer exists. Inferred as a team/side code because the only test compares it with 2. Zero assignments; all five live agents read 0. */
    uint16_t flags; /* bit flags */
    uint8_t visited; /* set while a search pass has already examined this agent */
    uint8_t variant; /* 0/1 selector into a 0x21-stride record table */
    uint8_t faction; /* compared between records; cells of the same faction are skipped */
    uint16_t state; /* small state: 0, 0xc or 0xd selected by flags 0x80/0x100 */
    uint16_t flags32; /* 16-bit flags; bit 0x800 set by the construction switch */
};

struct entity_t {
    struct agnt_t base; /* the agent record */
    uint16_t tick; /* last GameTick this entity was updated (word at 0x34) */
    byte dir; /* sprite direction, reduced mod 6 */
};

struct anm_t { /* sprite animation definition */
    uint8_t frmid;
    int16_t sx;
    int16_t sy;
    int16_t ex;
    int16_t ey;
    uint8_t fw;
    uint8_t fh;
    int16_t x;
    int16_t y;
    int16_t maxDx; /* max per-frame x delta (clamp bound) */
    int16_t maxDy; /* max per-frame y delta (clamp bound) */
    int16_t missileDx; /* Read by ovc27_textCastsSpell (5ded:0a05) as the horizontal offset added to/subtracted from agnt->screenX when a bolt/spell is spawned (sign follows level/facing), and by ovc27_drawAimSprite (5ded:0cc2) to place and advance that projectile. Nonzero only for the missile-using types read live: fighter 16, cleric 22, archer 16, evil fighter 16, manscorpion 12, evil cleric 22, vampire 18. */
    int16_t missileDy; /* Read by the same two functions. textCastsSpell does destY = (char)anm[0x15] + (char)screenY, so it is the signed vertical offset of the projectile spawn; live values are all negative (-9..-15), i.e. above the unit. */
    int16_t halfWidth; /* Horizontal half-extent. video_findAgentAt (13aa:005b) tests screenX -/+ anm[0x17] to decide whether the mouse point picks an agent, and ovc15_ownsFullRow (4207:1d87) tests agnt->x -/+ anm[0x17] when checking which map cells the unit occupies. Live values scale with creature size: 5 for humans/elves/dwarves, 8-10 for large beasts (ant, toad, wolf, griffon, scorpion), 0 for dragons/giant. */
    uint8_t eventFrame;
    uint8_t startFrame;
    uint8_t nframes;
    uint8_t flags;
    byte sfxId;
};

typedef struct bld_inst_t bld_inst_t, *Pbld_inst_t;

struct bld_inst_t {
    short ofs; /* offset half of the instance's graphics far pointer */
    short seg; /* segment half of the instance's graphics far pointer */
    byte data[8]; /* remaining record bytes */
};

typedef struct char_sheet_t char_sheet_t, *Pchar_sheet_t;

struct char_sheet_t {
    char nameText[40]; /* 40-byte name buffer at the front of the sheet. ovc30_createLeader zeroes the whole 0xae record with _fmemset(sheet,0,0xae) and then calls strcpy(sheet, classRecord->name) (1000:2d31) with the far string taken from ES:[gindex*0x95 + 0x26fa/0x26fc], so this field is the sheet name string. */
    byte statMask;
    byte stats[6];
    byte cls;
    byte charLevel; /* experience level: expThresholds[cls][charLevel - 1]; demi-humans stop at 12/10/8 */
    byte hp[2]; /* hit points: bytes 0x31 and 0x32 both initialised from the hit-dice roll (current and maximum) */
    byte alignment;
    byte gender;
    long experience; /* experience points (chargen: the threshold of the starting level) */
    uint16_t x; /* map x (word at 0x39) */
    uint16_t y; /* map y (word at 0x3b) */
    byte active;
    byte classStr;
    uint8_t faction; /* Party/faction id of the leader, copied from the class record byte at +0x1f when the sheet is built (ovc30_createLeader: excluded = GMenuStrings[gindex*0x95 + 0x1f]). It is the value the enemy tests compare: ovc25_runLeaderAi treats an entity as an enemy when GMenuStrings[entity.gindex*0x95 + 0x1f] != sheet->faction, and bldrec_linksFlag20InDir builds the per-side mask with 0x1000 << (sheet->faction & 0x1f).  Formerly named "excluded" after the temporary array a menu path builds from it; the readers show it is the side id, not an exclusion marker. */
    uint8_t spyReports; /* Nonzero enables the per-leader spy/intel report pass. ovc30_createLeader writes it as 1 (619c:0577 MOV byte ptr ES:[BX+0x40],0x1) and the two other leader-sheet builders store 1 at +0x40 as well. ovc25_runLeaderAi tests it at 5b66:0b5a (CMP byte ptr ES:[BX+0x40],0), computes the nearest other-faction leader at +0x49 and emits "Spies report %s heading towards stronghold."; ovc25_intelAttackingNotice requires it at 5b66:1991 (MOV AL,ES:[BX+0x40]; OR AX,AX; JNZ) before emitting "Intelligence reports %s attacking."; bldrec_updateCursorColumns skips leaders with +0x40 == 0 at 5087:... (CMP byte ptr ES:[BX+0x40],0). save.003 stores 1 in this byte for its leader records. */
    uint16_t unitsNear; /* Count of this leader's own units within the spy-report radius: cleared at the start of a report pass and incremented once per entity whose party byte equals the leader index and whose hex distance is under 10 (|dx|/2 + |dy| < 10). */
    uint16_t enemiesNear; /* Count of enemy units within the same radius: incremented for entities whose class-record faction byte differs from this leader's faction when the hex distance is under 10. */
    uint16_t unitCount; /* Total number of units belonging to this leader: incremented for every entity whose party byte equals the leader index, regardless of distance. ovc22_allowedUnitCount divides it by 10 and ovc22_spawnForLeaders compares it with 25/50 (computer) or 35/75 (human) to throttle squad spawning. */
    uint16_t unitsOnTile; /* Count of this leader's units standing on the leader's own tile: incremented when the entity x and y equal the leader x and y. */
    uint8_t nearestEnemyLeader; /* Index of the nearest leader of a different faction, 0xff when none. Computed only when spyReports is nonzero; the loop runs over GLeaderSheets and requires leader[j].faction != leader[i].faction, keeping the smallest hex distance. */
    uint8_t reportState; /* Last spy/intel notice state: 0/1/2 are written at the end of the three notice branches, and the checks are "!= 2" before repeating "Spies report ..." and "!= 0" in ovc25_spreadUnits to suppress a second report for the same entity. */
    uint16_t nearestEnemy; /* Index of the nearest enemy entity (0xffff when none), stored from the report pass and tested with "== -1" before computing distances to it. */
    uint16_t population; /* unsigned: every reader compares it with jb/ja and shr */
    uint16_t foodProd; /* unsigned, like population */
    byte charIndex;
    uint8_t level;
    uint8_t levelLimit; /* max level from 4/8/0xc; 0xff = none (see OVC22_5087_056e) */
    short income;
    long gold;
    byte strongholdKind; /* 0x5a: stronghold kind stored by placeStronghold (1 for the main stronghold, else its `kind` argument, which ovc21 passes as 1); ovc30 clears it */
    uint16_t housing; /* unsigned, like population */
    byte flags5d;
    uint16_t attackCooldown; /* 0x5e: turns before the next "is attacking" warning for this leader: set to 25 by ovc25_attackingNotice/ovc25_intelAttackingNotice, counted down by ovc25_tickCountdown (reset to 10 while flags5d bit 0 is set). */
    long foodStored;
    uint16_t dirBudgetIn[3]; /* Three input words of the per-turn direction budget.  Written together by the ring-of-protection recompute (5087:132b store from [BP-0x28], 1346 from [BP-0x26], 1361 from [BP-0x24]); upd_updateUnits partitions them into dirBudget. */
    uint16_t dirBudget[3]; /* Per-turn inner-direction budget.  upd_updateUnits clears 6 bytes here (5087:2a9c) and assigns the three dirBudgetIn words; ovc22_assignBuildBudget then loops over the three entries and, for an entity whose computed value is below the entry index, decrements the entry and sets dir = dir - dir%6 + ovc22_wrapDirection(index), i.e. the inner (6-way) direction. */
    uint16_t ringBudgetIn[3]; /* Three input words of the per-turn ring budget, written from local_32[1..3] at 5087:1619-1623 (the accumulated per-building-type totals).  upd_updateUnits partitions them into ringBudget. */
    uint16_t ringBudget[4]; /* Per-turn outer-ring budget.  upd_updateUnits clears 6 bytes and fills the entries from ringBudgetIn; ovc22_assignBuildBudget4 loops over four entries and, when it consumes one, rewrites dir to dir%6 + ovc22_wrapDirection(group+1)*6, i.e. it picks the ring (the dir/6 term) rather than the inner direction. */
    long foodStorage;
    uint16_t reserved_82; /* Two-byte scratch: the ring-of-protection recompute stores 0 at 5087:... and the word from [BP-0x38] at 5087:122b (MOV word ptr ES:[BX+0x82],AX).  No instruction reads it and no table points at it. */
    byte popularity;
    byte buildType[1]; /* Building type this party's leader is placing: bldng_textBuildingNowSelect stores the value picked from the "Select type of building." list here, and callers index the bldtp_t table at 195d:010e with it (stride 0x27). */
    byte titleIndex; /* GUESS: byte at +0x86, read only by title code (manage_playerTitle 4d05:03d0/03db, manage_drawStatPanel 4d05:0c24/0c4c) and compared with 0 and 8; manage_playerTitle uses it to choose between the GPlayerTitles and GStatsLabels tables. Renamed from a second field called level, which duplicated +0x52 and does not compile.\n */
    short rank;
    byte partySlot;
    long vaultStorage;
    uint16_t squadBonus[3]; /* 0x8e..0x93: per resource level 1..3, extra units a squad of this leader may still be granted beyond squadLimit.  upd_updateUnits refills it from tail94 at the start of each entity scan pass (memcpy of only 3 bytes, as in the original) and spends one entry per unit kept above the limit; ovc22_recruitIntoSquad adds the highest non-empty level to the limit. */
    uint16_t tail94; /* GUESS: 0x94.  5087:112a stores a word from [bp-0xa] here as the last act of ovc22_recomputePartyStats; the value is accumulated earlier in the same routine and nothing else in the tree reads 0x94, and audit/symbols.tsv has no name for the address, so the address is the name. */
    uint16_t tail96; /* GUESS: 0x96, same pattern - stored from [bp-8] at 5087:1146, no other reader. */
    uint16_t tail98; /* GUESS: 0x98, same pattern - stored from [bp-6] at 5087:1162.  Note the image also indexes a byte array from 0x99 (`mov al,es:[bx+0x99]` with bx = sheet + bldtp_t+0x131 at 5087:0baa/0be7), i.e. element 0 of that array shares the high byte of this word; C cannot express the overlap, so the array is reached through a byte pointer in the routine. */
    byte buildBonusSlots[3]; /* 0x9a..0x9c: how many construction records of the party may take build bonus 1/2/3 (kind bits 4/8/0x10); see bldrec_applyBuildBonus.  The array the image indexes from 0x99 by bldtp_t.resource overlaps it. */
    byte pad_9d[3]; /* 0x9d..0x9f */
    short maxTrade;
    short foodSold;
    /* 0xa4..0xad: per-leader counters and two per-building-type byte arrays, all GUESS: named
       because ovc22_recomputePartyStats is their only recoverder writer/reader and no audit symbol names
       them.  Each comment is the image site that establishes the type. */
    byte squadLimit; /* 0xa4: most units one of this leader's squads may hold; computed by ovc22_allowedUnitCount (2 + unitCount/10, +2 when well fed, max 10). */
    byte tailA5; /* GUESS: 0xa5.  Byte counter: cleared at 5087:079c, `inc byte` at 5087:0af7 (switch type 21). */
    byte tailA6; /* GUESS: 0xa6.  Byte counter: cleared at 5087:0782, `inc byte` at 5087:0b13 (switch type 17). */
    byte tailA7; /* GUESS: 0xa7.  Not touched; padding by position. */
    byte spawnSiteCount; /* 0xa8: number of this leader's buildings of unitType 18 (counted by ovc22_recomputePartyStats); ovc22_spawnLeaderUnit picks one of them as the spawn point. */
    byte tailA9; /* GUESS: 0xa9.  Base of a per-building-type byte array: `inc byte es:[bx+0xa9]` with bx = sheet + bldtp_t+0x131 at 5087:0c3b, and the scalar view (`cmp byte es:[bx+0xa9],0x64`, `mov byte ...,0x64`) at 5087:0ab8/0ad7 is element 0 of that same array, so the array is `&tailA9`. */
    byte tailAA[3]; /* GUESS: 0xaa..0xac.  Three-element per-resource byte array: 5087:1050/106e read and write `es:[bx+di+0xaa]` for di = 2,1,0.  The routine then folds it into one clamped byte: walking di = 2..0 it demotes an entry to the spare level count when it exceeds it (5087:103c-1098), accumulates `sum += tailAA[di] * (di+1) * 3` (5087:10a6-10d3), and stores `min(sum,0x32)` into tailAA[0] (5087:10d5-110e). */
    byte tailAD; /* GUESS: 0xad.  Byte counter: cleared at 5087:06bc, `inc byte` at 5087:0c02, read at 5087:102f as the starting spare-level count. */
};

typedef struct unit_t unit_t, *Punit_t;

struct unit_t {
    byte bldType; /* index into BuildingTypes, stride 0x27 */
    byte level; /* level/count; compared < 8 */
    byte unitType; /* unit/sprite type */
    byte flags; /* bit flags */
    short x; /* map x */
    short y; /* map y */
    byte timer; /* state timer */
};

typedef struct DW DW, *PDW;

struct DW {
    uint16_t lo;
    uint16_t hi;
};

typedef struct str_t str_t, *Pstr_t;

struct str_t {
    char *ptr;
    uint16_t seg;
};

typedef struct cfax_t cfax_t, *Pcfax_t;

struct cfax_t {
    uint16_t value;
    uint8_t flag;
};

typedef struct LH LH, *PLH;

struct LH {
    uint8_t lo;
    uint8_t hi;
};

typedef struct frm_t frm_t, *Pfrm_t;

typedef ulong uint32_t;

struct frm_t { /* animation frame */
    int8_t type4; /* always 4 */
    struct frm_t far *next; /* next frm_t or 0 */
    uint8_t ow;
    int8_t type2; /* always 2 */
    int16_t x;
    int16_t y;
    int8_t type1; /* always 1 */
    uint32_t sz;
    uint16_t w;
    uint16_t h;
};

typedef struct stg_t stg_t, *Pstg_t;

/* A stash graphic: `h` rows of `w` pixels, each row run-length encoded (rle_line format).
   A resource record (cte_t) that has not been loaded yet has type 0 in the same place. */
struct stg_t {
    uint8_t type;       /* +0 STG_RLE */
    uint32_t sz;        /* +1 bytes of row data */
    uint16_t w;         /* +5 */
    uint16_t h;         /* +7 */
    uint8_t data[1];    /* +9 the rows */
};

/* A stash graphic with a hot spot (type STG_RLE_ORIGIN): drawn with pixel (ox, oy) at the
   given position. */
typedef struct stgo_t {
    uint8_t type;       /* +0 STG_RLE_ORIGIN */
    int16_t ox;         /* +1 */
    int16_t oy;         /* +3 */
    struct stg_t img;   /* +5 */
} stgo_t;

#define STG_UNLOADED    0
#define STG_RLE         1
#define STG_RLE_ORIGIN  2

typedef struct bldtp_t bldtp_t, *Pbldtp_t;

struct bldtp_t { /* building type */
    char far *name;
    char far *description;
    char far *action;
    uint8_t kind;
    uint8_t size;
    uint8_t minBuildTime;
    uint8_t buildTime;
    byte flags;
    sbyte type;
    sbyte expinc;
    word flags2;
    short income;
    word cost;
    byte housing;
    uint8_t production;
    uint8_t output;
    word storage;
    uint16_t halfWidth; /* word at 0x1e: terrain-scaled span used as x +- halfWidth*2 when drawing */
    word sight;
    byte durability;
    uint8_t resource;
    byte sfxType; /* bldrec_updateCursorColumns reads bldtp_t+0x24 into CurSfxType3 (a named global compared with 0x76/0x70) and special-cases the value 0x86 when level > 5 */
    uint8_t unitType;
    uint8_t flags3;
};

typedef struct unk01_t unk01_t, *Punk01_t;

struct unk01_t {
    uint8_t type;
    uint8_t hasLevels; /* the structure is built in levels 1..3 (property report columns) */
    char far *name;
};

typedef struct grec_t grec_t, *Pgrec_t;

struct grec_t {
    word buildTimer; /* Compared with 20000 and reset to 3 (bldrec_placeBuilding). */
    word x; /* Left column of the record's span. */
    word y; /* Row of the record (compared with GfxRndSeed2). */
    byte frameCount; /* Upper bound for frame: draw_advanceRecordFrames advances while frame + 1 < frameCount. */
    byte width; /* Span width: x0 <= x <= x0+width-1. */
    byte bldType; /* Building type under construction (index into BuildingTypes). */
    byte party; /* Party sheet index (*(undefined4 *)(party*4)). */
    byte reserved0a; /* No reader or writer in the recovered code. */
    byte countdown; /* Decremented by bldrec_tickRecordsAt. */
    byte countdownStart; /* Initial countdown (build work after the party bonus, at least 1); copied to countdown when the record is created. */
    byte kind; /* Tested with & 3; 1 is a construction record. */
    byte state; /* 0/1/2 state byte: bldrec_tickRecordsAt sets 1 when countdown reaches zero, draw_advanceRecordFrames sets 2 after the last frame. */
    word tick; /* Assigned GameTick by bldrec_tickRecordsAt. */
    byte frame; /* Animation frame, incremented by draw_advanceRecordFrames while it stays below frameCount. */
};

typedef struct spell_t spell_t, *Pspell_t;

struct spell_t { /* a battle spell (0x21 bytes), Spells[] in far segment 222b (ovc27) */
    char far *name;
    char far *preposition; /* "towards" or "on", between the spell and the target's name */
    uint8_t casterKind; /* 0: AgntGs flags 0x2 casters, 1: flags 0x1, 2: flags 0x800 */
    uint8_t minLevel; /* index into the caster kind's table of minimum levels */
    uint8_t sfx; /* sound of the casting; '9' = 0x39 or 0x3a at random */
    uint8_t missileAnim; /* 0: no missile flies, the effect starts at once */
    uint8_t plainTargetOnly; /* the target must have animVariant 0 */
    uint8_t chance; /* percent chance that it may be cast (100 = always) */
    uint8_t maxTargetLevel; /* the target's unit level must be below this */
    uint16_t excludeFlags; /* target agnt_t.flags that rule the spell out */
    uint16_t requireFlags; /* ... of which one is needed (0 = none) */
    uint8_t excludeStatus; /* target entity status (+0x14) bits that rule it out */
    uint8_t requireStatus;
    uint16_t excludeGFlags; /* target agntG_t.flags */
    uint16_t requireGFlags;
    uint16_t excludeGFlags2; /* target agntG_t.flags2 */
    uint16_t requireGFlags2;
    uint16_t excludeGFlags3; /* target agntG_t.flags3 */
    uint16_t requireGFlags3;
};

typedef struct squarerec_t squarerec_t, *Psquarerec_t;

struct squarerec_t { /* per-square orders of the five party slots (0x13 bytes) */
    word x; /* Square x, compared with the requested x in attact_lookupSquareRecord / unit_setSquareTriangle. */
    word y; /* Square y, compared with the requested y in the same readers. */
    sbyte cursorX[5]; /* per party slot: x of the slot's cursor in the square view (default 0x1c) */
    sbyte cursorY[5]; /* per party slot: y of the slot's cursor in the square view (default 0x0e) */
    uint8_t count[5]; /* per party slot: number of units ordered to this square */
};

typedef struct cte_t cte_t, *Pcte_t;

/* A STRONG.DAT resource record (0x15 bytes).  Records that are backed by the data file sit on
   an LRU list (StshCacheHead = most recently used, StshCacheTail = least) while their bytes are
   cached in `data`.  A record with `inlined` set is not file-backed; it is the start of a chain
   linked through `u.link`. */
struct cte_t {
    uint8_t inlined;                 /* +0x00 */
    union {
        long ofs;                    /* +0x01 offset in STRONG.DAT */
        struct cte_t far *link;      /* +0x01 next entry of an inlined chain */
    } u;
    long sz;                         /* +0x05 */
    struct cte_t far *prev;          /* +0x09 toward the most recently used */
    struct cte_t far *next;          /* +0x0D toward the least recently used */
    void far *data;                  /* +0x11 cached bytes, or NULL */
};

typedef enum lbm_type_t {
    LBM_PBM=0,
    LBM_ILBM=1
} lbm_type_t;

typedef struct voc_t voc_t, *Pvoc_t;

struct voc_t {
    uint8_t id[20];
    uint16_t data_ofs;
    uint16_t version;
    uint16_t validation;
    uint8_t blkid;
    uint8_t blksz[3];
    uint8_t freq;
    uint8_t codec;
};

typedef struct stg_tmp_t stg_tmp_t, *Pstg_tmp_t;

struct stg_tmp_t {
    uint8_t cmap[768];
    struct far_t aptr;
    struct far_t bptr;
};

/* A proportional font built by stshProcessFont from an LBM sheet: glyphs for the 96
   characters 0x20..0x7f, each `height` rows of widths[c] bytes, packed one after another. */
#define FONT_CHARS 96
typedef struct font_t font_t;

struct font_t {
    uint8_t height;                  /* +0x000 rows of every glyph */
    uint16_t ofs[FONT_CHARS];        /* +0x001 offset of each glyph in data[] */
    uint8_t widths[FONT_CHARS];      /* +0x0C1 width of each glyph */
    uint8_t data[1];                 /* +0x121 the glyph pixels */
};

typedef struct lbm_bmhd_t lbm_bmhd_t, *Plbm_bmhd_t;

struct lbm_bmhd_t {
    uint16_t w;
    uint16_t h;
    int16_t x;
    int16_t y;
    uint8_t nplanes;
    uint8_t mask;
    uint8_t enc;
    uint8_t cmapFlags;
    uint16_t colorKey;
    uint8_t xAspect;
    uint8_t yAspect;
    uint16_t pageWidth;
    uint16_t pageHeight;
};

typedef struct bios_key_t bios_key_t, *Pbios_key_t;

struct bios_key_t {
    uint8_t ascii;
    uint8_t scancode;
};

typedef struct dos_open_t dos_open_t, *Pdos_open_t;

struct dos_open_t {
    uint16_t handle;
    uint8_t error;
};

typedef struct dosver_t dosver_t, *Pdosver_t;

struct dosver_t {
    uint8_t major;
    uint8_t minor;
};

typedef struct dos_read_t dos_read_t, *Pdos_read_t;

struct dos_read_t {
    uint16_t readed;
    uint8_t error;
};

typedef struct dos_psp_t dos_psp_t, *Pdos_psp_t;

struct dos_psp_t {
    uint16_t cpm_call0;
    uint16_t himem;
    uint8_t unused1;
    uint8_t cpm_call5[5];
    struct far_t termhndlr;
    struct far_t breakhndlr;
    struct far_t crithndlr;
    uint16_t parent_psp;
    uint8_t jft[20];
    uint16_t envseg;
    struct far_t int21_ss_sp;
    uint16_t jft_size;
    struct far_t jft_pointer;
    struct far_t previous_psp;
    uint8_t call_int21[3];
    uint8_t unused2;
    uint8_t dosver[2];
    uint16_t win3x_pdb_next_psp;
    uint16_t win3x_pdb_partition;
    uint16_t win3x_pdb_next_pdb;
    uint8_t win3x_winoldapp;
    uint8_t unused3[3];
    uint16_t win3x_pdb_entry_stack;
    uint8_t unused4[2];
    uint8_t unix_call50[3];
    uint8_t unused5[2];
    uint8_t efcb1[7];
    uint8_t fcb1[16];
    uint8_t fcb2[16];
    uint8_t extra[4];
    uint8_t cmdlen;
    uint8_t cmdline[127];
};

typedef struct dos_setfileposrslt_t dos_setfileposrslt_t, *Pdos_setfileposrslt_t;

typedef long int32_t;

struct dos_setfileposrslt_t {
    int32_t position;
    uint8_t error;
};

typedef struct bofh_t bofh_t, *Pbofh_t;

struct bofh_t {
    uint16_t id0;
    uint16_t id1;
    uint32_t size;
    uint32_t stofs;
    int32_t nsegs;
};

typedef struct boseg_t boseg_t, *Pboseg_t;

struct boseg_t {
    uint16_t seg;
    uint16_t maxoff;
    uint16_t flags;
    uint16_t minoff;
};

typedef struct boinit_t boinit_t, *Pboinit_t;

struct boinit_t {
    uint8_t calltype;
    uint8_t priority;
    struct far_t addr;
};

typedef struct bosh_t bosh_t, *Pbosh_t;

struct bosh_t {
    uint16_t code;
    uint16_t saveret;
    int32_t fileofs;
    uint16_t codesz;
    uint16_t fixupsz;
    uint16_t jmpcnt;
    uint16_t link;
    uint16_t bufseg;
    uint16_t retrycnt;
    uint16_t next;
    uint16_t ems_page;
    uint16_t ems_ofs;
    uint8_t user[6];
};



typedef struct VIDEOREC VIDEOREC, *PVIDEOREC;

struct VIDEOREC {
    uint8_t windowx1;
    uint8_t windowy1;
    uint8_t windowx2;
    uint8_t windowy2;
    uint8_t attribute;
    uint8_t normattr;
    uint8_t currmode;
    uint8_t screenheight;
    uint8_t screenwidth;
    uint8_t graphicsmode;
    uint8_t snow;
    struct far_t displayptr;
};

typedef struct brect_t brect_t, *Pbrect_t;

struct brect_t {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
    uint16_t seg;
};

typedef uint16_t size_t;

/* Byte / word views of a field inside an agent record.  The original reads odd
   offsets such as +4/+5 (the halves of targetX) and +0x30/+0x31 (state), which
   struct member access alone cannot express. */
#define AGNT_FIELD(rec, field, k) \
    (*((uint8_t far *)((uint8_t far *)&(rec)->field + (k))))
#define AGNT_WORD(rec, field, k) \
    (*((uint16_t far *)((uint8_t far *)&(rec)->field + (k))))

/* Byte / word views of a field inside a building-type record (same trick as
   AGNT_FIELD: the export produced odd offsets that member access cannot say). */
#define BLD_FIELD(rec, field, k) \
    (*((uint8_t far *)((uint8_t far *)&(rec)->field + (k))))
#define BLD_WORD(rec, field, k) \
    (*((uint16_t far *)((uint8_t far *)&(rec)->field + (k))))

/* Byte / word views of a field inside a game-record entry (same trick as
   AGNT_FIELD: the export produced odd offsets that member access cannot say). */
#define GREC_FIELD(rec, field, k) \
    (*((uint8_t *)((uint8_t *)&(rec)->field + (k))))
#define GREC_WORD(rec, field, k) \
    (*((uint16_t *)((uint8_t *)&(rec)->field + (k))))
