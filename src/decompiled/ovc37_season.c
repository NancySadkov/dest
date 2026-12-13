/*
 * ovc37_season.c - recovered from STRONG.EXE
 * memory block: OVC37_season.c
 * range: 67e7:0000 - 67e7:0c4f
 * functions: 11
 */
#include "recovered.h"


/* 67e7:0000 */

/* [R2] string "main castle" */

bool __cdecl16far season_textMainCastle(void)

{
  int leaderIdx;            /* 0 .. GLeaderCount */
  
  leaderIdx = 0;
  while( true ) {
    if ((int)(uint)GLeaderCount <= leaderIdx) {
      return true;
    }
    if (((GLeaderSheets[leaderIdx])->active != '\0') &&
       (*((char far *)GLeaderSheets[leaderIdx] + 0x3f) != '\0')) break;
    leaderIdx = leaderIdx + 1;
  }
  return false;
}



/* 67e7:004d */

/* [R2] string "halfling castle" */

uint __cdecl16far season_textHalflingCastle(uint8_t formatIndex)

{
  char_sheet_t far *sheet;
  bool isMain;
  byte extraout_AH;
  uint result;
  size_t textLen;           /* strlen of the season's text */
  char *capText;
  undefined1 extraout_AH_00;
  undefined1 extraout_AH_01;
  undefined1 retHi;
  uint8_t *capTextSeg;
  uint8_t *textPtr;         /* &text, passed to both caption blits */
  ulong packed;
  uint8_t text;
  static char text2[64];   /* DGROUP-backed formatting buffer */
  int deadSheet;            /* the packed sheet record, stored and never read */
  char mayContinue;
  byte leaderIdx;
  
  leaderIdx = manage_findFirstLeader();
  if (leaderIdx == 0xff) {
    result = (uint)extraout_AH << 8;
  }
  else {
    result = (uint16_t)SEG_OF(GLeaderSheets[leaderIdx]);
    sheet = GLeaderSheets[leaderIdx];
    deadSheet = CONCAT22(result,far_ofs_u32(sheet));
    if (sheet->titleIndex < 9) {
      sheet->titleIndex = sheet->titleIndex + '\x01';
      strcpy((char *)CONCAT22(_SS,&text),
             (char *)CONCAT22(*(uint16_t near *)((int)&GStatsLabels[4].seg +
                               (uint)sheet->titleIndex * 8 + (uint)sheet->gender * 4
                               ),(char *)((far_t *)(GStatsLabels + 4) +
                                         (uint)sheet->gender +
                                         (uint)sheet->titleIndex * 2)->ofs));
      textLen = strlen((char *)CONCAT22(_SS,&text));
      capTextSeg = &text;
      capTextSeg[textLen - 1] = 0x0;
      if ((GHighScoreSaved == '\0') &&
         ((((1 < PlayerIndex &&
            (capTextSeg = (uint8_t *)((char *)0x2627a),
            (GLeaderSheets[leaderIdx])->alignment == '\x02')) &&
           (isMain = season_textMainCastle(), isMain)) ||
          ((capTextSeg = (uint8_t *)((char *)0x2627a),
           8 < (GLeaderSheets[leaderIdx])->titleIndex &&
           ((capTextSeg = (uint8_t *)((char *)0x2627a),
            (GLeaderSheets[leaderIdx])->alignment == '\0' ||
            ((capTextSeg = (uint8_t *)((char *)0x2627a),
             (GLeaderSheets[leaderIdx])->alignment == '\x01' &&
             (isMain = season_textMainCastle(), isMain)))))))))) {
        mayContinue = '\x01';
      }
      else {
        mayContinue = '\0';
      }
      if (mayContinue == '\0') {
        packed = (ulong)CONCAT12(formatIndex,_SS);
        textPtr = &text;
        capText = ovc15_capitalize(text2);
        ovc40_showBackdropScreen('\0',capText,(uint16_t)capTextSeg,(char *)textPtr,(uint16_t)packed,(byte)(packed >> 0x10),0,0,0,0);
        retHi = extraout_AH_01;
      }
      else {
        packed = (ulong)CONCAT12(formatIndex,_SS);
        textPtr = &text;
        capText = ovc15_capitalize(text2);
        ovc40_showBackdropScreen('\x02',capText,(uint16_t)capTextSeg,(char *)textPtr,(uint16_t)packed,(byte)(packed >> 0x10),0,0,0,0);
        retHi = extraout_AH_00;
      }
      if (mayContinue != '\0') {
        stop_audio();
        CurMusicType = 0x54;
        play_sfx(84,0,0);
        ovc38_storeScoreEntry();
        miceRestoreArea((brect_t *)(BlitRects + 1),0);
        stats_drawStatsPanel();
        say((char *)(char *)(dgroupStrings_6A86 + 0x0),0);
        ovc38_showAchievements();
        ovc28_textHalflingCastle();
        ovc41_closeMenu();
        miceBlitRect((brect_t *)(BlitRects + 1),0);
        stop_audio();
        retHi = 0x24;
        CurMusicType = 0xff;
      }
      result = CONCAT11(retHi,1);
    }
    else {
      result = result & 0xff00;
    }
  }
  return result;
}



