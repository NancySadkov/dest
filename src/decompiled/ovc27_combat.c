/*
 * ovc27_combat.c - recovered from STRONG.EXE
 * memory block: OVC27_combat.c
 * range: 5ded:0000 - 5ded:22af
 * functions: 22
 */
#include "recovered.h"


/* 5ded:0000 */

/* Emits the "Intelligence reports %s attacking." notice. */

void __cdecl16far ovc27_intelAttackingNotice(int x1,int y1,int x2,int y2,int *rectOfs)

{
  undefined1 *pixelPtr;     /* the framebuffer byte for this column */
  uint slopeRem;
  uint remSign;
  int x2Save;              /* x2 held across the x/y swap */
  int rowTop;              /* y1 + the dither pattern's offset for this column */
  int y2SaveTmp;           /* y2 held across the x/y swap */
  int rowAbove;            /* rowTop - 1, the row drawn one shade darker */
  int *rectBase;            /* rectOfs: {left, top, right, bottom} */
  byte phaseOfs;           /* the dither pattern's phase, from the caller's stack */
  far_t dst;
  uint8_t yOffset;
  int err;                  /* the Bresenham error term */
  int yStep;
  int errStep;              /* |remainder of the slope|, accumulated per column */
  int slope;                /* (y2 - y1) / (x2 - x1) */
  int px;                   /* the column being drawn */
  int y2Saved;
  byte stepIdx;              /* 0-based index into the edge walk */
  
  y2SaveTmp = y2;
  x2Save = x2;
  dst.seg = _SS;
  dst.ofs = (uint16_t)&yOffset;
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x2410592a))).ofs, (32));
  if (x2 < x1) {
    x2 = x1;
    x1 = x2Save;
    y2Saved = y2;
    y2 = y1;
    y1 = y2SaveTmp;
  }
  if (x1 < *rectOfs) {
    x1 = *rectOfs;
  }
  rectBase = (int *)rectOfs;
  if (rectBase[2] < x2) {
    x2 = rectBase[2];
  }
  if (x1 <= x2) {
    if (x1 == x2) {
      slope = 0;
      errStep = 0;
    }
    else {
      slope = (y2 - y1) / (x2 - x1);
      slopeRem = (y2 - y1) % (x2 - x1);
      remSign = (int)slopeRem >> 0xf;
      errStep = (slopeRem ^ remSign) - remSign;
    }
    yStep = ovc07_signum(y2 - y1);
    err = x2 - x1 >> 1;
    stepIdx = 0;
    for (px = x1; px <= x2; px = px + 1) {
      rowTop = y1 + *(int *)(&yOffset + ((uint)stepIdx + (uint)phaseOfs & 0xf) * 2);
      rowAbove = rowTop + -1;
      stepIdx = stepIdx + 1;
      pixelPtr = (undefined1 *)(rowAbove * 0x140 + px);
      if ((rectBase[1] <= rowAbove) && (rowAbove <= rectBase[3])) {
        *pixelPtr = 0xc;
      }
      if ((rectBase[1] <= rowTop) && (rowTop <= rectBase[3])) {
        pixelPtr[0x140] = 0xf;
      }
      if ((rectBase[1] <= rowTop + 1) && (rowTop + 1 <= rectBase[3])) {
        pixelPtr[0x280] = 0xc;
      }
      y1 = y1 + slope;
      err = err + errStep;
      if (x2 - x1 <= err) {
        y1 = y1 + yStep;
        err = err - (x2 - x1);
      }
    }
  }
  return;
}



/* 5ded:01ac */

/* [R4] calls ovr_randBelow */

void __cdecl16far ovc27_drawDitherLine(int x1,int y1,int x2,int y2,brect_t *rect,byte rectSeg)

{
  /* Re-derived from 5ded:01ac (600 bytes).  Copies the three dither planes out of
     ditherPlane0/1/2, clamps the segment to the rect, then walks x at a Bresenham-ish step,
     picking a random dither column per pixel and writing the three planes at row offsets 0,
     0x140 and 0x280.  The planes are 0x20-byte buffers (the frame is sub sp,0x6e), not the
     single bytes the export declared. */
  int savedY2;
  int savedX2;
  uint8_t *rowPtr;
  uint16_t randPick;
  uint plane0Rem;
  uint plane0Sign;
  int rowY;
  int slopeY;
  int dirY;
  int stepFrac;
  int err;
  int x;
  byte ditherPhase;
  byte plane0 [0x20];
  byte plane1 [0x20];
  byte plane2 [0x20];
  far_t dstPlane;

  savedY2 = y2;
  savedX2 = x2;
  dstPlane.seg = _SS;
  dstPlane.ofs = (uint16_t)plane0;
  memcpy((char *)(dstPlane).ofs, (char *)(far_from_u32((uint32_t)(0x2410594a))).ofs, (32));
  dstPlane.seg = _SS;
  dstPlane.ofs = (uint16_t)plane1;
  memcpy((char *)(dstPlane).ofs, (char *)(far_from_u32((uint32_t)(0x2410596a))).ofs, (32));
  dstPlane.seg = _SS;
  dstPlane.ofs = (uint16_t)plane2;
  memcpy((char *)(dstPlane).ofs, (char *)(far_from_u32((uint32_t)(0x2410598a))).ofs, (32));
  if (x2 < x1) {
    x2 = x1;
    x1 = savedX2;
    y2 = y1;
    y1 = savedY2;
  }
  if (x1 < rect->x) {
    x1 = rect->x;
  }
  if (rect->w < x2) {
    x2 = rect->w;
  }
  if (x1 <= x2) {
    if (x1 == x2) {
      slopeY = 0;
      stepFrac = 0;
    }
    else {
      slopeY = (y2 - y1) / (x2 - x1);
      plane0Rem = (y2 - y1) % (x2 - x1);
      plane0Sign = (int)plane0Rem >> 0xf;
      stepFrac = (plane0Rem ^ plane0Sign) - plane0Sign;
    }
    dirY = ovc07_signum(y2 - y1);
    err = x2 - x1 >> 1;
    ditherPhase = rectSeg;
    for (x = x1; x <= x2; x = x + 1) {
      ditherPhase = ditherPhase + 1 & 0xf;
      rowY = y1 + -1;
      rowPtr = (uint8_t *)(rowY * 0x140 + x);
      if ((((rect->y <= rowY) && (rowY <= rect->h)) &&
          (*(uint16_t *)(plane0 + (uint)ditherPhase * 2) != 0)) &&
         (randPick = randBelow(3,0), (randPick & 0xff) == 0)) {
        *rowPtr = plane0[(uint)ditherPhase * 2];
      }
      if (((rect->y <= y1) && (y1 <= rect->h)) &&
         ((*(uint16_t *)(plane1 + (uint)ditherPhase * 2) != 0 &&
          (randPick = randBelow(3,0), (randPick & 0xff) == 0)))) {
        rowPtr[0x140] = plane1[(uint)ditherPhase * 2];
      }
      if (((rect->y <= y1 + 1) && (y1 + 1 <= rect->h)) &&
         ((*(uint16_t *)(plane2 + (uint)ditherPhase * 2) != 0 &&
          (randPick = randBelow(3,0), (randPick & 0xff) == 0)))) {
        rowPtr[0x280] = plane2[(uint)ditherPhase * 2];
      }
      y1 = y1 + slopeY;
      err = err + stepFrac;
      if (x2 - x1 <= err) {
        y1 = y1 + dirY;
        err = err - (x2 - x1);
      }
    }
  }
  return;
}



