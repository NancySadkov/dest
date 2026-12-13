/*
 * ovc45_unitinfo.c - map-cell queries and the menus of the building cursor.
 * original: 77eb:0000 - 77eb:2467 (30 functions)
 *
 * The cell queries look at the unit grid (GUnitGrid[x][y] -> GUnits) and at the water bits of
 * the map flag words (GMapFlags).  The menus are the ones the player gets when clicking a map
 * column with the building cursor: placing the leader's selected building type, searching an
 * empty site for minerals, and claiming or felling a tree.  The leader ("party") acting is
 * one of the player's leaders standing on the column; with several of them the player may
 * switch between them.
 */
#include "recovered.h"

#define MAP_W           148             /* map columns */
#define MAP_H           60              /* map rows */
#define MAPF_WATER1     0x01            /* first triangle of the cell is under water */
#define MAPF_WATER2     0x02            /* second triangle of the cell is under water */
#define MAPF_WATER      (MAPF_WATER1 | MAPF_WATER2)
#define MAPF_FLIPPED    0x04            /* the cell is split along its other diagonal */

#define NO_PARTY        0xFF
#define NO_ENTITY       0xFFFFu
#define MAX_RECORDS     50              /* GRecords capacity */
#define FIRST_BUILDING  0xF8            /* GUnits below this index are not buildings */

#define UT_OUTPOST      0x12            /* bldtp_t.unitType of an outpost */
#define UT_ARENA        0x17            /* bldtp_t.unitType of an arena */

#define BF2_BRIDGE_NS   0x08            /* bldtp_t.flags2: bridge spanning x-1..x+1 */
#define BF2_BRIDGE_EW   0x10            /* bldtp_t.flags2: bridge spanning y-1..y+1 */
#define BF2_ON_WATER    0x20            /* bldtp_t.flags2: may be placed on any terrain */
#define BF3_RANK        0x80            /* bldtp_t.flags3: the rest is a rank, else a level */

#define CLASS_DWARF     4
#define CLASS_ELF       5

/* +0x1a of an entity: the leader the unit belongs to, NO_PARTY if none. */
#define ENT_PARTY(i)    AGNT_FIELD(&Entities[i].base, entity, 3)
/* The side bit of an entity's generic class. */
#define CLASS_SIDE(i)   (AgntGs[Entities[i].base.gindex].shortName[3])

#define FONT03          FAR_T_AS(font_t, Font03)
#define BIOS_TICKS      (*FAR_T_AS(unsigned long, BDA_DailyTimeCounter))
/* GPopulationLo/Hi hold one long: the common fund. */
#define COMMON_FUND     (*(long far *)&GPopulationLo)
/* GPlayerTitles as [titleIndex - 1][gender]: "Baron ", "Baroness ", ... */
#define TITLE_NAMES     ((char far * (far *)[2])GPlayerTitles)


/* 77eb:0000 */

/* Whether the 2 x 3 block of height points around cell (x, y) - rows y..y+2, columns x..x+1 -
   holds land across the cell: land in the top and bottom rows or both points of the middle
   row, and the middle row not entirely at water level unless every other point is land.
   No caller in the original. */
unsigned char ovc45_landAcrossCell(int x, int y)
{
  int top0;
  int top1;
  int mid0;
  int mid1;
  int bottom0;
  int bottom1;

  top0 = GMapCells[y][x];
  top1 = GMapCells[y][x + 1];
  mid0 = GMapCells[y + 1][x];
  mid1 = GMapCells[y + 1][x + 1];
  bottom0 = GMapCells[y + 2][x];
  bottom1 = GMapCells[y + 2][x + 1];
  if ((((top0 || top1) && (bottom0 || bottom1)) || (mid0 && mid1))
      && (mid0 || mid1 || (top0 && top1 && bottom0 && bottom1))) {
    return 1;
  }
  return 0;
}


/* 77eb:0121 */

/* The building type of the unit on cell (x, y), 0 off the map. */
int ovc45_getUnitType(int x, int y)
{
  if (x >= MAP_W || x < 0 || y >= MAP_H || y < 0) {
    return 0;
  }
  return GUnits[GUnitGrid[x][y]].bldType;
}


/* 77eb:0179 */

/* The GUnits index on cell (x, y), 0 off the map. */
int ovc45_getUnitIndex(int x, int y)
{
  if (x >= MAP_W || x < 0 || y >= MAP_H || y < 0) {
    return 0;
  }
  return GUnitGrid[x][y];
}


