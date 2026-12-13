/*
 * ovc22_classes.c - leader classes, building output, the per-party economy recompute, the unit
 * update tick and the placement-site helpers.
 * original: 5087:0000 - 5087:576f (31 functions)
 */
#include "recovered.h"

/* Byte / word views of an entity record that the agnt_t layout does not name. */
#define ENT_STATUS(e)   AGNT_WORD(e, frames, 1)     /* +0x14: bit 1 = counted against a slot */
#define ENT_ENGAGED(e)  AGNT_FIELD(e, entity, 1)    /* +0x18: engaged in combat */
#define ENT_PARTY(e)    AGNT_FIELD(e, entity, 3)    /* +0x1a: owning leader, NO_PARTY if none */
#define ENT_EXP(e)      (*(long far *)&(e)->health) /* +0x10: experience */

/* expThresholds as one row of 37 level thresholds per class. */
#define EXP_BY_CLASS    ((uint32_t (far *)[37])expThresholds)

#define NO_PARTY        0xff
#define FIRST_BUILDING  0xf8        /* GUnits[] below this index are not buildings */

/* Classes (char_sheet_t.cls). */
#define CLS_DWARF       4
#define CLS_ELF         5
#define CLS_HALFLING    6
#define CLS_COUNT       7

/* The class names, lower case ("fighter" .. "halfling"), in GUnitDescriptions. */
#define SPAWN_ENTITY_LIMIT 540 /* below this entity count leaders spawn freely */
#define CLASS_NAME_BASE 14


/* 5087:0000 */

/* Whether a building can stand at (x, y): on the map, both cells (x,y) and (x,y+1) free of
   flags 1|2, and the ground under it level enough.  Sets placementStatus to the reason. */
bool ovc22_isSiteBuildable(int x, int y)
{
  int low;
  int a;
  int b;
  int high;

  if (x < 0 || y < 0 || x + 1 >= 0x94 || y + 1 >= 0x3c) {
    placementStatus = 2;
    return 0;
  }
  if ((GMapFlags[y][x] & 3) != 0 || (GMapFlags[y + 1][x] & 3) != 0) {
    placementStatus = 1;
    return 0;
  }
  a = GMapCells[y + 1][x];
  b = GMapCells[y + 1][x + 1];
  low = a;
  high = a;
  if (b < low) {
    low = b;
  }
  if (b > high) {
    high = b;
  }
  if (high - low < 9) {
    placementStatus = 3;
    return 1;
  }
  return 0;
}


/* 5087:0119 */

/* The class name of a leader ("fighter" .. "halfling"), or "monster". */
char far *ovc22_className(byte partyIndex)
{
  byte cls;

  cls = GLeaderSheets[partyIndex]->cls;
  if (cls >= CLS_COUNT) {
    return "monster";
  }
  return GUnitDescriptions[CLASS_NAME_BASE + cls];
}


/* 5087:015c */

/* Dwarves get only half of the output of buildings flagged 0x20. */
uint ovc22_applyDwarfPenalty(byte partyIndex, uint value)
{
  switch (GLeaderSheets[partyIndex]->cls) {
  case CLS_DWARF:
    return value >> 1;
  }
  return value;
}


/* 5087:018f */

/* Scales a value by the leader's rank: (rank+10)/10 below rank 10, doubled from rank 10; then
   halflings get 150%. */
uint ovc22_applyRankBonus(byte partyIndex, uint value)
{
  if ((uint)GLeaderSheets[partyIndex]->rank >= 10) {
    value = value << 1;
  } else if (GLeaderSheets[partyIndex]->rank != 0) {
    value = value * (GLeaderSheets[partyIndex]->rank + 10) / 10;
  }
  switch (GLeaderSheets[partyIndex]->cls) {
  case CLS_HALFLING:
    return value * 150 / 100;
  }
  return value;
}


/* 5087:0234 */

/* The food a building of type bldType at (x, y) produces for its leader this season. */
uint ovc22_buildingFoodOutput(byte bldType, byte partyIndex, int x, int y)
{
  uint food;

  if (BuildingTypes[bldType].unitType == 0x16) {
    return 0;
  }
  if (BuildingTypes[bldType].production == 0) {
    return 0;
  }
  food = 0;
  if (BuildingTypes[bldType].flags2 & 0x20) {
    food += ovc22_applyDwarfPenalty(partyIndex, BuildingTypes[bldType].production);
  } else if (BuildingTypes[bldType].flags2 & 0x80) {
    food += ovc22_applyRankBonus(partyIndex, BuildingTypes[bldType].production);
  } else {
    food += BuildingTypes[bldType].production;
  }
  if (food == 0) {
    return 0;
  }
  if (BuildingTypes[bldType].unitType == 0x19) {
    switch (GSeason) {
    case 0:
      if (GTimeLo < 0xf) {
        food >>= 2;
      } else {
        food >>= 1;
      }
      break;
    case 2:
      food += food >> 2;
      break;
    }
    return food;
  }
  if (BuildingTypes[bldType].flags2 & 0x80) {
    switch ((byte)constr_placementQuality(x, y)) {
    case 1:
      food = food * 2;
      break;
    case 2:
      food = food * 3 >> 1;
      break;
    case 3:
      food = food * 3 >> 2;
      break;
    case 4:
      food = food * 3 >> 3;
      break;
    }
  }
  if (GSeason == 1) {
    food += food >> 2;
  } else if (GSeason == 2) {
    food = food >>= 2;
  }
  return food;
}


/* 5087:0411 */

/* The income of a building of type bldType for its leader, adjusted for season and time. */
uint ovc22_seasonalIncome(byte bldType, byte partyIndex, int x, int y)
{
  uint income;
  int bonus;

  if (BuildingTypes[bldType].income == 0) {
    return 0;
  }
  income = 0;
  if (BuildingTypes[bldType].unitType == 0x19) {
    income += BuildingTypes[bldType].income;
    switch (GSeason) {
    case 0:
      if (GTimeLo < 0xf) {
        income >>= 2;
      } else {
        income >>= 1;
      }
      break;
    case 2:
      income += income >> 2;
      break;
    }
  } else if (BuildingTypes[bldType].flags2 & 0x20) {
    income += ovc22_applyDwarfPenalty(partyIndex, BuildingTypes[bldType].income);
  } else if (BuildingTypes[bldType].flags2 & 0x80) {
    bonus = ovc22_applyRankBonus(partyIndex, BuildingTypes[bldType].income);
    if (GSeason == 1) {
      bonus += bonus >> 2;
    } else if (GSeason == 2) {
      bonus = bonus >>= 2;
    }
    income += bonus;
  } else {
    income += BuildingTypes[bldType].income;
  }
  return income;
}


/* 5087:056e */

/* Recomputes a leader's economy from the buildings inside its territory: housing, food,
   income, storage, the direction/ring budgets, the level cap, the per-resource bonuses, the
   popularity rating and the squad limit.  Buildings counted get GUnits[].flags |= 3. */