/* 5ded:0404 */

/* [R7] body shape: compute */

uint __cdecl16far ovc27_compute1(agnt_t far *agnt,int param,uint16_t arg3,uint16_t arg4)

{
  uint recOfs;              /* param * 0x34, the record's offset */
  byte ptrHi2;
  undefined1 ptrHi1;
  uint result;
  
  if ((((agntG_t far *)agnt->gdata)->flags & 2) != 0) {
    ptrHi2 = (byte)((uint)(param * 0x34) >> 8);
    if (((Agnts[param].gdata->flags2 & 0x10) != 0) &&
       ((((entity_t *)agnt->entity)->base).level < 3)) {
      return (uint)ptrHi2 << 8;
    }
    return CONCAT11(ptrHi2,1);
  }
  if ((((agntG_t far *)agnt->gdata)->flags & 1) != 0) {
    recOfs = param * 0x34;
    ptrHi1 = (undefined1)(recOfs >> 8);
    if (((Agnts[param].gdata->flags & 4) != 0) &&
       (3 < (((entity_t *)agnt->entity)->base).level)) {
      return CONCAT11(ptrHi1,1);
    }
    if (9 < (((entity_t *)agnt->entity)->base).level) {
      return CONCAT11(ptrHi1,1);
    }
  }
  if (((((agntG_t far *)agnt->gdata)->flags & 0x800) == 0) ||
     (recOfs = param * 0x34,
     (Agnts[param].gdata->flags & 4) == 0)) {
    result = recOfs & 0xff00;
  }
  else {
    result = CONCAT11((char)(recOfs >> 8),1);
  }
  return result;
}



/* 5ded:04cd */

/* Rolls 1..40 against the owner's stat and returns whether the roll succeeds. */

int __cdecl16far ovc27_rollAgainstStat(agnt_t far *agnt,byte mode,uint16_t arg3,uint16_t arg4)

{
  /* Re-derived from 5ded:04cd.  Takes the leader index from the agent's entity record, looks the
     leader sheet up in the segment-0x70 table (GLeaderSheets), picks the byte at +0x29+mode as the
     target stat, rolls 0x28 and returns 1 when rand+1 <= target.  The leader index 0xff means a
     target of 6.  The exported `agnt = CONCAT13(uStack0007,CONCAT12(mode,agnt))` corrupted the
     parameter and is removed; the return is a plain 0/1 (every exit writes only AL). */
  byte leaderIdx;
  byte target;
  uint16_t roll;

  leaderIdx = AGNT_FIELD(&((entity_t *)agnt->entity)->base, entity, 3);
  if (leaderIdx == 0xff) {
    target = 6;
  }
  else {
    target = *(uint8_t far *)((uint8_t far *)GLeaderSheets[leaderIdx] + 0x29 + mode);
  }
  roll = randBelow(0x28,0);
  if (target < (uint16_t)((roll & 0xff) + 1)) {
    return 0;
  }
  return 1;
}



/* 5ded:052d */

/* [R4] calls ovr_randBelow */

uint __cdecl16far ovc27_rollAgainstLevel(agnt_t far *agnt,uint32_t reqRecord,int agntIndex)

{
  byte entityLevel;
  uint result;
  byte retHi;
  uint flagsMask;
  uint mask;
  uint maskByte;
  uint16_t packed;
  uint16_t roll;
  far_t reqFar;
  uint8_t far *rec;
  far_t dst;
  far_t dst_00;
  uint8_t reqLevel2;
  uint8_t reqLevel1;
  
  dst.seg = _SS;
  dst.ofs = (uint16_t)&reqLevel1;
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x241059aa))).ofs, (10));
  dst_00.seg = _SS;
  dst_00.ofs = (uint16_t)&reqLevel2;
  memcpy((char *)(dst_00).ofs, (char *)(far_from_u32((uint32_t)(0x241059b4))).ofs, (11));
  reqFar = far_from_u32(reqRecord);
  rec = (uint8_t far *)MK_FP(reqFar.seg,reqFar.ofs);
  if (*(char far *)(rec + 8) == '\0') {
    if ((((agntG_t far *)agnt->gdata)->flags & 2) == 0) {
      return result & 0xff00;
    }
    if ((((entity_t *)agnt->entity)->base).level < (&reqLevel1)[*(byte far *)(rec + 9)]) {
      return (uint)(&reqLevel1 + *(byte far *)(rec + 9)) & 0xff00;
    }
  }
  else {
    retHi = (byte)(result >> 8);
    if (*(char far *)(rec + 8) == '\x01') {
      if ((((agntG_t far *)agnt->gdata)->flags & 1) == 0) {
        return (uint)retHi << 8;
      }
      if ((((entity_t *)agnt->entity)->base).level < (&reqLevel2)[*(byte far *)(rec + 9)]) {
        return (uint)(&reqLevel2 + *(byte far *)(rec + 9)) & 0xff00;
      }
    }
    else if ((*(char far *)(rec + 8) == '\x02') && ((((agntG_t far *)agnt->gdata)->flags & 0x800) == 0))
    {
      return (uint)retHi << 8;
    }
  }
  if ((Agnts[agntIndex].gdata->flags & *(uint far *)(rec + 0x15)) == 0) {
    if ((Agnts[agntIndex].gdata->flags2 & *(uint far *)(rec + 0x19)) == 0) {
      if ((Agnts[agntIndex].gdata->flags3 & *(uint far *)(rec + 0x1d)) == 0) {
        if (((uint)Agnts[agntIndex].flags & *(uint far *)(rec + 0xf)) == 0) {
          flagsMask = (uint)*(byte far *)(rec + 0x13);
          if ((*(uint far *)((uint8_t far *)Agnts[agntIndex].entity + 0x14) & flagsMask) == 0) {
            if ((*(int far *)(rec + 0x17) != 0) &&
               (mask = *(uint far *)(rec + 0x17),
               (Agnts[agntIndex].gdata->flags & mask) == 0)) {
              return mask & 0xff00;
            }
            if ((*(int far *)(rec + 0x1b) != 0) &&
               (mask = *(uint far *)(rec + 0x1b),
               (Agnts[agntIndex].gdata->flags2 & mask) == 0)) {
              return mask & 0xff00;
            }
            if ((*(int far *)(rec + 0x1f) != 0) &&
               (mask = *(uint far *)(rec + 0x1f),
               (Agnts[agntIndex].gdata->flags3 & mask) == 0)) {
              return mask & 0xff00;
            }
            if ((*(int far *)(rec + 0x11) != 0) &&
               (mask = *(uint far *)(rec + 0x11), ((uint)Agnts[agntIndex].flags & mask) == 0)) {
              return mask & 0xff00;
            }
            if ((*(char far *)(rec + 0x14) == '\0') ||
               (maskByte = (uint)*(byte far *)(rec + 0x14),
               (*(uint far *)((uint8_t far *)Agnts[agntIndex].entity + 0x14) & maskByte) != 0)) {
              retHi = (byte)(maskByte >> 8);
              if ((*(char far *)(rec + 0xc) == '\0') || (Agnts[agntIndex].animVariant == '\0')) {
                entityLevel = *(uint8_t far *)((uint8_t far *)Agnts[agntIndex].entity + 0xf);
                packed = CONCAT11(retHi,entityLevel);
                if (entityLevel < *(byte far *)(rec + 0xe)) {
                  if ((*(byte far *)(rec + 0xd) < 100) &&
                     (roll = randBelow(100,0), *(byte far *)(rec + 0xd) <= (byte)roll)) {
                    return roll & 0xff00;
                  }
                  result = CONCAT11((char)(packed >> 8),1);
                }
                else {
                  result = (uint)retHi << 8;
                }
              }
              else {
                result = (uint)retHi << 8;
              }
            }
            else {
              result = 0;
            }
          }
          else {
            result = 0;
          }
        }
        else {
          result = *(uint far *)(rec + 0xf) & 0xff00;
        }
      }
      else {
        result = *(uint far *)(rec + 0x1d) & 0xff00;
      }
    }
    else {
      result = *(uint far *)(rec + 0x19) & 0xff00;
    }
  }
  else {
    result = *(uint far *)(rec + 0x15) & 0xff00;
  }
  return result;
}



