/*
 * draw.c, overlay 02 - the side panel (party menu rows, the order cursor triangle, the toolbar),
 * the blinking cross marker, the per-tick redraw / construction-record animation, the input
 * wait loop with the debug keys, and the click dispatcher of the main screen.
 * original: 2e25:0000 - 2e25:1dcb (22 functions; 1dcc..207f is data)
 */
#include "recovered.h"

#define VGA_SEG             0xA000u
#define SCREEN_W            320
#define SCREEN_OFS(x, y)    ((y) * SCREEN_W + (x))

#define MENU_SLOTS          5           /* party menu rows; GMenuItem 5 is the movement compass */
#define MENU_MOVEMENT       5
#define MENU_DISABLED       0xFF        /* MenuItemEnabled[] value of an unused row */


/* A cut stored as two 16-bit globals (offset word first) or as a far_t, viewed as the far
   pointer it holds. */
#define CUT(ofsWord)        (*(cte_t far * far *)&(ofsWord))
#define CUT_TABLE(f)        ((cte_t far * far *)&(f))
#define CROSS_PTR           (*(char far * far *)&CrossBlitPtr)
#define FONT(f)             (*(byte far * far *)&(f))
#define BIOS_TICKS          (**(uint32_t far * far *)&BDA_DailyTimeCounter)

/* An RLE picture starts with a header; its width and height words sit at +5 and +7. */
#define RLE_WIDTH(p)        (*(int16_t far *)((p) + 5))
#define RLE_HEIGHT(p)       (*(int16_t far *)((p) + 7))

/* Record the main-loop state (shown on screen when DebugVerbose is on). */
#define SET_GAME_STATE(n) \
  GGameState = (n); \
  if (DebugVerbose) { \
    printf("%d \r", GGameState); \
  }


/* 2e25:0000 */

/* Draw the strength bar of menu row `slot` in the two bar colours. */
void draw_menuRowBar(int16_t slot, uint16_t dstSeg)
{
  uint16_t barLen;
  int16_t y;

  if (slot < MENU_SLOTS && MenuItemEnabled[slot] != MENU_DISABLED) {
    barLen = attact_statPercent(slot) * 23 / 81;
    y = slot * 13 + 0x91;
    if (barLen != 0) {
      driver_fillRect(0x124, y, barLen + 0x124 - 1, y, SpecialColors[6], dstSeg);
    }
    if (barLen <= 21) {
      driver_fillRect(barLen + 0x124, y, 0x139, y, SpecialColors[7], dstSeg);
    }
  }
}


/* 2e25:0098 */

/* Set the unit count ordered to the current square for the selected row (clamped to the
   party's units) and redraw the count slider and the row bar. */
void draw_updateRowBar(int16_t count, uint16_t dstSeg)
{
  uint16_t maxUnits;
  int16_t barLen;

  if (GMenuItem < MENU_SLOTS) {
    if (dstSeg == VGA_SEG) {
      draw_flushCrossBlit();
    }
    maxUnits = attact_countPartyUnits(GMenuItem);
    if (bldrec_findDryColumn(GViewMapX, GViewMapY) < 0) {
      maxUnits = 0;
    }
    if (count < 0) {
      count = 0;
    } else if (count > maxUnits) {
      count = maxUnits;
    }
    CurSquareRec.count[GMenuItem] = count;
    barLen = attact_statPercent(GMenuItem);
    if (barLen != 0) {
      driver_fillRect(0xEA, 0x6D, barLen + 0xE9, 0x6F, SpecialColors[6], dstSeg);
    }
    if (barLen <= 0x4F) {
      driver_fillRect(barLen + 0xEA, 0x6D, 0x139, 0x6F, SpecialColors[7], dstSeg);
    }
    draw_menuRowBar(GMenuItem, dstSeg);
  }
}


/* 2e25:018a */

/* Screen x of the order cursor of menu row `slot`, scaled into the row's little triangle. */
int16_t draw_slotCursorX(int16_t slot)
{
  int16_t y;
  int16_t x;

  y = CurSquareRec.cursorY[slot] * 18 / 57;
  x = CurSquareRec.cursorX[slot] * 18 / 57;
  if (x > 8 && x - 8 > y) {
    x--;
  } else if (x < 8 && 8 - x > y) {
    x++;
  }
  return x + 0x124;
}


