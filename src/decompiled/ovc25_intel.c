/*
 * ovc25_intel.c - recovered from STRONG.EXE
 * memory block: OVC25_intel.c
 * range: 5b66:0000 - 5b66:1def
 * functions: 20
 */
#include "recovered.h"


/* 5b66:0000 */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R4] calls ovr_alignUp4 */

uint __cdecl16far
ovc25_findFreeEntity(char partyIndex,uint16_t x,uint16_t y,uint16_t destX,uint16_t destY)

{
  /* Re-derived: the first entity of the given party that is either standing at (x,y) or whose
     destination is not (destX,destY) - a unit not already committed there - skipping entities
     whose flags32 word has bit 1 set; 0xffff when none is found. */
  uint destAligned;
  uint entAligned;
  uint checkAligned;
  int entitiesOfs;
  uint entIdx;

  destAligned = alignUp4(destX);
  entAligned = alignUp4(x);
  entIdx = 0;
  do {
    if (EntityCount <= entIdx) {
      return 0xffff;
    }
    entitiesOfs = (int)Entities;
    if ((AGNT_FIELD(&(Entities)[entIdx], base.entity, 3) == partyIndex) &&
       ((AGNT_FIELD(&(Entities)[entIdx], base.flags32, 1) & 2) == 0)) {
      checkAligned = alignUp4(*(int *)((entity_t *)entitiesOfs + entIdx));
      if ((checkAligned == entAligned) && ((Entities)[entIdx].base.y == y)) {
        return entIdx;
      }
      checkAligned = alignUp4((Entities)[entIdx].base.destX);
      if (checkAligned != destAligned) {
        return entIdx;
      }
      if ((Entities)[entIdx].base.destY != destY) {
        return entIdx;
      }
    }
    entIdx = entIdx + 1;
  } while( true );
}



/* 5b66:00ff */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R4] calls ovr_alignUp4 */

uint16_t __cdecl16far
ovc25_placePartyAt(char partyIndex,byte count,uint16_t destX,uint16_t destY,uint16_t x,uint16_t y)

{
  /* Re-derived: flags every entity of the party that stands at the destination cell, or is
     already heading there, with bit 8; then places up to `count` further units there and
     returns 0xffff when the scan ends.  The export's label existed only to skip the flag
     store, so it is a guard on that statement. */
  byte *flagsPtr;
  uint entAligned;
  uint destAligned;
  uint entIdx;
  int placed;
  bool atCell;

  entIdx = 0;
  do {
    if (EntityCount <= entIdx) {
      if (count != 0) {
        for (placed = 0;
             (placed < (int)(uint)count &&
              (entIdx = ovc25_findFreeEntity(partyIndex,x,y,destX,destY), -1 < (int)entIdx));
             placed = placed + 1) {
          (Entities)[entIdx].base.state = 0;
          (Entities)[entIdx].base.destX = destX;
          (Entities)[entIdx].base.destY = destY;
          flagsPtr = (byte *)((uint8_t *)&(Entities)[entIdx] + 0x33);
          *flagsPtr = *flagsPtr | 8;
        }
      }
      return 0xffff;
    }
    if (*(char *)((int)&(Entities)[entIdx].base.entity + 3) == partyIndex) {
      atCell = true;
      entAligned = alignUp4((Entities)[entIdx].base.x);
      destAligned = alignUp4(destX);
      if ((entAligned != destAligned) ||
         ((Entities)[entIdx].base.y != destY)) {
        entAligned = alignUp4((Entities)[entIdx].base.destX);
        destAligned = alignUp4(destX);
        atCell = !((entAligned != destAligned) ||
                   ((Entities)[entIdx].base.destY != destY));
      }
      if (atCell) {
        flagsPtr = (byte *)((uint8_t *)&(Entities)[entIdx] + 0x33);
        *flagsPtr = *flagsPtr | 8;
      }
    }
    entIdx = entIdx + 1;
  } while( true );
}



/* 5b66:028d */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R2] string "arena" */

bool __cdecl16far ovc25_textArena(uint *foundIndexOut,char includeFlag8,uint16_t partyIndex,int x)

{
  uint targetX;
  uint dist;
  uint dy;
  uint signMaskX;
  uint signMaskY;
  uint entityIndex;
  int targetY;
  uint bestDist;
  
  bestDist = 0xffff;
  targetX = alignUp4(x);
  for (entityIndex = 0; entityIndex < EntityCount; entityIndex = entityIndex + 1) {
    if (*(char *)((int)&(Entities)[entityIndex].base.entity + 3) == (char)partyIndex) {
      dist = alignUp4((Entities)[entityIndex].base.x);
      signMaskX = (int)(dist - targetX) >> 0xf;
      dy = (Entities)[entityIndex].base.y - targetY;
      signMaskY = (int)dy >> 0xf;
      dist = ((dist - targetX ^ signMaskX) - signMaskX) + ((dy ^ signMaskY) - signMaskY) * 2;
      if ((((dist != 0) && (dist < bestDist)) &&
          ((AGNT_FIELD(&(Entities)[entityIndex], base.flags32, 1) & 2) == 0)) &&
         ((includeFlag8 != '\0' || ((AGNT_FIELD(&(Entities)[entityIndex], base.flags32, 1) & 8) == 0)))) {
        *foundIndexOut = entityIndex;
        bestDist = dist;
      }
    }
  }
  return bestDist != 0xffff;
}