/* 5ded:079d */

/* [R4] calls ovr_randBelow */

int __cdecl16far ovc27_levelRoll(byte level,byte threshold)

{
  uint16_t axHi;          /* the high byte the image holds in AX at entry */
  byte ahByte;              /* the caller's AH, kept for the two returns */
  int result;               /* the value every return path produces */
  uint16_t randVal;
  
  ahByte = (byte)((uint)axHi >> 8);
  if (level < threshold) {
    result = (uint)ahByte << 8;
  }
  else if (level == threshold) {
    randVal = randBelow(8,0);
    if ((randVal & 0xff) == 0) {
      result = 1;
    }
    else {
      result = 0;
    }
  }
  else {
    result = CONCAT11(ahByte,1);
  }
  return result;
}



/* 5ded:07d0 */

/* [R7] body shape: compute */

uint __cdecl16far ovc27_compute2(agnt_t far *agnt,int param,uint16_t arg3,uint16_t arg4)

{
  uint rollResult;
  uint slotOfs;
  uint result;
  uint16_t firstRoll;
  byte mode;
  byte threshold;
  
  mode = (byte)param;
  if ((((agntG_t far *)agnt->gdata)->flags & 2) == 0) {
    if ((((agntG_t far *)agnt->gdata)->flags & 1) == 0) {
      if (((((((agntG_t far *)agnt->gdata)->flags & 0x800) != 0) &&
           (rollResult = ovc27_rollAgainstStat(agnt,mode,5,0), (char)rollResult != '\0')) &&
          (slotOfs = param * 0x34, (Agnts[param].flags & 0x7e0) == 0)) &&
         ((slotOfs = param * 0x34,
          (Agnts[param].gdata->flags3 & 0x80) == 0 &&
          (slotOfs = param * 0x34,
          (Agnts[param].gdata->flags & 4) != 0)))) {
        return CONCAT11((char)(slotOfs >> 8),1);
      }
      result = slotOfs & 0xff00;
    }
    else {
      firstRoll = ovc27_rollAgainstLevel((agnt_t far *)CONCAT22(param,agnt),0x900108,param);
      if ((char)firstRoll == '\0') {
        result = ovc27_rollAgainstLevel((agnt_t far *)CONCAT22(param,agnt),0x90014a,param);
        if ((char)result == '\0') {
          return result & 0xff00;
        }
        threshold = 10;
      }
      else {
        threshold = 4;
      }
      result = ovc27_levelRoll((((entity_t *)agnt->entity)->base).level,threshold);
      if ((result & 0xff) == 0) {
        result = 0;
      }
      else {
        result = ovc27_rollAgainstStat(agnt,mode,2,0);
        if ((result & 0xff) == 0) {
          result = 0;
        }
        else {
          result = 1;
        }
      }
    }
  }
  else {
    result = ovc27_levelRoll((((entity_t *)agnt->entity)->base).level,1);
    if ((result & 0xff) == 0) {
      result = 0;
    }
    else {
      if (((Agnts[param].gdata->flags2 & 0x10) == 0) ||
         (2 < (((entity_t *)agnt->entity)->base).level)) {
        result = ovc27_rollAgainstStat(agnt,mode,1,0);
        if ((result & 0xff) == 0) {
          result = 0;
        }
        else {
          result = 1;
        }
      }
      else {
        result = param * 0x34 & 0xff00;
      }
    }
  }
  return result;
}



/* 5ded:0960 */

/* WARNING: Variable defined which should be unmapped: indexMap */
/* [R4] calls ovr_randBelow */

uint __cdecl16far ovc27_pickRandomTarget(agnt_t far *agnt)

{
  uint axHi;              /* the high byte the image holds in AX at entry */
  uint result;
  uint16_t rollResult;
  uint16_t pick;
  uint8_t indexMap;
  byte mapIdx;
  byte count;
  
  if (((agnt_t far *)agnt)->target == 0xff) {
    result = axHi & 0xff00;
  }
  else {
    _fmemset(MK_FP(_SS, &indexMap), 0, 0xf);
    count = 0;
    for (mapIdx = 0; mapIdx < 0xf; mapIdx = mapIdx + 1) {
      rollResult = ovc27_rollAgainstLevel
                        (agnt,CONCAT22(0x90,(uint)mapIdx * 0x21),(uint)((agnt_t far *)agnt)->target)
      ;
      if ((char)rollResult != '\0') {
        (&indexMap)[count] = mapIdx + 1;
        count = count + 1;
      }
    }
    if (count == 0) {
      result = 0;
    }
    else {
      pick = randBelow((uint)count,0);
      result = CONCAT11((char)((uint)(&indexMap + (pick & 0xff)) >> 8),(&indexMap)[pick & 0xff]);
    }
  }
  return result;
}



/* 5ded:0a05 */

/* Formats the "%s casts a %s spell %s %s." notice. */

uint __cdecl16far ovc27_spellNotice(int agntIndex)

