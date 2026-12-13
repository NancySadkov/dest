/*
 * ovc10_constr.c - recovered from STRONG.EXE
 * memory block: OVC10_constr.c
 * range: 36ce:0000 - 36ce:38cf
 * functions: 20
 */
#include "recovered.h"


/* 36ce:0000 */

/* Returns GMapCells at the drawing cursor offset by (dx,dy), or 0 outside the map. */

int __cdecl16far constr_getCellAtOffset(int dx,int dy)

{
  int cellVal;              /* the map cell's value, or 0 off-map */
  
  if ((((dx + GfxRndSeed < 0x94) && (SCARRY2(dx,GfxRndSeed) == dx + GfxRndSeed < 0)) &&
      (GfxRndSeed2 - dy < 0x3c)) && (dy <= GfxRndSeed2)) {
    cellVal = (int)*(char *)((int)(byte (*) [59] [148])GMapCells +
                          GfxRndSeed + dx + (GfxRndSeed2 - dy) * 0x94);
  }
  else {
    cellVal = 0;
  }
  return cellVal;
}



/* 36ce:0080 */

/* Returns the map-flag byte at the cursor offset (dx,dy), or 3 outside the map. */

uint16_t __cdecl16far constr_getFlagsAtOffset(int dx,int dy)

{
  int dyDist;               /* GfxRndSeed2 - dy, the cell's row distance */
  uint16_t packed;
  
  dyDist = 0x2410;
  if ((((dx + GfxRndSeed < 0x94) && (dyDist = 0x2410, SCARRY2(dx,GfxRndSeed) == dx + GfxRndSeed < 0))
      && (dyDist = GfxRndSeed2 - dy, dyDist < 0x3c)) && (dyDist = GfxRndSeed2 - dy, dy <= GfxRndSeed2))
  {
    packed = CONCAT11(0x24,*(undefined1 *)
                           ((int)(short (*) [60] [148])GMapFlags +
                           (dx + GfxRndSeed) * 2 + (GfxRndSeed2 - dy) * 0x128));
  }
  else {
    packed = CONCAT11((char)((uint)dyDist >> 8),3);
  }
  return packed;
}



/* 36ce:0101 */

/* [R6] touches SmoothPrev */

int __cdecl16far constr_sampleCorner(uint16_t dx,int dy,int *cell,uint16_t arg4,uint16_t arg5)

{
  int cellVal;              /* constr_getCellAtOffset's value */
  int smoothOut;            /* the smoothed slope returned */
  
  cellVal = constr_getCellAtOffset(dx,dy);
  *cell = cellVal;
  smoothOut = (*cell - SmoothPrev) * 3;
  if (smoothOut < 0) {
    smoothOut = (int)(smoothOut * (uint)*(byte *)(dy + 0x733)) / 0x10;
  }
  else {
    smoothOut = (int)(smoothOut * (uint)*(byte *)(dy + 0x733)) >> 4;
  }
  return smoothOut;
}



/* 36ce:0159 */

/* WARNING: Restarted to delay deadcode elimination for space: ram */
/* Stores the level of the unit at the cursor offset (dx,dy) into HighlightLevel and returns its
   type. */

byte __cdecl16far constr_setHighlightAtOffset(int dx,int dy,uint16_t arg3)

{
  byte tileVal;             /* the unit's tile value, or 0 off-map */
  
  if ((((dx + GfxRndSeed < 0x94) && (SCARRY2(dx,GfxRndSeed) == dx + GfxRndSeed < 0)) &&
      (GfxRndSeed2 - dy < 0x3c)) && (dy <= GfxRndSeed2)) {
    HighlightLevel =
         (uint)(GUnits)
               [*(int *)((int)(short (*) [148] [60])GUnitGrid +
                        (GfxRndSeed2 - dy) * 2 + (dx + GfxRndSeed) * 0x78)].level;
    tileVal = (GUnits +
            *(int *)((int)(short (*) [148] [60])GUnitGrid +
                    (GfxRndSeed2 - dy) * 2 + (dx + GfxRndSeed) * 0x78))->bldType;
  }
  else {
    tileVal = 0;
  }
  return tileVal;
}



/* 36ce:023c */

/* [R6] touches SmoothPrev */

void __cdecl16far constr_recomputeSmoothPrev(void)

{
  int minVal;
  int smoothVal;
  static char cell[64];
  int maxVal;
  
  SmoothPrev = 0;
  minVal = constr_sampleCorner(0xffff,-1,(int *)&cell,0,0);
  maxVal = minVal;
  smoothVal = constr_sampleCorner(0,-1,(int *)&cell,0,0);
  if (smoothVal < minVal) {
    minVal = smoothVal;
  }
  if (maxVal < smoothVal) {
    maxVal = smoothVal;
  }
  smoothVal = constr_sampleCorner(1,-1,(int *)&cell,0,0);
  if (smoothVal < minVal) {
    minVal = smoothVal;
  }
  if (maxVal < smoothVal) {
    maxVal = smoothVal;
  }
  smoothVal = constr_sampleCorner(2,-1,(int *)&cell,0,0);
  if (smoothVal < minVal) {
    minVal = smoothVal;
  }
  smoothVal = constr_sampleCorner(0xfffe,-1,(int *)&cell,0,0);
  if (smoothVal < minVal) {
    minVal = smoothVal;
  }
  if (0x5a < maxVal - minVal) {
    minVal = maxVal + -0x5a;
  }
  SmoothPrev = minVal / 3;
  return;
}



/* 36ce:02f0 */

/* [R6] touches GOngoingBattle */

void __cdecl16far constr_redrawMap(void)

{
  if (GOngoingBattle == '\0') {
    ovc13_drawCells();
  }
  else {
    ovc13_drawTerrainPanel();
  }
  attact_drawAverageBar();
  return;
}



/* 36ce:0313 */

void __cdecl16far blitRect(brect_t *br,uint16_t arg2)

{
  
  blitRaw(br->x,br->y,br->w,br->h,br->seg,0xa000);
  return;
}



/* 36ce:0345 */

/* Restores the mouse area, blits a raw rect to the 0xa000 screen and blits the mouse back. */

void __cdecl16far constr_blitRawToScreen(brect_t far *rect)

{
  uint16_t dstSeg;
  brect_t far *br;
  uint16_t rectSeg;         /* the segment half of the rectangle */
  
  rectSeg = (uint16_t)((ulong)rect >> 0x10);
  br = rect;
  dstSeg = br->seg;
  br->seg = 0xa000;
  miceRestoreArea(br,rectSeg);
  blitRaw(rect->x,br->y,br->w,br->h,0xa000,dstSeg);
  miceBlitRect(br,rectSeg);
  br->seg = dstSeg;
  return;
}



/* 36ce:03a6 */

/* [R4] calls blitRect */

void __cdecl16far constr_redrawBattleView(void)

{
  bool arenaOk;              /* ovr_draw_textArena's verdict */
  void *pvVar2;
  uint16_t dxSeg;           /* the segment the image holds in DX at entry */
  far_t ptr;
  far_t handle;
  
  pvVar2 = stshAlloc(0xfa0f);
  ptr.seg = dxSeg;
  ptr.ofs = (uint16_t)pvVar2;
  alignToSeg(ptr);
  if (GOngoingBattle != '\0') {
    miceRestoreArea((brect_t *)BlitRects,0);
    ovc13_drawTerrainPanel();
    miceBlitRect((brect_t *)BlitRects,0);
    blitRect((brect_t *)BlitRects,0);
    miceUpdate();
    BlitRects[0].seg = 0xa000;
  }
  if (GOngoingBattle != '\0') {
    arenaOk = draw_textArena();
    if (arenaOk) goto L_constr_36ce_03a6_0489;
  }
  miceRestoreArea((brect_t *)(BlitRects + 3),0);
  ovc13_drawCells();
  miceBlitRect((brect_t *)(BlitRects + 3),0);
  blitRect((brect_t *)(BlitRects + 3),0);
  miceUpdate();
  BlitRects[3].seg = 0xa000;
L_constr_36ce_03a6_0489:
  handle.seg = dxSeg;
  handle.ofs = (uint16_t)pvVar2;
  stshFree(handle);
  attact_drawAverageBar();
  return;
}



/* 36ce:049f */

/* [R7] body shape: compute */

uint16_t __cdecl16far
constr_compute1(uint8_t cornerA,uint8_t cornerB,uint8_t cornerC,byte flags,byte bit,uint16_t arg6,uint16_t arg7,uint16_t arg8)

{
  char cornerRes;           /* ovr_driver_compute1's verdict */
  uint16_t axHi;          /* the high byte the image holds in AX at entry */
  uint16_t retVal;          /* the packed value every return path produces */
  undefined1 extraout_AH;
  
  if ((flags & bit) == 0) {
    cornerRes = driver_compute1(cornerA,cornerB,cornerC);
    retVal = CONCAT11(extraout_AH,cornerRes);
  }
  else {
    retVal = CONCAT11((char)((uint)axHi >> 8),0xe2);
  }
  return retVal;
}



/* 36ce:04c4 */

/* [R7] body shape: compute */

uint16_t __cdecl16far
constr_compute2(uint8_t cornerA,uint8_t cornerB,uint8_t cornerC,byte flags,byte bit)

{
  char cornerRes;           /* ovr_driver_compute2's verdict */
  uint16_t axHi;          /* the high byte the image holds in AX at entry */
  uint16_t retVal;          /* the packed value every return path produces */
  undefined1 extraout_AH;
  
  if ((flags & bit) == 0) {
    cornerRes = driver_compute2(cornerA,cornerB,cornerC);
    retVal = CONCAT11(extraout_AH,cornerRes);
  }
  else {
    retVal = CONCAT11((char)((uint)axHi >> 8),0xe2);
  }
  return retVal;
}



/* 36ce:04e9 */

/* [R6] touches ScreenOriginY, GfxRndSeed */

void __cdecl16far constr_drawSquare(uint16_t rect,uint16_t type,uint16_t arg3)

