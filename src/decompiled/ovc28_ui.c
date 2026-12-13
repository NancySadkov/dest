/*
 * ovc28_ui.c - recovered from STRONG.EXE
 * memory block: OVC28_ui.c
 * range: 6018:0000 - 6018:177f
 * functions: 16
 */
#include "recovered.h"


/* 6018:0000 */
void __cdecl16far ovc28_waitTicks(int ticks)

{
  int tickLeft;             /* the ticks remaining, decremented */
  
  do {
    tickLeft = ticks + -1;
    if (ticks == 0) {
      return;
    }
    do {
      ticks = tickLeft;
      if (*(int far *)((uint8_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs) +  2) != *(int far *)((uint8_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs) +  2)) break;
    } while (*(int far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs)   /* hand fix: the offset half is the address, not the far_t struct */ == *(int far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs)   /* hand fix: the offset half is the address, not the far_t struct */);
  } while( true );
}


/* 6018:0048 */

/* [R4] calls ovr_blitLoadRleGfx */

void __cdecl16far ovc28_redrawPanel(void)

{
  far_t gfx;
  
  if (ScreenMode == '\0') {
    ovc18_blitPanelIfNotRunning();
    gfx.seg = FontHandle.seg;
    gfx.ofs = FontHandle.ofs;
    blitLoadRleGfx(gfx,far_from_u32((uint32_t)(0xa000c31d)),0);
  }
  return;
}



/* 6018:007e */

void __cdecl16far update_pause_button(void)

{
  bool alignRes;            /* ovr_ovc15_cellWindowFlagged's verdict */
  far_t gfx;
  far_t gfx_00;
  
  TextBlitDstSeg = 0xa000;
  if ((GPaused != '\0') && ((alignRes = ovc15_cellWindowFlagged(), !alignRes || (GOngoingBattle != '\0')))
     ) {
    gfx_00.seg = butt01Cut2Seg;
    gfx_00.ofs = butt01Cut2Ofs;
    blitGfxRect(gfx_00,235,116,(brect_t *)(BlitRects + 1),0x10,true,0,0,0,0,0,0);
    TextBlitY = 0x76;
    TextBlitX = 0xf1;
    blitLabel((char *)"Resume",(uint8_t *)CONCAT22(FontMain.ofs,(char *)0x26510),
                  FontMain.seg,0x3f,0xe0);
    return;
  }
  gfx.seg = butt01Cut1Seg;
  gfx.ofs = butt01Cut1Ofs;
  blitGfxRect(gfx,235,116,(brect_t *)(BlitRects + 1),0x10,true,0,0,0,0,0,0);
  TextBlitY = 0x76;
  TextBlitX = 0xf0;
  blitLabel((char *)"Pause",(uint8_t *)CONCAT22(Font01.ofs,(char *)0x26510),Font01.seg
                ,0x3f,0xe0);
  return;
}



/* 6018:0176 */

/* Blits the button1Cut3 toolbar button at (223,8) and updates the daily-time counter. */

void __cdecl16far ovc28_blitButton(void)

{
  far_t gfx;
  
  gfx.seg = button1Cut3Seg;
  gfx.ofs = button1Cut3Ofs;
  blitGfxRect(gfx,223,8,(brect_t *)(BlitRects + 1),0x10,true,0,0,0,0,0,0);
  ovc28_waitTicks(3);
  ovc28_drawButtons();
  return;
}



/* 6018:01af */

/* [R4] calls ovr_blitGfxRect */

void __cdecl16far ovc28_drawButtons(void)

{
  bool arenaRes;            /* ovr_draw_textArena's verdict */
  far_t gfx;
  far_t gfx_00;
  far_t gfx_01;
  
  arenaRes = draw_textArena();
  if ((arenaRes) && (GameRunning == false)) {
    if (GOngoingBattle == '\0') {
      gfx_00.seg = button1Cut1Seg;
      gfx_00.ofs = button1Cut1Ofs;
      blitGfxRect(gfx_00,223,8,(brect_t *)(BlitRects + 1),0x10,true,0,0,0,0,0,0);
    }
    else {
      gfx_01.seg = button1Cut2Seg;
      gfx_01.ofs = button1Cut2Ofs;
      blitGfxRect(gfx_01,223,8,(brect_t *)(BlitRects + 1),0x10,true,0,0,0,0,0,0);
    }
  }
  else {
    gfx.seg = button1Cut3Seg;
    gfx.ofs = button1Cut3Ofs;
    blitGfxRect(gfx,223,8,(brect_t *)(BlitRects + 1),0x10,true,0,0,0,0,0,0);
  }
  return;
}



/* 6018:0251 */

