/*
 * leader.c, overlay 18 - the leader cursor prompt and stronghold placement.
 * original: 48ac:0000 - 48ac:1318 (9 functions)
 *
 * During set-up the player places a stronghold for each party leader with the map cursor
 * (GViewMapX, GViewMapY).  showLeaderView prompts for the cell under the cursor,
 * placeStronghold validates the site and founds the stronghold, and spawnLeaderParty puts the
 * leader's figures on the map.  setCellUnit maintains the unit standing on one map cell.
 */
#include "recovered.h"

#define VGA_SEG             0xA000u
#define SCREEN_W            320
#define PROMPT_OFS          (156 * SCREEN_W + 6)    /* screen position of the prompt graphics */

#define MAX_LEADER_DIST     0x1e    /* a later stronghold must be this close to an own one */
#define MAIN_STRONGHOLD     2       /* placeStronghold kind of the main (baron's) stronghold */

#define FIRST_CELL_UNIT     0xf8    /* GUnits slots below this are reserved */
#define MAX_CELL_UNITS      0x4b0
#define MAP_W               148
#define MAP_H               60
#define CELL_UNIT_FLAGS     0x3fff  /* GMapFlags bits kept when the cell unit changes */

/* The far pointer stored as an ofs word followed by its seg word. */
#define CUT(ofsWord)        (*(stg_t far * far *)&(ofsWord))

/* Building type of a class's secondary stronghold (unsigned). */
#define CLASS_STRONGHOLD_TYPE(g)    ((unsigned char)AgntGs[g].strongholdType)


/* 48ac:0000 */

void leader_blitTriangles(void)
{
  blitLoadRleGfx(CUT(trianglsCut4Ofs), MK_FP(VGA_SEG, PROMPT_OFS));
  trianglesShown = 1;
}


/* 48ac:0027 */

void leader_blitPanelIfNotRunning(void)
{
  if (!GameRunning) {
    blitLoadRleGfx(CUT(nwpanel1Cut4Ofs), MK_FP(VGA_SEG, PROMPT_OFS));
  }
}


/* 48ac:0051 */

/* Prompt for the cell under the cursor: "View <leader>." on a placed leader, "Place <leader>."
   while a leader waits for its stronghold, otherwise the request to create the next leader. */
void leader_showLeaderView(void)
{
  char far *name;
  unsigned char factionCounts[2];
  int16_t i;

  trianglesShown = 0;
  if (MsgShown != 0 || GameRunning != 0) {
    MsgShown = 0;
  } else {
    _fmemset(factionCounts, 0, 2);
    for (i = 0; i < GLeaderCount; i++) {
      if (GLeaderSheets[i]->active != 0) {
        factionCounts[GLeaderSheets[i]->faction]++;
        if (GLeaderSheets[i]->x == GViewMapX && GLeaderSheets[i]->y == GViewMapY) {
          if (!draw_textArena()) {
            return;
          }
          name = GLeaderSheets[i]->nameText;
          if (!GameRunning) {
            say(fmVsprintf("View %s.", name));
          }
          leader_blitTriangles();
          return;
        }
      }
    }
    if (PartyCount != 0) {
      name = GLeaderSheets[PartyCount - 1]->nameText;
      if (canPlaceStronghold()) {
        say(fmVsprintf("Place %s.", name));
      } else {
        say(fmVsprintf("View %s. (Cannot place)", name));
      }
      trianglesShown = 1;
      leader_blitTriangles();
      return;
    }
    if (CurPartySlot < PartySize) {
      if (!GameRunning) {
        if (!CurPartySlot) {
          say("Create baron or baroness.");
        } else {
          say("Create party member.");
        }
      }
      trianglesShown = 1;
      leader_blitTriangles();
      return;
    }
  }
  leader_blitPanelIfNotRunning();
}


/* 48ac:0251 */

/* Spawn the escort figure of leader `partyIndex`: a random one of four figures when the leader's
   class has flags3 bit 0x800, otherwise one chosen by `tier`.  With `mode` 2 the escort gets
   animation frame 10, otherwise the leader sheet's byte +0xa4. */
