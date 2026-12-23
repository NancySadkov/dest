/*
 * turn.c, overlay 14 - map cells, square orders and the world turn.
 * original: 3f0b:0000 - 3f0b:2fbf (35 functions)
 *
 * The map is MAP_W x MAP_H cells.  GMapFlags[y][x] carries per-cell flag bits: bits 0-1 mark an
 * impassable cell, bit 4+dir an edge in direction dir and bit 8+dir whether that edge can be
 * crossed; 0x1000 << side marks a cell occupied by a unit of that side (0 player, 1 computer).
 *
 * Every map square that has orders has a squarerec_t in SquareRecs: for each of the five party
 * slots a cursor position in the square view and the number of units ordered there.
 * CurSquareRec is the working copy of the square under the cursor (GViewMapX, GViewMapY).
 */
#include "recovered.h"

#define MAP_W           148
#define MAP_H           60
#define MAX_SQUARE_RECS 300
#define PARTY_SLOTS     5
#define TICKS_PER_DAY   0x1800B0L       /* BIOS timer ticks between midnights */

/* entity_t.orders bits. */
#define ENTF_PRIO1      0x01    /* sent first when units are attracted */
#define ENTF_STAY       0x02    /* not available to be attracted */
#define ENTF_PRIO2      0x04    /* sent before ENTF_PRIO1 units; cleared when sent */

/* Path step `n` of entity `e` (a direction 0..3). */
#define ENT_PATH_STEP(e, n) (((e)->path[(n) >> 2] >> (((n) & 3) << 1)) & 3)

/* SquareRecCount is a far global elsewhere; this module addressed it through DS. */
#if defined(__BORLANDC__) || defined(__TURBOC__)
#define SQUARE_REC_COUNT (*(uint16_t near *)(uint16_t)&SquareRecCount)
#else
#define SQUARE_REC_COUNT SquareRecCount
#endif

/* The BIOS daily timer (0040:006c). */
#define BDA_TICKS (**(uint32_t far * far *)&BDA_DailyTimeCounter)

/* tickCountLo/tickCountHi: the turn counter, a long. */
#define TURN_COUNT (*(uint32_t far *)&tickCountLo)

/* The far pointer stored at `v` (a far_t, or an ofs word followed by its seg word). */
#define FAR_PTR_AT(v) (*(void far * far *)&(v))


/* 3f0b:0000 */