{
  byte compute9Res;        /* agnt_compute9(agnt,0)'s result */
  byte agntOfsHi;          /* the high byte of the agnt pointer, returned << 8 */
  uint16_t randRes;         /* randBelow(2,0)'s result */
  uint16_t textWidth;       /* 0x90, the notification width */
  uint16_t panRes;          /* ovr_audio_panFromX's result */
  uint16_t destXVal;        /* the destination x the spell frame puts the agent at */
  uint spellRes;            /* ovc27_pickRandomTarget's result, the spell chosen */
  uint panRes2;             /* ovr_audio_panFromX's result for the cast sound */
  uint retVal;              /* the value every return path produces */
  int spellOfs;             /* spell * 0x21, an index into the spell table */
  int framesSeg;            /* sprEntry[1] */
  int recOfs;               /* the frame record's offset, *sprEntry */
  uint8_t *builtName;        /* ovr_ovc15_copyTextCapitalized: the assembled caster/target text */
  char *msg;
  agntG_t far *paVar9;
  int *sprEntry;            /* &frames[frameIndex] */
  uint16_t segA;            /* SEG_OF(Agnts), juggled through the condition */
  uint16_t framesHi;        /* the high word of agnt->frames */
  uint16_t segB;            /* the same segment value, second copy */
  uint16_t gdataSeg;        /* agnt->gdata's segment */
  long lVar13;
  static char text[64];   /* DGROUP-backed formatting buffer */
  byte variant;
  int framesLongDead;       /* frames as a 32-bit word: stored, never read */
  int sprEntryLongDead;     /* {framesSeg, recOfs}: stored, never read */
  uint16_t segTmp;          /* SEG_OF(Agnts) staging, written and re-read in place */
  agnt_t far *agnt;
  uint16_t agntSeg;
  
  agnt = (agnt_t far *)&Agnts[agntIndex].x;
  agntSeg = SEG_OF(Agnts);
  agntOfsHi = (byte)((uint)agnt >> 8);
  if ((((agntG_t far *)agnt->gdata)->flags & 0x803) == 0) {
    return (uint)agntOfsHi << 8;
  }
  if (agnt->animFrame == 0xff) {
    segTmp = SEG_OF(Agnts);
    segA = segTmp;
    segTmp = SEG_OF(Agnts);
    segB = segA;
    if (((((((agntG_t far *)agnt->gdata)->flags & 0x1000) != 0) &&
         (segB = segTmp, (Agnts[agnt->target].gdata->flags2 & 0x10) == 0))
        && ((segTmp = segA, (Agnts[agnt->target].gdata->flags2 & 8) == 0
            || (compute9Res = agnt_compute9(agnt,0), segB = segTmp, '\0' < (char)compute9Res)))) &&
       (randRes = randBelow(2,0), segB = segTmp, (randRes & 0xff) == 0)) {
      return 0;
    }
    segTmp = segB;
    spellRes = ovc27_pickRandomTarget((agnt_t far *)MK_FP(agntSeg,agnt));
    variant = (byte)spellRes;
    retVal = spellRes & 0xff;
    if (retVal == 0) {
      agnt_resetRecord(agnt);
      retVal = retVal & 0xff00;
    }
    else {
      spellOfs = (spellRes & 0xff) * 0x21;
      spellOfs = (spellRes & 0xff) * 0x21;
      textWidth = 0x90;
      gdataSeg = (uint16_t)((ulong)agnt->gdata >> 0x10);
      paVar9 = (agntG_t far *)agnt->gdata;
                    /* WARNING: Load size is inaccurate */
      builtName = ovc15_copyTextCapitalized(paVar9->name,*(uint16_t *)((int)&paVar9->name + 2),
                          *(uint16_t *)(spellOfs + -0x21),*(uint16_t *)(spellOfs + -0x1f),
                          *(uint16_t *)(spellOfs + -0x1d),*(uint16_t *)(spellOfs + -0x1b),
                          far_ofs_u32(Agnts[agnt->target].gdata->name),(uint16_t)SEG_OF(Agnts[agnt->target].gdata->name));
      msg = stsprintf(text,(char *)CONCAT22(0x5ba4,_SS),
                          (char *)CONCAT22(builtName,(char *)0x26510),textWidth);
      uiNotify(msg,textWidth,0);
      agnt->variant = variant;
      if (*(char *)((uint)variant * 0x21 + -0x17) == '9') {
        panRes2 = audio_panFromX(agnt,0);
        lVar13 = (ulong)panRes2 << 0x10;
        randRes = randBelow(2,0);
        play_sfxU((char)randRes + 0x39,(int)lVar13,(uint16_t)((ulong)lVar13 >> 0x10),0,0);
      }
      else {
        panRes = audio_panFromX(agnt,0);
        play_sfxU(*(byte *)((uint)variant * 0x21 + -0x17),0,panRes,0,0);
      }
      if (*(char *)((uint)variant * 0x21 + -0x16) == '\0') {
        agnt->animFrame = 0xf5;
        retVal = 1;
      }
      else {
        framesHi = *(uint16_t *)((int)&agnt->frames + 2);
        framesLongDead = CONCAT22(framesHi,*(int *)&agnt->frames);
        sprEntry = (int *)(*(int *)&agnt->frames + (uint)agnt->frameIndex * 4);
        framesSeg = sprEntry[1];
        recOfs = *sprEntry;
        sprEntryLongDead = CONCAT22(framesSeg,recOfs);
        if (recOfs == 0 && framesSeg == 0) {
                    /* WARNING: Subroutine does not return */
          stExit(0x42);
        }
        agnt->animFrame = 0x0;
        *(char *)&agnt->destY = *(char *)(recOfs + 0x15) + (char)agnt->screenY;
        if (agnt->level == 0x0) {
          destXVal = *(int *)(recOfs + 0x13) + agnt->screenX;
          agnt->destX = destXVal;
        }
        else {
          destXVal = agnt->screenX - *(int *)(recOfs + 0x13);
          agnt->destX = destXVal;
        }
        *(uint8_t *)((int)&agnt->destY + 1) = agnt->level;
        retVal = CONCAT11((char)(destXVal >> 8),1);
      }
    }
    return retVal;
  }
  return (uint)agntOfsHi << 8;
}



/* 5ded:0cc2 */

/* [R4] calls ovr_blitGfxRect */

void __cdecl16far ovc27_drawAimSprite(int agntIndex,brect_t *rect,uint16_t type)

{
  uint16_t framesSeg;
  uint16_t spriteLo;
  agnt_t far *agnt;
  uint xPos;
  int framesOfs;
  uint8_t far *frames;
  far_t stateEntry;
  uint8_t far *state;
  int aimX;
  stg_tmp_t *stash;
  uint16_t spriteSeg;
  uint16_t *spritePtr;
  far_t gfx;
  far_t gfx_00;
  
  agnt = (agnt_t far *)&Agnts[agntIndex].x;
  if (((agnt->combatState == 0x0) && (agnt->target != 0xff)) && (agnt->animFrame != 0xff)) {
    framesSeg = *(uint16_t *)((int)&agnt->frames + 2);
    framesOfs = *(int *)&agnt->frames;
    frames = (uint8_t far *)MK_FP(framesSeg,(uint16_t)framesOfs);
    if (agnt->animVariant == 0x0) {
      stateEntry = *(far_t far *)(frames + 0xc);
    }
    else {
      stateEntry = *(far_t far *)(frames + 0x10);
    }
    state = (uint8_t far *)MK_FP(stateEntry.seg,stateEntry.ofs);
    if (agnt->level == 0x0) {
      xPos = agnt->screenX + *(int far *)(state + 0x13);
      if ((uint)Agnts[agnt->target].screenX <= xPos) {
        agnt->animFrame = 0xff;
        agnt->variant = 0x0;
        return;
      }
    }
    else {
      xPos = agnt->screenX - *(int far *)(state + 0x13);
      if (xPos <= (uint)Agnts[agnt->target].screenX) {
        agnt->animFrame = 0xff;
        agnt->variant = 0x0;
        return;
      }
    }
    spritePtr = (uint16_t *)(*(int *)&Agnts[agnt->target].frames + (uint)Agnts[agnt->target].frameIndex * 4);
    spriteLo = spritePtr[1];
    spriteSeg = *spritePtr;
    if (((int)Agnts[agnt->target].screenY != 0) || ((int)Agnts[agnt->target].screenX != 0)) {
      if (agnt->variant == 0x1) {
        if (agnt->animFrame < 0xfc) {
          ovc27_intelAttackingNotice
                    (xPos,*(int far *)(state + 0x15) + agnt->screenY,(int)Agnts[agnt->target].screenX,
                     (int)Agnts[agnt->target].screenY - (*(int *)(spriteSeg + 0xd) >> 1),
                     (int *)CONCAT22(type,rect));
        }
        xPos = agnt->animFrame & 3;
        gfx.seg = ((uint16_t *)&boltSpritesSeg)[xPos * 2];
        gfx.ofs = ((uint16_t *)&boltSpritesOfs)[xPos * 2];
        blitGfxRect(gfx,(int16_t)Agnts[agnt->target].screenX,(int)Agnts[agnt->target].screenY - (*(int *)(spriteSeg + 0xd) >> 1),rect,(uint8_t)type,true,0,0,0,0,0,0);
      }
      else {
        if (xPos < (uint)Agnts[agnt->target].screenX) {
          *(undefined1 *)&agnt->flags32 = 0;
          aimX = (int)Agnts[agnt->target].screenX + -8;
        }
        else {
          *(undefined1 *)&agnt->flags32 = 1;
          aimX = (int)Agnts[agnt->target].screenX + 8;
        }
        if (agnt->animFrame < 0xfb) {
          ovc27_drawDitherLine(xPos,*(int far *)(state + 0x15) + agnt->screenY,aimX,
                              (int)Agnts[agnt->target].screenY + -6,(brect_t *)CONCAT22(type,rect),
                              agnt->animFrame << 1);
        }
        if (0xf8 < agnt->animFrame) {
          stash = stash_copyPalette((stg_tmp_t *)*(uint16_t far *)((uint8_t far *)MK_FP(SprProjectiles.seg, SprProjectiles.ofs) +  0x8c),0,0);
          gfx_00.seg = spriteSeg;
          gfx_00.ofs = (uint16_t)(stash->cmap + 6);
          blitGfxRect(gfx_00,(int16_t)Agnts[agnt->target].screenX,(int16_t)Agnts[agnt->target].screenY,rect,(uint8_t)type,true,CONCAT11((char)((uint)stash >> 8),(char)agnt->flags32),0,0,0,0,0);
        }
      }
      agnt->animFrame = agnt->animFrame + 0x1;
      agnt->health = 0x2;
      if (agnt->animFrame == 0xff) {
        ovc41_resolveSpecialAttack((agnt_t far *)MK_FP(SEG_OF(Agnts),agnt),(uint)agnt->target);
        agnt->variant = 0x0;
        agnt->health = 0x0;
      }
    }
  }
  else {
    agnt->animFrame = 0xff;
    agnt->variant = 0x0;
  }
  return;
}