void spawnLeaderEscort(int16_t x, int16_t y, int16_t destX, int16_t destY, unsigned char tier,
                       unsigned char partyIndex, unsigned char mode)
{
  unsigned char gindex;
  unsigned char cls;

  cls = GLeaderSheets[partyIndex]->classStr;
  if (AgntGs[cls].flags3 & 0x800) {
    switch (randBelow(5)) {
    case 0:
      gindex = 0x13;
      break;
    case 1:
      gindex = 0x19;
      break;
    case 2:
      gindex = 6;
      break;
    case 3:
      gindex = 0x1a;
      break;
    case 4:
      gindex = 0x1a;
      break;
    }
    if (mode == 2) {
      sprite_spawnEntity(x, y, destX, destY, gindex, 10, partyIndex);
    } else {
      sprite_spawnEntity(x, y, destX, destY, gindex, GLeaderSheets[partyIndex]->squadLimit,
                        partyIndex);
    }
  } else {
    if (tier <= 5) {
      gindex = 6;
    } else if (tier <= 10) {
      gindex = 0x19;
    } else {
      gindex = 0x13;
    }
    sprite_spawnEntity(x, y, destX, destY, gindex, GLeaderSheets[partyIndex]->squadLimit, partyIndex);
  }
}


/* 48ac:0382 */

/* Put the figures of leader `partyIndex` on the map at the leader's cell, walking to
   (destX, destY): the class's figure (class 0 gets figures 0 and 5 in random order, the second
   one only half of the time; a monster leader its own agent unless flags3 bit 0x800), then the
   escort when the class record has flags2 bit 0x8000. */
void spawnLeaderParty(unsigned char partyIndex, int16_t destX, int16_t destY, unsigned char mode)
{
  unsigned char cls;
  int16_t x;
  int16_t y;
  char_sheet_t far *sheet;

  sheet = GLeaderSheets[partyIndex];
  x = sheet->x;
  y = sheet->y;
  switch (sheet->cls) {
  case CLASS_FIGHTER:
    if (!randBelow(2)) {
      sprite_spawnEntity(x, y, destX, destY, 0, 1, partyIndex);
      if (!randBelow(2)) {
        sprite_spawnEntity(x, y, destX, destY, 5, 1, partyIndex);
      }
    } else {
      sprite_spawnEntity(x, y, destX, destY, 5, 1, partyIndex);
      if (!randBelow(2)) {
        sprite_spawnEntity(x, y, destX, destY, 0, 1, partyIndex);
      }
    }
    break;
  case CLASS_MAGE:
    sprite_spawnEntity(x, y, destX, destY, 1, 1, partyIndex);
    break;
  case CLASS_CLERIC:
    sprite_spawnEntity(x, y, destX, destY, 2, 1, partyIndex);
    break;
  case CLASS_THIEF:
    sprite_spawnEntity(x, y, destX, destY, 3, 1, partyIndex);
    break;
  case CLASS_DWARF:
    sprite_spawnEntity(x, y, destX, destY, 10, 1, partyIndex);
    break;
  case CLASS_ELF:
    sprite_spawnEntity(x, y, destX, destY, 8, 1, partyIndex);
    break;
  case CLASS_HALFLING:
    sprite_spawnEntity(x, y, destX, destY, 11, 1, partyIndex);
    break;
  case NO_CLASS:
    cls = sheet->classStr;
    if (!(AgntGs[cls].flags3 & 0x800)) {
      if (mode) {
        sprite_spawnEntity(x, y, destX, destY, sheet->classStr, 1, partyIndex);
      } else {
        sprite_spawnEntity(x, y, destX, destY, sheet->classStr, 1, partyIndex);
      }
    }
    break;
  }
  if (AgntGs[sheet->classStr].flags2 & 0x8000) {
    spawnLeaderEscort(x, y, destX, destY, 1, partyIndex, mode);
  }
}


/* 48ac:05f2 */

/* Found the stronghold of the leader being placed (GLeaderSheets[PartyCount - 1]) at the cursor,
   or say why it cannot be placed there.  `kind` is MAIN_STRONGHOLD for the baron's stronghold
   (four cells wide), otherwise the stronghold kind stored in the leader sheet. */
