/*
 * ovc25_intel.c - the enemy leaders' unit orders and the spy/intelligence warnings.
 * original: 5b66:0000 - 5b66:1be8 (15 functions; 1be9..1def is overlay data)
 *
 * Once per turn ovc25_runLeaderAi recounts, for every active leader, its units and the enemy
 * units around its stronghold, finds the nearest enemy unit and the nearest leader of another
 * faction, and then gives the leader's units their orders: defend the stronghold, march on the
 * nearest enemy leader, or send out a scout.  The "Spies report ..." and "... attacking."
 * warnings are raised on the way.  Finally ovc25_spreadUnits moves one unit off every map
 * column that holds a stack of idle units.
 *
 * Map columns are 4 cells wide: alignUp4(x) is the column of x.
 */
#include "recovered.h"

#define NO_ENTITY       0xffffu
#define NO_LEADER       0xff
#define SCREEN_SEG      0xa000          /* uiNotify: draw straight to VGA memory */
#define SFX_ALARM       0x52

/* entity_t.orders bits. */
#define ORD_MOVING      0x01
#define ORD_STAY        0x02            /* has orders of its own (ENTF_STAY), not available */
#define ORD_RESERVED    0x08            /* already given a place by the current pass */

/* char_sheet_t reportState values. */
#define REPORT_IDLE     0
#define REPORT_DEFEND   1
#define REPORT_MARCH    2

#define SHEET_WARNED    0x01            /* char_sheet_t flags5d: attack warning given */

/* The class record's level and level bonus, read here as unsigned ratings. */
#define GCLS_RATING_A(g)    ((unsigned char)AgntGs[g].level)    /* +0x43 */
#define GCLS_RATING_B(g)    ((unsigned char)AgntGs[g].levelBonus)    /* +0x44 */

/* The hex distance between two points: half the x distance plus the y distance. */
#define HEX_DIST(x1, y1, x2, y2) (abs((x1) - (x2)) / 2 + abs((y1) - (y2)))


/* 5b66:0000 */

/* The first unit of `party` that has no orders of its own and is neither on (x, y) nor
   already heading for (destX, destY); -1 if there is none. */
int16_t ovc25_findFreeEntity(char party, int16_t x, int16_t y, int16_t destX, int16_t destY)
{
  uint16_t i;

  destX = alignUp4(destX);
  x = alignUp4(x);
  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].party == party && !(Entities[i].orders & ORD_STAY)) {
      if ((alignUp4(Entities[i].x) == x && Entities[i].y == y) ||
          alignUp4(Entities[i].destX) != destX || Entities[i].destY != destY) {
        return i;
      }
    }
  }
  return -1;
}


/* 5b66:00ff */

/* Mark the units of `party` that are on or heading for (destX, destY) as reserved, then send
   up to `count` more units from (x, y) there. */
int16_t ovc25_placePartyAt(char party, unsigned char count, int16_t destX, int16_t destY, int16_t x, int16_t y)
{
  int16_t sent;
  int16_t i;

  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].party != party) {
      continue;
    }
    if ((alignUp4(Entities[i].x) == alignUp4(destX) && Entities[i].y == destY) ||
        (alignUp4(Entities[i].destX) == alignUp4(destX) &&
         Entities[i].destY == destY)) {
      Entities[i].orders |= ORD_RESERVED;
    }
  }
  if (count != 0) {
    for (sent = 0; sent < count; sent++) {
      i = ovc25_findFreeEntity(party, x, y, destX, destY);
      if (i < 0) {
        break;
      }
      Entities[i].pathLen = 0;
      Entities[i].destX = destX;
      Entities[i].destY = destY;
      Entities[i].orders |= ORD_RESERVED;
    }
  }
  return -1;
}


/* 5b66:028d */

/* Find the unit of `party` nearest to (x, y) (but not on it) that has no orders of its own
   and, unless `includeReserved`, is not reserved.  Stores its index in *found. */
