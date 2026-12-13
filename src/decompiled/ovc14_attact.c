/*
 * ovc14_attact.c - map cells, square orders and the world turn.
 * original: 3f0b:0000 - 3f0b:2fbf (35 functions)
 *
 * The map is MAP_W x MAP_H cells.  GMapFlags[y][x] carries per-cell flag bits: bits 0-1 mark an
 * impassable cell, bit 4+dir an edge in direction dir and bit 8+dir whether that edge can be
 * crossed; 0x1000 << side marks a cell occupied by a unit of that side (0 player, 1 computer).
 *
 * Every map square that has orders has a squarerec_t in SquareRecs: for each of the five party
 * slots a cursor position in the square view and the number of units ordered there.
 * CurSquareRec is the working copy of the square under the cursor (GfxRndSeed, GfxRndSeed2).
 *
 * Entities reuse the agnt_t layout with entity-specific meanings for some fields; the ENT_*
 * macros below name them.
 */
#include "recovered.h"

#define MAP_W           148
#define MAP_H           60
#define MAX_SQUARE_RECS 300
#define PARTY_SLOTS     5
#define NO_PARTY        0xFF
#define TICKS_PER_DAY   0x1800B0L       /* BIOS timer ticks between midnights */

/* Entity fields that the agnt_t layout does not name. */
#define ENT_ENGAGED(e)  AGNT_FIELD(e, entity, 1)    /* +0x18: reported as engaged in combat */
#define ENT_PARTY(e)    AGNT_FIELD(e, entity, 3)    /* +0x1a: owning leader, NO_PARTY if none */
#define ENT_PATH(e)     ((uint8_t far *)&(e)->owner) /* +0x1b: path, 2 bits per step */
#define ENT_PATHLEN(e)  AGNT_FIELD(e, state, 0)     /* +0x30: number of steps in the path */
#define ENT_PATHPOS(e)  ((e)->faction)              /* +0x2f: next step of the path */
#define ENT_MORALE(e)   AGNT_FIELD(e, state, 1)     /* +0x31: shown strength */

/* Entity order flags (flags32). */
#define ENTF_PRIO1      0x100   /* sent first when units are attracted */
#define ENTF_STAY       0x200   /* not available to be attracted */
#define ENTF_PRIO2      0x400   /* sent before ENTF_PRIO1 units; cleared when sent */

/* Path step `n` of entity `e` (a direction 0..3). */
#define ENT_PATH_STEP(e, n) ((ENT_PATH(e)[(n) >> 2] >> (((n) & 3) << 1)) & 3)

/* SquareRecCount is a far global elsewhere; this module addressed it through DS. */
#define SQUARE_REC_COUNT (*(uint16_t near *)(unsigned)&SquareRecCount)

/* The BIOS daily timer (0040:006c). */
#define BDA_TICKS (**(unsigned long far * far *)&BDA_DailyTimeCounter)

/* tickCountLo/tickCountHi: the turn counter, a long. */
#define TURN_COUNT (*(unsigned long far *)&tickCountLo)

/* The far pointer stored at `v` (a far_t, or an ofs word followed by its seg word). */
#define FAR_PTR_AT(v) (*(void far * far *)&(v))


/* 3f0b:0000 */

/* Whether neither (x,y) nor the cell below it is impassable. */
bool attact_twoCellsClear(int x, int y)
{
  if (x < 0 || y < 0 || x + 1 >= MAP_W || y + 1 >= MAP_H) {
    return 0;
  }
  if (GMapFlags[y][x] & 3) {
    return 0;
  }
  if (GMapFlags[y + 1][x] & 3) {
    return 0;
  }
  return 1;
}


/* 3f0b:007e */

/* Whether the cell below (x,y) is passable. */
bool attact_cellHasFlags(int x, int y)
{
  if (x < 0 || y < 0 || x + 1 >= MAP_W || y + 1 >= MAP_H) {
    return 0;
  }
  if (GMapFlags[y + 1][x] & 3) {
    return 0;
  }
  return 1;
}


/* 3f0b:00d8 */

/* Whether the four corner heights of cell (x,y) differ by less than 60. */
bool attact_isTerrainFlat(int x, int y)
{
  int height[4];
  int i;
  int lo;
  int hi;

  if (x < 0 || y < 0 || x + 1 >= MAP_W || y + 1 >= MAP_H) {
    return 0;
  }
  height[0] = GMapCells[y][x];
  height[1] = GMapCells[y][x + 1];
  height[2] = GMapCells[y + 1][x];
  height[3] = GMapCells[y + 1][x + 1];
  lo = height[0];
  hi = height[0];
  for (i = 1; i <= 3; i++) {
    if (height[i] < lo) {
      lo = height[i];
    }
    if (height[i] > hi) {
      hi = height[i];
    }
  }
  if (hi - lo < 60) {
    return 1;
  }
  return 0;
}


/* 3f0b:01ec */

/* Whether a unit can stand on cell (x,y): passable, flat and not on a solid building. */
bool attact_canPlaceUnit(int x, int y)
{
  uint8_t bldType;

  if (!attact_cellHasFlags(x, y)) {
    return 0;
  }
  if (!attact_isTerrainFlat(x, y)) {
    return 0;
  }
  bldType = GUnits[GUnitGrid[x][y]].bldType;
  if ((BuildingTypes[bldType].flags & 3) == 3) {
    return 0;
  }
  return 1;
}


