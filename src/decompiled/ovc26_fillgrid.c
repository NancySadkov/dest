/*
 * ovc26_fillgrid.c - path finding for the map entities.
 * original: 5d45:0000 - 5d45:0a7f (3 functions)
 *
 * ovc26_floodFill runs a breadth-first search over the map around a start cell and writes each
 * reached cell's distance (1 for the start cell, 2 for its neighbours, ...) into FillGrid, a
 * FILL_SIZE x FILL_SIZE window centred on the start cell.  ovc26_nearestCursorCell walks that
 * grid back from the entity's destination to plan its path; ovc26_randomStepToDest instead
 * makes a computer-controlled entity build its way one step toward its destination.
 */
#include "recovered.h"

#define FillGrid (*(unsigned char far * near *)(unsigned)&FillGrid)
#define FILL_SIZE       161             /* the fill grid is FILL_SIZE x FILL_SIZE cells */
#define FILL_CENTRE     80              /* grid coordinate of the start cell */
#define FILL_MAX_DEPTH  80              /* the search stops after this many rings */
#define FILL_QUEUE_MAX  300             /* cells one ring may hold */
#define PATH_MAX        80              /* steps a path can hold (20 bytes, 2 bits per step) */
#define STALE_TICKS     25              /* a path is replanned at most this often */

#define DIR_NORTH       0
#define DIR_EAST        1
#define DIR_SOUTH       2
#define DIR_WEST        3

#define BLDF_BLOCKS_PATH 0x0C           /* BuildingTypes[].flags: cannot be built over */
#define AGF_STATIONARY  0x80            /* agntG_t.flags: the agent never walks */

#define SPR_PATH_EW     0xA0            /* construction drawn for an east/west step */
#define SPR_PATH_NS     0xA1            /* construction drawn for a north/south step */

/* Entity fields that the agnt_t layout does not name (see ovc14_attact.c). */
#define ENT_ENGAGED(e)  AGNT_FIELD(e, entity, 1)    /* +0x18: engaged in combat */
#define ENT_PARTY(e)    AGNT_FIELD(e, entity, 3)    /* +0x1a: owning leader */
#define ENT_PATH(e)     ((uint8_t far *)&(e)->owner) /* +0x1b: path, 2 bits per step */
#define ENT_PATHLEN(e)  AGNT_FIELD(e, state, 0)     /* +0x30: number of steps in the path */
#define ENT_PATHPOS(e)  ((e)->faction)              /* +0x2f: next step of the path */
#define ENT_ORDERS(e)   AGNT_FIELD(e, flags32, 1)   /* +0x33: order bits */

/* Fill grid cell (gx, gy). */
#define FILL_CELL(gx, gy) (((unsigned char (far *)[FILL_SIZE])FillGrid)[gx][gy])


/* 5d45:0000 */

/* Breadth-first fill from map cell (x, y): every cell reachable within FILL_MAX_DEPTH steps
   gets its distance + 1 in FillGrid, the start cell landing at (FILL_CENTRE, FILL_CENTRE).
   ignoreBlocked is passed on to attact_isBlocked. */