char ovc25_findNearestUnit(uint16_t far *found, char includeReserved, char party, int16_t x, int16_t y)
{
  uint16_t best;
  uint16_t i;
  uint16_t dist;

  best = 0xffff;
  x = alignUp4(x);
  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].party != party) {
      continue;
    }
    dist = abs(alignUp4(Entities[i].x) - x) + abs(Entities[i].y - y) * 2;
    if (dist != 0 && dist < best && !(Entities[i].orders & ORD_STAY) &&
        (includeReserved || !(Entities[i].orders & ORD_RESERVED))) {
      best = dist;
      *found = i;
    }
  }
  if (best != 0xffff) {
    return 1;
  }
  return 0;
}


/* 5b66:038d */

/* Make sure `count` units of `party` are on or heading for (destX, destY), sending the
   nearest free ones.  With `reserve` set the units there are marked reserved, so that later
   calls in the same pass do not take them away again. */
void ovc25_gatherUnits(char party, unsigned char count, int16_t destX, int16_t destY, char reserve)
{
  uint16_t i;
  int16_t have;

  if (count == 0) {
    return;
  }
  have = 0;
  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].party != party) {
      continue;
    }
    if ((alignUp4(Entities[i].x) == alignUp4(destX) && Entities[i].y == destY) ||
        (alignUp4(Entities[i].destX) == alignUp4(destX) &&
         Entities[i].destY == destY)) {
      have++;
      if (reserve) {
        Entities[i].orders |= ORD_RESERVED;
      }
    }
  }
  while (have < count && ovc25_findNearestUnit(&i, reserve, party, destX, destY)) {
    Entities[i].pathLen = 0;
    Entities[i].destX = destX;
    Entities[i].destY = destY;
    if (reserve) {
      Entities[i].orders |= ORD_RESERVED;
    }
    have++;
  }
}


/* 5b66:0530 */

/* Make sure `count` units of `party` are heading for (destX, destY), sending the nearest free
   ones (the reserved ones are taken too). */
void ovc25_sendUnits(char party, unsigned char count, int16_t destX, int16_t destY)
{
  uint16_t i;
  int16_t have;

  if (count == 0) {
    return;
  }
  have = 0;
  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].party == party && alignUp4(Entities[i].destX) == alignUp4(destX) &&
        Entities[i].destY == destY) {
      have++;
    }
  }
  while (have < count && ovc25_findNearestUnit(&i, 2, party, destX, destY)) {
    Entities[i].pathLen = 0;
    Entities[i].destX = destX;
    Entities[i].destY = destY;
    have++;
  }
  while (have < count && ovc25_findNearestUnit(&i, 1, party, destX, destY)) {
    Entities[i].pathLen = 0;
    Entities[i].destX = destX;
    Entities[i].destY = destY;
    have++;
  }
  while (have < count && ovc25_findNearestUnit(&i, 0, party, destX, destY)) {
    Entities[i].pathLen = 0;
    Entities[i].destX = destX;
    Entities[i].destY = destY;
    have++;
  }
}


/* 5b66:0722 */

/* Search outwards from (*x, *y), up to 99 cells, for a cell a unit can be placed on and store
   it in (*x, *y).  As in the original both offsets use the inner loop's sign, so only the
   diagonals of each ring are tried. */
char ovc25_findPlaceableCell(int16_t far *x, int16_t far *y)
{
  int16_t baseX;
  int16_t baseY;
  uint16_t radius;
  uint16_t dx;
  uint16_t dy;
  char signX;
  char signY;

  baseX = *x;
  baseY = *y;
  for (radius = 0; radius < 100; radius++) {
    for (dx = 0; dx <= radius; dx++) {
      for (dy = 0; dy <= radius; dy++) {
        for (signX = -1; signX <= -1 || (dx != 0 && signX <= 1); signX += 2) {
          for (signY = -1; signY <= -1 || (dy != 0 && signY <= 1); signY += 2) {
            if (attact_canPlaceUnit(baseX + dx * signY, baseY + dy * signY)) {
              *x = baseX + dx * signY;
              *y = baseY + dy * signY;
              return 1;
            }
          }
        }
      }
    }
  }
  return 0;
}


