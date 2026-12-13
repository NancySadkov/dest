/*
 * ovc12_agnt.c - recovered from STRONG.EXE
 * memory block: OVC12_agnt.c
 * range: 3b1d:0000 - 3b1d:1f8f
 * functions: 34
 */
#include "recovered.h"


/* 3b1d:0000 */

/* Returns whether any agent, pending flag or playing animation is active. */

bool __cdecl16far agnt_isAnimating(void)

{
  bool isValid;             /* 0 or 1, the check's verdict */
  
  if (((AgntCount == '\0') && (cursorRecordFound == '\0')) && (GAnimPlaying == '\0')) {
    isValid = false;
  }
  else {
    isValid = true;
  }
  return isValid;
}



/* 3b1d:0032 */

/* [R7] body shape: compute */

uint16_t __cdecl16far agnt_compute1(int y)

{
  if (y < 0xc) {
    y = 0xc;
  }
  if (0xde < y) {
    y = 0xde;
  }
  return *(uint16_t *)((y + -0xc) * 2 + 0x34c);
}



/* 3b1d:005e */

/* Clamps an x coordinate to 0..0xd2. */

int __cdecl16far agnt_clampX(int x)

{
  if (x < 0) {
    x = 0;
  }
  if (0xd2 < x) {
    x = 0xd2;
  }
  return x;
}



/* 3b1d:0079 */

/* [R7] body shape: compute */

undefined1 __cdecl16far agnt_compute3(agnt_t far *agnt)

{
  undefined1 retVal;        /* the value every return path produces */
  int exitVal;
  agnt_t far *agnt_00;
  uint16_t agntSeg;
  
  agntSeg = (uint16_t)((ulong)agnt >> 0x10);
  agnt_00 = (agnt_t far *)agnt;
  if (((((int)agnt_00->y < 0x15) || (agnt_00->moveState == 0x1)) && ((int)agnt->x < 0xd3)) &&
     (-1 < (int)agnt->x)) {
    exitVal = ovc49_findFreeCell(agnt_00,agntSeg);
    retVal = (undefined1)exitVal;
  }
  else {
    retVal = 1;
  }
  return retVal;
}



/* 3b1d:00b7 */

/* [R7] body shape: compute */

bool __cdecl16far agnt_compute4(char *flag)

{
  return *flag != '\0';
}



/* 3b1d:00ce */

/* Computes the screen extents of the agent's current animation frame. */

undefined1 __cdecl16far agnt_computeFrameExtents(agnt_t far *agnt,uint8_t *result,uint16_t arg3)

{
  uint8_t factionVal;
  uint16_t framesHi;
  int recOfs;               /* the frame record's offset, *sprEntry */
  bool compute4Flag;
  int framesSegDead;        /* sprEntry[1], stored and never read */
  int row;                  /* rowIdx + laneIdx * laneStep, the grid row tested */
  int *sprEntry;            /* &frames[frameIndex] */
  uint16_t resultSeg;       /* the segment of the caller's result byte */
  char laneStep;            /* -1 and 1: the two lanes a row is scanned in */
  char colStep;             /* +1 or -1, the direction the column walks */
  int colEnd;               /* the far column bound */
  int colIdx;               /* the column being scanned, clamped to 0..0x68 */
  int laneIdx;              /* 0 .. extents[2][2] >> 1 */
  int rowIdx;               /* y >> 1, clamped to 0..9 */
  
  if ((int)agnt->y < 0x15) {
    factionVal = agnt->faction;
    framesHi = *(uint16_t *)((int)&agnt->frames + 2);
    sprEntry = (int *)(*(int *)&agnt->frames + (uint)agnt->frameIndex * 4);
    framesSegDead = sprEntry[1];
    recOfs = *sprEntry;
    rowIdx = (int)agnt->y >> 1;
    if (rowIdx < 0) {
      rowIdx = 0;
    }
    if (9 < rowIdx) {
      rowIdx = 9;
    }
    if (agnt->level == 0x0) {
      colStep = '\x01';
      colIdx = ((int)((int)(*(((agntG_t far *)agnt->gdata)->extents + 2))[0] + *(int *)(recOfs + 0x17)
                       + ((agnt_t far *)CONCAT22((uint8_t *)result,agnt))->x) >> 1) + -1;
      colEnd = colIdx +
                 ((int)((agntG_t far *)agnt->gdata)->extents[2][1] -
                  (int)(*(((agntG_t far *)agnt->gdata)->extents + 2))[0] >> 1);
    }
    else {
      colStep = -1;
      colIdx = ((int)((-*(int *)(recOfs + 0x17) -
                        (int)(*(((agntG_t far *)agnt->gdata)->extents + 2))[0]) +
                       ((agnt_t far *)CONCAT22((uint8_t *)result,agnt))->x) >> 1) + 1;
      colEnd = colIdx -
                 ((int)((agntG_t far *)agnt->gdata)->extents[2][1] -
                  (int)(*(((agntG_t far *)agnt->gdata)->extents + 2))[0] >> 1);
    }
    if (colIdx < 0) {
      colIdx = 0;
    }
    if (colEnd < 0) {
      colEnd = 0;
    }
    if (0x68 < colIdx) {
      colIdx = 0x68;
    }
    if (0x68 < colEnd) {
      colEnd = 0x68;
    }
    while( true ) {
      for (laneIdx = 0; laneIdx <= (int)((agntG_t far *)agnt->gdata)->extents[2][2] >> 1;
          laneIdx = laneIdx + 1) {
        laneStep = -1;
        while (((laneStep < '\x02' && (laneIdx != 0)) || ((laneStep == -1 && (laneIdx == 0))))) {
          row = rowIdx + laneIdx * laneStep;
          if ((-1 < row) && (row < 10)) {
            if ((AgntArrayA[row][colIdx] != '\0') &&
               (((AgntArrayA[row][colIdx] <= AgntCount &&
                 (Agnts[AgntArrayA[row][colIdx] - 1].faction !=
                  factionVal)) &&
                (Agnts[AgntArrayA[row][colIdx] - 1].combatState == '\0')
                ))) {
              *(char *)CONCAT22(resultSeg,(*(uint16_t *)((uint8_t *)&(result) + 2))) =
                   AgntArrayA[row][colIdx];
              compute4Flag = agnt_compute4((char *)CONCAT22(resultSeg,(*(uint16_t *)((uint8_t *)&(result) + 2))));
              if (compute4Flag) {
                return *(char *)CONCAT22(resultSeg,(*(uint16_t *)((uint8_t *)&(result) + 2)));
              }
            }
            if (((AgntArrayB[row][colIdx] != '\0') &&
                (AgntArrayB[row][colIdx] <= AgntCount)) &&
               ((Agnts[AgntArrayB[row][colIdx] - 1].faction != factionVal
                && (Agnts[AgntArrayB[row][colIdx] - 1].combatState ==
                    '\0')))) {
              *(char *)CONCAT22(resultSeg,(*(uint16_t *)((uint8_t *)&(result) + 2))) =
                   AgntArrayB[row][colIdx];
              return *(char *)CONCAT22(resultSeg,(*(uint16_t *)((uint8_t *)&(result) + 2)));
            }
          }
          laneStep = laneStep + '\x02';
        }
      }
      if (colIdx == colEnd) break;
      colIdx = colIdx + colStep;
    }
    *(char *)CONCAT22(resultSeg,(*(uint16_t *)((uint8_t *)&(result) + 2))) = '\0';
  }
  else {
    *(char *)CONCAT22(resultSeg,(*(uint16_t *)((uint8_t *)&(result) + 2))) = '\0';
  }
  return 0;
}