/* 77eb:01bb */

/* Among the player's units on the column at (x, y) (x already aligned), the smallest party
   index above partyMin; its entity goes to *entityIndex.  0xffff when there is none. */
unsigned ovc45_nextPartyAt(int partyMin, int x, int y, int far *entityIndex)
{
  unsigned char best;
  unsigned i;

  best = NO_PARTY;
  for (i = 0; i < EntityCount; i++) {
    if (alignUp4(Entities[i].base.x) == x && Entities[i].base.y == y
        && !AgntGs[Entities[i].base.gindex].ai
        && ENT_PARTY(i) > partyMin && ENT_PARTY(i) < best) {
      best = ENT_PARTY(i);
      *entityIndex = i;
    }
  }
  if (best == NO_PARTY) {
    return 0xFFFF;
  }
  return best;
}


/* 77eb:02c1 */

/* Pick the entity on the column at (x, y) the building cursor acts for: one of party
   preferredParty, else one of selectedPartyIndex, else the last one found.  *mixedParties is
   set when units of several parties stand there.  Returns the side bit of the entity's class
   (and makes its party the selected one), or 0 when there is no entity or the column holds a
   computer-controlled unit. */
unsigned char ovc45_findEntityAt(int x, int y, unsigned far *found, unsigned char far *mixedParties,
                                 unsigned char preferredParty)
{
  unsigned i;
  unsigned last;
  unsigned lastParty;
  unsigned selected;

  *mixedParties = 0;
  x = alignUp4(x);
  *found = NO_ENTITY;
  selected = NO_ENTITY;
  last = NO_ENTITY;
  lastParty = 0xFFFF;
  for (i = 0; i < EntityCount; i++) {
    if (alignUp4(Entities[i].base.x) != x) {
      continue;
    }
    if (Entities[i].base.y != y) {
      continue;
    }
    if (AgntGs[Entities[i].base.gindex].ai != 0) {
      return 0;
    }
    if (CLASS_SIDE(i) == -1) {
      continue;
    }
    if (ENT_PARTY(i) == NO_PARTY) {
      continue;
    }
    if (ENT_PARTY(i) == preferredParty) {
      *found = i;
    } else if (ENT_PARTY(i) == selectedPartyIndex) {
      selected = i;
    }
    last = i;
    if (lastParty != 0xFFFF && ENT_PARTY(last) != lastParty) {
      *mixedParties = 1;
    }
    lastParty = ENT_PARTY(last);
  }
  if (*found == NO_ENTITY) {
    if (selected != NO_ENTITY) {
      *found = selected;
    } else if (last != NO_ENTITY) {
      *found = last;
    } else {
      return 0;
    }
  }
  selectedPartyIndex = ENT_PARTY(*found);
  return 1 << CLASS_SIDE(*found);
}


/* 77eb:04d8 */

/* Let the player choose which of the parties on the column at (x, y) to act for.  *entityIndex
   becomes one of that party's units.  Returns the side bit of its class, or 0xff when the
   player cancelled. */
unsigned char ovc45_choosePartyAt(int x, int y, int far *entityIndex)
{
  int units[10];
  char far *names[10];
  int found;
  unsigned char choice;
  int count;
  unsigned party;

  x = alignUp4(x);
  count = 0;
  found = *entityIndex;
  party = 0xFFFF;
  while (count < 10) {
    party = ovc45_nextPartyAt(party, x, y, &found);
    if (party == 0xFFFF) {
      break;
    }
    units[count] = found;
    names[count] = GLeaderSheets[party]->nameText;
    count++;
  }
  if (count <= 1) {
    *entityIndex = found;
    return 1 << CLASS_SIDE(*entityIndex);
  }
  choice = ui_chooseFromList(names, count,
             fmVsprintf("Choose party to build for.  Now building for %s the %s.",
                        GLeaderSheets[ENT_PARTY(*entityIndex)]->nameText,
                        ovc22_className(ENT_PARTY(*entityIndex))));
  if (!choice) {
    return 0xFF;
  }
  *entityIndex = units[choice - 1];
  selectedPartyIndex = ENT_PARTY(*entityIndex);
  return 1 << CLASS_SIDE(*entityIndex);
}


/* 77eb:0683 */