/* 5b66:080f */

/* Clear the reserved mark of every unit of `party`. */
void ovc25_releaseUnits(char party)
{
  uint16_t i;

  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].party == party) {
      Entities[i].orders &= ~ORD_RESERVED;
    }
  }
}


/* 5b66:085d */

/* The per-turn pass of the leaders: recount each leader's units and nearby enemies, then give
   the units of every leader with spy reports their orders and raise the warnings. */
void ovc25_runLeaderAi(void)
{
  int16_t rating;
  int16_t scoutX;
  int16_t scoutY;
  int16_t leader;
  int16_t i;
  uint16_t nearestDist;
  uint16_t leaderDist;
  uint16_t column;
  uint16_t enemyDist;
  unsigned char target;
  unsigned char nearestLeader;
  unsigned char cls;
  char msg[80];
  uint16_t dist;
  uint16_t nearest;

  for (leader = 0; leader < GLeaderCount; leader++) {
    if (GLeaderSheets[leader]->active) {
      GLeaderSheets[leader]->unitsOnTile = 0;
      GLeaderSheets[leader]->unitsNear = 0;
      GLeaderSheets[leader]->enemiesNear = 0;
      GLeaderSheets[leader]->unitCount = 0;
      nearestDist = 0xffff;
      nearest = NO_ENTITY;
      column = alignUp4(GLeaderSheets[leader]->x);
      for (i = 0; i < EntityCount; i++) {
        if (Entities[i].party == leader) {
          dist = HEX_DIST(GLeaderSheets[leader]->x, GLeaderSheets[leader]->y,
                          Entities[i].x, Entities[i].y);
          GLeaderSheets[leader]->unitCount++;
          if (dist < 10) {
            GLeaderSheets[leader]->unitsNear++;
            if (GLeaderSheets[leader]->y == Entities[i].y &&
                alignUp4(Entities[i].x) == column) {
              GLeaderSheets[leader]->unitsOnTile++;
            }
          }
        } else if (AgntGs[Entities[i].gindex].ai != GLeaderSheets[leader]->faction) {
          dist = HEX_DIST(GLeaderSheets[leader]->x, GLeaderSheets[leader]->y,
                          Entities[i].x, Entities[i].y);
          if (dist < nearestDist) {
            nearestDist = dist;
            nearest = i;
          }
          if (dist < 10) {
            GLeaderSheets[leader]->enemiesNear++;
          }
        }
      }
      GLeaderSheets[leader]->nearestEnemy = nearest;
      nearestLeader = NO_LEADER;
      if (GLeaderSheets[leader]->spyReports) {
        leaderDist = 0xffff;
        for (i = 0; i < GLeaderCount; i++) {
          if (GLeaderSheets[i]->faction != GLeaderSheets[leader]->faction) {
            dist = HEX_DIST(GLeaderSheets[leader]->x, GLeaderSheets[leader]->y,
                            GLeaderSheets[i]->x, GLeaderSheets[i]->y);
            if (leaderDist > dist) {
              leaderDist = dist;
              nearestLeader = i;
            }
          }
        }
      }
      GLeaderSheets[leader]->nearestEnemyLeader = nearestLeader;
    }
  }

  for (leader = 0; leader < GLeaderCount; leader++) {
    if (GLeaderSheets[leader]->spyReports && GLeaderSheets[leader]->active) {
      ovc25_intelAttackingNotice(leader);
      if (GLeaderSheets[leader]->nearestEnemy != NO_ENTITY) {
        nearest = GLeaderSheets[leader]->nearestEnemy;
        enemyDist = HEX_DIST(GLeaderSheets[leader]->x, GLeaderSheets[leader]->y,
                             Entities[nearest].x, Entities[nearest].y);
      } else {
        enemyDist = 0xffff;
      }
      if (GLeaderSheets[leader]->enemiesNear > 0 && enemyDist < 10) {
        /* enemies at the gates: defend */
        ovc25_releaseUnits(leader);
        if (GLeaderSheets[leader]->unitsOnTile >= 10) {
          ovc25_gatherUnits(leader, 5, Entities[nearest].x, Entities[nearest].y, 1);
        }
        ovc25_gatherUnits(leader, 10, GLeaderSheets[leader]->x, GLeaderSheets[leader]->y, 0);
        GLeaderSheets[leader]->reportState = REPORT_DEFEND;
      } else if (GLeaderSheets[leader]->nearestEnemyLeader != NO_LEADER &&
                 (GLeaderSheets[leader]->flags5d & SHEET_WARNED)) {
        /* march on the nearest enemy leader */
        ovc25_releaseUnits(leader);
        target = GLeaderSheets[leader]->nearestEnemyLeader;
        if (GLeaderSheets[leader]->unitsOnTile >= 15) {
          ovc25_placePartyAt(leader, 10, GLeaderSheets[target]->x, GLeaderSheets[target]->y,
                             GLeaderSheets[leader]->x, GLeaderSheets[leader]->y);
          if (GLeaderSheets[leader]->reportState != REPORT_MARCH) {
            uiNotify(stsprintf(msg, "Spies report %s heading towards stronghold. (%d, %d)",
                               AgntGs[GLeaderSheets[leader]->classStr].name,
                               alignUp4(GLeaderSheets[target]->x), GLeaderSheets[target]->y),
                     SCREEN_SEG);
          }
        }
        ovc25_gatherUnits(leader, 15, GLeaderSheets[leader]->x, GLeaderSheets[leader]->y, 0);
        GLeaderSheets[leader]->reportState = REPORT_MARCH;
      } else if (GLeaderSheets[leader]->unitsOnTile < 10) {
        ovc25_gatherUnits(leader, 10, GLeaderSheets[leader]->x, GLeaderSheets[leader]->y, 0);
        GLeaderSheets[leader]->reportState = REPORT_IDLE;
      } else {
        /* strong enough: send out a scout */
        GLeaderSheets[leader]->reportState = REPORT_IDLE;
        cls = GLeaderSheets[leader]->classStr;
        rating = ovc25_classRating(cls);
        if (PlayerCount < rating) {
          scoutX = GLeaderSheets[leader]->x - 20 + randBelow(40);
          if (scoutX < 4) {
            scoutX = 4;
          }
          if (scoutX > 0x8c) {
            scoutX = 0x8b;
          }
          scoutY = GLeaderSheets[leader]->y - 10 + randBelow(20);
          if (scoutY < 1) {
            scoutY = 1;
          }
          if (scoutY > 0x3a) {
            scoutY = 0x3a;
          }
          ovc25_sendUnits(leader, 1, scoutX, scoutY);
        }
      }
    }
  }
  ovc25_spreadUnits();
}