/* 2e25:01eb */

/* Screen y of the order cursor of menu row `slot`. */
int16_t draw_slotCursorY(int16_t slot)
{
  return MenuRowY[slot] + CurSquareRec.cursorY[slot] * 18 / 57;
}


/* 2e25:0217 */

/* Put the cross marker over the agent column `crossAgentIndex`. */
void draw_setCrossBlitPos(void)
{
  CrossBlitX = crossAgentIndex * 0x34 + 0x26;
  CrossBlitY = columnScreenY[CrossBlitX - 12] - 15;
}


/* 2e25:0245 */

/* Stereo pan (0 right .. 127 left) of a sound at screen column `x`. */
uint16_t draw_sfxPan(int16_t x)
{
  return (uint16_t)((319 - x) * 128) / 320;
}


/* 2e25:025a */

/* Start the blinking cross marker at the spot the current menu choice points to: capture the
   screen under it, draw the first frame and play the click (unless the mouse moved). */
void draw_textTalkwin9Lbm(void)
{
  if (GameRunning) {
    return;
  }
  CrossBlitFlag = 0;
  CrossBlitCount2 = 0;
  CrossBlitCount = 1;
  if (CROSS_PTR != 0) {
    stshFree(CROSS_PTR);
  }
  CROSS_PTR = 0;
  if (MenuMode == MENU_MODE_STATUS) {
    if (GMenuItem == MENU_MOVEMENT) {
      switch (bigcompFrame) {
      case BIGCOMP_NORTH:
        CrossBlitX = 0x108;
        CrossBlitY = 0x46;
        break;
      case BIGCOMP_EAST:
        CrossBlitX = 0x10C;
        CrossBlitY = 0x49;
        break;
      case BIGCOMP_SOUTH:
        CrossBlitX = 0x108;
        CrossBlitY = 0x4D;
        break;
      case BIGCOMP_WEST:
        CrossBlitX = 0x103;
        CrossBlitY = 0x49;
        break;
      }
    } else if (GMenuItem <= 4) {
      CrossBlitX = CurSquareRec.cursorX[GMenuItem] + 0xED;
      CrossBlitY = CurSquareRec.cursorY[GMenuItem] + 0x3B - 5;
    }
  } else if (MenuMode == MENU_MODE_ORDERS) {
    if (GMenuItem == MENU_MOVEMENT) {
      CrossBlitX = 0x128;
      CrossBlitY = 0x73;
    } else {
      CrossBlitX = attact_statPercent(GMenuItem) + 0xE4;
      CrossBlitY = 0x68;
    }
  } else if (GMenuItem == MENU_MOVEMENT) {
    CrossBlitX = 0x128;
    CrossBlitY = 0x73;
  } else if (GMenuItem <= 4) {
    CrossBlitX = draw_slotCursorX(GMenuItem) - 6;
    CrossBlitY = draw_slotCursorY(GMenuItem) - 5;
  }
  if (!CrossBlitFlag) {
    CROSS_PTR = stshRleCut(MK_FP(VGA_SEG, 0), CrossBlitX, CrossBlitY, CrossBlitX + 13,
                           CrossBlitY + 9);
    blitLoadRleGfx(CUT_TABLE(CrossBlitGfx)[0],
                   MK_FP(VGA_SEG, CrossBlitY * SCREEN_W + CrossBlitX));
  }
  if (MouseMoved == 0) {
    play_sfxU(MUS_PING, 1, draw_sfxPan(CrossBlitX));
  }
}


/* 2e25:046b */

/* Animate the cross marker: every third call restore the screen under it and draw the next
   of its frames (frames 1..3, then just the saved background). */