/* 1 when the cell is (partly) under water or holds a bridge. */
unsigned char ovc45_cellWaterOrBridge(int x, int y)
{
  int unit;
  int bldType;

  if (GMapFlags[y + 1][x] & MAPF_WATER) {
    return 1;
  }
  unit = ovc45_getUnitIndex(x, y);
  bldType = GUnits[unit].bldType;
  if (BuildingTypes[bldType].flags2 & (BF2_BRIDGE_NS | BF2_BRIDGE_EW)) {
    return 1;
  }
  return 0;
}


/* 77eb:0708 */

/* 1 when the cell is entirely under water. */
unsigned char ovc45_cellDeepWater(int x, int y)
{
  if ((GMapFlags[y + 1][x] & MAPF_WATER) == MAPF_WATER) {
    return 1;
  }
  return 0;
}


/* 77eb:0742 */

/* 1 when the cell is at least partly under water. */
unsigned char ovc45_cellWater(int x, int y)
{
  if (GMapFlags[y + 1][x] & MAPF_WATER) {
    return 1;
  }
  return 0;
}


/* 77eb:0778 */

/* 0 when a bridge of type bldType at (x, y) would not span water: the three cells along the
   bridge must touch water or another bridge, must not all be deep water, and one of them must
   be water. */
unsigned char ovc45_bridgeNearWater(unsigned char bldType, int x, int y)
{
  if (BuildingTypes[bldType].flags2 & BF2_BRIDGE_EW) {
    if (!ovc45_cellWaterOrBridge(x, y + 1) && !ovc45_cellWaterOrBridge(x, y)
        && !ovc45_cellWaterOrBridge(x, y - 1)) {
      return 0;
    }
    if (ovc45_cellDeepWater(x, y + 1) && ovc45_cellDeepWater(x, y)
        && ovc45_cellDeepWater(x, y - 1)) {
      return 0;
    }
    if (!ovc45_cellWater(x, y + 1) && !ovc45_cellWater(x, y)
        && !ovc45_cellWater(x, y - 1)) {
      return 0;
    }
  }
  if (BuildingTypes[bldType].flags2 & BF2_BRIDGE_NS) {
    if (!ovc45_cellWaterOrBridge(x, y) && !ovc45_cellWaterOrBridge(x - 1, y)
        && !ovc45_cellWaterOrBridge(x + 1, y)) {
      return 0;
    }
    if (ovc45_cellDeepWater(x, y) && ovc45_cellDeepWater(x - 1, y)
        && ovc45_cellDeepWater(x + 1, y)) {
      return 0;
    }
    if (!ovc45_cellWater(x, y) && !ovc45_cellWater(x - 1, y)
        && !ovc45_cellWater(x + 1, y)) {
      return 0;
    }
  }
  return 1;
}


/* 77eb:0904 */

/* The part of the common fund leader `party` may spend: a tenth per rank, all of it from
   rank 10 on. */
long ovc45_fundShare(unsigned char party)
{
  unsigned tenths;
  long share;

  if ((unsigned)GLeaderSheets[party]->rank > 10) {
    tenths = 10;
  } else {
    tenths = GLeaderSheets[party]->rank;
  }
  share = COMMON_FUND * tenths / 10;
  return share;
}


/* 77eb:0976 */

/* The leader's rank as a percentage (rank * 10, at most 100). */
int ovc45_rankPercent(unsigned char party)
{
  int percent;

  if ((unsigned)GLeaderSheets[party]->rank > 10) {
    percent = 100;
  } else {
    percent = GLeaderSheets[party]->rank * 10;
  }
  return percent;
}


/* 77eb:09c1 */

/* The gold leader `party` can spend: its own and its share of the common fund. */
long ovc45_availableGold(unsigned char party)
{
  long gold;

  gold = GLeaderSheets[party]->gold;
  gold += ovc45_fundShare(party);
  return gold;
}


/* 77eb:0a02 */

/* Pay `cost` for leader `party`: from its own gold first, the rest from the common fund (at
   most its share of it). */
void ovc45_payFromGold(unsigned char party, long cost)
{
  long share;

  if (GLeaderSheets[party]->gold >= cost) {
    GLeaderSheets[party]->gold -= cost;
    return;
  }
  cost -= GLeaderSheets[party]->gold;
  GLeaderSheets[party]->gold = 0;
  share = ovc45_fundShare(party);
  if (cost >= share) {
    COMMON_FUND -= share;
  } else {
    COMMON_FUND -= cost;
  }
}


/* 77eb:0aea */

/* 1 when a building may occupy cell (x, y): the terrain allows it, and neither a construction
   site, a unit nor a wider building to the left covers it. */