{
  byte flags;
  int smoothL;
  int smoothR;
  uint cellFlags;           /* constr_getFlagsAtOffset's word */
  uint leftRes;             /* the left column's constr_compute2 result */
  uint rightRes;            /* the right column's constr_compute2 result */
  uint mapRes;              /* constr_checkPlacement' verdict */
  undefined1 extraout_AH;
  uint16_t sq;
  uint16_t col;
  uint16_t sq2;
  far_t gfx;
  uint fillColor;
  uint8_t cellNext;
  uint8_t cell;
  int cellR2;
  int cellL2;
  int bldIndex;
  
  for (sq = rowMapSquareFirst[0]; sq2 = rowMapSquareFirst[0],
      (int)sq < (int)rowMapSquareEnd[0]; sq = sq + 1) {
    if ((0xb < *(int *)(&mapSquareRightX[sq])) && (*(int *)(&mapSquareLeftX[sq]) < 0xdf)) {
      col = *(uint16_t *)(&mapSquareColumn[sq]);
      cellL2 = constr_getCellAtOffset(col,-2);
      cellR2 = constr_getCellAtOffset(col + 1,-2);
      smoothL = constr_sampleCorner(col,-1,(int *)&cell,0,0);
      smoothR = constr_sampleCorner(col + 1,-1,(int *)&cellNext,0,0);
      cellFlags = constr_getFlagsAtOffset(col,-1);
      flags = (byte)cellFlags;
      if ((cellFlags & 4) == 0) {
        fillColor = constr_compute2(cell,cellNext,(uint8_t)cellR2,flags,2);
        fillColor = fillColor & 0xff;
        ovc07_fillTriangle(*(int *)(&mapSquareLeftX[sq]),ScreenOriginY[0] - smoothL,*(int *)(&mapSquareRightX[sq]),ScreenOriginY[0] - smoothR,*(int *)(&mapSquareRightX[sq]),0x96,fillColor,(brect_t *)CONCAT22(type,rect),0,0,0,0,0,0);
        leftRes = constr_compute2((uint8_t)cellL2,(uint8_t)cellR2,cell,flags,1);
        ovc07_fillTriangle(*(int *)(&mapSquareLeftX[sq]),ScreenOriginY[0] - smoothL,*(int *)(&mapSquareLeftX[sq]),0x96,*(int *)(&mapSquareRightX[sq]),0x96,leftRes & 0xff,(brect_t *)CONCAT22(type,rect),0,0,0,0,0,0);
      }
      else {
        fillColor = constr_compute2(cell,cellNext,(uint8_t)cellL2,flags,1);
        fillColor = fillColor & 0xff;
        ovc07_fillTriangle(*(int *)(&mapSquareLeftX[sq]),ScreenOriginY[0] - smoothL,*(int *)(&mapSquareRightX[sq]),ScreenOriginY[0] - smoothR,*(int *)(&mapSquareLeftX[sq]),0x96,fillColor,(brect_t *)CONCAT22(type,rect),0,0,0,0,0,0);
        rightRes = constr_compute2((uint8_t)cellL2,(uint8_t)cellR2,cellNext,flags,2);
        ovc07_fillTriangle(*(int *)(&mapSquareRightX[sq]),ScreenOriginY[0] - smoothR,*(int *)(&mapSquareLeftX[sq]),0x96,*(int *)(&mapSquareRightX[sq]),0x96,rightRes & 0xff,(brect_t *)CONCAT22(type,rect),0,0,0,0,0,0);
      }
      mapRes = constr_checkPlacement(col + GfxRndSeed,GfxRndSeed2);
      if ((char)mapRes != '\0') {
        ovc07_clipAndDrawLine(*(int *)(&mapSquareLeftX[sq]),ScreenOriginY[0] - smoothL,*(int *)(&mapSquareRightX[sq]),ScreenOriginY[0] - smoothR,(char)fillColor + 0xfe,(brect_t *)rect,0);
        ovc07_clipAndDrawLine(*(int *)(&mapSquareLeftX[sq]),(ScreenOriginY[0] - smoothL) + 1,*(int *)(&mapSquareRightX[sq]),(ScreenOriginY[0] - smoothR) + 1,(char)fillColor + 0xff,(brect_t *)rect,0);
      }
    }
  }
  for (; (int)sq2 < (int)rowMapSquareEnd[0]; sq2 = sq2 + 1) {
    sq = *(uint16_t *)(&mapSquareColumn[sq2]);
    flags = constr_setHighlightAtOffset(sq,0,0);
    bldIndex = CONCAT11(extraout_AH,flags);
    if ((bldIndex != 0) &&
       (smoothL = constr_sampleCorner(sq,-1,(int *)&cell,0,0),
       (*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 16) & 2) != 0)) {
      gfx.seg = *(uint16_t *)
                 ((char *)0x28ed6 + bldIndex * 0xc);
      gfx.ofs = *(uint16_t *)
                 ((char *)0x28ed4 + bldIndex * 0xc);
      blit_gradientV(gfx,*(int16_t *)(&mapSquareLeftX[sq2]),(uint)bandOrigin[0] - smoothL,0x10,99,0x10,(brect_t *)rect,type,0,0,0,0,0,0,0);
      ovc15_fillGridColumn(*(int *)(&mapSquareLeftX[sq2]) - 0xc);
    }
  }
  return;
}



/* 36ce:08ee */

/* Blits the objects of each map square in the current row range when its bldtp_t flags have bit 0
   or 2 set. */

void __cdecl16far constr_blitRowObjects(brect_t *rect,uint16_t type)

{
  byte bldType;
  undefined1 extraout_AH;
  int colOfs;
  uint16_t row;
  far_t gfx;
  
  for (row = rowMapSquareFirst[0]; (int)row < (int)rowMapSquareEnd[0]; row = row + 1) {
    colOfs = *(int *)(&mapSquareColumn[row]);
    if ((0xb < colOfs + 0x2f) && (colOfs < 0xdf)) {
      bldType = constr_setHighlightAtOffset(colOfs,0,0);
      if ((BuildingTypes[CONCAT11(extraout_AH,bldType)].flags & 5) != 0) {
        colOfs = CONCAT11(extraout_AH,bldType) * 0xc;
        gfx.seg = *(uint16_t *)
                   ((char *)0x28eda + colOfs);
        gfx.ofs = *(uint16_t *)
                   ((char *)0x28ed8 + colOfs);
        blitGfxRect(gfx,*(int16_t *)(&mapSquareLeftX[row]),144,rect,(uint8_t)type,true,0,0,0,0,0,0);
      }
    }
  }
  return;
}



/* 36ce:0995 */

/* WARNING: Variable defined which should be unmapped: buf */
/* [R4] calls ovr_agnt_clear */

void __cdecl16far constr_drawPieceIcons(void)

