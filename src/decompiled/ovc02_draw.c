/*
 * ovc02_draw.c - recovered from STRONG.EXE
 * memory block: OVC02_draw.c
 * range: 2e25:0000 - 2e25:207f
 * functions: 23
 */
#include "recovered.h"


/* 2e25:0000 */

/* Draws the enabled menu row's proportional bar in the two special colours. */

void __cdecl16far draw_menuRowBar(int menuItem,uint16_t dstSeg)

{
  uint barOfs;              /* the menu item scaled into the bar's 0x17-pixel range */
  uint y1;
  
  if ((menuItem < 5) && (((uint8_t *)MenuItemEnabled)[menuItem] != 0xff)) {
    barOfs = attact_statPercent((uint8_t)menuItem);
    barOfs = ((barOfs & 0xff) * 0x17) / 0x51;
    y1 = menuItem * 0xd + 0x91;
    if (barOfs != 0) {
      driver_fillRect(0x124,y1,barOfs + 0x123,y1,SpecialColors[6],dstSeg,0,0,0,0,0);
    }
    if (barOfs < 0x16) {
      driver_fillRect(barOfs + 0x124,y1,0x139,y1,SpecialColors[7],dstSeg,0,0,0,0,0);
    }
  }
  return;
}



/* 2e25:0098 */

/* [R4] calls ovr_driver_fillRect */

void __cdecl16far draw_updateRowBar(uint value,int dstSeg)

{
  int clearCol;             /* ovr_ovc23_findClearColumn's result */
  uint barLen;              /* ovr_attact_statPercent's low byte */
  uint partyUnits;          /* attact_countPartyUnits(GMenuItem) */
  
  if (GMenuItem < 5) {
    if (dstSeg == -0x6000) {
      draw_flushCrossBlit();
    }
    partyUnits = attact_countPartyUnits(GMenuItem);
    clearCol = ovc23_findClearColumn(GfxRndSeed,GfxRndSeed2);
    if (clearCol < 0) {
      partyUnits = 0;
    }
    if ((int)value < 0) {
      value = 0;
    }
    else if (partyUnits < value) {
      value = partyUnits;
    }
    ((uint8_t *)menuItemRow)[GMenuItem] = (uint8_t)value;
    barLen = attact_statPercent(GMenuItem);
    barLen = barLen & 0xff;
    if (barLen != 0) {
      driver_fillRect(0xea,0x6d,barLen + 0xe9,0x6f,SpecialColors[6],dstSeg,0,0,0,0,0);
    }
    if (barLen < 0x50) {
      driver_fillRect(barLen + 0xea,0x6d,0x139,0x6f,SpecialColors[7],dstSeg,0,0,0,0,0);
    }
    draw_menuRowBar((uint)GMenuItem,dstSeg);
  }
  return;
}



/* 2e25:018a */

/* [R7] body shape: compute */

int __cdecl16far draw_compute1(int menuIndex)

{
  int barY;                 /* the cursor's y, scaled to the bar's range */
  int barX;                 /* the cursor's x, scaled, then nudged toward the bar */
  
  barY = ((char)((undefined *)&menuCursorY)[menuIndex] * 0x12) / 0x39;
  barX = ((char)((undefined *)&menuCursorX)[menuIndex] * 0x12) / 0x39;
  if ((barX < 9) || (barX + -8 <= barY)) {
    if ((barX < 8) && (barY < 8 - barX)) {
      barX = barX + 1;
    }
  }
  else {
    barX = barX + -1;
  }
  return barX + 0x124;
}



/* 2e25:01eb */

/* [R7] body shape: compute */

int __cdecl16far draw_compute2(int menuIndex)

{
  return *(int *)(menuIndex * 2 + 0xda) +
         ((char)((undefined *)&menuCursorY)[menuIndex] * 0x12) / 0x39;
}



/* 2e25:0217 */

/* [R6] touches CrossBlitX, CrossBlitY */

void __cdecl16far draw_setCrossBlitPos(void)

{
  CrossBlitX = (uint)crossAgentIndex * 0x34 + 0x26;
  CrossBlitY = *(int *)(((uint)crossAgentIndex * 0x34 + 0x1a) * 2 + 0x34c) + -0xf;
  return;
}



/* 2e25:0245 */

/* [R7] body shape: compute */

uint __cdecl16far draw_compute3(int x)

{
  return (uint)((0x13f - x) * 0x80) / 0x140;
}



/* 2e25:025a */

/* Place and capture the nine-slice talk window for the current menu item, then blit its frame.
   Re-derived from the image: with MenuMode 1 and GMenuItem 5 the position follows bigcompFrame
   (0x108/0x46, 0x10c/0x49, 0x108/0x4d, 0x103/0x49 for cases 0/2/4/6; the odd cases leave it alone);
   with MenuMode 1 and a real item it follows menuCursorX/menuCursorY; with MenuMode 2 it is
   (0x128,0x73) for item 5 and (attact_statPercent(item)+0xe4, 0x68) otherwise; any other mode uses
   draw_compute1/draw_compute2 minus 6/5.  The window is captured from 0xa000:0000 with stshRleCut
   (six words), then blitted from CrossBlitGfx; the open sound plays unless the mouse just moved. */
void __cdecl16far draw_textTalkwin9Lbm(void)

