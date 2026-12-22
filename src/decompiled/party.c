/*
 * party.c, overlay 22 - leader classes, building output, the per-party economy recompute, the unit
 * update tick and the placement-site helpers.
 * original: 5087:0000 - 5087:576f (31 functions)
 */
#include "recovered.h"


#define FIRST_BUILDING  0xf8        /* GUnits[] below this index are not buildings */

/* Classes (char_sheet_t.cls). */

#define SPAWN_ENTITY_LIMIT 540 /* below this entity count leaders spawn freely */


/* 5087:0000 */

/* Whether a building can stand at (x, y): on the map, both cells (x,y) and (x,y+1) free of
   flags 1|2, and the ground under it level enough.  Sets placementStatus to the reason. */
bool party_isSiteBuildable(int16_t x, int16_t y)
{
  int16_t low;
  int16_t a;
  int16_t b;
  int16_t high;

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
char far *party_className(byte partyIndex)
{
  byte cls;

  cls = GLeaderSheets[partyIndex]->cls;
  if (cls >= NUM_CLASSES) {
    return "monster";
  }
  return GUnitDescriptions[CLASS_SINGULAR + cls];
}


/* 5087:015c */

/* Dwarves get only half of the output of buildings flagged 0x20. */
uint16_t party_applyDwarfPenalty(byte partyIndex, uint16_t value)
{
  switch (GLeaderSheets[partyIndex]->cls) {
  case CLASS_DWARF:
    return value >> 1;
  }
  return value;
}


/* 5087:018f */

/* Scales a value by the leader's rank: (rank+10)/10 below rank 10, doubled from rank 10; then
   halflings get 150%. */
uint16_t party_applyRankBonus(byte partyIndex, uint16_t value)
{
  if ((uint16_t)GLeaderSheets[partyIndex]->rank >= 10) {
    value = value << 1;
  } else if (GLeaderSheets[partyIndex]->rank != 0) {
    value = (uint16_t)(value * (GLeaderSheets[partyIndex]->rank + 10)) / 10;
  }
  switch (GLeaderSheets[partyIndex]->cls) {
  case CLASS_HALFLING:
    return (uint16_t)(value * 150) / 100;
  }
  return value;
}


/* 5087:0234 */

/* The food a building of type bldType at (x, y) produces for its leader this season. */
uint16_t party_buildingFoodOutput(byte bldType, byte partyIndex, int16_t x, int16_t y)
{
  uint16_t food;

  if (BuildingTypes[bldType].unitType == BCAT_TRADING_POST) {
    return 0;
  }
  if (BuildingTypes[bldType].production == 0) {
    return 0;
  }
  food = 0;
  if (BuildingTypes[bldType].flags2 & BLDF2_TREE) {
    food += party_applyDwarfPenalty(partyIndex, BuildingTypes[bldType].production);
  } else if (BuildingTypes[bldType].flags2 & BLDF2_FARM) {
    food += party_applyRankBonus(partyIndex, BuildingTypes[bldType].production);
  } else {
    food += BuildingTypes[bldType].production;
  }
  if (food == 0) {
    return 0;
  }
  if (BuildingTypes[bldType].unitType == BCAT_BAKERY) {
    switch (GSeason) {
    case SEASON_SPRING:
      if (GTimeLo < 0xf) {
        food >>= 2;
      } else {
        food >>= 1;
      }
      break;
    case SEASON_WINTER:
      food += food >> 2;
      break;
    }
    return food;
  }
  if (BuildingTypes[bldType].flags2 & BLDF2_FARM) {
    switch (constr_placementQuality(x, y)) {
    case 1:
      food = food * 2;
      break;
    case 2:
      food = (uint16_t)(food * 3) >> 1;
      break;
    case 3:
      food = (uint16_t)(food * 3) >> 2;
      break;
    case 4:
      food = (uint16_t)(food * 3) >> 3;
      break;
    }
  }
  if (GSeason == SEASON_FALL) {
    food += food >> 2;
  } else if (GSeason == SEASON_WINTER) {
    food = food >>= 2;
  }
  return food;
}


/* 5087:0411 */

/* The income of a building of type bldType for its leader, adjusted for season and time. */
uint16_t party_seasonalIncome(byte bldType, byte partyIndex, int16_t x, int16_t y)
{
  uint16_t income;
  int16_t bonus;

  if (BuildingTypes[bldType].income == 0) {
    return 0;
  }
  income = 0;
  if (BuildingTypes[bldType].unitType == BCAT_BAKERY) {
    income += BuildingTypes[bldType].income;
    switch (GSeason) {
    case SEASON_SPRING:
      if (GTimeLo < 0xf) {
        income >>= 2;
      } else {
        income >>= 1;
      }
      break;
    case SEASON_WINTER:
      income += income >> 2;
      break;
    }
  } else if (BuildingTypes[bldType].flags2 & BLDF2_TREE) {
    income += party_applyDwarfPenalty(partyIndex, BuildingTypes[bldType].income);
  } else if (BuildingTypes[bldType].flags2 & BLDF2_FARM) {
    bonus = party_applyRankBonus(partyIndex, BuildingTypes[bldType].income);
    if (GSeason == SEASON_FALL) {
      bonus += bonus >> 2;
    } else if (GSeason == SEASON_WINTER) {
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
   income, storage, the weapons and armour made, the level cap, the per-resource bonuses, the
   popularity rating and the squad limit.  Buildings counted get GUnits[].flags |= 3. */
void party_recomputePartyStats(byte partyIndex)
{
#define SHEET GLeaderSheets[partyIndex]
  byte foodBonus;           /* class gets the food (type 0x0d) bonus */
  byte altArmorSource;      /* class 1: armour comes from unit type 0x10, not 0x1d */
  byte gindex;
  uint16_t extra[3];            /* per resource: +5 per type 14 building -> tail94..98 */
  uint16_t partyMask;           /* this side's territory bit in GMapFlags */
  uint16_t bitsA;
  uint16_t bitsB;
  uint16_t i;
  uint16_t y;
  uint16_t left;
  byte bldType;
  byte k;
  byte spare;
  uint16_t population;
  uint16_t food;
  uint16_t housing;
  uint16_t levelCap;
  uint16_t weaponsMade[3];
  uint16_t armorMade[3];
  int32_t totalB;
  int32_t totalA;
  uint16_t unused82;
  uint16_t resourceTotal;
  uint16_t resCount[4];
  uint16_t income;
  int16_t sum;
  register int16_t unit;
  register int16_t lvl;

  if (partyIndex == NO_PARTY) {
    return;
  }
  population = 0;
  food = 0;
  income = 0;
  housing = 0;
  levelCap = 0;
  food = 10;
  _fmemset(weaponsMade, 0, 6);
  _fmemset(armorMade, 0, 6);
  _fmemset(SHEET->buildBonusSlots, 0, 3);
  _fmemset(extra, 0, 6);
  unused82 = 0;
  switch (Difficulty) {
  case DIFF_PEACEFUL:
    totalA = 4000;
    break;
  case DIFF_AGGRESSIVE:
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
  if (SHEET->faction != SIDE_PLAYER) {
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
  if (AgntGs[gindex].cls == CLASS_MAGE) {
    altArmorSource = 1;
  } else {
    altArmorSource = 0;
  }
  if (AgntGs[gindex].cls == CLASS_FIGHTER || AgntGs[gindex].cls == CLASS_ELF) {
    foodBonus = 1;
  } else {
    foodBonus = 0;
  }
  SHEET->spawnSiteCount = 0;
  GCanPromote = 0;

  for (unit = FIRST_BUILDING; unit < GUnitCount; unit++) {
    if (GUnits[unit].owner != partyIndex) {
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
    if ((BuildingTypes[bldType].flags & BLDF_WALL) == 1) {
      for (k = 0; k < 4; k++) {
        bitsB |= GMapFlags[y + 1][left + k - 2] & 0x3000;
      }
    }
    if ((partyMask & bitsA) == 0 && (partyMask & bitsB) == 0) {
      continue;
    }
    GUnits[unit].flags |= 3;
    switch (BuildingTypes[bldType].unitType) {
    case BCAT_ARENA:
      if (SHEET->faction == SIDE_PLAYER) {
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
    if (BuildingTypes[bldType].unitType == BCAT_BANK) {
      totalA += BuildingTypes[bldType].storage;
    } else {
      totalB += BuildingTypes[bldType].storage;
    }
    if (BuildingTypes[bldType].unitType == BCAT_ARMORY) {
      if (!altArmorSource) {
        armorMade[BuildingTypes[bldType].resource - 1] += BuildingTypes[bldType].output;
      }
    } else if (BuildingTypes[bldType].unitType == BCAT_JEWELER) {
      if (altArmorSource != 0) {
        armorMade[BuildingTypes[bldType].resource - 1] += BuildingTypes[bldType].output;
      }
    } else if (BuildingTypes[bldType].output != 0) {
      if (BuildingTypes[bldType].unitType == BCAT_ARROWSMITH) {
        if (foodBonus != 0) {
          weaponsMade[BuildingTypes[bldType].resource - 1] += BuildingTypes[bldType].output;
        }
      } else {
        weaponsMade[BuildingTypes[bldType].resource - 1] += BuildingTypes[bldType].output;
      }
    }
    housing += BuildingTypes[bldType].housing;
    if (unit >= FIRST_BUILDING) {
      food += party_buildingFoodOutput(bldType, partyIndex, GUnits[unit].x, GUnits[unit].y);
    }
    if (unit >= FIRST_BUILDING) {
      income = income + party_seasonalIncome(bldType, partyIndex, GUnits[unit].x, GUnits[unit].y);
    }
    if (BuildingTypes[bldType].flags2 & BLDF2_GUILD) {
      if (SHEET->cls == NO_CLASS || ((byte)BuildingTypes[bldType].type & (1 << SHEET->cls))) {
        if (BuildingTypes[bldType].resource <= 3) {
          resCount[BuildingTypes[bldType].resource]++;
        }
      }
    }
    if (BuildingTypes[bldType].flags2 & BLDF2_MARKET) {
      resourceTotal += BuildingTypes[bldType].resource;
    }
  }

  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].party == partyIndex) {
      population += Entities[i].troops;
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
  SHEET->weaponsMade[0] = weaponsMade[0];
  SHEET->weaponsMade[1] = weaponsMade[1];
  SHEET->weaponsMade[2] = weaponsMade[2];
  SHEET->armorMade[0] = armorMade[0];
  SHEET->armorMade[1] = armorMade[1];
  SHEET->armorMade[2] = armorMade[2];
  SHEET->rank = resourceTotal;
  if (levelCap <= 0xff) {
    SHEET->level = levelCap;
  } else {
    SHEET->level = 0xff;
  }
  SHEET->popularity = rating_weightedRating(partyIndex);
  party_allowedUnitCount(partyIndex);
#undef SHEET
}


/* 5087:1470 */

/* Recomputes and returns the most units one of the leader's squads may hold. */
byte party_allowedUnitCount(byte partyIndex)
{
  byte limit;

  if (GLeaderSheets[partyIndex]->faction != SIDE_PLAYER) {
    limit = PlayerCount / 2 + 1;
  } else {
    limit = GLeaderSheets[partyIndex]->unitCount / 10 + 2;
    if ((uint16_t)GLeaderSheets[partyIndex]->foodProd >=
        (uint16_t)((uint16_t)GLeaderSheets[partyIndex]->population * 3) / 2) {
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
bool party_recruitIntoSquad(int16_t entityIndex)
{
  byte party;
  byte limit;
  byte level;

  party = Entities[entityIndex].party;
  if (party == NO_PARTY) {
    return 0;
  }
  if (AgntGs[Entities[entityIndex].gindex].flags3 & 0x800) {
    return 0;
  }
  limit = GLeaderSheets[party]->squadLimit;
  if (GLeaderSheets[party]->faction == SIDE_PLAYER &&
      (uint16_t)GLeaderSheets[party]->housing < (uint16_t)GLeaderSheets[party]->population) {
    return 0;
  }
  for (level = 3; level >= 1; level--) {
    if (GLeaderSheets[party]->squadBonus[level - 1] != 0) {
      break;
    }
  }
  limit += level;
  if (Entities[entityIndex].troops < limit) {
    Entities[entityIndex].troops++;
    return 1;
  }
  return 0;
}


/* 5087:1674 */

/* Creates the construction records of building unit unitIndex (one per column of its size),
   unless a record already stands at its position or the type has flag 4.  *outFlag is set
   when the building is in view. */
void party_createUnitRecords(int16_t unitIndex, uint8_t far *outFlag, char partyIndex)
{
  uint16_t i;
  byte bldType;

  for (i = 0; i < GRecordCount; i++) {
    if (GRecords[i].x == GUnits[unitIndex].x && GRecords[i].y == GUnits[unitIndex].y) {
      return;
    }
  }
  bldType = GUnits[unitIndex].bldType;
  if (BuildingTypes[bldType].flags2 & BLDF2_KEEP) {
    return;
  }
  if (party_isOnScreenRow((byte)GUnits[unitIndex].x, (byte)GUnits[unitIndex].y)) {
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
uint32_t party_expPerTick(entity_t far *entity)
{
  uint16_t party;
  uint16_t level;
  byte cls;

  party = entity->party;
  level = GLeaderSheets[party]->level + 1;
  if (entity->level < level) {
    level = entity->level;
  }
  if (level >= 0x25) {
    level = 0x24;
  }
  cls = GLeaderSheets[party]->cls;
  if (cls == NO_CLASS) {
    cls = CLASS_FIGHTER;
  }
  while (expThresholds[cls][level] == 0 && level > 0) {
    level--;
  }
  return expThresholds[cls][level] / 30;
}


/* 5087:197d */

/* A weapon or armour bonus of -6..5 as its code 0..5 in entity_t.gear. */
byte party_bonusCode(char bonus)
{
  return bonus < 0 ? bonus + 6 : bonus;
}


/* 5087:1991 */

/* Gives entity entityIndex the first weapon in the leader's stock (+0, +1, +2) that is better
   than its own. */
void party_issueWeapon(int16_t entityIndex)
{
  char ownBonus;
  byte party;
  char bonus;

  if (Entities[entityIndex].party == NO_PARTY) {
    return;
  }
  ownBonus = agnt_entityWeaponBonus(&Entities[entityIndex]);
  party = Entities[entityIndex].party;
  for (bonus = 0; bonus <= 2; bonus++) {
    if (GLeaderSheets[party]->weaponStock[bonus] != 0 && bonus > ownBonus) {
      GLeaderSheets[party]->weaponStock[bonus]--;
      Entities[entityIndex].gear = Entities[entityIndex].gear - Entities[entityIndex].gear % 6 +
                                   party_bonusCode(bonus);
      return;
    }
  }
}


/* 5087:1ac1 */

/* Gives entity entityIndex the first armour in the leader's stock (+1..+4) that is better than
   its own; class 3 wears +2 at most and class 1 +3. */
void party_issueArmor(int16_t entityIndex)
{
  char ownBonus;
  byte gindex;
  byte party;
  char grade;
  char bonus;

  if (Entities[entityIndex].party == NO_PARTY) {
    return;
  }
  ownBonus = agnt_entityArmorBonus(&Entities[entityIndex]);
  party = Entities[entityIndex].party;
  for (grade = 0; grade <= 3; grade++) {
    if (GLeaderSheets[party]->armorStock[grade] != 0 && grade + 1 > ownBonus) {
      bonus = grade;
      GLeaderSheets[party]->armorStock[grade]--;
      Entities[entityIndex].gear -= Entities[entityIndex].gear / 6 % 6 * 6;
      gindex = Entities[entityIndex].gindex;
      if (AgntGs[gindex].cls == CLASS_THIEF && bonus >= 2) {
        bonus = 1;
      }
      if (AgntGs[gindex].cls == CLASS_MAGE && bonus >= 3) {
        bonus = 2;
      }
      Entities[entityIndex].gear += party_bonusCode(bonus + 1) * 6;
      return;
    }
  }
}


/* 5087:1ca4 */

/* Takes one of the leader's free slots for entity entityIndex (once). */
void party_releasePartySlot(int16_t entityIndex)
{
  byte party;

  if (Entities[entityIndex].party == NO_PARTY) {
    return;
  }
  if (Entities[entityIndex].status & 2) {
    return;
  }
  party = Entities[entityIndex].party;
  if (GLeaderSheets[party]->tailA7 != 0) {
    GLeaderSheets[party]->tailA7--;
    Entities[entityIndex].status |= 2;
  }
}


/* 5087:1d4a */

/* value * (100 + percent) / 100. */
uint32_t party_applyPercent(uint32_t value, uint16_t percent)
{
  if (percent == 0) {
    return value;
  }
  return value * (percent + 100) / 100;
}


/* 5087:1d7d */

/* The periodic economy tick: recomputes every leader, decays unowned buildings, pays upkeep
   and wages, feeds (or starves) and houses the squads, refills the weapon and armour stock,
   moves gold between allied leaders, exhausts mines, and then lets up to 200 idle entities
   recruit or train.  Squads that starved to nothing are removed at the end. */
void upd_updateUnits(void)
{
#define SHEET GLeaderSheets[i]
  register int16_t unit;
  register int16_t j;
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
  int16_t i;
  int16_t decayChance;
  int16_t tax;
  uint16_t deficit;
  uint16_t take;
  uint16_t amount;
  int16_t rate;
  int32_t transfer;
  int16_t scanned;
  uint16_t chance;
  uint16_t y;
  uint16_t left;
  int16_t over;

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
      party_recomputePartyStats(i);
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
    party = GUnits[unit].owner;
    if (party == NO_PARTY || GLeaderSheets[party]->faction == SIDE_PLAYER) {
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
    if ((BuildingTypes[bldType].flags2 & BLDF2_KEEP) == 0 &&
        (GUnits[unit].level == 0 || (BuildingTypes[bldType].flags2 & BLDF2_MARKET))) {
      party_createUnitRecords(unit, &inView, GUnits[unit].owner);
      continue;
    }
    if (FAR_T_AS(void, BldGfxRuin[bldType * 3 + 1]) != 0 ||
        BuildingTypes[bldType].flags == BLDF_FARM) {
      if (party_isOnScreenRowNear((byte)GUnits[unit].x, (byte)GUnits[unit].y)) {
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
    if (faction == SIDE_PLAYER && (uint16_t)SHEET->foodProd < (uint16_t)SHEET->population >> 1) {
      starving = 1;
    } else {
      starving = 0;
    }

    /* Upkeep: when broke, unpaid buildings of the human side decay. */
    if (SHEET->gold + SHEET->income < 0) {
      for (unit = FIRST_BUILDING; unit < GUnitCount; unit++) {
        bldType = GUnits[unit].bldType;
        if (GUnits[unit].owner != i) {
          continue;
        }
        if (BuildingTypes[bldType].income >= 0) {
          continue;
        }
        if (SHEET->gold + BuildingTypes[bldType].income < 0) {
          if (faction != SIDE_PLAYER) {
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
          if ((BuildingTypes[bldType].flags2 & BLDF2_KEEP) == 0 &&
              (GUnits[unit].level == 0 || (BuildingTypes[bldType].flags2 & BLDF2_MARKET))) {
            party_createUnitRecords(unit, &inView, i);
            continue;
          }
          if (FAR_T_AS(void, BldGfxRuin[bldType * 3 + 1]) != 0 ||
              BuildingTypes[bldType].flags == BLDF_FARM) {
            if (party_isOnScreenRowNear((byte)GUnits[unit].x, (byte)GUnits[unit].y)) {
              inView = 1;
            }
          }
        } else {
          SHEET->gold += BuildingTypes[bldType].income;
        }
      }
      SHEET->gold = 0;
    } else {
      if (faction == SIDE_PLAYER && SHEET->income > 0) {
        tax = SHEET->income / 10;
      } else {
        tax = 0;
      }
      GCommonFund += tax;
      SHEET->gold += SHEET->income - tax;
    }

    /* Food: draw on the stores, buy, borrow from allies, then starve units. */
    if ((AgntGs[SHEET->classStr].flags & 0x100) == 0) {
      if ((uint16_t)SHEET->foodProd < (uint16_t)SHEET->population) {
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
          if ((uint16_t)SHEET->maxTrade < amount) {
            amount = SHEET->maxTrade;
          }
          if (amount > SHEET->gold) {
            amount = SHEET->gold;
          }
          SHEET->gold -= amount;
          deficit -= amount;
          SHEET->foodSold = amount;
        }
        if (faction == SIDE_PLAYER) {
          for (j = 0; deficit != 0 && j < GLeaderCount; j++) {
            if (!GLeaderSheets[j]->active) {
              continue;
            }
            if (GLeaderSheets[j]->faction != SIDE_PLAYER) {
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
          if (Entities[j].engaged) {
            continue;
          }
          if (Entities[j].party != i) {
            continue;
          }
          if (!starving && Entities[j].troops <= 1) {
            continue;
          }
          if (Entities[j].troops != 0) {
            if (DebugVerbose) {
              printf("kill 3\r");
            }
            Entities[j].troops--;
            if (Entities[j].troops == 0) {
              anyDied = 1;
            }
          }
          deficit--;
        }
      } else {
        SHEET->foodStored += (uint16_t)(SHEET->foodProd - SHEET->population);
      }
    }

    /* Surplus food beyond the storage is sold, up to maxTrade. */
    if (SHEET->foodStored > SHEET->foodStorage) {
      if (SHEET->foodStored - SHEET->foodStorage > (uint16_t)SHEET->maxTrade) {
        amount = SHEET->maxTrade;
      } else {
        amount = SHEET->foodStored - SHEET->foodStorage;
      }
      SHEET->foodSold = -amount;
      SHEET->gold += amount;
      SHEET->foodStored = SHEET->foodStorage;
    }

    /* Overcrowding: squads standing idle lose units. */
    if ((uint16_t)SHEET->housing < (uint16_t)SHEET->population &&
        (AgntGs[SHEET->classStr].flags & 0x80) == 0) {
      deficit = SHEET->population - SHEET->housing;
      for (j = 0; j < EntityCount && deficit != 0; j++) {
        if (Entities[j].party != i) {
          continue;
        }
        if (Entities[j].engaged) {
          continue;
        }
        if (Entities[j].destX != 0) {
          continue;
        }
        if (Entities[j].destY != 0) {
          continue;
        }
        if (Entities[j].troops <= 3) {
          continue;
        }
        if (DebugVerbose) {
          printf("kill 2 \r");
        }
        Entities[j].troops--;
        deficit--;
      }
    }
    intel_tickCountdown(i);

    /* This turn's stock of weapons and armour from what the buildings made; tailA9 is the
       chance that a batch comes out one bonus better. */
    _fmemset(SHEET->weaponStock, 0, 6);
    _fmemset(SHEET->armorStock, 0, 6);
    if (randBelow(100) >= SHEET->tailA9) {
      SHEET->weaponStock[0] = SHEET->weaponsMade[0];
    } else {
      SHEET->weaponStock[1] = SHEET->weaponsMade[0];
    }
    if (randBelow(100) >= SHEET->tailA9) {
      SHEET->weaponStock[1] += SHEET->weaponsMade[1];
    } else {
      SHEET->weaponStock[2] = SHEET->weaponsMade[1];
    }
    SHEET->weaponStock[2] += SHEET->weaponsMade[2];
    if (randBelow(100) >= SHEET->tailA9) {
      SHEET->armorStock[0] = SHEET->armorMade[0];
    } else {
      SHEET->armorStock[1] = SHEET->armorMade[0];
    }
    if (randBelow(100) >= SHEET->tailA9) {
      SHEET->armorStock[1] += SHEET->armorMade[1];
    } else {
      SHEET->armorStock[2] = SHEET->armorMade[1];
    }
    if (randBelow(100) >= SHEET->tailA9) {
      SHEET->armorStock[2] += SHEET->armorMade[2];
    } else {
      SHEET->armorStock[3] = SHEET->armorMade[2];
    }
    SHEET->tailA7 = SHEET->tailA6;
    if (SHEET->faction != SIDE_PLAYER && SHEET->gold <= 0) {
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
        if (GLeaderSheets[j]->faction != SIDE_PLAYER) {
          continue;
        }
        if (j == i) {
          continue;
        }
        transfer = (uint16_t)(GLeaderSheets[j]->income * rate) / 100;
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
    if (PARTY_FACTION(GUnits[unit].owner) == 0) {     /* (an unowned mine: no message) */
      play_sfx(MUS_MINE4, 0);
      say(fmVsprintf("Mine exhausted at (%d, %d).", alignUp4(GUnits[unit].x), GUnits[unit].y));
      inputUpdate(MessageDelay * 2 + 36);
    }
    party_createUnitRecords(unit, &inView, GUnits[unit].owner);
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
    if (GLeaderSheets[leader]->titleIndex >= TITLE_DUKE) {
      chance = GLeaderSheets[leader]->titleIndex * 4 + 20;
    } else {
      chance = 40;
    }
  } else {
    chance = 0;
  }
  for (i = EntityScanPos; i < EntityCount; i++) {
    if (Entities[i].engaged) {
      continue;
    }
    if (Entities[i].destX != 0) {
      continue;
    }
    if (Entities[i].destY != 0) {
      continue;
    }
    gindex = Entities[i].gindex;
    faction = AgntGs[gindex].ai;
    party = Entities[i].party;
    recruit = 0;
    train = 0;
    idle = 0;
    if (AgntGs[gindex].cls == (char)NO_CLASS) {
      recruit = 1;
    } else {
      slot = PARTY_SHEET(party)->partySlot;
      if (slot <= 4) {
        y = Entities[i].y;
        left = alignUp4(Entities[i].x);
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
      if (!bldrec_tickRecordsAt(Entities[i].x, Entities[i].y, faction)) {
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
    if (recruit && !party_recruitIntoSquad(i)) {
      train = 1;
    }
    if (train) {
      if (AgntGs[gindex].cls != (char)NO_CLASS && party != NO_PARTY &&
          (GLeaderSheets[party]->faction != SIDE_PLAYER ||
           GLeaderSheets[party]->levelLimit > Entities[i].level)) {
        Entities[i].exp +=
            party_applyPercent(sprite_applyXpBonus(&Entities[i],
                                               (int32_t)party_expPerTick(&Entities[i]) * 3 >> 1),
                               chance);
        fight_checkLevelUp(&Entities[i]);
      }
      party_issueWeapon(i);
      party_issueArmor(i);
      party_releasePartySlot(i);
    }

    /* A squad above its leader's limit keeps the excess only while bonus entries last. */
    over = Entities[i].troops - PARTY_SHEET(party)->squadLimit;
    if (over > 0) {
      if (over > 3) {
        over = 3;
      }
      if (over == 3) {
        if (PARTY_SHEET(party)->squadBonus[2] == 0) {
          over = 2;
        } else {
          PARTY_SHEET(party)->squadBonus[2]--;
        }
      }
      if (over == 2) {
        if (PARTY_SHEET(party)->squadBonus[1] == 0) {
          over = 1;
        } else {
          PARTY_SHEET(party)->squadBonus[1]--;
        }
      }
      if (over == 1) {
        if (PARTY_SHEET(party)->squadBonus[0] == 0) {
          over = 0;
        } else {
          PARTY_SHEET(party)->squadBonus[0]--;
        }
      }
      Entities[i].troops = PARTY_SHEET(party)->squadLimit + over;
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
      if (Entities[i].troops != 0) {
        continue;
      }
      if (AgntGs[Entities[i].gindex].ai == SIDE_PLAYER) {
        uiNotify(fmVsprintf("Intelligence reports %s unit died of starvation. (%d, %d)",
                            AgntGs[Entities[i].gindex].name,
                            alignUp4(Entities[i].x), Entities[i].y),
                 0xa000);
      }
      sprite_removeEntity(i);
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
bool party_isSiteClear(int16_t x, int16_t y)
{
  byte bldType;
  uint16_t i;

  if (!party_isSiteBuildable(x, y)) {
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
    if (GRecords[i].y == y && GRecords[i].x <= (uint16_t)x &&
        GRecords[i].x + BuildingTypes[bldType].size > (uint16_t)x) {
      return 0;
    }
  }
  return 1;
}


/* 5087:3c93 */

/* Whether the unit at (x, y) is of unitType and its 4-cell row carries none of mask. */
bool party_cellMatchesType(int16_t x, int16_t y, byte unitType, uint16_t mask)
{
  int16_t unit;
  int16_t left;
  uint16_t flags;
  int16_t k;

  unit = GUnitGrid[x][y];
  if (GUnits[unit].owner == unitType) {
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
uint16_t party_canClearUnitCell(int16_t x, int16_t y)
{
  uint16_t unit;
  uint16_t bldType;

  unit = GUnitGrid[x][y];
  if (unit >= FIRST_BUILDING) {
    return 0;
  }
  if (bldrec_findRecordAt(x, y) != -1) {
    return 0;
  }
  bldType = GUnits[unit].bldType;
  if (BuildingTypes[bldType].flags2 & BLDF2_ROCK) {
    return bldType;
  }
  if (BuildingTypes[bldType].flags2 & BLDF2_TREE) {
    return bldType;
  }
  return 0;
}


/* 5087:3dc7 */

/* The building type a leader would get by clearing the natural feature at (x, y): resource
   features (flags2 & 0x20) map to bldType+6 (elves: bldType+0x55-0x3d), 0 if none. */
uint16_t party_canClearUnitCellFor(int16_t x, int16_t y, byte partyIndex)
{
  uint16_t unit;
  uint16_t bldType;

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
  if (BuildingTypes[bldType].flags2 & BLDF2_TREE) {
    if (BuildingTypes[bldType].resource != 0) {
      return bldType;
    }
    if (GLeaderSheets[partyIndex]->cls == CLASS_ELF) {
      return bldType + 0x55 - 0x3d;
    }
    return bldType + 6;
  }
  return 0;
}


/* 5087:3eb1 */

/* The building type at (x, y) if it is a resource feature (flags2 & 0x20), else 0. */
uint16_t party_buildingTypeAt(int16_t x, int16_t y)
{
  uint16_t unit;
  uint16_t bldType;

  unit = GUnitGrid[x][y];
  if (unit >= FIRST_BUILDING) {
    return 0;
  }
  if (bldrec_findRecordAt(x, y) != -1) {
    return 0;
  }
  bldType = GUnits[unit].bldType;
  if (BuildingTypes[bldType].flags2 & BLDF2_TREE) {
    return bldType;
  }
  return 0;
}


/* 5087:3f3b */

/* Whether (x, y) is buildable and its map flags carry none of mask. */
bool party_testMapFlags(int16_t x, int16_t y, uint16_t mask)
{
  uint16_t flags;

  if (!party_isSiteBuildable(x, y)) {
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
bool party_flagLine(char skipCheck, int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
  byte stepY;
  int16_t dx;
  int16_t dy;
  int16_t sx;
  int16_t sy;

  if (skipCheck) {
    return 1;
  }
  dx = shapes_signum(x2 - x1);
  dy = shapes_signum(y2 - y1);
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
bool party_findRecordForClass(uint16_t far *xOut, uint16_t far *yOut, byte partyIndex, uint16_t mask)
{
  uint16_t i;
  uint16_t left;
  uint16_t y;
  uint16_t flags;
  int16_t k;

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

/* The candidate test of party_findBuildSite for the cell in (*xPtr, *yPtr); `modeTest` is the
   "stop searching" condition on mode (the original spells it two ways). */
#define SITE_CHECK(modeTest)                                                              \
  if (*xPtr >= 4 && *xPtr < 0x90 && *yPtr > 0 && *yPtr < 0x3b) {                        \
    if (party_cellMatchesType(*xPtr, *yPtr, partyIndex, mask)) {                        \
      return 0;                                                                         \
    }                                                                                   \
    if (faction != SIDE_PLAYER && party_canClearUnitCell(*xPtr, *yPtr)) {                         \
      return 1;                                                                         \
    }                                                                                   \
    if ((modeTest) && party_testMapFlags(*xPtr, *yPtr, mask) &&                         \
        party_flagLine(faction, x0, y0, *xPtr, *yPtr)) {                                \
      return 0;                                                                         \
    }                                                                                   \
    if (!(mode & 1) && !noBuild && party_isSiteClear(*xPtr, *yPtr) &&           \
        party_flagLine(faction, x0, y0, *xPtr, *yPtr)) {                                \
      return 1;                                                                         \
    }                                                                                   \
    if (!(mode & 2) && party_canClearUnitCellFor(*xPtr, *yPtr, partyIndex) &&       \
        party_flagLine(faction, x0, y0, *xPtr, *yPtr)) {                                \
      return 1;                                                                         \
    }                                                                                   \
  }

/* Searches square rings of growing radius around (*xPtr, *yPtr) for a cell where leader
   partyIndex can build (a clear site or a clearable feature, as mode allows) inside its
   territory.  Returns 1 with the cell in (*xPtr, *yPtr); returns 0 with the position
   restored (or left on a blocking cell) when there is none.  mode bit 0 = no new sites,
   bit 1 = no clearing; mode 3 stops at the first free territory cell. */
byte party_findBuildSite(uint16_t far *xPtr, uint16_t far *yPtr, byte partyIndex, byte mode,
                         byte noBuild)
{
  uint16_t mask;
  byte faction;
  char sy;
  char sx;
  int16_t k;
  int16_t r;
  uint16_t x0;
  uint16_t y0;

  x0 = *xPtr;
  y0 = *yPtr;
  faction = GLeaderSheets[partyIndex]->faction;
  mask = 0x1000 << faction;
  if (party_cellMatchesType(*xPtr, *yPtr, partyIndex, mask)) {
    return 0;
  }
  if (party_findRecordForClass(xPtr, yPtr, partyIndex, mask)) {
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
   0xec families and its class's three buildings (agntG_t firstBuildingType is the first), as gold
   allows; a human leader's town builds a stand-in from its class list once housing, gold and
   food are in order. */
uint16_t party_pickBuildingType(byte partyIndex, int16_t x, int16_t y)
{
#define SHEET GLeaderSheets[partyIndex]
  register uint16_t type;
  uint16_t feature;
  byte classIndex;

  if ((SHEET->flags5d & 2) && (SHEET->flags5d & 4)) {
    return 0;
  }
  if (SHEET->faction != SIDE_PLAYER) {
    feature = party_canClearUnitCell(x, y);
    if (BuildingTypes[feature].flags2 & BLDF2_ROCK) {
      if (randBelow(20) == 0) {
        return BT_GEM_MINE;
      }
      if (randBelow(4) == 0) {
        return BT_GOLD_MINE;
      }
      return BT_IRON_MINE;
    }
    if (randBelow(2) == 0 && (BuildingTypes[feature].flags2 & BLDF2_TREE)) {
      if (BuildingTypes[feature].resource != 0) {
        return feature;
      }
      return feature + 6;
    }
    if (randBelow(8) == 0 ||
        (randBelow(3) == 0 && (uint16_t)SHEET->foodProd < (uint16_t)SHEET->population)) {
      type = randBelow(3) + BT_PLOT;
      return type;
    }
    if (randBelow(12) == 0) {
      type = randBelow(3) + BT_GUARD_HOUSE_2;
      if (SHEET->gold >= BuildingTypes[type].cost) {
        return type;
      }
    }
    if (randBelow(12) == 0) {
      type = randBelow(3) + BT_SMALL_TOWER_2;
      if (SHEET->gold >= BuildingTypes[type].cost) {
        return type;
      }
    }
    classIndex = SHEET->classStr;
    feature = randBelow(3) + (byte)AgntGs[classIndex].firstBuildingType;
    if (SHEET->gold >= BuildingTypes[feature].cost) {
      return feature;
    }
    return (byte)AgntGs[classIndex].firstBuildingType;
  }
  feature = party_canClearUnitCellFor(x, y, partyIndex);
  if (BuildingTypes[feature].flags2 & BLDF2_TREE) {
    return feature;
  }
  if (SHEET->flags5d & 2) {
    return 0;
  }
  if (SHEET->gold == 0) {
    return 0;
  }
  if ((uint16_t)SHEET->foodProd < (uint16_t)(SHEET->population * 3) >> 2) {
    return 0;
  }
  feature = bldng_getClass(partyIndex);
  type = bldng_randomTypeOfList((byte)feature);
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
void party_spawnLeaderUnit(byte partyIndex, uint8_t far *onScreen)
{
#define SHEET GLeaderSheets[partyIndex]
  byte mode;
  byte poor;
  byte pick;
  byte seen;
  byte roll;
  byte site;
  uint16_t x;
  uint16_t y;
  uint16_t bldType;

  site = ListCount;
  if (SHEET->spawnSiteCount != 0) {
    roll = randBelow(100);
    if ((uint16_t)(SHEET->spawnSiteCount * 100) / (SHEET->spawnSiteCount + 1) > roll) {
      pick = randBelow(SHEET->spawnSiteCount);
      seen = 0;
      for (site = 0; site < ListCount; site++) {
        if (BuildingTypes[GUnits[LeaderSpawnUnits[site]].bldType].unitType == BCAT_OUTPOST &&
            GUnits[LeaderSpawnUnits[site]].owner == partyIndex) {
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
  switch (party_findBuildSite(&x, &y, partyIndex, mode, poor)) {
  case 0:
    break;
  case 1:
    bldType = party_pickBuildingType(partyIndex, x, y);
    if (bldType != 0) {
      if ((BuildingTypes[bldType].flags2 & (BLDF2_TREE | BLDF2_MINE)) == 0) {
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
  if (SHEET->faction != SIDE_PLAYER) {
    spawnLeaderParty(partyIndex, 0, 0, 0);
  } else if ((uint16_t)SHEET->housing < (uint16_t)SHEET->population) {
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
void party_spawnForLeaders(void)
{
#define SHEET GLeaderSheets[i]
  int16_t i;
  byte onScreen;

  onScreen = 0;
  for (i = 0; i < GLeaderCount; i++) {
    if (!SHEET->active) {
      continue;
    }
    if (randBelow(AgntGs[SHEET->classStr].wpnAmmo) >= SHEET->stats[5]) {
      continue;
    }
    if (SHEET->faction == SIDE_PLAYER && (uint16_t)SHEET->housing < (uint16_t)SHEET->population) {
      continue;
    }
    if (EntityCount < SPAWN_ENTITY_LIMIT) {
      party_spawnLeaderUnit(i, &onScreen);
    } else if (SHEET->faction != SIDE_PLAYER) {
      if (SHEET->unitsOnTile == 0) {
        party_spawnLeaderUnit(i, &onScreen);
      } else if (SHEET->unitCount < 25) {
        party_spawnLeaderUnit(i, &onScreen);
      } else if (SHEET->unitCount < 50) {
        if (randBelow(8) == 0) {
          party_spawnLeaderUnit(i, &onScreen);
        }
      } else if (randBelow(16) == 0) {
        party_spawnLeaderUnit(i, &onScreen);
      }
    } else if (SHEET->unitCount < 35) {
      party_spawnLeaderUnit(i, &onScreen);
    } else if (SHEET->unitCount < 75) {
      if (randBelow(8) == 0) {
        party_spawnLeaderUnit(i, &onScreen);
      }
    } else if (randBelow(16) == 0) {
      party_spawnLeaderUnit(i, &onScreen);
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
bool party_isOnScreenRow(byte x, byte y)
{
  if (GOngoingBattle) {
    if (y < (int16_t)GViewMapY - 2 || y > (int16_t)GViewMapY) {
      return 0;
    }
  } else if (y < (int16_t)GViewMapY - 4 || y > (int16_t)GViewMapY) {
    return 0;
  }
  if (x < (int16_t)GViewMapX + RowColumnMin[GViewMapY - y] ||
      x > (int16_t)GViewMapX + RowColumnMax[GViewMapY - y]) {
    return 0;
  }
  return 1;
}


/* 5087:510e */

/* As party_isOnScreenRow, for one row less. */
bool party_isOnScreenRowNear(byte x, byte y)
{
  if (GOngoingBattle) {
    if (y < (int16_t)GViewMapY - 1 || y > (int16_t)GViewMapY) {
      return 0;
    }
  } else if (y < (int16_t)GViewMapY - 2 || y > (int16_t)GViewMapY) {
    return 0;
  }
  if (x < (int16_t)GViewMapX + RowColumnMin[GViewMapY - y] ||
      x > (int16_t)GViewMapX + RowColumnMax[GViewMapY - y]) {
    return 0;
  }
  return 1;
}
