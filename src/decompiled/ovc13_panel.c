/*
 * ovc13_panel.c - recovered from STRONG.EXE
 * memory block: OVC13_panel.c
 * range: 3d16:0000 - 3d16:1f4f
 * functions: 20
 */
#include "recovered.h"


/* 3d16:0000 */
void __cdecl16far ovc13_blitAnimFrame(void)

{
  far_t gfx;
  
  if (GMenuFlag == '\0') {
    blitFrameTickHi = *(uint16_t far *)((uint8_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs) +  2);
    blitFrameTickLo = *(uint16_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs)   /* hand fix: the offset half is the address, not the far_t far */;
    if (5 < BlitFrame) {
      BlitFrame = 0;
    }
    gfx.seg = ((uint16_t *)&blitFrameSeg)[(uint)BlitFrame * 2];
    gfx.ofs = ((uint16_t *)&blitFrameOfs)[(uint)BlitFrame * 2];
    blitLoadRleGfx(gfx,far_from_u32((uint32_t)(0xa000db93)),0);
    BlitFrame = BlitFrame + 1;
  }
  return;
}


/* 3d16:005b */
void __cdecl16far ovc13_flashPalette(void)

{
  undefined1 stk_ffe2;   /* stack slot ffe2 */
  far_t dst;
  far_t dst_00;
  ulong *elapsed;           /* the tick delta since the flash started */
  int dxVal;              /* the value the image carries in DX */
  uint8_t *paletteOfs;
  uint8_t paletteSeg;
  uint16_t tickSeg;         /* the segment of the flash start tick */
  uint8_t flashPalette1;
  uint8_t flashPalette2;
  uint8_t rect;
  
  dst.seg = _SS;
  dst.ofs = (uint16_t)&stk_ffe2;
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x24100846))).ofs, (18));
  dst_00.seg = _SS;
  dst_00.ofs = (uint16_t)&rect;
  memcpy((char *)(dst_00).ofs, (char *)(far_from_u32((uint32_t)(0x24100858))).ofs, (10));
  elapsed = attact_tickDelta(flashTickLo,CONCAT22(tickSeg,flashTickHi),0);
  if ((dxVal == 0) && (elapsed <= (byte *)__C0_ASM_CopyRight + 4)) {
    paletteOfs = (uint8_t *)0x0;
  }
  else {
    flashTickHi = *(uint16_t far *)((uint8_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs) +  2);
    flashTickLo = *(uint16_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs)   /* hand fix: the offset half is the address, not the far_t far */;
    FlashToggle = 1 - (FlashToggle != 0);
    paletteSeg = (uint8_t)_SS;
    vgaSetPalette(&stk_ffe2 + (uint)FlashToggle * 3,paletteSeg,0xef,1);
    vgaSetPalette(&flashPalette1 + (uint)FlashToggle * 3,paletteSeg,0xee,1);
    paletteOfs = &flashPalette2 + (uint)FlashToggle * 3;
    vgaSetPalette(paletteOfs,paletteSeg,0xeb,1);
  }
  if ((((noAnimBlit == 0x0) && (GPaused == '\0')) && (mapViewActive == '\x01')) &&
     ((elapsed = attact_tickDelta(blitFrameTickLo,CONCAT22(tickSeg,blitFrameTickHi),0),
      paletteOfs != (uint8_t *)0x0 || ((ulong *)((int)(uint32_t *)&_DATA + 3U) < elapsed)))) {
    miceRestoreArea((brect_t *)&rect,0);
    ovc13_blitAnimFrame();
    miceBlitRect((brect_t *)&rect,0);
  }
  return;
}


/* 3d16:0186 */

/* Reads the screen byte at (screenX, screenY) and returns it packed with the offset high byte. */

uint16_t __cdecl16far ovc13_readPixel(int16_t screenX,int16_t screenY,brect_t *surface)

{
  return CONCAT11((char)((uint)(screenY * 0x140) >> 8),*(undefined1 *)(screenX + screenY * 0x140));
}



/* 3d16:01a4 */

/* [R6] touches Seed_2000_d110, SCARRY2 */

int __cdecl16far ovc13_cellAt(int x,int y)

{
  int cellVal;              /* the map cell's value under the cursor */
  
  if ((((x + Seed_2000_d110 < 0x94) && (SCARRY2(x,Seed_2000_d110) == x + Seed_2000_d110 < 0)) &&
      (Seed_2000_d10e + y < 0x3c)) && (SCARRY2(Seed_2000_d10e,y) == Seed_2000_d10e + y < 0)) {
    cellVal = (int)(char)(*(byte (*) [59] [148])GMapCells)[Seed_2000_d10e + y][Seed_2000_d110 + x];
  }
  else {
    cellVal = 0;
  }
  return cellVal;
}



/* 3d16:01fb */

/* [R6] touches Seed_2000_d110, SCARRY2 */

short __cdecl16far ovc13_cellFlagsAt(int x,int y)

{
  short cellFlags;          /* the map cell's flag word under the cursor */
  
  if ((((x + Seed_2000_d110 < 0x94) && (SCARRY2(x,Seed_2000_d110) == x + Seed_2000_d110 < 0)) &&
      (Seed_2000_d10e + y < 0x3c)) && (SCARRY2(Seed_2000_d10e,y) == Seed_2000_d10e + y < 0)) {
    cellFlags = (*(short (*) [60] [148])GMapFlags)[Seed_2000_d10e + y][x + Seed_2000_d110];
  }
  else {
    cellFlags = 0;
  }
  return cellFlags;
}



/* 3d16:0255 */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* Draws the entity markers inside the panel grid without a type filter. */

void __cdecl16far ovc13_drawPanelEntitiesAll(void)