{
  uint16_t sqCol;
  int16_t squareX;
  far_t gfx;
  far_t gfx_00;
  far_t gfx_00_00;
  far_t gfx_01;
  far_t gfx_02;
  far_t gfx_03;
  far_t gfx_04;
  far_t gfx_05;
  far_t gfx_06;
  far_t gfx_07;
  far_t gfx_08;
  far_t gfx_09;
  far_t gfx_10;
  far_t dst;
  byte tileType;
  uint flagsHere;           /* constr_getFlagsAtOffset(sqCol,row) */
  uint shadeVal;            /* constr_compute1's shade for the corner being drawn */
  uint flagsBelow;          /* constr_getFlagsAtOffset(sqCol,-1) */
  uint alignRes;            /* ovr_alignUp4 of GfxRndSeed, the cursor position */
  int scrY;
  int topY;                 /* ScreenOriginY[row] - smoothTL */
  int brX;                  /* ScreenOriginX[row] - smoothBR */
  undefined1 extraout_AH;
  int sqRight;
  int sqRight2;
  int sqLeftX;              /* mapSquareLeftX[sq] */
  int sqBottomY;            /* mapSquareBottomY[sq] */
  int bldOfs;               /* bldIndex * 0xc + *(int *)(sq * 2) * 4 */
  int blendY;               /* the vertical smooth-shade interpolation */
  int topLeftEdge;          /* *(byte*)(row + 0x728) - smoothTL */
  int leftEdgeX;            /* ScreenOriginX[row] - smoothBL */
  int topRightEdge;         /* *(byte*)(row + 0x728) - smoothTR */
  int rightEdgeX;           /* ScreenOriginX[row] - smoothBR */
  int bottomEdgeY;          /* ScreenOriginY[row] - smoothTR */
  int interpBase;           /* ScreenOriginY[0] - cornerBLval */
  char *text;
  uint16_t segWord;         /* a segment half (the far pointer's, or 0x2410) */
  uint16_t siArg;
  int row;
  uint diArg;
  uint16_t sq;
  undefined1 rowLo;         /* (undefined1)row, the row byte handed to the callees */
  undefined1 fontOfsLo;     /* (undefined1)Font02.ofs */
  undefined1 fontOfsHi;
  undefined1 fontSegLo;
  undefined1 fontSegHi;
  uint8_t term;
  undefined1 blitColour;
  char buf [81];
  byte passIdx;              /* 0 then 1: the two shading passes */
  int drawX;
  int avgDy;
  uint8_t cornerBR;
  uint8_t cornerBL;
  uint8_t cornerTR;
  uint8_t cornerTL;
  int smoothBR;
  int smoothBL;
  int smoothTR;
  int smoothTL;
  int cornerBRval;
  int cornerBLval;
  uint8_t shades;
  byte rowEdge [5];          /* per-row edge value handed to the walkers */
  int seedOffset;
  uint shadeBias;
  int bldIndex;
  byte flagsByte;            /* the cell flags handed to constr_compute1 */
  int blockedCount;         /* squares whose flags & 3 are set */
  int openCount;            /* squares that take the else branch */
  int step;                 /* the 0..5 interpolation step */
  uint16_t savedDstSeg;
  
  (*(uint8_t *)((uint8_t *)&(dst.seg))) = (char)_SS;
  dst.ofs = (uint16_t)&shades;
  (*(uint8_t *)((uint8_t *)&(dst.seg) + 1)) = (char)((uint)_SS >> 8);
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x24100745))).ofs, (6));
  if (GOngoingBattle == '\0') {
    ovc13_drawCells();
    constr_recomputeSmoothPrev();
    ovc23_textAdlibNone(diArg,siArg,(agnt_t far *)(*(uint16_t *)((uint8_t *)&(buf))));
    GGameState = 0x24;
    if (DebugVerbose != false) {
      printf("%d \r",GGameState);
    }
    seedOffset = GfxRndSeed >> 2;
    if (0xb < 0x14bU - seedOffset) {
      (*(uint8_t *)((uint8_t *)&(gfx_06.seg))) =
           (char)((uint16_t *)&l1Cut1Seg)[((uint)seasonGroupBase + (uint)GSeason) * 4];
      gfx_06.ofs = ((uint16_t *)&l1Cut1Ofs)[((uint)seasonGroupBase + (uint)GSeason) * 4];
      (*(uint8_t *)((uint8_t *)&(gfx_06.seg) + 1)) =
           (char)((uint)((uint16_t *)&l1Cut1Seg)[((uint)seasonGroupBase + (uint)GSeason) * 4] >> 8
                 );
      blitGfxRect(gfx_06,0xc - seedOffset,7,(brect_t *)BlitRects,0x10,true,
                      (char)(0xc - seedOffset),7,0x40,0x10,0x10,0);
    }
    if (0x14cU - seedOffset < 0xdf) {
      (*(uint8_t *)((uint8_t *)&(gfx_07.seg))) =
           (char)((uint16_t *)&l1Cut3Seg)[((uint)seasonGroupBase + (uint)GSeason) * 4];
      gfx_07.ofs = ((uint16_t *)&l1Cut3Ofs)[((uint)seasonGroupBase + (uint)GSeason) * 4];
      (*(uint8_t *)((uint8_t *)&(gfx_07.seg) + 1)) =
           (char)((uint)((uint16_t *)&l1Cut3Seg)[((uint)seasonGroupBase + (uint)GSeason) * 4] >> 8
                 );
      blitGfxRect(gfx_07,0x14c - seedOffset,7,(brect_t *)BlitRects,0x10,true,
                      (char)(0x14c - seedOffset),7,0x40,0x10,0x10,0);
    }
    driver_fillRect(0xc,0x43,0xde,0x56,0xf0,BlitRects[0].seg,0x43,0xde,0x56,0xf0,
                        (char)BlitRects[0].seg);
    GGameState = 0x53;
    if (DebugVerbose != false) {
      printf("%d \r",GGameState);
    }
    for (row = 8; -1 < row; row = row + -1) {
      for (sq = ((uint16_t *)rowMapSquareFirst)[row]; rowLo = (undefined1)row,
          (int)sq < (int)((uint16_t *)rowMapSquareEnd)[row]; sq = sq + 1) {
        sqCol = *(uint16_t *)(&mapSquareColumn[sq]);
        smoothTL = constr_sampleCorner
                              (sqCol,row + -1,(int *)&cornerTL,(char)(row + -1),
                               (char)&cornerTL);
        smoothTR = constr_sampleCorner
                              (sqCol + 1,row + -1,(int *)&cornerTR,(char)(row + -1),
                               (char)&cornerTR);
        smoothBL = constr_sampleCorner(sqCol,row,(int *)&cornerBL,rowLo,(char)&cornerBL);
        smoothBR = constr_sampleCorner(sqCol + 1,row,(int *)&cornerBR,rowLo,(char)&cornerBR);
        flagsHere = constr_getFlagsAtOffset(sqCol,row);
        flagsByte = (byte)flagsHere;
        if ((flagsHere & 4) == 0) {
          if ((int)sqCol < 0) {
            shadeVal = constr_compute1(cornerTL,cornerTR,cornerBL,flagsByte,1,cornerTR,cornerBL,flagsByte
                                   );
            scrY = ((uint16_t *)ScreenOriginY)[row] - smoothTR;
            sqRight = *(int *)(&mapSquareRightX[sq]);
            topY = ((uint16_t *)ScreenOriginY)[row] - smoothTL;
            sqLeftX = *(int *)(&mapSquareLeftX[sq]);
            ovc07_fillTriangle(*(int near *)((int)&AgntAnms[0x5d].sx + 1 + sq * 2),
                       ((uint16_t *)ScreenOriginX)[row] - smoothBL,sqLeftX,topY,sqRight,scrY,
                       shadeVal & 0xff,BlitRects,(char)sqLeftX,(char)topY,(char)sqRight,(char)scrY,
                       (char)shadeVal,0x40);
            shadeVal = constr_compute1(cornerBL,cornerBR,cornerTR,flagsByte,2,cornerBR,cornerTR,flagsByte
                                   );
            scrY = ((uint16_t *)ScreenOriginY)[row] - smoothTR;
            sqRight = *(int *)(&mapSquareRightX[sq]);
            brX = ((uint16_t *)ScreenOriginX)[row] - smoothBR;
            sqBottomY = *(int *)(&mapSquareBottomY[sq]);
            ovc07_fillTriangle(*(int near *)((int)&AgntAnms[0x5d].sx + 1 + sq * 2),
                       ((uint16_t *)ScreenOriginX)[row] - smoothBL,sqBottomY,brX,sqRight,scrY,
                       shadeVal & 0xff,BlitRects,(char)sqBottomY,(char)brX,(char)sqRight,(char)scrY,
                       (char)shadeVal,0x40);
          }
          else {
            shadeVal = constr_compute1(cornerBL,cornerBR,cornerTR,flagsByte,2,cornerBR,cornerTR,flagsByte
                                   );
            scrY = ((uint16_t *)ScreenOriginY)[row] - smoothTR;
            sqRight = *(int *)(&mapSquareRightX[sq]);
            brX = ((uint16_t *)ScreenOriginX)[row] - smoothBR;
            sqBottomY = *(int *)(&mapSquareBottomY[sq]);
            ovc07_fillTriangle(*(int near *)((int)&AgntAnms[0x5d].sx + 1 + sq * 2),
                       ((uint16_t *)ScreenOriginX)[row] - smoothBL,sqBottomY,brX,sqRight,scrY,
                       shadeVal & 0xff,BlitRects,(char)sqBottomY,(char)brX,(char)sqRight,(char)scrY,
                       (char)shadeVal,0x40);
            shadeVal = constr_compute1(cornerTL,cornerTR,cornerBL,flagsByte,1,cornerTR,cornerBL,flagsByte
                                   );
            scrY = ((uint16_t *)ScreenOriginY)[row] - smoothTR;
            sqRight = *(int *)(&mapSquareRightX[sq]);
            topY = ((uint16_t *)ScreenOriginY)[row] - smoothTL;
            sqLeftX = *(int *)(&mapSquareLeftX[sq]);
            ovc07_fillTriangle(*(int near *)((int)&AgntAnms[0x5d].sx + 1 + sq * 2),
                       ((uint16_t *)ScreenOriginX)[row] - smoothBL,sqLeftX,topY,sqRight,scrY,
                       shadeVal & 0xff,BlitRects,(char)sqLeftX,(char)topY,(char)sqRight,(char)scrY,
                       (char)shadeVal,0x40);
          }
        }
        else if ((int)sqCol < 0) {
          shadeVal = constr_compute1(cornerBL,cornerBR,cornerTL,flagsByte,1,cornerBR,cornerTL,flagsByte);
          scrY = ((uint16_t *)ScreenOriginY)[row] - smoothTL;
          sqRight = *(int *)(&mapSquareLeftX[sq]);
          brX = ((uint16_t *)ScreenOriginX)[row] - smoothBR;
          sqBottomY = *(int *)(&mapSquareBottomY[sq]);
          ovc07_fillTriangle(*(int near *)((int)&AgntAnms[0x5d].sx + 1 + sq * 2),
                     ((uint16_t *)ScreenOriginX)[row] - smoothBL,sqBottomY,brX,sqRight,scrY,
                     shadeVal & 0xff,BlitRects,(char)sqBottomY,(char)brX,(char)sqRight,(char)scrY,
                     (char)shadeVal,0x40);
          shadeVal = constr_compute1(cornerTL,cornerTR,cornerBR,flagsByte,2,cornerTR,cornerBR,flagsByte);
          scrY = ((uint16_t *)ScreenOriginY)[row] - smoothTR;
          sqRight = *(int *)(&mapSquareRightX[sq]);
          topY = ((uint16_t *)ScreenOriginY)[row] - smoothTL;
          sqLeftX = *(int *)(&mapSquareLeftX[sq]);
          ovc07_fillTriangle(*(int *)(&mapSquareBottomY[sq]),((uint16_t *)ScreenOriginX)[row] - smoothBR,
                     sqLeftX,topY,sqRight,scrY,shadeVal & 0xff,BlitRects,(char)sqLeftX,(char)topY,
                     (char)sqRight,(char)scrY,(char)shadeVal,0x40);
        }
        else {
          shadeVal = constr_compute1(cornerTL,cornerTR,cornerBR,flagsByte,2,cornerTR,cornerBR,flagsByte);
          scrY = ((uint16_t *)ScreenOriginY)[row] - smoothTR;
          sqRight = *(int *)(&mapSquareRightX[sq]);
          topY = ((uint16_t *)ScreenOriginY)[row] - smoothTL;
          sqLeftX = *(int *)(&mapSquareLeftX[sq]);
          ovc07_fillTriangle(*(int *)(&mapSquareBottomY[sq]),((uint16_t *)ScreenOriginX)[row] - smoothBR,
                     sqLeftX,topY,sqRight,scrY,shadeVal & 0xff,BlitRects,(char)sqLeftX,(char)topY,
                     (char)sqRight,(char)scrY,(char)shadeVal,0x40);
          shadeVal = constr_compute1(cornerBL,cornerBR,cornerTL,flagsByte,1,cornerBR,cornerTL,flagsByte);
          scrY = ((uint16_t *)ScreenOriginY)[row] - smoothTL;
          sqRight = *(int *)(&mapSquareLeftX[sq]);
          brX = ((uint16_t *)ScreenOriginX)[row] - smoothBR;
          sqBottomY = *(int *)(&mapSquareBottomY[sq]);
          ovc07_fillTriangle(*(int near *)((int)&AgntAnms[0x5d].sx + 1 + sq * 2),
                     ((uint16_t *)ScreenOriginX)[row] - smoothBL,sqBottomY,brX,sqRight,scrY,
                     shadeVal & 0xff,BlitRects,(char)sqBottomY,(char)brX,(char)sqRight,(char)scrY,
                     (char)shadeVal,0x40);
        }
      }
      if (row < 6) {
        for (passIdx = 0; passIdx < 2; passIdx = passIdx + 1) {
          for (sq = ((uint16_t *)rowMapSquareFirst)[row];
              (int)sq < (int)((uint16_t *)rowMapSquareEnd)[row]; sq = sq + 1) {
            sqCol = *(uint16_t *)(&mapSquareColumn[sq]);
            tileType = constr_setHighlightAtOffset(sqCol,row,rowLo);
            bldIndex = CONCAT11(extraout_AH,tileType);
            GGameState = 0x37;
            if (DebugVerbose != false) {
              printf("%d \r",GGameState);
            }
            if (bldIndex < 0xf8) {
              if ((bldIndex != 0) &&
                 (((passIdx == 0 && ((*(uint *)((uint8_t *)&BuildingTypes[bldIndex] + 19) & 0x800) != 0)) ||
                  ((passIdx != 0 && ((*(uint *)((uint8_t *)&BuildingTypes[bldIndex] + 19) & 0x800) == 0)))))) {
                if (*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 13) < 2) {
                  smoothTL = constr_sampleCorner
                                        (sqCol,row + -1,(int *)&cornerTL,(char)(row + -1),
                                         (char)&cornerTL);
                  smoothBL = constr_sampleCorner
                                        (sqCol,row,(int *)&cornerBL,rowLo,(char)&cornerBL);
                  smoothTR = constr_sampleCorner
                                        (sqCol + 1,row + -1,(int *)&cornerTR,(char)(row + -1),
                                         (char)&cornerTR);
                  smoothBR = constr_sampleCorner
                                        (sqCol + 1,row,(int *)&cornerBR,rowLo,(char)&cornerBR);
                }
                else if (*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 13) < 3) {
                  smoothTL = constr_sampleCorner
                                        (sqCol,row + -1,(int *)&cornerTL,(char)(row + -1),
                                         (char)&cornerTL);
                  smoothBL = constr_sampleCorner
                                        (sqCol,row,(int *)&cornerBL,rowLo,(char)&cornerBL);
                  smoothTR = constr_sampleCorner
                                        (sqCol + 2,row + -1,(int *)&cornerTR,(char)(row + -1),
                                         (char)&cornerTR);
                  smoothBR = constr_sampleCorner
                                        (sqCol + 2,row,(int *)&cornerBR,rowLo,(char)&cornerBR);
                }
                else {
                  smoothTL = constr_sampleCorner
                                        (sqCol + 1,row + -1,(int *)&cornerTL,(char)(row + -1),
                                         (char)&cornerTL);
                  smoothBL = constr_sampleCorner
                                        (sqCol + 1,row,(int *)&cornerBL,rowLo,(char)&cornerBL);
                  smoothTR = constr_sampleCorner
                                        (sqCol + 2,row + -1,(int *)&cornerTR,(char)(row + -1),
                                         (char)&cornerTR);
                  smoothBR = constr_sampleCorner
                                        (sqCol + 2,row,(int *)&cornerBR,rowLo,(char)&cornerBR);
                }
                shadeBias = (uint)*(byte *)(row + 0x73c);
                avgDy = smoothBL + smoothTL + smoothTR + smoothBR >> 2;
                if ((int)(smoothTL - shadeBias) < (int)(smoothTR - shadeBias)) {
                  sqRight = smoothTL - shadeBias;
                }
                else {
                  sqRight = smoothTR - shadeBias;
                }
                if (avgDy < sqRight) {
                  if ((int)(smoothTL - shadeBias) < (int)(smoothTR - shadeBias)) {
                    avgDy = smoothTL - shadeBias;
                  }
                  else {
                    avgDy = smoothTR - shadeBias;
                  }
                }
                if (*(char *)((uint8_t *)&BuildingTypes[bldIndex] + 16) == '\0') {
                  if ((*(uint *)((uint8_t *)&BuildingTypes[bldIndex] + 19) & 0x20) == 0) {
                    sqRight = bldIndex * 0xc + *(int *)(sq * 2) * 4;
                    if (((*(int *)(sqRight + 0x4230) == 0 && *(int *)(sqRight + 0x4232) == 0) ||
                        (2 < row)) || (7 < HighlightLevel)) {
                      avgDy = (uint)*(byte *)(row + 0x728) - avgDy;
                      squareX = *(int16_t *)(&mapSquareLeftX[sq]);
                      sqRight = bldIndex * 0xc + *(int *)(sq * 2) * 4;
                      (*(uint8_t *)((uint8_t *)&(gfx_10.seg))) =
                           (char)*(uint16_t *)
                                  ((char *)0x28ed2 + sqRight);
                      gfx_10.ofs = *(uint16_t *)
                                    ((char *)0x28ed0 + sqRight);
                      (*(uint8_t *)((uint8_t *)&(gfx_10.seg) + 1)) =
                           (char)((uint)*(uint16_t *)
                                         ((char *)0x28ed2 + sqRight) >> 8);
                      blitGfxRect(gfx_10,squareX,avgDy,(brect_t *)BlitRects,0x10,
                                      (bool)rowEdge[row + -1],(char)squareX,(char)avgDy,0x40
                                      ,0x10,rowEdge[row + -1],0);
                    }
                    else {
                      sqRight = (uint)*(byte *)(row + 0x728) - avgDy;
                      squareX = *(int16_t *)(&mapSquareLeftX[sq]);
                      bldOfs = bldIndex * 0xc + *(int *)(sq * 2) * 4;
                      segWord = *(uint16_t *)(bldOfs + 0x4232);
                      (*(uint8_t *)((uint8_t *)&(gfx_09.seg))) = (char)segWord;
                      gfx_09.ofs = *(uint16_t *)(bldOfs + 0x4230);
                      (*(uint8_t *)((uint8_t *)&(gfx_09.seg) + 1)) = (char)((uint)segWord >> 8);
                      blitGfxRect(gfx_09,squareX,sqRight,(brect_t *)BlitRects,0x10,
                                      (bool)rowEdge[row + -1],(char)squareX,(char)sqRight,0x40,
                                      0x10,rowEdge[row + -1],0);
                      if (1 < HighlightLevel) {
                        sqRight = bldIndex * 0xc + *(int *)(sq * 2) * 4;
                        gfx_00.seg = *(uint16_t *)
                                      ((char *)0x28ed2 + sqRight);
                        gfx_00.ofs = *(uint16_t *)
                                      ((char *)0x28ed0 + sqRight);
                        gfxRlePrepare(gfx_00,*(int *)(&mapSquareLeftX[sq]),
                                          (uint)*(byte *)(row + 0x728) - avgDy,
                                          &((brect_t *)BlitRects)->x,'\x10',rowEdge[row + -1],
                                          0x40,0x10,rowEdge[row + -1],0,0,
                                          (char)(HighlightLevel * 0xff >> 3),0);
                      }
                    }
                  }
                  else {
                    avgDy = (uint)*(byte *)(row + 0x728) - avgDy;
                    squareX = *(int16_t *)(&mapSquareLeftX[sq]);
                    sqRight = bldIndex * 0xc + (uint)GSeason * 4;
                    (*(uint8_t *)((uint8_t *)&(gfx_08.seg))) =
                         (char)*(uint16_t *)
                                ((char *)0x28ed2 + sqRight);
                    gfx_08.ofs = *(uint16_t *)
                                  ((char *)0x28ed0 + sqRight);
                    (*(uint8_t *)((uint8_t *)&(gfx_08.seg) + 1)) =
                         (char)((uint)*(uint16_t *)
                                       ((char *)0x28ed2 + sqRight) >> 8);
                    blitGfxRect(gfx_08,squareX,avgDy,(brect_t *)BlitRects,0x10,
                                    (bool)rowEdge[row + -1],(char)squareX,(char)avgDy,0x40,
                                    0x10,rowEdge[row + -1],0);
                  }
                }
                else {
                  if ((*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 16) & 0x10) != 0) {
                    for (step = 0; step < 6; step = step + 1) {
                      sqRight = (int)(((uint)*(byte *)(row + 0x729) - smoothBL) * (5 - step))
                              / 5 + (int)(((uint)*(byte *)(row + 0x729) - smoothBR) * step)
                                    / 5;
                      blendY = (*(int near *)((int)&AgntAnms[0x5d].sx + 1 + sq * 2) * (5 - step))
                              / 5 + (*(int *)(&mapSquareBottomY[sq]) * step) / 5;
                      gfx.seg = *(uint16_t *)
                                 ((char *)0x28ed6 + bldIndex * 0xc);
                      gfx.ofs = *(uint16_t *)
                                 ((char *)0x28ed4 + bldIndex * 0xc);
                      gfx_00_00.seg = *(uint16_t *)((int)&BldInstances[0].seg + bldIndex * 0xc);
                      gfx_00_00.ofs = ((bld_inst_t *)BldInstances + bldIndex)->ofs;
                      blit_gradientBand(gfx,gfx_00_00,
                                 (*(int *)(&mapSquareLeftX[sq]) * (5 - step)) / 5 +
                                 (*(int *)(&mapSquareRightX[sq]) * step) / 5,
                                 (int)(((uint)*(byte *)(row + 0x728) - smoothTL) *
                                      (5 - step)) / 5 +
                                 (int)(((uint)*(byte *)(row + 0x728) - smoothTR) * step) / 5
                                 ,rowEdge[row + -1],blendY,sqRight,rowEdge[row],
                                 (brect_t *)BlitRects,0x2410,(byte)HighlightLevel,
                                 rowEdge[row + -1],(char)blendY,(char)sqRight,rowEdge[row],
                                 0x40,0x10);
                    }
                  }
                  if ((*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 16) & 10) != 0) {
                    if (*(int *)(&mapSquareLeftX[sq]) ==
                        *(int near *)((int)&AgntAnms[0x5d].sx + 1 + sq * 2)) {
                      sqRight = (uint)*(byte *)(row + 0x729) - smoothBL;
                      topLeftEdge = (uint)*(byte *)(row + 0x728) - smoothTL;
                      squareX = *(int16_t *)(&mapSquareLeftX[sq]);
                      gfx_04.seg = *(uint16_t *)
                                    ((char *)0x28ed6 + bldIndex * 0xc);
                      gfx_04.ofs = *(uint16_t *)
                                    ((char *)0x28ed4 + bldIndex * 0xc);
                      blit_gradientV(gfx_04,squareX,topLeftEdge,rowEdge[row + -1],sqRight,rowEdge[row]
                                 ,(brect_t *)BlitRects,0x2410,(char)squareX,(char)topLeftEdge,
                                 rowEdge[row + -1],(char)sqRight,rowEdge[row],0x40,0x10);
                    }
                    else {
                      leftEdgeX = ((uint16_t *)ScreenOriginX)[row] - smoothBL;
                      sqRight = *(int near *)((int)&AgntAnms[0x5d].sx + 1 + sq * 2);
                      gfx_01.seg = *(uint16_t *)
                                    ((char *)0x28ed2 + bldIndex * 0xc);
                      gfx_01.ofs = *(uint16_t *)
                                    ((char *)0x28ed0 + bldIndex * 0xc);
                      blit_gradientLine(gfx_01,*(int *)(&mapSquareLeftX[sq]),
                                          ((uint16_t *)ScreenOriginY)[row] - smoothTL,
                                          rowEdge[row + -1],sqRight,leftEdgeX,rowEdge[row],
                                          &((brect_t *)BlitRects)->x,rowEdge[row + -1],
                                          (char)sqRight,(char)leftEdgeX,rowEdge[row],0x40,0x10,0);
                    }
                  }
                  if ((*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 16) & 8) != 0) {
                    if (*(int *)(&mapSquareBottomY[sq]) == *(int *)(&mapSquareRightX[sq])) {
                      sqRight = (uint)*(byte *)(row + 0x729) - smoothBR;
                      topRightEdge = (uint)*(byte *)(row + 0x728) - smoothTR;
                      squareX = *(int16_t *)(&mapSquareRightX[sq]);
                      gfx_05.seg = *(uint16_t *)
                                    ((char *)0x28ed6 + bldIndex * 0xc);
                      gfx_05.ofs = *(uint16_t *)
                                    ((char *)0x28ed4 + bldIndex * 0xc);
                      blit_gradientV(gfx_05,squareX,topRightEdge,rowEdge[row + -1],sqRight,rowEdge[row]
                                 ,(brect_t *)BlitRects,0x2410,(char)squareX,(char)topRightEdge,
                                 rowEdge[row + -1],(char)sqRight,rowEdge[row],0x40,0x10);
                    }
                    else {
                      rightEdgeX = ((uint16_t *)ScreenOriginX)[row] - smoothBR;
                      sqRight = *(int *)(&mapSquareBottomY[sq]);
                      gfx_02.seg = *(uint16_t *)
                                    ((char *)0x28ed2 + bldIndex * 0xc);
                      gfx_02.ofs = *(uint16_t *)
                                    ((char *)0x28ed0 + bldIndex * 0xc);
                      blit_gradientLine(gfx_02,*(int *)(&mapSquareRightX[sq]),
                                          ((uint16_t *)ScreenOriginY)[row] - smoothTR,
                                          rowEdge[row + -1],sqRight,rightEdgeX,rowEdge[row],
                                          &((brect_t *)BlitRects)->x,rowEdge[row + -1],
                                          (char)sqRight,(char)rightEdgeX,rowEdge[row],0x40,0x10,0);
                    }
                  }
                  if (((*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 16) & 4) != 0) ||
                     (((*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 16) & 1) != 0 && (row != 0)))) {
                    bottomEdgeY = ((uint16_t *)ScreenOriginY)[row] - smoothTR;
                    sqRight = *(int *)(&mapSquareRightX[sq]);
                    gfx_03.seg = *(uint16_t *)
                                  ((char *)0x28ed2 + bldIndex * 0xc);
                    gfx_03.ofs = *(uint16_t *)
                                  ((char *)0x28ed0 + bldIndex * 0xc);
                    blit_gradientLine(gfx_03,*(int *)(&mapSquareLeftX[sq]),
                                        ((uint16_t *)ScreenOriginY)[row] - smoothTL,
                                        rowEdge[row + -1],sqRight,bottomEdgeY,rowEdge[row + -1],
                                        &((brect_t *)BlitRects)->x,rowEdge[row + -1],
                                        (char)sqRight,(char)bottomEdgeY,rowEdge[row + -1],0x40,0x10,0)
                    ;
                  }
                }
              }
            }
            else {
              printf("Bad House # %d \r",bldIndex);
              biosReadKey();
            }
          }
        }
      }
    }
    GGameState = 0x25;
    if (DebugVerbose != false) {
      printf("%d \r",GGameState);
    }
    constr_drawSquare(0x440,0x2410,0x10);
    openCount = 0;
    blockedCount = 0;
    for (sq = rowMapSquareFirst[0]; (int)sq < (int)rowMapSquareEnd[0]; sq = sq + 1)
    {
      if ((0xb < *(int *)(&mapSquareRightX[sq])) && (*(int *)(&mapSquareLeftX[sq]) < 0xdf)) {
        sqCol = *(uint16_t *)(&mapSquareColumn[sq]);
        cornerBLval = constr_sampleCorner(sqCol,-1,(int *)&cornerBL,0xff,(char)&cornerBL);
        cornerBRval = constr_sampleCorner(sqCol + 1,-1,(int *)&cornerBR,0xff,(char)&cornerBR);
        flagsBelow = constr_getFlagsAtOffset(sqCol,-1);
        flagsByte = (byte)flagsBelow;
        interpBase = ScreenOriginY[0] - cornerBLval;
        sqRight2 = *(int *)(&mapSquareRightX[sq]);
        sqRight = *(int *)(&mapSquareLeftX[sq]);
        for (drawX = *(int *)(&mapSquareLeftX[sq]); drawX <= *(int *)(&mapSquareRightX[sq]);
            drawX = drawX + 1) {
          if ((0xb < drawX) && (drawX < 0xdf)) {
            *(int *)((drawX + -0xc) * 2 + 0x34c) =
                 interpBase + ((cornerBLval - cornerBRval) * (drawX - *(int *)(&mapSquareLeftX[sq]))) /
                         (row - sqRight);
            *(int *)((drawX + -0xc) * 2 + 0x1a6) = -(cornerBLval - cornerBRval);
            if ((flagsBelow & 3) == 0) {
              *(uint16_t *)((drawX + -0xc) * 2) = 1;
            }
            else {
              *(uint16_t *)((drawX + -0xc) * 2) = 0;
              if ((flagsBelow & 3) != 0) {
                blockedCount = blockedCount + 1;
              }
              openCount = openCount + 1;
            }
          }
        }
      }
    }
    if (AgntClearFlag != false) {
      agnt_clear();
      AgntClearFlag = false;
    }
    GAnimPlaying = 1;
    GGameState = 0x26;
    if (DebugVerbose != false) {
      printf("%d \r",GGameState);
    }
    savedDstSeg = TextBlitDstSeg;
    segWord = 0x2410;
    TextBlitDstSeg = BlitRects[0].seg;
    TextBlitX = 0xb6;
    TextBlitY = 10;
    if (GameRunning == false) {
      blitColour = 0xe0;
      term = 0x3f;
      fontSegLo = (undefined1)Font02.seg;
      fontSegHi = (undefined1)(Font02.seg >> 8);
      fontOfsLo = (undefined1)Font02.ofs;
      fontOfsHi = (undefined1)(Font02.ofs >> 8);
      alignRes = alignUp4(GfxRndSeed);
      text = stsprintf(buf,(char *)CONCAT22(0x76b,_SS),
                           (char *)CONCAT13((char)(alignRes >> 8),CONCAT12((char)alignRes,0x2410)),0x10);
      blitText(text,(byte *)CONCAT13(fontOfsHi,CONCAT12(fontOfsLo,segWord)),CONCAT11(fontSegHi,fontSegLo),term
                   ,(char)segWord,fontOfsLo,fontSegLo,term,blitColour);
    }
    TextBlitDstSeg = savedDstSeg;
    agnt_freeAudioCuts();
    GGameState = 0x27;
    if (DebugVerbose != false) {
      printf("x:%d y:%d  %x %x %x %x   %x %x %x %x    \r");
    }
    attact_drawAverageBar();
  }
  else {
    constr_drawTiles();
    ovc13_drawTerrainPanel();
    attact_drawAverageBar();
  }
  return;
}