/* 3b1d:0426 */

/* WARNING: Type propagation algorithm not settling */
/* [R6] touches strengthMax, frameIndex */

undefined1 __cdecl16far agnt_findPlacementCell(agnt_t far *agnt,byte *out)

{
  uint8_t factionId;
  uint16_t framesHi;
  int frameOfs;
  bool compute4Flag;
  undefined1 result;
  int framesSegDead;       /* framePtr[1], stored and never read */
  int rowCand;             /* baseRow + rowOff * rowDir, the grid row tried */
  int *framePtr;
  uint16_t outSeg;         /* the segment of the caller's out byte */
  char prevFlag;           /* the caller's previous flag, incremented into out */
  char rowDir;
  char levelSign;
  int colB;
  int colA;
  int rowOff;
  int baseRow;
  
  if (((agnt->strength < agnt->strengthMax) && ((agnt->flags & 0x820) == 0)) &&
     ((((agntG_t far *)agnt->gdata)->flags & 0x20) == 0)) {
    *(byte *)CONCAT22(outSeg,(*(uint16_t *)((uint8_t *)&(out) + 2))) = prevFlag + 1;
    result = 1;
  }
  else {
    factionId = agnt->faction;
    framesHi = *(uint16_t *)((int)&agnt->frames + 2);
    framePtr = (int *)(*(int *)&agnt->frames + (uint)agnt->frameIndex * 4);
    framesSegDead = framePtr[1];
    frameOfs = *framePtr;
    baseRow = (int)agnt->y >> 1;
    if (baseRow < 0) {
      baseRow = 0;
    }
    if (9 < baseRow) {
      baseRow = 9;
    }
    if (agnt->level == 0x0) {
      levelSign = '\x01';
      colA = ((int)((int)(*((agntG_t far *)agnt->gdata)->extents)[0] + *(int *)(frameOfs + 0x17) +
                       ((agnt_t far *)CONCAT22((byte *)out,agnt))->x) >> 1) + -1;
      colB = colA +
                 ((int)((agntG_t far *)agnt->gdata)->extents[0][1] -
                  (int)(*((agntG_t far *)agnt->gdata)->extents)[0] >> 1);
    }
    else {
      levelSign = -1;
      colA = ((int)((-*(int *)(frameOfs + 0x17) - (int)(*((agntG_t far *)agnt->gdata)->extents)[0]) +
                       ((agnt_t far *)CONCAT22((byte *)out,agnt))->x) >> 1) + 1;
      colB = colA -
                 ((int)((agntG_t far *)agnt->gdata)->extents[0][1] -
                  (int)(*((agntG_t far *)agnt->gdata)->extents)[0] >> 1);
    }
    if (colA < 0) {
      colA = 0;
    }
    if (colB < 0) {
      colB = 0;
    }
    if (0x68 < colA) {
      colA = 0x68;
    }
    if (0x68 < colB) {
      colB = 0x68;
    }
    for (; colA != colB; colA = colA + levelSign) {
      for (rowOff = 0; rowOff <= (int)((agntG_t far *)agnt->gdata)->extents[0][2] >> 1;
          rowOff = rowOff + 1) {
        rowDir = -1;
        while (((rowDir < '\x02' && (rowOff != 0)) || ((rowDir == -1 && (rowOff == 0))))) {
          rowCand = baseRow + rowOff * rowDir;
          if ((-1 < rowCand) && (rowCand < 10)) {
            if ((AgntArrayA[rowCand][colA] != '\0') &&
               ((((AgntArrayA[rowCand][colA] <= AgntCount &&
                  (Agnts[AgntArrayA[rowCand][colA] - 1].strength <
                   Agnts[AgntArrayA[rowCand][colA] - 1].strengthMax)) &&
                 (Agnts[AgntArrayA[rowCand][colA] - 1].faction ==
                  factionId)) &&
                ((Agnts[AgntArrayA[rowCand][colA] - 1].gdata->ai
                   == factionId &&
                 ((Agnts[AgntArrayA[rowCand][colA] - 1].gdata->flags & 0x20) == 0)))))) {
              *(byte *)CONCAT22(outSeg,(*(uint16_t *)((uint8_t *)&(out) + 2))) =
                   AgntArrayA[rowCand][colA];
              compute4Flag = agnt_compute4((char *)CONCAT22(outSeg,(*(uint16_t *)((uint8_t *)&(out) + 2))));
              if ((compute4Flag) &&
                 ((*(byte *)((uint)*(byte *)CONCAT22(outSeg,(*(uint16_t *)((uint8_t *)&(out) + 2))) * 0x34 + -0x13) <
                   *(byte *)((uint)*(byte *)CONCAT22(outSeg,(*(uint16_t *)((uint8_t *)&(out) + 2))) * 0x34 + -0x12) &&
                  ((*(uint *)((uint)*(byte *)CONCAT22(outSeg,(*(uint16_t *)((uint8_t *)&(out) + 2))) * 0x34 + -9) &
                   0x820) == 0)))) {
                return AgntArrayA[rowCand][colA];
              }
            }
            if ((((AgntArrayB[rowCand][colA] != '\0') &&
                 (AgntArrayB[rowCand][colA] <= AgntCount)) &&
                (Agnts[AgntArrayB[rowCand][colA] - 1].strength <
                 Agnts[AgntArrayB[rowCand][colA] - 1].strengthMax)) &&
               (((Agnts[AgntArrayB[rowCand][colA] - 1].faction ==
                  factionId && (Agnts[AgntArrayB[rowCand][colA] - 1].gdata->ai ==
                            factionId)) &&
                ((Agnts[AgntArrayB[rowCand][colA] - 1].gdata->flags & 0x20) == 0)))) {
              *(byte *)CONCAT22(outSeg,(*(uint16_t *)((uint8_t *)&(out) + 2))) =
                   AgntArrayB[rowCand][colA];
              return AgntArrayB[rowCand][colA];
            }
          }
          rowDir = rowDir + '\x02';
        }
      }
    }
    *(byte *)CONCAT22(outSeg,(*(uint16_t *)((uint8_t *)&(out) + 2))) = 0;
    result = 0;
  }
  return result;
}