{
  /* Re-derived: the unfiltered twin of ovc13_drawPanelEntities - every entity is considered,
     with ovc13_unitPassesFilter as an extra gate.  The exported `AgntGs[<stack slot>].ai` read used an
     uninitialised local; the identical expression later in the loop reads the entity's
     base.gindex, which is what it means. */
  int rowY;
  int entX;
  int entY;
  uint entityIndex;
  uint16_t pixelResult;
  int xPix;
  int spanX;
  uint16_t usesResult;
  bool firstPart;
  bool inPanel;
  byte pixel;
  byte y;

  for (entityIndex = 0; entityIndex < EntityCount; entityIndex = entityIndex + 1) {
    entX = *(int *)((entity_t far *)Entities + entityIndex);
    entY = ((entity_t far *)Entities)[entityIndex].base.y;
    rowY = entY + 1;
    firstPart = (AGNT_FIELD(&(Entities)[entityIndex], base.entity, 1) != '\0') ||
                (AgntGs[(uint)((entity_t far *)Entities)[entityIndex].base.gindex].ai == '\0') ||
                (DebugVerbose != false) ||
                (((*(short (*) [60] [148])GMapFlags)[entY][entX] & 8U) != 0);
    inPanel = ((entX <= PanelGridX + 0x22) && (PanelGridY <= rowY) &&
               (rowY <= PanelGridY + 0xf));
    usesResult = 0;
    if (firstPart) {
      usesResult = ovc13_unitPassesFilter(entityIndex);
    }
    if (firstPart && ((char)usesResult != '\0') && (PanelGridX <= entX) && inPanel) {
      rowY = (rowY - PanelGridY) * 3 + 7;
      xPix = (entX - PanelGridX) * 2;
      spanX = xPix + 0xef;
      pixelResult = ovc13_readPixel(spanX,rowY,BlitRects + 3);
      pixel = (uint8_t)pixelResult;
      if (AGNT_FIELD(&(Entities)[entityIndex], base.entity, 1) == '\0') {
        if ((AGNT_WORD(&(Entities)[entityIndex], base.frames, 1) & 1) == 0) {
          if ((AGNT_FIELD(&(Entities)[entityIndex], base.flags32, 1) & 1) == 0) {
            if (((pixel != 0xef) && (pixel != 0xee)) && (pixel != 0xeb)) {
              if (AgntGs[(uint)((entity_t far *)Entities)[entityIndex].base.gindex].ai == '\0') {
                pixel = 0xff;
              }
              else {
                pixel = 0xea;
              }
            }
          }
          else {
            pixel = 0xee;
          }
        }
        else {
          pixel = 0xeb;
        }
      }
      else {
        pixel = 0xef;
      }
      y = (byte)rowY;
      driver_fillSpan(spanX,spanX,y,pixel,&((brect_t *)(BlitRects + 3))->x,0);
      driver_fillSpan(xPix + 0xf0,xPix + 0xf0,y,0xec,
                          &((brect_t *)(BlitRects + 3))->x,0);
    }
  }
  return;
}



/* 3d16:0472 */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* Draws the entities inside the panel grid onto the panel minimap. */

void __cdecl16far ovc13_drawPanelEntities(void)

{
  /* Re-derived: every entity inside the panel window becomes a short vertical bar coloured
     by its state, plus a one-pixel bar to its right. */
  int rowY;
  int entX;
  int entY;
  uint entIdx;
  int xPix;
  int spanX;
  uint16_t pixelResult;
  byte pixel;
  byte y;

  if (unitTypeFilter == -1) {
    for (entIdx = 0; entIdx < EntityCount; entIdx = entIdx + 1) {
      entX = *(int *)((entity_t far *)Entities + entIdx);
      entY = ((entity_t far *)Entities)[entIdx].base.y;
      rowY = entY + 1;
      if (((((AGNT_FIELD(&(Entities)[entIdx], base.entity, 1) != '\0') ||
            (AgntGs[(uint)((entity_t far *)Entities)[entIdx].base.gindex].ai == '\0')) ||
           (((*(short (*) [60] [148])GMapFlags)[entY][entX] & 8U) != 0)) &&
          ((PanelGridX <= entX && (entX <= PanelGridX + 0x22)))) &&
         ((PanelGridY <= rowY && (rowY <= PanelGridY + 0xf)))) {
        rowY = (rowY - PanelGridY) * 3 + 7;
        xPix = (entX - PanelGridX) * 2;
        spanX = xPix + 0xef;
        pixelResult = ovc13_readPixel(spanX,rowY,BlitRects + 3);
        pixel = (uint8_t)pixelResult;
        if (AGNT_FIELD(&(Entities)[entIdx], base.entity, 1) == '\0') {
          if ((AGNT_WORD(&(Entities)[entIdx], base.frames, 1) & 1) == 0) {
            if ((AGNT_FIELD(&(Entities)[entIdx], base.flags32, 1) & 1) == 0) {
              if (((pixel != 0xef) && (pixel != 0xee)) && (pixel != 0xeb)) {
                if (AgntGs[(uint)((entity_t far *)Entities)[entIdx].base.gindex].ai == '\0') {
                  pixel = 0xff;
                }
                else {
                  pixel = 0xea;
                }
              }
            }
            else {
              pixel = 0xee;
            }
          }
          else {
            pixel = 0xeb;
          }
        }
        else {
          pixel = 0xef;
        }
        y = (byte)rowY;
        driver_fillSpan(spanX,spanX,y,pixel,&((brect_t *)(BlitRects + 3))->x,0);
        driver_fillSpan(xPix + 0xf0,xPix + 0xf0,y,0xec,
                            &((brect_t *)(BlitRects + 3))->x,0);
      }
    }
  }
  else {
    ovc13_drawPanelEntitiesAll();
  }
  return;
}



/* 3d16:06a2 */

/* Draws the leader markers inside the panel grid. */

void __cdecl16far ovc13_drawPanelLeaders(void)