/* [R2] string "halfling castle" */

void __cdecl16far ovc28_textHalflingCastle(void)

{
  uint32_t sheetWord;
  far_t gfx;
  far_t gfx_00;
  far_t gfx_01;
  uint16_t *itemPtr;
  int titleLen;
  char *titleText;
  byte *labelPtr;
  int itemIdx;
  uint16_t fontOfs;
  uint16_t fontSeg;
  uint8_t term;
  static char msg[64];   /* DGROUP-backed formatting buffer */
  static char text[64];   /* DGROUP-backed formatting buffer */
  char initial;
  byte cls;
  
  ovc18_blitPanelIfNotRunning();
  gfx.seg = fullScreenGfxSeg;
  gfx.ofs = fullScreenGfxOfs;
  blitGfx10(gfx,0,0,(brect_t *)0x5ce5,true,0,0);
  if (GameRunning == false) {
    gfx_00.seg = panel01Cut2Seg;
    gfx_00.ofs = panel01Cut2Ofs;
    blitLoadRleGfx(gfx_00,far_from_u32((uint32_t)(0xa0008fa4)),0);
    gfx_01.seg = trianglsCut5Seg;
    gfx_01.ofs = trianglsCut5Ofs;
    blitLoadRleGfx(gfx_01,far_from_u32((uint32_t)(0xa000e249)),0);
    for (itemIdx = 0; itemIdx < 5; itemIdx = itemIdx + 1) {
      if (((uint8_t *)MenuItemEnabled)[itemIdx] != 0xff) {
        TextBlitX = 0xea;
        TextBlitY = itemIdx * 0xd + 0x87;
        sheetWord = *(uint32_t *)((uint)((uint8_t *)MenuItemEnabled)[itemIdx] << 2);
        cls = *(byte *)((int)sheetWord + 0x2f);
        if (cls == 0xff) {
          initial = 'F';
        }
        else {
          initial = *(char *)*(uint32_t *)((uint)cls * 4 + 0xeb);
        }
        term = 0x3f;
        itemPtr = (uint16_t *)((uint)((uint8_t *)MenuItemEnabled)[itemIdx] * 4);
        labelPtr = (byte *)((char *)0x2627a);
        fontOfs = Font03.ofs;
        fontSeg = Font03.seg;
        titleLen = ovc45_compute9(text,(char *)CONCAT22(*itemPtr,_SS),
                                   (char *)CONCAT22(Font03.ofs,(char *)itemPtr[1]),Font03.seg,'*',
                                   0x2a,3,(int)initial);
        titleText = stsprintf(msg,(char *)CONCAT22(0x5cff,_SS),
                                (char *)CONCAT13((char)((uint)titleLen >> 8),
                                                 CONCAT12((char)titleLen,0x2410)),(char)titleLen,labelPtr);
        blitText(titleText,(byte *)CONCAT22(fontOfs,labelPtr),fontSeg,term);
      }
    }
    update_pause_button();
    ovc28_drawButtons();
  }
  return;
}



/* 6018:03d3 */

void __cdecl16far toggle_pause(void)

{
  bool alignRes;            /* ovr_ovc15_cellWindowFlagged's verdict */
  
  alignRes = ovc15_cellWindowFlagged();
  if ((alignRes) && (GOngoingBattle == '\0')) {
    drawTextAt((char *)(char *)(dgroupStrings_5CF2 + 0x13),0x2410,0xa000);
    GPaused = '\0';
  }
  else {
    GPaused = '\x01' - (GPaused != '\0');
    if (GPaused == '\0') {
      drawTextAt((char *)(char *)(dgroupStrings_5CF2 + 0x90),0x2410,0xa000);
    }
    else {
      drawTextAt((char *)
                     "Pause. Select \'Resume\' to enable game events. Press SPACE for a single game event."
                     ,0x2410,0xa000);
    }
    update_pause_button();
  }
  return;
}



/* 6018:0456 */
void __cdecl16far ovc28_drawMenuList(far_t entries,int count)