/* 3f0b:027d */

/* Whether the step from (x,y) in direction `dir` is blocked: off the map, or across an edge that
   cannot be crossed (edges are ignored with `ignoreEdges`). */
bool attact_isBlocked(int x, int y, uint8_t dir, char ignoreEdges)
{
  uint8_t hasEdge;

  if (x + DirStepX[dir] < 2 || y + DirStepY[dir] < 0 ||
      x + DirStepX[dir] > MAP_W - 3 || y + DirStepY[dir] > MAP_H - 3) {
    return 1;
  }
  hasEdge = ((unsigned)GMapFlags[y][x] >> (dir + 4)) & 1;
  if (!hasEdge || ignoreEdges) {
    return hasEdge;
  }
  return (((unsigned)GMapFlags[y][x] >> (dir + 8)) & 1) ^ 1;
}


/* 3f0b:0362 */

/* attact_isBlocked, except that with `mapOnly` only leaving the map counts. */
bool attact_isBlockedDir(int x, int y, uint8_t dir, char ignoreEdges, char mapOnly)
{
  uint8_t hasEdge;

  if (x + DirStepX[dir] < 2 || y + DirStepY[dir] < 0 ||
      x + DirStepX[dir] > MAP_W - 3 || y + DirStepY[dir] > MAP_H - 3) {
    return 1;
  }
  if (mapOnly) {
    return 0;
  }
  hasEdge = ((unsigned)GMapFlags[y][x] >> (dir + 4)) & 1;
  if (!hasEdge || ignoreEdges) {
    return hasEdge;
  }
  return (((unsigned)GMapFlags[y][x] >> (dir + 8)) & 1) ^ 1;
}


/* 3f0b:0451 */

/* Units of party slot `slot` that are not standing on the cursor square and are not ordered
   to stay (order flag 2), at most 80. */
int attact_countPartyUnits(uint8_t slot)
{
  uint8_t party;
  unsigned i;
  int count;

  count = 0;
  party = MenuItemEnabled[slot];
  if (party == NO_PARTY) {
    return 0;
  }
  for (i = 0; i < EntityCount; i++) {
    if (ENT_PARTY(&Entities[i].base) == party &&
        (Entities[i].base.x < GfxRndSeed - 2 || Entities[i].base.x > GfxRndSeed + 1 ||
         Entities[i].base.y != GfxRndSeed2) &&
        !(Entities[i].base.flags32 & ENTF_STAY)) {
      count++;
    }
  }
  if (count > 80) {
    return 80;
  }
  return count;
}


/* 3f0b:0540 */

/* Scale `value` (0..80) to the units of party slot `slot`: value * (units + 1) / 81. */
int attact_scaleToPartyUnits(int value, uint8_t slot)
{
  int scaled;

  callResultTemp = attact_countPartyUnits(slot);
  scaled = (long)value * (callResultTemp + 1) / 81;
  return scaled;
}


/* 3f0b:057a */

void clearSquareRecords(void)
{
  SQUARE_REC_COUNT = 0;
}


/* 3f0b:0585 */

/* The orders of square (x,y): its SquareRecs entry, or DefaultSquareRec. */
squarerec_t far *attact_lookupSquareRecord(int x, int y)
{
  unsigned i;

  for (i = 0; i < SQUARE_REC_COUNT; i++) {
    if (SquareRecs[i].x == x && SquareRecs[i].y == y) {
      return &SquareRecs[i];
    }
  }
  return &DefaultSquareRec;
}


/* 3f0b:05df */

/* Load CurSquareRec with the orders of the cursor square; SquareRecIndex is its SquareRecs
   index (SquareRecCount when it has none yet). */
void attact_findSquareRecord(void)
{
  unsigned i;

  for (i = 0; i < SQUARE_REC_COUNT; i++) {
    if (SquareRecs[i].x == GfxRndSeed && SquareRecs[i].y == GfxRndSeed2) {
      memcpy(&CurSquareRec, &SquareRecs[i], sizeof(squarerec_t));
      SquareRecIndex = i;
      return;
    }
  }
  DefaultSquareRec.x = GfxRndSeed;
  DefaultSquareRec.y = GfxRndSeed2;
  memcpy(&CurSquareRec, &DefaultSquareRec, sizeof(squarerec_t));
  SquareRecIndex = SQUARE_REC_COUNT;
}


/* 3f0b:0685 */

/* Refresh the agents' shown strength, then store CurSquareRec back into SquareRecs (dropping it
   when it holds only defaults; the oldest record makes room when the table is full) and send
   units to match its orders. */