/* 67e7:026a */

/* Runs the end-of-game score screen once per leader-type band. */

uint __cdecl16far season_checkEndGame(byte leaderIndex)

{
  byte bandIndex;
  uint castleRes;           /* season_textHalflingCastle's verdict */
  
  if (*(char *)((int)*(uint32_t *)((uint)leaderIndex << 2) + 0x3f) == '\0') {
    castleRes = 0;
  }
  else {
    bandIndex = ovc30_compute1(*(byte near *)((int)&worldMenuLabels[0xc].seg +
                                        (uint)(GLeaderSheets[leaderIndex])->classStr * 0x95));
    if (bandIndex < 2) {
      if (((byte *)promotionBandUsed)[bandIndex] != 0) {
        return 0;
      }
      ((byte *)promotionBandUsed)[bandIndex] = 1;
    }
    castleRes = season_textHalflingCastle(0x0);
  }
  return castleRes;
}



/* 67e7:030a */

/* Recomputes GPromotableCount by counting the units whose four map-flag words OR to 0x1000. */

void __cdecl16far season_countPromotable(void)

{
  /* Re-derived: every unit from index 0xf8 upwards that is promotable.  A unit is
     promotable when its building's flag word at 0x121 has both bits 0x60 clear, its
     unitType is not 0xff, its leader sheet's byte at +0x3f is clear, and the four map
     flag words to its right OR together to exactly 0x1000. */
  unit_t *units;
  uint32_t sheetRef;
  uint alignedX;
  uint flagAcc;
  uint unitIdx;
  int k;

  GPromotableCount = 0;
  for (unitIdx = 0xf8; unitIdx < GUnitCount; unitIdx = unitIdx + 1) {
    units = GUnits;
    if ((((BuildingTypes[(uint)(units + unitIdx)->bldType].flags2 & 0x60) == 0) &&
        (units[unitIdx].unitType != 0xff)) &&
       (sheetRef = *(uint32_t *)((uint)units[unitIdx].unitType << 2),
        *(char *)((int)sheetRef + 0x3f) == '\0')) {
      alignedX = alignUp4(units[unitIdx].x);
      flagAcc = 0;
      for (k = 0; k < 4; k = k + 1) {
        flagAcc = flagAcc |
                  ((short (*) [60] [148])GMapFlags)[-1][units[unitIdx].y + 0x3b]
                  [alignedX + k + 0x92] & 0x3000U;
      }
      if (flagAcc == 0x1000) {
        GPromotableCount = GPromotableCount + 1;
      }
    }
  }
  return;
}



/* 67e7:042b */

/* [R6] touches GPromotableCount */

void __cdecl16far season_maybePromote(void)

{
  byte firstLeader;         /* ovr_manage_findFirstLeader's index, or 0xff */
  byte difficulty;          /* season_getDifficulty's value */
  uint leaderCount;         /* ovr_manage_meanPopularity's value */
  uint promotable;          /* season_promotableThreshold's value */
  uint halflingOk;          /* season_textHalflingCastle's verdict */
  
  season_countPromotable();
  firstLeader = manage_findFirstLeader();
  if ((firstLeader != 0xff) && ((GLeaderSheets[firstLeader])->titleIndex < 9)) {
    leaderCount = manage_meanPopularity();
    difficulty = season_getDifficulty();
    if (difficulty <= leaderCount) {
      promotable = season_promotableThreshold();
      if (promotable <= GPromotableCount) {
        halflingOk = season_textHalflingCastle(0x1);
        if ((char)halflingOk != '\0') {
          promotionCount = promotionCount + '\x01';
        }
      }
    }
  }
  return;
}