void ovc22_recomputePartyStats(byte partyIndex)
{
#define SHEET GLeaderSheets[partyIndex]
  byte foodBonus;           /* class gets the food (type 0x0d) bonus */
  byte ringBonus;           /* class gets type 0x10 ring output instead of type 0x1d */
  byte gindex;
  uint extra[3];            /* per resource: +5 per type 14 building -> tail94..98 */
  uint partyMask;           /* this side's territory bit in GMapFlags */
  uint bitsA;
  uint bitsB;
  uint i;
  uint y;
  uint left;
  byte bldType;
  byte k;
  byte spare;
  uint population;
  uint food;
  uint housing;
  uint levelCap;
  uint dir[3];
  uint ring[3];
  long totalB;
  long totalA;
  uint unused82;
  uint resourceTotal;
  uint resCount[4];
  uint income;
  int sum;
  register int unit;
  register int lvl;

  if (partyIndex == NO_PARTY) {
    return;
  }
  population = 0;
  food = 0;
  income = 0;
  housing = 0;
  levelCap = 0;
  food = 10;
  _fmemset(dir, 0, 6);
  _fmemset(ring, 0, 6);
  _fmemset(SHEET->buildBonusSlots, 0, 3);
  _fmemset(extra, 0, 6);
  unused82 = 0;
  switch (Difficulty) {
  case 1:
    totalA = 4000;
    break;
  case 2:
    totalA = 3000;
    break;
  default:
    totalA = 2000;
    break;
  }
  totalB = 0;
  resourceTotal = 0;
  _fmemset(resCount, 0, 8);
  for (i = FIRST_BUILDING; i < GUnitCount; i++) {
    GUnits[i].flags &= ~2;
  }
  partyMask = 0x1000 << SHEET->faction;
  SHEET->tailAD = 0;
  _fmemset(SHEET->tailAA, 0, 3);
  if (SHEET->faction != 0) {
    SHEET->flags5d &= ~6;
  } else {
    SHEET->flags5d |= 4;
  }
  SHEET->flags5d &= ~8;
  SHEET->maxTrade = 0;
  SHEET->tailA6 = 0;
  SHEET->tailA5 = 0;
  SHEET->tailA9 = 0;
  gindex = SHEET->classStr;
  if (AgntGs[gindex].shortName[3] == 1) {
    ringBonus = 1;
  } else {
    ringBonus = 0;
  }
  if (AgntGs[gindex].shortName[3] == 0 || AgntGs[gindex].shortName[3] == 5) {
    foodBonus = 1;
  } else {
    foodBonus = 0;
  }
  SHEET->spawnSiteCount = 0;
  GCanPromote = 0;

  for (unit = FIRST_BUILDING; unit < GUnitCount; unit++) {
    if (GUnits[unit].unitType != partyIndex) {
      continue;
    }
    bldType = GUnits[unit].bldType;
    left = alignUp4(GUnits[unit].x);
    y = GUnits[unit].y;
    bitsA = 0;
    for (k = 0; k < 4; k++) {
      bitsA |= GMapFlags[y][left + k - 2] & 0x3000;
    }
    bitsB = 0;
    if ((BuildingTypes[bldType].flags & 3) == 1) {
      for (k = 0; k < 4; k++) {
        bitsB |= GMapFlags[y + 1][left + k - 2] & 0x3000;
      }
    }
    if ((partyMask & bitsA) == 0 && (partyMask & bitsB) == 0) {
      continue;
    }
    GUnits[unit].flags |= 3;
    switch (BuildingTypes[bldType].unitType) {
    case 23:
      if (SHEET->faction == 0) {
        GCanPromote = 1;
      }
      break;
    case 22:
      SHEET->maxTrade += BuildingTypes[bldType].production;
      break;
    case 18:
      SHEET->spawnSiteCount++;
      break;
    case 28:
      SHEET->tailA9 = SHEET->tailA9 + BuildingTypes[bldType].resource * 3;
      if (SHEET->tailA9 > 100) {
        SHEET->tailA9 = 100;
      }
      break;
    case 21:
      SHEET->tailA5++;
      break;
    case 17:
      SHEET->tailA6++;
      SHEET->flags5d |= 8;
      break;
    case 20:
      SHEET->flags5d &= ~4;
      break;
    case 14:
      extra[BuildingTypes[bldType].resource - 1] += 5;
      break;
    case 15:
      SHEET->buildBonusSlots[BuildingTypes[bldType].resource - 1] += 3;
      break;
    case 7:
      SHEET->tailAD++;
      break;
    case 26:
      SHEET->tailAA[BuildingTypes[bldType].resource - 1]++;
      break;
    }
    if (BuildingTypes[bldType].unitType == 0x13) {
      totalA += BuildingTypes[bldType].storage;
    } else {
      totalB += BuildingTypes[bldType].storage;
    }
    if (BuildingTypes[bldType].unitType == 0x1d) {
      if (!ringBonus) {
        ring[BuildingTypes[bldType].resource - 1] += BuildingTypes[bldType].output;
      }
    } else if (BuildingTypes[bldType].unitType == 0x10) {
      if (ringBonus != 0) {
        ring[BuildingTypes[bldType].resource - 1] += BuildingTypes[bldType].output;
      }
    } else if (BuildingTypes[bldType].output != 0) {
      if (BuildingTypes[bldType].unitType == 0x0d) {
        if (foodBonus != 0) {
          dir[BuildingTypes[bldType].resource - 1] += BuildingTypes[bldType].output;
        }
      } else {
        dir[BuildingTypes[bldType].resource - 1] += BuildingTypes[bldType].output;
      }
    }
    housing += BuildingTypes[bldType].housing;
    if (unit >= FIRST_BUILDING) {
      food += ovc22_buildingFoodOutput(bldType, partyIndex, GUnits[unit].x, GUnits[unit].y);
    }
    if (unit >= FIRST_BUILDING) {
      income = income + ovc22_seasonalIncome(bldType, partyIndex, GUnits[unit].x, GUnits[unit].y);
    }
    if (BuildingTypes[bldType].flags2 & 1) {
      if (SHEET->cls == 0xff || ((byte)BuildingTypes[bldType].type & (1 << SHEET->cls))) {
        if (BuildingTypes[bldType].resource <= 3) {
          resCount[BuildingTypes[bldType].resource]++;
        }
      }
    }
    if (BuildingTypes[bldType].flags2 & 0x200) {
      resourceTotal += BuildingTypes[bldType].resource;
    }
  }

  for (i = 0; i < EntityCount; i++) {
    if (ENT_PARTY(&Entities[i].base) == partyIndex) {
      population += Entities[i].base.animFrame;
    }
  }

  /* Keep at most tailAD entries in tailAA, highest index first, then fold them into one
     clamped rating in tailAA[0]. */
  spare = SHEET->tailAD;
  for (lvl = 2; lvl >= 0; lvl--) {
    if (SHEET->tailAA[lvl] > spare) {
      SHEET->tailAA[lvl] = spare;
      spare = 0;
    } else {
      spare -= SHEET->tailAA[lvl];
    }
  }
  sum = 0;
  for (lvl = 0; lvl <= 2; lvl++) {
    sum += SHEET->tailAA[lvl] * (lvl + 1) * 3;
  }
  if (sum >= 50) {
    SHEET->tailAA[0] = 50;
  } else {
    SHEET->tailAA[0] = sum;
  }
  SHEET->tail94 = extra[0];
  SHEET->tail96 = extra[1];
  SHEET->tail98 = extra[2];

  if (resCount[1] > 5) {
    levelCap = 5;
  } else {
    levelCap = resCount[1];
  }
  if (resCount[2] + levelCap > 10) {
    levelCap = 10;
  } else {
    levelCap += resCount[2];
  }
  levelCap += resCount[3];
  if (resCount[3] > 0) {
    SHEET->levelLimit = 0xff;
  } else if (resCount[2] > 0) {
    SHEET->levelLimit = 12;
  } else if (resCount[1] > 0) {
    SHEET->levelLimit = 8;
  } else {
    SHEET->levelLimit = 4;
  }
  SHEET->reserved_82 = unused82;
  if (totalB > 0xffffL) {
    SHEET->foodStorage = 0xffffL;
  } else {
    SHEET->foodStorage = totalB;
  }
  SHEET->housing = housing;
  SHEET->population = population;
  SHEET->foodProd = food;
  SHEET->income = income;
  SHEET->vaultStorage = totalA;
  SHEET->dirBudgetIn[0] = dir[0];
  SHEET->dirBudgetIn[1] = dir[1];
  SHEET->dirBudgetIn[2] = dir[2];
  SHEET->ringBudgetIn[0] = ring[0];
  SHEET->ringBudgetIn[1] = ring[1];
  SHEET->ringBudgetIn[2] = ring[2];
  SHEET->rank = resourceTotal;
  if (levelCap <= 0xff) {
    SHEET->level = levelCap;
  } else {
    SHEET->level = 0xff;
  }
  SHEET->popularity = ovc36_weightedRating(partyIndex);
  ovc22_allowedUnitCount(partyIndex);
#undef SHEET
}