{
  /* Re-derived: for every active leader inside the panel window, fill three rows of its
     bar - wider when it is the selected leader, narrower otherwise. */
  char rowOffset;
  byte selectedLeader;
  int leaderX;
  int leaderY;
  int xPix;
  int leftX;
  byte panelIdx;

  selectedLeader = manage_findFirstLeader();
  for (panelIdx = 0; panelIdx < GLeaderCount; panelIdx = panelIdx + 1) {
    if ((GLeaderSheets[panelIdx])->active != '\0') {
      leaderX = (GLeaderSheets[panelIdx])->x;
      leaderY = (GLeaderSheets[panelIdx])->y;
      if ((((*((char far *)GLeaderSheets[panelIdx] + 0x3f) == '\0') ||
           (DebugVerbose != false)) ||
          (((*(short (*) [60] [148])GMapFlags)[leaderY][leaderX] & 8U) != 0)) &&
         (((PanelGridX <= leaderX && (leaderX <= PanelGridX + 0x22)) &&
          ((PanelGridY <= leaderY + 1 && (leaderY <= PanelGridY + 0xf)))))) {
        rowOffset = ((char)leaderY - (char)PanelGridY) * '\x03';
        xPix = (leaderX - PanelGridX) * 2;
        leftX = xPix + 0xed;
        if (selectedLeader == panelIdx) {
          driver_fillSpan(xPix + 0xeb,xPix + 0xf2,rowOffset + 9U,0x75,
                              &((brect_t *)(BlitRects + 3))->x,0x2410);
          driver_fillSpan(xPix + 0xeb,xPix + 0xf2,rowOffset + 10,0x75,
                              &((brect_t *)(BlitRects + 3))->x,0x2410);
          driver_fillSpan(xPix + 0xeb,xPix + 0xf2,rowOffset + 0xb,0x75,
                              &((brect_t *)(BlitRects + 3))->x,0x2410);
        }
        else {
          driver_fillSpan(leftX,xPix + 0xf0,rowOffset + 9U,0x75,
                              &((brect_t *)(BlitRects + 3))->x,0x2410);
          driver_fillSpan(leftX,xPix + 0xf0,rowOffset + 10,0x75,
                              &((brect_t *)(BlitRects + 3))->x,0x2410);
          driver_fillSpan(leftX,xPix + 0xf0,rowOffset + 0xb,0x75,
                              &((brect_t *)(BlitRects + 3))->x,0x2410);
        }
      }
    }
  }
  return;
}



/* 3d16:0883 */
void __cdecl16far ovc13_compute2(int x,int y,byte upperMask,byte lowerMask,uint16_t seg)

{
  undefined1 *cellPtr;
  undefined1 *segCell;   /* hand fix: assigned a byte pointer and dereferenced as *segCell */
  
  cellPtr = (undefined1 *)(x + y * 0x140);
  segCell = (undefined1 *)CONCAT22(seg,cellPtr);
  if ((upperMask & 1) != 0) {
    cellPtr[0x140] = 0xfd;
    cellPtr[0x141] = 0xfd;
  }
  if ((upperMask & 2) != 0) {
    *segCell = 0xfd;
    cellPtr[0x140] = 0xfd;
  }
  if (((lowerMask & 2) != 0) && (cellPtr[0x280] = 0xfd, (lowerMask & 1) != 0)) {
    cellPtr[0x281] = 0xfd;
  }
  return;
}


/* 3d16:08ee */

/* [R6] touches BlitRects, PanelGridX */

void __cdecl16far ovc13_drawCells(void)

{
  byte cornerA;
  byte cornerC;
  byte cornerB;
  byte cornerB_00;
  uint flagsHereWord;
  uint flagsAboveWord;
  uint16_t seg;
  uint8_t edgeVal;
  int x1;
  int y1;
  byte *cellsOfs;
  short *flagsOfs;
  int destX;
  int offY;
  int col;
  int offX;
  byte flagsLo;
  short *flagsAbove;
  short *flagsHere;
  byte *cellsHere;
  byte *cellsBelow;
  int destY;
  int row;
  uint16_t edge;
  
  seg = BlitRects[3].seg;
  PanelGridX = GfxRndSeed + -0x11;
  PanelGridY = GfxRndSeed2 + -8;
  if (PanelGridX < 0) {
    PanelGridX = 0;
  }
  if (PanelGridY < 0) {
    PanelGridY = 0;
  }
  if (0x92 < PanelGridX + 0x22) {
    PanelGridX = 0x70;
  }
  if (0x3a < PanelGridY + 0xf) {
    PanelGridY = 0x2b;
  }
  destY = 7;
  for (row = 0; row < 0x10; row = row + 1) {
    destX = 0xef;
    cellsBelow = (byte *)CONCAT22((*(uint16_t *)((uint8_t *)&(GMapCells) + 2)),
                                   (*(byte (*) [59] [148])GMapCells)[PanelGridY + row + 1] +
                                   PanelGridX);
    cellsOfs = (*(byte (*) [59] [148])GMapCells)[PanelGridY + row] + PanelGridX;
    cellsHere = (byte *)CONCAT22((*(uint16_t *)((uint8_t *)&(GMapCells) + 2)),cellsOfs);
    flagsOfs = (*(short (*) [60] [148])GMapFlags)[PanelGridY + row] + PanelGridX;
    flagsHere = (uint *)CONCAT22((*(uint16_t *)((uint8_t *)&(GMapFlags) + 2)),flagsOfs);
    if (PanelGridY + row != 0 && SCARRY2(PanelGridY,row) == PanelGridY + row < 0) {
      flagsOfs = ((short (*) [60] [148])GMapFlags)[-1][PanelGridY + row + 0x3b] + PanelGridX;
    }
    flagsAbove = (uint *)CONCAT22((*(uint16_t *)((uint8_t *)&(GMapFlags) + 2)),flagsOfs);
    cornerA = *cellsBelow;
    cellsBelow = (byte *)CONCAT22((*(uint16_t *)((uint8_t *)&(GMapCells) + 2)),
                                   (*(byte (*) [59] [148])GMapCells)[PanelGridY + row + 1] +
                                   PanelGridX + 1);
    cornerC = *cellsHere;
    cellsHere = (byte *)CONCAT22((*(uint16_t *)((uint8_t *)&(GMapCells) + 2)),cellsOfs + 1);
    for (col = 0; col < 0x23; col = col + 1) {
      cornerB = *cellsBelow;
      cellsBelow = (byte *)CONCAT22(SEG_OF(cellsBelow),cellsBelow + 1);
      cornerB_00 = *cellsHere;
      cellsHere = (byte *)CONCAT22(SEG_OF(cellsHere),cellsHere + 1);
      flagsHereWord = *flagsHere;
      flagsHere = (uint *)CONCAT22(SEG_OF(flagsHere),flagsHere + 1);
      flagsAboveWord = *flagsAbove;
      flagsAbove = (uint *)CONCAT22(SEG_OF(flagsAbove),flagsAbove + 1);
      flagsLo = (byte)flagsHereWord;
      if ((flagsHereWord & 4) == 0) {
            edge = constr_compute1(cornerA,cornerB,cornerC,flagsLo,1,0,0,0);
        edgeVal = (uint8_t)edge;
        edge = constr_compute1(cornerC,cornerB_00,cornerB,flagsLo,2,0,0,0);
        driver_compute4(destX,(byte)destY,(uint8_t)edge,edgeVal,seg);
      }
      else {
            edge = constr_compute1(cornerA,cornerB,cornerB_00,flagsLo,2,0,0,0);
        edgeVal = (uint8_t)edge;
        edge = constr_compute1(cornerC,cornerB_00,cornerA,flagsLo,1,0,0,0);
        driver_compute3(destX,(byte)destY,(uint8_t)edge,edgeVal,seg);
      }
      if (((flagsHereWord | flagsAboveWord) & 0xc000) != 0) {
        ovc13_compute2(destX,destY,(byte)(flagsAboveWord >> 0xe),(byte)(flagsHereWord >> 0xe),seg);
      }
      destX = destX + 2;
      cornerC = cornerB_00;
      cornerA = cornerB;
    }
    destY = destY + 3;
  }
  ovc13_drawPanelLeaders();
  offX = (GfxRndSeed - PanelGridX) * 2;
  x1 = offX + 0xea;
  offY = (GfxRndSeed2 - PanelGridY) * 3;
  y1 = offY + 8;
  driver_fillSpan(x1,offX + 0xf3,(byte)y1,0xe0,&((brect_t *)(BlitRects + 3))->x,0x2410);
  driver_fillSpan(x1,offX + 0xf3,(char)offY + 0xc,0xe0,&((brect_t *)(BlitRects + 3))->x,0x2410
                     );
  ovc07_clipFillRect(x1,y1,x1,offY + 0xc,0xe0,(brect_t *)(BlitRects + 3),0x2410);
  ovc07_clipFillRect(offX + 0xf3,y1,offX + 0xf3,offY + 0xc,0xe0,(brect_t *)(BlitRects + 3),0x2410);
  ovc13_drawPanelEntities();
  return;
}