{
  far_t dst;
  uint16_t resultSeg;

  if (GameRunning != false) {
    return;
  }
  CrossBlitFlag = 0;
  CrossBlitCount2 = 0;
  CrossBlitCount = 1;
  if (CrossBlitPtr.seg != 0 || CrossBlitPtr.ofs != 0) {
    stshFree(CrossBlitPtr);
  }
  CrossBlitPtr.seg = 0;
  CrossBlitPtr.ofs = 0;
  if (MenuMode == 1) {
    if (GMenuItem == 5) {
      switch (bigcompFrame) {
      case 0:
        CrossBlitX = 0x108;
        CrossBlitY = 0x46;
        break;
      case 2:
        CrossBlitX = 0x10c;
        CrossBlitY = 0x49;
        break;
      case 4:
        CrossBlitX = 0x108;
        CrossBlitY = 0x4d;
        break;
      case 6:
        CrossBlitX = 0x103;
        CrossBlitY = 0x49;
        break;
      }
    }
    else if (GMenuItem < 5) {
      CrossBlitX = (char)((undefined *)&menuCursorX)[GMenuItem] + 0xed;
      CrossBlitY = (char)((undefined *)&menuCursorY)[GMenuItem] + 0x3b - 5;
    }
  }
  else if (MenuMode == 2) {
    if (GMenuItem == 5) {
      CrossBlitX = 0x128;
      CrossBlitY = 0x73;
    }
    else {
      CrossBlitX = attact_statPercent(GMenuItem) + 0xe4;
      CrossBlitY = 0x68;
    }
  }
  else if (GMenuItem == 5) {
    CrossBlitX = 0x128;
    CrossBlitY = 0x73;
  }
  else if (GMenuItem < 5) {
    CrossBlitX = draw_compute1(GMenuItem) - 6;
    CrossBlitY = draw_compute2(GMenuItem) - 5;
  }
  if (CrossBlitFlag == 0) {
    CrossBlitPtr.ofs =
         (uint16_t)stshRleCut(0,0xa000,CrossBlitX,CrossBlitY,CrossBlitX + 0xd,CrossBlitY + 9);
    asm { mov resultSeg,dx };
    CrossBlitPtr.seg = resultSeg;
    dst.seg = 0xa000;
    dst.ofs = CrossBlitY * 0x140 + CrossBlitX;
    blitLoadRleGfx(CrossBlitGfx,dst);
  }
  if (MouseMoved == 0) {
    play_sfxU(0,1,draw_compute3(CrossBlitX));
  }
  return;
}


/* 2e25:046b */

/* [R4] calls ovr_blitLoadRleGfx */

void __cdecl16far draw_crossBlitUnderMouse(void)

{
  far_t gfx;
  far_t dst;
  far_t dst_00;
  brect_t rect;
  
  if (CrossBlitFlag == '\0') {
    if ((((CrossBlitPtr.ofs != 0 || CrossBlitPtr.seg != 0) &&
         (CrossBlitCount2 = CrossBlitCount2 + 1, 2 < CrossBlitCount2)) &&
        (CrossBlitCount2 = 0, CrossBlitCount != 0)) && (CrossBlitCount < 5)) {
      rect.x = CrossBlitX;
      rect.y = CrossBlitY;
      rect.w = CrossBlitX + *(int far *)((uint8_t far *)MK_FP(CrossBlitPtr.seg, CrossBlitPtr.ofs) +  5) + -1;
      rect.h = CrossBlitY + *(int far *)((uint8_t far *)MK_FP(CrossBlitPtr.seg, CrossBlitPtr.ofs) +  7) + -1;
      rect.seg = 0xa000;
      miceRestoreArea(&rect,0);
      dst.seg = 0xa000;
      dst.ofs = CrossBlitX + CrossBlitY * 0x140;
      blitLoadRleGfx(CrossBlitPtr,dst,0);
      if (CrossBlitCount < 4) {
        dst_00.seg = 0xa000;
        dst_00.ofs = CrossBlitX + CrossBlitY * 0x140;
        gfx.seg = *(uint16_t near *)((int)&CrossBlitGfx.seg + (uint)CrossBlitCount * 4);
        gfx.ofs = ((far_t *)&CrossBlitGfx + CrossBlitCount)->ofs;
        blitLoadRleGfx(gfx,dst_00,0);
      }
      miceBlitRect(&rect,0);
      CrossBlitCount = CrossBlitCount + 1;
    }
  }
  return;
}



/* 2e25:0573 */

/* [R4] calls ovr_blitLoadRleGfx */

void __cdecl16far draw_flushCrossBlit(void)

{
  far_t gfx;
  far_t dst;
  far_t handle;
  
  if ((CrossBlitCount != '\0') && (CrossBlitPtr.ofs != 0 || CrossBlitPtr.seg != 0)) {
    CrossBlitCount = '\0';
    dst.seg = 0xa000;
    dst.ofs = CrossBlitX + CrossBlitY * 0x140;
    gfx.seg = CrossBlitPtr.seg;
    gfx.ofs = CrossBlitPtr.ofs;
    blitLoadRleGfx(gfx,dst,0);
    handle.seg = CrossBlitPtr.seg;
    handle.ofs = CrossBlitPtr.ofs;
    stshFree(handle);
    CrossBlitPtr.seg = 0;
    CrossBlitPtr.ofs = 0;
  }
  return;
}



/* 2e25:05e9 */
void __cdecl16far draw_advanceRecordFrames(void)