void placeStronghold(char kind)
{
  uint16_t bestDist;
  unsigned char flag;
  char far *unsuitable[3] = {
    "Strongholds cannot be placed on rivers.",
    "Strongholds cannot be placed over seas.",
    "The ground is too steep.."
  };
  uint16_t i;
  uint16_t dist;

  for (i = 0; i < EntityCount; i++) {
    if (AgntGs[Entities[i].gindex].ai != SIDE_PLAYER &&
        alignUp4(Entities[i].x) == alignUp4(GViewMapX) &&
        Entities[i].y == GViewMapY) {
      stats_openCastlePanel();
      say("A fortress cannot be placed among enemy units.");
      MsgShown = 1;
      return;
    }
  }
  for (i = 0; (int16_t)i < GLeaderCount; i++) {
    if (GLeaderSheets[i]->active != 0 && GLeaderSheets[i]->x == GViewMapX &&
        GLeaderSheets[i]->y == GViewMapY) {
      stats_openCastlePanel();
      say("Cannot place another fortress here.");
      MsgShown = 1;
      return;
    }
  }
  if (kind == MAIN_STRONGHOLD) {
    if (!constr_checkPlacement(GViewMapX + -2, GViewMapY) ||
        !constr_checkPlacement(GViewMapX - 1, GViewMapY) ||
        !constr_checkPlacement(GViewMapX, GViewMapY) ||
        !constr_checkPlacement(GViewMapX + 1, GViewMapY)) {
      stats_openCastlePanel();
      say(fmVsprintf("This location is unsuitable for a main stronghold.  %s",
                     unsuitable[placementStatus - 1]));
      MsgShown = 1;
      return;
    }
  } else {
    if (!constr_checkPlacement(GViewMapX - 1, GViewMapY) ||
        !constr_checkPlacement(GViewMapX, GViewMapY)) {
      stats_openCastlePanel();
      say(fmVsprintf("This location is unsuitable.  %s", unsuitable[placementStatus - 1]));
      MsgShown = 1;
      return;
    }
  }
  if (!draw_textArena()) {
    stats_openCastlePanel();
    say("Your stronghold is too far away.");
    MsgShown = 1;
    return;
  }
  if (CurPartySlot > 1) {
    bestDist = 0xffff;
    for (i = 0; (int16_t)i < GLeaderCount; i++) {
      if (GLeaderSheets[i]->active != 0 && !GLeaderSheets[i]->faction) {
        dist = abs(GLeaderSheets[i]->x - GViewMapX) + abs(GLeaderSheets[i]->y - GViewMapY);
        if (dist < bestDist) {
          bestDist = dist;
        }
      }
    }
    if (bestDist > MAX_LEADER_DIST) {
      stats_openCastlePanel();
      say("Your stronghold is too far away.");
      MsgShown = 1;
      return;
    }
  }
  GLeaderSheets[PartyCount - 1]->x = GViewMapX;
  GLeaderSheets[PartyCount - 1]->y = GViewMapY;
  GLeaderSheets[PartyCount - 1]->active = 1;
  GLeaderSheets[PartyCount - 1]->partySlot = CurPartySlot - 1;
  if (kind == MAIN_STRONGHOLD) {
    GLeaderSheets[PartyCount - 1]->strongholdKind = 1;
    createConstructionRecordFar(BT_MAIN_CASTLE, GViewMapX + -2, GViewMapY, &flag,
                                PartyCount - 1);
    spawnLeaderParty(PartyCount - 1, GViewMapX, GViewMapY, 0);
    party_spawnLeaderUnit(PartyCount - 1, &flag);
  } else {
    GLeaderSheets[PartyCount - 1]->strongholdKind = kind;
    createConstructionRecordFar(CLASS_STRONGHOLD_TYPE(GLeaderSheets[PartyCount - 1]->classStr),
                                GViewMapX - 1, GViewMapY, &flag, PartyCount - 1);
    spawnLeaderParty(PartyCount - 1, GViewMapX, GViewMapY, 0);
  }
  if (Difficulty >= DIFF_HOSTILE) {
    party_spawnLeaderUnit(PartyCount - 1, &flag);
  }
  party_recomputePartyStats(PartyCount - 1);
  PartyCount = 0;
  manage_mapPartySlots();
  stats_openCastlePanel();
  unit_markVisibility();
  say("");
  if (!PlayerIndex) {
    waves_nextWave(2);
  }
}


/* 48ac:0bf4 */

/* Make building type `bldType` (with unit type `unitType`) the unit on map cell (x, y), or clear
   the cell when `bldType` is 0, and update the cell's flag bits.  A new unit takes the first free
   GUnits slot; when the table is full a random slot is reused.  Returns the slot (undefined when
   a cell without a unit is cleared). */