/* 67e7:048f */

/* [R6] touches GPromotableCount */

int __cdecl16far season_promotableThreshold(void)

{
  byte firstLeader;         /* ovr_manage_findFirstLeader's index, or 0xff */
  int result;               /* the value every return path produces */
  
  firstLeader = manage_findFirstLeader();
  if (firstLeader == 0xff) {
    result = 0;
  }
  else {
    result = GPromotableCount;
    if (*((uint8_t far *)GLeaderSheets[firstLeader] + 0x86) < 9) {
      result = (uint)promotionCount * 0x32 + 0x32;
    }
  }
  return result;
}



/* 67e7:04e5 */

/* [R6] touches Difficulty */

char __cdecl16far season_getDifficulty(void)

{
  char_sheet_t far *sheet;
  byte leaderIdx;
  char grade;
  
  leaderIdx = manage_findFirstLeader();
  if (leaderIdx == 0xff) {
    grade = 'd';
  }
  else {
    sheet = GLeaderSheets[leaderIdx];
    if (sheet->titleIndex < 9) {
      if (Difficulty == '\x01') {
        if (sheet->titleIndex < 5) {
          grade = sheet->titleIndex * '\x02' + '5';
        }
        else {
          grade = sheet->titleIndex + '9';
        }
      }
      else if (Difficulty == '\x02') {
        grade = sheet->titleIndex * '\x02' + '5';
      }
      else {
        grade = sheet->titleIndex * '\x03' + '4';
      }
    }
    else {
      grade = 'd';
    }
  }
  return grade;
}



/* 67e7:058d */

uint16_t __cdecl16far
calcSeasonPalette(uint8_t *srcOfs,uint16_t srcSeg,uint8_t *dstOfs,uint16_t dstSeg,uint16_t arg5,uint16_t arg6)

{
  far_t dst;
  far_t dst_00;
  far_t dst_01;
  far_t dst_02;
  far_t handle;
  uint16_t cutOfs;          /* the season cut's l1Cut2Ofs entry, also the fmemmove segment operand */
  uint8_t seasonPalette;
  uint16_t retOfs;          /* the cut's offset, which the function returns */
  uint16_t cutSeg;          /* the season cut's l1Cut2Seg entry */
  byte palIdx;               /* 0 .. 0x2d, the palette entry darkened */
  uint8_t colorC;
  uint8_t colorB;
  uint8_t colorA;
  stg_tmp_t *cutRec;         /* ovr_stshLoadGfx's record */
  uint16_t deadOfs;         /* a copy of cutOfs, never read */
  
  dst.seg = _SS;
  dst.ofs = (uint16_t)&seasonPalette;
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x2410693b))).ofs, (135));
  dst_00.seg = _SS;
  dst_00.ofs = (uint16_t)&colorA;
  memcpy((char *)(dst_00).ofs, (char *)(far_from_u32((uint32_t)(0x241069c2))).ofs, (3));
  dst_01.seg = _SS;
  dst_01.ofs = (uint16_t)&colorB;
  memcpy((char *)(dst_01).ofs, (char *)(far_from_u32((uint32_t)(0x241069c5))).ofs, (3));
  dst_02.seg = _SS;
  dst_02.ofs = (uint16_t)&colorC;
  memcpy((char *)(dst_02).ofs, (char *)(far_from_u32((uint32_t)(0x241069c8))).ofs, (3));
  _fmemmove((char far *)MK_FP(dstSeg,dstOfs),(char far *)MK_FP(srcSeg,srcOfs),0x300);
  cutSeg = ((uint16_t *)&l1Cut2Seg)[((uint)seasonGroupBase + (uint)GSeason) * 2];
  cutOfs = ((uint16_t *)&l1Cut2Ofs)[((uint)seasonGroupBase + (uint)GSeason) * 2];
  handle.seg = cutSeg;
  handle.ofs = cutOfs;
  retOfs = cutOfs;
  cutRec = stshLoadGfx(handle);
  deadOfs = cutOfs;
  _fmemmove((char far *)MK_FP(dstSeg,dstOfs + 0x1e0),(char far *)MK_FP(cutOfs,cutRec),0x90);
  _fmemmove((char far *)MK_FP(dstSeg,dstOfs + 0x2d0),
            (char far *)MK_FP(_SS,&seasonPalette + (uint)GSeason * 0x2d),0x2d);
  if (GameRunning == false) {
    _fmemmove((char far *)MK_FP(dstSeg,dstOfs + 0x2ac),(char far *)MK_FP(_SS,&colorA),3);
    _fmemmove((char far *)MK_FP(dstSeg,dstOfs + 0x2af),(char far *)MK_FP(_SS,&colorA),3);
    _fmemmove((char far *)MK_FP(dstSeg,dstOfs + 0x2b2),(char far *)MK_FP(_SS,&colorB),3);
    _fmemmove((char far *)MK_FP(dstSeg,dstOfs + 0x2b5),(char far *)MK_FP(_SS,&colorB),3);
    _fmemmove((char far *)MK_FP(dstSeg,dstOfs + 0x2be),(char far *)MK_FP(_SS,&colorC),3);
  }
  for (palIdx = 0; palIdx < 0x2d; palIdx = palIdx + 1) {
    dstOfs[palIdx + 0x2d0] = (uint8_t)((int)(uint)dstOfs[palIdx + 0x2d0] >> 2);
  }
  return retOfs;
}