{
  char *framePtr;           /* &GRecords[rec].frame */
  char recState;            /* GRecords[rec].state */
  uint16_t x;
  ulong *tickRes;           /* ovr_attact_tickDelta's result */
  uint nextFrame;           /* GRecords[rec].frame + 1 */
  uint16_t cursorRes;       /* ovr_ovc23_isCursorAt's result */
  uint16_t battleRes;       /* ovr_ovc22_isOnScreenRow's result */
  uint prevTickHi;          /* the high word of prevTick */
  uint compute1Res;         /* ovr_ovc23_compute1's result */
  word count;
  int dxVal;              /* the value the image carries in DX */
  uint16_t siArg;
  uint rec;
  ulong prevTick;
  uint16_t outFlag;
  agnt_t far *recY;         /* GRecords[rec].y, the row handed to the callees */
  byte col;
  
  prevTick = CONCAT22(siArg,(*(uint16_t *)((uint8_t *)&(recordUpdateTick) + 2)));
  tickRes = attact_tickDelta((ulong *)recordUpdateTick,prevTick,0);
  if ((dxVal != 0) || ((ulong *)((int)(uint32_t *)&_DATA + 1U) < tickRes)) {
    (*(uint16_t *)((uint8_t *)&(recordUpdateTick) + 2)) = (uint16_t)*(uint16_t far *)((uint8_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs) +  2);
    (*(uint16_t *)((uint8_t *)&(recordUpdateTick))) = (uint16_t)*(ulong * far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs);
    outFlag = 0;
    for (rec = 0; prevTickHi = (uint)(prevTick >> 0x10), rec < GRecordCount; rec = rec + 1) {
      GRecords[rec].buildTimer = GRecords[rec].buildTimer + 1;
      if (20000 < GRecords[rec].buildTimer) {
        GRecords[rec].buildTimer = (uint16_t)0x14;
      }
      recState = GRecords[rec].state;
      if (recState == '\0') {
        nextFrame = GRecords[rec].frame + 1;
        prevTick = CONCAT22(prevTickHi,nextFrame);
        if ((nextFrame < GRecords[rec].frameCount) && (0x13 < GRecords[rec].buildTimer)) {
          GRecords[rec].buildTimer = (uint16_t)0;
          framePtr = (char *)&GRecords[rec].frame;
          *framePtr = *framePtr + '\x01';
        }
      }
      else if (recState == '\x01') {
        nextFrame = GRecords[rec].frame + 1;
        prevTick = CONCAT22(prevTickHi,nextFrame);
        if (nextFrame < GRecords[rec].frameCount) {
          if (0x13 < GRecords[rec].buildTimer) {
            GRecords[rec].buildTimer = (uint16_t)0;
            framePtr = (char *)&GRecords[rec].frame;
            *framePtr = *framePtr + '\x01';
          }
        }
        else {
          GRecords[rec].state = 2;
          x = GRecords[rec].x;
          recY = (agnt_t far *)GRecords[rec].y;
          cursorRes = ovc23_isCursorAt(x,(int)recY,0);
          if (((char)cursorRes != '\0') && (GRecords[rec].reserved08 != '\0')) {
            play_sfx(80,0,0);
          }
          col = (byte)x;
          battleRes = ovc22_isOnScreenRow(col,(byte)recY);
          if ((char)battleRes != '\0') {
            outFlag = CONCAT11(1,(char)outFlag);
          }
          prevTick = (ulong)prevTickHi << 0x10;
          compute1Res = ovc23_compute1(x,(int)recY,GRecords[rec].reserved08,
                                     GRecords[rec].party);
          if ((compute1Res & 0xff) == 0) {
            prevTick = prevTick & 0xffff0000;
            ovc23_placeBuilding(x,(int)recY,GRecords[rec].reserved08,
                       GRecords[rec].party);
          }
          GRecords[rec].buildTimer = (uint16_t)0;
        }
      }
      else if ((recState == '\x02') && (9 < GRecords[rec].buildTimer)) {
        if (rec + 1 < GRecordCount) {
          count = ((GRecordCount - rec) + -1) * 0x12;
          prevTick = CONCAT22(prevTickHi,count);
          _fmemmove((char *)CONCAT22(_DS,(char *)&GREC_FIELD(&GRecords[rec], buildTimer, 0)),
                    (char *)CONCAT22(_DS,(char *)&GREC_FIELD(&GRecords[rec + 1], buildTimer, 0)),count);
          rec = rec - 1;
        }
        GRecordCount = GRecordCount - 1;
        outFlag = CONCAT11((char)(outFlag >> 8),1);
      }
    }
    if ((char)outFlag != '\0') {
      ovc23_textAdlibNone(prevTickHi,outFlag,recY);
    }
    if ((char)(outFlag >> 8) != '\0') {
      constr_flushDirtyRects();
    }
  }
  return;
}


/* 2e25:0938 */

/* [R4] calls printf */

void __cdecl16far draw_redrawAll(void)

{
  bool alignRes;            /* ovr_ovc15_cellWindowFlagged's verdict */
  ulong *elapsed;           /* the tick delta the wait compares */
  int dxVal;              /* the value the image carries in DX */
  uint16_t bpArg;           /* the value the image leaves in BP */
  
  MiceUnkState = 1;
  DrawBusy = 1;
  GGameState = 1;
  if (DebugVerbose) {
    printf("%d \r",GGameState);
  }
  draw_crossBlitUnderMouse();
  GGameState = 2;
  if (DebugVerbose != false) {
    printf("%d \r",GGameState);
  }
  agnt_drawCursorFrame();
  if ((timePassing != '\0') ||
     (((GPaused == '\0' || ((alignRes = ovc15_cellWindowFlagged(), alignRes && (GOngoingBattle == '\0'))))
      && ((elapsed = attact_tickDelta((ulong *)GDailyTimeCounter,CONCAT22(bpArg,(*(uint16_t *)((uint8_t *)&(GDailyTimeCounter) + 2))),0), dxVal != 0 ||
          ((char *)0x2415a < elapsed)))))) {
    attact_startTurn();
  }
  if (GGameInProgress == '\0') {
    GGameState = 4;
    if (DebugVerbose != false) {
      printf("%d \r",GGameState);
    }
    ovc13_flashPalette();
    GGameState = 6;
    if (DebugVerbose != false) {
      printf("%d \r",GGameState);
    }
    draw_advanceRecordFrames();
    GGameState = 8;
    if (DebugVerbose != false) {
      printf("%d \r",GGameState);
    }
    if (strongholdCheckPending != '\0') {
      ovc24_checkStrongholds();
    }
  }
  DrawBusy = 0;
  return;
}