{
  /* Re-derived: paints the full-screen backdrop, then lays out up to `count` entries of a
     4-byte-stride far-pointer list at x=0xeb, 0xe apart per row.  Each non-null entry gets the
     button graphic blitted at that cell and is drawn as a label: a leading 0x25 in letter type 2,
     a leading 0x40 and anything else in the normal type. */
  far_t screenGfx;
  far_t gfx;
  far_t dst;
  char *labelText;
  uint8_t *entryOfs;
  uint16_t entrySeg;
  int entryIdx;
  int y;
  uint16_t fontSeg;
  uint8_t textAttr;
  far_t entriesFar;
  static char textBuf[64];   /* DGROUP-backed formatting buffer */
  int x;
  uint8_t *entryText;

  screenGfx.seg = fullScreenGfxSeg;
  screenGfx.ofs = fullScreenGfxOfs;
  blitGfx10(screenGfx,0,0,(brect_t *)0x5ce5,true,0,0);
  x = 0xeb;
  y = 0x3c;
  for (entryIdx = 0; entryIdx < count; entryIdx = entryIdx + 1) {
    entriesFar = entries;
    entryIdx = entryIdx;
    if ((*(int *)(entriesFar.ofs + entryIdx * 4) != 0) ||
        (*(int *)(entriesFar.ofs + entryIdx * 4 + 2) != 0)) {
      dst.seg = 0xa000;
      dst.ofs = x + y * 0x140;
      gfx.seg = butt01Cut5Seg;
      gfx.ofs = butt01Cut5Ofs;
      blitLoadRleGfx(gfx,dst,0);
      TextBlitDstSeg = 0xa000;
      TextBlitX = x + 6;
      TextBlitY = y + 2;
      entrySeg = *(uint16_t *)(entriesFar.ofs + entryIdx * 4 + 2);
      entryOfs = (uint8_t *)*(uint16_t *)(entriesFar.ofs + entryIdx * 4);
      entryText = (uint8_t *)CONCAT22(entrySeg,entryOfs);
      if (*entryText == 0x25) {
        BlitLetterType = 2;
        textAttr = 0x3f;
        labelText = (char *)ovc45_compute9(textBuf,
                                               (char *)CONCAT22(entryOfs + 1,_SS),
                                               (char *)CONCAT22(FontMain.ofs,entrySeg),
                                               FontMain.seg,'E',3);
        blitLabel(labelText,(uint8_t *)CONCAT22(FontMain.ofs,entryOfs),FontMain.seg,textAttr);
        BlitLetterType = 0;
      }
      else if (*entryText == 0x40) {
        textAttr = 0x3f;
        labelText = (char *)ovc45_compute9(textBuf,
                                               (char *)CONCAT22(entryOfs + 1,_SS),
                                               (char *)CONCAT22(FontMain.ofs,entrySeg),
                                               FontMain.seg,'E',3);
        blitLabel(labelText,(uint8_t *)CONCAT22(FontMain.ofs,entryOfs),FontMain.seg,textAttr);
      }
      else {
        textAttr = 0x3f;
        fontSeg = FontMain.seg;
        labelText = (char *)ovc45_compute9(
                        textBuf,
                        (char *)CONCAT22(*(uint16_t *)(entriesFar.ofs + entryIdx * 4),_SS),
                        (char *)CONCAT22(FontMain.ofs,
                                         (char *)*(uint16_t *)(entriesFar.ofs + entryIdx * 4 + 2)),
                        FontMain.seg,'E',3);
        blitLabel(labelText,(uint8_t *)CONCAT22(FontMain.ofs,entryOfs),fontSeg,textAttr);
      }
    }
    y = y + 0xe;
  }
  if (goldPartyIndex != 0xff) {
    ovc28_drawGold(goldPartyIndex);
  }
  return;
}


/* 6018:0634 */

/* Draws the "Gold" label and the party's gold amount. */

void __cdecl16far ovc28_drawGold(byte partyIndex)