/* 5b66:038d */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R4] calls ovr_alignUp4 */

void __cdecl16far
ovc25_fillColumn(char partyIndex,byte count,uint16_t destX,uint16_t destY,char setFlag8)

{
  byte *flagPtr;            /* &Entities[i] + 0x33, the flags byte */
  bool placed;              /* ovc25_textArena's verdict */
  uint entityX;             /* alignUp4(Entities[i].base.x) */
  uint entityDestX;         /* alignUp4(Entities[i].base.destX) */
  uint wantX;               /* alignUp4(destX), the column being filled */
  int placedCount;          /* how many entities are already at the column */
  uint16_t entSeg;          /* SEG_OF(Entities) */
  uint16_t curSeg = _SS;
  uint8_t entityIndex;
  
  if (count != 0) {
    placedCount = 0;
    for (entityIndex = 0; entityIndex < EntityCount; entityIndex = entityIndex + 1) {
      entSeg = (uint16_t)((ulong)Entities >> 0x10);
      if (*(char *)((int)&(Entities)[entityIndex].base.entity + 3) == partyIndex) {
        entityX = alignUp4((Entities)[entityIndex].base.x);
        wantX = alignUp4(destX);
        entSeg = (uint16_t)((ulong)Entities >> 0x10);
        if ((entityX != wantX) || ((Entities)[entityIndex].base.y != destY))
        {
          entityDestX = alignUp4((Entities)[entityIndex].base.destX);
          wantX = alignUp4(destX);
          if ((entityDestX != wantX) ||
             ((Entities)[entityIndex].base.destY != destY))
          goto L_OVC25_5b66_038d_0482;
        }
        placedCount = placedCount + 1;
        if (setFlag8 != '\0') {
          flagPtr = (byte *)((uint8_t *)&(Entities)[entityIndex] + 0x33);
          *flagPtr = *flagPtr | 8;
        }
      }
L_OVC25_5b66_038d_0482:
    }
    while ((placedCount < (int)(uint)count &&
           (placed = ovc25_textArena((uint *)CONCAT22(curSeg,&entityIndex),setFlag8,
                                    (uint)(byte)partyIndex,destX), placed))) {
      (Entities)[entityIndex].base.state = 0;
      (Entities)[entityIndex].base.destX = destX;
      (Entities)[entityIndex].base.destY = destY;
      if (setFlag8 != '\0') {
        flagPtr = (byte *)((uint8_t *)&(Entities)[entityIndex] + 0x33);
        *flagPtr = *flagPtr | 8;
      }
      placedCount = placedCount + 1;
    }
  }
  return;
}



/* 5b66:0530 */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R4] calls ovr_alignUp4 */

void __cdecl16far ovc25_countAtColumn(char partyIndex,byte count,uint16_t destX,uint16_t destY)

{
  bool ok;
  uint entX;
  uint wantX;
  int placed;
  uint16_t curSeg = _SS;
  uint8_t entityIndex;
  
  if (count != 0) {
    placed = 0;
    for (entityIndex = 0; entityIndex < EntityCount; entityIndex = entityIndex + 1) {
      if (*(char *)((int)&(Entities)[entityIndex].base.entity + 3) == partyIndex) {
        entX = alignUp4((Entities)[entityIndex].base.destX);
        wantX = alignUp4(destX);
        if ((entX == wantX) && ((Entities)[entityIndex].base.destY == destY))
        {
          placed = placed + 1;
        }
      }
    }
    while ((placed < (int)(uint)count &&
           (ok = ovc25_textArena((uint *)CONCAT22(curSeg,&entityIndex),'\x02',
                                    (uint)(byte)partyIndex,destX), ok))) {
      (Entities)[entityIndex].base.state = 0;
      (Entities)[entityIndex].base.destX = destX;
      (Entities)[entityIndex].base.destY = destY;
      placed = placed + 1;
    }
    while ((placed < (int)(uint)count &&
           (ok = ovc25_textArena((uint *)CONCAT22(curSeg,&entityIndex),'\x01',
                                    (uint)(byte)partyIndex,destX), ok))) {
      (Entities)[entityIndex].base.state = 0;
      (Entities)[entityIndex].base.destX = destX;
      (Entities)[entityIndex].base.destY = destY;
      placed = placed + 1;
    }
    while ((placed < (int)(uint)count &&
           (ok = ovc25_textArena((uint *)CONCAT22(curSeg,&entityIndex),'\0',
                                    (uint)(byte)partyIndex,destX), ok))) {
      (Entities)[entityIndex].base.state = 0;
      (Entities)[entityIndex].base.destX = destX;
      (Entities)[entityIndex].base.destY = destY;
      placed = placed + 1;
    }
  }
  return;
}



/* 5b66:0722 */

/* Searches square rings out to 99 cells for a cell occupied by a unit (attact_canPlaceUnit), writing
   the found coordinates through the two pointers. */

uint __cdecl16far ovc25_findUnitCell(int *x,uint *y)