/* 3d16:0c22 */

/* Draws one panel cell of terrain and units at (x,y). */

void __cdecl16far ovc13_drawPanelCell(int x,int y)

{
  char rowY;
  byte flags;
  int xTimes2;
  int x1;
  int cellBottomLeft;
  int cellTopLeft;
  int cellBottomRight;
  int cellTopRight;
  uint cellFlags;
  uint16_t fillColor;
  uint8_t topRight;
  uint8_t topLeft;
  uint8_t bottomRight;
  uint8_t bottomLeft;
  
  rowY = (char)y * '\x03';
  xTimes2 = x * 2;
  x1 = xTimes2 + 0xc;
  cellBottomLeft = ovc13_cellAt(x,y + 1);
  cellTopLeft = ovc13_cellAt(x,y);
  cellBottomRight = ovc13_cellAt(x + 1,y + 1);
  cellTopRight = ovc13_cellAt(x + 1,y);
  cellFlags = ovc13_cellFlagsAt(x,y);
  flags = (byte)cellFlags;
  topRight = (uint8_t)cellTopRight;
  topLeft = (uint8_t)cellTopLeft;
  bottomRight = (uint8_t)cellBottomRight;
  bottomLeft = (uint8_t)cellBottomLeft;
  if ((cellFlags & 4) == 0) {
    fillColor = constr_compute1(topLeft,topRight,bottomRight,flags,2,0,0,0);
    driver_fillSpan(x1,xTimes2 + 0xd,rowY + 7U,(uint8_t)fillColor,&((brect_t *)BlitRects)->x,0x2410);
    driver_fillSpan(xTimes2 + 0xd,xTimes2 + 0xd,rowY + 8,(uint8_t)fillColor,&((brect_t *)BlitRects)->x,
                        0x2410);
    fillColor = constr_compute1(bottomLeft,bottomRight,topLeft,flags,1,0,0,0);
    driver_fillSpan(x1,x1,rowY + 8,(uint8_t)fillColor,&((brect_t *)BlitRects)->x,0x2410);
    driver_fillSpan(x1,xTimes2 + 0xd,rowY + 9,(uint8_t)fillColor,&((brect_t *)BlitRects)->x,0x2410);
  }
  else {
    fillColor = constr_compute1(topLeft,topRight,bottomLeft,flags,1,0,0,0);
    driver_fillSpan(x1,xTimes2 + 0xd,rowY + 7U,(uint8_t)fillColor,&((brect_t *)BlitRects)->x,0x2410);
    driver_fillSpan(x1,x1,rowY + 8,(uint8_t)fillColor,&((brect_t *)BlitRects)->x,0x2410);
    fillColor = constr_compute1(bottomLeft,bottomRight,topRight,flags,2,0,0,0);
    driver_fillSpan(xTimes2 + 0xd,xTimes2 + 0xd,rowY + 8,(uint8_t)fillColor,&((brect_t *)BlitRects)->x,
                        0x2410);
    driver_fillSpan(x1,xTimes2 + 0xd,rowY + 9,(uint8_t)fillColor,&((brect_t *)BlitRects)->x,0x2410);
  }
  return;
}



/* 3d16:0e03 */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R6] touches screenY, EntityCount */

void __cdecl16far ovc13_drawWindowBars(void)