/* 5087:1470 */

/* Recomputes and returns the most units one of the leader's squads may hold. */
byte ovc22_allowedUnitCount(byte partyIndex)
{
  byte limit;

  if (GLeaderSheets[partyIndex]->faction != 0) {
    limit = PlayerCount / 2 + 1;
  } else {
    limit = GLeaderSheets[partyIndex]->unitCount / 10 + 2;
    if ((uint)GLeaderSheets[partyIndex]->foodProd >=
        (uint)GLeaderSheets[partyIndex]->population * 3 / 2) {
      limit += 2;
    }
  }
  if (limit > 10) {
    limit = 10;
  }
  GLeaderSheets[partyIndex]->squadLimit = limit;
  return limit;
}


/* 5087:1532 */

/* Adds one unit to the squad of entity entityIndex if its leader's limits allow it. */
bool ovc22_recruitIntoSquad(int entityIndex)
{
  byte party;
  byte limit;
  byte level;

  party = ENT_PARTY(&Entities[entityIndex].base);
  if (party == NO_PARTY) {
    return 0;
  }
  if (AgntGs[Entities[entityIndex].base.gindex].flags3 & 0x800) {
    return 0;
  }
  limit = GLeaderSheets[party]->squadLimit;
  if (GLeaderSheets[party]->faction == 0 &&
      (uint)GLeaderSheets[party]->housing < (uint)GLeaderSheets[party]->population) {
    return 0;
  }
  for (level = 3; level >= 1; level--) {
    if (GLeaderSheets[party]->squadBonus[level - 1] != 0) {
      break;
    }
  }
  limit += level;
  if (Entities[entityIndex].base.animFrame < limit) {
    Entities[entityIndex].base.animFrame++;
    return 1;
  }
  return 0;
}


/* 5087:1674 */

/* Creates the construction records of building unit unitIndex (one per column of its size),
   unless a record already stands at its position or the type has flag 4.  *outFlag is set
   when the building is in view. */
void ovc22_createUnitRecords(int unitIndex, uint8_t far *outFlag, char partyIndex)
{
  uint i;
  byte bldType;

  for (i = 0; i < GRecordCount; i++) {
    if (GRecords[i].x == GUnits[unitIndex].x && GRecords[i].y == GUnits[unitIndex].y) {
      return;
    }
  }
  bldType = GUnits[unitIndex].bldType;
  if (BuildingTypes[bldType].flags2 & 4) {
    return;
  }
  if (ovc22_isOnScreenRow((byte)GUnits[unitIndex].x, (byte)GUnits[unitIndex].y)) {
    *outFlag = 1;
  }
  createConstructionRecordFar(0, GUnits[unitIndex].x, GUnits[unitIndex].y, outFlag, partyIndex);
  if (BuildingTypes[bldType].size < 2) {
    return;
  }
  createConstructionRecordFar(0, GUnits[unitIndex].x + 1, GUnits[unitIndex].y, outFlag,
                              partyIndex);
  if (BuildingTypes[bldType].size < 4) {
    return;
  }
  createConstructionRecordFar(0, GUnits[unitIndex].x + 2, GUnits[unitIndex].y, outFlag,
                              partyIndex);
  createConstructionRecordFar(0, GUnits[unitIndex].x + 3, GUnits[unitIndex].y, outFlag,
                              partyIndex);
}


/* 5087:18b6 */

/* The experience an entity gains per tick: the experience threshold of its leader's class at
   min(entity level, leader level + 1), stepped down to the nearest defined one, over 30. */
unsigned long ovc22_expPerTick(entity_t far *entity)
{
  uint party;
  uint level;
  byte cls;

  party = ENT_PARTY(&entity->base);
  level = GLeaderSheets[party]->level + 1;
  if (entity->base.level < level) {
    level = entity->base.level;
  }
  if (level >= 0x25) {
    level = 0x24;
  }
  cls = GLeaderSheets[party]->cls;
  if (cls == 0xff) {
    cls = 0;
  }
  while (EXP_BY_CLASS[cls][level] == 0 && level > 0) {
    level--;
  }
  return EXP_BY_CLASS[cls][level] / 30;
}


/* 5087:197d */

/* Wraps a direction step of -6..5 into 0..5. */
byte ovc22_wrapDirection(char dir)
{
  return dir < 0 ? dir + 6 : dir;
}


/* 5087:1991 */

/* Spends one entry of the leader's inner-direction budget on entity entityIndex. */
void ovc22_assignBuildBudget(int entityIndex)
{
  char minGroup;
  byte party;
  char group;

  if (ENT_PARTY(&Entities[entityIndex].base) == NO_PARTY) {
    return;
  }
  minGroup = agnt_compute8(&Entities[entityIndex]);
  party = ENT_PARTY(&Entities[entityIndex].base);
  for (group = 0; group <= 2; group++) {
    if (GLeaderSheets[party]->dirBudget[group] != 0 && group > minGroup) {
      GLeaderSheets[party]->dirBudget[group]--;
      Entities[entityIndex].dir = Entities[entityIndex].dir - Entities[entityIndex].dir % 6 +
                                  ovc22_wrapDirection(group);
      return;
    }
  }
}


/* 5087:1ac1 */

/* Spends one entry of the leader's outer-ring budget on entity entityIndex. */
void ovc22_assignBuildBudget4(int entityIndex)
{
  char minGroup;
  byte gindex;
  byte party;
  char group;
  char ring;

  if (ENT_PARTY(&Entities[entityIndex].base) == NO_PARTY) {
    return;
  }
  minGroup = agnt_compute10(&Entities[entityIndex]);
  party = ENT_PARTY(&Entities[entityIndex].base);
  for (group = 0; group <= 3; group++) {
    if (GLeaderSheets[party]->ringBudget[group] != 0 && group + 1 > minGroup) {
      ring = group;
      GLeaderSheets[party]->ringBudget[group]--;
      Entities[entityIndex].dir -= Entities[entityIndex].dir / 6 % 6 * 6;
      gindex = Entities[entityIndex].base.gindex;
      if (AgntGs[gindex].shortName[3] == 3 && ring >= 2) {
        ring = 1;
      }
      if (AgntGs[gindex].shortName[3] == 1 && ring >= 3) {
        ring = 2;
      }
      Entities[entityIndex].dir += ovc22_wrapDirection(ring + 1) * 6;
      return;
    }
  }
}


/* 5087:1ca4 */

