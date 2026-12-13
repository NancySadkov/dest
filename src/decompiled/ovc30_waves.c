/*
 * ovc30_waves.c - enemy leaders and the enemy waves.
 * original: 619c:0000 - 619c:0ae2 (7 functions)
 *
 * An enemy leader is a char_sheet_t in GLeaderSheets built from a generic agent class
 * (ovc30_createLeader).  ovc30_spawnLeaders places a number of them on the map, each with its
 * stronghold building and its starting units; ovc30_nextWave spawns the first wave (three
 * level bands of classes) and the second wave (the elite band).
 */
#include "recovered.h"

#define MAX_LEADERS     80
#define SHEET_SIZE      0xae            /* bytes of a char_sheet_t */
#define NO_LEADER       0xff
#define SCREEN_SEG      0xa000          /* uiNotify: draw straight to VGA memory */

#define BAND_ELITE      4               /* ovc30_randomClassInBand: the fixed elite class */
#define ELITE_CLASS     0x29
#define CLASS_COUNT     0x2a            /* generic agent classes a band may pick from */

/* ovc30_spawnLeaders placement modes. */
#define PLACE_NEAR      0               /* close to the previous leader (demoCenterX/Y) */
#define PLACE_SCATTER   1               /* anywhere, away from the other leaders */
#define PLACE_CENTER    2               /* exactly at demoCenterX/Y */

#define GCLS_SOLITARY   0x800           /* AgntGs flags3: the leader comes with a band of followers */
#define GCLS_VEGETATION 0x1000          /* AgntGs flags3: scatter vegetation around the stronghold */

#define SHEET_SECOND_WAVE 0x10          /* char_sheet_t flags5d: leader of the second wave */

/* The class record bytes this module reads from AgntGs[].shortName (see st_types.h). */
#define GCLS_ALIGNMENT(g)  (AgntGs[g].shortName[2])     /* +0x45 */
#define GCLS_KEEP_TYPE(g)  ((unsigned char)AgntGs[g].shortName[10])    /* +0x4d: unit type of the stronghold */

struct band_levels { unsigned char level[4]; };


/* 619c:0000 */

/* 60 / the wave-two size of the difficulty level, clamped to 1..10 (10 when it is 0). */
unsigned char ovc30_difficultyFactor(void)
{
  int factor;

  if (!enemyBaseWave[Difficulty + 1]) {
    return 10;
  }
  factor = 60 / (int)enemyBaseWave[Difficulty + 1];
  if (factor <= 0) {
    factor = 1;
  }
  if (factor >= 10) {
    factor = 10;
  }
  return factor;
}


/* 619c:004e */

/* Start the next enemy wave.  The first wave spawns the low, medium and high level bands,
   base[Difficulty] + randBelow(spread[Difficulty] + 1) leaders each (the medium band uses the
   low band's spread, as in the original); the second wave spawns the elite band and, above
   difficulty 1, one elite leader, and announces itself.  flags bit 0 asks for the "All enemies
   destroyed." notice first, bit 1 suppresses the battle view redraw. */
void ovc30_nextWave(unsigned char flags)
{
  char msg[0x78];
  unsigned char pending;

  if (PlayerIndex >= 2) {
    return;
  }
  PlayerIndex++;
  if (PlayerIndex == 1) {
    pending = enemyBaseLow[Difficulty] + randBelow(lowIntelEnemies[Difficulty] + 1);
    while (pending-- != 0) {
      ovc30_spawnLeaders(ovc30_randomClassInBand(0), 1, PLACE_SCATTER, 25);
    }
    pending = enemyBaseMed[Difficulty] + randBelow(lowIntelEnemies[Difficulty] + 1);
    while (pending-- != 0) {
      ovc30_spawnLeaders(ovc30_randomClassInBand(1), 1, PLACE_SCATTER, 25);
    }
    pending = enemyBaseHigh[Difficulty] + randBelow(highIntelEnemies[Difficulty] + 1);
    while (pending-- != 0) {
      ovc30_spawnLeaders(ovc30_randomClassInBand(2), 1, PLACE_SCATTER, 0);
    }
  } else {
    pending = enemyBaseWave[Difficulty];
    while (pending-- != 0) {
      ovc30_spawnLeaders(ovc30_randomClassInBand(3), 1, PLACE_SCATTER, 0);
    }
    if (Difficulty > 1) {
      ovc30_spawnLeaders(ovc30_randomClassInBand(BAND_ELITE), 1, PLACE_SCATTER, 0);
    }
    if (flags & 1) {
      uiNotify("All enemies destroyed.", SCREEN_SEG);
      inputUpdate(MessageDelay * 2 + 0x36);
    }
    uiNotify(stsprintf(msg, "Next wave of enemies appear.", PlayerIndex + 1), SCREEN_SEG);
    inputUpdate(MessageDelay * 2 + 0x36);
  }
  if (!(flags & 2)) {
    constr_redrawBattleView();
  }
}