{
  /* Re-derived from 5b66:0722.  Both parameters are far pointers read directly by the
     original (`les bx, ptr [bp+6]` / `les bx, ptr [bp+0xa]`), so the exported CONCAT22 forms
     were wrong: they invented a stack slot at [bp+4] - the far return CS, never
     read - and built the y pointer from x's segment word as an offset.  The spiral search is
     unchanged. */
  int baseX;
  uint baseY;
  uint16_t found;
  uint retAcc;
  uint dy;
  uint dx;
  char stepX;
  byte stepY;
  uint radius;

  baseX = *x;
  baseY = *y;
  radius = 0;
  retAcc = baseY;
  do {
    if (99 < radius) {
      return retAcc & 0xff00;
    }
    for (dx = 0; dx <= radius; dx = dx + 1) {
      for (dy = 0; dy <= radius; dy = dy + 1) {
        stepY = 0xff;
        while ((0x7f < stepY || ((dx != 0 && ((char)stepY < '\x02'))))) {
          stepX = -1;
          while ((stepX < '\0' || ((dy != 0 && (stepX < '\x02'))))) {
            found = attact_canPlaceUnit(baseX + dx * (int)stepX,
                                          baseY + dy * (int)stepX);
            if ((char)found != '\0') {
              *x = baseX + dx * (int)stepX;
              *y = baseY + dy * (int)stepX;
              return CONCAT11((char)(dy * (int)stepX >> 8),1);
            }
            stepX = stepX + '\x02';
            retAcc = CONCAT11((char)((uint)found >> 8),stepX);
          }
          stepY = stepY + '\x02';
          retAcc = CONCAT11((char)(retAcc >> 8),stepY);
        }
      }
    }
    radius = radius + 1;
  } while( true );
}



/* 5b66:080f */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R6] touches EntityCount, Entities */

void __cdecl16far ovc25_clearEntityFlag(char partyIndex)

{
  byte *flagPtr;            /* &Entities[i] + 0x33, the flag byte cleared */
  uint entIdx;              /* 0 .. EntityCount */
  
  for (entIdx = 0; entIdx < EntityCount; entIdx = entIdx + 1) {
    if (*(char *)((int)&(Entities)[entIdx].base.entity + 3) == partyIndex) {
      flagPtr = (byte *)((uint8_t *)&(Entities)[entIdx] + 0x33);
      *flagPtr = *flagPtr & 0xf7;
    }
  }
  return;
}



/* 5b66:085d */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* Emits the spy report for a party heading towards a stronghold. */

void __cdecl16far ovc25_spyReportNotice(void)