{
  /* Re-derived: the party's gold panel.  "Gold" and its amount are centred at y 0x9c / 0xa7;
     when ovc45_scaleTenth(party) returns non-zero (the original tests dx:ax, i.e. the whole
     32-bit result) the "Fund" heading and amount are added at y 0xb2 / 0xbd.  The export reused
     one int local for the sheet offset and the gold result, and one uint for three different
     x positions; each now has its own name. */
  uint width;
  char *text;
  byte *textXPtr;
  static byte numText[80];
  uint goldResult;
  uint16_t goldSeg;
  int sheetOfs;
  uint16_t fundX;
  uint32_t blitArgs;
  uint16_t blitColor;

  width = font_textWidth((char *)"Gold",(char *)CONCAT22(Font03.ofs,(char *)0x26510),
                             Font03.seg,0,0);
  TextBlitX = 0x10e - (width >> 1);
  TextBlitY = 0x9c;
  blitText((char *)"Gold",(byte *)CONCAT22(Font03.ofs,(char *)0x26510),Font03.seg,0x3f
               ,0xed);
  goldSeg = (uint16_t)((ulong)(uint32_t)GLeaderSheets[partyIndex] >> 0x10);
  sheetOfs = (int)(uint32_t)GLeaderSheets[partyIndex];
  litoa10((char *)&numText,(long)CONCAT22(*(uint16_t *)(sheetOfs + 0x56),_SS),
              *(uint16_t *)(sheetOfs + 0x58),0);
  width = font_textWidth((char *)&numText,(char *)CONCAT22(Font03.ofs,_SS),Font03.seg,0,0);
  fundX = 0x10e - (width >> 1);
  TextBlitY = 0xa7;
  TextBlitX = fundX;
  blitText((char *)&numText,(byte *)CONCAT22(Font03.ofs,_SS),Font03.seg,0x3f,0xed);
  goldResult = ovc45_scaleTenth(partyIndex,0,0);
  if (goldResult != 0 || fundX != 0) {
    width = font_textWidth((char *)"Fund",(char *)CONCAT22(Font03.ofs,(char *)0x26510),
                               Font03.seg,0,0);
    fundX = 0x10e - (width >> 1);
    TextBlitY = 0xb2;
    TextBlitX = fundX;
    blitText((char *)"Fund",(byte *)CONCAT22(Font03.ofs,(char *)0x26510),Font03.seg,
                 0x3f,0xed);
    goldSeg = ovc45_scaleTenth(partyIndex,0,0);
    litoa10((char *)&numText,(long)CONCAT22(goldSeg,_SS),fundX,0);
    width = font_textWidth((char *)&numText,(char *)CONCAT22(Font03.ofs,_SS),Font03.seg,0,0);
    textXPtr = (byte *)(0x10e - (width >> 1));
    TextBlitY = 0xbd;
    blitColor = 0xed;
    blitArgs = CONCAT22(0x13f,Font03.seg);
    TextBlitX = (uint16_t)textXPtr;
    goldSeg = Font03.ofs;
    goldResult = ovc45_scaleTenth(partyIndex,0,0);
    text = litoa10((char *)&numText,(long)CONCAT22(goldResult,_SS),textXPtr,0);
    blitText(text,(byte *)CONCAT22(goldSeg,textXPtr),(uint16_t)blitArgs,
                 (uint8_t)((ulong)blitArgs >> 0x10),blitColor);
  }
  return;
}



/* 6018:0813 */

/* Draws a butt01Cut6 button at (x,y) and its label. */

void __cdecl16far ovc28_drawButton(int x,int y,char *label)

{
  far_t gfx;
  far_t gfx_00;
  char *labelText;
  byte *blitOfs;
  uint16_t fontOfs;
  uint16_t fontSeg;
  uint8_t color;
  far_t dst;
  far_t dst_00;
  static char text[64];   /* DGROUP-backed formatting buffer */
  
  dst.seg = 0xa000;
  dst.ofs = x + y * 0x140;
  gfx.seg = butt01Cut6Seg;
  gfx.ofs = butt01Cut6Ofs;
  blitLoadRleGfx(gfx,dst,0);
  TextBlitX = x + 6;
  TextBlitY = y + 2;
  blitOfs = (byte *)((char *)0x26510);
  if (*label == '%') {
    BlitLetterType = 2;
    color = 0x3f;
    fontOfs = Font01.ofs;
    fontSeg = Font01.seg;
    labelText = (char *)ovc45_compute9(text,(char *)CONCAT22((char *)label + 1,_SS),
                                        (char *)CONCAT22(Font01.ofs,(*(uint16_t *)((uint8_t *)&(label) + 2))),Font01.seg,'E',3);
    blitLabel(labelText,(byte *)CONCAT22(fontOfs,blitOfs),fontSeg,color);
    BlitLetterType = 0;
  }
  else if (*label == '@') {
    color = 0x3f;
    fontOfs = Font01.ofs;
    fontSeg = Font01.seg;
    labelText = (char *)ovc45_compute9(text,(char *)CONCAT22((char *)label + 1,_SS),
                                        (char *)CONCAT22(Font01.ofs,(*(uint16_t *)((uint8_t *)&(label) + 2))),Font01.seg,'E',3);
    blitLabel(labelText,(byte *)CONCAT22(fontOfs,blitOfs),fontSeg,color);
  }
  else {
    color = 0x3f;
    fontOfs = Font01.ofs;
    fontSeg = Font01.seg;
    labelText = (char *)ovc45_compute9(text,(char *)CONCAT22((char *)label,_SS),
                                        (char *)CONCAT22(FontMain.ofs,(*(uint16_t *)((uint8_t *)&(label) + 2))),FontMain.seg,'E',
                                        3);
    blitText(labelText,(byte *)CONCAT22(fontOfs,blitOfs),fontSeg,color);
  }
  ovc28_waitTicks(3);
  dst_00.seg = 0xa000;
  dst_00.ofs = x + y * 0x140;
  gfx_00.seg = butt01Cut5Seg;
  gfx_00.ofs = butt01Cut5Ofs;
  blitLoadRleGfx(gfx_00,dst_00,0);
  TextBlitX = x + 6;
  TextBlitY = y + 2;
  blitOfs = (byte *)((char *)0x26510);
  if (*label == '%') {
    BlitLetterType = 2;
    color = 0x3f;
    fontOfs = FontMain.ofs;
    fontSeg = FontMain.seg;
    labelText = (char *)ovc45_compute9(text,(char *)CONCAT22((char *)label + 1,_SS),
                                        (char *)CONCAT22(FontMain.ofs,(*(uint16_t *)((uint8_t *)&(label) + 2))),FontMain.seg,'E',
                                        3);
    blitLabel(labelText,(byte *)CONCAT22(fontOfs,blitOfs),fontSeg,color);
    BlitLetterType = 0;
  }
  else if (*label == '@') {
    color = 0x3f;
    fontOfs = FontMain.ofs;
    fontSeg = FontMain.seg;
    labelText = (char *)ovc45_compute9(text,(char *)CONCAT22((char *)label + 1,_SS),
                                        (char *)CONCAT22(FontMain.ofs,(*(uint16_t *)((uint8_t *)&(label) + 2))),FontMain.seg,'E',
                                        3);
    blitLabel(labelText,(byte *)CONCAT22(fontOfs,blitOfs),fontSeg,color);
  }
  else {
    color = 0x3f;
    fontOfs = FontMain.ofs;
    fontSeg = FontMain.seg;
    labelText = (char *)ovc45_compute9(text,(char *)CONCAT22((char *)label,_SS),
                                        (char *)CONCAT22(FontMain.ofs,(*(uint16_t *)((uint8_t *)&(label) + 2))),FontMain.seg,'E',
                                        3);
    blitText(labelText,(byte *)CONCAT22(fontOfs,blitOfs),fontSeg,color);
  }
  return;
}