void attact_refreshAgentState(void)
{
  int i;

  if (AgntFlag1) {
    if (ovc15_cellWindowFlagged()) {
      for (i = 0; i < AgntCount; i++) {
        ENT_MORALE(&Agnts[i].entity->base) = Agnts[i].strength;
      }
    } else {
      for (i = 0; i < AgntCount; i++) {
        ENT_MORALE(&Agnts[i].entity->base) = AGNT_FIELD(&Agnts[i].entity->base, flags32, 0);
      }
    }
  }
  if (SquareRecIndex < SQUARE_REC_COUNT) {
    if (SquareRecIndex + 1 < SQUARE_REC_COUNT) {
      _fmemmove(&SquareRecs[SquareRecIndex], &SquareRecs[SquareRecIndex + 1],
                (SQUARE_REC_COUNT - SquareRecIndex - 1) * sizeof(squarerec_t));
    }
    SQUARE_REC_COUNT--;
    if (memcmp(&DefaultSquareRec, &CurSquareRec, sizeof(squarerec_t)) == 0) {
      attact_assignColumnTargets(&CurSquareRec);
      return;
    }
  } else {
    if (memcmp(&DefaultSquareRec, &CurSquareRec, sizeof(squarerec_t)) == 0) {
      attact_assignColumnTargets(&CurSquareRec);
      return;
    }
    if (SQUARE_REC_COUNT >= MAX_SQUARE_RECS) {
      _fmemmove(&SquareRecs[0], &SquareRecs[1], (MAX_SQUARE_RECS - 1) * sizeof(squarerec_t));
      SQUARE_REC_COUNT = MAX_SQUARE_RECS - 1;
    }
  }
  memcpy(&SquareRecs[SQUARE_REC_COUNT], &CurSquareRec, sizeof(squarerec_t));
  SQUARE_REC_COUNT++;
  attact_assignColumnTargets(&SquareRecs[SQUARE_REC_COUNT - 1]);
}


/* 3f0b:082f */

/* BIOS timer ticks since `since`, across one midnight. */
unsigned long attact_tickDelta(unsigned long since)
{
  unsigned long now;

  now = BDA_TICKS;
  if (since > now) {
    return now + TICKS_PER_DAY - since;
  }
  return now - since;
}


/* 3f0b:0880 */

void attact_decrementCounter(uint8_t far *counter)
{
  if (*counter != 0) {
    (*counter)--;
  }
}


/* 3f0b:0894 */

/* How many more agents entity `owner` can field: one per 16 men (rounded up), less the agents
   it already has out (not leaving, move state 2, and without flags 0xae4). */
int attact_spareUnitSlots(int owner)
{
  uint8_t out;
  uint8_t i;
  unsigned slots;

  out = 0;
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].owner == owner && Agnts[i].moveState != 2 && !(Agnts[i].flags & 0xae4)) {
      out++;
    }
  }
  slots = (Entities[owner].base.animFrame + 15) / 16;
  if (out > slots) {
    return 0;
  }
  return slots - out;
}


/* 3f0b:0941 */

/* Recount the units of `party` ordered to square (x,y) into its SquareRecs entry.  When the
   count changes on the cursor square the party's menu row is redrawn, or flagged in
   `dirtyRows` when that is given. */
void attact_updateSquareCount(unsigned x, unsigned y, uint8_t party, uint8_t far *dirtyRows)
{
  unsigned col;
  unsigned i;
  unsigned count;
  unsigned e;
  uint8_t slot;

  if (party == NO_PARTY) {
    return;
  }
  col = alignUp4(x);
  for (slot = 0; slot <= 4; slot++) {
    if (MenuItemEnabled[slot] != party) {
      continue;
    }
    for (i = 0; i < SQUARE_REC_COUNT; i++) {
      if (alignUp4(SquareRecs[i].x) == col && SquareRecs[i].y == y) {
        break;
      }
    }
    if (i >= SQUARE_REC_COUNT) {
      return;
    }
    count = 0;
    for (e = 0; e < EntityCount; e++) {
      if (alignUp4(Entities[e].base.destX) == col && Entities[e].base.destY == y &&
          ENT_PARTY(&Entities[e].base) == party) {
        count++;
      }
    }
    if (SquareRecs[i].count[slot] != count) {
      SquareRecs[i].count[slot] = count;
      if (alignUp4(GfxRndSeed) == col && GfxRndSeed2 == y) {
        if (dirtyRows != NULL) {
          dirtyRows[slot] = 1;
        } else {
          ovc41_redrawMenuRow(slot);
        }
      }
    }
  }
}


/* 3f0b:0ade */

/* Order entity `index` to square (destX,destY) (0,0: no order; also when it is already there)
   and recount both the old and the new destination. */
void attact_initEntity(int index, unsigned destX, unsigned destY, uint8_t far *dirtyRows)
{
  unsigned oldX;
  unsigned oldY;

  ENT_PATHPOS(&Entities[index].base) = 0;
  ENT_PATHLEN(&Entities[index].base) = 0;
  oldX = Entities[index].base.destX;
  oldY = Entities[index].base.destY;
  if (Entities[index].base.x == destX && Entities[index].base.y == destY) {
    destX = 0;
    destY = 0;
  }
  Entities[index].base.destX = destX;
  Entities[index].base.destY = destY;
  if (oldX != 0 || oldY != 0) {
    attact_updateSquareCount(oldX, oldY, ENT_PARTY(&Entities[index].base), dirtyRows);
  }
  if (destX != 0 || destY != 0) {
    attact_updateSquareCount(destX, destY, ENT_PARTY(&Entities[index].base), dirtyRows);
  }
}


/* 3f0b:0c2a */

/* Mark the cells occupied by each side, then report entities that are in contact with the
   other side (both side bits set around them) as engaged, and clear the mark of those that
   are no longer.  Sounds are played for changes on the cursor square. */