/* Takes one of the leader's free slots for entity entityIndex (once). */
void ovc22_releasePartySlot(int entityIndex)
{
  byte party;

  if (ENT_PARTY(&Entities[entityIndex].base) == NO_PARTY) {
    return;
  }
  if (ENT_STATUS(&Entities[entityIndex].base) & 2) {
    return;
  }
  party = ENT_PARTY(&Entities[entityIndex].base);
  if (GLeaderSheets[party]->tailA7 != 0) {
    GLeaderSheets[party]->tailA7--;
    ENT_STATUS(&Entities[entityIndex].base) |= 2;
  }
}


/* 5087:1d4a */

/* value * (100 + percent) / 100. */
unsigned long ovc22_applyPercent(unsigned long value, uint percent)
{
  if (percent == 0) {
    return value;
  }
  return value * (percent + 100) / 100;
}


/* 5087:1d7d */

/* The periodic economy tick: recomputes every leader, decays unowned buildings, pays upkeep
   and wages, feeds (or starves) and houses the squads, refills the direction/ring budgets,
   moves gold between allied leaders, exhausts mines, and then lets up to 200 idle entities
   recruit or train.  Squads that starved to nothing are removed at the end. */
void upd_updateUnits(void)
{
#define SHEET GLeaderSheets[i]
  register int unit;
  register int j;
  byte weightRecruit;       /* attact_squareWeights' three per-slot chances */
  byte weightTrain;
  byte weightIdle;
  byte inView;              /* a building in view changed: flush the dirty rects */
  byte anyDied;             /* a squad starved to nothing */
  byte bldType;
  byte party;
  byte faction;
  byte starving;
  byte slot;
  byte roll;
  byte recruit;
  byte train;
  byte idle;
  byte gindex;
  byte leader;
  int i;
  int decayChance;
  int tax;
  uint deficit;
  uint take;
  uint amount;
  int rate;
  long transfer;
  int scanned;
  uint chance;
  uint y;
  uint left;
  int over;

  if (GameRunning) {
    return;
  }
  anyDied = 0;
  inView = 0;
  for (i = FIRST_BUILDING; i < GUnitCount; i++) {
    GUnits[i].flags &= ~3;
  }
  for (i = 0; i < GLeaderCount; i++) {
    if (SHEET->active) {
      ovc22_recomputePartyStats(i);
    }
  }

  /* Buildings outside every territory decay. */
  GGameState = 0x3e;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }
  for (unit = FIRST_BUILDING; unit < GUnitCount; unit++) {
    if (GUnits[unit].flags & 3) {
      continue;
    }
    party = GUnits[unit].unitType;
    if (party == NO_PARTY || GLeaderSheets[party]->faction == 0) {
      decayChance = 150;
    } else {
      decayChance = 1500;
    }
    if (GUnits[unit].level == 0) {
      continue;
    }
    if (randBelow(decayChance) >= 100 - BuildingTypes[GUnits[unit].bldType].durability) {
      continue;
    }
    bldType = GUnits[unit].bldType;
    GUnits[unit].level--;
    if ((BuildingTypes[bldType].flags2 & 4) == 0 &&
        (GUnits[unit].level == 0 || (BuildingTypes[bldType].flags2 & 0x200))) {
      ovc22_createUnitRecords(unit, &inView, GUnits[unit].unitType);
      continue;
    }
    if (FAR_T_AS(void, BldGfxRuin[bldType * 3 + 1]) != 0 ||
        BuildingTypes[bldType].flags == 0x10) {
      if (ovc22_isOnScreenRow2((byte)GUnits[unit].x, (byte)GUnits[unit].y)) {
        inView = 1;
      }
    }
  }

  GGameState = 0x43;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }
  for (i = 0; i < GLeaderCount; i++) {
    if (!SHEET->active) {
      continue;
    }
    SHEET->foodSold = 0;
    faction = SHEET->faction;
    if (faction == 0 && (uint)SHEET->foodProd < (uint)SHEET->population >> 1) {
      starving = 1;
    } else {
      starving = 0;
    }

    /* Upkeep: when broke, unpaid buildings of the human side decay. */
    if (SHEET->gold + SHEET->income < 0) {
      for (unit = FIRST_BUILDING; unit < GUnitCount; unit++) {
        bldType = GUnits[unit].bldType;
        if (GUnits[unit].unitType != i) {
          continue;
        }
        if (BuildingTypes[bldType].income >= 0) {
          continue;
        }
        if (SHEET->gold + BuildingTypes[bldType].income < 0) {
          if (faction != 0) {
            continue;
          }
          if (GUnits[unit].level == 0) {
            continue;
          }
          if (randBelow(100) < BuildingTypes[GUnits[unit].bldType].durability) {
            continue;
          }
          if (GUnits[unit].level != 0) {
            GUnits[unit].level--;
          }
          if ((BuildingTypes[bldType].flags2 & 4) == 0 &&
              (GUnits[unit].level == 0 || (BuildingTypes[bldType].flags2 & 0x200))) {
            ovc22_createUnitRecords(unit, &inView, i);
            continue;
          }
          if (FAR_T_AS(void, BldGfxRuin[bldType * 3 + 1]) != 0 ||
              BuildingTypes[bldType].flags == 0x10) {
            if (ovc22_isOnScreenRow2((byte)GUnits[unit].x, (byte)GUnits[unit].y)) {
              inView = 1;
            }
          }
        } else {
          SHEET->gold += BuildingTypes[bldType].income;
        }
      }
      SHEET->gold = 0;
    } else {
      if (faction == 0 && SHEET->income > 0) {
        tax = SHEET->income / 10;
      } else {
        tax = 0;
      }
      *(long far *)&GPopulationLo += tax;
      SHEET->gold += SHEET->income - tax;
    }

    /* Food: draw on the stores, buy, borrow from allies, then starve units. */
    if ((AgntGs[SHEET->classStr].flags & 0x100) == 0) {
      if ((uint)SHEET->foodProd < (uint)SHEET->population) {
        deficit = SHEET->population - SHEET->foodProd;
        if (SHEET->foodStored > 0) {
          if (deficit < SHEET->foodStored) {
            take = deficit;
          } else {
            take = SHEET->foodStored;
          }
          deficit -= take;
          SHEET->foodStored -= take;
        }
        if (deficit != 0) {
          amount = deficit;
          if ((uint)SHEET->maxTrade < amount) {
            amount = SHEET->maxTrade;
          }
          if (amount > SHEET->gold) {
            amount = SHEET->gold;
          }
          SHEET->gold -= amount;
          deficit -= amount;
          SHEET->foodSold = amount;
        }
        if (faction == 0) {
          for (j = 0; deficit != 0 && j < GLeaderCount; j++) {
            if (!GLeaderSheets[j]->active) {
              continue;
            }
            if (GLeaderSheets[j]->faction != 0) {
              continue;
            }
            if (GLeaderSheets[j]->foodStored == 0) {
              continue;
            }
            if (deficit < GLeaderSheets[j]->foodStored) {
              take = deficit;
            } else {
              take = GLeaderSheets[j]->foodStored;
            }
            deficit -= take;
            GLeaderSheets[j]->foodStored -= take;
          }
        }
        for (j = 0; j < EntityCount && deficit != 0; j++) {
          if (ENT_ENGAGED(&Entities[j].base)) {
            continue;
          }
          if (ENT_PARTY(&Entities[j].base) != i) {
            continue;
          }
          if (!starving && Entities[j].base.animFrame <= 1) {
            continue;
          }
          if (Entities[j].base.animFrame != 0) {
            if (DebugVerbose) {
              printf("kill 3\r");
            }
            Entities[j].base.animFrame--;
            if (Entities[j].base.animFrame == 0) {
              anyDied = 1;
            }
          }
          deficit--;
        }
      } else {
        SHEET->foodStored += (uint)(SHEET->foodProd - SHEET->population);
      }
    }

    /* Surplus food beyond the storage is sold, up to maxTrade. */
    if (SHEET->foodStored > SHEET->foodStorage) {
      if (SHEET->foodStored - SHEET->foodStorage > (uint)SHEET->maxTrade) {
        amount = SHEET->maxTrade;
      } else {
        amount = SHEET->foodStored - SHEET->foodStorage;
      }
      SHEET->foodSold = -amount;
      SHEET->gold += amount;
      SHEET->foodStored = SHEET->foodStorage;
    }

    /* Overcrowding: squads standing idle lose units. */
    if ((uint)SHEET->housing < (uint)SHEET->population &&
        (AgntGs[SHEET->classStr].flags & 0x80) == 0) {
      deficit = SHEET->population - SHEET->housing;
      for (j = 0; j < EntityCount && deficit != 0; j++) {
        if (ENT_PARTY(&Entities[j].base) != i) {
          continue;
        }
        if (ENT_ENGAGED(&Entities[j].base)) {
          continue;
        }
        if (Entities[j].base.destX != 0) {
          continue;
        }
        if (Entities[j].base.destY != 0) {
          continue;
        }
        if (Entities[j].base.animFrame <= 3) {
          continue;
        }
        if (DebugVerbose) {
          printf("kill 2 \r");
        }
        Entities[j].base.animFrame--;
        deficit--;
      }
    }
    ovc25_tickCountdown(i);

    /* Partition this turn's budgets; tailA9 is the chance of a step up. */
    _fmemset(SHEET->dirBudget, 0, 6);
    _fmemset(SHEET->ringBudget, 0, 6);
    if (randBelow(100) >= SHEET->tailA9) {
      SHEET->dirBudget[0] = SHEET->dirBudgetIn[0];
    } else {
      SHEET->dirBudget[1] = SHEET->dirBudgetIn[0];
    }
    if (randBelow(100) >= SHEET->tailA9) {
      SHEET->dirBudget[1] += SHEET->dirBudgetIn[1];
    } else {
      SHEET->dirBudget[2] = SHEET->dirBudgetIn[1];
    }
    SHEET->dirBudget[2] += SHEET->dirBudgetIn[2];
    if (randBelow(100) >= SHEET->tailA9) {
      SHEET->ringBudget[0] = SHEET->ringBudgetIn[0];
    } else {
      SHEET->ringBudget[1] = SHEET->ringBudgetIn[0];
    }
    if (randBelow(100) >= SHEET->tailA9) {
      SHEET->ringBudget[1] += SHEET->ringBudgetIn[1];
    } else {
      SHEET->ringBudget[2] = SHEET->ringBudgetIn[1];
    }
    if (randBelow(100) >= SHEET->tailA9) {
      SHEET->ringBudget[2] += SHEET->ringBudgetIn[2];
    } else {
      SHEET->ringBudget[3] = SHEET->ringBudgetIn[2];
    }
    SHEET->tailA7 = SHEET->tailA6;
    if (SHEET->faction != 0 && SHEET->gold <= 0) {
      SHEET->gold = 50;
    }

    /* Tribute: take tailAA[0] percent of each other human leader's income, up to the
       vault. */
    if (SHEET->tailAA[0] > 0) {
      rate = SHEET->tailAA[0];
      for (j = 0; j < GLeaderCount && SHEET->gold < SHEET->vaultStorage; j++) {
        if (!GLeaderSheets[j]->active) {
          continue;
        }
        if (GLeaderSheets[j]->income <= 0) {
          continue;
        }
        if (GLeaderSheets[j]->faction != 0) {
          continue;
        }
        if (j == i) {
          continue;
        }
        transfer = (uint)(GLeaderSheets[j]->income * rate) / 100;
        if (SHEET->vaultStorage - SHEET->gold < transfer) {
          transfer = SHEET->vaultStorage - SHEET->gold;
        }
        if (GLeaderSheets[j]->gold < transfer) {
          transfer = GLeaderSheets[j]->gold;
        }
        SHEET->gold += transfer;
        GLeaderSheets[j]->gold -= transfer;
      }
    }
    if (SHEET->gold < 0) {
      SHEET->gold = 0;
    }
    if (SHEET->gold > SHEET->vaultStorage) {
      SHEET->gold = SHEET->vaultStorage;
    }
  }