/* 6018:0aac */

/* Draws menu entry `index` of a far-pointer table at x=0xeb and y=0x3c+index*0xe. */

void __cdecl16far ovc28_blitMenuEntry(far_t entries,int index)

{
  uint16_t *entryPtr;       /* entries.ofs + index * 4, the button label pointer */
  
  if (index < 0xfa) {
    entryPtr = (uint16_t *)(entries.ofs + index * 4);
    ovc28_drawButton(0xeb,index * 0xe + 0x3c,(char *)CONCAT22(entryPtr[1],(char *)*entryPtr));
  }
  return;
}



/* 6018:0aef */

/* Initialises the cross-hair animation state from the current menu item. */

void __cdecl16far ovc28_startCrossBlit(void)

{
  far_t src;
  far_t gfx;
  uint unk;
  uint16_t dxVal;         /* the value the image carries in DX */
  int16_t bpArg;
  far_t handle;
  far_t dst;
  
  CrossBlitFlag = 0;
  CrossBlitCount2 = 0;
  CrossBlitCount = 1;
  if (GMenuItem == 0) {
    CrossBlitX = 3;
    CrossBlitY = 0xb0;
  }
  else if ((GMenuItem < 0x7f) || (menuBarShown == '\0')) {
    CrossBlitX = 0xe7;
    CrossBlitY = (uint)GMenuItem * 0xe + 0x2b;
    dxVal = 0x2410;
  }
  else {
    CrossBlitX = (GMenuItem - 0xfc) * 0x44 + 10;
    dxVal = 0x2410;
    CrossBlitY = 0xb0;
  }
  if (CrossBlitPtr.ofs != 0 || CrossBlitPtr.seg != 0) {
    handle.seg = CrossBlitPtr.seg;
    handle.ofs = CrossBlitPtr.ofs;
    stshFree(handle);
  }
  src.seg = 0xa000;
  src.ofs = CrossBlitX;
  CrossBlitPtr.ofs =
       (uint16_t)
       stshRleCut((far_t *)0x0,src,CrossBlitY,CrossBlitX + 0xd,CrossBlitY + 9,bpArg,(char)CrossBlitY,0,0);
  dst.seg = 0xa000;
  dst.ofs = CrossBlitX + CrossBlitY * 0x140;
  (*(uint8_t *)((uint8_t *)&(gfx.seg))) = (char)CrossBlitGfx.seg;
  gfx.ofs = CrossBlitGfx.ofs;
  (*(uint8_t *)((uint8_t *)&(gfx.seg) + 1)) = (char)(CrossBlitGfx.seg >> 8);
  CrossBlitPtr.seg = dxVal;
  blitLoadRleGfx(gfx,dst,0);
  if (MouseMoved == 0) {
    unk = draw_compute3(CrossBlitX);
    play_sfxU(0,1,unk,0,0);
  }
  return;
}