/* 3b1d:093e */

/* [R6] touches AgntCount */

bool __cdecl16far
agnt_directionTo(agnt_t far *agnt,uint16_t *xDir,uint16_t *yDir,uint16_t *distance)

{
  /* Re-derived from 3b1d:093e.  All four parameters are far pointers read directly by the
     original, so the exported CONCAT22 forms - each of which used one parameter's offset as
     another's segment - collapse to plain dereferences.  As written they sent the x-direction
     sign into yDir and the y-direction sign into distance, overwriting the distance just
     stored. */
  uint8_t faction;
  uint dx;
  uint dxSign;
  uint dy;
  uint dySign;
  uint dist;
  uint16_t dirVal;
  byte agntIdx;

  faction = agnt->faction;
  *distance = 0xffff;
  agntIdx = 0;
  while( true ) {
    if (AgntCount <= agntIdx) break;
    if ((Agnts[agntIdx].faction != faction) &&
       (dx = Agnts[agntIdx].x - agnt->x, dxSign = (int)dx >> 0xf,
       dy = Agnts[agntIdx].y - agnt->y, dySign = (int)dy >> 0xf,
       dist = ((dx ^ dxSign) - dxSign) + ((dy ^ dySign) - dySign),
       dist < *distance)) {
      *distance = dist;
      dirVal = ovc07_signum(Agnts[agntIdx].x - agnt->x);
      *xDir = dirVal;
      dirVal = ovc07_signum(Agnts[agntIdx].y - agnt->y);
      *yDir = dirVal;
    }
    agntIdx = agntIdx + 1;
  }
  return *distance != 0xffff;
}



/* 3b1d:0a53 */

/* [R6] touches animFrame */

/* 3b1d:0a53 reads only [bp+6]/[bp+8] - the far pointer gnt.  The recovered call sites passed a
   second argument taken from an uninitialised local (or from their own live registers), and the
   signature carried it as ...; 3b1d:0ab1..0ab8 shows the caller pushing exactly four bytes
   before the call, so the ellipsis was residue and is gone. */

void __cdecl16far agnt_resetRecord(agnt_t far *agnt)

{
  
  agnt->animFrame = 0xff;
  agnt->target = 0xff;
  agnt->health = 0x0;
  agnt->gindex = 0x0;
  agnt->flags = agnt->flags & 0xfff5;
  agnt->variant = 0x0;
  animBranchCode = 0;
  return;
}



/* 3b1d:0a8d */

/* [R7] body shape: compute */

void __cdecl16far agnt_compute5(agnt_t far *agnt)

{
  ((agnt_t far *)agnt)->health = 0x0;
  animBranchCode = 0;
  return;
}



/* 3b1d:0a9f */

/* Advances the agent's animation frame unless bit 2 of its type record (agntG_t+0) is set. */

void __cdecl16far agnt_advanceAnimFrame(agnt_t far *agnt,uint16_t arg2)

{
  uint16_t arg06;
  
  if ((((agntG_t far *)agnt->gdata)->flags3 & 4) == 0) {
    agnt_resetRecord(agnt);
  }
  return;
}



/* 3b1d:0ac0 */

/* Builds the agent's status text from its flags (charmed / diseased / held / paralyzed). */

char far * __cdecl16far agnt_statusText(agnt_t far *agnt,char *text,uint16_t arg3)

{
  char *nameOrMsg;          /* the agent's name, or the formatted variant of it */
  agntG_t far *paVar2;
  uint16_t gdataSeg;        /* agnt->gdata's segment */
  char *fmtSeg;             /* the format string's segment */
  
  if ((agnt->flags & 0x20) == 0) {
    if ((agnt->flags & 4) == 0) {
      if ((agnt->flags & 0x800) == 0) {
        if ((*(uint *)((int)&(((entity_t *)agnt->entity)->base).frames + 1) & 1) == 0) {
          if ((agnt->flags & 0x200) == 0) {
            if ((agnt->flags & 0x80) == 0) {
              if ((agnt->flags & 0x40) == 0) {
                    /* WARNING: Load size is inaccurate */
                nameOrMsg = ((agntG_t far *)agnt->gdata)->name;
              }
              else {
                gdataSeg = (uint16_t)((ulong)agnt->gdata >> 0x10);
                paVar2 = (agntG_t far *)agnt->gdata;
                nameOrMsg = stsprintf((*(uint16_t *)((uint8_t *)&(text) + 2)),(char *)CONCAT22(0x83c,fmtSeg),
                                       (char *)CONCAT22(*(uint16_t *)&paVar2->name,
                                                        (char *)0x26510),
                                       *(uint16_t *)((int)&paVar2->name + 2));
              }
            }
            else {
              gdataSeg = (uint16_t)((ulong)agnt->gdata >> 0x10);
              paVar2 = (agntG_t far *)agnt->gdata;
              nameOrMsg = stsprintf((*(uint16_t *)((uint8_t *)&(text) + 2)),(char *)CONCAT22(0x830,fmtSeg),
                                     (char *)CONCAT22(*(uint16_t *)&paVar2->name,
                                                      (char *)0x26510),
                                     *(uint16_t *)((int)&paVar2->name + 2));
            }
          }
          else {
            gdataSeg = (uint16_t)((ulong)agnt->gdata >> 0x10);
            paVar2 = (agntG_t far *)agnt->gdata;
            nameOrMsg = stsprintf((*(uint16_t *)((uint8_t *)&(text) + 2)),(char *)CONCAT22(0x823,fmtSeg),
                                   (char *)CONCAT22(*(uint16_t *)&paVar2->name,
                                                    (char *)0x26510),
                                   *(uint16_t *)((int)&paVar2->name + 2));
          }
        }
        else {
          gdataSeg = (uint16_t)((ulong)agnt->gdata >> 0x10);
          paVar2 = (agntG_t far *)agnt->gdata;
          nameOrMsg = stsprintf((*(uint16_t *)((uint8_t *)&(text) + 2)),(char *)CONCAT22(0x817,fmtSeg),
                                 (char *)CONCAT22(*(uint16_t *)&paVar2->name,
                                                  (char *)0x26510),
                                 *(uint16_t *)((int)&paVar2->name + 2));
        }
      }
      else {
        gdataSeg = (uint16_t)((ulong)agnt->gdata >> 0x10);
        paVar2 = (agntG_t far *)agnt->gdata;
        nameOrMsg = stsprintf((*(uint16_t *)((uint8_t *)&(text) + 2)),(char *)CONCAT22(0x80d,fmtSeg),
                               (char *)CONCAT22(*(uint16_t *)&paVar2->name,
                                                (char *)0x26510),
                               *(uint16_t *)((int)&paVar2->name + 2));
      }
    }
    else {
      gdataSeg = (uint16_t)((ulong)agnt->gdata >> 0x10);
      paVar2 = (agntG_t far *)agnt->gdata;
      nameOrMsg = stsprintf((*(uint16_t *)((uint8_t *)&(text) + 2)),(char *)CONCAT22(0x803,fmtSeg),
                             (char *)CONCAT22(*(uint16_t *)&paVar2->name,(char *)0x26510
                                             ),*(uint16_t *)((int)&paVar2->name + 2));
    }
  }
  else {
    gdataSeg = (uint16_t)((ulong)agnt->gdata >> 0x10);
    paVar2 = (agntG_t far *)agnt->gdata;
    nameOrMsg = stsprintf((*(uint16_t *)((uint8_t *)&(text) + 2)),(char *)CONCAT22(0x7f8,fmtSeg),
                           (char *)CONCAT22(*(uint16_t *)&paVar2->name,(char *)0x26510),
                           *(uint16_t *)((int)&paVar2->name + 2));
  }
  return nameOrMsg;
}