void ovc26_floodFill(int x, int y, uint8_t ignoreBlocked)
{
  int xOfs;                     /* map x -> grid x */
  int yOfs;                     /* map y -> grid y */
  int i;
  int count;                    /* cells in the current ring */
  int far *nextX;
  int far *nextY;
  int far *swap;
  int far *curX;
  int far *curY;
  uint8_t depth;
  int nextCount;
  int queueX0[FILL_QUEUE_MAX];
  int queueY0[FILL_QUEUE_MAX];
  int queueX1[FILL_QUEUE_MAX];
  int queueY1[FILL_QUEUE_MAX];

  _fmemset(FillGrid, 0, (unsigned)FILL_SIZE * FILL_SIZE);
  xOfs = FILL_CENTRE - x;
  yOfs = FILL_CENTRE - y;
  count = 1;
  curX = queueX0;
  curY = queueY0;
  nextX = queueX1;
  nextY = queueY1;
  FILL_CELL(x + xOfs, y + yOfs) = 1;
  curX[0] = x;
  curY[0] = y;
  for (depth = 2; depth <= FILL_MAX_DEPTH; depth++) {
    nextCount = 0;
    for (i = 0; i < count; i++) {
      x = curX[i];
      y = curY[i];
      if (!FILL_CELL(x + xOfs - 1, y + yOfs) && !attact_isBlocked(x, y, DIR_WEST, ignoreBlocked) &&
          nextCount < FILL_QUEUE_MAX) {
        FILL_CELL(x + xOfs - 1, y + yOfs) = depth;
        nextX[nextCount] = x - 1;
        nextY[nextCount] = y;
        nextCount++;
      }
      if (!FILL_CELL(x + xOfs + 1, y + yOfs) && !attact_isBlocked(x, y, DIR_EAST, ignoreBlocked) &&
          nextCount < FILL_QUEUE_MAX) {
        FILL_CELL(x + xOfs + 1, y + yOfs) = depth;
        nextX[nextCount] = x + 1;
        nextY[nextCount] = y;
        nextCount++;
      }
      if (!FILL_CELL(x + xOfs, y + yOfs - 1) && !attact_isBlocked(x, y, DIR_NORTH, ignoreBlocked) &&
          nextCount < FILL_QUEUE_MAX) {
        FILL_CELL(x + xOfs, y + yOfs - 1) = depth;
        nextX[nextCount] = x;
        nextY[nextCount] = y - 1;
        nextCount++;
      }
      if (!FILL_CELL(x + xOfs, y + yOfs + 1) && !attact_isBlocked(x, y, DIR_SOUTH, ignoreBlocked) &&
          nextCount < FILL_QUEUE_MAX) {
        FILL_CELL(x + xOfs, y + yOfs + 1) = depth;
        nextX[nextCount] = x;
        nextY[nextCount] = y + 1;
        nextCount++;
      }
    }
    if (nextCount == 0) {
      break;
    }
    count = nextCount;
    swap = nextX;
    nextX = curX;
    curX = swap;
    swap = nextY;
    nextY = curY;
    curY = swap;
  }
}


/* 5d45:031f */

/* Plan entity `entityIndex`'s path to its destination: flood-fill around it and walk the
   fill grid back from the destination (or, if that is unreachable, from the reachable cell
   nearest to it).  Returns 1 when a path was stored, 0 when the entity was replanned too
   recently or there is nowhere to go (its order is then dropped). */
bool ovc26_nearestCursorCell(int entityIndex)
{
  uint8_t far *cell;
  agnt_t far *e;
  unsigned bestDist;
  unsigned dist;
  uint8_t steps;
  uint8_t dir;
  uint8_t gindex;
  int destOfsX;                 /* map position - FILL_CENTRE - destination */
  int destOfsY;
  int bestX;
  int bestY;
  int bitPos;
  int i;
  uint8_t path[PATH_MAX];
  register int gx;
  register int gy;

  e = &Entities[entityIndex].base;
  gindex = e->gindex;
  if (GameTick - ((entity_t far *)e)->tick < STALE_TICKS) {
    return 0;
  }
  debugStaleTickCount++;
  ovc26_floodFill(e->x, e->y, AgntGs[gindex].ai);

  gx = e->destX - (e->x - FILL_CENTRE);
  if (gx < 0) {
    gx = 0;
  }
  if (gx >= FILL_SIZE) {
    gx = FILL_SIZE - 1;
  }
  gy = e->destY - (e->y - FILL_CENTRE);
  if (gy < 0) {
    gy = 0;
  }
  if (gy >= FILL_SIZE) {
    gy = FILL_SIZE - 1;
  }

  if (FILL_CELL(gx, gy) == 0) {
    /* the destination was not reached: head for the reached cell nearest to it */
    debugEmptyCellCount++;
    bestDist = 0xFFFF;
    destOfsX = (e->x - FILL_CENTRE) - e->destX;
    destOfsY = (e->y - FILL_CENTRE) - e->destY;
    cell = FillGrid;
    for (gx = 0; gx < FILL_SIZE; gx++) {
      for (gy = 0; gy < FILL_SIZE; gy++) {
        if (*cell++ != 0) {
          dist = abs(destOfsX + gx) + abs(destOfsY + gy);
          if (dist < bestDist) {
            bestDist = dist;
            bestX = gx;
            bestY = gy;
          }
        }
      }
    }
    if (bestDist == 0xFFFF) {
      ENT_PATHPOS(e) = 0;
      ENT_PATHLEN(e) = 0;
      ((entity_t far *)e)->tick = GameTick;
      return 0;
    }
    gx = bestX;
    gy = bestY;
  }

  if (gx == FILL_CENTRE && gy == FILL_CENTRE) {
    ENT_PATHPOS(e) = 0;
    ENT_PATHLEN(e) = 0;
    ((entity_t far *)e)->tick = GameTick;
    return 0;
  }

  /* walk down the distances to the start cell, recording the steps reversed */
  steps = 0;
  while (FILL_CELL(gx, gy) != 1) {
    for (dir = 0; dir < 4; dir++) {
      if (gx + DirStepX[dir] >= 0 && gx + DirStepX[dir] < FILL_SIZE &&
          gy + DirStepY[dir] >= 0 && gy + DirStepY[dir] < FILL_SIZE &&
          FILL_CELL(gx + DirStepX[dir], gy + DirStepY[dir]) + 1 == FILL_CELL(gx, gy)) {
        break;
      }
    }
    if (dir >= 4) {
      stExit(0x19);
    }
    path[steps] = dir ^ 2;
    steps++;
    gx += DirStepX[dir];
    gy += DirStepY[dir];
  }
  if (steps == 0) {
    ENT_PATHPOS(e) = 0;
    ENT_PATHLEN(e) = 0;
    ((entity_t far *)e)->tick = GameTick;
    return 0;
  }

  _fmemset(ENT_PATH(e), 0, PATH_MAX / 4);
  ENT_PATHLEN(e) = steps;
  bitPos = 0;
  for (i = steps - 1; i >= 0; i--, bitPos++) {
    ENT_PATH(e)[bitPos >> 2] |= path[i] << ((bitPos & 3) << 1);
  }
  ENT_PATHPOS(e) = 0;
  return 1;
}