#undef SHEET

  /* Mines run out. */
  GGameState = 0x40;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }
  for (unit = FIRST_BUILDING; unit < GUnitCount; unit++) {
    if ((BuildingTypes[GUnits[unit].bldType].flags2 & 0x40) == 0) {
      continue;
    }
    if (GUnits[unit].timer != 0) {
      GUnits[unit].timer--;
    }
    if (GUnits[unit].timer != 0) {
      continue;
    }
    if (GLeaderSheets[GUnits[unit].unitType]->faction == 0) {
      play_sfx(0x51, 0);
      say(fmVsprintf("Mine exhausted at (%d, %d).", alignUp4(GUnits[unit].x), GUnits[unit].y));
      inputUpdate(MessageDelay * 2 + 36);
    }
    ovc22_createUnitRecords(unit, &inView, GUnits[unit].unitType);
  }

  GGameState = 0x42;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }
  driver_clearMapFlagsRect((uint32_t)GMapFlags, 0, 0, 0x93, 0x3b, ~8);
  for (i = 0; i < SquareRecCount; i++) {
    GMapFlags[SquareRecs[i].y][SquareRecs[i].x] |= 8;
  }
  if (EntityScanPos >= EntityCount) {
    EntityScanPos = 0;
    for (i = 0; i < GLeaderCount; i++) {
      if (GLeaderSheets[i]->active) {
        memcpy(GLeaderSheets[i]->squadBonus, &GLeaderSheets[i]->tail94, 3);
      }
    }
  }

  /* Idle entities recruit or train, at most 200 per tick. */
  scanned = 0;
  leader = manage_findFirstLeader();
  if (leader != NO_PARTY && GCanPromote) {
    if (GLeaderSheets[leader]->titleIndex >= 5) {
      chance = GLeaderSheets[leader]->titleIndex * 4 + 20;
    } else {
      chance = 40;
    }
  } else {
    chance = 0;
  }
  for (i = EntityScanPos; i < EntityCount; i++) {
    if (ENT_ENGAGED(&Entities[i].base)) {
      continue;
    }
    if (Entities[i].base.destX != 0) {
      continue;
    }
    if (Entities[i].base.destY != 0) {
      continue;
    }
    gindex = Entities[i].base.gindex;
    faction = AgntGs[gindex].ai;
    party = ENT_PARTY(&Entities[i].base);
    recruit = 0;
    train = 0;
    idle = 0;
    if (AgntGs[gindex].shortName[3] == -1) {
      recruit = 1;
    } else {
      slot = GLeaderSheets[party]->partySlot;
      if (slot <= 4) {
        y = Entities[i].base.y;
        left = alignUp4(Entities[i].base.x);
        if (GMapFlags[y][left] & 8) {
          attact_squareWeights(attact_lookupSquareRecord(left, y), slot, &weightIdle,
                               &weightTrain, &weightRecruit);
        } else {
          weightRecruit = 0x22;
          weightTrain = 0x21;
          weightIdle = 0x22;
        }
      } else {
        weightRecruit = 0x22;
        weightTrain = 0x21;
        weightIdle = 0x22;
      }
      roll = randBelow(100);
      if (roll < weightRecruit) {
        recruit++;
      } else if (weightTrain + weightRecruit > roll) {
        train++;
      } else {
        idle++;
      }
    }
    if (idle) {
      if (!bldrec_tickRecordsAt(Entities[i].base.x, Entities[i].base.y, faction)) {
        if (weightTrain == 0 && weightRecruit == 0) {
          if (randBelow(2) == 0) {
            recruit = 1;
          } else {
            train = 1;
          }
        } else if (randBelow(weightTrain + weightRecruit) < weightRecruit) {
          recruit = 1;
        } else {
          train = 1;
        }
      }
    }
    if (recruit && !ovc22_recruitIntoSquad(i)) {
      train = 1;
    }
    if (train) {
      if (AgntGs[gindex].shortName[3] != -1 && party != NO_PARTY &&
          (GLeaderSheets[party]->faction != 0 ||
           GLeaderSheets[party]->levelLimit > Entities[i].base.level)) {
        ENT_EXP(&Entities[i].base) +=
            ovc22_applyPercent(ovc15_applyXpBonus(&Entities[i].base,
                                               (long)ovc22_expPerTick(&Entities[i]) * 3 >> 1),
                               chance);
        ovc41_compute3((uint32_t)(entity_t far *)&Entities[i]);
      }
      ovc22_assignBuildBudget(i);
      ovc22_assignBuildBudget4(i);
      ovc22_releasePartySlot(i);
    }

    /* A squad above its leader's limit keeps the excess only while bonus entries last. */
    over = Entities[i].base.animFrame - GLeaderSheets[party]->squadLimit;
    if (over > 0) {
      if (over > 3) {
        over = 3;
      }
      if (over == 3) {
        if (GLeaderSheets[party]->squadBonus[2] == 0) {
          over = 2;
        } else {
          GLeaderSheets[party]->squadBonus[2]--;
        }
      }
      if (over == 2) {
        if (GLeaderSheets[party]->squadBonus[1] == 0) {
          over = 1;
        } else {
          GLeaderSheets[party]->squadBonus[1]--;
        }
      }
      if (over == 1) {
        if (GLeaderSheets[party]->squadBonus[0] == 0) {
          over = 0;
        } else {
          GLeaderSheets[party]->squadBonus[0]--;
        }
      }
      Entities[i].base.animFrame = GLeaderSheets[party]->squadLimit + over;
    }
    if (++scanned >= 200) {
      break;
    }
  }
  EntityScanPos = i;
  mapDirty = 1;
  unit_markVisibility();

  GGameState = 0x44;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }
  if (anyDied) {
    for (i = EntityCount - 1; i >= 0; i--) {
      if (Entities[i].base.animFrame != 0) {
        continue;
      }
      if (AgntGs[Entities[i].base.gindex].ai == 0) {
        uiNotify(fmVsprintf("Intelligence reports %s unit died of starvation. (%d, %d)",
                            AgntGs[Entities[i].base.gindex].name,
                            alignUp4(Entities[i].base.x), Entities[i].base.y),
                 0xa000);
      }
      ovc15_removeEntity(i);
    }
  }
  if (inView) {
    constr_flushDirtyRects();
  }
}