/* 5b66:112d */

/* Whether a building of a kind that counts stands in the map row y within two cells of the
   column of x. */
char ovc25_hasBuildingNear(int16_t x, int16_t y)
{
  int16_t dx;
  unsigned char bldType;

  x = alignUp4(x);
  if (x + 3 >= 0x94 || x < 0 || y >= 0x3c || y < 0) {
    return 0;
  }
  for (dx = -2; dx < 2; dx++) {
    bldType = GUnits[GUnitGrid[x + dx][y]].bldType;
    if (bldType < 0xf8 && BuildingTypes[bldType].kind != 0) {
      return 1;
    }
  }
  return 0;
}


/* 5b66:11cb */

/* The number of units of `faction` standing on the cell (x, y), or 0xff if a unit of another
   faction stands there.  *targeted is set when a unit with orders of its own targets it. */
int16_t ovc25_countFriendlyAt(int16_t x, int16_t y, unsigned char faction, unsigned char far *targeted)
{
  int16_t count;
  uint16_t i;

  x = alignUp4(x);
  count = 0;
  *targeted = 0;
  for (i = 0; i < EntityCount; i++) {
    if ((Entities[i].orders & ORD_STAY) && alignUp4(Entities[i].targetX) == x &&
        Entities[i].targetY == y) {
      *targeted = 1;
    }
    if (alignUp4(Entities[i].x) == x && Entities[i].y == y) {
      if (AgntGs[Entities[i].gindex].ai != faction) {
        return 0xff;
      }
      count++;
    }
  }
  return count;
}