/* 3b1d:0c1e */

/* Returns the ability modifier of a party sheet's stat (same thresholds as manage_abilityModifier).
    */

uint16_t __cdecl16far agnt_abilityModifier(byte partyIndex,byte abilityIndex)

{
  byte statValue;
  uint16_t modifier;
  
  statValue = ((char_sheet_t *)(((uint)partyIndex << 2) + (uint)abilityIndex))->stats[0];
  if (statValue < 4) {
    modifier = 0xfd;
  }
  else if (statValue < 6) {
    modifier = 0xfe;
  }
  else if (statValue < 9) {
    modifier = 0xff;
  }
  else if (statValue < 0xd) {
    modifier = 0;
  }
  else if (statValue < 0x10) {
    modifier = 1;
  }
  else if (statValue < 0x12) {
    modifier = 2;
  }
  else {
    modifier = 3;
  }
  return modifier;
}



/* 3b1d:0c7c */

/* [R7] body shape: compute */

byte __cdecl16far agnt_compute8(agnt_t far *agnt,uint16_t arg2)

{
  byte dirVal;
  
  dirVal = (byte)agnt[1].y % 6;
  if (3 < dirVal) {
    dirVal = dirVal - 6;
  }
  return dirVal;
}



/* 3b1d:0c9f */

/* [R7] body shape: compute */

byte __cdecl16far agnt_compute9(agnt_t far *agnt,uint16_t arg2)

{
  byte dirVal;              /* the direction mod 6, wrapped into -2..3 */
  
  dirVal = ((entity_t *)agnt->entity)->dir % 6;
  if (3 < dirVal) {
    dirVal = dirVal - 6;
  }
  return dirVal;
}



/* 3b1d:0cc6 */

/* [R7] body shape: compute */

byte __cdecl16far agnt_compute10(agnt_t far *agnt,uint16_t arg2)

{
  byte dirVal;              /* the direction mod 6, wrapped into -2..3 */
  
  dirVal = (byte)(((ulong)(byte)agnt[1].y / 6) % 6);
  if (4 < dirVal) {
    dirVal = dirVal - 6;
  }
  return dirVal;
}



/* 3b1d:0cef */

/* [R7] body shape: compute */

byte __cdecl16far agnt_compute11(agnt_t far *agnt,uint16_t arg2)

{
  byte dirVal;              /* the direction mod 6, wrapped into -2..3 */
  
  dirVal = (byte)(((ulong)((entity_t *)agnt->entity)->dir / 6) % 6);
  if (4 < dirVal) {
    dirVal = dirVal - 6;
  }
  return dirVal;
}



/* 3b1d:0d1c */

/* [R6] touches animFrame */

undefined1 __cdecl16far agnt_canAct(agnt_t far *agnt,uint16_t arg2)

{
  undefined1 result;        /* 1 when the agent may act */
  
  if (agnt->animFrame == 0xff) {
    if ((char)agnt->health < '\x02') {
      result = 1;
    }
    else if (agnt->health == 0x4) {
      result = 1;
    }
    else {
      result = 0;
    }
  }
  else {
    result = 0;
  }
  return result;
}



/* 3b1d:0d4d */

/* [R7] body shape: compute */

uint __cdecl16far agnt_compute12(agnt_t far *a,agnt_t far *b,uint16_t arg3,uint16_t arg4,uint16_t arg5)

{
  uint agX;                 /* the second agent's x */
  uint flagVal;             /* its +0xf flag byte */
  uint16_t segArg;          /* the segment half of the second agent */
  
  agX = ((agnt_t far *)CONCAT22((agnt_t far *)b,a))->x;
  if ((int)agX < *(int *)CONCAT22(segArg,(*(uint16_t *)((uint8_t *)&(b) + 2)))) {
    if (*(char *)((int)(*(uint16_t *)((uint8_t *)&(b) + 2)) + 0xf) != '\0') {
      return 1;
    }
  }
  else {
    flagVal = (uint)*(char *)((int)(*(uint16_t *)((uint8_t *)&(b) + 2)) + 0xf);
    if (flagVal == 0) {
      return 1;
    }
  }
  return 0;
}



/* 3b1d:0d82 */

/* [R4] calls ovr_stExit */

void __cdecl16far agnt_setAnimation(agnt_t far *agnt, anm_t far *anim, stg_tmp_t *sprite, uint16_t arg4, uint16_t arg5, uint16_t arg6, uint16_t arg7)