unsigned char ovc45_cellFreeForBuilding(int x, int y)
{
  unsigned char bldType;

  if (!(unsigned char)constr_checkPlacement(x, y)) {
    return 0;
  }
  if (bldrec_findRecordAt(x, y) != -1) {
    return 0;
  }
  if (ovc45_getUnitType(x, y) != 0) {
    return 0;
  }
  bldType = ovc45_getUnitType(x - 1, y);
  if (BuildingTypes[bldType].size >= 2) {
    return 0;
  }
  bldType = ovc45_getUnitType(x - 2, y);
  if (BuildingTypes[bldType].size >= 3) {
    return 0;
  }
  bldType = ovc45_getUnitType(x - 3, y);
  if (BuildingTypes[bldType].size >= 4) {
    return 0;
  }
  return 1;
}


/* 77eb:0bc1 */

/* The title index at which the player's next outpost becomes available, 0 when no more are. */
unsigned char ovc45_nextOutpostRank(void)
{
  unsigned char leader;

  leader = manage_findFirstLeader();
  if (leader == NO_PARTY) {
    return 0;
  }
  if (GLeaderSheets[leader]->titleIndex < 4) {
    return 4;
  }
  if (GLeaderSheets[leader]->titleIndex < 9) {
    return GLeaderSheets[leader]->titleIndex + 1;
  }
  return 0;
}


/* 77eb:0c36 */

/* 1 when bldType is an arena and the player already has one, built or under construction. */
unsigned char ovc45_arenaExists(unsigned char bldType)
{
  unsigned char type;
  unsigned char owner;
  unsigned unit;
  unsigned rec;

  if (BuildingTypes[bldType].unitType != UT_ARENA) {
    return 0;
  }
  for (unit = FIRST_BUILDING; unit < GUnitCount; unit++) {
    type = GUnits[unit].bldType;
    owner = GUnits[unit].unitType;
    if (BuildingTypes[type].unitType == UT_ARENA && owner != NO_PARTY
        && !GLeaderSheets[owner]->faction) {
      return 1;
    }
  }
  for (rec = 0; rec < GRecordCount; rec++) {
    owner = GRecords[rec].party;
    type = GRecords[rec].bldType;
    if (BuildingTypes[type].unitType == UT_ARENA && owner != NO_PARTY
        && !GLeaderSheets[owner]->faction) {
      return 1;
    }
  }
  return 0;
}


/* 77eb:0d61 */

/* The menu for placing the selected building type of entity entityIndex's leader at (x, y):
   describes the building and why it cannot go there, or what it costs, and offers Place,
   Change Building, Change Party (when allowPartyChange) and Done. */