/* 5ded:0fd2 */

/* Notifies "%s takes half damage from spells." for the qualifying types and levels. */

uint __cdecl16far ovc27_spellHalfDamage(agnt_t far *agnt)

{
  uint axIn;                /* AX at entry, only its high byte survives */
  uint8_t *stashPtr;
  uint result;
  uint16_t dxVal;           /* DX at entry, passed through to the helpers */
  char *agntSegWord;
  char *statusText;
  char *notifyPtr;
  uint16_t blitSeg;
  uint8_t text;
  static char msg[64];   /* DGROUP-backed formatting buffer */
  
  agntSegWord = (char *)((ulong)agnt >> 0x10);
  if (((((agntG_t far *)agnt->gdata)->shortName[3] == '\x04') &&
      (0xf < (((entity_t *)agnt->entity)->base).level)) ||
     ((((agntG_t far *)agnt->gdata)->shortName[3] == '\x06' &&
      (8 < (((entity_t *)agnt->entity)->base).level)))) {
    blitSeg = GSavedBlitSeg;
    statusText = agnt_statusText(agnt,(char *)CONCAT22(&text,agntSegWord),0);
    stashPtr = ovc15_copyTextCapitalized(statusText,dxVal,blitSeg,0,0,0,0,0);
    notifyPtr = stsprintf(msg,(char *)CONCAT22(0x5bbf,_SS),
                           (char *)CONCAT22(stashPtr,(char *)0x26510),dxVal);
    uiNotify(notifyPtr,dxVal,0);
    result = CONCAT11((char)((uint)notifyPtr >> 8),1);
  }
  else {
    result = axIn & 0xff00;
  }
  return result;
}



/* 5ded:105e */

/* Notifies "%s takes half damage from dragon breath." for the qualifying types. */

uint __cdecl16far ovc27_breathHalfDamage(agnt_t far *agnt)

{
  uint axIn;                /* AX at entry, only its high byte survives */
  char *statusPtr;          /* ovr_agnt_statusText's result */
  char *msgPtr;             /* ovr_stsprintf's result, handed to uiNotify */
  uint8_t *stashPtr;        /* ovr_ovc15_copyTextCapitalized's buffer */
  uint result;               /* the value every return path produces */
  uint16_t dxVal;           /* DX at entry, passed through to the helpers */
  char *textSeg;            /* the segment of the local text buffer */
  uint16_t blitSeg;         /* GSavedBlitSeg */
  uint8_t text;
  static char msg[64];   /* DGROUP-backed formatting buffer */
  
  if (((((agntG_t far *)agnt->gdata)->shortName[3] == '\x05') &&
      (0xd < (((entity_t *)agnt->entity)->base).level)) ||
     ((((agntG_t far *)agnt->gdata)->shortName[3] == '\x06' &&
      (0xe < (((entity_t *)agnt->entity)->base).level)))) {
    blitSeg = GSavedBlitSeg;
    statusPtr = agnt_statusText(agnt,(char *)CONCAT22(&text,textSeg),0);
    stashPtr = ovc15_copyTextCapitalized(statusPtr,dxVal,blitSeg,0,0,0,0,0);
    msgPtr = stsprintf(msg,(char *)CONCAT22(0x5be1,_SS),
                           (char *)CONCAT22(stashPtr,(char *)0x26510),dxVal);
    uiNotify(msgPtr,dxVal,0);
    result = CONCAT11((char)((uint)msgPtr >> 8),1);
  }
  else {
    result = axIn & 0xff00;
  }
  return result;
}



/* 5ded:10ea */

/* Damage/charm message dispatcher.  346 instructions, 30 overlay calls + 6 near, matching the census.
   Every overlay pair is named from same-module co-residency evidence (scripts/resolve_overlay_calls.py)
   and validated against its pushed-word count; the static selector map would have named 0x140,0x2f
   `stop_audio` (void) against 3 pushed words, while the module's own code says `play_sfxU`.

   Keyed on the acting agent's `variant` (+0x2e):
     1     -> parrot/breath halving: either `strength` or `rollDice(level,6)`, halved again when the
              victim's gdata flags3 bit 0 is set, then either the "%s takes half damage from lightning."
              notice, or the paralysis notice plus `state = 0xb`.
     2     -> `rollDice(level/5*2+1, 6) + that`, halved by `spellHalfDamage`, paralysis notice.
     0xa   -> charm: when `randBelow(3)` is zero the source charms the victim ("%s is charmed by %s.",
              flag 0x20, faction copied, play_sfxU), otherwise "%s fails to charm %s." with flag 0x400.
     3, 5  -> the charmed notice again, gated on flag 0x20.
     other -> the image tail-jumps to 5ded:14a8 (ovc27_textTakesHalfDamage4), which has no recovered
              body yet, so that arm is left as a gap.
*/
void __cdecl16far ovc27_textTakesHalfDamage3(agnt_t far *agnt,uint16_t agntIndex,uint16_t arg3,uint16_t arg4)