/* 2e25:0ad1 */

/* [R4] calls ovr_resetTextBlitCycle */

void __cdecl16far draw_resetTextCycle(void)

{
  draw_flushCrossBlit();
  resetTextBlitCycle();
  return;
}



/* 2e25:0adf */

uint16_t __cdecl16far gameProcessKey(void)

{
  uint16_t key;
  uint16_t rollVal;          /* randBelow(2,0), handed to the castle text */
  char *msgPtr;
  undefined1 sayAttr;       /* the attribute handed to ovr_say */
  static char msg[64];   /* DGROUP-backed formatting buffer */
  
  key = biosReadKey();
  if (key == 0x320d) {
    if (AudioAssetsReady2 != '\0') {
      stop_audio();
    }
    AudioAssetsReady2 = '\x01' - (AudioAssetsReady2 != '\0');
  }
  else if (key == 0x1f13) {
    if (AudioAssetsReady1 != '\0') {
      stop_audio();
    }
    AudioAssetsReady1 = '\x01' - (AudioAssetsReady1 != '\0');
  }
  else if (GDebug != false) {
    if (key == 0x1000) {
      ovc30_ditherUnitCells(GfxRndSeed,GfxRndSeed2,(char)GfxRndSeed2);
    }
    else if ((key == 0x1300) && (VideoFlag_2410_0167 == 0)) {
      VideoFlag_2410_0167 = 1;
      miceBlitRect((brect_t *)(BlitRects + 1),0x10);
      ovc40_showBackdropScreen('\0',(char *)(char *)(dgroupStrings_0169 + 0xE8),0x2410,(char *)(char *)(dgroupStrings_0169 + 0x111),0x2410,0,0,0,0,0);
      miceRestoreArea((brect_t *)(BlitRects + 1),0x10);
      VideoFlag_2410_0167 = 0;
    }
    else if (key == 0x1500) {
      ovc41_flagAgents();
    }
    else if ((key == 0x1900) && (VideoFlag_2410_0167 == 0)) {
      VideoFlag_2410_0167 = 1;
      miceBlitRect((brect_t *)(BlitRects + 1),0x10);
      rollVal = randBelow(2,0);
      season_textHalflingCastle((uint8_t)rollVal);
      miceRestoreArea((brect_t *)(BlitRects + 1),0x10);
      VideoFlag_2410_0167 = 0;
    }
    else if (key == 0x1f00) {
      GTimeHi = 1;
    }
    else if (key == 0x2000) {
      DebugVerbose = (bool)('\x01' - (DebugVerbose != false));
    }
    else if (key == 0x2100) {
      ovc41_buildingNotice('\n');
    }
    else if (key == 0x2200) {
      destroyLatchSide0 = 1;
    }
    else if (key == 0x2300) {
      msgPtr = stsprintf(msg,(char *)CONCAT22(0x286,_SS),
                             (char *)CONCAT22(GSeed,(char *)0x26510),(char)SeedHi);
      say(msgPtr,sayAttr);
    }
    else if (key == 0x2400) {
      constrct_spawnUnits();
    }
    else if (key == 0x2500) {
      destroyLatchSide1 = 1;
    }
    else if (key == 0x2600) {
      GCharLevelsInc = GCharLevelsInc + '\x01';
      msgPtr = stsprintf(msg,(char *)CONCAT22(0x297,_SS),
                             (char *)(ulong)CONCAT12(GCharLevelsInc,0x2410));
      say(msgPtr,sayAttr);
    }
    else if (key == 0x2c00) {
      ovc41_settleAgents();
    }
    else if (key == 0x2e00) {
      dbgPromoteEnemy();
    }
    else if (key == 0x3000) {
      ovc41_buildingNotice('\x01');
    }
    else if (key == 0x3200) {
      ovc20_textLenLoc();
    }
  }
  return key;
}



/* 2e25:0d35 */
uint16_t __cdecl16far draw_waitForInput(void)