/* 6018:0c76 */

/* [R6] touches ScreenMode, MouseMoved */

uint16_t __cdecl16far ovc28_hitTestMenu(far_t entries,uint count)

{
  /* Re-derived: maps the mouse position onto a menu entry or the two top-bar buttons, returning
     0 when nothing was hit, 0xff / 0xfe for the bar, or the item index.  Every exit writes only AL
     - the exported CONCAT11(0x24, item) high byte was stale AH (the only AH write is `mov ah,0`;
     the div instructions can leave a quotient there) and the single caller reads its low byte. */
  uint16_t result;
  uint index;
  int *entryPtr;
  char menuItem;

  if ((((ScreenMode == '\0') && (MouseMoved == 0)) && (8 < MouseX)) &&
     (((MouseX < 0x19 && (0xb4 < MouseY)) && ((MouseY < 0xb6 | 0xeU) != 0)))) {
    result = 0;
  }
  else {
    if (((MouseMoved == 0) && (0xea < MouseX)) && ((0x3b < MouseY && (MouseX < 0x139)))) {
      index = (MouseY - 0x3c) / 0xe;
      if (((index < count) && ((MouseY - 0x3c) % 0xe < 0xc)) &&
         (entryPtr = (int *)(entries.ofs + index * 4), *entryPtr != 0 || entryPtr[1] != 0)) {
        ovc28_blitMenuEntry(entries,index);
        menuItem = (char)index;
        GMenuItem = menuItem + '\x01';
        return (uint16_t)(uint8_t)(menuItem + '\x01');
      }
    }
    if (((MouseMoved == 0) && (menuBarShown != '\0')) &&
       (0xf < MouseX && (0xb2 < MouseY && (MouseY < 0xbf)))) {
      index = (MouseX - 0x10) / 0x44;
      if ((index < 3) && ((MouseX - 0x10) % 0x44 < 0x43)) {
        menuItem = (char)index;
        GMenuItem = menuItem + -4;
        return (uint16_t)(uint8_t)(menuItem + -4);
      }
    }
    if (((((keyboardInputMode == '\0') || (MouseMoved != 0)) ||
         (MouseX < 0xc)) ||
        ((0xde < MouseX || (MouseY < 7)))) ||
       (0x96 < MouseY)) {
      if (((keyboardInputMode == '\0') || (MouseMoved != 0)) ||
         ((MouseX < 0xef ||
          (((0x134 < MouseX || (MouseY < 7)) ||
           (0x36 < MouseY)))))) {
        result = 0xff;
      }
      else {
        ovc28_textHalflingCastle();
        index = MouseX - 0xef >> 1;
        ovc13_setGridOrigin(index,MouseY - 7,'\x01');
        result = 0xfe;
      }
    }
    else {
      ovc28_textHalflingCastle();
      index = MouseX - 0xc >> 1;
      ovc13_setGridOriginWindow(index,MouseY - 7,'\x01');
      result = 0xfe;
    }
  }
  return result;
}



/* 6018:0f29 */

char * __cdecl16far uiInputText(far_t entries,uint16_t count,far_t hint,uint8_t flags,uint16_t arg5)