{
  agnt_t far *victim;
  char far *name;
  char far *name2;
  char far *msg;
  uint16_t halves;
  uint16_t i;
  uint16_t budget;
  int16_t prev;
  char bufBig[0x50];
  char bufMid[0x50];
  char bufMsg[0x50];

  (void)arg3;
  (void)arg4;
  victim = &Agnts[agntIndex];

  if (agnt->variant == 1) {
    if ((agnt->gdata->flags3 & 1) != 0) {
      halves = agnt->strength;
      if (ovc27_breathHalfDamage(victim) != 0) {
        halves = (uint16_t)(halves >> 1);
      }
    }
    else {
      halves = (uint16_t)manage_rollDice(agnt->entity->base.level,6);
      if (ovc27_spellHalfDamage(victim) != 0) {
        halves = (uint16_t)(halves >> 1);
      }
    }
    if ((victim->gdata->flags3 & 1) != 0) {
      halves = (uint16_t)(halves >> 1);
      name = agnt_statusText(victim,bufMid,GSavedBlitSeg);
      name2 = ovc15_copyTextCapitalized(name);
      msg = stsprintf(bufMsg,(char *)(dgroupStrings_5B07 + 0x103),name2);
      uiNotify(msg,0);
      return;
    }
    if (ovc27_rollToHitEntity(*(uint32_t far *)&victim,3) != 0) {
      halves = (uint16_t)(halves >> 1);
    }
    ovc41_textParalyzed(agnt,victim,halves,0);
    victim->state = 0xb;
    return;
  }

  if (agnt->variant == 2) {
    i = (uint16_t)((agnt->entity->base.level / 5) * 2 + 1);
    halves = (uint16_t)((uint16_t)manage_rollDice(i,6) + i);
    if (ovc27_spellHalfDamage(victim) != 0) {
      halves = (uint16_t)(halves >> 1);
    }
    ovc41_textParalyzed(agnt,victim,halves,0);
    victim->state = 0xb;
    return;
  }

  if (agnt->variant == 0xa) {
    if ((victim->flags & 0x420) != 0) {
      return;
    }
    if ((uint16_t)randBelow(3) == 0) {
      if (ovc27_rollToHitEntity(*(uint32_t far *)&victim,3) != 0) {
        goto charmFails;
      }
      name = agnt_statusText(agnt,bufBig,GSavedBlitSeg);
      name2 = agnt_statusText(victim,bufMid,GSavedBlitSeg);
      msg = stsprintf(bufMsg,(char *)(dgroupStrings_5B07 + 0x128),ovc15_copyTextCapitalized(name2),name);
      uiNotify(msg,0);
      OVC41_6a8f_01e7_entry(victim);
      victim->faction = agnt->faction;
      victim->flags = (uint16_t)(victim->flags | 0x20);
      play_sfxU(0x1b,0,audio_panFromX(victim));
      return;
    }
  charmFails:
    name = agnt_statusText(victim,bufBig,GSavedBlitSeg);
    name2 = agnt_statusText(agnt,bufMid,GSavedBlitSeg);
    msg = stsprintf(bufMsg,(char *)(dgroupStrings_5B07 + 0x13D),ovc15_copyTextCapitalized(name2),name);
    uiNotify(msg,0);
    victim->flags = (uint16_t)(victim->flags | 0x400);
    return;
  }

  if (agnt->variant == 3 || agnt->variant == 5) {
    if ((victim->flags & 0x20) != 0) {
      return;
    }
    if (ovc27_rollToHitEntity(*(uint32_t far *)&victim,3) != 0) {
      return;
    }
    name = agnt_statusText(agnt,bufBig,GSavedBlitSeg);
    name2 = agnt_statusText(victim,bufMid,GSavedBlitSeg);
    msg = stsprintf(bufMsg,(char *)(dgroupStrings_5B07 + 0x128),ovc15_copyTextCapitalized(name2),name);
    uiNotify(msg,0);
    victim->faction = agnt->faction;
    OVC41_6a8f_01e7_entry(victim);
    victim->flags = (uint16_t)(victim->flags | 0x20);
    play_sfxU(0x1b,0,audio_panFromX(victim));
    return;
  }

  /* The chain continues in THIS frame.  The block at 5ded:14a8..1be7 has no prologue, reads these
     same locals ([bp-8]/[bp-0xa] = victim and the three buffers) and exits through the shared
     epilogue, so it is a continuation of this function rather than a separate one. */
  if (agnt->variant == 4) {
    play_sfxU(0x4c,0,audio_panFromX(victim));
    if ((victim->gdata->flags3 & 0x20) != 0) {
      name = agnt_statusText(victim,bufMid,GSavedBlitSeg);
      msg = stsprintf(bufMsg,(char *)(dgroupStrings_5B07 + 0x153),ovc15_copyTextCapitalized(name));
      uiNotify(msg,0);
      return;
    }
    /* GAP: `lcall 0x1c8,0x48` with one pushed word (6) sits here; no same-module vote names it. */
    halves = (uint16_t)((uint16_t)manage_rollDice(agnt->entity->base.level,6) + 1);
    if (ovc27_rollToHitEntity(*(uint32_t far *)&victim,3) != 0) {
      halves = (uint16_t)(halves >> 1);
    }
    if (ovc27_spellHalfDamage(victim) != 0) {
      halves = (uint16_t)(halves >> 1);
    }
    if ((victim->gdata->flags2 & 0x200) != 0) {
      name = agnt_statusText(victim,bufMid,GSavedBlitSeg);
      msg = stsprintf(bufMsg,(char *)(dgroupStrings_5B07 + 0x169),ovc15_copyTextCapitalized(name));
      uiNotify(msg,0);
      halves = (uint16_t)(halves >> 1);
    }
    ovc41_textParalyzed(agnt,victim,halves,0);
    victim->state = 0xa;
    return;
  }

  if (agnt->variant == 6) {
    if (victim->animVariant != 0) {
      return;
    }
    if ((victim->flags & 0x40) != 0) {
      return;
    }
    if (ovc27_rollToHitEntity(*(uint32_t far *)&victim,3) != 0) {
      return;
    }
    name = agnt_statusText(agnt,bufBig,GSavedBlitSeg);
    name2 = agnt_statusText(victim,bufMid,GSavedBlitSeg);
    msg = stsprintf(bufMsg,(char *)(dgroupStrings_5B07 + 0x189),ovc15_copyTextCapitalized(name2),name);
    uiNotify(msg,0);
    OVC41_6a8f_01e7_entry(victim);
    victim->flags = (uint16_t)(victim->flags | 0x40);
    victim->state = 0x10;
    play_sfxU(0x1b,0,audio_panFromX(victim));
    return;
  }

  if (agnt->variant == 7) {
    if (victim->animVariant != 0) {
      return;
    }
    if ((victim->flags & 0x80) != 0) {
      return;
    }
    if (agnt->entity->base.level >= 5) {
      return;
    }
    name = agnt_statusText(agnt,bufBig,GSavedBlitSeg);
    name2 = agnt_statusText(victim,bufMid,GSavedBlitSeg);
    msg = stsprintf(bufMsg,(char *)(dgroupStrings_5B07 + 0x19B),ovc15_copyTextCapitalized(name2),name);
    uiNotify(msg,0);
    OVC41_6a8f_01e7_entry(victim);
    victim->flags = (uint16_t)(victim->flags | 0x80);
    play_sfxU(0x1b,0,audio_panFromX(victim));
    victim->state = 0xc;
    return;
  }

  if (agnt->variant == 8) {
    if (victim->animVariant != 0) {
      return;
    }
    if ((victim->flags & 0x100) != 0) {
      return;
    }
    name = agnt_statusText(agnt,bufBig,GSavedBlitSeg);
    name2 = agnt_statusText(victim,bufMid,GSavedBlitSeg);
    msg = stsprintf(bufMsg,(char *)(dgroupStrings_5B07 + 0x1B5),ovc15_copyTextCapitalized(name2),name);
    uiNotify(msg,0);
    /* the image copies agnt byte +0x32 into victim byte +0x33 (the high half of flags32) */
    ((uint8_t far *)victim)[0x33] = ((uint8_t far *)agnt)[0x32];
    victim->state = 0x050d;
    victim->flags = (uint16_t)(victim->flags | 0x100);
    play_sfxU(0x1b,0,audio_panFromX(victim));
    return;
  }

  if (agnt->variant == 9) {
    if ((victim->flags & 0x40) != 0) {
      return;
    }
    if (ovc27_rollToHitEntity(*(uint32_t far *)&victim,3) != 0) {
      return;
    }
    name = agnt_statusText(agnt,bufBig,GSavedBlitSeg);
    name2 = agnt_statusText(victim,bufMid,GSavedBlitSeg);
    msg = stsprintf(bufMsg,(char *)(dgroupStrings_5B07 + 0x189),ovc15_copyTextCapitalized(name2),name);
    uiNotify(msg,0);
    OVC41_6a8f_01e7_entry(victim);
    victim->flags = (uint16_t)(victim->flags | 0x40);
    victim->state = 0x10;
    play_sfxU(0x1b,0,audio_panFromX(victim));
    return;
  }

  if (agnt->variant == 0xb) {
    if (ovc27_rollToHitEntity(*(uint32_t far *)&victim,3) != 0) {
      return;
    }
    halves = victim->strength;
    ovc41_textParalyzed(agnt,victim,halves,0);
    victim->state = 0xb;
    return;
  }

  if (agnt->variant == 0xc) {
    if (agnt->entity->base.level >= 8) {
      return;
    }
    if (ovc27_rollToHitEntity(*(uint32_t far *)&victim,3) != 0) {
      return;
    }
    halves = victim->strength;
    ovc41_textParalyzed(agnt,victim,halves,0);
    victim->state = 0xb;
    return;
  }

  if (agnt->variant == 0xd) {
    if (ovc27_rollToHitEntity(*(uint32_t far *)&victim,3) != 0) {
      return;
    }
    halves = victim->strength;
    ovc41_textParalyzed(agnt,victim,halves,0);
    victim->state = 0xb;
    return;
  }

  if (agnt->variant == 0xe) {
    if (victim->animVariant != 0) {
      return;
    }
    if (ovc27_rollToHitEntity(*(uint32_t far *)&victim,3) != 0) {
      return;
    }
    OVC41_6a8f_01e7_entry(victim);
    victim->flags = (uint16_t)(victim->flags | 0x800);
    play_sfxU(0x1b,0,audio_panFromX(victim));
    return;
  }

  if (agnt->variant == 0xf) {
    budget = 0x1e;
    prev = 0;
    for (;;) {
      if ((victim->flags & 0x20) == 0) {
        if (ovc27_rollToHitEntity(*(uint32_t far *)&victim,3) == 0) {
          name = agnt_statusText(agnt,bufBig,GSavedBlitSeg);
          name2 = agnt_statusText(victim,bufMid,GSavedBlitSeg);
          msg = stsprintf(bufMsg,(char *)(dgroupStrings_5B07 + 0x128),ovc15_copyTextCapitalized(name2),name);
          uiNotify(msg,0);
          OVC41_6a8f_01e7_entry(victim);
          victim->faction = agnt->faction;
          victim->flags = (uint16_t)(victim->flags | 0x20);
          play_sfxU(0x1b,0,audio_panFromX(victim));
        }
      }
      do {
        victim = ovc27_findMatchingAgent(agnt,0xe,(byte)budget,&prev);
      } while (victim != (agnt_t far *)0 && prev == (int16_t)agntIndex);
      if (victim != (agnt_t far *)0) {
        budget = (uint16_t)(budget - victim->entity->base.level);
      }
      if (victim == (agnt_t far *)0) {
        return;
      }
      if (budget == 0) {
        return;
      }
    }
  }
}