/* 67e7:073e */

void __cdecl16far updSeason(void)

{
  char *msg;
  char *seasonNames;         /* the season name table, from DX */
  far_t dst;
  far_t handle;
  far_t palette_00;
  far_t handle_00;
  far_t palette_01;
  uint8_t palette [768];
  char snames [12];
  static char text[64];   /* DGROUP-backed formatting buffer */
  stg_tmp_t *gfxRec;
  char *nameTableTmp;        /* a copy of the name table, never read */
  uint8_t s;
  uint8_t season;
  
  dst.seg = (uint16_t)_SS;
  dst.ofs = (uint16_t)snames;
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x241069cb))).ofs, (12));
  season = GSeason;
  GTimeLo = GTimeLo + 1;
  if (((GTimeHi != '\0') && (GSeason == 0x0)) && (GTimeLo < 0xf)) {
    GTimeLo = 0xf;
    GTimeHi = '\0';
  }
  if (GSeason == 0x0) {
    if ((GTimeHi != '\0') || (0x1d < GTimeLo)) {
      season = 0x1;
      GTimeLo = 0;
    }
  }
  else if ((GTimeHi != '\0') || (0xe < GTimeLo)) {
    season = GSeason + 0x1;
    GTimeLo = 0;
  }
  if (2 < season) {
    season = 0x0;
  }
  if ((GSeason != season) || ((season == 0x0 && (GTimeLo == 0xf)))) {
    if ((season == 0x0) && (GTimeLo == 0)) {
      GYear = GYear + 1;
    }
    handle.seg = Lbm_nwpanel1.seg;
    handle.ofs = Lbm_nwpanel1.ofs;
    gfxRec = stshLoadGfx(handle);
    calcSeasonPalette(gfxRec->cmap,(uint16_t)seasonNames,palette,(uint16_t)_SS,0,0);
    palette_00.seg = (uint16_t)_SS;
    palette_00.ofs = (uint16_t)palette;
    ovc40_fadePaletteToBlack(palette_00);
    miceRestoreArea((brect_t *)(BlitRects + 1),0);
    GSeason = season;
    ovc41_teardownGame('\0');
    miceBlitRect((brect_t *)(BlitRects + 1),0);
    if ((season == 0x0) && (GTimeLo == 0xf)) {
      uiNotify((char *)(char *)(dgroupStrings_6A86 + 0x53),0x2410,0);
    }
    else {
      seasonNames = snames;
      msg = stsprintf(text,(char *)CONCAT22(0x6a50,_SS),
                          (char *)CONCAT22(*(uint16_t *)(seasonNames + (uint)season * 4),
                                           (char *)0x26510),
                          *(uint16_t *)(snames + (uint)season * 4 + 2));
      uiNotify(msg,(uint16_t)seasonNames,0);
    }
    handle_00.seg = Lbm_nwpanel1.seg;
    handle_00.ofs = Lbm_nwpanel1.ofs;
    gfxRec = stshLoadGfx(handle_00);
    nameTableTmp = seasonNames;
    calcSeasonPalette(gfxRec->cmap,(uint16_t)seasonNames,palette,(uint16_t)_SS,0,0);
    palette_01.seg = (uint16_t)_SS;
    palette_01.ofs = (uint16_t)palette;
    setSeasonPalette(palette_01);
    GTimeHi = '\0';
    if ((season == 0x0) && (GTimeLo == 0xf)) {
      s = 0x1;
    }
    else if (season == 0x0) {
      s = 0x0;
    }
    else {
      s = season + 0x1;
    }
    season_repairBuildings(s);
    if (PlayerCount < 100) {
      if (Difficulty == '\x01') {
        if (s == 0x0) {
          PlayerCount = PlayerCount + 1;
        }
      }
      else if (Difficulty == '\x03') {
        PlayerCount = PlayerCount + 1;
      }
      else if ((s & 1) != 0) {
        PlayerCount = PlayerCount + 1;
      }
    }
  }
  return;
}