/* 5d45:06f0 */

/* Make a computer-controlled, mobile, unengaged entity take one step toward its destination by
   laying a path construction on the next cell (randomly east/west or north/south when both
   would do) and sending it there.  Returns 1 when the step was taken. */
bool ovc26_randomStepToDest(int entityIndex, uint8_t far *moved, uint8_t far *dirtyRows)
{
  unsigned destX;
  unsigned destY;
  uint8_t sprite;
  uint8_t unitType;
  uint8_t placed;
  int stepY;
  int x;
  int y;
  register int stepX;

  if (AgntGs[Entities[entityIndex].base.gindex].ai == 0) {
    return 0;
  }
  if (AgntGs[Entities[entityIndex].base.gindex].flags & AGF_STATIONARY) {
    return 0;
  }
  if (ENT_ENGAGED(&Entities[entityIndex].base) != 0) {
    return 0;
  }
  x = Entities[entityIndex].base.x;
  y = Entities[entityIndex].base.y;
  destX = Entities[entityIndex].base.destX;
  destY = Entities[entityIndex].base.destY;
  stepX = ovc07_signum(Entities[entityIndex].base.destX - x);
  stepY = ovc07_signum(Entities[entityIndex].base.destY - y);
  if (stepX != 0 && (GMapFlags[y + 1][x + stepX] & 3) == 0) {
    stepX = 0;
  }
  if (stepY != 0 && (GMapFlags[y + stepY + 1][x] & 3) == 0) {
    stepY = 0;
  }
  if (stepX == 0 && stepY == 0) {
    return 0;
  }
  /* the original tests stepX twice here (stepY was surely meant), so a diagonal step is
     only thinned out when stepX is set - which it always is, making this a coin toss
     between the two axes whenever stepX != 0 */
  if (stepX != 0 && stepX != 0) {
    if (randBelow(2) == 0) {
      stepX = 0;
    } else {
      stepY = 0;
    }
  }
  if (stepX != 0) {
    sprite = SPR_PATH_EW;
  } else {
    sprite = SPR_PATH_NS;
  }
  unitType = ovc45_getUnitType(x + stepX, y + stepY);
  placed = 0;
  if ((BuildingTypes[unitType].flags & BLDF_BLOCKS_PATH) == 0) {
    createConstructionRecordFar(sprite, x + stepX, y + stepY, moved,
                                ENT_PARTY(&Entities[entityIndex].base));
    placed = 1;
  }
  if (!placed) {
    return 0;
  }
  attact_initEntity(entityIndex, x + stepX, y + stepY, dirtyRows);
  Entities[entityIndex].base.targetX = x + stepX;
  Entities[entityIndex].base.targetY = y + stepY;
  ENT_ORDERS(&Entities[entityIndex].base) |= 2;
  ENT_ORDERS(&Entities[entityIndex].base) &= 0xFA;
  ovc25_countAtColumn(ENT_PARTY(&Entities[entityIndex].base), 1, destX, destY);
  return 1;
}