{
  int *counterPtr;
  uint dist;
  uint alignX;
  uint dy;
  char *msg;
  uint16_t randPick;
  uint distSign;
  uint dySign;
  int labelOfs;
  uint enemyIdx;
  uint16_t entitiesSeg;
  uint16_t curSeg = _SS;
  static char text[64];   /* DGROUP-backed formatting buffer */
  byte classIdx;
  undefined1 otherIdx;
  byte otherLeaderIdx;
  uint enemyDist2;
  uint leaderX;
  uint otherDist;
  uint enemyDist;
  uint idx;
  uint leaderIdx;
  uint16_t spawnY;
  uint16_t spawnX;
  int classValue;
  
  for (leaderIdx = 0; (int)leaderIdx < (int)(uint)GLeaderCount; leaderIdx = leaderIdx + 1) {
    if ((GLeaderSheets[leaderIdx])->active != '\0') {
      (GLeaderSheets[leaderIdx])->unitsOnTile = 0;
      (GLeaderSheets[leaderIdx])->unitsNear = 0;
      (GLeaderSheets[leaderIdx])->enemiesNear = 0;
      (GLeaderSheets[leaderIdx])->unitCount = 0;
      enemyDist = 0xffff;
      enemyIdx = 0xffff;
      leaderX = alignUp4((GLeaderSheets[leaderIdx])->x);
      for (idx = 0; idx < EntityCount; idx = idx + 1) {
        entitiesSeg = (uint16_t)((ulong)Entities >> 0x10);
        if (AGNT_FIELD(&(Entities)[idx], base.entity, 3) == leaderIdx) {
          dist = (GLeaderSheets[leaderIdx])->x -
                  *(int *)(Entities + idx);
          distSign = (int)dist >> 0xf;
          dy = (GLeaderSheets[leaderIdx])->y -
                  (Entities)[idx].base.y;
          dySign = (int)dy >> 0xf;
          counterPtr = (int *)((int)(uint32_t)GLeaderSheets[leaderIdx] + 0x45);
          *counterPtr = *counterPtr + 1;
          if ((int)((dist ^ distSign) - distSign) / 2 + ((dy ^ dySign) - dySign) < 10) {
            counterPtr = (int *)((int)(uint32_t)GLeaderSheets[leaderIdx] + 0x41);
            *counterPtr = *counterPtr + 1;
            entitiesSeg = (uint16_t)((ulong)Entities >> 0x10);
            if (((GLeaderSheets[leaderIdx])->y ==
                 (Entities)[idx].base.y) &&
               (alignX = alignUp4((Entities)[idx].base.x), alignX == leaderX
               )) {
              counterPtr = (int *)((int)(uint32_t)GLeaderSheets[leaderIdx] + 0x47);
              *counterPtr = *counterPtr + 1;
            }
          }
        }
        else if (AgntGs[(uint)(Entities)[idx].base.gindex].ai !=
                 *((char far *)GLeaderSheets[leaderIdx] + 0x3f)) {
          dist = (GLeaderSheets[leaderIdx])->x -
                  *(int *)(Entities + idx);
          distSign = (int)dist >> 0xf;
          dy = (GLeaderSheets[leaderIdx])->y -
                  (Entities)[idx].base.y;
          dySign = (int)dy >> 0xf;
          dist = (int)((dist ^ distSign) - distSign) / 2 + ((dy ^ dySign) - dySign);
          if (dist < enemyDist) {
            enemyIdx = idx;
            enemyDist = dist;
          }
          if (dist < 10) {
            counterPtr = (int *)((int)(uint32_t)GLeaderSheets[leaderIdx] + 0x43);
            *counterPtr = *counterPtr + 1;
          }
        }
      }
      (GLeaderSheets[leaderIdx])->nearestEnemy = enemyIdx;
      otherIdx = 0xff;
      if (*((char far *)GLeaderSheets[leaderIdx] + 0x40) != '\0') {
        otherDist = 0xffff;
        for (idx = 0; (int)idx < (int)(uint)GLeaderCount; idx = idx + 1) {
          if ((*((char far *)GLeaderSheets[idx] + 0x3f) !=
               *((char far *)GLeaderSheets[leaderIdx] + 0x3f)) &&
             (dist = (GLeaderSheets[leaderIdx])->x -
                      (GLeaderSheets[idx])->x,
             distSign = (int)dist >> 0xf,
             dy = (GLeaderSheets[leaderIdx])->y -
                     (GLeaderSheets[idx])->y, dySign = (int)dy >> 0xf
             , dist = (int)((dist ^ distSign) - distSign) / 2 + ((dy ^ dySign) - dySign),
             dist < otherDist)) {
            otherIdx = (undefined1)idx;
            otherDist = dist;
          }
        }
      }
      *((undefined1 far *)GLeaderSheets[leaderIdx] + 0x49) = otherIdx;
    }
  }
  for (leaderIdx = 0; (int)leaderIdx < (int)(uint)GLeaderCount; leaderIdx = leaderIdx + 1) {
    if ((*((char far *)GLeaderSheets[leaderIdx] + 0x40) != '\0') &&
       ((GLeaderSheets[leaderIdx])->active != '\0')) {
      ovc25_intelAttackingNotice((byte)leaderIdx);
      if ((GLeaderSheets[leaderIdx])->nearestEnemy == -1) {
        enemyDist2 = 0xffff;
      }
      else {
        enemyIdx = (GLeaderSheets[leaderIdx])->nearestEnemy;
        entitiesSeg = (uint16_t)((ulong)Entities >> 0x10);
        dist = (GLeaderSheets[leaderIdx])->x -
                (Entities)[enemyIdx].base.x;
        distSign = (int)dist >> 0xf;
        dy = (GLeaderSheets[leaderIdx])->y -
                (Entities)[enemyIdx].base.y;
        dySign = (int)dy >> 0xf;
        enemyDist2 = (int)((dist ^ distSign) - distSign) / 2 + ((dy ^ dySign) - dySign);
      }
      if (((GLeaderSheets[leaderIdx])->enemiesNear == 0) || (9 < enemyDist2)) {
        if ((*((char far *)GLeaderSheets[leaderIdx] + 0x49) == -1) ||
           (((GLeaderSheets[leaderIdx])->flags5d & 1) == 0)) {
          if ((GLeaderSheets[leaderIdx])->unitsOnTile < 10) {
            ovc25_fillColumn((byte)leaderIdx,10,
                                (GLeaderSheets[leaderIdx])->x,
                                (GLeaderSheets[leaderIdx])->y,'\0');
            (GLeaderSheets[leaderIdx])->reportState = 0;
          }
          else {
            (GLeaderSheets[leaderIdx])->reportState = 0;
            classIdx = (GLeaderSheets[leaderIdx])->classStr;
            classValue = ovc25_compute1(classIdx);
            if ((int)(uint)PlayerCount < classValue) {
              randPick = randBelow(0x28,0);
              spawnX = (GLeaderSheets[leaderIdx])->x + -0x14 +
                         (randPick & 0xff);
              if ((int)spawnX < 4) {
                spawnX = 4;
              }
              if (0x8c < (int)spawnX) {
                spawnX = 0x8b;
              }
              randPick = randBelow(0x14,0);
              spawnY = (GLeaderSheets[leaderIdx])->y + -10 + (randPick & 0xff)
              ;
              if ((int)spawnY < 1) {
                spawnY = 1;
              }
              if (0x3a < (int)spawnY) {
                spawnY = 0x3a;
              }
              ovc25_countAtColumn((char)leaderIdx,1,spawnX,spawnY);
            }
          }
        }
        else {
          ovc25_clearEntityFlag((byte)leaderIdx);
          otherLeaderIdx = *((byte far *)GLeaderSheets[leaderIdx] + 0x49);
          if (0xe < (GLeaderSheets[leaderIdx])->unitsOnTile) {
            ovc25_placePartyAt((byte)leaderIdx,10,
                                (GLeaderSheets[otherLeaderIdx])->x,
                                (GLeaderSheets[otherLeaderIdx])->y,
                                (GLeaderSheets[leaderIdx])->x,
                                (GLeaderSheets[leaderIdx])->y);
            if ((GLeaderSheets[leaderIdx])->reportState != '\x02') {
              alignX = alignUp4((GLeaderSheets[otherLeaderIdx])->x);
              labelOfs = (uint)(GLeaderSheets[leaderIdx])->classStr * 0x95;
              msg = stsprintf(text,(char *)CONCAT22(0x58c0,curSeg),
                                  (char *)CONCAT22(*(uint16_t near *)((int)&worldMenuLabels[0].seg + 1 + labelOfs),
                                                   (char *)0x26510),
                                  *(uint16_t near *)((int)&worldMenuLabels[1].ofs + 1 + labelOfs),alignX);
              asm { mov randPick,dx };
              uiNotify(msg,randPick,0);
            }
          }
          ovc25_fillColumn((byte)leaderIdx,0xf,
                              (GLeaderSheets[leaderIdx])->x,
                              (GLeaderSheets[leaderIdx])->y,'\0');
          (GLeaderSheets[leaderIdx])->reportState = 2;
        }
      }
      else {
        ovc25_clearEntityFlag((byte)leaderIdx);
        if (9 < (GLeaderSheets[leaderIdx])->unitsOnTile) {
          entitiesSeg = (uint16_t)((ulong)Entities >> 0x10);
          ovc25_fillColumn((byte)leaderIdx,5,(Entities)[enemyIdx].base.x,
                              (Entities)[enemyIdx].base.y,'\x01');
        }
        ovc25_fillColumn((byte)leaderIdx,10,
                            (GLeaderSheets[leaderIdx])->x,
                            (GLeaderSheets[leaderIdx])->y,'\0');
        (GLeaderSheets[leaderIdx])->reportState = 1;
      }
    }
  }
  ovc25_clearEntityFlags();
  return;
}