{
  bool firstPass;
  int startX;
  int startY;
  byte miceResult;
  uint16_t keyAvail;
  uint16_t key;
  uint16_t drainKey;
  undefined1 extraout_AH;
  int lastCounterLo;
  int lastCounterHi;
  
  lastCounterHi = -1;
  lastCounterLo = -1;
  miceBlitRect((brect_t *)(BlitRects + 1),0x2410);
  startY = MouseY;
  startX = MouseX;
  firstPass = false;
  MouseMoved = 0;
  while( true ) {
    if ((*(int far *)((uint8_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs) +  2) != lastCounterHi) ||
       (*(int far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs) != lastCounterLo)) {
      lastCounterHi = *(int far *)((uint8_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs) +  2);
      lastCounterLo = *(int far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs);
      draw_redrawAll();
      if (GGameInProgress != '\0') {
        miceRestoreArea((brect_t *)(BlitRects + 1),0x2410);
        draw_resetTextCycle();
        return 0;
      }
    }
    keyAvail = biosKeyAvail();
    if ((char)keyAvail != '\0') break;
    miceResult = init2_pollMouse((uint16_t *)&MouseX,(uint16_t *)&MouseY,0x2410);
    if (CONCAT11(extraout_AH,miceResult) == 0) {
      firstPass = true;
    }
    else if (((firstPass) || (startX != MouseX)) || (startY != MouseY)) {
      if (!firstPass) {
        MouseMoved = 1;
      }
      miceRestoreArea((brect_t *)(BlitRects + 1),0x2410);
      MouseBkgPixel = *(undefined1 *)(MouseY * 0x140 + MouseX);
      draw_resetTextCycle();
      GGameState = 0x36;
      if (DebugVerbose != false) {
        printf("%d \r",GGameState);
      }
      return 0xffff;
    }
  }
  GGameState = 0x3b;
  if (DebugVerbose != false) {
    printf("%d \r",GGameState);
  }
  miceRestoreArea((brect_t *)(BlitRects + 1),0x2410);
  draw_resetTextCycle();
  key = gameProcessKey();
  while (drainKey = biosKeyAvail(), (char)drainKey != '\0') {
    key = gameProcessKey();
  }
  GGameState = 0x35;
  if (DebugVerbose == false) {
    GGameState = 0x35;
    return key;
  }
  printf("%d \r",GGameState);
  return key;
}


/* 2e25:0efd */

/* [R4] calls ovr_blitLoadRleGfx */

void __cdecl16far draw_menuRowPanel(int menuIndex)

{
  int row1;
  byte y1;
  int rowOfs;                /* draw_compute1's result, the row's offset */
  uint8_t *ofs2;
  uint y1_00;
  byte y2;
  far_t gfx;
  far_t dst;
  
  if (((uint8_t *)MenuItemEnabled)[menuIndex] != 0xff) {
    row1 = *(int *)(menuIndex * 2 + 0xda);
    dst.seg = TextBlitDstSeg;
    dst.ofs = row1 * 0x140 + 0x124;
    gfx.seg = panel01Cut1Seg;
    gfx.ofs = panel01Cut1Ofs;
    blitLoadRleGfx(gfx,dst,0);
    rowOfs = draw_compute1(menuIndex);
    ofs2 = (uint8_t *)(rowOfs + 2);
    y1_00 = draw_compute2(menuIndex);
    y1 = (byte)row1;
    y2 = (byte)y1_00;
    driver_compute5(0x12e,y1,(uint16_t)ofs2,y2,0x126,y1 + 8,(uint)SpecialColors[0],0);
    driver_compute5(0x12e,y1,(uint16_t)ofs2,y2,0x136,y1 + 8,(uint)SpecialColors[1],0);
    driver_compute5((uint16_t)ofs2,y2,0x126,y1 + 8,0x136,y1 + 8,(uint)SpecialColors[2],0);
    driver_drawLine((uint8_t *)((int)&GUnitDescriptions[0x10].seg + 1),row1,ofs2,y1_00,SpecialColors[3],0,0,0,0);
    driver_drawLine(ofs2,y1_00,(uint8_t *)((int)&GUnitDescriptions[0x12].seg + 1),row1 + 8,SpecialColors[4],0,0,0,0);
    driver_drawLine((uint8_t *)((int)&GUnitDescriptions[0xe].seg + 1),row1 + 8,ofs2,y1_00,SpecialColors[5],0,0,0,0);
    driver_fillRect((uint)ofs2,y1_00,(uint)ofs2,y1_00,0x6c,TextBlitDstSeg,0,0,0,0,0);
    draw_menuRowBar((uint)GMenuItem,TextBlitDstSeg);
  }
  return;
}



/* 2e25:10c7 */

/* Clamps and stores the menu cursor offset and draws the selection indicator lines. */

void __cdecl16far draw_menuCursor(int x,int y)

{
  if (x < 0) {
    x = 0;
  }
  if (y < 0) {
    y = 0;
  }
  if (0x38 < x) {
    x = 0x38;
  }
  if (0x1c < y) {
    y = 0x1c;
  }
  if ((x < 0x1d) || (x + -0x1c <= y)) {
    if ((x < 0x1c) && (y < 0x1c - x)) {
      x = (int)(char)((undefined *)&menuCursorX)[GMenuItem];
      y = (int)(char)((undefined *)&menuCursorY)[GMenuItem];
    }
  }
  else {
    x = (int)(char)((undefined *)&menuCursorX)[GMenuItem];
    y = (int)(char)((undefined *)&menuCursorY)[GMenuItem];
  }
  ((undefined *)&menuCursorX)[GMenuItem] = (undefined1)x;
  ((undefined *)&menuCursorY)[GMenuItem] = (char)y;
  driver_compute5(0x10f,0x3b,x + 0xf3,(char)y + 0x3b,0xf3,0x57,(uint)SpecialColors[0],
                      TextBlitDstSeg);
  driver_compute5(0x10f,0x3b,x + 0xf3,(char)y + 0x3b,299,0x57,(uint)SpecialColors[1],
                      TextBlitDstSeg);
  driver_compute5(x + 0xf3,(char)y + 0x3b,0xf3,0x57,299,0x57,(uint)SpecialColors[2],
                      TextBlitDstSeg);
  driver_drawLine((uint8_t *)(far_t *)(GUnitDescriptions + 9),0x3b,(uint8_t *)(x + 0xf3),y + 0x3b,SpecialColors[3],TextBlitDstSeg,0,0,0);
  driver_drawLine((uint8_t *)(x + 0xf3),y + 0x3b,(uint8_t *)(far_t *)(GUnitDescriptions + 0x10),0x57,SpecialColors[4],TextBlitDstSeg,0,0,0);
  driver_drawLine((uint8_t *)(x + 0xf3),y + 0x3b,(uint8_t *)(far_t *)(GUnitDescriptions + 2),0x57,SpecialColors[5],TextBlitDstSeg,0,0,0);
  driver_fillRect(x + 0xf3,y + 0x3b,x + 0xf3,y + 0x3b,0x6c,TextBlitDstSeg,0,0,0,0,0);
  draw_menuRowPanel((uint)GMenuItem);
  return;
}