void attact_reportEngagements(void)
{
  uint8_t soundOn;
  unsigned flags;
  unsigned gindex;
  int x;
  int y;
  uint8_t sawPlayer;
  uint8_t sawEnemy;
  char msg[80];
  unsigned i;
  int k;

  driver_clearMapFlagsRect((uint32_t)GMapFlags, 0, 0, MAP_W - 1, MAP_H - 1, 0xcfff);
  for (i = 0; i < EntityCount; i++) {
    gindex = Entities[i].base.gindex;
    x = Entities[i].base.x;
    y = Entities[i].base.y;
    GMapFlags[y][x] |= 0x1000 << AgntGs[gindex].ai;
  }
  sawPlayer = 0;
  sawEnemy = 0;
  soundOn = ovc15_cellWindowFlagged();
  for (i = 0; i < EntityCount; i++) {
    x = alignUp4(Entities[i].base.x);
    y = Entities[i].base.y;
    flags = 0;
    for (k = 0; k < 4; k++) {
      flags |= GMapFlags[y][x + k - 2] & 0x3000;
    }
    if (flags == 0x3000) {
      if (ENT_ENGAGED(&Entities[i].base)) {
        continue;
      }
      if (!GameRunning && AgntGs[Entities[i].base.gindex].ai == 0) {
        uiNotify(stsprintf(msg, "Intelligence reports %s unit engaged in combat. (%d, %d)",
                           AgntGs[Entities[i].base.gindex].name,
                           alignUp4(Entities[i].base.x), Entities[i].base.y), 0xa000);
      }
      ENT_ENGAGED(&Entities[i].base) = 1;
      if (!ovc23_isCursorAt(Entities[i].base.x, Entities[i].base.y)) {
        continue;
      }
      if (AgntGs[Entities[i].base.gindex].ai != 0) {
        sawEnemy = 1;
      } else {
        sawPlayer = 1;
      }
    } else {
      if (!ENT_ENGAGED(&Entities[i].base)) {
        continue;
      }
      if (ovc23_isCursorAt(Entities[i].base.x, Entities[i].base.y)) {
        if (AgntGs[Entities[i].base.gindex].ai != 0) {
          play_sfx(0x24, 0);
        } else {
          play_sfx(0x26, 0);
        }
      }
      ENT_ENGAGED(&Entities[i].base) = 0;
      ENT_MORALE(&Entities[i].base) = AGNT_FIELD(&Entities[i].base, flags32, 0);
    }
  }
  if (sawEnemy || sawPlayer) {
    if (!soundOn) {
      stop_audio();
      CurSfxType3 = 0xff;
      play_sfx(0x5a, 0);
    } else if (sawPlayer) {
      play_sfx(0x23, 0);
    } else if (sawEnemy) {
      play_sfx(0x25, 0);
    }
  }
  GGameState = 0x3d;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }
  OVC23_55fe_29a2_entry();
}


/* 3f0b:1082 */

/* One world turn: every entity with an order takes a step along its path or toward its
   destination; units arriving at a square are taken off its order count, and when agents are
   shown (AgntFlag1) units entering or leaving the cursor square are deployed or recalled.
   Then engagements, fights, removals and strongholds are processed. */