/* 67e7:09b9 */

/* [R4] calls ovr_alignUp4 */

int __cdecl16far season_unitInsideTerritory(int unitIndex,byte partyIndex)

{
  /* Re-derived (67e7:09b9): 1 when the four map-flag words to the right of the unit's cell
     OR to exactly 0x1000 << (party sheet byte 0x3f), else 0.  The tail writes only AL
     (mov al,1 at 0x5A6C2, mov al,0 at 0x5A6C6), so the exported CONCAT11 / <<8 values were
     stale-AH artifacts of that shift. */
  uint alignedX;
  uint flags;
  uint expected;
  int k;

  alignedX = alignUp4((GUnits)[unitIndex].x);
  flags = 0;
  for (k = 0; k < 4; k = k + 1) {
    flags = flags |
            ((short (*) [60] [148])GMapFlags)[-1][(GUnits)[unitIndex].y + 0x3b]
            [alignedX + k + 0x92] & 0x3000U;
  }
  expected = 0x1000 << (*((byte far *)GLeaderSheets[partyIndex] + 0x3f) & 0x1f);
  if (expected == flags) {
    return 1;
  }
  return 0;
}



/* 67e7:0a5c */

/* Runs the building repair pass and reports how many buildings were repaired. */

void __cdecl16far season_repairBuildings(byte rank)

{
  int placeRes;             /* season_unitInsideTerritory's verdict */
  char *msg;
  char *dst;
  uint unitIndex;
  int count;
  uint16_t unitsSeg;        /* GUnits' segment, overwritten before it is read */
  uint16_t suffix;          /* ovr_ovc41_pluralSuffix's result */
  static char text[64];   /* DGROUP-backed formatting buffer */
  byte slotIdx;             /* 0 .. GLeaderCount, the party slot */
  uint8_t promoteThreshold;
  byte thresholdCopy [2];    /* a copy of PromoteThreshold's first two bytes */
  
  memcpy(&thresholdCopy, &((*(uint16_t *)((uint8_t *)&(PromoteThreshold) + 2))), 2);
  promoteThreshold = (*(uint16_t *)((uint8_t *)&(PromoteThreshold)));
  count = 0;
  dst = (char *)(*(uint16_t *)((uint8_t *)&(PromoteThreshold)));
  for (slotIdx = 0; slotIdx < GLeaderCount; slotIdx = slotIdx + 1) {
    dst = (char *)((uint)slotIdx << 2);
    if ((&promoteThreshold)[rank] <= *(byte *)((int)*(uint32_t *)dst + 0xa5)) {
      for (unitIndex = 0xf8; unitIndex < GUnitCount; unitIndex = unitIndex + 1) {
        dst = (char *)0x26510;
        unitsSeg = (uint16_t)((ulong)GUnits >> 0x10);
        if ((GUnits)[unitIndex].unitType == slotIdx) {
          dst = (char *)0x26510;
          if ((GUnits)[unitIndex].level < 8) {
            placeRes = season_unitInsideTerritory(unitIndex,slotIdx);
            if ((char)placeRes != '\0') {
              dst = (char *)0x26510;
              (GUnits)[unitIndex].level = 8;
              count = count + 1;
            }
          }
        }
      }
    }
  }
  if (count != 0) {
    inputUpdate(0x24);
    suffix = ovc41_pluralSuffix(count);
    msg = stsprintf(text,(char *)CONCAT22(0x6a6e,_SS),
                        (char *)CONCAT22(count,(char *)0x26510),suffix,dst);
    uiNotify(msg,(uint16_t)dst,0);
  }
  return;
}