/* 36ce:1db4 */

/* Blits the two dirty rects with mouse save/restore and frees the staging block. */

void __cdecl16far constr_flushDirtyRects(void)

{
  void *pvVar1;
  uint16_t dxSeg;         /* the segment the image holds in DX at entry */
  far_t ptr;
  far_t handle;
  
  pvVar1 = stshAlloc(0xfa0f);
  ptr.seg = dxSeg;
  ptr.ofs = (uint16_t)pvVar1;
  alignToSeg(ptr);
  miceRestoreArea((brect_t *)BlitRects,0);
  miceRestoreArea((brect_t *)(BlitRects + 3),0);
  constr_drawPieceIcons();
  miceBlitRect((brect_t *)BlitRects,0);
  blitRect((brect_t *)BlitRects,0);
  miceUpdate();
  miceBlitRect((brect_t *)(BlitRects + 3),0);
  blitRect((brect_t *)(BlitRects + 3),0);
  BlitRects[3].seg = 0xa000;
  BlitRects[0].seg = 0xa000;
  handle.seg = dxSeg;
  handle.ofs = (uint16_t)pvVar1;
  stshFree(handle);
  return;
}



/* 36ce:1e76 */

/* [R4] calls blitRect */

void __cdecl16far constr_redrawTiles(void)