void attact_advanceWorld(void)
{
  agnt_t far *e;
  unsigned i;
  unsigned r;
  int s;
  int startX;
  int startY;
  int stepX;
  int stepY;
  int dir;
  uint8_t side;
  uint8_t mapOnly;
  uint8_t slot;
  uint8_t wasHere;
  uint8_t isHere;
  uint8_t n;
  uint8_t moved;
  uint8_t dirtyRows[PARTY_SLOTS];

  attact_refreshAgentState();
  moved = 0;
  _fmemset(dirtyRows, 0, PARTY_SLOTS);
  GGameState = 0x3f;
  if (DebugVerbose) {
    printf("%d %d %d \r", GGameState, debugStaleTickCount, debugEmptyCellCount);
  }
  debugStaleTickCount = 0;
  debugEmptyCellCount = 0;
  for (i = 0; i < EntityCount; i++) {
    e = &Entities[i].base;
    if (alignUp4(e->destX) == alignUp4(e->x) && e->destY == e->y) {
      attact_initEntity(i, e->destX, e->destY, dirtyRows);
    }
    if ((e->destX | e->destY) == 0) {
      continue;
    }
    if (ENT_ENGAGED(e)) {
      continue;
    }
    mapOnly = (AgntGs[e->gindex].flags2 & 0x4000) ? 1 : 0;
    startX = e->x;
    startY = e->y;
    side = AgntGs[e->gindex].ai;
    if (ENT_PATHPOS(e) < ENT_PATHLEN(e)) {
      /* follow the planned path; an obstacle cancels it */
      e->target = ENT_PATH_STEP(e, ENT_PATHPOS(e));
      if (!attact_isBlocked(e->x, e->y, e->target, side)) {
        e->x += DirStepX[e->target];
        e->y += DirStepY[e->target];
        ENT_PATHPOS(e)++;
      } else {
        ENT_PATHPOS(e) = 0;
        ENT_PATHLEN(e) = 0;
      }
    } else {
      /* head straight for the destination, x or y first at random */
      stepX = ovc07_signum(e->destX - e->x);
      stepY = ovc07_signum(e->destY - e->y);
      if (stepX != 0 && randBelow(2) &&
          !attact_isBlockedDir(startX, startY, 2 - stepX, side, mapOnly)) {
        e->x += stepX;
        e->target = 2 - stepX;
      } else if (stepY != 0 &&
                 !attact_isBlockedDir(startX, startY, stepY + 1, side, mapOnly)) {
        e->y += stepY;
        e->target = stepY + 1;
      } else if (stepX != 0 &&
                 !attact_isBlockedDir(startX, startY, 2 - stepX, side, mapOnly)) {
        e->x += stepX;
        e->target = 2 - stepX;
      } else if (ovc26_nearestCursorCell(i)) {
        /* a path was planned: take its first step */
        e->target = ENT_PATH_STEP(e, ENT_PATHPOS(e));
        if (!attact_isBlocked(startX, startY, e->target, side)) {
          e->x += DirStepX[e->target];
          e->y += DirStepY[e->target];
          ENT_PATHPOS(e)++;
        }
      } else if (!ovc26_randomStepToDest(i, &moved, dirtyRows) &&
                 AgntGs[e->gindex].ai == 0) {
        attact_initEntity(i, e->targetX, e->targetY, dirtyRows);
      }
    }
    moved = 1;
    if (alignUp4(e->destX) == alignUp4(e->x) && e->destY == e->y) {
      /* arrived */
      e->destX = 0;
      e->destY = 0;
      if (ENT_PARTY(e) == NO_PARTY) {
        slot = NO_PARTY;
      } else {
        slot = GLeaderSheets[ENT_PARTY(e)]->partySlot;
      }
      if (slot != NO_PARTY) {
        for (r = 0; r < SQUARE_REC_COUNT; r++) {
          if (alignUp4(SquareRecs[r].x) == alignUp4(e->x) && SquareRecs[r].y == e->y) {
            attact_decrementCounter(&SquareRecs[r].count[slot]);
            if (SquareRecs[r].y == GfxRndSeed2 &&
                alignUp4(SquareRecs[r].x) == alignUp4(GfxRndSeed)) {
              dirtyRows[slot] = 1;
            }
            break;
          }
        }
      }
    }
    if (!AgntFlag1) {
      continue;
    }
    isHere = (e->x >= GfxRndSeed - 2 && e->x <= GfxRndSeed + 1 && e->y == GfxRndSeed2) ? 1 : 0;
    wasHere = (startX >= GfxRndSeed - 2 && startX <= GfxRndSeed + 1 && startY == GfxRndSeed2)
              ? 1 : 0;
    if (!(wasHere | isHere)) {
      continue;
    }
    if (!wasHere) {
      /* entered the cursor square: deploy its agents */
      ovc15_clearVisited();
      n = (e->animFrame + 15) / 16;
      dir = (e->target & 1) ? e->target - 2 : 0;
      while (n--) {
        ovc15_addEntityAgent(i, dir, 0);
      }
    } else if (!isHere) {
      /* left the cursor square: recall its agents */
      n = (e->animFrame + 15) / 16;
      while (n--) {
        agnt_releaseEntity(&Entities[i]);
      }
    } else if (wasHere && isHere) {
      for (n = attact_spareUnitSlots(i); n != 0; n--) {
        dir = (e->target & 1) ? e->target - 2 : 0;
        if (!ovc15_addEntityAgent(i, dir, 0)) {
          break;
        }
      }
    }
  }
  GGameState = 0x3c;
  if (DebugVerbose) {
    printf("%d %d %d  \r", GGameState, debugEmptyCellCount, debugStaleTickCount);
  }
  attact_reportEngagements();
  GGameState = 0x3d;
  if (DebugVerbose) {
    printf("%d %d %d  \r", GGameState, debugEmptyCellCount, debugStaleTickCount);
  }
  OVC23_55fe_29a2_entry();
  GGameState = 0xc;
  if (DebugVerbose) {
    printf("%d %d %d  \r", GGameState, debugEmptyCellCount, debugStaleTickCount);
  }
  ovc24_removeOtherEntities(&moved);
  GGameState = 0x1f;
  if (moved) {
    constr_redrawBattleView();
    GGameState = 0x13;
  }
  attact_findSquareRecord();
  GGameState = 0x1d;
  for (s = 0; s <= 4; s++) {
    if (dirtyRows[s]) {
      ovc41_redrawMenuRow(s);
    }
  }
  GGameState = 0x1e;
  GGameState = 0xd;
  if (DebugVerbose) {
    printf("%d %d %d  \r", GGameState, debugEmptyCellCount, debugStaleTickCount);
  }
  ovc24_checkStrongholds();
  GGameState = 0xe;
  mapDirty = 1;
}


/* 3f0b:18fe */

/* Show the attraction line of party slot `slot` ("Attracting %d of a possible %d ..."),
   clamping its order to the units available; only when the order changed unless `force`. */
void attact_updateAttractEntry(int slot, int force)
{
  uint8_t kind;
  uint8_t party;
  unsigned count;
  char msg[80];

  if (slot > 4) {
    return;
  }
  count = CurSquareRec.count[slot];
  if (!force && PrevMenuValue == count) {
    return;
  }
  PrevMenuValue = count;
  resetTextBlitCycle();
  party = MenuItemEnabled[slot];
  if (party == NO_PARTY) {
    return;
  }
  if (ovc23_findClearColumn(GfxRndSeed, GfxRndSeed2) < 0) {
    drawTextAt("You cannot attract units to this location.", 0xa000);
    CurSquareRec.count[slot] = 0;
    return;
  }
  callResultTemp = attact_countPartyUnits(slot);
  if (count > callResultTemp) {
    count = callResultTemp;
    CurSquareRec.count[slot] = count;
  }
  kind = GLeaderSheets[party]->cls;
  if (kind == 0xff) {
    return;
  }
  drawTextAt(stsprintf(msg, "Attracting %d of a possible %d %s%s to this location.", count,
                       callResultTemp,
                       (char far *)FAR_PTR_AT(GUnitDescriptions[kind + 21]),
                       ovc41_pluralSuffix(count)), 0xa000);
}