/* 2e25:130a */

/* Blits the Build/Recruit/Train/Movement labels at their fixed toolbar positions. */

void __cdecl16far draw_toolbarLabels(void)

{
  far_t gfx;
  far_t gfx_00;
  far_t gfx_01;
  void *blitBuf;
  uint16_t *menuEntry;
  char *text;
  uint16_t dxSeg;         /* the segment the image holds in DX at entry */
  uint16_t segWord;
  byte *textOfs;
  uint16_t seg;
  uint8_t term;
  far_t ptr;
  far_t dst;
  far_t dst_00;
  far_t dst_01;
  far_t handle;
  char textBuf [44];
  
  if (!GameRunning) {
    blitBuf = stshAlloc(0xfa0f);
    ptr.seg = dxSeg;
    ptr.ofs = (uint16_t)blitBuf;
    segWord = dxSeg;
    alignToSeg(ptr);
    dst.seg = segWord;
    dst.ofs = 0x4826;
    gfx.seg = nwpanel1Cut1Seg;
    gfx.ofs = nwpanel1Cut1Ofs;
    TextBlitDstSeg = segWord;
    blitLoadRleGfx(gfx,dst,0);
    if (GMenuItem == 5) {
      dst_00.seg = TextBlitDstSeg;
      dst_00.ofs = 0x4975;
      gfx_00.seg = *(uint16_t near *)((int)&LbmBigcomp50x42.seg + (uint)bigcompFrame * 4);
      gfx_00.ofs = ((far_t near *)&LbmBigcomp50x42 + bigcompFrame)->ofs;
      blitLoadRleGfx(gfx_00,dst_00,0);
      TextBlitX = 0xea;
      TextBlitY = 0x62;
      blitText((char *)(char *)(dgroupStrings_0169 + 0x16C),(byte *)CONCAT22(Font03.ofs,(char *)0x26510),
                   Font03.seg,0x3f);
    }
    else if ((GMenuItem < 5) && (((uint8_t *)MenuItemEnabled)[GMenuItem] != 0xff)) {
      dst_01.seg = TextBlitDstSeg;
      dst_01.ofs = 0x482a;
      gfx_01.seg = trianglsCut1Seg;
      gfx_01.ofs = trianglsCut1Ofs;
      blitLoadRleGfx(gfx_01,dst_01,0);
      TextBlitX = 0xe6;
      TextBlitY = 0x3e;
      blitText((char *)"Recruit",(byte *)CONCAT22(Font02.ofs,(char *)0x26510),
                   Font02.seg,0x3f);
      TextBlitX = 0x11e;
      TextBlitY = 0x3e;
      blitText((char *)"Train",(byte *)CONCAT22(Font02.ofs,(char *)0x26510),Font02.seg
                   ,0x3f);
      TextBlitX = 0x104;
      TextBlitY = 0x5b;
      blitText((char *)"Build",(byte *)CONCAT22(Font02.ofs,(char *)0x26510),Font02.seg
                   ,0x3f);
      TextBlitX = 0xea;
      TextBlitY = 0x62;
      term = 0x3f;
      menuEntry = (uint16_t *)((uint)((uint8_t *)MenuItemEnabled)[GMenuItem] * 4);
      textOfs = (byte *)((char *)0x2627a);
      segWord = Font03.ofs;
      seg = Font03.seg;
      text = (char *)ovc45_compute9(textBuf,(char *)CONCAT22(*menuEntry,_SS),
                                        (char *)CONCAT22(Font03.ofs,(char *)menuEntry[1]),Font03.seg,
                                        'T',3);
      blitText(text,(byte *)CONCAT22(segWord,textOfs),seg,term);
      draw_menuCursor((int)(char)((undefined *)&menuCursorX)[GMenuItem],
                      (int)(char)((undefined *)&menuCursorY)[GMenuItem]);
      draw_updateRowBar((uint)((uint8_t *)menuItemRow)[GMenuItem],TextBlitDstSeg);
    }
    blitRaw(0xe6,0x39,0x13a,0x71,TextBlitDstSeg,0xa000);
    TextBlitDstSeg = 0xa000;
    handle.seg = dxSeg;
    handle.ofs = (uint16_t)blitBuf;
    stshFree(handle);
  }
  return;
}



/* 2e25:15d6 */

/* [R2] string "arena" */

bool __cdecl16far draw_textArena(void)

{
  bool ok;                  /* true until a flag says the spot is taken */
  int i;                    /* 0 .. 3, the three cells tested */
  
  if (DebugVerbose) {
    ok = true;
  }
  else if (CurPartySlot == '\0') {
    ok = true;
  }
  else if ((CurPartySlot == '\x01') && (PartyCount != '\0')) {
    ok = true;
  }
  else {
    for (i = 0; i < 3; i = i + 1) {
      if ((((short (*) [60] [148])GMapFlags)[-1][GfxRndSeed2 + 0x3b][GfxRndSeed + i + 0x92] & 8U
          ) != 0) {
        return true;
      }
    }
    ok = false;
  }
  return ok;
}