/* 5b66:112d */

/* Returns whether a building stands within two columns of (x,y). */

uint __cdecl16far ovc25_hasBuildingNear(uint16_t x,int y)

{
  /* 5b66:112d, re-derived.  Scans the four grid columns starting at alignUp4(x) for a
     unit whose BuildingTypes[bldType].byte_0x11a is set; bldType >= 0xf8 means "empty".
     The tail sets only AL (mov al,0 at 0x4E5BD and 0x4E625, mov al,1 at 0x4E61B), so the
     exported CONCAT11 / `& 0xff00` returns were stale-AH artifacts and this is a
     boolean. */
  uint alignedX;
  uint alignedEnd;
  int gx;
  int unitIdx;
  byte bldType;

  alignedX = alignUp4(x);
  alignedEnd = alignedX + 3;
  if (((int)alignedEnd < 0x94) && (-1 < (int)alignedX) && (y < 0x3c) && (-1 < y)) {
    for (gx = -2; gx < 2; gx = gx + 1) {
      unitIdx = (*(short (*) [148] [60])GUnitGrid)[alignedX + gx][y];
      bldType = (GUnits + unitIdx)->bldType;
      if ((bldType < 0xf8) && (BuildingTypes[bldType].kind != 0)) {
        return 1;
      }
    }
  }
  return 0;
}



/* 5b66:11cb */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R4] calls ovr_alignUp4 */

int __cdecl16far ovc25_countAtColumnExcluding(uint16_t x,uint16_t y,char excluded,uint8_t *foundFlag)

{
  uint wantX;               /* alignUp4(x), the column being searched */
  uint targetX2;            /* alignUp4(Entities[i].base.targetX) */
  uint entityX2;            /* alignUp4(Entities[i].base.x) */
  uint entIdx;              /* 0 .. EntityCount */
  uint16_t entSeg;          /* SEG_OF(Entities) */
  undefined1 *flagSeg;      /* the segment of the caller's foundFlag */
  int matchCount;           /* how many agents matched but were excluded */
  
  wantX = alignUp4(x);
  matchCount = 0;
  *(undefined1 *)CONCAT22((uint8_t *)foundFlag,flagSeg) = 0;
  entIdx = 0;
  do {
    if (EntityCount <= entIdx) {
      return matchCount;
    }
    entSeg = (uint16_t)((ulong)Entities >> 0x10);
    if ((((*((uint8_t far *)&(Entities)[entIdx].base.flags32 + 1) & 2) != 0) &&
        (targetX2 = alignUp4((Entities)[entIdx].base.targetX), targetX2 == wantX)) &&
       ((Entities)[entIdx].base.targetY == y)) {
      *(undefined1 *)CONCAT22((uint8_t *)foundFlag,flagSeg) = 1;
    }
    entityX2 = alignUp4((Entities)[entIdx].base.x);
    if (entityX2 == wantX) {
      entSeg = (uint16_t)((ulong)Entities >> 0x10);
      if ((Entities)[entIdx].base.y == y) {
        if (AgntGs[(uint)(Entities)[entIdx].base.gindex].ai != excluded
           ) {
          return 0xff;
        }
        matchCount = matchCount + 1;
      }
    }
    entIdx = entIdx + 1;
  } while( true );
}



/* 5b66:12de */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* Clears the per-entity byte at base.entity+2 and rebuilds the derived table when entities exist.
    */

void __cdecl16far ovc25_clearEntityFlags(void)

{
  uint16_t entIdx;          /* 0 .. EntityCount */
  
  for (entIdx = 0; entIdx < EntityCount; entIdx = entIdx + 1) {
    AGNT_FIELD(&(Entities)[entIdx], base.entity, 2) = 0;
  }
  if (EntityCount != 0) {
    ovc25_claimCell();
    return;
  }
  return;
}



/* 5b66:131f */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* [R4] calls ovr_alignUp4 */