/* 3f0b:1a2f */

/* The unit of `party` nearest to square (x,y) (distance |dx| + 2|dy| in columns) that is not
   already there or ordered there and fits `mode`: 0 any free unit, 1 a free unit without an
   order, 2 a unit flagged ENTF_PRIO1, 3 a unit flagged ENTF_PRIO2. */
bool attact_findNearestUnit(unsigned far *found, int mode, uint8_t party, unsigned x, unsigned y)
{
  unsigned best;
  unsigned dist;
  unsigned i;

  best = 0xffff;
  x = alignUp4(x);
  for (i = 0; i < EntityCount; i++) {
    if (ENT_PARTY(&Entities[i].base) != party) {
      continue;
    }
    dist = abs(alignUp4(Entities[i].base.x) - x) + abs(Entities[i].base.y - y) * 2;
    if (dist == 0) {
      continue;
    }
    if (dist >= best) {
      continue;
    }
    if (alignUp4(Entities[i].base.destX) == x && Entities[i].base.destY == y) {
      continue;
    }
    if ((mode == 0 && !(Entities[i].base.flags32 & ENTF_STAY)) ||
        (mode == 1 && Entities[i].base.destX == 0 && Entities[i].base.destY == 0 &&
         !(Entities[i].base.flags32 & ENTF_STAY)) ||
        (mode == 2 && (Entities[i].base.flags32 & ENTF_PRIO1)) ||
        (mode == 3 && (Entities[i].base.flags32 & ENTF_PRIO2))) {
      best = dist;
      *found = i;
    }
  }
  return best != 0xffff;
}


/* 3f0b:1bfc */

/* The unit of `party` ordered to square (x,y) that is farthest from it. */
bool attact_findFarthestOrdered(unsigned far *found, uint8_t party, unsigned x, unsigned y)
{
  unsigned best;
  unsigned dist;
  unsigned i;

  best = 0;
  x = alignUp4(x);
  for (i = 0; i < EntityCount; i++) {
    if (ENT_PARTY(&Entities[i].base) != party) {
      continue;
    }
    dist = abs(alignUp4(Entities[i].base.x) - x) + abs(Entities[i].base.y - y) * 2;
    if (dist > best && alignUp4(Entities[i].base.destX) == x && Entities[i].base.destY == y) {
      best = dist;
      *found = i;
    }
  }
  return best > 0;
}


/* 3f0b:1cfb */

/* The unit of `party` farthest from square (x,y). */
bool attact_findFarthestUnit(unsigned far *found, uint8_t party, unsigned x, unsigned y)
{
  unsigned best;
  unsigned dist;
  unsigned i;

  best = 0;
  x = alignUp4(x);
  for (i = 0; i < EntityCount; i++) {
    if (ENT_PARTY(&Entities[i].base) != party) {
      continue;
    }
    dist = abs(alignUp4(Entities[i].base.x) - x) + abs(Entities[i].base.y - y) * 2;
    if (dist > best) {
      best = dist;
      *found = i;
    }
  }
  return best > 0;
}


/* 3f0b:1db1 */

/* Make the units ordered to square `rec` match its per-slot counts: send more units (flagged
   ones first, then free ones, then any), or send the farthest surplus units back to their own
   targets.  Units go to the nearest column of the square a unit can stand on. */
void attact_assignColumnTargets(squarerec_t far *rec)
{
  unsigned col;
  int destX;
  int off;
  unsigned e;
  int slot;
  int n;
  uint8_t party;

  col = alignUp4(rec->x);
  destX = rec->x;
  if (!attact_canPlaceUnit(destX, rec->y)) {
    for (off = -2; off <= 1; off++) {
      if (attact_canPlaceUnit(destX + off, rec->y)) {
        break;
      }
    }
    if (off <= 1) {
      destX += off;
    }
  }
  for (slot = 0; slot <= 4; slot++) {
    n = 0;
    for (e = 0; e < EntityCount; e++) {
      party = ENT_PARTY(&Entities[e].base);
      if (party != NO_PARTY && GLeaderSheets[party]->partySlot == slot &&
          alignUp4(Entities[e].base.destX) == col && Entities[e].base.destY == rec->y) {
        n++;
      }
    }
    party = MenuItemEnabled[slot];
    if (rec->count[slot] == n) {
      continue;
    }
    while (rec->count[slot] > n && attact_findNearestUnit(&e, 3, party, rec->x, rec->y)) {
      ENT_PATHLEN(&Entities[e].base) = 0;
      Entities[e].base.destX = destX;
      Entities[e].base.destY = rec->y;
      Entities[e].base.flags32 &= ~ENTF_PRIO2;
      n++;
    }
    while (rec->count[slot] > n && attact_findNearestUnit(&e, 2, party, rec->x, rec->y)) {
      ENT_PATHLEN(&Entities[e].base) = 0;
      Entities[e].base.destX = destX;
      Entities[e].base.destY = rec->y;
      n++;
    }
    while (rec->count[slot] > n && attact_findNearestUnit(&e, 1, party, rec->x, rec->y)) {
      ENT_PATHLEN(&Entities[e].base) = 0;
      Entities[e].base.destX = destX;
      Entities[e].base.destY = rec->y;
      n++;
    }
    while (rec->count[slot] > n && attact_findNearestUnit(&e, 0, party, rec->x, rec->y)) {
      ENT_PATHLEN(&Entities[e].base) = 0;
      Entities[e].base.destX = destX;
      Entities[e].base.destY = rec->y;
      n++;
    }
    while (rec->count[slot] < n && attact_findFarthestOrdered(&e, party, rec->x, rec->y)) {
      ENT_PATHLEN(&Entities[e].base) = 0;
      Entities[e].base.destX = Entities[e].base.targetX;
      Entities[e].base.destY = Entities[e].base.targetY;
      n--;
    }
  }
}