/* 5087:3a6b */

/* Whether a building can be placed at (x, y): buildable ground, no blocking building on the
   cell or on the three cells to its left that would overlap it, and no construction record
   spanning it. */
bool ovc22_isSiteClear(int x, int y)
{
  byte bldType;
  uint i;

  if (!ovc22_isSiteBuildable(x, y)) {
    return 0;
  }
  bldType = GUnits[GUnitGrid[x][y]].bldType;
  if (bldType != 0 && (BuildingTypes[bldType].flags2 & 0x1000) == 0) {
    return 0;
  }
  if (x < 4) {
    return 0;
  }
  bldType = GUnits[GUnitGrid[x - 1][y]].bldType;
  if (BuildingTypes[bldType].size >= 2) {
    return 0;
  }
  bldType = GUnits[GUnitGrid[x - 2][y]].bldType;
  if (BuildingTypes[bldType].size >= 3) {
    return 0;
  }
  bldType = GUnits[GUnitGrid[x - 3][y]].bldType;
  if (BuildingTypes[bldType].size >= 4) {
    return 0;
  }
  for (i = 0; i < GRecordCount; i++) {
    bldType = GRecords[i].bldType;
    if (GRecords[i].y == y && GRecords[i].x <= (uint)x &&
        GRecords[i].x + BuildingTypes[bldType].size > (uint)x) {
      return 0;
    }
  }
  return 1;
}


/* 5087:3c93 */

/* Whether the unit at (x, y) is of unitType and its 4-cell row carries none of mask. */
bool ovc22_cellMatchesType(int x, int y, byte unitType, uint mask)
{
  int unit;
  int left;
  uint flags;
  int k;

  unit = GUnitGrid[x][y];
  if (GUnits[unit].unitType == unitType) {
    left = alignUp4(x);
    flags = 0;
    for (k = -2; k <= 1; k++) {
      flags |= GMapFlags[y][left + k];
    }
    if ((mask & flags) == 0) {
      return 1;
    }
  }
  return 0;
}


/* 5087:3d25 */

/* The building type at (x, y) if it is a clearable one (flags2 & 2 or & 0x20), else 0. */
uint ovc22_canClearUnitCell(int x, int y)
{
  uint unit;
  uint bldType;

  unit = GUnitGrid[x][y];
  if (unit >= FIRST_BUILDING) {
    return 0;
  }
  if (bldrec_findRecordAt(x, y) != -1) {
    return 0;
  }
  bldType = GUnits[unit].bldType;
  if (BuildingTypes[bldType].flags2 & 2) {
    return bldType;
  }
  if (BuildingTypes[bldType].flags2 & 0x20) {
    return bldType;
  }
  return 0;
}


/* 5087:3dc7 */

/* The building type a leader would get by clearing the natural feature at (x, y): resource
   features (flags2 & 0x20) map to bldType+6 (elves: bldType+0x55-0x3d), 0 if none. */
uint ovc22_canClearUnitCellFor(int x, int y, byte partyIndex)
{
  uint unit;
  uint bldType;

  if (GLeaderSheets[partyIndex]->flags5d & 4) {
    return 0;
  }
  unit = GUnitGrid[x][y];
  if (unit >= FIRST_BUILDING) {
    return 0;
  }
  if (bldrec_findRecordAt(x, y) != -1) {
    return 0;
  }
  bldType = GUnits[unit].bldType;
  if (BuildingTypes[bldType].flags2 & 0x20) {
    if (BuildingTypes[bldType].resource != 0) {
      return bldType;
    }
    if (GLeaderSheets[partyIndex]->cls == CLS_ELF) {
      return bldType + 0x55 - 0x3d;
    }
    return bldType + 6;
  }
  return 0;
}


/* 5087:3eb1 */

/* The building type at (x, y) if it is a resource feature (flags2 & 0x20), else 0. */
uint ovc22_buildingTypeAt(int x, int y)
{
  uint unit;
  uint bldType;

  unit = GUnitGrid[x][y];
  if (unit >= FIRST_BUILDING) {
    return 0;
  }
  if (bldrec_findRecordAt(x, y) != -1) {
    return 0;
  }
  bldType = GUnits[unit].bldType;
  if (BuildingTypes[bldType].flags2 & 0x20) {
    return bldType;
  }
  return 0;
}