void ovc25_claimCell(void)

{
  uint32_t tablePtr;
  uint targetX;            /* the entity's aligned x, the destination */
  uint deadIdx;            /* the source index, overwritten before any read */
  uint candIdx;            /* the candidate entity, 0xffff until one is chosen */
  uint alignedX;
  uint16_t randDir;
  int result46;
  uint seenCount;          /* how many entities matched the claim */
  char flagByte;            /* a second flag tested at 775 */
  char aiByte;              /* the faction/AI byte the scan matches */
  byte classByte;           /* the class byte used to pick the table */
  byte byteB;               /* a byte of the caller's frame, read once */
  undefined1 dirCopy;         /* a copy of dirByte */
  byte dirByte;              /* the random direction 0..3 */
  uint destY;                /* the destination y */
  uint destX;                /* the destination x */
  uint srcIdx;               /* the entity the scan starts from */
  uint candRec;              /* the record the chosen direction found */
  uint startIdx;           /* where the scan starts */
  uint entIdx;             /* the entity scan index */
  uint alignedX2;          /* the chosen entity's aligned x */
  uint16_t entSeg;         /* SEG_OF(Entities) */
  uint16_t unitsRes;       /* ovr_attact_canPlaceUnit' result */
  uint16_t curSeg = _SS;
  uint16_t segArg;         /* the segment handed to the trailing call */
  
  entSeg = (uint16_t)((ulong)Entities >> 0x10);
  if (*((char *)&Entities[srcIdx] + 0x19) != '\0') {
    OVC25_5b66_131f_entry();
    return;
  }
  *((undefined1 *)&Entities[srcIdx] + 0x19) = 1;
  classByte =
       *((undefined1 *)&Entities[srcIdx] + 0x1a);
  byteB =
       *((undefined1 *)&Entities[srcIdx] + 0xd);
  aiByte =
       AgntGs[(uint)byteB].ai;
  entSeg = (uint16_t)((ulong)Entities >> 0x10);
  if ((*((char *)&Entities[srcIdx] + 0x18) != '\0') ||
     (aiByte != '\0')) {
    if (aiByte == '\0') {
      OVC25_5b66_131f_entry();
      return;
    }
    tablePtr = *(uint32_t *)((uint)classByte << 2);
    if (*(char *)((int)tablePtr + 0x4a) != '\0') {
      OVC25_5b66_131f_entry();
      return;
    }
  }
  targetX = alignUp4(*(int *)&Entities[srcIdx]);
  destX = targetX;
  entSeg = (uint16_t)((ulong)Entities >> 0x10);
  if (((*(int *)(result46 + srcIdx * 0x37 + 8) == 0) &&
      (*(int *)(result46 + srcIdx * 0x37 + 10) == 0)) &&
     ((*(byte *)(result46 + srcIdx * 0x37 + 0x33) & 3) == 0)) {
    deadIdx = srcIdx;
  }
  else {
    candIdx = 0xffff;
  }
  seenCount = 1;
  startIdx = srcIdx;
  while (entIdx = entIdx + 1, entIdx < EntityCount) {
    alignedX = alignUp4((Entities)[entIdx].base.x);
    if (alignedX == destX) {
      entSeg = (uint16_t)((ulong)Entities >> 0x10);
      if (((entity_t far *)Entities)[entIdx].base.y == *(int *)(result46 + srcIdx * 0x37 + 2)
         ) {
        AGNT_FIELD(&(Entities)[entIdx], base.entity, 2) = 1;
        entSeg = (uint16_t)((ulong)Entities >> 0x10);
        if (((((entity_t far *)Entities)[entIdx].base.destX == 0) && (((entity_t far *)Entities)[entIdx].base.destY == 0)
            ) && ((AGNT_FIELD(&(Entities)[entIdx], base.entity, 1) == '\0' &&
                  ((AgntGs[(uint)((entity_t far *)Entities)[entIdx].base.gindex].ai ==
                    aiByte &&
                   (seenCount = seenCount + 1,
                   (*((uint8_t far *)&(Entities)[entIdx].base.flags32 + 1) & 3) == 0)))))) {
          candIdx = entIdx;
        }
      }
    }
  }
  if (candIdx == 0xffff) {
    OVC25_5b66_131f_entry();
    return;
  }
  if (seenCount < 2) {
    OVC25_5b66_131f_entry();
    return;
  }
  randDir = randBelow(4,0);
  dirByte = (char)randDir;
  dirCopy = dirByte;
  alignedX2 = alignUp4((Entities)[candIdx].base.x +
                       *(char *)(dirByte + 0x885) * 4);
  destX = alignedX2;
  destY =
       (Entities)[candIdx].base.y +
       (int)*(char *)(dirByte + 0x889);
  unitsRes = attact_canPlaceUnit(destX,destY);
  if ((char)unitsRes != '\0') {
    result46 = ovc25_countAtColumnExcluding(destX,destY,
                                aiByte,
                                (uint8_t *)CONCAT22(segArg,curSeg));
    candRec = result46;
    if (seenCount <= candRec) {
      OVC25_5b66_131f_entry();
      return;
    }
    (Entities)[candIdx].base.destX = destX;
    (Entities)[candIdx].base.destY = destY;
    if ((aiByte == '\0') && (flagByte == '\0')) {
      (Entities)[candIdx].base.targetX = destX;
      (Entities)[candIdx].base.targetY = destY;
      AGNT_FIELD(&(Entities)[candIdx], base.flags32, 1) = 2;
      OVC25_5b66_131f_entry();
      return;
    }
    srcIdx = srcIdx + 1;
    if (EntityCount <= srcIdx) {
      return;
    }
    ovc25_claimCell();
    return;
  }
  ovc25_claimNearestCell();
  return;
}