void ovc45_placementMenu(int x, int y, int entityIndex, unsigned char partyChoice,
                         char allowPartyChange)
{
  char far *items[10];
  char text[712];
  char name[80];
  char line[160];
  unsigned char col;
  unsigned char bldType;
  unsigned char party;
  unsigned char choice;
  unsigned char done;
  unsigned char rejected;
  unsigned char onScreen;
  unsigned char codes[10];
  int count;

  col = x - (alignUp4(x) - 2);
  done = 0;
  do {
    party = ENT_PARTY(entityIndex);
    bldType = bldng_strangeChar(GLeaderSheets[party]->buildType[0]);
    if (BuildingTypes[bldType].description != 0) {
      stsprintf(text, BuildingTypes[bldType].description,
                ovc15_copyTextCapitalized(BuildingTypes[bldType].name));
    } else {
      stsprintf(text, "%s:", ovc15_copyTextCapitalized(BuildingTypes[bldType].name));
    }
    count = 0;
    rejected = 0;
    if (ovc45_arenaExists(bldType)) {
      strcat(text, " You can only place a single arena.");
      rejected = 1;
    } else if (!ovc45_bridgeNearWater(bldType, x, y)) {
      strcat(text, " Bridges must be near water's edge.");
      rejected = 1;
    } else if (!bldng_textArena(bldType, party)) {
      if (BuildingTypes[bldType].unitType == UT_OUTPOST) {
        if (ovc45_nextOutpostRank()) {
          strcat(text, stsprintf(line, " Next outpost available at rank %s.",
                                 TITLE_NAMES[ovc45_nextOutpostRank() - 1][0]));
        } else {
          strcat(text, " No more outposts are available.");
        }
      } else if (BuildingTypes[bldType].flags3 & BF3_RANK) {
        strcat(text, stsprintf(line, " Requires a rank of %s.",
                               TITLE_NAMES[(BuildingTypes[bldType].flags3 & 0x7F) - 1][0]));
      } else {
        strcat(text, stsprintf(line, " Requires a unit of level %d.",
                               BuildingTypes[bldType].flags3));
      }
      rejected = 1;
    } else if (BuildingTypes[bldType].size == 4
               && (!ovc45_cellFreeForBuilding(x - col, y)
                   || !ovc45_cellFreeForBuilding(x - col + 1, y)
                   || !ovc45_cellFreeForBuilding(x - col + 2, y)
                   || !ovc45_cellFreeForBuilding(x - col + 3, y))) {
      strcat(text, stsprintf(line, " Location is too narrow for %s.",
                             BuildingTypes[bldType].name));
      rejected = 1;
    } else if (BuildingTypes[bldType].size == 2
               && (col == 3 || ovc45_cellFreeForBuilding(x + 1, y) == 0)
               && (col == 0 || ovc45_cellFreeForBuilding(x - 1, y) == 0)) {
      strcat(text, stsprintf(line, " Location is too narrow for a %s.",
                             BuildingTypes[bldType].name));
      rejected = 1;
    } else if (ovc45_wallAwayFromLand(BuildingTypes[bldType].flags, x, y)) {
      strcat(text, " Walls must be near land.");
      rejected = 1;
    } else if (BuildingTypes[bldType].kind != 2 && BuildingTypes[bldType].flags != 1
               && BuildingTypes[bldType].flags != 2 && !attact_twoCellsClear(x, y)) {
      strcpy(text, "Buildings cannot be placed over water.");
      rejected = 1;
    } else if ((unsigned char)constr_checkPlacement(x, y) == 0
               && !(BuildingTypes[bldType].flags2 & BF2_ON_WATER)
               && BuildingTypes[bldType].flags == 0) {
      strcpy(text, "This location is unsuitable for buildings.");
      rejected = 1;
    } else {
      strcat(text + strlen(text),
             stsprintf(line, " It will cost %s the %s %d gp. ",
                       ovc45_fitText(name, GLeaderSheets[party]->nameText, FONT03, 0x55, 3),
                       ovc22_className(ENT_PARTY(entityIndex)),
                       BuildingTypes[bldType].cost));
    }

    if (!rejected
        && ((unsigned char)constr_checkPlacement(x, y)
            || (BuildingTypes[bldType].flags2 & BF2_ON_WATER)
            || BuildingTypes[bldType].flags != 0)) {
      items[count] = "Place";
      codes[count] = 1;
      count++;
    }
    items[count] = "Change Building";
    codes[count] = 2;
    count++;
    if (allowPartyChange) {
      items[count] = "Change Party";
      codes[count] = 3;
      count++;
    }
    items[count] = "Done";
    codes[count] = 4;
    count++;

    goldPartyIndex = party;
    choice = ui_chooseFromList(items, count, text);
    goldPartyIndex = NO_PARTY;
    if (choice != 0) {
      choice = codes[choice - 1];
    }
    done = 0;
    switch (choice) {
    case 0:
    case 4:
      done = 1;
      break;
    case 1:
      if (ovc45_availableGold(party) < BuildingTypes[bldType].cost) {
        say(stsprintf(line, "Party member %s doesn't have enough gold to construct a %s.",
                      GLeaderSheets[party]->nameText, BuildingTypes[bldType].name));
        TextBlitCycle = BIOS_TICKS;
        inputUpdate(MessageDelay * 2 + 36);
      } else if (GRecordCount >= MAX_RECORDS) {
        say("Too many construction sites.");
        TextBlitCycle = BIOS_TICKS;
        inputUpdate(MessageDelay * 2 + 36);
      } else {
        if (BuildingTypes[bldType].size == 2
            && (col == 3 || ovc45_cellFreeForBuilding(x + 1, y) == 0)
            && col != 0 && ovc45_cellFreeForBuilding(x - 1, y)) {
          x--;
        }
        if (BuildingTypes[bldType].size == 4) {
          x -= col;
        }
        if (BuildingTypes[bldType].flags2 & BF2_ON_WATER) {
          play_sfx(0x56, 0);
        } else {
          play_sfx(0x4F, 0);
        }
        ovc45_payFromGold(party, BuildingTypes[bldType].cost);
        createConstructionRecordFar(bldng_randomStrangeChar(GLeaderSheets[party]->buildType[0]),
                                    x, y, &onScreen, ENT_PARTY(entityIndex));
        done = 1;
      }
      break;
    case 2:
      bldng_selectBuildingType(party);
      break;
    case 3:
      partyChoice = ovc45_choosePartyAt(x, GfxRndSeed2, &entityIndex);
      if (partyChoice == 0xFF) {
        done = 1;
      }
      break;
    }
  } while (!done);
}