{
  void *pvVar1;
  uint16_t dxSeg;         /* the segment the image holds in DX at entry */
  far_t ptr;
  far_t handle;
  
  pvVar1 = stshAlloc(0xfa0f);
  ptr.seg = dxSeg;
  ptr.ofs = (uint16_t)pvVar1;
  alignToSeg(ptr);
  miceRestoreArea((brect_t *)(BlitRects + 3),0);
  constr_drawTiles();
  miceBlitRect((brect_t *)(BlitRects + 3),0);
  blitRect((brect_t *)(BlitRects + 3),0);
  miceUpdate();
  BlitRects[3].seg = 0xa000;
  handle.seg = dxSeg;
  handle.ofs = (uint16_t)pvVar1;
  stshFree(handle);
  return;
}



/* 36ce:1efc */

/* [R4] calls blitRect */

void __cdecl16far constr_drawBuildScreen(void)

{
  void *pvVar1;
  uint16_t dxSeg;         /* the segment the image holds in DX at entry */
  far_t ptr;
  far_t handle;
  
  pvVar1 = stshAlloc(0xfa0f);
  ptr.seg = dxSeg;
  ptr.ofs = (uint16_t)pvVar1;
  alignToSeg(ptr);
  GGameState = 0x22;
  constr_drawPieceIcons();
  GGameState = 0x23;
  blitRect((brect_t *)BlitRects,0);
  blitRect((brect_t *)(BlitRects + 3),0);
  BlitRects[3].seg = 0xa000;
  BlitRects[0].seg = 0xa000;
  handle.seg = dxSeg;
  handle.ofs = (uint16_t)pvVar1;
  stshFree(handle);
  return;
}