/* 5b66:12de */

/* Thin out stacks of idle units: for every cell holding more than one idle unit of a faction,
   move one of them to a free neighbouring cell (tried from a random direction round), unless
   that cell is already as crowded.  Only player units not engaged in combat and units of
   computer leaders that are idle (reportState 0) take part; a player unit moved this way also
   gets the cell as its target. */
void ovc25_spreadUnits(void)
{
  int16_t friendly;
  uint16_t i;
  int16_t column;
  int16_t destY;
  unsigned char dir;
  unsigned char firstDir;
  unsigned char gindex;
  unsigned char party;
  unsigned char faction;
  unsigned char targeted;
  uint16_t stacked;
  uint16_t j;
  uint16_t cand;

  for (i = 0; i < EntityCount; i++) {
    Entities[i].mark = 0;
  }
  for (i = 0; i < EntityCount; i++) {
    if (!Entities[i].mark) {
      Entities[i].mark = 1;
      party = Entities[i].party;
      gindex = Entities[i].gindex;
      faction = AgntGs[gindex].ai;
      if (!((!Entities[i].engaged && !faction) ||
            (faction && !GLeaderSheets[party]->reportState))) {
        continue;
      }
      column = alignUp4(Entities[i].x);
      if (Entities[i].destX == 0 && Entities[i].destY == 0 &&
          !(Entities[i].orders & (ORD_MOVING | ORD_STAY))) {
        cand = i;
      } else {
        cand = NO_ENTITY;
      }
      stacked = 1;
      for (j = i + 1; j < EntityCount; j++) {
        if (alignUp4(Entities[j].x) == column && Entities[j].y == Entities[i].y) {
          Entities[j].mark = 1;
          if (Entities[j].destX == 0 && Entities[j].destY == 0 &&
              !Entities[j].engaged && AgntGs[Entities[j].gindex].ai == faction) {
            stacked++;
            if (!(Entities[j].orders & (ORD_MOVING | ORD_STAY))) {
              cand = j;
            }
          }
        }
      }
      if (cand == NO_ENTITY || stacked <= 1) {
        continue;
      }
      dir = randBelow(4);
      firstDir = dir;
      do {
        column = alignUp4(Entities[cand].x + DirStepX[dir] * 4);
        destY = Entities[cand].y + DirStepY[dir];
        if (attact_canPlaceUnit(column, destY)) {
          friendly = ovc25_countFriendlyAt(column, destY, faction, &targeted);
          if (friendly >= stacked) {
            break;
          }
          Entities[cand].destX = column;
          Entities[cand].destY = destY;
          if (!faction && !targeted) {
            Entities[cand].targetX = column;
            Entities[cand].targetY = destY;
            Entities[cand].orders = ORD_STAY;
          }
          break;
        }
        dir = (dir + 1) & 3;
      } while (dir != firstDir);
    }
  }
}


/* 5b66:173b */

/* Maybe warn that the computer leader `leader` is attacking: the more PlayerCount exceeds its
   class rating, the likelier.  The warning is not repeated while attackCooldown runs. */