{
  int frameSeg;
  int frameOfs;
  uint8_t far *frameRec;
  uint dx;
  uint dyStep;
  uint dxSign;
  int *framePtr;
  uint dy;
  
  framePtr = (int *)(*(int *)&Agnts[agnt->target].frames + (uint)Agnts[agnt->target].frameIndex * 4);
  frameSeg = framePtr[1];
  frameOfs = *framePtr;
  frameRec = (uint8_t far *)MK_FP(frameSeg,frameOfs);
  if (frameOfs == 0 && frameSeg == 0) {
                    /* WARNING: Subroutine does not return */
    stExit(0x12);
  }
  dx = (int)Agnts[agnt->target].screenX - agnt->destX;
  dy = ((int)Agnts[agnt->target].screenY - (uint)(byte)agnt->destY) - (*(int far *)(frameRec + 0xd) >> 1);
  if (((int)((dx ^ (int)dx >> 0xf) - ((int)dx >> 0xf)) < 4) &&
     ((int)((dy ^ (int)dy >> 0xf) - ((int)dy >> 0xf)) < 4)) {
    ovc41_resolveSpecialAttack((agnt_t far *)CONCAT22((anm_t *)anim,agnt),(uint)agnt->target);
    animBranchCode = 3;
    agnt_resetRecord(agnt);
  }
  else {
    if (-dy == *(int *)(SEG_OF(anim) + 0x11) || -*(int *)(SEG_OF(anim) + 0x11) < (int)dy)
    {
      if (*(int *)(SEG_OF(anim) + 0x11) < (int)dy) {
        dy = *(uint *)(SEG_OF(anim) + 0x11);
      }
    }
    else {
      dy = -*(int *)(SEG_OF(anim) + 0x11);
    }
    if (*(char *)(SEG_OF(sprite) + 5) != '\0') {
      *(char *)&agnt->destY = (char)agnt->destY + (char)dy;
    }
    if (*(int *)(SEG_OF(anim) + 0xf) < (int)dx) {
      dx = *(uint *)(SEG_OF(anim) + 0xf);
    }
    else if (-dx != *(int *)(SEG_OF(anim) + 0xf) && (int)dx <= -*(int *)(SEG_OF(anim) + 0xf)) {
      dx = -*(int *)(SEG_OF(anim) + 0xf);
    }
    if (((*(byte *)(SEG_OF(anim) + 0x1c) & 4) == 0) &&
       ((((int)Agnts[agnt->target].screenY - (uint)(byte)agnt->destY != *(int far *)(frameRec + 0xd) >> 1 ||
         ((*(char *)((int)&agnt->destY + 1) == '\0' && ((int)dx < 0)))) ||
        ((*(char *)((int)&agnt->destY + 1) != '\0' && (0 < (int)dx)))))) {
      if (*(char *)((int)&agnt->destY + 1) == '\0') {
        dx = *(uint *)(SEG_OF(anim) + 0xf);
      }
      else {
        dx = -*(int *)(SEG_OF(anim) + 0xf);
      }
    }
    if (*(char *)(SEG_OF(sprite) + 5) != '\0') {
      agnt->destX = agnt->destX + dx;
    }
    dx = (int)Agnts[agnt->target].screenX - agnt->destX;
    dyStep = ((int)Agnts[agnt->target].screenY - (uint)(byte)agnt->destY) - (*(int far *)(frameRec + 0xd) >> 1);
    dxSign = (int)dx >> 0xf;
    if (((int)((dx ^ dxSign) - dxSign) < 4) &&
       (dx = (int)dyStep >> 0xf, (int)((dyStep ^ dx) - dx) < 4)) {
      ovc41_resolveSpecialAttack((agnt_t far *)CONCAT22((anm_t *)anim,agnt),(uint)agnt->target);
      animBranchCode = 5;
      agnt_resetRecord(agnt);
    }
    else if (((int)agnt->destX < -0xe) || (0xe0 < (int)agnt->destX)) {
      animBranchCode = 4;
      agnt_resetRecord(agnt);
    }
    else {
      agnt->animFrame = agnt->animFrame + 0x1;
      if (*(byte *)(SEG_OF(anim) + 0x1b) <= agnt->animFrame) {
        if (*(char *)(SEG_OF(anim) + 0x1a) == -1) {
          agnt_resetRecord(agnt);
          animBranchCode = 6;
        }
        else {
          agnt->animFrame = *(uint8_t *)(SEG_OF(anim) + 0x1a);
        }
      }
    }
  }
  return;
}



/* 3b1d:1035 */

/* Draws the agent's current sprite frame, advances the counter and wraps at nframes. */

void __cdecl16far agnt_drawSpriteFrame(byte index,brect_t *rect,uint16_t type)

{
  /* Re-derived from 3b1d:1035 (396 bytes).  frames is the agent's frame table; frame is the entry
     for its current animation frame, stateFrame the one for its state (falling back to
     SprProjectiles when that entry is null).  The sprite comes from stash_copyPalette, the vertical
     offset depends on the state (0xd screenY, 0xc screenY minus the frame's +0xd, otherwise
     screenY minus half of it), then the frame is blitted, the animation counter advanced and
     wrapped, and agnt_compute13 called.
     gfx.seg is SEG_OF(Agnts): the original takes it from the stash call (`mov [bp-6],dx`), but this
     build passes data pointers as near, so that return's segment half is not available.  The blit
     type is the constant 0x10 - the third parameter `type` is unused. */
  agnt_t far *agnt;
  uint16_t framesOfs;
  uint16_t framesSeg;
  int frameOfs;
  int stateFrameOfs;
  stg_tmp_t *stash;
  int offsetY;
  int y;
  far_t gfx;
  byte *animPtr;

  agnt = (agnt_t far *)&Agnts[index].x;
  framesSeg = *(uint16_t *)((int)&agnt->frames + 2);
  framesOfs = *(uint16_t *)&agnt->frames;
  frameOfs = *(int *)(framesOfs + (uint)agnt->frameIndex * 4);
  if ((*(int *)(framesOfs + (uint)(byte)agnt->state * 4) == 0) &&
     (*(int *)(framesOfs + (uint)(byte)agnt->state * 4 + 2) == 0)) {
    framesOfs = SprProjectiles.ofs;
    framesSeg = SprProjectiles.seg;
  }
  stateFrameOfs = *(int *)(framesOfs + (uint)(byte)agnt->state * 4);
  stash = stash_copyPalette(
              (stg_tmp_t *)*(uint16_t *)(framesOfs + (uint)(byte)agnt->state * 4 + 0x58),
              *(uint16_t *)(framesOfs + (uint)(byte)agnt->state * 4 + 0x5a),
              CONCAT11((char)((uint)index * 0x34 >> 8),
                       AGNT_FIELD(&Agnts[index], state, 1)));
  if ((char)agnt->state == '\r') {
    offsetY = (int)stash;
    y = agnt->screenY;
  }
  else if ((char)agnt->state == '\f') {
    offsetY = agnt->screenY - *(int *)(frameOfs + 0xd);
    y = offsetY;
  }
  else {
    offsetY = *(int *)(frameOfs + 0xd) >> 1;
    y = agnt->screenY - offsetY;
  }
  gfx.seg = SEG_OF(Agnts);
  gfx.ofs = (uint16_t)(stash->cmap + 6);
  blitGfxRect(gfx,agnt->screenX,(int16_t)y,rect,0x10,true,
                  CONCAT11((char)((uint)offsetY >> 8),
                           *(undefined1 *)((int)&agnt->flags32 + 1)),0,0,0,0,0);
  animPtr = (char *)((int)&agnt->state + 1);
  *animPtr = *animPtr + '\x01';
  if (*(byte *)(stateFrameOfs + 0x1b) <= *(byte *)((int)&agnt->state + 1)) {
    if (*(char *)(stateFrameOfs + 0x1a) == -1) {
      *(undefined1 *)&agnt->state = 0;
    }
    else {
      *(undefined1 *)((int)&agnt->state + 1) = *(undefined1 *)(stateFrameOfs + 0x1a);
    }
  }
  agnt_compute13(agnt,SEG_OF(Agnts));
  return;
}