/* 2e25:1662 */

/* Frees the audioSaveCut1/2 ring buffers, clears their handles and cleans the ring buffer. */

void __cdecl16far draw_freeRingBuffers(void)

{
  far_t handle;
  far_t handle_00;
  far_t handle_01;
  far_t handle_02;
  
  if (audioSaveCut1Ofs != 0 || audioSaveCut1Seg != 0) {
    handle.seg = audioSaveCut1Seg;
    handle.ofs = audioSaveCut1Ofs;
    stshFree(handle);
  }
  audioSaveCut1Seg = 0;
  audioSaveCut1Ofs = 0;
  if (audioSaveCut2Ofs != 0 || audioSaveCut2Seg != 0) {
    handle_00.seg = audioSaveCut2Seg;
    handle_00.ofs = audioSaveCut2Ofs;
    stshFree(handle_00);
  }
  audioSaveCut2Seg = 0;
  audioSaveCut2Ofs = 0;
  if (upperTextOfs != (byte *)0x0 || upperTextSeg != 0) {
    handle_01.seg = upperTextSeg;
    handle_01.ofs = (uint16_t)upperTextOfs;
    stshFree(handle_01);
  }
  upperTextSeg = 0;
  upperTextOfs = (byte *)0x0;
  clean_ring_buffer();
  if (CrossBlitPtr.ofs != 0 || CrossBlitPtr.seg != 0) {
    handle_02.seg = CrossBlitPtr.seg;
    handle_02.ofs = CrossBlitPtr.ofs;
    stshFree(handle_02);
  }
  CrossBlitPtr.seg = 0;
  CrossBlitPtr.ofs = 0;
  clearMiceProcessed();
  return;
}



/* 2e25:1759 */

/* [R7] body shape: compute */

uint16_t __cdecl16far draw_compute4(byte type)

{
  if (type != 0x37) {
    if (type < 0x38) {
      if (type != 0x1e) {
        if (type < 0x1f) {
          if (((type != 9) && (type != 0xe)) && (type != 0x1c)) {
            return 0;
          }
        }
        else if ((type != 0x1f) && (type != 0x20)) {
          return 0;
        }
      }
    }
    else if (type != 0x44) {
      if (type < 0x45) {
        if ((type != 0x38) && (type != 0x39)) {
          return 0;
        }
      }
      else if ((type != 0x45) && (type != 0x55)) {
        return 0;
      }
    }
  }
  return 1;
}



/* 2e25:17b3 */

/* [R4] calls ovr_toggle_pause */

void __cdecl16far draw_pauseMenu(void)