/* 5087:3f3b */

/* Whether (x, y) is buildable and its map flags carry none of mask. */
bool ovc22_testMapFlags(int x, int y, uint mask)
{
  uint flags;

  if (!ovc22_isSiteBuildable(x, y)) {
    return 0;
  }
  flags = GMapFlags[y][x];
  if ((flags & mask) == 0) {
    return 1;
  }
  return 0;
}


/* 5087:3f8d */

/* Whether a path can step from (x1, y1) to (x2, y2) alternating x and y steps around cells
   with flags 1|2.  skipCheck short-circuits to true. */
bool ovc22_flagLine(char skipCheck, int x1, int y1, int x2, int y2)
{
  byte stepY;
  int dx;
  int dy;
  int sx;
  int sy;

  if (skipCheck) {
    return 1;
  }
  dx = ovc07_signum(x2 - x1);
  dy = ovc07_signum(y2 - y1);
  if (dx == 0 && dy == 0) {
    return 1;
  }
  stepY = 0;
  for (;;) {
    sx = dx;
    sy = dy;
    if (dx != 0 && (GMapFlags[y1][x1 + dx] & 3)) {
      sx = 0;
    }
    if (dy != 0 && (GMapFlags[y1 + dy][x1] & 3)) {
      sy = 0;
    }
    if (sx == 0 && sy == 0) {
      return 0;
    }
    if (sy == 0 || (sx != 0 && stepY != 0)) {
      x1 += sx;
      if (x1 == x2) {
        if (y1 == y2) {
          return 1;
        }
        dx = 0;
      }
    } else {
      y1 += sy;
      if (y1 == y2) {
        if (x1 == x2) {
          return 1;
        }
        dy = 0;
      }
    }
    stepY = !stepY;
  }
}


/* 5087:40ad */

/* Finds a construction record of leader partyIndex whose 4-cell row carries none of mask and
   returns its aligned position. */
bool ovc22_findRecordForClass(uint far *xOut, uint far *yOut, byte partyIndex, uint mask)
{
  uint i;
  uint left;
  uint y;
  uint flags;
  int k;

  for (i = 0; i < GRecordCount; i++) {
    if (GRecords[i].party == partyIndex) {
      left = alignUp4(GRecords[i].x);
      y = GRecords[i].y;
      flags = 0;
      for (k = -2; k <= 1; k++) {
        flags |= GMapFlags[y][left + k];
      }
      if ((mask & flags) == 0) {
        *xOut = left;
        *yOut = y;
        return 1;
      }
    }
  }
  return 0;
}


/* 5087:416e */

/* The candidate test of ovc22_findBuildSite for the cell in (*xPtr, *yPtr); `modeTest` is the
   "stop searching" condition on mode (the original spells it two ways). */
#define SITE_CHECK(modeTest)                                                              \
  if (*xPtr >= 4 && *xPtr < 0x90 && *yPtr > 0 && *yPtr < 0x3b) {                        \
    if (ovc22_cellMatchesType(*xPtr, *yPtr, partyIndex, mask)) {                        \
      return 0;                                                                         \
    }                                                                                   \
    if (faction != 0 && ovc22_canClearUnitCell(*xPtr, *yPtr)) {                         \
      return 1;                                                                         \
    }                                                                                   \
    if ((modeTest) && ovc22_testMapFlags(*xPtr, *yPtr, mask) &&                         \
        ovc22_flagLine(faction, x0, y0, *xPtr, *yPtr)) {                                \
      return 0;                                                                         \
    }                                                                                   \
    if (!(mode & 1) && !noBuild && ovc22_isSiteClear(*xPtr, *yPtr) &&           \
        ovc22_flagLine(faction, x0, y0, *xPtr, *yPtr)) {                                \
      return 1;                                                                         \
    }                                                                                   \
    if (!(mode & 2) && ovc22_canClearUnitCellFor(*xPtr, *yPtr, partyIndex) &&       \
        ovc22_flagLine(faction, x0, y0, *xPtr, *yPtr)) {                                \
      return 1;                                                                         \
    }                                                                                   \
  }

/* Searches square rings of growing radius around (*xPtr, *yPtr) for a cell where leader
   partyIndex can build (a clear site or a clearable feature, as mode allows) inside its
   territory.  Returns 1 with the cell in (*xPtr, *yPtr); returns 0 with the position
   restored (or left on a blocking cell) when there is none.  mode bit 0 = no new sites,
   bit 1 = no clearing; mode 3 stops at the first free territory cell. */
byte ovc22_findBuildSite(uint far *xPtr, uint far *yPtr, byte partyIndex, byte mode,
                         byte noBuild)
{
  uint mask;
  byte faction;
  char sy;
  char sx;
  int k;
  int r;
  uint x0;
  uint y0;

  x0 = *xPtr;
  y0 = *yPtr;
  faction = GLeaderSheets[partyIndex]->faction;
  mask = 0x1000 << faction;
  if (ovc22_cellMatchesType(*xPtr, *yPtr, partyIndex, mask)) {
    return 0;
  }
  if (ovc22_findRecordForClass(xPtr, yPtr, partyIndex, mask)) {
    return 0;
  }
  for (r = 1; r < 0x94; r++) {
    for (k = 0; k <= r; k++) {
      for (sx = -1; sx <= 1; sx += 2) {
        for (sy = -1; sy <= 1; sy += 2) {
          *xPtr = x0 + sx * k;
          if (sx < 0) {
            (*xPtr)--;
          }
          *yPtr = y0 + sy * r;
          SITE_CHECK(mode == 3)
          *xPtr = x0 + sx * r;
          if (sx < 0) {
            (*xPtr)--;
          }
          *yPtr = y0 + sy * k;
          SITE_CHECK((mode & 3) == 3)
        }
      }
    }
  }
  if (!(mode & 1)) {
    GLeaderSheets[partyIndex]->flags5d |= 2;
  }
  *xPtr = x0;
  *yPtr = y0;
  return 0;
}
#undef SITE_CHECK


/* 5087:4576 */

/* Chooses what leader partyIndex builds at (x, y), 0 for nothing.  A computer leader clears
   the feature there or picks among farms (1..3, more likely when food is short), the 0x2b and
   0xec families and its class's three buildings (agntG_t shortName[11] is the first), as gold
   allows; a human leader's town builds a stand-in from its class list once housing, gold and
   food are in order. */
uint ovc22_pickBuildingType(byte partyIndex, int x, int y)
{
#define SHEET GLeaderSheets[partyIndex]
  register uint type;
  uint feature;
  byte classIndex;

  if ((SHEET->flags5d & 2) && (SHEET->flags5d & 4)) {
    return 0;
  }
  if (SHEET->faction != 0) {
    feature = ovc22_canClearUnitCell(x, y);
    if (BuildingTypes[feature].flags2 & 2) {
      if (randBelow(20) == 0) {
        return 0x72;
      }
      if (randBelow(4) == 0) {
        return 0x71;
      }
      return 0x70;
    }
    if (randBelow(2) == 0 && (BuildingTypes[feature].flags2 & 0x20)) {
      if (BuildingTypes[feature].resource != 0) {
        return feature;
      }
      return feature + 6;
    }
    if (randBelow(8) == 0 ||
        (randBelow(3) == 0 && (uint)SHEET->foodProd < (uint)SHEET->population)) {
      type = randBelow(3) + 1;
      return type;
    }
    if (randBelow(12) == 0) {
      type = randBelow(3) + 0x2b;
      if (SHEET->gold >= BuildingTypes[type].cost) {
        return type;
      }
    }
    if (randBelow(12) == 0) {
      type = randBelow(3) + 0xec;
      if (SHEET->gold >= BuildingTypes[type].cost) {
        return type;
      }
    }
    classIndex = SHEET->classStr;
    feature = randBelow(3) + (byte)AgntGs[classIndex].shortName[11];
    if (SHEET->gold >= BuildingTypes[feature].cost) {
      return feature;
    }
    return (byte)AgntGs[classIndex].shortName[11];
  }
  feature = ovc22_canClearUnitCellFor(x, y, partyIndex);
  if (BuildingTypes[feature].flags2 & 0x20) {
    return feature;
  }
  if (SHEET->flags5d & 2) {
    return 0;
  }
  if (SHEET->gold == 0) {
    return 0;
  }
  if ((uint)SHEET->foodProd < (uint)(SHEET->population * 3) >> 2) {
    return 0;
  }
  feature = bldng_getClass(partyIndex);
  type = bldng_randomStrangeChar((byte)feature);
  if (SHEET->gold >= BuildingTypes[type].cost) {
    return type;
  }
  return 0;
#undef SHEET
}