/* 619c:025d */

/* A random computer-controlled class whose level limit lies in level band `band`
   (LevelBandMin[band] .. LevelBandMax[band]); band 4 is always class 0x29. */
unsigned char ovc30_randomClassInBand(unsigned char band)
{
  struct band_levels minLevel;
  struct band_levels maxLevel;
  unsigned char pick;
  unsigned char lastPick;

  minLevel = *(struct band_levels *)LevelBandMin;
  maxLevel = *(struct band_levels *)LevelBandMax;
  if (band == BAND_ELITE) {
    return ELITE_CLASS;
  }
  lastPick = pick;      /* dead store of the uninitialised pick, as in the original */
  for (;;) {
    do {
      pick = randBelow(CLASS_COUNT);
    } while (pick == ELITE_CLASS);
    if (AgntGs[pick].ai == 0) {
      continue;
    }
    if (minLevel.level[band] > AgntGs[pick].levelLimit) {
      continue;
    }
    if (maxLevel.level[band] >= AgntGs[pick].levelLimit) {
      return pick;
    }
  }
}


/* 619c:031d */

/* The level band (0, 1 or 2) of a class level limit. */
unsigned char ovc30_levelBand(unsigned char level)
{
  if (level < 5) {
    return 0;
  }
  if (level < 9) {
    return 1;
  }
  return 2;
}


/* 619c:0339 */

/* Build the leader sheet of a new enemy leader of class `gindex` at (x, y), reusing a free
   GLeaderSheets slot or allocating a new one.  Returns the leader index. */
unsigned char ovc30_createLeader(unsigned char gindex, unsigned x, unsigned y)
{
  char_sheet_t far *sheet;
  unsigned slot;

  for (slot = 0; slot < GLeaderCount && GLeaderSheets[slot]->statMask != 0; slot++) {
  }
  if (slot < GLeaderCount) {
    sheet = GLeaderSheets[slot];
  } else {
    if (GLeaderCount >= MAX_LEADERS) {
      stExit(0x21);
    }
    if (!GameRunning) {
      fmFreeAudio(1);
    }
    sheet = stshAlloc(SHEET_SIZE);
    slot = GLeaderCount;
    GLeaderSheets[GLeaderCount] = sheet;
    GLeaderCount++;
  }
  _fmemset(sheet, 0, SHEET_SIZE);
  strcpy(sheet->nameText, AgntGs[gindex].name);
  sheet->active = 1;
  sheet->x = x;
  sheet->y = y;
  sheet->classStr = gindex;
  sheet->cls = 0xff;
  sheet->charLevel = 3;
  sheet->gender = randBelow(1);
  manage_rollStats(sheet);
  if (AgntGs[gindex].levelLimit != 0xff) {
    sheet->stats[1] = AgntGs[gindex].levelLimit;
  }
  if (AgntGs[gindex].flags3 & GCLS_SOLITARY) {
    sheet->stats[4] = 18;
  }
  sheet->faction = AgntGs[gindex].ai;
  sheet->alignment = GCLS_ALIGNMENT(gindex);
  sheet->hp[0] = AgntGs[gindex].strength;
  sheet->hp[1] = sheet->hp[0];
  sheet->statMask |= 0x16;
  sheet->spyReports = 1;
  sheet->gold = 100;
  sheet->partySlot = 0xff;
  ovc22_recomputePartyStats(slot);
  return slot;
}


/* 619c:05a5 */

/* Place `count` enemy leaders of class `gindex`, each with its stronghold and starting units.
   `mode` says where the first one goes (PLACE_*); after each leader the next is scattered with
   a chance of `scatterPercent` %, otherwise placed near it.  Gives up after 500 failed
   placements.  Returns the index of the last leader created (NO_LEADER if none). */