/* 3f0b:21ef */

/* The order of party slot `slot` on the cursor square as a 0..80 bar length. */
uint8_t attact_statPercent(uint8_t slot)
{
  unsigned len;

  callResultTemp = attact_countPartyUnits(slot);
  if (callResultTemp != 0) {
    len = 80L * (unsigned)CurSquareRec.count[slot] / (long)callResultTemp;
  } else {
    len = 0;
  }
  if (len > 80) {
    len = 80;
  }
  return len;
}


/* 3f0b:2252 */

/* The corner weights of party slot `slot`'s cursor on the cursor square. */
void attact_cursorWeights(uint8_t slot, uint8_t far *top, uint8_t far *left, uint8_t far *right)
{
  int span;
  int across;

  *top = (28 - CurSquareRec.cursorY[slot]) * 100 / 28;
  span = CurSquareRec.cursorY[slot] * 2;
  if (span == 0) {
    *right = 0;
    *left = 0;
  } else {
    across = CurSquareRec.cursorX[slot] + span / 2 - 28;
    *right = (100 - *top) * across / span;
    *left = 100 - *top - *right;
  }
}


/* 3f0b:2303 */

/* The corner weights of party slot `slot`'s cursor on square `rec`. */
void attact_squareWeights(squarerec_t far *rec, uint8_t slot, uint8_t far *top, uint8_t far *left,
                          uint8_t far *right)
{
  int span;
  int across;

  *top = (28 - rec->cursorY[slot]) * 100 / 28;
  span = rec->cursorY[slot] * 2;
  if (span == 0) {
    *right = 0;
    *left = 0;
  } else {
    across = rec->cursorX[slot] + span / 2 - 28;
    *right = (100 - *top) * across / span;
    *left = 100 - *top - *right;
  }
}


/* 3f0b:23ab */

/* Whether a step from (*x,y) in direction `dir` is blocked.  East/west steps continue until
   they reach the next column, which is stored in *x. */
bool attact_walkAligned(int far *x, int y, uint8_t dir, char ignoreEdges)
{
  int nx;

  if (!(dir & 1)) {
    return attact_isBlocked(*x, y, dir, ignoreEdges);
  }
  nx = *x;
  do {
    if (attact_isBlocked(*x, y, dir, ignoreEdges)) {
      return 1;
    }
    nx += DirStepX[dir];
  } while (alignUp4(*x) == alignUp4(nx));
  *x = nx;
  return 0;
}


/* 3f0b:2430 */

/* Move entity `e` one square: back the way it came (`dir` is its last step), or with
   dir == 0xff in the first open direction from a random start. */
void attact_stepRandomDir(agnt_t far *e, uint8_t dir)
{
  int x;
  uint8_t first;
  uint8_t side;

  side = AgntGs[e->gindex].ai;
  if (dir == 0xff) {
    dir = randBelow(4);
    first = dir;
    for (;;) {
      x = e->x;
      if (!attact_walkAligned(&x, e->y, dir, side)) {
        break;
      }
      dir = (dir + 1) & 3;
      if (dir == first) {
        return;
      }
    }
  } else {
    x = e->x;
    dir ^= 2;
  }
  e->y += DirStepY[dir];
  e->x = ovc23_compute2(x + DirStepX[dir], e->y);
  attact_reportEngagements();
  constructionDirty = 1;
}


/* 3f0b:251d */

/* Advance the game by one turn and run the periodic updates (spy reports every 10 turns,
   seasons every 15, unit upkeep every 5). */
void attact_startTurn(void)
{
  GWantsExit2 = 1;
  GameTick++;
  GGameState = 3;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }
  *(uint8_t far *)&timePassing = 0;
  attact_advanceWorld();
  if (GGameInProgress) {
    return;
  }
  if (++spyReportTimer >= 10) {
    spyReportTimer = 0;
    GGameState = 7;
    if (DebugVerbose) {
      printf("%d \r", GGameState);
    }
    ovc25_spyReportNotice();
  }
  if (++seasonTimer >= 15) {
    seasonTimer = 0;
    GGameState = 5;
    if (DebugVerbose) {
      printf("%d \r", GGameState);
    }
    ovc22_spawnForLeaders();
    season_maybePromote();
    unit_markVisibility();
    updSeason();
  }
  if (GTimeHi) {
    updSeason();
  }
  if (++unitUpdateTimer >= 5) {
    unitUpdateTimer = 0;
    GGameState = 0x20;
    if (DebugVerbose) {
      printf("%d \r", GGameState);
    }
    upd_updateUnits();
    GGameState = 0x3c;
    if (DebugVerbose) {
      printf("%d \r", GGameState);
    }
  }
  TURN_COUNT++;
  GDailyTimeCounter = BDA_TICKS;
}