void draw_crossBlitUnderMouse(void)
{
  brect_t rect;

  if (CrossBlitFlag) {
    return;
  }
  if (CROSS_PTR == 0) {
    return;
  }
  CrossBlitCount2++;
  if (CrossBlitCount2 < 3) {
    return;
  }
  CrossBlitCount2 = 0;
  if (CrossBlitCount == 0 || CrossBlitCount > 4) {
    return;
  }
  rect.x1 = CrossBlitX;
  rect.y1 = CrossBlitY;
  rect.x2 = CrossBlitX + RLE_WIDTH(CROSS_PTR) - 1;
  rect.y2 = CrossBlitY + RLE_HEIGHT(CROSS_PTR) - 1;
  rect.seg = VGA_SEG;
  miceRestoreArea(&rect);
  blitLoadRleGfx((cte_t far *)CROSS_PTR, MK_FP(VGA_SEG, CrossBlitY * SCREEN_W + CrossBlitX));
  if (CrossBlitCount <= 3) {
    blitLoadRleGfx(CUT_TABLE(CrossBlitGfx)[CrossBlitCount],
                   MK_FP(VGA_SEG, CrossBlitY * SCREEN_W + CrossBlitX));
  }
  miceBlitRect(&rect);
  CrossBlitCount++;
}


/* 2e25:0573 */

/* Remove the cross marker: put back the screen under it and free the capture. */
void draw_flushCrossBlit(void)
{
  if (!CrossBlitCount) {
    return;
  }
  if (CROSS_PTR != 0) {
    CrossBlitCount = 0;
    blitLoadRleGfx((cte_t far *)CROSS_PTR,
                   MK_FP(VGA_SEG, CrossBlitY * SCREEN_W + CrossBlitX));
    stshFree(CROSS_PTR);
    CROSS_PTR = 0;
  }
}


/* 2e25:05e9 */

/* Once every two timer ticks advance the construction records: animate their frames, place
   the building when a record finishes and drop records that have been done for a while. */
void draw_advanceRecordFrames(void)
{
  int16_t x;
  int16_t y;
  char redraw;
  char removed;
  uint16_t i;

  if (attact_tickDelta(recordUpdateTick) < 2) {
    return;
  }
  recordUpdateTick = BIOS_TICKS;
  redraw = 0;
  removed = 0;
  for (i = 0; i < GRecordCount; i++) {
    GRecords[i].buildTimer++;
    if (GRecords[i].buildTimer > 20000) {
      GRecords[i].buildTimer = 20;
    }
    switch (GRecords[i].state) {
    case 0:
      if (GRecords[i].frame + 1 < GRecords[i].frameCount && GRecords[i].buildTimer >= 20) {
        GRecords[i].buildTimer = 0;
        GRecords[i].frame++;
      }
      break;
    case 1:
      if (GRecords[i].frame + 1 < GRecords[i].frameCount) {
        if (GRecords[i].buildTimer >= 20) {
          GRecords[i].buildTimer = 0;
          GRecords[i].frame++;
        }
      } else {
        GRecords[i].state = 2;
        x = GRecords[i].x;
        y = GRecords[i].y;
        if (bldrec_isCursorCell(x, y) && GRecords[i].bldType) {
          play_sfx(MUS_PLACEB5, 0);
        }
        if (party_isOnScreenRow(x, y)) {
          redraw = 1;
        }
        if (!bldrec_placeJoined(x, y, GRecords[i].bldType, GRecords[i].party)) {
          bldrec_placeBuilding(x, y, GRecords[i].bldType, GRecords[i].party);
        }
        GRecords[i].buildTimer = 0;
      }
      break;
    case 2:
      if (GRecords[i].buildTimer >= 10) {
        if (i + 1 < GRecordCount) {
          _fmemmove(&GRecords[i], &GRecords[i + 1], (GRecordCount - i - 1) * sizeof(grec_t));
          i--;
        }
        GRecordCount--;
        removed = 1;
      }
      break;
    }
  }
  if (removed) {
    bldrec_updateCursorColumns();
  }
  if (redraw) {
    constr_flushDirtyRects();
  }
}


/* 2e25:0938 */

/* The per-tick work of the main loop: animate the cross marker and the cursor, start the next
   turn when it is due, cycle the palette and advance the construction records. */
void draw_redrawAll(void)
{
  MiceUnkState = 1;
  DrawBusy = 1;
  SET_GAME_STATE(1);
  draw_crossBlitUnderMouse();
  SET_GAME_STATE(2);
  agnt_drawCursorFrame();
  if (timePassing ||
      ((!GPaused || (sprite_cellWindowFlagged() && !GOngoingBattle)) &&
       attact_tickDelta(GDailyTimeCounter) >= 0x5B)) {
    attact_startTurn();
  }
  if (GGameInProgress) {
    DrawBusy = 0;
    return;
  }
  SET_GAME_STATE(4);
  minimap_flashPalette();
  SET_GAME_STATE(6);
  draw_advanceRecordFrames();
  SET_GAME_STATE(8);
  if (strongholdCheckPending) {
    battle_checkStrongholds();
  }
  DrawBusy = 0;
}