{
  bool ok;
  uint16_t value;
  uint menuRow;
  uint menuCol;
  uint16_t hit;
  int dstSeg;
  uint menuRow2;
  char choice;
  byte menuItem;
  
  GGameState = 0x36;
  if (DebugVerbose) {
    printf("%d \r",GGameState);
  }
  if ((((MouseX < 0xc) || (0xde < MouseX)) || (MouseY < 7)) ||
     ((0x96 < MouseY || (MouseMoved != 0)))) {
    if ((MouseMoved == 0) &&
       ((((0xde < MouseX && (MouseX < 0xee)) && ((7 < MouseY && (MouseY < 0x33)))) ||
        ((((GOngoingBattle != '\0' && (0xee < MouseX)) && (MouseX < 0x135)) &&
         (((6 < MouseY && (MouseY < 0x37)) && (ok = draw_textArena(), ok)))))))) {
      ovc41_cannotSeeTerrainNotice();
    }
    else if ((((MouseMoved != 0) || (MouseX < 0xef)) ||
             ((0x134 < MouseX || ((MouseY < 7 || (0x36 < MouseY)))))) ||
            ((GOngoingBattle != '\0' && (ok = draw_textArena(), ok)))) {
      if ((((MouseX < 9) || (0x18 < MouseX)) || (MouseY < 0xb5)) ||
         ((0xc4 < MouseY || (MouseMoved != 0)))) {
        if ((((trianglesShown == '\0') || ((MouseX < 10 || (0x16 < MouseX)))) || (MouseY < 0x9e)) ||
           ((0xaa < MouseY || (MouseMoved != 0)))) {
          if ((GMenuItem == 5) &&
             ((((0xf4 < MouseX && (0x39 < MouseY)) && (MouseX < 0x128)) &&
              ((MouseY < 0x65 && (hit = draw_compute4(MouseBkgPixel), (char)hit != '\0')))))) {
            choice = '\0';
            MenuMode = '\x01';
            if ((int)(MouseX - 0xf5) <= (int)(MouseY - 0x36)) {
              choice = '\x02';
            }
            if ((int)(0x2e - (MouseY - 0x3a)) < (int)(MouseX - 0xf5)) {
              if (choice == '\0') {
                choice = '\x01';
              }
            }
            else if (choice == '\x02') {
              choice = '\x03';
            }
            ovc41_scrollBackdrop(choice,0);
            draw_textTalkwin9Lbm();
          }
          else if (((GMenuItem < 5) &&
                   (((0xf2 < MouseX && (MouseX < 300)) && ((MouseY < 0x58 && (0x3a < MouseY)))))) &&
                  (((MouseX < 0x110 && (0x10f - MouseX <= MouseY - 0x3b)) ||
                   ((0x10f < MouseX && (MouseX - 0x10f <= MouseY - 0x3b)))))) {
            draw_menuCursor(MouseX - 0xf3,MouseY - 0x3b);
            MenuMode = '\x01';
            draw_textTalkwin9Lbm();
            ovc41_unitStatusText(GMenuItem);
          }
          else if ((((MouseX < 0xea) || (0x13a < MouseX)) || (MouseY < 0x6d)) ||
                  ((0x6f < MouseY || (4 < GMenuItem)))) {
            if (((0x123 < MouseX) && ((MouseX < 0x139 && (0x85 < MouseY)))) && (MouseY < 200)) {
              menuCol = (MouseY - 0x86) % 0xd;
              if ((menuCol < 9) &&
                 ((((MouseX < 0x12f && (0x12e - MouseX <= menuCol)) ||
                   ((0x12e < MouseX && (MouseX - 0x12e <= menuCol)))) &&
                  ((menuRow = (MouseY - 0x86) / 0xd, menuRow < 5 &&
                   (((uint8_t *)MenuItemEnabled)[menuRow] != 0xff)))))) {
                menuItem = (byte)menuRow;
                if (GMenuItem != menuRow) {
                  GMenuItem = menuItem;
                  MenuMode = 1;
                  draw_toolbarLabels();
                  ovc41_unitStatusText(GMenuItem);
                  draw_textTalkwin9Lbm();
                  return;
                }
                if (GOngoingBattle != '\0') {
                  ui_textDefineRegionCommand(menuItem);
                  return;
                }
                MenuMode = 1;
                draw_toolbarLabels();
                draw_textTalkwin9Lbm();
                ovc41_unitStatusText(GMenuItem);
                return;
              }
              if (menuRow2 == 0xb) {
                menuRow2 = (MouseY - 0x86) / 0xd;
                if (((uint8_t *)MenuItemEnabled)[menuRow2] == 0xff) {
                  return;
                }
                menuItem = (byte)menuRow2;
                GMenuItem = menuItem;
                MenuMode = 2;
                draw_toolbarLabels();
                draw_textTalkwin9Lbm();
                attact_updateAttractEntry((uint)GMenuItem,1);
                return;
              }
            }
            if ((((MouseX < 0xea) || (0x123 < MouseX)) || (MouseY < 0x86)) ||
               (((199 < MouseY || (menuRow2 = (MouseY - 0x86) / 0xd, 8 < (MouseY - 0x86) % 0xd)) ||
                ((4 < menuRow2 || (((uint8_t *)MenuItemEnabled)[menuRow2] == 0xff)))))) {
              if (((MouseX < 0x125) || (0x137 < MouseX)) ||
                 ((MouseY < 0x72 ||
                  (((0x82 < MouseY || (MouseMoved != 0)) ||
                   (hit = draw_compute4(MouseBkgPixel), (char)hit == '\0')))))) {
                if (((MouseMoved == 0) && (0xea < MouseX)) &&
                   ((MouseX < 0x115 && ((0x73 < MouseY && (MouseY < 0x80)))))) {
                  toggle_pause();
                  draw_toolbarLabels();
                }
              }
              else {
                GMenuItem = 5;
                MenuMode = '\x01';
                draw_toolbarLabels();
                draw_textTalkwin9Lbm();
              }
            }
            else {
              manage_showSettlementScreen(((uint8_t *)MenuItemEnabled)[menuRow2]);
            }
          }
          else {
            dstSeg = -0x6000;
            value = attact_textAbnormalProgramTermination(MouseX - 0xea,GMenuItem);
            draw_updateRowBar(value,dstSeg);
            if (MenuMode == '\x02') {
              attact_updateAttractEntry((uint)GMenuItem,0);
            }
            else {
              attact_updateAttractEntry((uint)GMenuItem,1);
            }
            MenuMode = '\x02';
            draw_textTalkwin9Lbm();
          }
        }
        else {
          manage_textHalflingCastle();
        }
      }
      else {
        attact_refreshAgentState();
        uiMainMenu();
      }
    }
    else {
      ovc13_setGridOrigin(MouseX - 0xef >> 1,MouseY - 7,'\0');
    }
  }
  else if (GOngoingBattle == '\0') {
    ok = stats_selectAgentAt(MouseX - 0xc,MouseY - 7);
    if (!ok) {
      ovc45_showLandInfo(MouseX - 0xc,MouseY - 7);
    }
  }
  else {
    ovc13_setGridOriginWindow(MouseX - 0xc >> 1,MouseY - 7,'\0');
  }
  return;
}



/* 2e25:1d7c */

/* [R2] string "%s: provides more housing." */

bool __cdecl16far draw_textProvidesMoreHousing(void)

{
  undefined1 result;        /* 0 keep waiting, 1 confirm, 2 cancel */
  uint16_t btnState;        /* ovr_miceButtonsStates' bits */
  uint16_t keyAvail;        /* ovr_biosKeyAvail's verdict */
  uint16_t keyCode;         /* gameProcessKey's key */
  
  btnState = miceButtonsStates();
  if ((btnState & 1) == 0) {
    if ((btnState & 2) == 0) {
      keyAvail = biosKeyAvail();
      if ((char)keyAvail != '\0') {
        keyCode = gameProcessKey();
        if (keyCode == 0x11b) {
          return true;
        }
        if (keyCode == 0x1c0d) {
          return true;
        }
      }
      audio_scheduleAmbient();
      result = 0;
    }
    else {
      result = 2;
    }
  }
  else {
    result = 1;
  }
  return (bool)result;
}