{
  /* Re-derived: the window counterpart of ovc13_drawPanelEntities - the same state-coloured
     bar plus a 0xec bar to its right, but inside the Seed_2000_d110/d10e window and using
     BlitRects[0]. */
  uint entX;
  uint entY1;
  int entY;
  int screenY;
  int xPix;
  int xPix2;
  int spanX2;
  uint entIdx;
  uint16_t pixelResult;
  byte pixel;
  byte y;

  if (unitTypeFilter == -1) {
    for (entIdx = 0; entIdx < EntityCount; entIdx = entIdx + 1) {
      entX = *(uint *)((entity_t far *)Entities + entIdx);
      entY = ((entity_t far *)Entities)[entIdx].base.y;
      entY1 = entY + 1;
      if (((((AGNT_FIELD(&(Entities)[entIdx], base.entity, 1) != '\0') ||
            (AgntGs[(uint)((entity_t far *)Entities)[entIdx].base.gindex].ai == '\0')) ||
           (DebugVerbose != false)) ||
          (((*(short (*) [60] [148])GMapFlags)[entY][entX] & 8U) != 0)) &&
         (((Seed_2000_d110 <= (int)entX && (entX <= Seed_2000_d110 + 0x69U)) &&
          ((Seed_2000_d10e <= (int)entY1 && (entY1 <= Seed_2000_d10e + 0x2fU)))))) {
        screenY = (entY1 - Seed_2000_d10e) * 3 + 7;
        xPix = (entX - Seed_2000_d110) * 2;
        spanX2 = xPix + 0xd;
        xPix2 = xPix + 0xc;
        pixelResult = ovc13_readPixel(xPix2,screenY,BlitRects);
        pixel = (uint8_t)pixelResult;
        if (AGNT_FIELD(&(Entities)[entIdx], base.entity, 1) == '\0') {
          if ((AGNT_WORD(&(Entities)[entIdx], base.frames, 1) & 1) == 0) {
            if ((AGNT_FIELD(&(Entities)[entIdx], base.flags32, 1) & 1) == 0) {
              if (((pixel != 0xef) && (pixel != 0xee)) && (pixel != 0xeb)) {
                if (AgntGs[(uint)((entity_t far *)Entities)[entIdx].base.gindex].ai == '\0') {
                  pixel = 0xff;
                }
                else {
                  pixel = 0xea;
                }
              }
            }
            else {
              pixel = 0xee;
            }
          }
          else {
            pixel = 0xeb;
          }
        }
        else {
          pixel = 0xef;
        }
        y = (byte)screenY;
        driver_fillSpan(xPix2,xPix2,y,pixel,&((brect_t *)BlitRects)->x,0);
        driver_fillSpan(spanX2,spanX2,y,0xec,&((brect_t *)BlitRects)->x,0);
      }
    }
  }
  else {
    ovc13_drawWindowEntities();
  }
  return;
}



/* 3d16:1045 */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R6] touches Entities, L_OVC13_3d16_1045_10C4 */

int __cdecl16far ovc13_unitPassesFilter(int entityIndex)

{
  int result;               /* the value every return path produces */
  byte segByte;             /* the high byte of entityIndex * 0x37 */
  
  if (unitTypeFilter == 0xfe) {
L_OVC13_3d16_1045_10C4:
    if (partyFilter == -1) {
      if (AgntGs[(uint)((entity_t far *)Entities)[entityIndex].base.gindex].ai == '\0') {
        result = 1;
      }
      else {
        result = 0;
      }
    }
    else {
      segByte = (byte)((uint)(entityIndex * 0x37) >> 8);
      if (AGNT_FIELD(&(Entities)[entityIndex], base.entity, 3) == partyFilter) {
        result = CONCAT11(segByte,1);
      }
      else {
        result = (uint)segByte << 8;
      }
    }
  }
  else {
    if ((byte)((undefined1 *)&LevelRangeMin)[unitTypeFilter] <=
        ((entity_t far *)Entities)[entityIndex].base.level) {
      if (((entity_t far *)Entities)[entityIndex].base.level <=
          (byte)((undefined1 *)&LevelRangeMax)[unitTypeFilter]) goto L_OVC13_3d16_1045_10C4;
    }
    result = 0;
  }
  return result;
}



/* 3d16:113d */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* Draws the entities inside the Seed_2000_d110/d10e window onto the panel, filtered by
   ovc13_unitPassesFilter. */

void __cdecl16far ovc13_drawWindowEntities(void)

{
  /* Re-derived: the window twin of ovc13_drawWindowBars - the same state-coloured bar (0xef
     present, 0xeb moving, 0xee flag bit, 0xff/0xea own/other AI when the pixel underneath is not
     already one of those) plus a 0xec bar one pixel to its right, inside the
     Seed_2000_d110/d10e window and using BlitRects[0].  The exported `AgntGs[<stack slot>].ai` read
     used an uninitialised local; the identical expression later in the loop reads the entity's
     base.gindex, which is what it means. */
  uint entX;
  uint entY1;
  int entY;
  int screenY;
  int xPix;
  int spanX1;
  int spanX2;
  uint entityIndex;
  uint16_t pixelResult;
  uint16_t usesResult;
  byte pixel;
  byte y;
  bool firstPart;
  bool inPanel;

  for (entityIndex = 0; entityIndex < (int)(uint)EntityCount; entityIndex = entityIndex + 1) {
    entX = *(uint *)((entity_t far *)Entities + entityIndex);
    entY = ((entity_t far *)Entities)[entityIndex].base.y;
    entY1 = entY + 1;
    firstPart = (AGNT_FIELD(&(Entities)[entityIndex], base.entity, 1) != '\0') ||
                (AgntGs[(uint)((entity_t far *)Entities)[entityIndex].base.gindex].ai == '\0') ||
                (DebugVerbose != false) ||
                (((*(short (*) [60] [148])GMapFlags)[entY][entX] & 8U) != 0);
    usesResult = 0;
    if (firstPart) {
      usesResult = ovc13_unitPassesFilter(entityIndex);
    }
    inPanel = ((Seed_2000_d110 <= (int)entX) && (entX <= Seed_2000_d110 + 0x69U)) &&
              ((Seed_2000_d10e <= (int)entY1) && (entY1 <= Seed_2000_d10e + 0x2fU));
    if (firstPart && ((char)usesResult != '\0') && inPanel) {
      screenY = (entY1 - Seed_2000_d10e) * 3 + 7;
      xPix = (entX - Seed_2000_d110) * 2;
      spanX1 = xPix + 0xc;
      spanX2 = xPix + 0xd;
      pixelResult = ovc13_readPixel(spanX1,screenY,BlitRects);
      pixel = (uint8_t)pixelResult;
      if (AGNT_FIELD(&(Entities)[entityIndex], base.entity, 1) == '\0') {
        if ((AGNT_WORD(&(Entities)[entityIndex], base.frames, 1) & 1) == 0) {
          if ((AGNT_FIELD(&(Entities)[entityIndex], base.flags32, 1) & 1) == 0) {
            if (((pixel != 0xef) && (pixel != 0xee)) && (pixel != 0xeb)) {
              if (AgntGs[(uint)((entity_t far *)Entities)[entityIndex].base.gindex].ai == '\0') {
                pixel = 0xff;
              }
              else {
                pixel = 0xea;
              }
            }
          }
          else {
            pixel = 0xee;
          }
        }
        else {
          pixel = 0xeb;
        }
      }
      else {
        pixel = 0xef;
      }
      y = (byte)screenY;
      driver_fillSpan(spanX1,spanX1,y,pixel,&((brect_t *)BlitRects)->x,0);
      driver_fillSpan(spanX2,spanX2,y,0xec,&((brect_t *)BlitRects)->x,0);
    }
  }
  return;
}