{
  int entryPtr;
  uint menuCount;           /* GMenuItem as a count */
  uint segConst;            /* 0x2410, the segment reported back */
  undefined1 segHi;
  uint16_t key;
  uint16_t screenModeResult;
  
  UserWantsExit = 0;
  if (hint.ofs != 0 || hint.seg != 0) {
    if (ScreenMode == '\0') {
      drawTextAt((char *)hint.ofs,hint.seg,0xa000);
    }
    else {
      drawString((char *)hint.ofs,hint.seg,0);
    }
  }
  ovc28_drawMenuList(entries,count);
  GMenuItem = 1;
  while (((int)(uint)GMenuItem <= (int)count &&
         (entryPtr = (uint)GMenuItem * 4 + entries.ofs,
         *(int *)(entryPtr + -4) == 0 && *(int *)(entryPtr + -2) == 0))) {
    GMenuItem = GMenuItem + 1;
  }
  menuCount = (uint)GMenuItem;
  if ((int)count < (int)menuCount) {
    segConst = 0x2410;
    GMenuItem = 0;
  }
  segHi = (undefined1)(segConst >> 8);
  ovc40_flushInput();
  if (SfxPending != '\0') {
    play_sfx(CONCAT11(segHi,SfxPending),0,0);
    SfxPending = '\0';
  }
  GMenuFlag = 1;
L_uiInputText_1007:
  do {
    while( true ) {
      key = uiReadKey2();
      if (key != 0x4838) break;
L_uiInputText_110E:
      do {
        if (menuBarShown == '\0') {
          if (ScreenMode == '\0') {
            if (GMenuItem == 0) {
              GMenuItem = (byte)count;
            }
            else {
              GMenuItem = GMenuItem - 1;
            }
          }
          else if (GMenuItem < 2) {
            GMenuItem = (byte)count;
          }
          else {
            GMenuItem = GMenuItem - 1;
          }
        }
        else if (GMenuItem == 0xfc) {
          GMenuItem = (byte)count;
        }
        else if (GMenuItem < 2) {
          GMenuItem = 0xfe;
        }
        else {
          GMenuItem = GMenuItem - 1;
        }
      } while ((GMenuItem != 0) &&
              (entryPtr = (uint)GMenuItem * 4 + entries.ofs,
              *(int *)(entryPtr + -4) == 0 && *(int *)(entryPtr + -2) == 0));
      ovc28_startCrossBlit();
    }
    if (key < 0x4839) {
      if (key == 0x1675) {
L_uiInputText_10F1:
        if (menuBarShown != '\0') {
          GMenuFlag = 0;
          return (char *)0x1e5;
        }
        goto L_uiInputText_1007;
      }
      if (key < 0x1676) {
        if (key != 0x1372) {
          if (0x1372 < key) {
            if (key == 0x1655) goto L_uiInputText_10F1;
            goto L_uiInputText_1007;
          }
          if (key == 0x11b) {
            UserWantsExit = 1;
            goto L_uiInputText_1348;
          }
          if (key != 0x1352) goto L_uiInputText_1007;
        }
        if (menuBarShown != '\0') {
          GMenuFlag = 0;
          return (char *)0x1e3;
        }
        goto L_uiInputText_1007;
      }
      if (key != 0x2368) {
        if (0x2368 < key) {
          if (key == 0x4800) goto L_uiInputText_110E;
          goto L_uiInputText_1007;
        }
        if (key == 0x1c0d) {
          if (GMenuItem != 0) {
            ovc28_blitMenuEntry(entries,GMenuItem - 1);
          }
          ovc28_redrawPanel();
          GMenuFlag = 0;
          return (char *)CONCAT11(0x24,GMenuItem);
        }
        if (key != 0x2348) goto L_uiInputText_1007;
      }
      if (menuBarShown != '\0') {
        GMenuFlag = 0;
        return (char *)0x1e4;
      }
      goto L_uiInputText_1007;
    }
    if (key == 0x5100) {
L_uiInputText_1376:
      if ((flags & 2) != 0) {
        GMenuFlag = 0;
        return (char *)CONCAT11(0x24,(byte)count);
      }
    }
    else if (key < 0x5101) {
      if (key == 0x5000) {
L_uiInputText_11EE:
        do {
          if (menuBarShown == '\0') {
            if (ScreenMode == '\0') {
              if ((int)(uint)GMenuItem < (int)count) {
                GMenuItem = GMenuItem + 1;
              }
              else {
                GMenuItem = 0;
              }
            }
            else if ((int)(uint)GMenuItem < (int)count) {
              GMenuItem = GMenuItem + 1;
            }
            else {
              GMenuItem = 1;
            }
          }
          else if (GMenuItem == 0xfe) {
            GMenuItem = 1;
          }
          else if (GMenuItem == count) {
            GMenuItem = 0xfc;
          }
          else {
            GMenuItem = GMenuItem + 1;
          }
        } while ((GMenuItem != 0) &&
                (entryPtr = (uint)GMenuItem * 4 + entries.ofs,
                *(int *)(entryPtr + -4) == 0 && *(int *)(entryPtr + -2) == 0));
        ovc28_startCrossBlit();
      }
      else if (key < 0x5001) {
        if (((key == 0x4900) || (key == 0x4939)) && ((flags & 1) != 0)) {
          GMenuFlag = 0;
          return (char *)0x2401;
        }
      }
      else if (key == 0x5032) goto L_uiInputText_11EE;
    }
    else {
      if (key == 0x5133) goto L_uiInputText_1376;
      if (key == 0xfffe) {
L_uiInputText_1348:
        ovc28_redrawPanel();
        GMenuFlag = 0;
        return (char *)0x2400;
      }
      if (key == 0xffff) {
        screenModeResult = ovc28_hitTestMenu(entries,count);
        if ((char)screenModeResult != -1) {
          ovc28_redrawPanel();
          GMenuFlag = 0;
          return (char *)CONCAT11(0x24,(char)screenModeResult);
        }
      }
    }
  } while( true );
}