/* 77eb:16b2 */

/* Whether a mineral search by entity entityIndex's leader finds anything: 4 in 5 for a
   dwarf, 1 in 3 for an elf, else 1 in 2. */
unsigned char ovc45_rollMinerals(int entityIndex)
{
  if (ENT_PARTY(entityIndex) == NO_PARTY) {
    return 0;
  }
  switch (GLeaderSheets[ENT_PARTY(entityIndex)]->cls) {
  case CLASS_ELF:
    if (randBelow(3) < 1) {
      return 1;
    }
    return 0;
  case CLASS_DWARF:
    if (randBelow(5) < 4) {
      return 1;
    }
    return 0;
  default:
    if (randBelow(4) < 2) {
      return 1;
    }
    return 0;
  }
}


/* 77eb:1754 */

/* The menu of an empty building site at (x, GfxRndSeed2): search it for minerals (which turns
   it into a mine or clears it), remove it, change party or leave. */
void ovc45_excavateMenu(char allowPartyChange, unsigned char bldType, int entityIndex, int x,
                        unsigned char far *onScreen)
{
  char far *items[10];
  char prompt[512];
  char name[80];
  unsigned char partyChoice;
  unsigned char done;
  unsigned char choice;
  char far *confirm[2];
  unsigned char codes[10];
  int count;

  count = 0;
  items[count] = "Excavate";
  codes[count] = 1;
  count++;
  if (BuildingTypes[bldType].action != 0) {
    items[count] = BuildingTypes[bldType].action;
  } else {
    items[count] = "Remove";
  }
  codes[count] = 2;
  count++;
  if (allowPartyChange) {
    items[count] = "Change party";
    codes[count] = 3;
    count++;
  }
  items[count] = "Done";
  codes[count] = 4;
  count++;
  done = 0;
  do {
    strcpy(prompt,
           fmVsprintf("%s: Search this location for minerals?  Active party is %s the %s.",
                      ovc15_copyTextCapitalized(BuildingTypes[bldType].name),
                      ovc45_fitText(name, GLeaderSheets[ENT_PARTY(entityIndex)]->nameText,
                                    FONT03, 0x55, 3),
                      ovc22_className(ENT_PARTY(entityIndex))));
    goldPartyIndex = ENT_PARTY(entityIndex);
    choice = ui_chooseFromList(items, count, prompt);
    goldPartyIndex = NO_PARTY;
    if (choice != 0) {
      choice = codes[choice - 1];
    }
    if (choice == 1) {
      if (!ovc45_rollMinerals(entityIndex)) {
        play_sfx(0x2F, 0);
        say("No minerals were found.");
        createConstructionRecordFar(0, x, GfxRndSeed2, onScreen, ENT_PARTY(entityIndex));
      } else if (!randBelow(16)) {
        play_sfx(0x2A, 0);
        say("Gems discovered.");
        createConstructionRecordFar(0x72, x, GfxRndSeed2, onScreen, ENT_PARTY(entityIndex));
      } else if (randBelow(4)) {
        play_sfx(0x2A, 0);
        say("Iron deposits discovered.");
        createConstructionRecordFar(0x70, x, GfxRndSeed2, onScreen, ENT_PARTY(entityIndex));
      } else {
        play_sfx(0x2B, 0);
        say("Gold discovered.");
        createConstructionRecordFar(0x71, x, GfxRndSeed2, onScreen, ENT_PARTY(entityIndex));
      }
      inputUpdate(MessageDelay * 2 + 18);
      done = 1;
    } else if (choice == 2) {
      confirm[0] = "Remove";
      confirm[1] = "No";
      choice = ui_chooseFromList(confirm, 2,
                 fmVsprintf("Remove %s permanently. Are you sure?", BuildingTypes[bldType].name));
      if (choice == 1) {
        createConstructionRecordFar(0, x, GfxRndSeed2, onScreen, ENT_PARTY(entityIndex));
      }
      done = 1;
    } else if (choice == 3) {
      partyChoice = ovc45_choosePartyAt(x, GfxRndSeed2, &entityIndex);
      if (partyChoice == 0xFF) {
        done = 1;
      }
    } else if (choice == 4 || !choice) {
      done = 1;
    }
  } while (!done);
}