/* 2e25:0ad1 */

void draw_resetTextCycle(void)
{
  draw_flushCrossBlit();
  resetTextBlitCycle();
}


/* 2e25:0adf */

/* Read a key and handle the global ones (sound / music toggles and, with GDebug, the debug
   keys).  Returns the key. */
uint16_t gameProcessKey(void)
{
  char msg[80];
  uint16_t key;

  key = biosReadKey();
  if (key == KEY_CTRL_M) {                  /* Ctrl-M: music */
    if (AudioAssetsReady2) {
      stop_audio();
    }
    AudioAssetsReady2 = !AudioAssetsReady2;
  } else if (key == KEY_CTRL_S) {           /* Ctrl-S: sound */
    if (AudioAssetsReady1) {
      stop_audio();
    }
    AudioAssetsReady1 = !AudioAssetsReady1;
  } else if (GDebug) {
    if (key == KEY_ALT_Q) {                /* Alt-Q */
      waves_ditherUnitCells(GViewMapX, GViewMapY);
    } else if (key == KEY_ALT_R && VideoFlag_2410_0167 == 0) {    /* Alt-R */
      VideoFlag_2410_0167 = 1;
      miceBlitRect(&BlitRects[1]);
      palette_showBackdropScreen(0, "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW", "Archduchess", 0);
      miceRestoreArea(&BlitRects[1]);
      VideoFlag_2410_0167 = 0;
    } else if (key == KEY_ALT_Y) {         /* Alt-Y */
      fight_debugStoneAgent();
    } else if (key == KEY_ALT_P && VideoFlag_2410_0167 == 0) {    /* Alt-P */
      VideoFlag_2410_0167 = 1;
      miceBlitRect(&BlitRects[1]);
      season_textHalflingCastle(randBelow(2));
      miceRestoreArea(&BlitRects[1]);
      VideoFlag_2410_0167 = 0;
    } else if (key == KEY_ALT_S) {         /* Alt-S */
      GTimeHi = 1;
    } else if (key == KEY_ALT_D) {         /* Alt-D */
      DebugVerbose = !DebugVerbose;
    } else if (key == KEY_ALT_F) {         /* Alt-F */
      fight_debugCycleBuilding(10);
    } else if (key == KEY_ALT_G) {         /* Alt-G */
      destroyLatchSide0 = 1;
    } else if (key == KEY_ALT_H) {         /* Alt-H */
      say(stsprintf(msg, "The seed is %lx.", GSeed));
    } else if (key == KEY_ALT_J) {         /* Alt-J */
      constrct_spawnUnits();
    } else if (key == KEY_ALT_K) {         /* Alt-K */
      destroyLatchSide1 = 1;
    } else if (key == KEY_ALT_L) {         /* Alt-L */
      GCharLevelsInc++;
      say(stsprintf(msg, "Increase by %d levels.  Click on character for higher levels.",
                    GCharLevelsInc));
    } else if (key == KEY_ALT_Z) {         /* Alt-Z */
      fight_debugDefeatEnemies();
    } else if (key == KEY_ALT_C) {         /* Alt-C */
      dbgCycleEntityKind();
    } else if (key == KEY_ALT_B) {         /* Alt-B */
      fight_debugCycleBuilding(1);
    } else if (key == KEY_ALT_M) {         /* Alt-M */
      stshDumpCacheLists();
    }
  }
  return key;
}


/* 2e25:0d35 */

/* Run the main loop until there is input.  Returns the last key pressed, 0xFFFF for a mouse
   click or move (MouseMoved tells which), or 0 when the game ended meanwhile. */