/* Whether neither (x,y) nor the cell below it is impassable. */
bool attact_twoCellsClear(int16_t x, int16_t y)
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
bool attact_cellHasFlags(int16_t x, int16_t y)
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
bool attact_isTerrainFlat(int16_t x, int16_t y)
{
  int16_t height[4];
  int16_t i;
  int16_t lo;
  int16_t hi;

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
bool attact_canPlaceUnit(int16_t x, int16_t y)
{
  uint8_t bldType;

  if (!attact_cellHasFlags(x, y)) {
    return 0;
  }
  if (!attact_isTerrainFlat(x, y)) {
    return 0;
  }
  bldType = GUnits[GUnitGrid[x][y]].bldType;
  if ((BuildingTypes[bldType].flags & BLDF_WALL) == 3) {
    return 0;
  }
  return 1;
}


/* 3f0b:027d */

/* Whether the step from (x,y) in direction `dir` is blocked: off the map, or across an edge that
   cannot be crossed (edges are ignored with `ignoreEdges`). */
bool attact_isBlocked(int16_t x, int16_t y, uint8_t dir, char ignoreEdges)
{
  uint8_t hasEdge;

  if (x + DirStepX[dir] < 2 || y + DirStepY[dir] < 0 ||
      x + DirStepX[dir] > MAP_W - 3 || y + DirStepY[dir] > MAP_H - 3) {
    return 1;
  }
  hasEdge = ((uint16_t)GMapFlags[y][x] >> (dir + 4)) & 1;
  if (!hasEdge || ignoreEdges) {
    return hasEdge;
  }
  return (((uint16_t)GMapFlags[y][x] >> (dir + 8)) & 1) ^ 1;
}


/* 3f0b:0362 */

/* attact_isBlocked, except that with `mapOnly` only leaving the map counts. */
bool attact_isBlockedDir(int16_t x, int16_t y, uint8_t dir, char ignoreEdges, char mapOnly)
{
  uint8_t hasEdge;

  if (x + DirStepX[dir] < 2 || y + DirStepY[dir] < 0 ||
      x + DirStepX[dir] > MAP_W - 3 || y + DirStepY[dir] > MAP_H - 3) {
    return 1;
  }
  if (mapOnly) {
    return 0;
  }
  hasEdge = ((uint16_t)GMapFlags[y][x] >> (dir + 4)) & 1;
  if (!hasEdge || ignoreEdges) {
    return hasEdge;
  }
  return (((uint16_t)GMapFlags[y][x] >> (dir + 8)) & 1) ^ 1;
}


/* 3f0b:0451 */

/* Units of party slot `slot` that are not standing on the cursor square and are not ordered
   to stay (order flag 2), at most 80. */
int16_t attact_countPartyUnits(uint8_t slot)
{
  uint8_t party;
  uint16_t i;
  int16_t count;

  count = 0;
  party = MenuItemEnabled[slot];
  if (party == NO_PARTY) {
    return 0;
  }
  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].party == party &&
        ((uint16_t)Entities[i].x < (uint16_t)(GViewMapX - 2) || (uint16_t)Entities[i].x > GViewMapX + 1 ||
         Entities[i].y != GViewMapY) &&
        !(Entities[i].orders & ENTF_STAY)) {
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
int16_t attact_scaleToPartyUnits(int16_t value, uint8_t slot)
{
  int16_t scaled;

  callResultTemp = attact_countPartyUnits(slot);
  scaled = (int32_t)value * (callResultTemp + 1) / 81;
  return scaled;
}


/* 3f0b:057a */

void clearSquareRecords(void)
{
  SQUARE_REC_COUNT = 0;
}


/* 3f0b:0585 */

/* The orders of square (x,y): its SquareRecs entry, or DefaultSquareRec. */
squarerec_t far *attact_lookupSquareRecord(int16_t x, int16_t y)
{
  uint16_t i;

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
  uint16_t i;

  for (i = 0; i < SQUARE_REC_COUNT; i++) {
    if (SquareRecs[i].x == GViewMapX && SquareRecs[i].y == GViewMapY) {
      memcpy(&CurSquareRec, &SquareRecs[i], sizeof(squarerec_t));
      SquareRecIndex = i;
      return;
    }
  }
  DefaultSquareRec.x = GViewMapX;
  DefaultSquareRec.y = GViewMapY;
  memcpy(&CurSquareRec, &DefaultSquareRec, sizeof(squarerec_t));
  SquareRecIndex = SQUARE_REC_COUNT;
}


/* 3f0b:0685 */

/* Refresh the agents' shown strength, then store CurSquareRec back into SquareRecs (dropping it
   when it holds only defaults; the oldest record makes room when the table is full) and send
   units to match its orders. */
void attact_refreshAgentState(void)
{
  int16_t i;

  if (AgntFlag1) {
    if (sprite_cellWindowFlagged()) {
      for (i = 0; i < AgntCount; i++) {
        Agnts[i].entity->hp = Agnts[i].strength;
      }
    } else {
      for (i = 0; i < AgntCount; i++) {
        Agnts[i].entity->hp = Agnts[i].entity->hpMax;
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
uint32_t attact_tickDelta(uint32_t since)
{
  uint32_t now;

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
int16_t attact_spareUnitSlots(int16_t owner)
{
  uint8_t out;
  uint8_t i;
  uint16_t slots;

  out = 0;
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].owner == owner && Agnts[i].moveState != 2 && !(Agnts[i].flags & AF_INACTIVE)) {
      out++;
    }
  }
  slots = (Entities[owner].troops + 15) / 16;
  if (out > slots) {
    return 0;
  }
  return slots - out;
}


/* 3f0b:0941 */

/* Recount the units of `party` ordered to square (x,y) into its SquareRecs entry.  When the
   count changes on the cursor square the party's menu row is redrawn, or flagged in
   `dirtyRows` when that is given. */
void attact_updateSquareCount(uint16_t x, uint16_t y, uint8_t party, uint8_t far *dirtyRows)
{
  uint16_t col;
  uint16_t i;
  uint16_t count;
  uint16_t e;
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
      if (alignUp4(Entities[e].destX) == col && Entities[e].destY == y &&
          Entities[e].party == party) {
        count++;
      }
    }
    if (SquareRecs[i].count[slot] != count) {
      SquareRecs[i].count[slot] = count;
      if (alignUp4(GViewMapX) == col && GViewMapY == y) {
        if (dirtyRows != NULL) {
          dirtyRows[slot] = 1;
        } else {
          fight_redrawMenuRow(slot);
        }
      }
    }
  }
}


/* 3f0b:0ade */

/* Order entity `index` to square (destX,destY) (0,0: no order; also when it is already there)
   and recount both the old and the new destination. */
void attact_initEntity(int16_t index, uint16_t destX, uint16_t destY, uint8_t far *dirtyRows)
{
  uint16_t oldX;
  uint16_t oldY;

  Entities[index].pathPos = 0;
  Entities[index].pathLen = 0;
  oldX = Entities[index].destX;
  oldY = Entities[index].destY;
  if (Entities[index].x == destX && Entities[index].y == destY) {
    destX = 0;
    destY = 0;
  }
  Entities[index].destX = destX;
  Entities[index].destY = destY;
  if (oldX != 0 || oldY != 0) {
    attact_updateSquareCount(oldX, oldY, Entities[index].party, dirtyRows);
  }
  if (destX != 0 || destY != 0) {
    attact_updateSquareCount(destX, destY, Entities[index].party, dirtyRows);
  }
}


/* 3f0b:0c2a */

/* Mark the cells occupied by each side, then report entities that are in contact with the
   other side (both side bits set around them) as engaged, and clear the mark of those that
   are no longer.  Sounds are played for changes on the cursor square. */
void attact_reportEngagements(void)
{
  uint8_t soundOn;
  uint16_t flags;
  uint16_t gindex;
  int16_t x;
  int16_t y;
  uint8_t sawPlayer;
  uint8_t sawEnemy;
  char msg[80];
  uint16_t i;
  int16_t k;

  driver_clearMapFlagsRect((uint32_t)GMapFlags, 0, 0, MAP_W - 1, MAP_H - 1, 0xcfff);
  for (i = 0; i < EntityCount; i++) {
    gindex = Entities[i].gindex;
    x = Entities[i].x;
    y = Entities[i].y;
    GMapFlags[y][x] |= 0x1000 << AgntGs[gindex].ai;
  }
  sawPlayer = 0;
  sawEnemy = 0;
  soundOn = sprite_cellWindowFlagged();
  for (i = 0; i < EntityCount; i++) {
    x = alignUp4(Entities[i].x);
    y = Entities[i].y;
    flags = 0;
    for (k = 0; k < 4; k++) {
      flags |= GMapFlags[y][x + k - 2] & 0x3000;
    }
    if (flags == 0x3000) {
      if (Entities[i].engaged) {
        continue;
      }
      if (!GameRunning && AgntGs[Entities[i].gindex].ai == SIDE_PLAYER) {
        uiNotify(stsprintf(msg, "Intelligence reports %s unit engaged in combat. (%d, %d)",
                           AgntGs[Entities[i].gindex].name,
                           alignUp4(Entities[i].x), Entities[i].y), 0xa000);
      }
      Entities[i].engaged = 1;
      if (!bldrec_isCursorCell(Entities[i].x, Entities[i].y)) {
        continue;
      }
      if (AgntGs[Entities[i].gindex].ai != SIDE_PLAYER) {
        sawEnemy = 1;
      } else {
        sawPlayer = 1;
      }
    } else {
      if (!Entities[i].engaged) {
        continue;
      }
      if (bldrec_isCursorCell(Entities[i].x, Entities[i].y)) {
        if (AgntGs[Entities[i].gindex].ai != SIDE_PLAYER) {
          play_sfx(MUS_CUE5A, 0);
        } else {
          play_sfx(MUS_CUE7, 0);
        }
      }
      Entities[i].engaged = 0;
      Entities[i].hp = Entities[i].hpMax;
    }
  }
  if (sawEnemy || sawPlayer) {
    if (!soundOn) {
      stop_audio();
      CurSfxType3 = AUDIO_NONE;
      play_sfx(MUS_CUE5B, 0);
    } else if (sawPlayer) {
      play_sfx(MUS_CUE4, 0);
    } else if (sawEnemy) {
      play_sfx(MUS_CUE6, 0);
    }
  }
  GGameState = 0x3d;
  if (DebugVerbose) {
    printf("%d \r", GGameState);
  }
  bldrec_checkAllAbandoned();
}


/* 3f0b:1082 */

/* One world turn: every entity with an order takes a step along its path or toward its
   destination; units arriving at a square are taken off its order count, and when agents are
   shown (AgntFlag1) units entering or leaving the cursor square are deployed or recalled.
   Then engagements, fights, removals and strongholds are processed. */
void attact_advanceWorld(void)
{
  entity_t far *e;
  uint16_t i;
  uint16_t r;
  int16_t s;
  int16_t startX;
  int16_t startY;
  int16_t stepX;
  int16_t stepY;
  int16_t dir;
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
    e = &Entities[i];
    if (alignUp4(e->destX) == alignUp4(e->x) && e->destY == e->y) {
      attact_initEntity(i, e->destX, e->destY, dirtyRows);
    }
    if ((e->destX | e->destY) == 0) {
      continue;
    }
    if (e->engaged) {
      continue;
    }
    mapOnly = (AgntGs[e->gindex].flags2 & 0x4000) ? 1 : 0;
    startX = e->x;
    startY = e->y;
    side = AgntGs[e->gindex].ai;
    if (e->pathPos < e->pathLen) {
      /* follow the planned path; an obstacle cancels it */
      e->target = ENT_PATH_STEP(e, e->pathPos);
      if (!attact_isBlocked(e->x, e->y, e->target, side)) {
        e->x += DirStepX[e->target];
        e->y += DirStepY[e->target];
        e->pathPos++;
      } else {
        e->pathPos = 0;
        e->pathLen = 0;
      }
    } else {
      /* head straight for the destination, x or y first at random */
      stepX = shapes_signum(e->destX - e->x);
      stepY = shapes_signum(e->destY - e->y);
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
      } else if (path_planPath(i)) {
        /* a path was planned: take its first step */
        e->target = ENT_PATH_STEP(e, e->pathPos);
        if (!attact_isBlocked(startX, startY, e->target, side)) {
          e->x += DirStepX[e->target];
          e->y += DirStepY[e->target];
          e->pathPos++;
        }
      } else if (!path_buildPathStep(i, &moved, dirtyRows) &&
                 AgntGs[e->gindex].ai == SIDE_PLAYER) {
        attact_initEntity(i, e->targetX, e->targetY, dirtyRows);
      }
    }
    moved = 1;
    if (alignUp4(e->destX) == alignUp4(e->x) && e->destY == e->y) {
      /* arrived */
      e->destX = 0;
      e->destY = 0;
      if (e->party == NO_PARTY) {
        slot = NO_PARTY;
      } else {
        slot = GLeaderSheets[e->party]->partySlot;
      }
      if (slot != NO_PARTY) {
        for (r = 0; r < SQUARE_REC_COUNT; r++) {
          if (alignUp4(SquareRecs[r].x) == alignUp4(e->x) && SquareRecs[r].y == e->y) {
            attact_decrementCounter(&SquareRecs[r].count[slot]);
            if (SquareRecs[r].y == GViewMapY &&
                alignUp4(SquareRecs[r].x) == alignUp4(GViewMapX)) {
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
    isHere = ((uint16_t)e->x >= (uint16_t)(GViewMapX - 2) && (uint16_t)e->x <= GViewMapX + 1 && e->y == GViewMapY) ? 1 : 0;
    wasHere = ((uint16_t)startX >= (uint16_t)(GViewMapX - 2) && (uint16_t)startX <= GViewMapX + 1 && startY == GViewMapY)
              ? 1 : 0;
    if (!(wasHere | isHere)) {
      continue;
    }
    if (!wasHere) {
      /* entered the cursor square: deploy its agents */
      sprite_clearVisited();
      n = (e->troops + 15) / 16;
      dir = (e->target & 1) ? e->target - 2 : 0;
      while (n--) {
        sprite_addEntityAgent(i, dir, 0);
      }
    } else if (!isHere) {
      /* left the cursor square: recall its agents */
      n = (e->troops + 15) / 16;
      while (n--) {
        agnt_releaseEntity(&Entities[i]);
      }
    } else if (wasHere && isHere) {
      for (n = attact_spareUnitSlots(i); n != 0; n--) {
        dir = (e->target & 1) ? e->target - 2 : 0;
        if (!sprite_addEntityAgent(i, dir, 0)) {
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
  bldrec_checkAllAbandoned();
  GGameState = 0xc;
  if (DebugVerbose) {
    printf("%d %d %d  \r", GGameState, debugEmptyCellCount, debugStaleTickCount);
  }
  battle_runBattles(&moved);
  GGameState = 0x1f;
  if (moved) {
    constr_redrawBattleView();
    GGameState = 0x13;
  }
  attact_findSquareRecord();
  GGameState = 0x1d;
  for (s = 0; s <= 4; s++) {
    if (dirtyRows[s]) {
      fight_redrawMenuRow(s);
    }
  }
  GGameState = 0x1e;
  GGameState = 0xd;
  if (DebugVerbose) {
    printf("%d %d %d  \r", GGameState, debugEmptyCellCount, debugStaleTickCount);
  }
  battle_checkStrongholds();
  GGameState = 0xe;
  mapDirty = 1;
}


/* 3f0b:18fe */

/* Show the attraction line of party slot `slot` ("Attracting %d of a possible %d ..."),
   clamping its order to the units available; only when the order changed unless `force`. */
void attact_updateAttractEntry(int16_t slot, int16_t force)
{
  uint8_t kind;
  uint8_t party;
  uint16_t count;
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
  if (bldrec_findDryColumn(GViewMapX, GViewMapY) < 0) {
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
                       GUnitDescriptions[CLASS_NOUN + kind],
                       fight_pluralSuffix(count)), 0xa000);
}


/* 3f0b:1a2f */

/* The unit of `party` nearest to square (x,y) (distance |dx| + 2|dy| in columns) that is not
   already there or ordered there and fits `mode`: 0 any free unit, 1 a free unit without an
   order, 2 a unit flagged ENTF_PRIO1, 3 a unit flagged ENTF_PRIO2. */
bool attact_findNearestUnit(uint16_t far *found, int16_t mode, uint8_t party, uint16_t x, uint16_t y)
{
  uint16_t best;
  uint16_t dist;
  uint16_t i;

  best = 0xffff;
  x = alignUp4(x);
  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].party != party) {
      continue;
    }
    dist = abs(alignUp4(Entities[i].x) - x) + abs(Entities[i].y - y) * 2;
    if (dist == 0) {
      continue;
    }
    if (dist >= best) {
      continue;
    }
    if (alignUp4(Entities[i].destX) == x && Entities[i].destY == y) {
      continue;
    }
    if ((mode == 0 && !(Entities[i].orders & ENTF_STAY)) ||
        (mode == 1 && Entities[i].destX == 0 && Entities[i].destY == 0 &&
         !(Entities[i].orders & ENTF_STAY)) ||
        (mode == 2 && (Entities[i].orders & ENTF_PRIO1)) ||
        (mode == 3 && (Entities[i].orders & ENTF_PRIO2))) {
      best = dist;
      *found = i;
    }
  }
  return best != 0xffff;
}


/* 3f0b:1bfc */

/* The unit of `party` ordered to square (x,y) that is farthest from it. */
bool attact_findFarthestOrdered(uint16_t far *found, uint8_t party, uint16_t x, uint16_t y)
{
  uint16_t best;
  uint16_t dist;
  uint16_t i;

  best = 0;
  x = alignUp4(x);
  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].party != party) {
      continue;
    }
    dist = abs(alignUp4(Entities[i].x) - x) + abs(Entities[i].y - y) * 2;
    if (dist > best && alignUp4(Entities[i].destX) == x && Entities[i].destY == y) {
      best = dist;
      *found = i;
    }
  }
  return best > 0;
}


/* 3f0b:1cfb */

/* The unit of `party` farthest from square (x,y). */
bool attact_findFarthestUnit(uint16_t far *found, uint8_t party, uint16_t x, uint16_t y)
{
  uint16_t best;
  uint16_t dist;
  uint16_t i;

  best = 0;
  x = alignUp4(x);
  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].party != party) {
      continue;
    }
    dist = abs(alignUp4(Entities[i].x) - x) + abs(Entities[i].y - y) * 2;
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
  uint16_t col;
  int16_t destX;
  int16_t off;
  uint16_t e;
  int16_t slot;
  int16_t n;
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
      party = Entities[e].party;
      if (party != NO_PARTY && GLeaderSheets[party]->partySlot == slot &&
          alignUp4(Entities[e].destX) == col && Entities[e].destY == rec->y) {
        n++;
      }
    }
    party = MenuItemEnabled[slot];
    if (rec->count[slot] == n) {
      continue;
    }
    while (rec->count[slot] > n && attact_findNearestUnit(&e, 3, party, rec->x, rec->y)) {
      Entities[e].pathLen = 0;
      Entities[e].destX = destX;
      Entities[e].destY = rec->y;
      Entities[e].orders &= ~ENTF_PRIO2;
      n++;
    }
    while (rec->count[slot] > n && attact_findNearestUnit(&e, 2, party, rec->x, rec->y)) {
      Entities[e].pathLen = 0;
      Entities[e].destX = destX;
      Entities[e].destY = rec->y;
      n++;
    }
    while (rec->count[slot] > n && attact_findNearestUnit(&e, 1, party, rec->x, rec->y)) {
      Entities[e].pathLen = 0;
      Entities[e].destX = destX;
      Entities[e].destY = rec->y;
      n++;
    }
    while (rec->count[slot] > n && attact_findNearestUnit(&e, 0, party, rec->x, rec->y)) {
      Entities[e].pathLen = 0;
      Entities[e].destX = destX;
      Entities[e].destY = rec->y;
      n++;
    }
    while (rec->count[slot] < n && attact_findFarthestOrdered(&e, party, rec->x, rec->y)) {
      Entities[e].pathLen = 0;
      Entities[e].destX = Entities[e].targetX;
      Entities[e].destY = Entities[e].targetY;
      n--;
    }
  }
}