/* 77eb:1ba2 */

/* 1 when `count` things take the plural noun. */
unsigned char ovc45_isPlural(int count)
{
  if (count == 1) {
    return 0;
  }
  return 1;
}


/* 77eb:1bb3 */

/* The menu of a tree at (x, GfxRndSeed2): claim it as a forest (a building of the party's
   kind), fell it for a tenth of its value in gold, change party or leave. */
void ovc45_treeMenu(char allowPartyChange, unsigned char bldType, int entityIndex, int x,
                    unsigned char far *onScreen)
{
  char far *items[10];
  char prompt[512];
  char name[80];
  unsigned value;
  unsigned income;
  unsigned food;
  unsigned savedExpinc;
  unsigned char forest;
  unsigned char party;
  unsigned char partyChoice;
  unsigned char done;
  unsigned char codes[10];
  unsigned char choice;
  int count;

  value = BuildingTypes[bldType].cost / 10;
  count = 0;
  items[count] = "Claim";
  codes[count] = 1;
  count++;
  if (BuildingTypes[bldType].action != 0) {
    items[count] = BuildingTypes[bldType].action;
  } else {
    items[count] = "Chop down";
  }
  codes[count] = 2;
  count++;
  if (allowPartyChange) {
    items[count] = "Change party";
    codes[count] = 3;
    count++;
  }
  items[count] = "Done";
  codes[count] = 4;
  count++;
  done = 0;
  do {
    strcpy(prompt,
           fmVsprintf("%s: Claim this tree? Harvest value is %d gold. Active party is %s the %s.",
                      ovc15_copyTextCapitalized(BuildingTypes[bldType].name), value,
                      ovc45_fitText(name, GLeaderSheets[ENT_PARTY(entityIndex)]->nameText,
                                    FONT03, 0x55, 3),
                      ovc22_className(ENT_PARTY(entityIndex))));
    goldPartyIndex = ENT_PARTY(entityIndex);
    choice = ui_chooseFromList(items, count, prompt);
    goldPartyIndex = NO_PARTY;
    if (choice != 0) {
      choice = codes[choice - 1];
    }
    if (choice == 1) {
      play_sfx(0x56, 0);
      if (BuildingTypes[bldType].resource != 0) {
        forest = bldType;
      } else if (CLASS_SIDE(entityIndex) == 5) {
        forest = bldType + 0x18;
      } else {
        forest = bldType + 6;
      }
      savedExpinc = (unsigned char)BuildingTypes[forest].expinc;
      BuildingTypes[forest].expinc = 1;
      createConstructionRecord(forest, x, GfxRndSeed2, onScreen, ENT_PARTY(entityIndex), 0);
      BuildingTypes[forest].expinc = savedExpinc;
      food = ovc22_buildingFoodOutput(forest, ENT_PARTY(entityIndex), x, GfxRndSeed2);
      income = ovc22_seasonalIncome(forest, ENT_PARTY(entityIndex), x, GfxRndSeed2);
      say(fmVsprintf("Forest claimed. This forest creates %d gold of income and feeds %d %s.",
                     income, food, PersonWordPtrs[ovc45_isPlural(food)]));
      inputUpdate(MessageDelay * 2);
      done = 1;
    } else if (choice == 2) {
      play_sfx(0x30, 0);
      createConstructionRecordFar(0, x, GfxRndSeed2, onScreen, ENT_PARTY(entityIndex));
      done = 1;
      party = ENT_PARTY(entityIndex);
      GLeaderSheets[party]->gold += value;
      if (GLeaderSheets[party]->gold > GLeaderSheets[party]->vaultStorage) {
        GLeaderSheets[party]->gold = GLeaderSheets[party]->vaultStorage;
      }
      say(stsprintf(name, "Tree cut down. %d gold obtained.", value));
      inputUpdate(MessageDelay * 2);
    } else if (choice == 3) {
      partyChoice = ovc45_choosePartyAt(x, GfxRndSeed2, &entityIndex);
      if (partyChoice == 0xFF) {
        done = 1;
      }
    } else if (choice == 4 || !choice) {
      done = 1;
    }
  } while (!done);
}


/* 77eb:20e8 */

/* The type of the building covering column *x of the cursor row, scanning up to three cells to
   the left; *x is moved to the building's first column.  0 when there is none. */