uint16_t draw_waitForInput(void)
{
  uint32_t lastTick;
  int16_t startY;
  unsigned char released;
  uint16_t startX;
  uint16_t key;

  lastTick = 0xFFFFFFFFUL;
  miceBlitRect(&BlitRects[1]);
  released = 0;
  startX = MouseX;
  startY = MouseY;
  MouseMoved = 0;
  for (;;) {
    if (BIOS_TICKS != lastTick) {
      lastTick = BIOS_TICKS;
      draw_redrawAll();
      if (GGameInProgress) {
        miceRestoreArea(&BlitRects[1]);
        draw_resetTextCycle();
        return 0;
      }
    }
    if (biosKeyAvail()) {
      SET_GAME_STATE(0x3B);
      miceRestoreArea(&BlitRects[1]);
      draw_resetTextCycle();
      key = gameProcessKey();
      while (biosKeyAvail()) {
        key = gameProcessKey();
      }
      SET_GAME_STATE(0x35);
      return key;
    }
    if (init2_pollMouse(&MouseX, &MouseY) == 0) {
      released = 1;
      continue;
    }
    if (released || startX != MouseX || startY != MouseY) {
      if (!released) {
        MouseMoved = 1;
      }
      miceRestoreArea(&BlitRects[1]);
      MouseBkgPixel = *(unsigned char far *)MK_FP(VGA_SEG, MouseY * SCREEN_W + MouseX);
      draw_resetTextCycle();
      SET_GAME_STATE(0x36);
      return 0xFFFF;
    }
  }
}


/* 2e25:0efd */

/* Draw menu row `slot` into the TextBlitDstSeg buffer: the row's little triangle with its
   order cursor, and the row's bar. */
void draw_menuRowPanel(int16_t slot)
{
  int16_t y;
  int16_t x;
  int16_t tipX;
  int16_t tipY;

  if (MenuItemEnabled[slot] == MENU_DISABLED) {
    return;
  }
  x = 0x126;
  y = MenuRowY[slot];
  blitLoadRleGfx(CUT(panel01Cut1Ofs), MK_FP(TextBlitDstSeg, y * SCREEN_W + 0x124));
  tipX = draw_slotCursorX(slot) + 2;
  tipY = draw_slotCursorY(slot);
  driver_fillTriangle(x + 8, y, tipX, tipY, x, y + 8, SpecialColors[0], TextBlitDstSeg);
  driver_fillTriangle(x + 8, y, tipX, tipY, x + 16, y + 8, SpecialColors[1], TextBlitDstSeg);
  driver_fillTriangle(tipX, tipY, x, y + 8, x + 16, y + 8, SpecialColors[2], TextBlitDstSeg);
  driver_drawLine(x + 8, y, tipX, tipY, SpecialColors[3], TextBlitDstSeg);
  driver_drawLine(tipX, tipY, x + 16, y + 8, SpecialColors[4], TextBlitDstSeg);
  driver_drawLine(x, y + 8, tipX, tipY, SpecialColors[5], TextBlitDstSeg);
  driver_fillRect(tipX, tipY, tipX, tipY, 0x6C, TextBlitDstSeg);
  draw_menuRowBar(GMenuItem, TextBlitDstSeg);
}


/* 2e25:10c7 */

/* Move the order cursor of the selected row to (x, y) inside the big order triangle (apex
   (0x10F,0x3B), base (0xF3,0x57)-(0x12B,0x57)); a point outside the triangle keeps the old
   cursor.  Then redraw the triangle and the row. */
void draw_menuCursor(int16_t x, int16_t y)
{
  if (x < 0) {
    x = 0;
  }
  if (y < 0) {
    y = 0;
  }
  if (x > 0x38) {
    x = 0x38;
  }
  if (y > 0x1C) {
    y = 0x1C;
  }
  if (x > 0x1C && x - 0x1C > y) {
    x = CurSquareRec.cursorX[GMenuItem];
    y = CurSquareRec.cursorY[GMenuItem];
  } else if (x < 0x1C && 0x1C - x > y) {
    x = CurSquareRec.cursorX[GMenuItem];
    y = CurSquareRec.cursorY[GMenuItem];
  }
  CurSquareRec.cursorX[GMenuItem] = x;
  CurSquareRec.cursorY[GMenuItem] = y;
  driver_fillTriangle(0x10F, 0x3B, x + 0xF3, y + 0x3B, 0xF3, 0x57, SpecialColors[0], TextBlitDstSeg);
  driver_fillTriangle(0x10F, 0x3B, x + 0xF3, y + 0x3B, 0x12B, 0x57, SpecialColors[1], TextBlitDstSeg);
  driver_fillTriangle(x + 0xF3, y + 0x3B, 0xF3, 0x57, 0x12B, 0x57, SpecialColors[2], TextBlitDstSeg);
  driver_drawLine(0x10F, 0x3B, x + 0xF3, y + 0x3B, SpecialColors[3], TextBlitDstSeg);
  driver_drawLine(x + 0xF3, y + 0x3B, 0x12B, 0x57, SpecialColors[4], TextBlitDstSeg);
  driver_drawLine(x + 0xF3, y + 0x3B, 0xF3, 0x57, SpecialColors[5], TextBlitDstSeg);
  driver_fillRect(x + 0xF3, y + 0x3B, x + 0xF3, y + 0x3B, 0x6C, TextBlitDstSeg);
  draw_menuRowPanel(GMenuItem);
}