/* 5b66:1667 */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* [R6] touches Entities, destX */

void ovc25_claimFromNeighbour(void)

{
  uint16_t axSeg;         /* the segment the image holds in AX at entry */
  uint seenCount;          /* shared frame: how many entities matched */
  char flagByte;            /* shared frame: a second flag */
  char aiByte;              /* shared frame: the AI byte */
  uint destY;                /* shared frame: the destination y */
  uint destX;                /* shared frame: the destination x */
  uint srcIdx;               /* shared frame: the scan index */
  uint candRec;              /* shared frame: the record the direction found */
  int diArg;
  uint16_t curSeg = _SS;
  
  candRec = axSeg;
  if (seenCount <= candRec) {
    OVC25_5b66_131f_entry();
    return;
  }
  (Entities)[diArg].base.destX = destX;
  (Entities)[diArg].base.destY = destY;
  if ((aiByte == '\0') && (flagByte == '\0')) {
    (Entities)[diArg].base.targetX = destX;
    (Entities)[diArg].base.targetY = destY;
    AGNT_FIELD(&(Entities)[diArg], base.flags32, 1) = 2;
    OVC25_5b66_131f_entry();
    return;
  }
  srcIdx = srcIdx + 1;
  if (srcIdx < EntityCount) {
    ovc25_claimCell();
    return;
  }
  return;
}



/* 5b66:170e */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* [R4] calls ovr_alignUp4 */

void ovc25_claimNearestCell(void)

{
  uint alignedX;
  uint16_t unitsResult;
  int result46;
  uint srcIdx;              /* shared frame: the scan index */
  uint destX;               /* shared frame: the destination x */
  uint destY;               /* shared frame: the destination y */
  uint candRec;             /* shared frame: the record the direction found */
  uint seenCount;           /* shared frame: how many entities matched */
  byte dirByte;             /* shared frame: the direction being tried */
  byte dirCopy;             /* shared frame: the direction tried before */
  char aiByte;              /* shared frame: the AI byte */
  char flagByte;            /* shared frame: a second flag */
  int diArg;
  uint16_t curSeg = _SS;
  uint16_t arg00;
  
  dirByte = dirByte + 1U & 3;
  if (dirByte != dirCopy) {
    alignedX = alignUp4((Entities)[diArg].base.x +
                         *(char *)(dirByte + 0x885) * 4);
    destX = alignedX;
    destY =
         (Entities)[diArg].base.y +
         (int)*(char *)(dirByte + 0x889);
    unitsResult = attact_canPlaceUnit(destX,destY);
    if ((char)unitsResult == '\0') {
      ovc25_claimNearestCell();
      return;
    }
    result46 = ovc25_countAtColumnExcluding(destX,destY,
                                aiByte,
                                (uint8_t *)CONCAT22(arg00,curSeg));
    candRec = result46;
    if (seenCount <= candRec) {
      OVC25_5b66_131f_entry();
      return;
    }
    (Entities)[diArg].base.destX = destX;
    (Entities)[diArg].base.destY = destY;
    if ((aiByte == '\0') && (flagByte == '\0')) {
      (Entities)[diArg].base.targetX = destX;
      (Entities)[diArg].base.targetY = destY;
      AGNT_FIELD(&(Entities)[diArg], base.flags32, 1) = 2;
      OVC25_5b66_131f_entry();
      return;
    }
  }
  srcIdx = srcIdx + 1;
  if (srcIdx < EntityCount) {
    ovc25_claimCell();
    return;
  }
  return;
}



/* 5b66:1723 */

/* [R1] forwards to OVC25_5b66_131f */

void __cdecl16far OVC25_5b66_131f_entry(void)

{
  uint srcIdx;              /* shared frame: the scan index */
  uint16_t curSeg = _SS;
  
  srcIdx = srcIdx + 1;
  if (srcIdx < EntityCount) {
    ovc25_claimCell();
    return;
  }
  return;
}



/* 5b66:173b */

/* Formats the "%s is attacking." notice. */

void __cdecl16far ovc25_attackingNotice(byte partyIndex)