/* 5ded:1beb */

/* [R6] touches AgntCount */

agnt_t far * __cdecl16far ovc27_findMatchingAgent(agnt_t far *agnt,byte recIndex,byte maxLevel,int far *cursor)

{
  int foundIdx;
  uint32_t recPtr;
  uint16_t roll;
  
  while( true ) {
    if ((int)(uint)AgntCount <= *cursor) {
      return (agnt_t far *)0;
    }
    recPtr = *(uint32_t *)(*cursor * 0x34 + 0x17);
    if (((*(byte *)((int)recPtr + 0xf) <= maxLevel) &&
        (*(uint8_t *)*(uint32_t *)(*cursor * 0x34 + 0x1d) != ((agnt_t far *)agnt)->faction)) &&
       (roll = ovc27_rollAgainstLevel(agnt,CONCAT22(0x90,(uint)recIndex * 0x21),*cursor),
       (char)roll != '\0')) break;
    *cursor = *cursor + 1;
  }
  foundIdx = *cursor;
  *cursor = *cursor + 1;
  return (agnt_t far *)MK_FP(SEG_OF(Agnts),foundIdx * 0x34);
}



/* 5ded:1c94 */
int __cdecl16far ovc27_rollToHitEntity(uint32_t agnt,byte column)

{
  /* Re-derived.  `ability` is read through the agent record; the ramp index comes from
     the leader sheet (0xff normalises to 0, and a negative ?sheet value < 4 halves the
     ability).  RampTables[rampIdx] is a far table row of 6-byte strides, walked until
     its first byte is 0xff or not less than ability; the column+1 byte of that row is
     the target number.  Column 3 subtracts the ability modifier.  The return arithmetic
     is left exactly as the export has it. */
  uint32_t sheetRef;
  char abilityMod;
  uint16_t roll;
  int agntOfs;
  byte ability;
  byte rampIdx;
  byte toHit;
  byte *rampRow;
  int result;

  agntOfs = (int)agnt;
  ability = *(byte *)((int)*(uint32_t *)(agntOfs + 0x17) + 0xf);
  rampIdx = *(byte *)((int)*(uint32_t *)(agntOfs + 0x1d) + 0x46);
  if ((rampIdx == 0xff) &&
     (rampIdx = 0, *(byte *)((int)*(uint32_t *)(agntOfs + 0x1d) + 0x53) < 4)) {
    ability = ability >> 1;
  }
  rampRow = (byte *)CONCAT22(*(uint16_t near *)((int)&RampTables[0].seg + (uint)rampIdx * 4),
                             (byte *)((far_t far *)RampTables + rampIdx)->ofs);
  while ((*rampRow != 0xff && (*rampRow < ability))) {
    rampRow = (byte *)CONCAT22((*(uint16_t *)((uint8_t *)&(rampRow) + 2)),
                               (byte *)rampRow + 6);
  }
  toHit = ((byte *)rampRow)[column + 1];
  if ((column == 3) && (*(char *)((int)*(uint32_t *)(agntOfs + 0x17) + 0x1a) != -1)) {
    sheetRef = *(uint32_t *)((uint)*(byte *)((int)*(uint32_t *)(agntOfs + 0x17) + 0x1a)
                             << 2);
    abilityMod = manage_abilityModifier(*(byte *)((int)sheetRef + 0x2b));
    toHit = toHit - abilityMod;
  }
  roll = randBelow(0x14,0);
  if ((int)((roll & 0xff) + 1) < (int)(char)toHit) {
    result = (uint)(byte)((char)toHit >> 7) << 8;
  }
  else {
    result = CONCAT11((char)toHit >> 7,1);
  }
  return result;
}