/* 3b1d:11c1 */

/* [R7] body shape: compute */

void __cdecl16far agnt_compute13(agnt_t far *agnt,uint16_t arg2)

{
  
  if ((char)agnt->state == '\0') {
    if ((agnt->flags & 0x100) == 0) {
      if ((agnt->flags & 0x80) != 0) {
        *(undefined1 *)&agnt->state = 0xc;
        *(undefined1 *)((int)&agnt->state + 1) = 0;
      }
    }
    else {
      *(undefined1 *)&agnt->state = 0xd;
      *(undefined1 *)((int)&agnt->state + 1) = 5;
    }
  }
  return;
}



/* 3b1d:120b */

/* Rewrites the two 10x0x69 agent-index grids after an agent record is moved from `fromIndex` to
   `toIndex`; values in (from,to] shift down by one and from+1 becomes to+1. */

void __cdecl16far agnt_remapGridRefs(uint fromIndex,int toIndex)

{
  char *cellPtr;
  int ofs;
  int rec;
  uint16_t agentIndex;
  
  if ((int)fromIndex < toIndex) {
    for (rec = 0; rec < 10; rec = rec + 1) {
      for (ofs = 0; ofs < 0x69; ofs = ofs + 1) {
        if (((int)(fromIndex + 1) < (int)(uint)AgntArrayA[rec][ofs]) &&
           ((int)(uint)AgntArrayA[rec][ofs] <= toIndex + 1)) {
          cellPtr = (char *)(&AgntArrayA[rec][ofs]);
          *cellPtr = *cellPtr + -1;
        }
        else if ((uint)AgntArrayA[rec][ofs] == fromIndex + 1) {
          AgntArrayA[rec][ofs] = (char)toIndex + '\x01';
        }
        if (((int)(fromIndex + 1) < (int)(uint)AgntArrayB[rec][ofs]) &&
           ((int)(uint)AgntArrayB[rec][ofs] <= toIndex + 1)) {
          cellPtr = (char *)(&AgntArrayB[rec][ofs]);
          *cellPtr = *cellPtr + -1;
        }
        else if ((uint)AgntArrayB[rec][ofs] == fromIndex + 1) {
          AgntArrayB[rec][ofs] = (char)toIndex + '\x01';
        }
      }
    }
    for (agentIndex = 0; agentIndex < (int)(uint)AgntCount; agentIndex = agentIndex + 1) {
      if (Agnts[agentIndex].target != -1) {
        if (((int)fromIndex < (int)(uint)Agnts[agentIndex].target) &&
           ((int)(uint)Agnts[agentIndex].target <= toIndex)) {
          cellPtr = (char *)&Agnts[agentIndex].target;
          *cellPtr = *cellPtr + -1;
        }
        else if (Agnts[agentIndex].target == fromIndex) {
          Agnts[agentIndex].target = (char)toIndex;
        }
      }
    }
  }
  else {
    for (rec = 0; rec < 10; rec = rec + 1) {
      for (ofs = 0; ofs < 0x69; ofs = ofs + 1) {
        if (((int)(uint)AgntArrayA[rec][ofs] < toIndex + 1) ||
           ((int)(fromIndex + 1) <= (int)(uint)AgntArrayA[rec][ofs])) {
          if ((uint)AgntArrayA[rec][ofs] == fromIndex + 1) {
            AgntArrayA[rec][ofs] = (char)toIndex + '\x01';
          }
        }
        else {
          cellPtr = (char *)(&AgntArrayA[rec][ofs]);
          *cellPtr = *cellPtr + '\x01';
        }
        if (((int)(uint)AgntArrayB[rec][ofs] < toIndex + 1) ||
           ((int)(fromIndex + 1) <= (int)(uint)AgntArrayB[rec][ofs])) {
          if ((uint)AgntArrayB[rec][ofs] == fromIndex + 1) {
            AgntArrayB[rec][ofs] = (char)toIndex + '\x01';
          }
        }
        else {
          cellPtr = (char *)(&AgntArrayB[rec][ofs]);
          *cellPtr = *cellPtr + '\x01';
        }
      }
    }
    for (agentIndex = 0; agentIndex < (int)(uint)AgntCount; agentIndex = agentIndex + 1) {
      if (Agnts[agentIndex].target != -1) {
        if (((int)(uint)Agnts[agentIndex].target < toIndex) ||
           ((int)fromIndex <= (int)(uint)Agnts[agentIndex].target)) {
          if (Agnts[agentIndex].target == fromIndex) {
            Agnts[agentIndex].target = (char)toIndex;
          }
        }
        else {
          cellPtr = (char *)&Agnts[agentIndex].target;
          *cellPtr = *cellPtr + '\x01';
        }
      }
    }
  }
  return;
}



/* 3b1d:15bd */

/* [R6] touches AgntCount */

void __cdecl16far agnt_removeFromGrid(uint agntIndex)

{
  /* Re-derived: removes agntIndex from both agent-index arrays.  A cell greater than the
     index is decremented, a matching cell is zeroed.  The decrement keeps the export's
     byte semantics - a char pointer into the cell, so only its low byte changes. */
  char *cellPtr;
  int colIdx;
  int rowIdx;

  for (rowIdx = 0; rowIdx < 10; rowIdx = rowIdx + 1) {
    for (colIdx = 0; colIdx < 0x69; colIdx = colIdx + 1) {
      if ((AgntCount < AgntArrayA[rowIdx][colIdx]) ||
         ((int)(uint)AgntArrayA[rowIdx][colIdx] <= (int)agntIndex)) {
        if (AgntArrayA[rowIdx][colIdx] == agntIndex) {
          AgntArrayA[rowIdx][colIdx] = 0;
        }
      }
      else {
        cellPtr = (char *)(&AgntArrayA[rowIdx][colIdx]);
        *cellPtr = *cellPtr + -1;
      }
      if ((AgntCount < AgntArrayB[rowIdx][colIdx]) ||
         ((int)(uint)AgntArrayB[rowIdx][colIdx] <= (int)agntIndex)) {
        if (AgntArrayB[rowIdx][colIdx] == agntIndex) {
          AgntArrayB[rowIdx][colIdx] = 0;
        }
      }
      else {
        cellPtr = (char *)(&AgntArrayB[rowIdx][colIdx]);
        *cellPtr = *cellPtr + -1;
      }
    }
  }
  return;
}