/* 3d16:135d */

/* Draws the marker of the highlighted leader in the panel. */

void __cdecl16far ovc13_drawPanelHighlight(void)

{
  /* Re-derived: the same bar drawing as ovc13_drawPanelLeaders, but only inside the
     Seed_2000_d110/d10e window and using BlitRects[0]. */
  uint leaderX;
  uint leaderY;
  char rowOffset;
  byte selectedLeader;
  int xPix;
  int leftX;
  byte panelIdx;

  if (Highlight1 == -1) {
    selectedLeader = manage_findFirstLeader();
    for (panelIdx = 0; panelIdx < GLeaderCount; panelIdx = panelIdx + 1) {
      if ((GLeaderSheets[panelIdx])->active != '\0') {
        leaderX = (GLeaderSheets[panelIdx])->x;
        leaderY = (GLeaderSheets[panelIdx])->y;
        if ((((*((char far *)GLeaderSheets[panelIdx] + 0x3f) == '\0') ||
             (DebugVerbose != false)) ||
            (((*(short (*) [60] [148])GMapFlags)[leaderY][leaderX] & 8U) != 0)) &&
           (((Seed_2000_d110 <= (int)leaderX && (leaderX <= Seed_2000_d110 + 0x69U)) &&
            ((Seed_2000_d10e <= (int)leaderY && (leaderY <= Seed_2000_d10e + 0x2fU)))))) {
          rowOffset = ((char)leaderY - (char)Seed_2000_d10e) * '\x03';
          xPix = (leaderX - Seed_2000_d110) * 2;
          leftX = xPix + 10;
          if (selectedLeader == panelIdx) {
            driver_fillSpan(xPix + 8,xPix + 0xf,rowOffset + 9U,0x75,
                                &((brect_t *)BlitRects)->x,0x2410);
            driver_fillSpan(xPix + 8,xPix + 0xf,rowOffset + 10,0x75,
                                &((brect_t *)BlitRects)->x,0x2410);
            driver_fillSpan(xPix + 8,xPix + 0xf,rowOffset + 0xb,0x75,
                                &((brect_t *)BlitRects)->x,0x2410);
          }
          else {
            driver_fillSpan(leftX,xPix + 0xd,rowOffset + 9U,0x75,
                                &((brect_t *)BlitRects)->x,0x2410);
            driver_fillSpan(leftX,xPix + 0xd,rowOffset + 10,0x75,
                                &((brect_t *)BlitRects)->x,0x2410);
            driver_fillSpan(leftX,xPix + 0xd,rowOffset + 0xb,0x75,
                                &((brect_t *)BlitRects)->x,0x2410);
          }
        }
      }
    }
  }
  return;
}



/* 3d16:1558 */

/* [R4] calls ovr_alignUp4 */

void __cdecl16far ovc13_drawTerrainPanel(void)