/* 6018:1398 */

/* [R4] calls uiInputText */

char * __cdecl16far
ovc28_choosePagedEntry(far_t entries,uint16_t count,far_t hint,uint8_t *pageOut,uint16_t arg5,uint16_t arg6)

{
  uint16_t entryWord;       /* the menu entry's offset word */
  char *deadRes;           /* the short-list uiInputText result, unused */
  char *choice;            /* the paged uiInputText result */
  uint entryCount;         /* entryIdx, the entry being copied */
  uint insertAt;           /* the index the choice maps to */
  uint16_t *entryPtr;       /* &entries[firstEntry + entryIdx] */
  uint insertBase;          /* pageBase, the paging offset */
  far_t entries_00;
  far_t hint_00;
  uint8_t menuEntries;
  uint16_t menuPtrs [17];    /* the (seg, ofs) list handed to uiInputText */
  uint16_t fmtOfs;          /* 0x5dc2, the prompt format string's offset */
  uint16_t fmtSeg;          /* 0x2410, its segment */
  uint16_t hintOfs;         /* hint.ofs, carried across the page loop */
  uint16_t hintSeg;         /* hint.seg */
  byte menuSize;             /* entries handed to uiInputText */
  uint8_t defaultItem;      /* 2, 3 or 1: which item is the default for this page */
  byte entryIdx;             /* the page entry being copied */
  byte firstEntry;           /* index of the page's first entry */
  byte pageCount;            /* how many entries the page shows */
  byte pageBase;             /* the menu's leading entries before the page */
  char choiceLo;            /* (char)choice, the menu's answer code */
  
  hintSeg = hint.seg;
  hintOfs = hint.ofs;
  if ((int)count < 10) {
    deadRes = uiInputText(entries,count,hint,0x0,0);
  }
  else {
    while( true ) {
      menuPtrs[0] = 0x2410;
      menuEntries = 0x5db9;
      fmtSeg = 0x2410;
      fmtOfs = 0x5dc2;
      if (*pageOut == 0) {
        pageBase = 0;
        firstEntry = 0;
        pageCount = 9;
        defaultItem = 0x2;
        menuSize = 10;
      }
      else if ((int)((uint)*pageOut * 8 + 8) < (int)count) {
        pageBase = 1;
        firstEntry = *pageOut * '\b' + 1;
        pageCount = 8;
        defaultItem = 0x3;
        menuSize = 10;
      }
      else {
        pageBase = 1;
        firstEntry = *pageOut * '\b' + 1;
        pageCount = (char)count - firstEntry;
        menuSize = pageCount + 1;
        defaultItem = 0x1;
      }
      for (entryIdx = 0; entryIdx < pageCount; entryIdx = entryIdx + 1) {
        entryPtr = (uint16_t *)(entries.ofs + ((uint)firstEntry + (uint)entryIdx) * 4);
        entryWord = *entryPtr;
        insertBase = (uint)pageBase;
        entryCount = (uint)entryIdx;
        menuPtrs[(insertBase + entryCount) * 2] = entryPtr[1];
        *(uint16_t *)(&menuEntries + (insertBase + entryCount) * 4) = entryWord;
      }
      hint_00.seg = hintSeg;
      hint_00.ofs = hintOfs;
      entries_00.seg = _SS;
      entries_00.ofs = (uint16_t)&menuEntries;
      choice = uiInputText(entries_00,(uint)menuSize,hint_00,defaultItem,0);
      choiceLo = (char)choice;
      if (choiceLo == '\0') {
        return (char *)0;
      }
      if (choiceLo == -2) {
        return (char *)0xfe;
      }
      if ((pageBase + 1 <= ((uint)choice & 0xff)) &&
         (insertAt = (uint)pageBase + (uint)pageCount + 1, ((uint)choice & 0xff) < insertAt)) break;
      if (choiceLo == '\x01') {
        *pageOut = *pageOut - 1;
      }
      else {
        *pageOut = *pageOut + 1;
      }
    }
    choice = (char *)CONCAT11((char)(insertAt >> 8),(firstEntry + choiceLo) - pageBase);
  }
  return choice;
}



/* 6018:1527 */

/* [R7] body shape: compute */

void __cdecl16far ovc28_compute2(far_t entries,uint16_t count,far_t hint,uint16_t arg4,uint16_t arg5)

{
  /* GUESS: the byte whose address is passed to ovc28_choosePagedEntry and then
     discarded; the callee takes it as an out-parameter, so it is a selection value. */
  uint8_t selected;
  
  selected = 0x0;
  ovc28_choosePagedEntry(entries,count,hint,&selected,0,0);
  return;
}