/* 2e25:130a */

/* Redraw the toolbar panel (0xE6,0x39)-(0x13A,0x71) off screen and copy it to the screen:
   the movement compass, or the Recruit / Train / Build triangle of the selected party. */
void draw_toolbarLabels(void)
{
  void far *pool;
  char name[44];

  if (GameRunning) {
    return;
  }
  pool = stshAlloc(0xFA0F);
  TextBlitDstSeg = FP_SEG(alignToSeg(pool));
  blitLoadRleGfx(CUT(nwpanel1Cut1Ofs), MK_FP(TextBlitDstSeg, SCREEN_OFS(0xE6, 0x39)));
  if (GMenuItem == MENU_MOVEMENT) {
    blitLoadRleGfx(CUT_TABLE(LbmBigcomp50x42)[bigcompFrame],
                   MK_FP(TextBlitDstSeg, SCREEN_OFS(0xF5, 0x3A)));
    TextBlitX = 0xEA;
    TextBlitY = 0x62;
    blitText("Movement", FONT(Font03), 0x13F, 0x0E);
  } else if (GMenuItem <= 4 && MenuItemEnabled[GMenuItem] != MENU_DISABLED) {
    blitLoadRleGfx(CUT(trianglsCut1Ofs), MK_FP(TextBlitDstSeg, SCREEN_OFS(0xEA, 0x39)));
    TextBlitX = 0xE6;
    TextBlitY = 0x3E;
    blitText("Recruit", FONT(Font02), 0x13F, 0x0E);
    TextBlitX = 0x11E;
    TextBlitY = 0x3E;
    blitText("Train", FONT(Font02), 0x13F, 0x0E);
    TextBlitX = 0x104;
    TextBlitY = 0x5B;
    blitText("Build", FONT(Font02), 0x13F, 0x0E);
    TextBlitX = 0xEA;
    TextBlitY = 0x62;
    blitText(land_fitText(name, (char far *)GLeaderSheets[MenuItemEnabled[GMenuItem]],
                            FONT(Font03), 0x54, 3),
             FONT(Font03), 0x13F, 0x0E);
    draw_menuCursor(CurSquareRec.cursorX[GMenuItem], CurSquareRec.cursorY[GMenuItem]);
    draw_updateRowBar(CurSquareRec.count[GMenuItem], TextBlitDstSeg);
  }
  blitRaw(0xE6, 0x39, 0x13A, 0x71, TextBlitDstSeg, VGA_SEG);
  TextBlitDstSeg = VGA_SEG;
  stshFree(pool);
}


/* 2e25:15d6 */

/* True when the current party may act on the map spot under the cursor: always for the
   player's own slot (and with DebugVerbose), and otherwise when one of the three map cells
   left of (GViewMapX, GViewMapY) carries flag 8. */
unsigned char draw_textArena(void)
{
  int16_t i;

  if (DebugVerbose) {
    return 1;
  }
  if (!CurPartySlot) {
    return 1;
  }
  if (CurPartySlot == 1 && PartyCount) {
    return 1;
  }
  for (i = 0; i < 3; i++) {
    if (GMapFlags[GViewMapY][GViewMapX + i - 2] & 8) {
      return 1;
    }
  }
  return 0;
}


/* 2e25:1662 */