void ovc25_attackingNotice(unsigned char leader)
{
  char msg[80];
  unsigned char cls;
  int16_t rating;

  if (leader == NO_LEADER) {
    return;
  }
  if (!GLeaderSheets[leader]->faction) {
    return;
  }
  if (GLeaderSheets[leader]->attackCooldown != 0) {
    return;
  }
  cls = GLeaderSheets[leader]->classStr;
  rating = GCLS_RATING_A(cls) + AgntGs[cls].rank + GCLS_RATING_B(cls);
  if (PlayerCount > rating && !(GLeaderSheets[leader]->flags5d & SHEET_WARNED) &&
      randBelow(100) < PlayerCount - rating) {
    GLeaderSheets[leader]->attackCooldown = 25;
    play_sfx(SFX_ALARM, 0);
    uiNotify(stsprintf(msg, "%s is attacking.",
                       ovc15_copyTextCapitalized(GLeaderSheets[leader]->nameText)),
             GSavedBlitSeg);
    GLeaderSheets[leader]->flags5d |= SHEET_WARNED;
  }
}


/* 5b66:18cc */

/* The strength rating of a generic agent class: two class record bytes plus its rank. */
int16_t ovc25_classRating(unsigned char gindex)
{
  return GCLS_RATING_A(gindex) + AgntGs[gindex].rank + GCLS_RATING_B(gindex);
}


/* 5b66:1929 */

/* Maybe report that the computer leader `leader`, strong enough and with an army, is
   attacking its nearest enemy leader; the bigger the enemy, the likelier. */
void ovc25_intelAttackingNotice(unsigned char leader)
{
  int16_t rating;
  unsigned char target;
  char msg[80];

  rating = ovc25_classRating(GLeaderSheets[leader]->classStr);
  if (PlayerCount <= rating || GLeaderSheets[leader]->attackCooldown != 0 ||
      !GLeaderSheets[leader]->spyReports || (GLeaderSheets[leader]->flags5d & SHEET_WARNED) ||
      GLeaderSheets[leader]->unitCount < 10 ||
      GLeaderSheets[leader]->nearestEnemyLeader == NO_LEADER) {
    return;
  }
  target = GLeaderSheets[leader]->nearestEnemyLeader;
  if (GLeaderSheets[target]->unitCount >= 80 && randBelow(40) != 0) {
    return;
  }
  if (GLeaderSheets[leader]->stats[1] < 9) {
    return;
  }
  if (GLeaderSheets[target]->unitCount >= 40) {
    if (randBelow(80) != 0) {
      return;
    }
  } else if (GLeaderSheets[target]->unitCount >= 20) {
    if (randBelow(120) != 0) {
      return;
    }
  } else {
    return;
  }
  play_sfx(SFX_ALARM, 0);
  GLeaderSheets[leader]->attackCooldown = 25;
  uiNotify(stsprintf(msg, "Intelligence reports %s attacking.",
                     ovc15_copyTextCapitalized(GLeaderSheets[leader]->nameText)),
           GSavedBlitSeg);
  GLeaderSheets[leader]->flags5d |= SHEET_WARNED;
}


/* 5b66:1b48 */

/* Count down the attack warning cooldown of a computer leader; when it runs out while the
   warning flag is set, clear the flag and wait 10 more turns. */
void ovc25_tickCountdown(int16_t leader)
{
  if (!GLeaderSheets[leader]->faction) {
    return;
  }
  if (GLeaderSheets[leader]->attackCooldown != 0) {
    GLeaderSheets[leader]->attackCooldown--;
    if ((GLeaderSheets[leader]->flags5d & SHEET_WARNED) &&
        GLeaderSheets[leader]->attackCooldown == 0) {
      GLeaderSheets[leader]->attackCooldown = 10;
      GLeaderSheets[leader]->flags5d &= ~SHEET_WARNED;
    }
  }
}