/* 5ded:1d8e */
int __cdecl16far ovc27_rollToHitAgent(uint32_t agnt,byte column)

{
  /* Re-derived; same shape as ovc27_rollToHitEntity but the ability and ramp index are
     read straight out of the agent record, and column 3 first stores 0x12 into the
     sheet's +0x2b byte before taking the ability modifier.  The return arithmetic is
     left exactly as the export has it. */
  uint32_t sheetRef;
  char abilityMod;
  uint16_t roll;
  int agntOfs;
  byte ability;
  byte rampIdx;
  byte toHit;
  byte *rampRow;
  int result;

  agntOfs = (int)agnt;
  ability = *(byte *)(agntOfs + 0xf);
  rampIdx = AgntGs[(uint)*(byte *)(agntOfs + 0xd)].shortName[3];
  if ((rampIdx == 0xff) &&
     (rampIdx = 0,
     *(byte near *)((int)&worldMenuLabels[0xc].seg + (uint)*(byte *)(agntOfs + 0xd) * 0x95) < 4)) {
    ability = ability >> 1;
  }
  rampRow = (byte *)CONCAT22(*(uint16_t near *)((int)&RampTables[0].seg + (uint)rampIdx * 4),
                             (byte *)((far_t far *)RampTables + rampIdx)->ofs);
  while ((*rampRow != 0xff && (*rampRow < ability))) {
    rampRow = (byte *)CONCAT22((*(uint16_t *)((uint8_t *)&(rampRow) + 2)),
                               (byte *)rampRow + 6);
  }
  toHit = ((byte *)rampRow)[column + 1];
  if ((column == 3) && (*(char *)(agntOfs + 0x1a) != -1)) {
    sheetRef = *(uint32_t *)((uint)*(byte *)(agntOfs + 0x1a) << 2);
    *(undefined1 *)((int)sheetRef + 0x2b) = 0x12;
    sheetRef = *(uint32_t *)((uint)*(byte *)(agntOfs + 0x1a) << 2);
    abilityMod = manage_abilityModifier(*(byte *)((int)sheetRef + 0x2b));
    toHit = toHit - abilityMod;
  }
  roll = randBelow(0x14,0);
  if ((int)((roll & 0xff) + 1) < (int)(char)toHit) {
    result = (uint)(byte)((char)toHit >> 7) << 8;
  }
  else {
    result = CONCAT11((char)toHit >> 7,1);
  }
  return result;
}


/* 5ded:1eb7 */

/* [R7] body shape: compute */

uint16_t __cdecl16far ovc27_compute3(uint32_t view,char frames)

{
  uint16_t segWord;
  uint16_t ofsWord;
  byte advance;
  int rampOfs;
  far_t viewFar;
  uint8_t far *viewRec;
  bool exhausted;
  byte rampIdx;
  uint total;
  
  total = 0;
  while( true ) {
    viewFar = far_from_u32(view);
    viewRec = (uint8_t far *)MK_FP(viewFar.seg,viewFar.ofs);
    if ((frames == '\0') || (*(char far *)(viewRec + 0xf) == '\0')) break;
    advance = ovc15_rollLevelHitPoints(view);
    total = total + advance;
    *(char far *)(viewRec + 0xf) = *(char far *)(viewRec + 0xf) + -1;
    frames = frames + -1;
  }
  exhausted = *(char far *)(viewRec + 0xf) == '\0';
  if (exhausted) {
    *(undefined1 far *)(viewRec + 0xf) = 1;
  }
  if (total < *(byte far *)(viewRec + 0x32)) {
    *(char far *)(viewRec + 0x32) = *(char far *)(viewRec + 0x32) - (char)total;
  }
  else {
    *(undefined1 far *)(viewRec + 0x32) = 1;
  }
  if (total < *(byte far *)(viewRec + 0x31)) {
    *(char far *)(viewRec + 0x31) = *(char far *)(viewRec + 0x31) - (char)total;
  }
  else {
    *(undefined1 far *)(viewRec + 0x31) = 1;
  }
  if (*(byte far *)(viewRec + 0x32) < *(byte far *)(viewRec + 0x31)) {
    *(undefined1 far *)(viewRec + 0x31) = *(undefined1 far *)(viewRec + 0x32);
  }
  rampIdx = AgntGs[(uint)*(byte far *)(viewRec + 0xd)].shortName[3];
  if (rampIdx == 0xff) {
    rampIdx = 0;
  }
  rampOfs = (uint)rampIdx * 0x94 + (uint)*(byte far *)(viewRec + 0xf) * 4;
  segWord = *(uint16_t *)(rampOfs + -2);
  ofsWord = *(uint16_t *)(rampOfs + -4);
  *(uint16_t far *)(viewRec + 0x12) = segWord;
  *(uint16_t far *)(viewRec + 0x10) = ofsWord;
  return CONCAT11((char)((uint)segWord >> 8),exhausted);
}



/* 5ded:1fe1 */

/* [R4] calls ovr_play_sfxU */

uint __cdecl16far
ovc27_applyDamageOrSettle(uint16_t ptrOfs,uint16_t ptrSeg,agnt_t far *agnt,uint8_t frames,uint16_t arg5,uint16_t arg6)

{
  /* Re-derived: when ovc27_compute3 says the agent is not ready, lower the strengthMax of every
     agent of the same owner to entity+0x32 and clamp strength to it, then play sfx 0x1c panned by
     audio_panFromX and return 1; otherwise hand off to ovc41_settleAgentCombat and return its
     high byte.  The dead segment half is gone. */
  uint16_t entSeg;
  int entOfs;
  uint16_t computed;
  uint result;
  uint16_t pan;
  agnt_t far *a;
  int agntIdx;

  a = (agnt_t far *)agnt;
  entSeg = *(uint16_t *)((int)&a->entity + 2);
  entOfs = *(int *)&a->entity;
  computed = ovc27_compute3(CONCAT22(entSeg,entOfs),frames);
  if ((char)computed == '\0') {
    for (agntIdx = 0; agntIdx < (int)(uint)AgntCount; agntIdx = agntIdx + 1) {
      if (Agnts[agntIdx].owner == a->owner) {
        if (*(byte *)(entOfs + 0x32) < Agnts[agntIdx].strengthMax) {
          Agnts[agntIdx].strengthMax = *(undefined1 *)(entOfs + 0x32);
        }
        if (Agnts[agntIdx].strengthMax < Agnts[agntIdx].strength) {
          Agnts[agntIdx].strength = Agnts[agntIdx].strengthMax;
        }
      }
    }
    pan = audio_panFromX(a,(char)((ulong)agnt >> 0x10));
    play_sfxU(0x1c,0,pan,(char)pan,0);
    result = 1;
  }
  else {
    result = ovc41_settleAgentCombat((agnt_t far *)CONCAT13((char)(ptrSeg >> 8),CONCAT12((char)ptrSeg,ptrOfs)),agnt,0);
    result = result & 0xff00;
  }
  return result;
}



/* 5ded:218c */

/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* duplicate name, disambiguated by address order */

void switchD_6000_3cd8__caseD_0_3(void)

{
  int bpArg;
  int siArg;
  
  *(char *)(bpArg + siArg) = *(char *)(bpArg + siArg) + '\x01';
  do {
                    /* WARNING: Do nothing block with infinite loop */
  } while( true );
}