{
  /* Re-derived (3d16:1558).  Draws the terrain panel: for each of the 48 rows and 105
     columns it reads the four corner cell bytes (row,col), (row,col+1), (row+1,col),
     (row+1,col+1) plus the current and previous-row map-flag words, calls constr_compute1
     twice with the edge mode chosen by flag bit 4, and draws with driver_compute4 (mode 1)
     or driver_compute3 (mode 2); when either flag word has bits 0xc000 set it overlays with
     ovc13_compute2.  The cursor cell is then highlighted with three fill spans.

     Fixed against the original: the two map-flag pointers advance 2 bytes per cell
     (`add word ptr [bp-0xe],2` / `[bp-0x12],2`) so they are uint16_t*, not uint*; and their
     segment halves - and the cell pointers' - came from four uninitialised locals, so they
     are now the GMapCells/GMapFlags segment words the export already uses when it builds
     the pointers.  Everything else is a rename. */
  byte cornerB;
  byte cornerC;
  uint8_t cornerC_00;
  int savedBelow;
  int savedRow;
  uint8_t belowPrevByte;    /* belowPrevSaved, the corner fed into the first call */
  uint8_t corner1;          /* the low byte of shadeTop1 */
  uint8_t corner2;          /* the low byte of shadeTop2 */
  uint8_t attr;             /* 0x3f, the blitText attribute */
  uint alignResult;
  char *text;
  byte *rowCellPtr;
  uint16_t *flagsRowPtr;
  int xPos;
  int colIdx;
  uint16_t fontOfs;
  uint16_t drawSeg;
  static char msg[64];   /* DGROUP-backed formatting buffer */
  uint16_t flags2;
  uint16_t flags;
  int spanH;
  int spanX;
  uint16_t blitSeg;
  int rowPrev;
  int rowPrevSaved;
  int belowPrev;
  int belowPrevSaved;
  int rowY;
  int rowIdx;
  uint16_t *flagsAbove;
  uint16_t *flagsCur;
  byte *rowPtr;
  byte *belowPtr;
  uint16_t cellsSeg;
  uint16_t flagsSeg;
  uint16_t savedDstSeg;
  uint16_t shadeTop1;       /* ovr_constr_compute1 for the first corner pair */
  uint16_t shadePrev1;      /* the same call for the previous row */
  uint16_t shadeTop2;       /* the second corner pair, variant 2 */
  uint16_t shadePrev2;      /* the previous row, variant 2 */
  uint16_t colour;          /* 0xe0, the blitText colour */

  cellsSeg = *(uint16_t *)((uint8_t *)&(GMapCells) + 2);
  flagsSeg = *(uint16_t *)((uint8_t *)&(GMapFlags) + 2);
  Seed_2000_d110 = GfxRndSeed + -0x35;
  Seed_2000_d10e = GfxRndSeed2 + -0x18;
  if (Seed_2000_d110 < 0) {
    Seed_2000_d110 = 0;
  }
  if (Seed_2000_d10e < 0) {
    Seed_2000_d10e = 0;
  }
  if (0x92 < Seed_2000_d110 + 0x69U) {
    Seed_2000_d110 = 0x29;
  }
  if (0x3a < Seed_2000_d10e + 0x2fU) {
    Seed_2000_d10e = 0xb;
  }
  blitSeg = BlitRects[0].seg;
  rowY = 7;
  for (rowIdx = 0; rowIdx < 0x30; rowIdx = rowIdx + 1) {
    xPos = 0xc;
    belowPtr = (byte *)CONCAT22(cellsSeg,
                                (*(byte (*) [59] [148])GMapCells)[Seed_2000_d10e + rowIdx + 1]
                                + Seed_2000_d110);
    rowCellPtr = (*(byte (*) [59] [148])GMapCells)[Seed_2000_d10e + rowIdx] + Seed_2000_d110;
    rowPtr = (byte *)CONCAT22(cellsSeg,rowCellPtr);
    flagsRowPtr = (*(short (*) [60] [148])GMapFlags)[Seed_2000_d10e + rowIdx] + Seed_2000_d110;
    flagsCur = (uint16_t *)CONCAT22(flagsSeg,flagsRowPtr);
    if (Seed_2000_d10e + rowIdx != 0 &&
        SCARRY2(Seed_2000_d10e,rowIdx) == Seed_2000_d10e + rowIdx < 0) {
      flagsRowPtr = ((short (*) [60] [148])GMapFlags)[-1][Seed_2000_d10e + rowIdx + 0x3b] +
                    Seed_2000_d110;
    }
    flagsAbove = (uint16_t *)CONCAT22(flagsSeg,flagsRowPtr);
    belowPrev = (int)(char)*belowPtr;
    belowPtr = (byte *)CONCAT22(cellsSeg,
                                (*(byte (*) [59] [148])GMapCells)[Seed_2000_d10e + rowIdx + 1]
                                + Seed_2000_d110 + 1);
    rowPrev = (int)(char)*rowPtr;
    rowPtr = (byte *)CONCAT22(cellsSeg,rowCellPtr + 1);
    for (colIdx = 0; colIdx < 0x69; colIdx = colIdx + 1) {
      belowPrevSaved = belowPrev;
      savedBelow = belowPrevSaved;
      rowPrevSaved = rowPrev;
      savedRow = rowPrevSaved;
      cornerB = *belowPtr;
      belowPtr = (byte *)CONCAT22(cellsSeg,belowPtr + 1);
      cornerC = *rowPtr;
      rowPtr = (byte *)CONCAT22(cellsSeg,rowPtr + 1);
      flags = *flagsCur;
      flagsCur = (uint16_t *)CONCAT22(flagsSeg,flagsCur + 1);
      flags2 = *flagsAbove;
      flagsAbove = (uint16_t *)CONCAT22(flagsSeg,flagsAbove + 1);
      (*(uint8_t *)((uint8_t *)&(belowPrevSaved))) = (uint8_t)belowPrev;
      belowPrevByte = (uint8_t)belowPrevSaved;
      belowPrev = (int)(char)cornerB;
      belowPrevSaved = savedBelow;
      if ((flags & 4) == 0) {
        (*(uint8_t *)((uint8_t *)&(rowPrevSaved))) = (uint8_t)rowPrev;
        cornerC_00 = (uint8_t)rowPrevSaved;
        drawSeg = blitSeg;
        rowPrev = (int)(char)cornerC;
        rowPrevSaved = savedRow;
        shadeTop1 = constr_compute1(belowPrevByte,cornerB,cornerC_00,(byte)flags,1,0,0,0);
        corner1 = (uint8_t)shadeTop1;
        shadePrev1 = constr_compute1((uint8_t)rowPrevSaved,(uint8_t)rowPrev,
                                    (uint8_t)belowPrev,(byte)flags,2,0,0,0);
        driver_compute4(xPos,(byte)rowY,(uint8_t)shadePrev1,corner1,drawSeg);
      }
      else {
        drawSeg = blitSeg;
        rowPrev = (int)(char)cornerC;
        shadeTop2 = constr_compute1(corner1,cornerB,cornerC,(byte)flags,2,0,0,0);
        corner2 = (uint8_t)shadeTop2;
        shadePrev2 = constr_compute1((uint8_t)rowPrevSaved,(uint8_t)rowPrev,
                                    (uint8_t)belowPrevSaved,(byte)flags,1,0,0,0);
        driver_compute3(xPos,(byte)rowY,(uint8_t)shadePrev2,corner2,drawSeg);
      }
      if (((flags | flags2) & 0xc000) != 0) {
        ovc13_compute2(xPos,rowY,(byte)(flags2 >> 0xe),(byte)(flags >> 0xe),blitSeg);
      }
      xPos = xPos + 2;
    }
    ovc13_drawPanelCell(0x69,rowIdx);
    rowY = rowY + 3;
  }
  ovc13_drawPanelHighlight();
  ovc13_drawHighlightedUnits();
  xPos = (GfxRndSeed - Seed_2000_d110) * 2;
  spanX = xPos + 7;
  spanH = (GfxRndSeed2 - Seed_2000_d10e) * 3 + 8;
  driver_fillSpan(spanX,xPos + 0x10,(byte)spanH,0xe0,&((brect_t *)BlitRects)->x,0x2410);
  driver_fillSpan(spanX,spanX + 9,(char)spanH + 4,0xe0,&((brect_t *)BlitRects)->x,0x2410);
  ovc07_clipFillRect(spanX,spanH,spanX,spanH + 4,0xe0,(brect_t *)BlitRects,0x2410);
  ovc07_clipFillRect(spanX + 9,spanH,spanX + 9,spanH + 4,0xe0,(brect_t *)BlitRects,0x2410);
  ovc13_drawWindowBars();
  savedDstSeg = TextBlitDstSeg;
  rowCellPtr = (byte *)((char *)0x26510);
  TextBlitDstSeg = BlitRects[0].seg;
  TextBlitX = 0xb6;
  TextBlitY = 10;
  if (GameRunning == false) {
    colour = 0xe0;
    attr = 0x3f;
    drawSeg = Font02.seg;
    fontOfs = Font02.ofs;
    alignResult = alignUp4(GfxRndSeed);
    text = stsprintf(msg,(char *)CONCAT22(0x864,_SS),
                         (char *)CONCAT22(alignResult,(char *)0x26510));
    blitText(text,(byte *)CONCAT22(fontOfs,rowCellPtr),drawSeg,attr,colour);
  }
  TextBlitDstSeg = savedDstSeg;
  return;
}