/* Free the saved screen strips, the upper text buffer and the cross marker capture. */
void draw_freeRingBuffers(void)
{
  if (CUT(audioSaveCut1Ofs) != 0) {
    stshFree(CUT(audioSaveCut1Ofs));
  }
  CUT(audioSaveCut1Ofs) = 0;
  if (CUT(audioSaveCut2Ofs) != 0) {
    stshFree(CUT(audioSaveCut2Ofs));
  }
  CUT(audioSaveCut2Ofs) = 0;
  if (upperTextOfs != 0) {
    stshFree(upperTextOfs);
  }
  upperTextOfs = 0;
  clean_ring_buffer();
  if (CROSS_PTR != 0) {
    stshFree(CROSS_PTR);
  }
  CROSS_PTR = 0;
  clearMiceProcessed();
}


/* 2e25:1759 */

/* True for the palette colours of the clickable parts of the compass and toolbar art (the
   click is matched against the screen pixel under the mouse). */
char draw_isHotPixel(unsigned char colour)
{
  switch (colour) {
  case 0x09:
  case 0x0E:
  case 0x1C:
  case 0x1E:
  case 0x1F:
  case 0x20:
  case 0x37:
  case 0x38:
  case 0x39:
  case 0x44:
  case 0x45:
  case 0x55:
    return 1;
  }
  return 0;
}


/* 2e25:17b3 */