/* 5087:4975 */

/* Spawns a new squad for leader partyIndex: it starts at one of the leader's spawn buildings
   (with a chance growing with their number) or at the leader's home, starts a construction
   on a site found near there when it can, and then joins the party (a human leader's squad
   marches out when the town is short of housing). */
void ovc22_spawnLeaderUnit(byte partyIndex, uint8_t far *onScreen)
{
#define SHEET GLeaderSheets[partyIndex]
  byte mode;
  byte poor;
  byte pick;
  byte seen;
  byte roll;
  byte site;
  uint x;
  uint y;
  uint bldType;

  site = ListCount;
  if (SHEET->spawnSiteCount != 0) {
    roll = randBelow(100);
    if ((uint)(SHEET->spawnSiteCount * 100) / (SHEET->spawnSiteCount + 1) > roll) {
      pick = randBelow(SHEET->spawnSiteCount);
      seen = 0;
      for (site = 0; site < ListCount; site++) {
        if (BuildingTypes[GUnits[LeaderSpawnUnits[site]].bldType].unitType == 0x12 &&
            GUnits[LeaderSpawnUnits[site]].unitType == partyIndex) {
          if (seen == pick) {
            break;
          }
          seen++;
        }
      }
    }
  }
  if (site >= ListCount) {
    x = SHEET->x;
    y = SHEET->y;
  } else {
    x = GUnits[LeaderSpawnUnits[site]].x;
    y = GUnits[LeaderSpawnUnits[site]].y;
  }
  if (SHEET->gold < 10) {
    poor = 1;
  } else {
    poor = 0;
  }
  if (AgntGs[SHEET->classStr].flags & 0x80) {
    mode = 3;
  } else {
    mode = 0;
  }
  if (SHEET->flags5d & 2) {
    mode |= 1;
  }
  if (SHEET->flags5d & 4) {
    mode |= 2;
  }
  switch (ovc22_findBuildSite(&x, &y, partyIndex, mode, poor)) {
  case 0:
    break;
  case 1:
    bldType = ovc22_pickBuildingType(partyIndex, x, y);
    if (bldType != 0) {
      if ((BuildingTypes[bldType].flags2 & 0x60) == 0) {
        if (SHEET->gold >= BuildingTypes[bldType].cost) {
          SHEET->gold -= BuildingTypes[bldType].cost;
        } else {
          SHEET->gold = 0;
        }
      }
      createConstructionRecordFar((byte)bldType, x, y, onScreen, partyIndex);
    } else {
      x = SHEET->x;
      y = SHEET->y;
    }
    break;
  default:
    return;
  }
  if (SHEET->faction != 0) {
    spawnLeaderParty(partyIndex, 0, 0, 0);
  } else if ((uint)SHEET->housing < (uint)SHEET->population) {
    spawnLeaderParty(partyIndex, x, y, 1);
  } else {
    spawnLeaderParty(partyIndex, x, y, 0);
  }
#undef SHEET
}


/* 5087:4dd9 */

/* Gives every active leader a chance (its charisma against the class's spawn roll) to spawn a
   new squad.  A human leader needs spare housing; once the entity table is nearly full
   (SPAWN_ENTITY_LIMIT) large parties only grow by luck.  Redraws the view afterwards. */
void ovc22_spawnForLeaders(void)
{
#define SHEET GLeaderSheets[i]
  int i;
  byte onScreen;

  onScreen = 0;
  for (i = 0; i < GLeaderCount; i++) {
    if (!SHEET->active) {
      continue;
    }
    if (randBelow(AgntGs[SHEET->classStr].wpnAmmo) >= SHEET->stats[5]) {
      continue;
    }
    if (SHEET->faction == 0 && (uint)SHEET->housing < (uint)SHEET->population) {
      continue;
    }
    if (EntityCount < SPAWN_ENTITY_LIMIT) {
      ovc22_spawnLeaderUnit(i, &onScreen);
    } else if (SHEET->faction != 0) {
      if (SHEET->unitsOnTile == 0) {
        ovc22_spawnLeaderUnit(i, &onScreen);
      } else if (SHEET->unitCount < 25) {
        ovc22_spawnLeaderUnit(i, &onScreen);
      } else if (SHEET->unitCount < 50) {
        if (randBelow(8) == 0) {
          ovc22_spawnLeaderUnit(i, &onScreen);
        }
      } else if (randBelow(16) == 0) {
        ovc22_spawnLeaderUnit(i, &onScreen);
      }
    } else if (SHEET->unitCount < 35) {
      ovc22_spawnLeaderUnit(i, &onScreen);
    } else if (SHEET->unitCount < 75) {
      if (randBelow(8) == 0) {
        ovc22_spawnLeaderUnit(i, &onScreen);
      }
    } else if (randBelow(16) == 0) {
      ovc22_spawnLeaderUnit(i, &onScreen);
    }
  }
  if (onScreen) {
    constr_flushDirtyRects();
  } else {
    constr_redrawBattleView();
  }
#undef SHEET
}


/* 5087:503d */

/* Whether map cell (x, y) is inside the current view (rows above the cursor and the columns
   RowColumnMin/Max of each row; fewer rows during a battle). */
bool ovc22_isOnScreenRow(byte x, byte y)
{
  if (GOngoingBattle) {
    if (y < (int)GfxRndSeed2 - 2 || y > (int)GfxRndSeed2) {
      return 0;
    }
  } else if (y < (int)GfxRndSeed2 - 4 || y > (int)GfxRndSeed2) {
    return 0;
  }
  if (x < (int)GfxRndSeed + RowColumnMin[GfxRndSeed2 - y] ||
      x > (int)GfxRndSeed + RowColumnMax[GfxRndSeed2 - y]) {
    return 0;
  }
  return 1;
}


/* 5087:510e */

/* As ovc22_isOnScreenRow, for one row less. */
bool ovc22_isOnScreenRow2(byte x, byte y)
{
  if (GOngoingBattle) {
    if (y < (int)GfxRndSeed2 - 1 || y > (int)GfxRndSeed2) {
      return 0;
    }
  } else if (y < (int)GfxRndSeed2 - 2 || y > (int)GfxRndSeed2) {
    return 0;
  }
  if (x < (int)GfxRndSeed + RowColumnMin[GfxRndSeed2 - y] ||
      x > (int)GfxRndSeed + RowColumnMax[GfxRndSeed2 - y]) {
    return 0;
  }
  return 1;
}