/* 36ce:1f99 */

/* WARNING: Type propagation algorithm not settling */
/* [R4] calls ovr_blitGfxRect */

void __cdecl16far constr_drawTiles(void)

{
  uint16_t gfxSeg;
  far_t gfx;
  far_t gfx_00;
  far_t gfx_01;
  far_t gfx_02;
  far_t gfx_03;
  far_t gfx_04;
  far_t gfx_05;
  far_t gfx_06;
  far_t gfx_07;
  bool textArenaDrawn;
  byte flagsLo;
  byte highlightLo;
  uint tileFlags;
  uint piece;
  uint fillPiece;
  uint mapFlagRes;
  undefined1 extraout_AH;
  int textDy;
  int sideOfs;
  undefined1 extraout_AH_00;
  int dy;
  uint16_t sq;
  uint16_t column;
  uint16_t colIndex;
  far_t gfx_08;
  far_t gfx_09;
  far_t gfx_10;
  far_t gfx_11;
  ulong packWord;
  far_t dst_00;
  ulong packed;
  uint fillColor;
  int avgDy;
  uint8_t cornerBR;
  uint8_t cornerBL;
  uint8_t cornerTR;
  uint8_t cornerTL;
  int smoothBR;
  int smoothBL;
  int smoothTR;
  int smoothTL;
  int smoothRight;
  int smoothLeft;
  int bldIndex;
  uint8_t bandY[4];   /* per-band Y offsets, F_SCOPY'd from 2410:074f */
  int scrollOfs;
  uint rowBase;
  
  dst_00.seg = _SS;
  dst_00.ofs = (uint16_t)bandY;
  memcpy((char *)(dst_00).ofs, (char *)(far_from_u32((uint32_t)(0x2410074f))).ofs, (6));
  textArenaDrawn = draw_textArena();
  if (textArenaDrawn) {
    scrollOfs = GfxRndSeed * 6 >> 6;
    if (0xee < 0x166 - scrollOfs) {
      (*(uint8_t *)((uint8_t *)&(gfx_02.seg))) =
           (char)((uint16_t *)&l1Cut1Seg)[((uint)seasonGroupBase + (uint)GSeason) * 4];
      gfx_02.ofs = ((uint16_t *)&l1Cut1Ofs)[((uint)seasonGroupBase + (uint)GSeason) * 4];
      (*(uint8_t *)((uint8_t *)&(gfx_02.seg) + 1)) =
           (char)((uint)((uint16_t *)&l1Cut1Seg)[((uint)seasonGroupBase + (uint)GSeason) * 4] >> 8
                 );
      blitGfxRect(gfx_02,0xef - scrollOfs,7,(brect_t *)(BlitRects + 3),0x10,true,0,0,0,0,0,0);
    }
    if (0x167 - scrollOfs < 0x135) {
      (*(uint8_t *)((uint8_t *)&(gfx_03.seg))) =
           (char)((uint16_t *)&l1Cut3Seg)[((uint)seasonGroupBase + (uint)GSeason) * 4];
      gfx_03.ofs = ((uint16_t *)&l1Cut3Ofs)[((uint)seasonGroupBase + (uint)GSeason) * 4];
      (*(uint8_t *)((uint8_t *)&(gfx_03.seg) + 1)) =
           (char)((uint)((uint16_t *)&l1Cut3Seg)[((uint)seasonGroupBase + (uint)GSeason) * 4] >> 8
                 );
      blitGfxRect(gfx_03,0x22f - scrollOfs,7,(brect_t *)(BlitRects + 3),0x10,true,0,0,0,0,0,0);
    }
    driver_fillRect(0xef,0x1d,0x134,0x24,0xf0,BlitRects[3].seg,0,0,0,0,0);
    constr_recomputeSmoothPrev();
    for (dy = 2; sq = rowBandSquareFirst[0], -1 < dy; dy = dy + -1) {
      for (sq = ((uint16_t *)rowBandSquareFirst)[dy];
          (int)sq < (int)((uint16_t *)rowBandSquareEnd)[dy]; sq = sq + 1) {
        column = ((uint16_t *)squareColumn)[sq];
        smoothTL = constr_sampleCorner(column,dy + -1,(int *)&cornerTL,0,0);
        smoothTL = smoothTL / 3;
        smoothTR = constr_sampleCorner(column + 1,dy + -1,(int *)&cornerTR,0,0);
        smoothTR = smoothTR / 3;
        smoothBL = constr_sampleCorner(column,dy,(int *)&cornerBL,0,0);
        smoothBL = smoothBL / 3;
        smoothBR = constr_sampleCorner(column + 1,dy,(int *)&cornerBR,0,0);
        smoothBR = smoothBR / 3;
        tileFlags = constr_getFlagsAtOffset(column,dy);
        flagsLo = (byte)tileFlags;
        if ((tileFlags & 4) == 0) {
          if ((int)column < 0) {
            packed = CONCAT22(1,tileFlags) & 0xffff00ff;
            packWord = (ulong)CONCAT12(cornerBL,cornerTR) & 0xffff00ff;
            piece = constr_compute1(cornerTL,(uint8_t)packWord,(uint8_t)(packWord >> 0x10),(byte)packed,(byte)(packed >> 0x10),0,0,0);
            ovc07_fillTriangle(((uint16_t *)SquareTopY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBL,((uint16_t *)SquareLeftX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTL,((uint16_t *)SquareRightX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTR,piece & 0xff,BlitRects + 3,(char)((uint16_t *)SquareLeftX)[sq],0,0,0,0,0);
            piece = constr_compute1(cornerBL,cornerBR,cornerTR,flagsLo,2,0,0,0);
            ovc07_fillTriangle(((uint16_t *)SquareTopY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBL,((uint16_t *)SquareBottomY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBR,((uint16_t *)SquareRightX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTR,piece & 0xff,BlitRects + 3,(char)((uint16_t *)SquareBottomY)[sq],0,0,0,0,0);
          }
          else {
            packWord = CONCAT22(2,piece) & 0xffff00ff;
            piece = constr_compute1(cornerBL,cornerBR,(uint8_t)cornerTR,(byte)packWord,(byte)(packWord >> 0x10),0,0,0);
            ovc07_fillTriangle(((uint16_t *)SquareTopY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBL,((uint16_t *)SquareBottomY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBR,((uint16_t *)SquareRightX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTR,piece & 0xff,BlitRects + 3,(char)((uint16_t *)SquareBottomY)[sq],0,0,0,0,0);
            piece = constr_compute1(cornerTL,cornerTR,cornerBL,flagsLo,1,0,0,0);
            ovc07_fillTriangle(((uint16_t *)SquareTopY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBL,((uint16_t *)SquareLeftX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTL,((uint16_t *)SquareRightX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTR,piece & 0xff,BlitRects + 3,(char)((uint16_t *)SquareLeftX)[sq],0,0,0,0,0);
          }
        }
        else if ((int)column < 0) {
          packWord = CONCAT22(1,piece) & 0xffff00ff;
          piece = constr_compute1(cornerBL,cornerBR,cornerTL,(byte)packWord,(byte)(packWord >> 0x10),0,0,0);
          ovc07_fillTriangle(((uint16_t *)SquareTopY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBL,((uint16_t *)SquareBottomY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBR,((uint16_t *)SquareLeftX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTL,piece & 0xff,BlitRects + 3,(char)((uint16_t *)SquareBottomY)[sq],0,0,0,0,0);
          piece = constr_compute1(cornerTL,cornerTR,cornerBR,flagsLo,2,0,0,0);
          ovc07_fillTriangle(((uint16_t *)SquareBottomY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBR,((uint16_t *)SquareLeftX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTL,((uint16_t *)SquareRightX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTR,piece & 0xff,BlitRects + 3,(char)((uint16_t *)SquareLeftX)[sq],0,0,0,0,0);
        }
        else {
          packed = CONCAT22(2,piece) & 0xffff00ff;
          packWord = (ulong)CONCAT12(cornerBR,cornerTR) & 0xffff00ff;
          piece = constr_compute1(cornerTL,(uint8_t)packWord,(uint8_t)(packWord >> 0x10),(byte)packed,(byte)(packed >> 0x10),0,0,0);
          ovc07_fillTriangle(((uint16_t *)SquareBottomY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBR,((uint16_t *)SquareLeftX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTL,((uint16_t *)SquareRightX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTR,piece & 0xff,BlitRects + 3,(char)((uint16_t *)SquareLeftX)[sq],0,0,0,0,0);
          piece = constr_compute1(cornerBL,cornerBR,cornerTL,flagsLo,1,0,0,0);
          ovc07_fillTriangle(((uint16_t *)SquareTopY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBL,((uint16_t *)SquareBottomY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBR,((uint16_t *)SquareLeftX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTL,piece & 0xff,BlitRects + 3,(char)((uint16_t *)SquareBottomY)[sq],0,0,0,0,0);
        }
      }
      for (sq = ((uint16_t *)rowBandSquareFirst)[dy];
          (int)sq < (int)((uint16_t *)rowBandSquareEnd)[dy]; sq = sq + 1) {
        column = ((uint16_t *)squareColumn)[sq];
        highlightLo = constr_setHighlightAtOffset(column,dy,0);
        bldIndex = CONCAT11(extraout_AH,highlightLo);
        if (bldIndex != 0) {
          smoothTL = constr_sampleCorner(column,dy + -1,(int *)&cornerTL,0,0);
          smoothTL = smoothTL / 3;
          smoothBL = constr_sampleCorner(column,dy,(int *)&cornerBL,0,0);
          smoothBL = smoothBL / 3;
          if (*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 13) < 2) {
            smoothTR = constr_sampleCorner(column + 1,dy + -1,(int *)&cornerTR,0,0);
            smoothTR = smoothTR / 3;
            smoothBR = constr_sampleCorner(column + 1,dy,(int *)&cornerBR,0,0);
            smoothBR = smoothBR / 3;
          }
          else if (*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 13) < 3) {
            smoothTR = constr_sampleCorner(column + 2,dy + -1,(int *)&cornerTR,0,0);
            smoothTR = smoothTR / 3;
            smoothBR = constr_sampleCorner(column + 2,dy,(int *)&cornerBR,0,0);
            smoothBR = smoothBR / 3;
          }
          else {
            smoothTR = constr_sampleCorner(column + 4,dy + -1,(int *)&cornerTR,0,0);
            smoothTR = smoothTR / 3;
            smoothBR = constr_sampleCorner(column + 4,dy,(int *)&cornerBR,0,0);
            smoothBR = smoothBR / 3;
          }
          avgDy = smoothBL + smoothTL + smoothTR + smoothBR >> 2;
          rowBase = (uint)*(byte *)(dy + 0x73e);
          if ((int)(smoothTL - rowBase) < (int)(smoothTR - rowBase)) {
            textDy = smoothTL - rowBase;
          }
          else {
            textDy = smoothTR - rowBase;
          }
          if (avgDy < textDy) {
            if ((int)(smoothTL - rowBase) < (int)(smoothTR - rowBase)) {
              avgDy = smoothTL - rowBase;
            }
            else {
              avgDy = smoothTR - rowBase;
            }
          }
          if (*(char *)((uint8_t *)&BuildingTypes[bldIndex] + 16) == '\0') {
            if ((*(uint *)((uint8_t *)&BuildingTypes[bldIndex] + 19) & 0x20) == 0) {
              sideOfs = bldIndex * 0xc + ((uint16_t *)squareSide)[sq] * 4;
              if (((*(int *)(sideOfs + 0x4230) == 0 && *(int *)(sideOfs + 0x4232) == 0) || (1 < dy)) ||
                 (7 < HighlightLevel)) {
                sideOfs = bldIndex * 0xc + ((uint16_t *)squareSide)[sq] * 4;
                (*(uint8_t *)((uint8_t *)&(gfx_06.seg))) =
                     (char)*(uint16_t *)
                            ((char *)0x28ed2 + sideOfs);
                gfx_06.ofs = *(uint16_t *)
                              ((char *)0x28ed0 + sideOfs);
                (*(uint8_t *)((uint8_t *)&(gfx_06.seg) + 1)) =
                     (char)((uint)*(uint16_t *)
                                   ((char *)0x28ed2 + sideOfs) >> 8);
                blitGfxRect(gfx_06,((uint16_t *)SquareLeftX)[sq],(uint)*(byte *)(dy + 0x74b) - avgDy,(brect_t *)(BlitRects + 3),0x10,bandY[2 - dy],0,0,0,0,0,0);
              }
              else {
                sideOfs = bldIndex * 0xc + ((uint16_t *)squareSide)[sq] * 4;
                gfxSeg = *(uint16_t *)(sideOfs + 0x4232);
                (*(uint8_t *)((uint8_t *)&(gfx_05.seg))) = (char)gfxSeg;
                gfx_05.ofs = *(uint16_t *)(sideOfs + 0x4230);
                (*(uint8_t *)((uint8_t *)&(gfx_05.seg) + 1)) = (char)((uint)gfxSeg >> 8);
                blitGfxRect(gfx_05,((uint16_t *)SquareLeftX)[sq],(uint)*(byte *)(dy + 0x74b) - avgDy,(brect_t *)(BlitRects + 3),0x10,bandY[2 - dy],0,0,0,0,0,0);
                if (1 < HighlightLevel) {
                  sideOfs = bldIndex * 0xc + ((uint16_t *)squareSide)[sq] * 4;
                  gfx_08.seg = *(uint16_t *)
                                ((char *)0x28ed2 + sideOfs);
                  gfx_08.ofs = *(uint16_t *)
                                ((char *)0x28ed0 + sideOfs);
                  gfxRlePrepare(gfx_08,((uint16_t *)SquareLeftX)[sq],(uint)*(byte *)(dy + 0x74b) - avgDy,&((brect_t *)(BlitRects + 3))->x,'\x10',bandY[2 - dy],0x5e,0,0,HighlightLevel * 0xff >> 3,0,0,0);
                }
              }
            }
            else {
              sideOfs = bldIndex * 0xc + (uint)GSeason * 4;
              (*(uint8_t *)((uint8_t *)&(gfx_04.seg))) =
                   (char)*(uint16_t *)
                          ((char *)0x28ed2 + sideOfs);
              gfx_04.ofs = *(uint16_t *)
                            ((char *)0x28ed0 + sideOfs);
              (*(uint8_t *)((uint8_t *)&(gfx_04.seg) + 1)) =
                   (char)((uint)*(uint16_t *)
                                 ((char *)0x28ed2 + sideOfs) >> 8);
              blitGfxRect(gfx_04,((uint16_t *)SquareLeftX)[sq],(uint)*(byte *)(dy + 0x74b) - avgDy,(brect_t *)(BlitRects + 3),0x10,bandY[2 - dy],0,0,0,0,0,0);
            }
          }
          else {
            if ((*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 16) & 10) != 0) {
              if (((uint16_t *)SquareLeftX)[sq] == ((uint16_t *)SquareTopY)[sq]) {
                gfx.seg = *(uint16_t *)
                           ((char *)0x28ed6 + bldIndex * 0xc);
                gfx.ofs = *(uint16_t *)
                           ((char *)0x28ed4 + bldIndex * 0xc);
                blit_gradientV(gfx,((uint16_t *)SquareLeftX)[sq],(uint)*(byte *)(dy + 0x74b) - smoothTL,bandY[2 - dy],(uint)*(byte *)(dy + 0x74c) - smoothBL,bandY[1 + dy],(brect_t *)(BlitRects + 3),0x2410,(char)((uint16_t *)SquareLeftX)[sq],0,0,0,0,0,0)
                ;
              }
              else {
                gfx_09.seg = *(uint16_t *)
                              ((char *)0x28ed2 + bldIndex * 0xc);
                gfx_09.ofs = *(uint16_t *)
                              ((char *)0x28ed0 + bldIndex * 0xc);
                blit_gradientLine(gfx_09,((uint16_t *)SquareLeftX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTL,bandY[2 - dy],((uint16_t *)SquareTopY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBL,bandY[1 + dy],&((brect_t *)(BlitRects + 3))->x,bandY[2 - dy],0x2410,0,0,0,0,0);
              }
            }
            if ((*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 16) & 8) != 0) {
              if (((uint16_t *)SquareBottomY)[sq] == ((uint16_t *)SquareRightX)[sq]) {
                gfx_00.seg = *(uint16_t *)
                              ((char *)0x28ed6 + bldIndex * 0xc);
                gfx_00.ofs = *(uint16_t *)
                              ((char *)0x28ed4 + bldIndex * 0xc);
                blit_gradientV(gfx_00,((uint16_t *)SquareRightX)[sq],(uint)*(byte *)(dy + 0x74b) - smoothTR,bandY[2 - dy],(uint)*(byte *)(dy + 0x74c) - smoothBR,bandY[1 + dy],(brect_t *)(BlitRects + 3),0x2410,(char)((uint16_t *)SquareRightX)[sq],0,0,0,0,0,0);
              }
              else {
                gfx_10.seg = *(uint16_t *)
                              ((char *)0x28ed2 + bldIndex * 0xc);
                gfx_10.ofs = *(uint16_t *)
                              ((char *)0x28ed0 + bldIndex * 0xc);
                blit_gradientLine(gfx_10,((uint16_t *)SquareRightX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTR,bandY[2 - dy],((uint16_t *)SquareBottomY)[sq],((uint16_t *)RowScreenX)[dy] - smoothBR,bandY[1 + dy],&((brect_t *)(BlitRects + 3))->x,bandY[2 - dy],0x2410,0,0,0,0,0);
              }
            }
            if (((*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 16) & 4) != 0) ||
               (((*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 16) & 1) != 0 && (dy != 0)))) {
              gfx_11.seg = *(uint16_t *)
                            ((char *)0x28ed2 + bldIndex * 0xc);
              gfx_11.ofs = *(uint16_t *)
                            ((char *)0x28ed0 + bldIndex * 0xc);
              blit_gradientLine(gfx_11,((uint16_t *)SquareLeftX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTL,bandY[2 - dy],((uint16_t *)SquareRightX)[sq],((uint16_t *)RowScreenY)[dy] - smoothTR,bandY[2 - dy],&((brect_t *)(BlitRects + 3))->x,bandY[2 - dy],0x2410,0,0,0,0,0);
            }
          }
        }
      }
    }
    for (; colIndex = rowBandSquareFirst[0], (int)sq < (int)rowBandSquareEnd[0]; sq = sq + 1)
    {
      if ((0xee < (int)((uint16_t *)SquareRightX)[sq]) &&
         ((int)((uint16_t *)SquareLeftX)[sq] < 0x135)) {
        column = ((uint16_t *)squareColumn)[sq];
        cornerTL = constr_getCellAtOffset(column,-2);
        cornerTR = constr_getCellAtOffset(column + 1,-2);
        smoothLeft = constr_sampleCorner(column,-1,(int *)&cornerBL,0,0);
        smoothLeft = smoothLeft / 3;
        smoothRight = constr_sampleCorner(column + 1,-1,(int *)&cornerBR,0,0);
        smoothRight = smoothRight / 3;
        tileFlags = constr_getFlagsAtOffset(column,-1);
        flagsLo = (byte)tileFlags;
        if ((tileFlags & 4) == 0) {
          fillColor = constr_compute2(cornerBL,cornerBR,cornerTR,flagsLo,2);
          fillColor = fillColor & 0xff;
          ovc07_fillTriangle(((uint16_t *)SquareLeftX)[sq],RowScreenY[0] - smoothLeft,((uint16_t *)SquareRightX)[sq],RowScreenY[0] - smoothRight,((uint16_t *)SquareRightX)[sq],0x36,fillColor,BlitRects + 3,(char)((uint16_t *)SquareRightX)[sq],0,0,0,0,0);
          fillPiece = constr_compute2(cornerTL,cornerTR,cornerBL,flagsLo,1);
          ovc07_fillTriangle(((uint16_t *)SquareLeftX)[sq],RowScreenY[0] - smoothLeft,((uint16_t *)SquareLeftX)[sq],0x36,((uint16_t *)SquareRightX)[sq],0x36,fillPiece & 0xff,BlitRects + 3,(char)((uint16_t *)SquareLeftX)[sq],0,0,0,0,0);
        }
        else {
          fillColor = constr_compute2(cornerBL,cornerBR,cornerTL,flagsLo,1);
          fillColor = fillColor & 0xff;
          ovc07_fillTriangle(((uint16_t *)SquareLeftX)[sq],RowScreenY[0] - smoothLeft,((uint16_t *)SquareRightX)[sq],RowScreenY[0] - smoothRight,((uint16_t *)SquareLeftX)[sq],0x36,fillColor,BlitRects + 3,(char)((uint16_t *)SquareRightX)[sq],0,0,0,0,0);
          fillPiece = constr_compute2(cornerTL,cornerTR,cornerBR,flagsLo,2);
          ovc07_fillTriangle(((uint16_t *)SquareRightX)[sq],RowScreenY[0] - smoothRight,((uint16_t *)SquareLeftX)[sq],0x36,((uint16_t *)SquareRightX)[sq],0x36,fillPiece & 0xff,BlitRects + 3,(char)((uint16_t *)SquareLeftX)[sq],0,0,0,0,0);
        }
        mapFlagRes = constr_checkPlacement(column + GfxRndSeed,GfxRndSeed2);
        if ((char)mapFlagRes != '\0') {
          ovc07_clipAndDrawLine(((uint16_t *)SquareLeftX)[sq],RowScreenY[0] - smoothLeft,((uint16_t *)SquareRightX)[sq],RowScreenY[0] - smoothRight,(char)fillColor + 0xff,(brect_t *)(BlitRects + 3),0);
        }
      }
    }
    for (; (int)colIndex < (int)rowBandSquareEnd[0]; colIndex = colIndex + 1) {
      sq = ((uint16_t *)squareColumn)[colIndex];
      highlightLo = constr_setHighlightAtOffset(sq,0,0);
      bldIndex = CONCAT11(extraout_AH_00,highlightLo);
      if ((*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 16) & 2) != 0) {
        smoothLeft = constr_sampleCorner(sq,-1,(int *)&cornerBL,0,0);
        smoothLeft = smoothLeft / 3;
        gfx_01.seg = *(uint16_t *)
                      ((char *)0x28ed6 + bldIndex * 0xc);
        gfx_01.ofs = *(uint16_t *)
                      ((char *)0x28ed4 + bldIndex * 0xc);
        blit_gradientV(gfx_01,((uint16_t *)SquareLeftX)[colIndex],(uint)rowBandOrigin[0] - smoothLeft,6,0x27,6,(brect_t *)(BlitRects + 3),0x2410,(char)((uint16_t *)SquareLeftX)[colIndex],0,0,0,0,0,0);
      }
      if ((*(byte *)((uint8_t *)&BuildingTypes[bldIndex] + 16) & 1) != 0) {
        (*(uint8_t *)((uint8_t *)&(gfx_07.seg))) =
             (char)*(uint16_t *)
                    ((char *)0x28eda + bldIndex * 0xc);
        gfx_07.ofs = *(uint16_t *)
                      ((char *)0x28ed8 + bldIndex * 0xc);
        (*(uint8_t *)((uint8_t *)&(gfx_07.seg) + 1)) =
             (char)((uint)*(uint16_t *)
                           ((char *)0x28eda + bldIndex * 0xc) >> 8);
        blitGfxRect(gfx_07,((uint16_t *)SquareLeftX)[colIndex],51,(brect_t *)(BlitRects + 3),0x10,bandY[2],0,0,0,0,0,0);
      }
    }
  }
  else {
    ovc13_drawCells();
  }
  return;
}



/* 36ce:306b */

/* [R6] touches GMapFlags, GMapCells */

uint __cdecl16far constr_checkPlacement(int x,int y)

{
  /* Re-derived: validates a 2x1 placement cell.  Returns 1 only when in bounds, both
     map-flag words have their low two bits clear, and the two GMapCells heights differ by
     less than 9; otherwise sets placementStatus (2 out of bounds, 1 blocked) and returns 0.
     The exported `AH & 0xff00` / `CONCAT11(<high byte>,1)` returns were stale-AH artifacts:
     the high byte is (byte)((max-min) >> 8) with max-min in 0..255, i.e. provably 0. */
  short *flagPtr;
  int cellA;
  int cellB;
  int cellLo;

  if ((((x < 0) || (y < 0)) || (0x93 < x + 1)) || (0x3b < y + 1)) {
    placementStatus = 2;
    return 0;
  }
  flagPtr = (short *)(x * 2);
  if (((*(short (*) [60] [148])GMapFlags)[y][x] & 3U) == 0) {
    flagPtr = (*(short (*) [60] [148])GMapFlags)[y] + x;
    if ((flagPtr[0x94] & 3U) == 0) {
      cellA = (int)(char)(*(byte (*) [59] [148])GMapCells)[y + 1][x];
      cellB = (int)(char)(*(byte (*) [59] [148])GMapCells)[y + 1][x + 1];
      cellLo = cellA;
      if (cellB < cellA) {
        cellLo = cellB;
      }
      if (cellA < cellB) {
        cellA = cellB;
      }
      if (cellA - cellLo < 9) {
        placementStatus = 3;
        return 1;
      }
      return 0;
    }
  }
  placementStatus = 1;
  return 0;
}



/* 36ce:3172 */

/* [R6] touches GMapFlags, GMapCells */

uint __cdecl16far constr_placementQuality(int x,int y)

{
  /* Re-derived (36ce:3172): 4x4 placement quality.  0 when the cell or any of its eight
     neighbours has the low two map-flag bits set, 1 when one of the two mask tests below is
     set, otherwise 2/3/4 by how far the two computed edge values are from 0xfa/0xf5.  Every
     return site writes only AL and the function contains no `mov ah`, so the exported
     the CONCAT11 high bytes and extraout_AH locals were noise. */
  short (*flags) [60] [148];
  uint cellFlags;
  uint neighbourFlags;
  byte cornerA;
  byte cornerB;
  byte cornerA_00;
  byte cornerB_00;
  byte edgeA;
  byte edgeB;

  flags = (short (*) [60] [148])GMapFlags;
  cellFlags = (*flags)[y][x];
  if ((cellFlags & 3) != 0) {
    return 0;
  }
  neighbourFlags = flags[-1][y + 0x3a][x + 0x93] | flags[-1][y + 0x3b][x] |
                   flags[-1][y + 0x3b][x + 1] | flags[-1][y + 0x3b][x + 0x93] |
                   (*flags)[y][x + 1] | (*flags)[y][x + 0x93] | (*flags)[y + 1][x] |
                   (*flags)[y + 1][x + 1];
  if ((neighbourFlags & 3) != 0) {
    return 1;
  }
  cornerA = (*(byte (*) [59] [148])GMapCells)[y + 1][x];
  cornerB = (*(byte (*) [59] [148])GMapCells)[y + 1][x + 1];
  cornerA_00 = (*(byte (*) [59] [148])GMapCells)[y][x];
  cornerB_00 = (*(byte (*) [59] [148])GMapCells)[y][x + 1];
  if ((cellFlags & 4) == 0) {
    edgeB = driver_compute2(cornerA_00,cornerB_00,cornerB);
    edgeA = driver_compute2(cornerA,cornerB,cornerA_00);
  }
  else {
    edgeB = driver_compute2(cornerA_00,cornerB_00,cornerA);
    edgeA = driver_compute2(cornerA,cornerB,cornerB_00);
  }
  if ((edgeB < 0xfa) && (edgeA < 0xfa)) {
    if ((edgeB < 0xf5) && (edgeA < 0xf5)) {
      return 2;
    }
    return 3;
  }
  return 4;
}