/* 3d16:1945 */

/* [R4] calls ovr_blitLoadRleGfx */

void __cdecl16far ovc13_setGridOriginWindow(int x,int y,char force)

{
  uint cellX;              /* the grid origin, clamped to 4..0x90 */
  int cellY;               /* the grid row, clamped to 0..0x39 */
  far_t gfx;
  
  cellX = Seed_2000_d110 + x + 2U & 0xfffc;
  cellY = (y + -2) / 3 + Seed_2000_d10e;
  if (cellY < 0) {
    cellY = 0;
  }
  if ((int)cellX < 4) {
    cellX = 4;
  }
  if (0x93 < (int)(cellX + 3)) {
    cellX = 0x90;
  }
  if (0x39 < cellY) {
    cellY = 0x39;
  }
  if (((force != '\0') || (GfxRndSeed != cellX)) || (GfxRndSeed2 != cellY)) {
    gfx.seg = FontHandle.seg;
    gfx.ofs = FontHandle.ofs;
    blitLoadRleGfx(gfx,far_from_u32((uint32_t)(0xa000c31d)),0);
    attact_refreshAgentState();
    AgntFlag1 = false;
    GfxRndSeed2 = cellY;
    GfxRndSeed = cellX;
    ovc41_teardownGame('\x01');
  }
  return;
}



/* 3d16:1a01 */

/* [R4] calls ovr_blitLoadRleGfx */

void __cdecl16far ovc13_setGridOrigin(int x,int y,char force)

{
  uint cellX;              /* the grid origin, clamped to 4..0x90 */
  int cellY;               /* the grid row, clamped to 0..0x39 */
  far_t gfx;
  
  cellX = PanelGridX + x + 2U & 0xfffc;
  cellY = (y + -2) / 3 + PanelGridY;
  if (cellY < 0) {
    cellY = 0;
  }
  if ((int)cellX < 4) {
    cellX = 4;
  }
  if (0x93 < (int)(cellX + 3)) {
    cellX = 0x90;
  }
  if (0x39 < cellY) {
    cellY = 0x39;
  }
  if (((force != '\0') || (GfxRndSeed != cellX)) || (GfxRndSeed2 != cellY)) {
    gfx.seg = FontHandle.seg;
    gfx.ofs = FontHandle.ofs;
    blitLoadRleGfx(gfx,far_from_u32((uint32_t)(0xa000c31d)),0);
    attact_refreshAgentState();
    AgntFlag1 = false;
    GfxRndSeed2 = cellY;
    GfxRndSeed = cellX;
    ovc41_teardownGame('\x01');
  }
  return;
}



/* 3d16:1abd */

/* [R4] calls ovr_blitRect */

void __cdecl16far ovc13_redrawPanelCells(void)

{
  bool mouseIdle;
  
  BlitRects[3].seg = GSavedBlitSeg;
  mouseIdle = MiceNeedsUpdate == '\0';
  if (mouseIdle) {
    miceRestoreArea((brect_t *)(BlitRects + 3),0x2410);
  }
  ovc13_drawCells();
  if (mouseIdle) {
    miceBlitRect((brect_t *)(BlitRects + 3),0x2410);
  }
  blitRect((brect_t *)(BlitRects + 3),0x2410);
  if (mouseIdle) {
    miceUpdate();
  }
  BlitRects[3].seg = 0xa000;
  return;
}



/* 3d16:1b3b */

/* Draws the units of the highlighted type in the panel. */

void __cdecl16far ovc13_drawHighlightedUnits(void)

{
  uint ux;
  uint uy;
  uint32_t unitRec;
  char rowY;
  int x1;
  int spanW;
  unit_t *units;
  uint unitIndex;
  
  if (Highlight1 != -1) {
    for (unitIndex = 0xf8; unitIndex < GUnitCount; unitIndex = unitIndex + 1) {
      units = GUnits;
      if (((units[unitIndex].unitType != 0xff) &&
          (unitRec = *(uint32_t *)((uint)units[unitIndex].unitType << 2),
          *(char *)((int)unitRec + 0x3f) == '\0')) &&
         ((units[unitIndex].unitType == Highlight1 || (Highlight1 == 0xff)))) {
        ux = units[unitIndex].x;
        uy = units[unitIndex].y;
        if (((((Highlight1 == -2) && (units[unitIndex].level < 8)) ||
             (BuildingTypes[(uint)(units + unitIndex)->bldType].unitType == Highlight1)) &&
            ((Seed_2000_d110 <= (int)ux && (ux <= Seed_2000_d110 + 0x69U)))) &&
           ((Seed_2000_d10e <= (int)uy && (uy <= Seed_2000_d10e + 0x2fU)))) {
          rowY = ((char)uy - (char)Seed_2000_d10e) * '\x03';
          x1 = (ux - Seed_2000_d110) * 2 + 0xc;
          spanW = (uint)BuildingTypes[(uint)(units + unitIndex)->bldType].size * 2 + -1;
          driver_fillSpan(x1,x1 + spanW,rowY + 9,0x75,&((brect_t *)BlitRects)->x,0x2410);
          driver_fillSpan(x1,x1 + spanW,rowY + 10,0x75,&((brect_t *)BlitRects)->x,0x2410);
          driver_fillSpan(x1,x1 + spanW,rowY + 0xb,0x75,&((brect_t *)BlitRects)->x,0x2410);
        }
      }
    }
  }
  return;
}