/* Dispatch a mouse click on the main screen by the region it hit. */
void draw_pauseMenu(void)
{
  int16_t dir;
  int16_t row;
  int16_t dy;
  int16_t dx;
  int16_t rem;

  SET_GAME_STATE(0x36);

  /* the map view */
  if (MouseX >= 0x0C && MouseX <= 0xDE && MouseY >= 7 && MouseY <= 0x96 && MouseMoved == 0) {
    if (GOngoingBattle) {
      minimap_setGridOriginWindow((uint16_t)(MouseX - 0x0C) >> 1, MouseY - 7, 0);
    } else if (!stats_selectAgentAt(MouseX - 0x0C, MouseY - 7)) {
      land_showLandInfo(MouseX - 0x0C, MouseY - 7);
    }
    return;
  }
  /* the overview map's scroll bar, or the overview map during a battle out of sight */
  if (MouseMoved == 0 &&
      ((MouseX >= 0xDF && MouseX <= 0xED && MouseY >= 8 && MouseY <= 0x32) ||
       (GOngoingBattle && MouseX >= 0xEF && MouseX <= 0x134 && MouseY >= 7 && MouseY <= 0x36 &&
        draw_textArena()))) {
    fight_toggleBattleMode();
    return;
  }
  /* the overview map */
  if (MouseMoved == 0 && MouseX >= 0xEF && MouseX <= 0x134 && MouseY >= 7 && MouseY <= 0x36 &&
      (!GOngoingBattle || !draw_textArena())) {
    minimap_setGridOrigin((uint16_t)(MouseX - 0xEF) >> 1, MouseY - 7, 0);
    return;
  }
  /* the main menu button */
  if (MouseX >= 9 && MouseX <= 0x18 && MouseY >= 0xB5 && MouseY <= 0xC4 && MouseMoved == 0) {
    attact_refreshAgentState();
    uiMainMenu();
    return;
  }
  /* the halfling castle button */
  if (trianglesShown && MouseX >= 0x0A && MouseX <= 0x16 && MouseY >= 0x9E && MouseY <= 0xAA &&
      MouseMoved == 0) {
    manage_leaderMenu();
    return;
  }
  /* a compass arrow */
  if (GMenuItem == MENU_MOVEMENT && MouseX >= 0xF5 && MouseY >= 0x3A && MouseX <= 0x127 &&
      MouseY <= 0x64 && draw_isHotPixel(MouseBkgPixel)) {
    dir = 0;
    MenuMode = 1;
    dx = MouseX - 0xF5;
    dy = MouseY - 0x3A;
    if (dy + 4 >= dx) {
      dir += 2;
    }
    if (0x2A - dy + 4 < dx) {
      if (dir == 0) {
        dir = 1;
      }
    } else if (dir == 2) {
      dir = 3;
    }
    fight_scrollBackdrop(dir, 0);
    draw_textTalkwin9Lbm();
    return;
  }
  /* the order triangle */
  if (GMenuItem <= 4 && MouseX >= 0xF3 && MouseX <= 0x12B && MouseY <= 0x57 && MouseY >= 0x3B &&
      ((MouseX <= 0x10F && (uint16_t)(MouseY - 0x3B) >= (uint16_t)(0x10F - MouseX)) ||
       (MouseX > 0x10F && (uint16_t)(MouseY - 0x3B) >= (uint16_t)(MouseX - 0xF3 - 0x1C)))) {
    draw_menuCursor(MouseX - 0xF3, MouseY - 0x3B);
    MenuMode = 1;
    draw_textTalkwin9Lbm();
    fight_unitStatusText(GMenuItem);
    return;
  }
  /* the unit count slider */
  if (MouseX >= 0xEA && MouseX <= 0x13A && MouseY >= 0x6D && MouseY <= 0x6F && GMenuItem <= 4) {
    draw_updateRowBar(attact_scaleToPartyUnits(MouseX - 0xEA, GMenuItem), VGA_SEG);
    if (MenuMode == 2) {
      attact_updateAttractEntry(GMenuItem, 0);
    } else {
      attact_updateAttractEntry(GMenuItem, 1);
    }
    MenuMode = 2;
    draw_textTalkwin9Lbm();
    return;
  }
  /* the triangle or the bar of a menu row */
  if (MouseX >= 0x124 && MouseX <= 0x138 && MouseY >= 0x86 && MouseY <= 0xC7) {
    rem = (uint16_t)(MouseY - 0x86) % 13;
    if (rem <= 8 &&
        ((MouseX <= 0x12E && (uint16_t)(0x12E - MouseX) <= rem) ||
         (MouseX > 0x12E && (uint16_t)(MouseX - 10 - 0x124) <= rem))) {
      row = (uint16_t)(MouseY - 0x86) / 13;
      if (row <= 4 && MenuItemEnabled[row] != MENU_DISABLED) {
        if (GMenuItem == row) {
          if (GOngoingBattle) {
            unit_defineRegionCommand(row);
            return;
          }
          MenuMode = 1;
          draw_toolbarLabels();
          draw_textTalkwin9Lbm();
          fight_unitStatusText(GMenuItem);
          return;
        }
        GMenuItem = row;
        MenuMode = 1;
        draw_toolbarLabels();
        fight_unitStatusText(GMenuItem);
        draw_textTalkwin9Lbm();
        return;
      }
    }
    if (rem == 11) {
      row = (uint16_t)(MouseY - 0x86) / 13;
      if (MenuItemEnabled[row] == MENU_DISABLED) {
        return;
      }
      GMenuItem = row;
      MenuMode = 2;
      draw_toolbarLabels();
      draw_textTalkwin9Lbm();
      attact_updateAttractEntry(GMenuItem, 1);
      return;
    }
  }
  /* the name of a menu row */
  if (MouseX >= 0xEA && MouseX < 0x124 && MouseY >= 0x86 && MouseY <= 0xC7) {
    rem = (uint16_t)(MouseY - 0x86) % 13;
    row = (uint16_t)(MouseY - 0x86) / 13;
    if (rem <= 8 && row <= 4 && MenuItemEnabled[row] != MENU_DISABLED) {
      manage_showSettlementScreen(MenuItemEnabled[row]);
      return;
    }
  }
  /* the compass button */
  if (MouseX >= 0x125 && MouseX <= 0x137 && MouseY >= 0x72 && MouseY <= 0x82 && MouseMoved == 0 &&
      draw_isHotPixel(MouseBkgPixel)) {
    GMenuItem = MENU_MOVEMENT;
    MenuMode = 1;
    draw_toolbarLabels();
    draw_textTalkwin9Lbm();
    return;
  }
  /* the pause button */
  if (MouseMoved == 0 && MouseX >= 0xEB && MouseX <= 0x114 && MouseY >= 0x74 && MouseY <= 0x7F) {
    toggle_pause();
    draw_toolbarLabels();
  }
}


/* 2e25:1d7c */

/* Poll for a yes/no answer: 1 for the left button or Enter, 2 for the right button or Esc,
   0 for nothing yet (the ambient sound is kept going meanwhile). */
char draw_pollConfirm(void)
{
  unsigned char buttons;
  uint16_t key;

  buttons = miceButtonsStates();
  if (buttons & 1) {
    return 1;
  }
  if (buttons & 2) {
    return 2;
  }
  if (biosKeyAvail()) {
    key = gameProcessKey();
    if (key == KEY_ESC) {
      return 2;
    }
    if (key == KEY_ENTER) {
      return 1;
    }
  }
  audio_scheduleAmbient();
  return 0;
}