/* 3f0b:21ef */

/* The order of party slot `slot` on the cursor square as a 0..80 bar length. */
uint8_t attact_statPercent(uint8_t slot)
{
  uint16_t len;

  callResultTemp = attact_countPartyUnits(slot);
  if (callResultTemp != 0) {
    len = 80L * (uint16_t)CurSquareRec.count[slot] / (int32_t)callResultTemp;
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
  int16_t span;
  int16_t across;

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
  int16_t span;
  int16_t across;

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
bool attact_walkAligned(int16_t far *x, int16_t y, uint8_t dir, char ignoreEdges)
{
  int16_t nx;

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
void attact_stepRandomDir(entity_t far *e, uint8_t dir)
{
  int16_t x;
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
  e->x = bldrec_nearestDryColumn(x + DirStepX[dir], e->y);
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
  timePassing = 0;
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
    intel_runLeaderAi();
  }
  if (++seasonTimer >= 15) {
    seasonTimer = 0;
    GGameState = 5;
    if (DebugVerbose) {
      printf("%d \r", GGameState);
    }
    party_spawnForLeaders();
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
  uint16_t i;
  int16_t n;
  uint8_t dir;

  for (i = 0; i < EntityCount; i++) {
    if (!bldrec_isCursorCell(Entities[i].x, Entities[i].y)) {
      continue;
    }
    for (n = attact_spareUnitSlots(i); n != 0; n--) {
      dir = (Entities[i].target & 1) ? Entities[i].target - 2 : 0;
      if (!sprite_addEntityAgent(i, dir, 0)) {
        break;
      }
    }
  }
}


/* 3f0b:277b */

/* Sum men * level^2 of the units on the cursor square, per side. */
void attact_sumCursorStrength(int32_t far *own, int32_t far *enemy)
{
  uint16_t i;
  uint8_t side;

  *enemy = 0;
  *own = 0;
  for (i = 0; i < EntityCount; i++) {
    if (!bldrec_isCursorCell(Entities[i].x, Entities[i].y)) {
      continue;
    }
    side = AgntGs[Entities[i].gindex].ai;
    if (side != 0) {
      *enemy += (int16_t)(Entities[i].troops * Entities[i].level * Entities[i].level);
    } else {
      *own += (int16_t)(Entities[i].troops * Entities[i].level * Entities[i].level);
    }
  }
}


/* 3f0b:28eb */

/* Sum the strength of the active agents, per faction. */
void attact_sumAgentStrength(int32_t far *own, int32_t far *enemy)
{
  int16_t i;
  uint8_t faction;

  *enemy = 0;
  *own = 0;
  for (i = 0; i < AgntCount; i++) {
    if (Agnts[i].flags & AF_INACTIVE) {
      continue;
    }
    faction = Agnts[i].faction;
    if (faction != SIDE_PLAYER) {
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
  uint16_t hour;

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
  minimap_blitAnimFrame();
}


/* 3f0b:2a09 */

/* Draw the balance-of-power bar for the cursor square (own share of men * level^2, averaged
   with the agents' strength when they are shown), or the clock when nobody fights there. */
void attact_drawAverageBar(void)
{
  brect_t barRect;
  brect_t clockRect;
  uint8_t hideCursor;
  int32_t own;
  int32_t enemy;
  uint16_t len;
  uint16_t agentLen;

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
  if ((uint16_t)(0xc4 - len) >= 0x9f) {
    driver_fillRect(0xdf, 0x9f, 0xe2, 0xc4 - len, 0x24, 0xa000);
  }
  if (len != 0) {
    driver_fillRect(0xdf, 0xc5 - len, 0xe2, 0xc4, 7, 0xa000);
  }
  if (hideCursor) {
    miceBlitRect(&barRect);
  }
}