/* 3b1d:16cd */

/* [R6] touches AgntCount */

void __cdecl16far agnt_shiftGridIndices(int agntIndex)

{
  char *countPtr;
  int col;
  int row;
  
  for (row = 0; row < 10; row = row + 1) {
    for (col = 0; col < 0x69; col = col + 1) {
      if ((AgntArrayA[row][col] <= AgntCount) &&
         (agntIndex <= (int)(uint)AgntArrayA[row][col])) {
        countPtr = (char *)(&AgntArrayA[row][col]);
        *countPtr = *countPtr + '\x01';
      }
      if ((AgntArrayB[row][col] <= AgntCount) &&
         (agntIndex <= (int)(uint)AgntArrayB[row][col])) {
        countPtr = (char *)(&AgntArrayB[row][col]);
        *countPtr = *countPtr + '\x01';
      }
    }
  }
  return;
}



/* 3b1d:177f */

/* [R6] touches agntSaved, AgntCount */

uint __cdecl16far agnt_sortByY(int agntIndex)

{
  byte copyHiB;
  uint scratch;             /* one slot: the agent count, then the previous y,
                              then the packed result the merge returns */
  void *copyResult;
  int scanIdx;
  int toIndex;
  static agnt_t agntSaved;
  undefined1 copyHiA;
  
  if ((agntIndex < 1) ||
     (scanIdx = agntIndex, Agnts[agntIndex - 1].y <= Agnts[agntIndex].y)) {
    scratch = (uint)AgntCount;
    if ((agntIndex + 1 < (int)scratch) &&
       (scratch = Agnts[agntIndex].y, scanIdx = agntIndex,
       Agnts[agntIndex + 1].y < (int)scratch)) {
      do {
        toIndex = scanIdx + 1;
        if ((int)(uint)AgntCount <= scanIdx + 2) break;
        scanIdx = toIndex;
      } while (Agnts[toIndex + 1].y < Agnts[agntIndex].y);
      _fmemmove((char far *)MK_FP(_DS,&agntSaved),
             (char far *)MK_FP(SEG_OF(Agnts),(char *)&Agnts[agntIndex].x),0x34);
      _fmemmove((char far *)MK_FP(SEG_OF(Agnts),(char *)&Agnts[agntIndex].x),
                (char far *)MK_FP(SEG_OF(Agnts),(char *)&Agnts[agntIndex + 1].x),
                (toIndex - agntIndex) * 0x34);
      copyResult = _fmemmove((char far *)MK_FP(SEG_OF(Agnts),(char *)&Agnts[toIndex].x),
                      (char far *)MK_FP(_DS,&agntSaved),0x34);
      copyHiA = (undefined1)((uint)copyResult >> 8);
      agnt_remapGridRefs(agntIndex,toIndex);
      scratch = CONCAT11(copyHiA,1);
    }
    else {
      scratch = scratch & 0xff00;
    }
  }
  else {
    do {
      scanIdx = scanIdx + -1;
      if (scanIdx < 1) break;
    } while (Agnts[agntIndex].y < Agnts[scanIdx - 1].y);
    _fmemmove((char far *)MK_FP(_DS,&agntSaved),(char far *)MK_FP(SEG_OF(Agnts),(char *)&Agnts[agntIndex].x)
           ,0x34);
    _fmemmove((char far *)MK_FP(SEG_OF(Agnts),(char *)&Agnts[scanIdx + 1].x),
              (char far *)MK_FP(SEG_OF(Agnts),(char *)&Agnts[scanIdx].x),(agntIndex - scanIdx) * 0x34);
    copyResult = _fmemmove((char far *)MK_FP(SEG_OF(Agnts),(char *)&Agnts[scanIdx].x),
                    (char far *)MK_FP(_DS,&agntSaved),0x34);
    copyHiB = (byte)((uint)copyResult >> 8);
    agnt_remapGridRefs(agntIndex,scanIdx);
    scratch = (uint)copyHiB << 8;
  }
  return scratch;
}



/* 3b1d:196b */

/* [R6] touches AgntCount */

void __cdecl16far agnt_releaseEntity(entity_t *ptr,uint16_t arg2)

{
  uint16_t i;
  
  for (i = 0; (int)i < (int)(uint)AgntCount; i = i + 1) {
    if ((AGNT_WORD(&Agnts[i], entity, 2) == arg2) &&
       ((entity_t *)AGNT_WORD(&Agnts[i], entity, 0) == ptr)) {
      if (Agnts[i].moveState < 2) {
        Agnts[i].moveState = 1;
      }
      AGNT_FIELD(&Agnts[i], targetX, 0) = 0;
    }
  }
  return;
}



/* 3b1d:19e0 */

/* [R4] calls ovr_fmFreeAudio */

void __cdecl16far agnt_freeAudioCuts(void)

{
  bool animating;           /* agnt_isAnimating's verdict */
  uint16_t dxSeg;         /* the segment the image holds in DX at entry */
  int16_t bpArg;            /* the value the image leaves in BP */
  far_t src;
  far_t src_00;
  far_t handle;
  far_t handle_00;
  
  if (audioSaveCut1Ofs != (far_t *)0x0 || audioSaveCut1Seg != 0) {
    handle.seg = audioSaveCut1Seg;
    handle.ofs = (uint16_t)audioSaveCut1Ofs;
    stshFree(handle);
  }
  if (audioSaveCut2Ofs != (far_t *)0x0 || audioSaveCut2Seg != 0) {
    handle_00.seg = audioSaveCut2Seg;
    handle_00.ofs = (uint16_t)audioSaveCut2Ofs;
    stshFree(handle_00);
  }
  GGameState = 0x28;
  if (GameRunning == false) {
    fmFreeAudio(1);
  }
  else {
    fmFreeAudio(0);
  }
  src.seg = 0xc;
  src.ofs = BlitRects[0].seg;
  audioSaveCut1Ofs = stshRleCut((far_t *)0x0,src,7,222,77,bpArg,0,0,0);
  src_00.seg = 0xc;
  src_00.ofs = BlitRects[0].seg;
  audioSaveCut1Seg = dxSeg;
  audioSaveCut2Ofs = stshRleCut((far_t *)0x0,src_00,78,222,150,bpArg,0,0,0);
  GGameState = 0x29;
  audioSaveCut2Seg = dxSeg;
  if (AgntFlag2 != false) {
    ovc15_refreshAgentGrid();
  }
  AgntFlag2 = false;
  GSavedBlitSeg = BlitRects[0].seg;
  GGameState = 0x2a;
  ovc49_drawAgents();
  animating = agnt_isAnimating();
  if (animating) {
    AnimActive = 1;
  }
  return;
}