/* 3f0b:26bd */

/* Deploy the spare agents of every entity on the cursor square. */
void attact_markCursorEntities(void)
{
  unsigned i;
  int n;
  uint8_t dir;

  for (i = 0; i < EntityCount; i++) {
    if (!ovc23_isCursorAt(Entities[i].base.x, Entities[i].base.y)) {
      continue;
    }
    for (n = attact_spareUnitSlots(i); n != 0; n--) {
      dir = (Entities[i].base.target & 1) ? Entities[i].base.target - 2 : 0;
      if (!ovc15_addEntityAgent(i, dir, 0)) {
        break;
      }
    }
  }
}


/* 3f0b:277b */

/* Sum men * level^2 of the units on the cursor square, per side. */
void attact_sumCursorStrength(long far *own, long far *enemy)
{
  unsigned i;
  uint8_t side;

  *enemy = 0;
  *own = 0;
  for (i = 0; i < EntityCount; i++) {
    if (!ovc23_isCursorAt(Entities[i].base.x, Entities[i].base.y)) {
      continue;
    }
    side = AgntGs[Entities[i].base.gindex].ai;
    if (side != 0) {
      *enemy += Entities[i].base.animFrame * Entities[i].base.level * Entities[i].base.level;
    } else {
      *own += Entities[i].base.animFrame * Entities[i].base.level * Entities[i].base.level;
    }
  }
}


/* 3f0b:28eb */

/* Sum the strength of the active agents, per faction. */
void attact_sumAgentStrength(long far *own, long far *enemy)
{
  int i;
  uint8_t faction;

  *enemy = 0;
  *own = 0;
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].flags & 0xae4) {
      continue;
    }
    faction = Agnts[i].faction;
    if (faction != 0) {
      *enemy += Agnts[i].strength;
    } else {
      *own += Agnts[i].strength;
    }
  }
}


/* 3f0b:2997 */

/* Draw the clock dial for the time of day. */
void attact_drawTimeOfDay(void)
{
  unsigned hour;

  mapViewActive = 1;
  if (GTimeLo >= 15) {
    hour = GTimeLo - 15;
  } else {
    hour = GTimeLo;
  }
  if (hour >= 15) {
    hour = 14;
  }
  hour = hour * 12 / 15;
  blitLoadRleGfx(FAR_PTR_AT(timeOfDayGfx[hour]), MK_FP(0xa000, 0xc510));
  ovc13_blitAnimFrame();
}


/* 3f0b:2a09 */

/* Draw the balance-of-power bar for the cursor square (own share of men * level^2, averaged
   with the agents' strength when they are shown), or the clock when nobody fights there. */
void attact_drawAverageBar(void)
{
  brect_t barRect;
  brect_t clockRect;
  uint8_t hideCursor;
  long own;
  long enemy;
  unsigned len;
  unsigned agentLen;

  barRect = mouseSaveRect3;
  clockRect = mouseSaveRect2;
  if (GameRunning) {
    return;
  }
  hideCursor = !MiceNeedsUpdate ? 1 : 0;
  if (!draw_textArena()) {
    if (hideCursor) {
      miceRestoreArea(&clockRect);
    }
    attact_drawTimeOfDay();
    if (hideCursor) {
      miceBlitRect(&clockRect);
    }
    return;
  }
  attact_sumCursorStrength(&own, &enemy);
  if (own == 0 || enemy == 0) {
    if (hideCursor) {
      miceRestoreArea(&clockRect);
    }
    attact_drawTimeOfDay();
    if (hideCursor) {
      miceBlitRect(&clockRect);
    }
    return;
  }
  if (mapViewActive) {
    if (hideCursor) {
      miceRestoreArea(&clockRect);
    }
    blitLoadRleGfx(FAR_PTR_AT(nwpanel1Cut5Ofs), MK_FP(0xa000, 0xc510));
    blitLoadRleGfx(FAR_PTR_AT(panel01Cut3Ofs), MK_FP(0xa000, 0xc51d));
    if (hideCursor) {
      miceBlitRect(&clockRect);
    }
  }
  if (hideCursor) {
    miceRestoreArea(&barRect);
  }
  mapViewActive = 0;
  if (own == 0 && enemy != 0) {
    len = 0;
  } else if (own != 0 && enemy == 0) {
    len = 38;
  } else {
    len = 36L * own / (own + enemy) + 1;
  }
  if (AgntFlag1) {
    attact_sumAgentStrength(&own, &enemy);
    if (own != 0 || enemy != 0) {
      if (own == 0 && enemy != 0) {
        agentLen = 0;
      } else if (own != 0 && enemy == 0) {
        agentLen = 38;
      } else {
        agentLen = 36L * own / (own + enemy) + 1;
      }
      len = (len + agentLen) >> 1;
    }
  }
  if (0xc4 - len >= 0x9f) {
    driver_fillRect(0xdf, 0x9f, 0xe2, 0xc4 - len, 0x24, 0xa000);
  }
  if (len != 0) {
    driver_fillRect(0xdf, 0xc5 - len, 0xe2, 0xc4, 7, 0xa000);
  }
  if (hideCursor) {
    miceBlitRect(&barRect);
  }
}