uint16_t setCellUnit(int16_t x, int16_t y, unsigned char bldType, unsigned char unitType)
{
  uint16_t slot;
  uint16_t start;
  uint16_t row;
  uint16_t col;

  if (bldType != 0) {
    if ((uint16_t)GUnitGrid[x][y] >= FIRST_CELL_UNIT) {
      slot = GUnitGrid[x][y];
    } else {
      for (slot = FIRST_CELL_UNIT; slot < GUnitCount; slot++) {
        if (!GUnits[slot].bldType) {
          break;
        }
      }
      if (slot >= GUnitCount) {
        if (GUnitCount + 1 < MAX_CELL_UNITS) {
          GUnitCount++;
        } else {
          slot = randBelow(MAX_CELL_UNITS - FIRST_CELL_UNIT) + FIRST_CELL_UNIT;
          start = slot;
          /* The original tests BuildingTypes[slot] here (not GUnits[slot]), reading past the
             end of the 248-entry table. */
          do {
            if ((BuildingTypes[slot].flags2 & (BLDF2_TREE | BLDF2_FARM)) || BuildingTypes[slot].unitType == BCAT_HOUSE ||
                BuildingTypes[slot].unitType == BCAT_INN) {
              break;
            }
            slot++;
            if (slot >= MAX_CELL_UNITS) {
              slot = FIRST_CELL_UNIT;
            }
          } while (start != slot);
          for (row = 0; row < MAP_W; row++) {
            for (col = 0; col < MAP_H; col++) {
              if (GUnitGrid[row][col] == slot) {
                GUnitGrid[row][col] = 0;
              }
            }
          }
        }
      }
    }
    GUnits[slot].bldType = bldType;
    GUnits[slot].level = 8;
    GUnits[slot].owner = unitType;
    GUnits[slot].x = x;
    GUnits[slot].y = y;
    GUnitGrid[x][y] = slot;
    GMapFlags[y][x] = GMapFlags[y][x] & CELL_UNIT_FLAGS | BuildingTypes[bldType].flags << 14;
    if (BuildingTypes[bldType].flags2 & BLDF2_MINE) {
      switch (constr_placementQuality(x, y)) {
      default:
        GUnits[slot].timer = randBelow(20) + 15;
        break;
      case 3:
        GUnits[slot].timer = randBelow(40) + 30;
        break;
      case 4:
        GUnits[slot].timer = randBelow(80) + 60;
        break;
      }
    } else {
      GUnits[slot].timer = 0;
    }
  } else {
    if ((uint16_t)GUnitGrid[x][y] >= FIRST_CELL_UNIT) {
      slot = GUnitGrid[x][y];
      GUnits[slot].bldType = 0;
      GUnits[slot].level = 8;
      GUnits[slot].owner = 0xff;
      GUnitGrid[x][y] = 0;
    } else {
      GUnitGrid[x][y] = 0;
    }
    GMapFlags[y][x] &= CELL_UNIT_FLAGS;
  }
  return slot;
}


/* 48ac:1022 */

/* Whether an entity stands on map cell (x, y) (x compared after alignUp4). */
bool isEntityAtCell(int16_t x, int16_t y)
{
  uint16_t alignedX;
  uint16_t i;

  alignedX = alignUp4(x);
  for (i = 0; i < EntityCount; i++) {
    if (alignUp4(Entities[i].x) == alignedX && Entities[i].y == y) {
      return 1;
    }
  }
  return 0;
}


/* 48ac:1092 */

/* Whether the leader being placed may found its stronghold at the cursor: inside the arena, no
   enemy entity or placed leader on the cell, the cells the stronghold covers suitable, and for
   a later party member an own leader at most MAX_LEADER_DIST away. */
bool canPlaceStronghold(void)
{
  int16_t i;
  uint16_t dist;
  uint16_t bestDist;

  if (!draw_textArena()) {
    return 0;
  }
  for (i = 0; (uint16_t)i < EntityCount; i++) {
    if (AgntGs[Entities[i].gindex].ai != SIDE_PLAYER &&
        alignUp4(Entities[i].x) == alignUp4(GViewMapX) &&
        Entities[i].y == GViewMapY) {
      return 0;
    }
  }
  for (i = 0; i < GLeaderCount; i++) {
    if (GLeaderSheets[i]->active != 0 && GLeaderSheets[i]->x == GViewMapX &&
        GLeaderSheets[i]->y == GViewMapY) {
      return 0;
    }
  }
  if (!constr_checkPlacement(GViewMapX - 1, GViewMapY) ||
      !constr_checkPlacement(GViewMapX, GViewMapY)) {
    return 0;
  }
  if (CurPartySlot == 1) {
    if (!constr_checkPlacement(GViewMapX + -2, GViewMapY) ||
        !constr_checkPlacement(GViewMapX + 1, GViewMapY)) {
      return 0;
    }
  }
  if (CurPartySlot > 1) {
    bestDist = 0xffff;
    for (i = 0; i < GLeaderCount; i++) {
      if (GLeaderSheets[i]->active != 0 && !GLeaderSheets[i]->faction) {
        dist = abs(GLeaderSheets[i]->x - GViewMapX) + abs(GLeaderSheets[i]->y - GViewMapY);
        if (dist < bestDist) {
          bestDist = dist;
        }
      }
    }
    if (bestDist > MAX_LEADER_DIST) {
      return 0;
    }
  }
  return 1;
}