unsigned char ovc45_buildingAtColumn(int far *x)
{
  unsigned char bldType;
  unsigned char back;

  for (back = 0; back < 4; back++) {
    bldType = ovc45_getUnitType(*x - back, GfxRndSeed2);
    if (bldType != 0) {
      if (BuildingTypes[bldType].size <= back) {
        bldType = 0;
      } else {
        *x -= back;
      }
      return bldType;
    }
  }
  return 0;
}


/* 77eb:215a */

/* The water level of cell (x, y): 0 dry, 1 partly under water, 2 under water (or off the
   map). */
unsigned char ovc45_waterLevelAt(int x, int y)
{
  if (x < 0 || y < 0 || x + 1 >= MAP_W || y + 1 >= MAP_H) {
    return 2;
  }
  if ((GMapFlags[y][x] & MAPF_WATER) == MAPF_WATER) {
    return 2;
  }
  if (GMapFlags[y][x] & MAPF_WATER) {
    return 1;
  }
  return 0;
}


/* 77eb:21d3 */

/* value scaled by level / 8. */
unsigned char ovc45_scaleByLevel(unsigned char level, unsigned char value)
{
  return (unsigned)((unsigned)level * value) >> 3;
}


/* 77eb:21f1 */

/* Show the land info of the panel button under screen point (x, y), if any. */
unsigned char ovc45_showLandInfo(int x, int y)
{
  if (video_pointInButton(x, y)) {
    land_info((x - 9u) / 0x30);
    return 1;
  }
  return 0;
}


/* 77eb:2226 */

/* 1 when `party` is a leader of the player's side. */
unsigned char ovc45_isPlayerParty(unsigned char party)
{
  if (party == NO_PARTY) {
    return 0;
  }
  if (GLeaderSheets[party]->faction != 0) {
    return 0;
  }
  return 1;
}


/* 77eb:2257 */

/* The label of a building's yearly gold: a cost when it is not positive. */
char far *ovc45_costOrIncomeLabel(int amount)
{
  if (amount <= 0) {
    return "Maintenance cost is";
  }
  return "Income created is";
}


/* 77eb:226e */

/* src if it fits maxWidth pixels in `font`, else a copy in dest cut short with ".." (mode 2)
   or "...". */
char far *ovc45_fitText(char far *dest, char far *src, font_t far *font, unsigned maxWidth,
                        char mode)
{
  int dotsWidth;
  int width;
  int i;

  if (font_textWidth(src, font) <= maxWidth) {
    return src;
  }
  if (mode == 2) {
    dotsWidth = font_textWidth("..", font);
  } else {
    dotsWidth = font_textWidth("...", font);
  }
  width = 0;
  for (i = 0; src[i] != 0 && dotsWidth + width + font->widths[src[i] - ' '] <= (int)maxWidth;
       i++) {
    width += font->widths[src[i] - ' '];
    dest[i] = src[i];
  }
  dest[i++] = '.';
  dest[i++] = '.';
  if (mode != 2) {
    dest[i++] = '.';
  }
  dest[i++] = 0;
  return dest;
}


/* 77eb:234a */

/* 1 when a wall of kind `mode` (bldtp_t.flags 1 or 2) at (x, y) would stand in the water
   rather than at the shore: mode 1 looks at the water triangle on its side of the cell, mode 2
   at the cell's first triangle in rows y and y+1 and the second triangle of the cells to the
   left. */
unsigned char ovc45_wallAwayFromLand(char mode, int x, int y)
{
  unsigned flags;

  if (mode == 1) {
    flags = GMapFlags[y + 1][x];
    if ((flags & MAPF_FLIPPED) == 0) {
      if (flags & MAPF_WATER1) {
        return 1;
      }
    } else {
      if (flags & MAPF_WATER2) {
        return 1;
      }
    }
  } else if (mode == 2) {
    flags = GMapFlags[y + 1][x];
    if ((flags & MAPF_WATER1) == 0) {
      return 0;
    }
    flags = GMapFlags[y][x];
    if ((flags & MAPF_WATER1) == 0) {
      return 0;
    }
    flags = GMapFlags[y + 1][x - 1];
    if ((flags & MAPF_WATER2) == 0) {
      return 0;
    }
    flags = GMapFlags[y][x - 1];
    if ((flags & MAPF_WATER2) == 0) {
      return 0;
    }
    return 1;
  }
  return 0;
}