unsigned char ovc30_spawnLeaders(unsigned char gindex, int count, char mode,
                                 unsigned char scatterPercent)
{
  int k;
  int x;
  int i;
  int tries;
  int lo;
  int hi;
  int y;
  int rating;
  int minLeaderDist;
  unsigned char leader;
  char rejected;
  unsigned char retries;

  tries = 1;
  leader = NO_LEADER;
  rating = ovc25_classRating(gindex);
  minLeaderDist = rating * 3 + 15;
  if (minLeaderDist >= 50) {
    minLeaderDist = 50;
  }
  while (count != 0) {
    if (mode == PLACE_CENTER) {
      x = demoCenterX;
      y = demoCenterY;
      mode = PLACE_SCATTER;
    } else if (mode != PLACE_NEAR) {
      retries = 0;
      do {
        rejected = 0;
        x = (randBelow(0x8c) + 4) & 0xfffc;
        y = randBelow(0x3a);
        for (k = 0; k < GLeaderCount; k++) {
          if (GLeaderSheets[k]->active && GLeaderSheets[k]->faction &&
              abs(GLeaderSheets[k]->x - x) / 2 + abs(GLeaderSheets[k]->y - y) < 10) {
            rejected = 1;
            retries++;
            break;
          }
          if (GLeaderSheets[k]->active && !GLeaderSheets[k]->faction &&
              abs(GLeaderSheets[k]->x - x) / 2 + abs(GLeaderSheets[k]->y - y) < minLeaderDist) {
            rejected = 1;
            retries++;
            break;
          }
        }
      } while (rejected && retries < 100);
    } else {
      lo = demoCenterX - (tries << 3);
      hi = demoCenterX + (tries << 3);
      if (lo < 8) {
        lo = 8;
      }
      if (hi > 0x8c) {
        hi = 0x8c;
      }
      x = (randBelow(hi - lo + 1) + lo) & 0xfffc;
      lo = demoCenterY - (tries << 2);
      hi = demoCenterY + (tries << 2);
      if (lo < 8) {
        lo = 8;
      }
      if (hi > 0x34) {
        hi = 0x34;
      }
      y = randBelow(hi - lo + 1) + lo;
    }
    /* constr_checkPlacement returns its verdict in AL only (st_functions.h declares uint) */
    if ((unsigned char)constr_checkPlacement(x - 1, y) &&
        (unsigned char)constr_checkPlacement(x, y) &&
        !isEntityAtCell(x, y)) {
      leader = ovc30_createLeader(gindex, x, y);
      if (PlayerIndex >= 2) {
        GLeaderSheets[leader]->flags5d |= SHEET_SECOND_WAVE;
      }
      if (AgntGs[gindex].flags3 & GCLS_SOLITARY) {
        ovc15_spawnEntity(x, y, x, y, gindex, 1, leader);
        for (i = 0; i < ovc30_difficultyFactor() * 2; i++) {
          spawnLeaderParty(leader, x, y, 2);
        }
      } else if (PlayerIndex <= 1) {
        ovc15_spawnEntity(x, y, x, y, gindex, GLeaderSheets[leader]->squadLimit, leader);
      } else {
        for (i = 0; i < ovc30_difficultyFactor(); i++) {
          ovc15_spawnEntity(x, y, x, y, gindex, 10, leader);
        }
      }
      if (AgntGs[gindex].flags3 & GCLS_VEGETATION) {
        ovc30_ditherUnitCells(x, y);
      }
      GLeaderSheets[leader]->strongholdKind = 0;
      GUnitGrid[x - 1][y] = GCLS_KEEP_TYPE(gindex);
      bldrec_placeBuilding(x - 1, y, GUnitGrid[x - 1][y], leader);
      bldrec_placeBuilding(x, y, 0, leader);
      GUnitGrid[x][y] = 0;
      count--;
      demoCenterX = x;
      demoCenterY = y;
      if (randBelow(100) < scatterPercent) {
        mode = PLACE_SCATTER;
      } else {
        mode = PLACE_NEAR;
      }
      tries = 0;
    } else {
      tries++;
      if (tries > 500) {
        return leader;
      }
    }
  }
  return leader;
}


/* 619c:0a5e */

/* Scatter random vegetation (unit types 0xef..0xf7) over about half of the free cells in the
   25 x 17 block around (centerX, centerY). */
void ovc30_ditherUnitCells(int centerX, int centerY)
{
  int y;
  int dx;
  register int dy;
  register int x;

  for (dx = -12; dx <= 12; dx++) {
    for (dy = -8; dy <= 8; dy++) {
      x = centerX + dx;
      y = centerY + dy;
      if (!randBelow(2) && ovc45_compute4(x, y)) {
        GUnitGrid[x][y] = randBelow(9) + 0xef;
      }
    }
  }
}