/* 3b1d:1ad8 */

/* [R4] calls ovr_alignToSeg */

void __cdecl16far agnt_drawCursorFrame(void)

{
  bool animating;
  uint16_t dxSeg;         /* the segment the image holds in DX at entry */
  far_t dst;
  far_t ptr;
  far_t handle;
  brect_t mouseRect;
  
  dst.seg = _SS;
  dst.ofs = (uint16_t)&mouseRect;
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x241007ec))).ofs, (10));
  constructionDirty = '\0';
  animating = agnt_isAnimating();
  if (animating) {
    AnimActive = '\x01';
  }
  if (((AnimActive != '\0') && (GOngoingBattle == '\0')) &&
     (BattleDelay = BattleDelay + 1, 2 < BattleDelay)) {
    {
      void far *p = stshAlloc(0xfa0f);
      ptr.ofs = ST_OFF(p);
      ptr.seg = ST_SEG(p);
    }
    tempScreenOfs = ptr.ofs;
    tempScreenSeg = ptr.seg;
    alignToSeg(ptr);
    GSavedBlitSeg = dxSeg;
    animating = agnt_isAnimating();
    if (!animating) {
      AnimActive = '\0';
    }
    ovc49_drawAgents();
    BattleDelay = 0;
    agnt_blitCrossFrame();
    miceBlitRect(&mouseRect,0);
    blitRaw(0xc,7,0xde,0x96,GSavedBlitSeg,0xa000);
    miceUpdate();
    handle.seg = tempScreenSeg;
    handle.ofs = (uint16_t)tempScreenOfs;
    stshFree(handle);
    if (constructionDirty != '\0') {
      constr_redrawBattleView();
    }
  }
  return;
}



/* 3b1d:1bc1 */

/* [R7] body shape: compute */

byte __cdecl16far agnt_compute14(byte level)

{
  if (8 < level) {
    if ((level < 9) || (0x10 < level)) {
      level = (char)((int)(level - 0x11) >> 2) + 0xd;
    }
    else {
      level = (char)((int)(level - 9) >> 1) + 9;
    }
  }
  return level;
}



/* 3b1d:1bf5 */

/* [R7] body shape: compute */

int __cdecl16far agnt_compute15(byte rank,uint8_t level)

{
  byte baseRank;
  int retVal;               /* the packed value every return path produces */
  byte packHi;
  
  if (rank == 0) {
    retVal = 0;
  }
  else {
    baseRank = agnt_compute14(level);
    packHi = (byte)(baseRank + 2 >> 8);
    if (baseRank + 2 < (uint)rank) {
      retVal = (uint)packHi << 8;
    }
    else {
      retVal = CONCAT11(packHi,1);
    }
  }
  return retVal;
}



/* 3b1d:1c26 */

/* Selects an enemy agent as target, flags it and reports the index with the attack sound. */

uint __cdecl16far agnt_acquireTarget(agnt_t far *agnt,char *agntIndex,uint16_t arg3)

{
  uint axHi;              /* the high byte the image holds in AX at entry */
  uint result;               /* the value every return path produces */
  int rankOk;               /* agnt_compute15's verdict on the rank test */
  uint16_t unk;
  uint16_t flagSeg;         /* the segment of the caller's result byte */
  int otherIdx;             /* the agent being compared against */
  
  if ((agnt->flags & 1) == 0) {
    for (otherIdx = 0; otherIdx < (int)(uint)AgntCount; otherIdx = otherIdx + 1) {
      if ((((Agnts[otherIdx].faction != agnt->faction) &&
           ((Agnts[otherIdx].flags & 0xae4) == 0)) &&
          (Agnts[otherIdx].combatState == '\0')) &&
         (rankOk = agnt_compute15(Agnts[otherIdx].gdata->rank,
                                (((entity_t *)agnt->entity)->base).level), (char)rankOk != '\0')) {
        agnt->flags = agnt->flags | 3;
        *(char *)CONCAT22(flagSeg,(*(uint16_t *)((uint8_t *)&(agntIndex) + 2))) = (char)otherIdx + '\x01';
        unk = audio_panFromX(agnt,(char *)agntIndex);
        play_sfxU(0x3b,0,unk,0,0);
        return CONCAT11((char)(unk >> 8),1);
      }
    }
    result = 0;
  }
  else {
    result = axHi & 0xff00;
  }
  return result;
}



/* 3b1d:1d0c */

/* Blits the next cross-hair animation frame into the saved screen segment and advances the counter.
    */

void __cdecl16far agnt_blitCrossFrame(void)

{
  far_t gfx;
  far_t dst;
  
  if (((CrossBlitFlag != '\0') && (CrossBlitCount != 0)) && (CrossBlitCount < 5)) {
    dst.seg = GSavedBlitSeg;
    dst.ofs = CrossBlitX + CrossBlitY * 0x140;
    gfx.seg = *(uint16_t *)((uint)CrossBlitCount * 4 + -0x748d);
    gfx.ofs = *(uint16_t *)((uint)CrossBlitCount * 4 + -0x748f);
    blitLoadRleGfx(gfx,dst,0);
    CrossBlitCount = CrossBlitCount + 1;
    if (4 < CrossBlitCount) {
      CrossBlitCount = 0;
    }
  }
  return;
}



/* 3b1d:1da5 */

/* [R7] body shape: compute */

undefined1 __cdecl16far agnt_compute16(agnt_t far *a,agnt_t far *b)

{
  agntG_t far *paVar1;
  undefined1 result;        /* 1 when the pairing is allowed */
  byte cmpResult;          /* agnt_compute9's verdict */
  uint16_t aSeg;            /* the first agent's segment */
  uint16_t deadSeg;         /* the second agent's segment, overwritten before use */
  
  aSeg = (uint16_t)((ulong)a >> 0x10);
  paVar1 = ((agnt_t far *)a)->gdata;
  if ((((agntG_t *)paVar1)->flags & 2) == 0) {
    result = 1;
  }
  else {
    cmpResult = agnt_compute9((agnt_t far *)a,aSeg);
    deadSeg = (uint16_t)((ulong)b >> 0x10);
    paVar1 = ((agnt_t far *)b)->gdata;
    if (((((agntG_t *)paVar1)->flags3 & 0x40) == 0) || ('\x01' < (char)cmpResult)) {
      paVar1 = ((agnt_t far *)b)->gdata;
      if (((((agntG_t *)paVar1)->flags2 & 8) == 0) || ('\0' < (char)cmpResult)) {
        result = 1;
      }
      else {
        result = 0;
      }
    }
    else {
      result = 0;
    }
  }
  return result;
}