{
  byte *flagPtr;
  uint16_t randRoll;
  uint16_t notifySeg;
  uint8_t *stashPtr;
  char *msg;
  uint classWeight;
  uint16_t curSeg = _SS;
  static char text[64];   /* DGROUP-backed formatting buffer */
  byte partyClass;
  
  if (((partyIndex != 0xff) &&
      (*(char *)((int)*(uint32_t *)((uint)partyIndex << 2) + 0x3f) != '\0')) &&
     (*(int *)((int)*(uint32_t *)((uint)partyIndex << 2) + 0x5e) == 0)) {
    partyClass = (GLeaderSheets[partyIndex])->classStr;
    classWeight = (uint)AgntGs[(uint)partyClass].shortName[0] +
            (uint)AgntGs[(uint)partyClass].rank +
            (uint)AgntGs[(uint)partyClass].shortName[1];
    if (((classWeight < PlayerCount) &&
        (((GLeaderSheets[partyIndex])->flags5d & 1) == 0)) &&
       (randRoll = randBelow(100,0), (int)(randRoll & 0xff) < (int)(PlayerCount - classWeight))) {
      *(uint16_t *)((int)*(uint32_t *)((uint)partyIndex << 2) + 0x5e) = 0x19;
      play_sfx(82,0,0);
      notifySeg = _DS;
      stashPtr = ovc15_copyTextCapitalized((char *)*(uint16_t *)((uint)partyIndex * 4),((uint16_t *)((uint)partyIndex * 4))[1],GSavedBlitSeg,0,0,0,0,0);
      msg = stsprintf(text,(char *)CONCAT22(0x58f5,curSeg),
                          (char *)CONCAT22(stashPtr,(char *)0x26510),notifySeg);
      uiNotify(msg,notifySeg,0);
      flagPtr = (byte *)((int)*(uint32_t *)((uint)partyIndex << 2) + 0x5d);
      *flagPtr = *flagPtr | 1;
    }
  }
  return;
}



/* 5b66:18cc */

/* [R7] body shape: compute */

int __cdecl16far ovc25_compute1(byte gindex)

{
  return (uint)AgntGs[(uint)gindex].shortName[0] +
         (uint)AgntGs[(uint)gindex].rank +
         (uint)AgntGs[(uint)gindex].shortName[1];
}



/* 5b66:1929 */

/* Emits the "Intelligence reports %s attacking." notice for a party. */

void __cdecl16far ovc25_intelAttackingNotice(byte partyIndex)

{
  byte *flagPtr;
  char roll;
  uint16_t randRoll;
  uint16_t notifySeg;
  uint8_t *stashPtr;
  char *msg;
  uint16_t curSeg = _SS;
  static char text[64];   /* DGROUP-backed formatting buffer */
  byte partyClass;
  int classCount;
  
  classCount = ovc25_compute1((GLeaderSheets[partyIndex])->classStr);
  if ((((((classCount < (int)(uint)PlayerCount) &&
         (*(int *)((int)*(uint32_t *)((uint)partyIndex << 2) + 0x5e) == 0)) &&
        (*(char *)((int)*(uint32_t *)((uint)partyIndex << 2) + 0x40) != '\0')) &&
       ((((GLeaderSheets[partyIndex])->flags5d & 1) == 0 &&
        (9 < (GLeaderSheets[partyIndex])->unitCount)))) &&
      ((*(char *)((int)*(uint32_t *)((uint)partyIndex << 2) + 0x49) != -1 &&
       ((partyClass = *(byte *)((int)*(uint32_t *)((uint)partyIndex << 2) + 0x49),
        (GLeaderSheets[partyClass])->unitCount < 0x50 ||
        (randRoll = randBelow(0x28,0), (char)randRoll == '\0')))))) &&
     (8 < ((agnt_t far *)(((uint)partyIndex << 2)))->teamCode)) {
    if ((GLeaderSheets[partyClass])->unitCount < 0x28) {
      if ((GLeaderSheets[partyClass])->unitCount < 0x14) {
        return;
      }
      randRoll = randBelow(0x78,0);
      roll = (char)randRoll;
    }
    else {
      randRoll = randBelow(0x50,0);
      roll = (char)randRoll;
    }
    if (roll == '\0') {
      play_sfx(82,0,0);
      *(uint16_t *)((int)*(uint32_t *)((uint)partyIndex << 2) + 0x5e) = 0x19;
      notifySeg = _DS;
      stashPtr = ovc15_copyTextCapitalized((char *)*(uint16_t *)((uint)partyIndex * 4),((uint16_t *)((uint)partyIndex * 4))[1],GSavedBlitSeg,0,0,0,0,0);
      msg = stsprintf(text,(char *)CONCAT22(0x5906,curSeg),
                          (char *)CONCAT22(stashPtr,(char *)0x26510),notifySeg);
      uiNotify(msg,notifySeg,0);
      flagPtr = (byte *)((int)*(uint32_t *)((uint)partyIndex << 2) + 0x5d);
      *flagPtr = *flagPtr | 1;
    }
  }
  return;
}



/* 5b66:1b48 */

/* Ticks the party's +0x5e countdown; at zero it resets it to 10 and clears bit 0 of flags5d. */

void __cdecl16far ovc25_tickCountdown(int partyIndex)

{
  int *recPtr;              /* the leader sheet's transient word at +0x5e */
  byte *flagPtr;            /* the leader sheet's flag byte at +0x5d */
  
  if ((((*((char far *)GLeaderSheets[partyIndex] + 0x3f) != '\0') &&
       (*((int far *)GLeaderSheets[partyIndex] + 0x5e) != 0)) &&
      (recPtr = (int *)((int)(uint32_t)GLeaderSheets[partyIndex] + 0x5e), *recPtr = *recPtr + -1,
      ((GLeaderSheets[partyIndex])->flags5d & 1) != 0)) &&
     (*((int far *)GLeaderSheets[partyIndex] + 0x5e) == 0)) {
    *((uint16_t far *)GLeaderSheets[partyIndex] + 0x5e) = 10;
    flagPtr = (byte *)((int)(uint32_t)GLeaderSheets[partyIndex] + 0x5d);
    *flagPtr = *flagPtr & 0xfe;
  }
  return;
}





